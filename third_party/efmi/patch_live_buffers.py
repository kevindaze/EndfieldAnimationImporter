"""Apply the EAI file-backed buffer extension to the pinned XXMI sources."""
import sys
from pathlib import Path

root = Path(sys.argv[1]) / "DirectX11"

def edit(file, old, new, *, count=1):
    path = root / file
    source = path.read_text(encoding="utf-8-sig")
    if source.count(old) != count:
        raise SystemExit(f"Unexpected XXMI source in {file}")
    path.write_text(source.replace(old, new), encoding="utf-8-sig")

edit("CommandList.h", "\tvoid expire(ID3D11Device *mOrigDevice1, ID3D11DeviceContext *mOrigContext1);", """\tvoid expire(ID3D11Device *mOrigDevice1, ID3D11DeviceContext *mOrigContext1);
\tID3D11Resource *RefreshEaiBuffer(ID3D11Device *device, ID3D11DeviceContext *context);
\tFILETIME eai_buffer_write_time{};
\tULONGLONG eai_buffer_next_check = 0;
\tbool eai_buffer_applied = false;
\tID3D11Resource *eai_follow_resource = nullptr;
\tULONGLONG eai_follow_generation = 0;
\tuint64_t eai_follow_applied_slot = 0;
\tbool eai_follow_applied = false;
\tID3D11Resource *eai_buffer_resource = nullptr;
\twstring eai_full_path;
\tbool eai_full_path_ready = false;""")

edit("CommandList.cpp", "void CustomResource::LoadBufferFromFile(ID3D11Device *mOrigDevice1)", """// Transient position buffers published by EAI in the same process.
static SRWLOCK eai_follow_lock = SRWLOCK_INIT;
struct EaiFollowBuffer {
    uint64_t slot_key = 0;
    wstring filename;
    bool has_pos = false;
    bool passthrough = false;
    float wx = 0.0f, wy = 0.0f, wz = 0.0f;
    std::vector<unsigned char> bytes;
};
struct EaiFollowBaseline {
    wstring filename;
    std::vector<unsigned char> bytes;
};
static std::vector<EaiFollowBuffer> eai_follow_pending_list;
static std::vector<EaiFollowBuffer> eai_follow_frame_list;
static EaiFollowBaseline eai_follow_pending_baseline;
static EaiFollowBaseline eai_follow_frame_baseline;
static bool eai_follow_dirty = false;
static bool eai_follow_reset_pending = false;
static ULONGLONG eai_follow_frame_generation = 0;
static volatile LONG64 eai_follow_consumed = 0;
static bool eai_follow_pending_has_cam = false;
static float eai_follow_pending_cx = 0.0f, eai_follow_pending_cy = 0.0f, eai_follow_pending_cz = 0.0f;
static bool eai_follow_frame_has_cam = false;
static float eai_follow_frame_cx = 0.0f, eai_follow_frame_cy = 0.0f, eai_follow_frame_cz = 0.0f;
static volatile LONG eai_follow_dbg_cb_found = 0;
static volatile LONG eai_follow_dbg_has_pos = 0;
static float eai_follow_dbg_ix = 0.0f, eai_follow_dbg_iy = 0.0f, eai_follow_dbg_iz = 0.0f;
static volatile LONG64 eai_follow_dbg_hits = 0;
static volatile LONG64 eai_follow_dbg_misses = 0;
static volatile LONG eai_follow_dbg_frame_max_inst = -1;
static volatile LONG eai_follow_dbg_last_max_inst = -1;

// Render-thread caches invalidated on INI reload (F10).
static CustomResource *eai_cached_vs_cb = nullptr;
static CommandListVariable *eai_cached_inst_id = nullptr;
static bool eai_caches_resolved = false;

struct EaiSlotGpuBuffer {
    uint64_t slot_key = 0;
    ID3D11Device *device = nullptr;
    UINT byte_width = 0;
    bool is_dynamic = false;
    ID3D11Buffer *buffer = nullptr;
    ULONGLONG generation = 0;
};
static std::vector<EaiSlotGpuBuffer> eai_slot_gpu_buffers;

static void EaiReleaseSlotGpuBuffers()
{
    for (auto &slot : eai_slot_gpu_buffers) {
        if (slot.buffer)
            slot.buffer->Release();
    }
    eai_slot_gpu_buffers.clear();
}

void EaiInvalidateFollowCaches()
{
    eai_cached_vs_cb = nullptr;
    eai_cached_inst_id = nullptr;
    eai_caches_resolved = false;
}

static wstring EaiFullPath(const wchar_t *path)
{
    DWORD size = GetFullPathNameW(path, 0, nullptr, nullptr);
    if (!size || size > 32768)
        return {};
    wstring full(size, L'\\0');
    DWORD length = GetFullPathNameW(path, size, &full[0], nullptr);
    if (!length || length >= size)
        return {};
    full.resize(length);
    return full;
}

static bool EaiSameCachedPath(CustomResource &res, const wstring &target_full_path)
{
    if (res.filename.empty() || target_full_path.empty())
        return false;
    const auto first = res.filename.find_last_of(L"/\\\\");
    const auto second = target_full_path.find_last_of(L"/\\\\");
    const auto native_name = res.filename.c_str() + (first == wstring::npos ? 0 : first + 1);
    const auto follow_name = target_full_path.c_str() + (second == wstring::npos ? 0 : second + 1);
    if (_wcsicmp(native_name, follow_name) != 0)
        return false;
    if (!res.eai_full_path_ready) {
        try {
            res.eai_full_path = EaiFullPath(res.filename.c_str());
        } catch (...) {
            res.eai_full_path.clear();
        }
        res.eai_full_path_ready = true;
    }
    return !res.eai_full_path.empty() && _wcsicmp(res.eai_full_path.c_str(), target_full_path.c_str()) == 0;
}

static bool EaiTryGetCurrentInstanceWorldPos(float &wx, float &wy, float &wz)
{
    if (!eai_caches_resolved) {
        eai_cached_vs_cb = nullptr;
        auto res_it = customResources.find(L"resource\\\\efmiv1\\\\original_vs_cb");
        if (res_it == customResources.end()) {
            for (auto it = customResources.begin(); it != customResources.end(); ++it) {
                const auto &k = it->first;
                if (k.size() >= 14 && k.compare(k.size() - 14, 14, L"original_vs_cb") == 0) {
                    res_it = it;
                    break;
                }
            }
        }
        if (res_it != customResources.end())
            eai_cached_vs_cb = &res_it->second;

        eai_cached_inst_id = nullptr;
        auto id_it = command_list_globals.find(L"efmiv1\\\\draw_call_instance_id");
        if (id_it == command_list_globals.end()) {
            for (auto it = command_list_globals.begin(); it != command_list_globals.end(); ++it) {
                const auto &k = it->first;
                if (k.size() >= 21 && k.compare(k.size() - 21, 21, L"draw_call_instance_id") == 0) {
                    id_it = it;
                    break;
                }
            }
        }
        if (id_it != command_list_globals.end())
            eai_cached_inst_id = &id_it->second;

        eai_caches_resolved = true;
    }
    if (!eai_cached_vs_cb) {
        InterlockedExchange(&eai_follow_dbg_cb_found, 0);
        InterlockedExchange(&eai_follow_dbg_has_pos, 0);
        return false;
    }
    InterlockedExchange(&eai_follow_dbg_cb_found, 1);
    UINT instance_id = 0;
    if (eai_cached_inst_id && eai_cached_inst_id->fval >= 0.0f && eai_cached_inst_id->fval < 256.0f)
        instance_id = static_cast<UINT>(eai_cached_inst_id->fval + 0.5f);
    const LONG inst_long = static_cast<LONG>(instance_id);
    if (inst_long > eai_follow_dbg_frame_max_inst)
        eai_follow_dbg_frame_max_inst = inst_long;
    CustomResource &cb = *eai_cached_vs_cb;
    EnterCriticalSectionPretty(&G->mCriticalSection);
    ResourceHandleInfo *info = cb.GetHandleInfo();
    bool ok = false;
    if (info && info->cached_data_size) {
        const UINT float_offset = instance_id * 64;
        if ((float_offset + 15) * sizeof(float) <= info->cached_data_size) {
            const float *f = reinterpret_cast<const float*>(info->GetCachedData());
            if (f && std::isfinite(f[float_offset + 12]) && std::isfinite(f[float_offset + 13]) && std::isfinite(f[float_offset + 14])) {
                wx = f[float_offset + 12];
                wy = f[float_offset + 13];
                wz = f[float_offset + 14];
                ok = true;
            }
        }
    }
    LeaveCriticalSection(&G->mCriticalSection);
    InterlockedExchange(&eai_follow_dbg_has_pos, ok ? 1 : 0);
    if (ok) {
        eai_follow_dbg_ix = wx;
        eai_follow_dbg_iy = wy;
        eai_follow_dbg_iz = wz;
    }
    return ok;
}

extern "C" __declspec(dllexport) void WINAPI EaiSetMeshFollowCamera(float cx, float cy, float cz)
{
    const bool valid = std::isfinite(cx) && std::isfinite(cy) && std::isfinite(cz);
    AcquireSRWLockExclusive(&eai_follow_lock);
    eai_follow_pending_has_cam = valid;
    if (valid) {
        eai_follow_pending_cx = cx;
        eai_follow_pending_cy = cy;
        eai_follow_pending_cz = cz;
    }
    ReleaseSRWLockExclusive(&eai_follow_lock);
}

extern "C" __declspec(dllexport) void WINAPI EaiGetMeshFollowDebug(
    int *cb_found, int *has_pos, float *inst_x, float *inst_y, float *inst_z,
    ULONGLONG *hits, ULONGLONG *misses, UINT *entries)
{
    if (cb_found) *cb_found = static_cast<int>(InterlockedCompareExchange(&eai_follow_dbg_cb_found, 0, 0));
    if (has_pos) *has_pos = static_cast<int>(InterlockedCompareExchange(&eai_follow_dbg_has_pos, 0, 0));
    if (inst_x) *inst_x = static_cast<float>(InterlockedCompareExchange(&eai_follow_dbg_last_max_inst, 0, 0));
    if (inst_y) *inst_y = eai_follow_dbg_iy;
    if (inst_z) *inst_z = eai_follow_dbg_iz;
    if (hits) *hits = static_cast<ULONGLONG>(InterlockedCompareExchange64(&eai_follow_dbg_hits, 0, 0));
    if (misses) *misses = static_cast<ULONGLONG>(InterlockedCompareExchange64(&eai_follow_dbg_misses, 0, 0));
    if (entries) {
        AcquireSRWLockShared(&eai_follow_lock);
        *entries = static_cast<UINT>(eai_follow_frame_list.size());
        ReleaseSRWLockShared(&eai_follow_lock);
    }
}

extern "C" __declspec(dllexport) BOOL WINAPI EaiSetMeshFollowBaseline(
    const wchar_t *filename, const void *data, UINT size)
{
    if (!filename || !data || !size || size > 8 * 1024 * 1024)
        return FALSE;
    try {
        wstring path = EaiFullPath(filename);
        if (path.empty())
            return FALSE;
        AcquireSRWLockExclusive(&eai_follow_lock);
        try {
            auto bytes = static_cast<const unsigned char*>(data);
            eai_follow_pending_baseline.filename.swap(path);
            eai_follow_pending_baseline.bytes.assign(bytes, bytes + size);
            eai_follow_dirty = true;
        } catch (...) {
            ReleaseSRWLockExclusive(&eai_follow_lock);
            return FALSE;
        }
        ReleaseSRWLockExclusive(&eai_follow_lock);
        return TRUE;
    } catch (...) {
        return FALSE;
    }
}

extern "C" __declspec(dllexport) BOOL WINAPI EaiSubmitMeshFollowInstance(
    const wchar_t *filename, uint64_t slot_key, float wx, float wy, float wz, const void *data, UINT size)
{
    if ((!data && size) || (data && (!filename || size > 8 * 1024 * 1024)))
        return FALSE;
    try {
        wstring path = data ? EaiFullPath(filename) : wstring();
        if (data && path.empty())
            return FALSE;
        AcquireSRWLockExclusive(&eai_follow_lock);
        try {
            if (!data) {
                if (slot_key == 0) {
                    eai_follow_pending_list.clear();
                } else {
                    eai_follow_pending_list.erase(
                        std::remove_if(eai_follow_pending_list.begin(), eai_follow_pending_list.end(),
                            [slot_key](const EaiFollowBuffer &entry) { return entry.slot_key == slot_key; }),
                        eai_follow_pending_list.end());
                }
                if (eai_follow_pending_list.empty())
                    eai_follow_reset_pending = true;
            } else {
                auto bytes = static_cast<const unsigned char*>(data);
                EaiFollowBuffer *target = nullptr;
                for (auto &entry : eai_follow_pending_list) {
                    if (entry.slot_key == slot_key) {
                        target = &entry;
                        break;
                    }
                }
                if (!target) {
                    if (eai_follow_pending_list.size() >= 32) {
                        ReleaseSRWLockExclusive(&eai_follow_lock);
                        return FALSE;
                    }
                    eai_follow_pending_list.emplace_back();
                    target = &eai_follow_pending_list.back();
                }
                target->slot_key = slot_key;
                target->filename.swap(path);
                target->has_pos = std::isfinite(wx) && std::isfinite(wy) && std::isfinite(wz);
                target->passthrough = (size == 0);
                target->wx = wx;
                target->wy = wy;
                target->wz = wz;
                if (size == 0)
                    target->bytes.clear();
                else
                    target->bytes.assign(bytes, bytes + size);
            }
            eai_follow_dirty = true;
        } catch (...) {
            ReleaseSRWLockExclusive(&eai_follow_lock);
            return FALSE;
        }
        ReleaseSRWLockExclusive(&eai_follow_lock);
        return TRUE;
    } catch (...) {
        return FALSE;
    }
}

extern "C" __declspec(dllexport) BOOL WINAPI EaiSubmitMeshFollow(
    const wchar_t *filename, const void *data, UINT size)
{
    const float nan_v = std::numeric_limits<float>::quiet_NaN();
    return EaiSubmitMeshFollowInstance(filename, 0, nan_v, nan_v, nan_v, data, size);
}

// Present and the immediate context run on the render thread. Freeze one
// position buffer snapshot for the next frame so depth and shading passes agree.
void EaiLatchMeshFollow()
{
    InterlockedExchange(&eai_follow_dbg_last_max_inst, InterlockedExchange(&eai_follow_dbg_frame_max_inst, -1));
    if (!TryAcquireSRWLockExclusive(&eai_follow_lock))
        return;
    eai_follow_frame_has_cam = eai_follow_pending_has_cam;
    eai_follow_frame_cx = eai_follow_pending_cx;
    eai_follow_frame_cy = eai_follow_pending_cy;
    eai_follow_frame_cz = eai_follow_pending_cz;
    if (eai_follow_reset_pending) {
        eai_follow_frame_list.clear();
        ++eai_follow_frame_generation;
        eai_follow_reset_pending = false;
        eai_follow_dirty = !eai_follow_pending_list.empty();
        EaiReleaseSlotGpuBuffers();
    } else if (eai_follow_dirty) {
        eai_follow_frame_list = eai_follow_pending_list;
        if (!eai_follow_pending_baseline.bytes.empty())
            eai_follow_frame_baseline = eai_follow_pending_baseline;
        ++eai_follow_frame_generation;
        eai_follow_dirty = false;
        if (eai_follow_frame_list.empty())
            EaiReleaseSlotGpuBuffers();
    }
    ReleaseSRWLockExclusive(&eai_follow_lock);
}

extern "C" __declspec(dllexport) ULONGLONG WINAPI EaiMeshFollowUpdates()
{
    return static_cast<ULONGLONG>(InterlockedCompareExchange64(&eai_follow_consumed, 0, 0));
}

// EAI atomically replaces only its own fixed-size generated files.
// Per-slot GPU vertex buffers are updated at most once per frame so multi-instance
// draws never stall the pipeline by overwriting a single shared buffer mid-frame.
ID3D11Resource *CustomResource::RefreshEaiBuffer(ID3D11Device *device, ID3D11DeviceContext *context)
{
    if (!resource || !context || filename.empty() || context->GetType() != D3D11_DEVICE_CONTEXT_IMMEDIATE)
        return nullptr;
    if (!eai_follow_frame_list.empty()) {
        bool any_match = false;
        for (const auto &entry : eai_follow_frame_list) {
            if (!entry.bytes.empty() && EaiSameCachedPath(*this, entry.filename)) {
                any_match = true;
                break;
            }
        }
        if (any_match) {
            const EaiFollowBuffer *selected = nullptr;
            float inst_x = 0.0f, inst_y = 0.0f, inst_z = 0.0f;
            const bool has_inst_pos = EaiTryGetCurrentInstanceWorldPos(inst_x, inst_y, inst_z);
            if (has_inst_pos) {
                float best_dist2 = 0.65f * 0.65f;
                for (const auto &entry : eai_follow_frame_list) {
                    if ((!entry.passthrough && entry.bytes.empty()) || !EaiSameCachedPath(*this, entry.filename))
                        continue;
                    if (!entry.has_pos) {
                        if (!selected && !entry.passthrough)
                            selected = &entry;
                        continue;
                    }
                    const float dx = entry.wx - inst_x;
                    const float dy = entry.wy - inst_y;
                    const float dz = entry.wz - inst_z;
                    float d2 = dx * dx + dy * dy + dz * dz;
                    if (eai_follow_frame_has_cam) {
                        const float rx = (entry.wx - eai_follow_frame_cx) - inst_x;
                        const float ry = (entry.wy - eai_follow_frame_cy) - inst_y;
                        const float rz = (entry.wz - eai_follow_frame_cz) - inst_z;
                        const float rd2 = rx * rx + ry * ry + rz * rz;
                        if (rd2 < d2)
                            d2 = rd2;
                    }
                    if (d2 <= best_dist2) {
                        best_dist2 = d2;
                        selected = &entry;
                    }
                }
                if (selected && !selected->passthrough)
                    InterlockedIncrement64(&eai_follow_dbg_hits);
                else
                    InterlockedIncrement64(&eai_follow_dbg_misses);
            } else {
                for (const auto &entry : eai_follow_frame_list) {
                    if (!entry.passthrough && !entry.bytes.empty() && EaiSameCachedPath(*this, entry.filename) &&
                        (entry.slot_key == 0 || eai_follow_frame_list.size() == 1)) {
                        selected = &entry;
                        break;
                    }
                }
                if (selected)
                    InterlockedIncrement64(&eai_follow_dbg_hits);
                else
                    InterlockedIncrement64(&eai_follow_dbg_misses);
            }
            if (!selected || selected->passthrough || selected->bytes.empty())
                return nullptr;
            D3D11_RESOURCE_DIMENSION type{};
            resource->GetType(&type);
            if (type == D3D11_RESOURCE_DIMENSION_BUFFER && device) {
                D3D11_BUFFER_DESC desc{};
                static_cast<ID3D11Buffer*>(resource)->GetDesc(&desc);
                if (desc.ByteWidth == selected->bytes.size()) {
                    EaiSlotGpuBuffer *slot_gpu = nullptr;
                    for (auto &candidate : eai_slot_gpu_buffers) {
                        if (candidate.slot_key == selected->slot_key) {
                            slot_gpu = &candidate;
                            break;
                        }
                    }
                    if (!slot_gpu) {
                        if (eai_slot_gpu_buffers.size() >= 32)
                            EaiReleaseSlotGpuBuffers();
                        eai_slot_gpu_buffers.emplace_back();
                        slot_gpu = &eai_slot_gpu_buffers.back();
                        slot_gpu->slot_key = selected->slot_key;
                    }
                    if (!slot_gpu->buffer || slot_gpu->device != device || slot_gpu->byte_width != desc.ByteWidth) {
                        if (slot_gpu->buffer) {
                            slot_gpu->buffer->Release();
                            slot_gpu->buffer = nullptr;
                        }
                        D3D11_BUFFER_DESC slot_desc = desc;
                        const bool can_dynamic = !(desc.BindFlags & D3D11_BIND_UNORDERED_ACCESS) &&
                            !(desc.MiscFlags & D3D11_RESOURCE_MISC_BUFFER_ALLOW_RAW_VIEWS);
                        if (can_dynamic) {
                            slot_desc.Usage = D3D11_USAGE_DYNAMIC;
                            slot_desc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
                        } else {
                            slot_desc.Usage = D3D11_USAGE_DEFAULT;
                            slot_desc.CPUAccessFlags = 0;
                        }
                        if (SUCCEEDED(device->CreateBuffer(&slot_desc, nullptr, &slot_gpu->buffer))) {
                            slot_gpu->device = device;
                            slot_gpu->byte_width = desc.ByteWidth;
                            slot_gpu->is_dynamic = can_dynamic;
                            slot_gpu->generation = 0;
                        }
                    }
                    if (slot_gpu->buffer) {
                        if (slot_gpu->generation != eai_follow_frame_generation) {
                            if (slot_gpu->is_dynamic) {
                                D3D11_MAPPED_SUBRESOURCE mapped{};
                                if (SUCCEEDED(context->Map(slot_gpu->buffer, 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped))) {
                                    memcpy(mapped.pData, selected->bytes.data(), selected->bytes.size());
                                    context->Unmap(slot_gpu->buffer, 0);
                                    slot_gpu->generation = eai_follow_frame_generation;
                                    InterlockedIncrement64(&eai_follow_consumed);
                                }
                            } else {
                                context->UpdateSubresource(slot_gpu->buffer, 0, nullptr, selected->bytes.data(), 0, 0);
                                slot_gpu->generation = eai_follow_frame_generation;
                                InterlockedIncrement64(&eai_follow_consumed);
                            }
                        }
                        return slot_gpu->buffer;
                    }
                }
            }
            return nullptr;
        }
    }
    const auto now = GetTickCount64();
    if (now < eai_buffer_next_check && !eai_follow_applied)
        return nullptr;
    eai_buffer_next_check = now + 33;

    D3D11_RESOURCE_DIMENSION type{};
    resource->GetType(&type);
    if (type != D3D11_RESOURCE_DIMENSION_BUFFER)
        return nullptr;
    D3D11_BUFFER_DESC desc{};
    static_cast<ID3D11Buffer*>(resource)->GetDesc(&desc);
    const auto sidecar = filename + L".eai-live-buffer";
    WIN32_FILE_ATTRIBUTE_DATA info{};
    const bool exists = GetFileAttributesExW(sidecar.c_str(), GetFileExInfoStandard, &info) != FALSE;
    if (!exists && ((!eai_buffer_applied && !eai_follow_applied) || GetLastError() != ERROR_FILE_NOT_FOUND))
        return nullptr;
    if (exists && !eai_follow_applied && eai_buffer_applied && resource == eai_buffer_resource &&
        !CompareFileTime(&info.ftLastWriteTime, &eai_buffer_write_time))
        return nullptr;
    const char magic[] = "EAILIVE2";
    constexpr DWORD magic_size = sizeof(magic) - 1;
    constexpr DWORD header_size = magic_size + sizeof(FILETIME);
    if (desc.Usage != D3D11_USAGE_DEFAULT || !desc.ByteWidth || desc.ByteWidth > 64 * 1024 * 1024 ||
        (exists && (info.nFileSizeHigh || info.nFileSizeLow != desc.ByteWidth + header_size)))
        return nullptr;

    std::unique_ptr<unsigned char[]> data(new (std::nothrow) unsigned char[desc.ByteWidth]);
    if (!data)
        return nullptr;
    HANDLE file = CreateFileW((exists ? sidecar : filename).c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_DELETE,
        nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file == INVALID_HANDLE_VALUE)
        return nullptr;
    DWORD received = 0;
    FILETIME write_time{};
    LARGE_INTEGER size{};
    char header[magic_size]{};
    FILETIME original_time{}, expected_time{};
    WIN32_FILE_ATTRIBUTE_DATA original{};
    const bool source_ready = !exists || GetFileAttributesExW(filename.c_str(), GetFileExInfoStandard, &original);
    if (exists)
        original_time = original.ftLastWriteTime;
    const bool ready = source_ready && GetFileSizeEx(file, &size) && size.QuadPart == desc.ByteWidth + (exists ? header_size : 0) &&
        (!exists || (ReadFile(file, header, magic_size, &received, nullptr) &&
            received == magic_size && memcmp(header, magic, magic_size) == 0 &&
            ReadFile(file, &expected_time, sizeof(expected_time), &received, nullptr) &&
            received == sizeof(expected_time) && !CompareFileTime(&original_time, &expected_time))) &&
        GetFileTime(file, nullptr, nullptr, &write_time) &&
        ReadFile(file, data.get(), desc.ByteWidth, &received, nullptr) &&
        received == desc.ByteWidth;
    CloseHandle(file);
    if (!ready)
        return nullptr;
    context->UpdateSubresource(resource, 0, nullptr, data.get(), 0, 0);
    eai_buffer_write_time = write_time;
    eai_buffer_resource = resource;
    eai_buffer_applied = exists;
    eai_follow_applied = false;
    return nullptr;
}

void CustomResource::LoadBufferFromFile(ID3D11Device *mOrigDevice1)""")

edit("CommandList.cpp",
     "\t\t\tcustom_resource->Substantiate(mOrigDevice1, bind_flags, misc_flags);",
     "\t\t\tcustom_resource->Substantiate(mOrigDevice1, bind_flags, misc_flags);\n"
     "\t\t\tID3D11Resource *eai_override = custom_resource->RefreshEaiBuffer(mOrigDevice1, mOrigContext1);")

edit("CommandList.cpp",
     "\t\t\tif (custom_resource->view)\n\t\t\t\tcustom_resource->view->AddRef();\n\t\t\t*view = custom_resource->view;",
     "\t\t\tif (eai_override) {\n"
     "\t\t\t\t*view = NULL;\n"
     "\t\t\t\teai_override->AddRef();\n"
     "\t\t\t\treturn eai_override;\n"
     "\t\t\t}\n"
     "\t\t\tif (custom_resource->view)\n\t\t\t\tcustom_resource->view->AddRef();\n\t\t\t*view = custom_resource->view;")

edit("CommandList.h", "extern CommandListVariables command_list_globals;",
     "extern CommandListVariables command_list_globals;\n"
     "void EaiRefreshIniPreviewRegistry();\n"
     "void EaiInvalidateFollowCaches();\n"
     "void EaiApplyIniPreviews();\n"
     "void EaiLatchMeshFollow();")
edit("CommandList.cpp", '#include "CommandList.h"',
     '#include "CommandList.h"\n#include <cmath>\n#include <limits>\n#include <mutex>\n#include <set>')
edit("CommandList.cpp", "std::vector<CommandListVariable*> persistent_variables;", r"""std::vector<CommandListVariable*> persistent_variables;

// Requests can arrive on a panel or host thread. Only the render/config
// thread may access the live variable registry and its values.
static std::mutex eai_ini_mutex;
static std::set<wstring> eai_ini_persistent;
static std::map<wstring, float> eai_ini_pending;

void EaiRefreshIniPreviewRegistry()
{
    EaiInvalidateFollowCaches();
    std::set<wstring> names;
    for (const auto* variable : persistent_variables)
        names.insert(variable->name);
    std::lock_guard<std::mutex> lock(eai_ini_mutex);
    eai_ini_persistent.swap(names);
}

extern "C" __declspec(dllexport) BOOL WINAPI EaiPreviewIniVariable(
    const wchar_t* ini_namespace, const wchar_t* name, float value)
{
    if (!ini_namespace || !*ini_namespace || !name || !std::isfinite(value))
        return FALSE;
    try {
        const wstring scope(ini_namespace);
        wstring binding(name);
        for (auto& character : binding)
            character = ascii_tolower(character);
        if (!valid_variable_name(binding))
            return FALSE;
        auto key = get_namespaced_var_name_lower(binding, &scope);
        std::lock_guard<std::mutex> lock(eai_ini_mutex);
        if (eai_ini_persistent.find(key) == eai_ini_persistent.end())
            return FALSE;
        eai_ini_pending[key] = value;
        return TRUE;
    } catch (...) {
        return FALSE;
    }
}

void EaiApplyIniPreviews()
{
    std::map<wstring, float> pending;
    {
        std::lock_guard<std::mutex> lock(eai_ini_mutex);
        pending.swap(eai_ini_pending);
    }
    for (const auto& request : pending) {
        auto variable = command_list_globals.find(request.first);
        if (variable != command_list_globals.end() && (variable->second.flags & VariableFlags::PERSIST))
            variable->second.fval = request.second;
    }
}
""")
edit("IniHandler.cpp", "\tParseConstantsSection();", "\tParseConstantsSection();\n\tEaiRefreshIniPreviewRegistry();")
edit("HackerDXGI.cpp", "\tRunCommandList(mHackerDevice, mHackerContext, &G->present_command_list, NULL, false);",
     "\tEaiApplyIniPreviews();\n"
     "\tRunCommandList(mHackerDevice, mHackerContext, &G->present_command_list, NULL, false);")

edit("HackerDXGI.cpp", "\t\tRunCommandList(mHackerDevice, mHackerContext, &G->post_present_command_list, NULL, true);\n\n\t\tif (profiling)",
     "\t\tif (SUCCEEDED(hr))\n"
     "\t\t\tEaiLatchMeshFollow();\n"
     "\t\tRunCommandList(mHackerDevice, mHackerContext, &G->post_present_command_list, NULL, true);\n\n\t\tif (profiling)",
     count=2)

# Only suppress bindings registered from the appearance include directory.
# Dispatch a released state so a held override can restore its previous value.
edit("input.cpp", "bool DispatchInputEvents(HackerDevice *device)", r"""static bool EaiAppearanceKeysBlocked()
{
    static const std::wstring marker = [] {
        HMODULE module = nullptr;
        wchar_t path[32768];
        if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                reinterpret_cast<LPCWSTR>(&EaiAppearanceKeysBlocked), &module))
            return std::wstring();
        DWORD length = GetModuleFileNameW(module, path, _countof(path));
        if (!length || length >= _countof(path)) return std::wstring();
        std::wstring dir(path, length);
        return dir.substr(0, dir.find_last_of(L"\\/") + 1) + L"EAI.DisableAppearanceKeys";
    }();
    static ULONGLONG next = 0;
    static bool blocked = false;
    auto now = GetTickCount64();
    if (now >= next) {
        next = now + 100;
        blocked = !marker.empty() && GetFileAttributesW(marker.c_str()) != INVALID_FILE_ATTRIBUTES;
    }
    return blocked;
}

bool DispatchInputEvents(HackerDevice *device)""")
edit("input.cpp", "bool InputAction::Dispatch(HackerDevice *device)",
     "static bool EaiAppearanceKeysBlocked();\n\nbool InputAction::Dispatch(HackerDevice *device)")
edit("input.cpp", "bool state = button->CheckState();",
     "bool state = !(disable_scope == InputDisableScope::MODS && EaiAppearanceKeysBlocked()) && button->CheckState();", count=3)

# Upstream clears this registry on reload but never populates it. Use the same
# relative path and separator that ParseIniFilesRecursive gives each child INI.
edit("IniHandler.cpp", "ParseIniFilesRecursive(migoto_path, rel_path, exclude);",
     'recursive_includes.insert(rel_path + L"\\\\");\n\t\t\t\t\t\t\tParseIniFilesRecursive(migoto_path, rel_path, exclude);')
