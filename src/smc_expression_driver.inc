// Native SkeletalMorphCore (SMC) facial morph driver for EndfieldAnimationImporter.
// Evaluates Hypergryph's authored SkeletalMorphCore bone-delta tables (A/I/U/E/O + eyelid/brow controls)
// using Maya XYZ Euler branch-preserving deltas, and yields cleanly when Mouth Attachment is active.
// Included inside diagnostic.cpp's anonymous namespace before PumpAhegao.

#pragma pack(push, 1)
struct SmcBoneDeltaEntry {
 int32_t boneNameHash;
 int32_t boneId;
 float dPosX, dPosY, dPosZ;
 float dRotX, dRotY, dRotZ;
 float dScaleX, dScaleY, dScaleZ;
};
#pragma pack(pop)
static_assert(sizeof(SmcBoneDeltaEntry) == 44, "FSkeletalMorphBoneData layout must be 44 bytes");

struct SmcMorphMappingEntry {
 int32_t id;
 int32_t nameHash;
 int32_t tagHash;
 int32_t partType;
 int32_t boneOffset;
 int32_t boneLen;
 void* bones;
};
static_assert(sizeof(SmcMorphMappingEntry) == 32, "FSkeletalMorphMappingData layout must be 32 bytes");

struct SmcNativeBasePose {
 PoseMath::Vector3 position;
 PoseMath::Vector3 euler;
 PoseMath::Vector3 scale;
 uint32_t dirty;
};
static_assert(sizeof(SmcNativeBasePose) == 40, "SMC m_baseBonePose element layout must be 40 bytes");

struct SmcIl2CppApi {
 void* (__fastcall* domain_get)() = nullptr;
 void** (__fastcall* domain_get_assemblies)(void*, size_t*) = nullptr;
 void* (__fastcall* assembly_get_image)(void*) = nullptr;
 size_t (__fastcall* image_get_class_count)(void*) = nullptr;
 void* (__fastcall* image_get_class)(void*, size_t) = nullptr;
 void* (__fastcall* object_get_class)(void*) = nullptr;
 const char* (__fastcall* class_get_name)(void*) = nullptr;
 const char* (__fastcall* class_get_namespace)(void*) = nullptr;
 void* (__fastcall* class_get_parent)(void*) = nullptr;
 void* (__fastcall* class_get_fields)(void*, void**) = nullptr;
 const char* (__fastcall* field_get_name)(void*) = nullptr;
 size_t (__fastcall* field_get_offset)(void*) = nullptr;
 int (__fastcall* field_get_flags)(void*) = nullptr;
 void* (__fastcall* field_get_type)(void*) = nullptr;
 int (__fastcall* type_get_type)(void*) = nullptr;
 const char* (__fastcall* type_get_name)(void*) = nullptr;
 void* (__fastcall* class_from_type)(void*) = nullptr;
 int32_t (__fastcall* class_value_size)(void*, uint32_t*) = nullptr;
 void (__fastcall* mem_free)(void*) = nullptr;
 bool loaded = false;
 bool attempted = false;

 bool EnsureLoaded() {
  if (attempted) return loaded;
  attempted = true;
  const HMODULE mod = GetModuleHandleW(L"GameAssembly.dll");
  if (!mod) return false;
  auto sym = [&](auto& fn, const char* name) {
   fn = reinterpret_cast<std::decay_t<decltype(fn)>>(GetProcAddress(mod, name));
   return fn != nullptr;
  };
  loaded =
   sym(domain_get, "il2cpp_domain_get") &&
   sym(domain_get_assemblies, "il2cpp_domain_get_assemblies") &&
   sym(assembly_get_image, "il2cpp_assembly_get_image") &&
   sym(image_get_class_count, "il2cpp_image_get_class_count") &&
   sym(image_get_class, "il2cpp_image_get_class") &&
   sym(object_get_class, "il2cpp_object_get_class") &&
   sym(class_get_name, "il2cpp_class_get_name") &&
   sym(class_get_namespace, "il2cpp_class_get_namespace") &&
   sym(class_get_parent, "il2cpp_class_get_parent") &&
   sym(class_get_fields, "il2cpp_class_get_fields") &&
   sym(field_get_name, "il2cpp_field_get_name") &&
   sym(field_get_offset, "il2cpp_field_get_offset") &&
   sym(field_get_flags, "il2cpp_field_get_flags") &&
   sym(field_get_type, "il2cpp_field_get_type") &&
   sym(type_get_type, "il2cpp_type_get_type") &&
   sym(class_from_type, "il2cpp_class_from_type") &&
   sym(class_value_size, "il2cpp_class_value_size");
  sym(type_get_name, "il2cpp_type_get_name");
  sym(mem_free, "il2cpp_free");
  return loaded;
 }
} smcIl2Cpp;

struct SmcClassSchema {
 bool checked = false;
 bool valid = false;
 void* smcClass = nullptr;
 int offBigList = -1;
 int offHashMap = -1;
 int offAvatarData = -1;
 int offAllBones = -1;
 int offBoneIdToIdx = -1;
 int offBaseBonePose = -1;
 int offAllMorphs = -1;
 int offPauseAutoBlink = -1;
 int offPauseEmotion = -1;
 int offMorphMappingNames = -1;
 bool morphWeightProbed = false;
 bool allMorphsFloatArray = false;
 int allMorphsWeightOff = -1;
} smcSchema;

struct SmcHookState {
 uint64_t handle = 0;
 Tick next = nullptr;
 bool ready = false;
} smcHook;

enum class SmcChannelId : int {
 MouthA = 0,
 MouthI = 1,
 MouthU = 2,
 MouthE = 3,
 MouthO = 4,
 EyeClose = 5,
 EyeSmile = 6,
 EyeAttack = 7,
 BrowAngry = 8,
 BrowSad = 9,
 BrowUp = 10,
 BrowDown = 11,
 Count = 12
};

struct SmcMorphSlice {
 int morphId = -1;
 int startIdx = -1;
 int count = 0;
 bool resolved = false;
};

struct SmcBilateralChannel {
 SmcMorphSlice targets[2]{};
 int targetCount = 0;
 bool Ready() const {
  if (targetCount <= 0) return false;
  for (int i = 0; i < targetCount; ++i) {
   if (!targets[i].resolved || targets[i].count <= 0) return false;
  }
  return true;
 }
};

struct SmcRuntimeBone {
 AhegaoTrackedBone state{};
 PoseMath::Vector3 refEuler{};
 bool hasRefEuler = false;
 AhegaoExpression::SmcBoneCategory category = AhegaoExpression::SmcBoneCategory::Other;
};

struct SmcCharacterBinding {
 static constexpr int kMaxFaceBones = 256;
 static constexpr int kMaxBoneIds = 512;

 void* core = nullptr;
 bool ready = false;
 bool vowelsReady = false;
 bool eyesReady = false;
 bool browsReady = false;
 bool pauseEmotionCaptured = false;
 bool origPauseEmotion = false;
 bool pauseBlinkCaptured = false;
 bool origPauseBlink = false;
 bool pausedEmotionActive = false;
 bool pausedBlinkActive = false;

 std::vector<SmcBoneDeltaEntry> entries;
 std::vector<SmcRuntimeBone> bones;
 std::array<int, kMaxBoneIds> boneIdToIdx{};
 std::array<SmcBilateralChannel, static_cast<size_t>(SmcChannelId::Count)> channels{};
};

// Pure POD SEH helpers (no C++ destructors in __try blocks).
bool SmcReadPointerAtRaw(const void* base, int offset, void** outPtr) {
 *outPtr = nullptr;
 if (!base || offset < 0) return false;
 __try {
  *outPtr = *reinterpret_cast<void* const*>( static_cast<const char*>(base) + offset );
  return true;
 } __except (EXCEPTION_EXECUTE_HANDLER) {
  *outPtr = nullptr;
  return false;
 }
}

bool SmcReadNativeArrayHeaderRaw(const void* base, int offset, const void** outBuf, int* outLen) {
 *outBuf = nullptr;
 *outLen = 0;
 if (!base || offset < 16) return false;
 __try {
  const char* p = static_cast<const char*>(base) + offset;
  *outBuf = *reinterpret_cast<const void* const*>(p);
  *outLen = *reinterpret_cast<const int32_t*>(p + 8);
  return *outBuf != nullptr && *outLen > 0;
 } __except (EXCEPTION_EXECUTE_HANDLER) {
  *outBuf = nullptr;
  *outLen = 0;
  return false;
 }
}

bool SmcCopyMemoryRaw(void* dst, const void* src, size_t bytes) {
 if (!dst || !src || bytes == 0) return false;
 __try {
  std::memcpy(dst, src, bytes);
  return true;
 } __except (EXCEPTION_EXECUTE_HANDLER) {
  return false;
 }
}

bool SmcReadManagedArrayRaw(const void* arr, void* const** outData, int* outLen, int maxLen) {
 *outData = nullptr;
 *outLen = 0;
 if (!arr) return false;
 __try {
  const int32_t len = *reinterpret_cast<const int32_t*>(static_cast<const char*>(arr) + 0x18);
  if (len <= 0 || len > maxLen) return false;
  *outData = reinterpret_cast<void* const*>(static_cast<const char*>(arr) + 0x20);
  *outLen = len;
  return true;
 } __except (EXCEPTION_EXECUTE_HANDLER) {
  *outData = nullptr;
  *outLen = 0;
  return false;
 }
}

bool SmcReadAsciiStringRaw(const void* strObj, char* buf, int bufSize) {
 if (!buf || bufSize <= 0) return false;
 buf[0] = '\0';
 if (!strObj) return false;
 __try {
  const int32_t len = *reinterpret_cast<const int32_t*>(static_cast<const char*>(strObj) + 0x10);
  if (len <= 0 || len > 512) return false;
  const wchar_t* chars = reinterpret_cast<const wchar_t*>(static_cast<const char*>(strObj) + 0x14);
  int j = 0;
  for (int i = 0; i < len && j < bufSize - 1; ++i) {
   buf[j++] = (chars[i] > 0 && chars[i] < 128) ? static_cast<char>(chars[i]) : '?';
  }
  buf[j] = '\0';
  return j > 0;
 } __except (EXCEPTION_EXECUTE_HANDLER) {
  buf[0] = '\0';
  return false;
 }
}

bool SmcReadBooleanRaw(const void* obj, int offset, bool* outVal) {
 if (!obj || offset < 16 || !outVal) return false;
 __try {
  const uint8_t raw = *reinterpret_cast<const uint8_t*>(static_cast<const char*>(obj) + offset);
  if (raw > 1) return false;
  *outVal = (raw != 0);
  return true;
 } __except (EXCEPTION_EXECUTE_HANDLER) {
  return false;
 }
}

bool SmcWriteBooleanRaw(void* obj, int offset, bool val) {
 if (!obj || offset < 16) return false;
 __try {
  *reinterpret_cast<uint8_t*>(static_cast<char*>(obj) + offset) = val ? 1u : 0u;
  return true;
 } __except (EXCEPTION_EXECUTE_HANDLER) {
  return false;
 }
}

struct SmcHashMapHeaderRaw {
 const SmcMorphMappingEntry* values = nullptr;
 const int32_t* keys = nullptr;
 const int32_t* next = nullptr;
 const int32_t* buckets = nullptr;
 int32_t keyCapacity = 0;
 int32_t bucketMask = 0;
 int32_t allocLen = 0;
};

bool SmcReadHashMapHeaderRaw(const void* smcCore, int offHashMap, SmcHashMapHeaderRaw* out) {
 *out = {};
 if (!smcCore || offHashMap < 16) return false;
 __try {
  const void* hmBuf = *reinterpret_cast<const void* const*>(static_cast<const char*>(smcCore) + offHashMap);
  if (!hmBuf) return false;
  const int32_t* hm = static_cast<const int32_t*>(hmBuf);
  const int32_t keyCap = hm[8];
  const int32_t bucketMask = hm[9];
  const int32_t allocLen = hm[10];
  if (keyCap <= 0 || keyCap > 1024 || bucketMask <= 0 || allocLen <= 0 || allocLen > keyCap) return false;
  if ((bucketMask & (bucketMask + 1)) != 0) return false;
  const char* values = *reinterpret_cast<const char* const*>(&hm[0]);
  const int32_t* keys = *reinterpret_cast<const int32_t* const*>(&hm[2]);
  const int32_t* next = *reinterpret_cast<const int32_t* const*>(&hm[4]);
  const int32_t* buckets = *reinterpret_cast<const int32_t* const*>(&hm[6]);
  if (!values || !keys || !next || !buckets) return false;
  if (reinterpret_cast<uintptr_t>(keys) < reinterpret_cast<uintptr_t>(values) + static_cast<size_t>(keyCap) * sizeof(SmcMorphMappingEntry)) {
   return false;
  }
  out->values = reinterpret_cast<const SmcMorphMappingEntry*>(values);
  out->keys = keys;
  out->next = next;
  out->buckets = buckets;
  out->keyCapacity = keyCap;
  out->bucketMask = bucketMask;
  out->allocLen = allocLen;
  return true;
 } __except (EXCEPTION_EXECUTE_HANDLER) {
  *out = {};
  return false;
 }
}

bool SmcLookupHashRaw(const SmcHashMapHeaderRaw& hm, int32_t targetHash, SmcMorphMappingEntry* outEntry) {
 __try {
  const uint32_t bucket = static_cast<uint32_t>(targetHash) & static_cast<uint32_t>(hm.bucketMask);
  int32_t idx = hm.buckets[bucket];
  int depth = 0;
  while (idx >= 0 && idx < hm.keyCapacity && depth < 128) {
   if (hm.keys[idx] == targetHash) {
    *outEntry = hm.values[idx];
    return true;
   }
   idx = hm.next[idx];
   ++depth;
  }
  return false;
 } __except (EXCEPTION_EXECUTE_HANDLER) {
  return false;
 }
}

bool SmcReadMappingEntryAtRaw(const SmcHashMapHeaderRaw& hm, int idx, int32_t* outHash, SmcMorphMappingEntry* outEntry) {
 if (idx < 0 || idx >= hm.allocLen || idx >= hm.keyCapacity) return false;
 __try {
  *outHash = hm.keys[idx];
  *outEntry = hm.values[idx];
  return true;
 } __except (EXCEPTION_EXECUTE_HANDLER) {
  return false;
 }
}

bool SmcReadLiveMorphWeightRaw(const void* smcCore, int offAllMorphs, bool isFloatArray, int elemFloatOff, int morphId, float* outWeight) {
 *outWeight = 0.f;
 if (!smcCore || offAllMorphs < 16 || morphId < 0) return false;
 __try {
  const void* am = *reinterpret_cast<const void* const*>(static_cast<const char*>(smcCore) + offAllMorphs);
  if (!am) return false;
  const int32_t len = *reinterpret_cast<const int32_t*>(static_cast<const char*>(am) + 0x18);
  if (morphId >= len || len <= 0 || len > 4096) return false;
  float v = 0.f;
  if (isFloatArray) {
   v = reinterpret_cast<const float*>(static_cast<const char*>(am) + 0x20)[morphId];
  } else {
   if (elemFloatOff < 0x10 || elemFloatOff > 0x80) return false;
   const void* elem = *reinterpret_cast<const void* const*>(static_cast<const char*>(am) + 0x20 + static_cast<size_t>(morphId) * sizeof(void*));
   if (!elem) return false;
   v = *reinterpret_cast<const float*>(static_cast<const char*>(elem) + elemFloatOff);
  }
  if (!std::isfinite(v) || v < -0.05f || v > 1.5f) return false;
  *outWeight = std::clamp(v, 0.f, 1.f);
  return true;
 } __except (EXCEPTION_EXECUTE_HANDLER) {
  *outWeight = 0.f;
  return false;
 }
}

void* SmcFindClassInLoadedAssemblies(const char* wantedNs, const char* wantedName) {
 if (!smcIl2Cpp.EnsureLoaded()) return nullptr;
 void* domain = smcIl2Cpp.domain_get();
 if (!domain) return nullptr;
 size_t asmCount = 0;
 void** asms = smcIl2Cpp.domain_get_assemblies(domain, &asmCount);
 if (!asms) return nullptr;
 for (size_t i = 0; i < asmCount; ++i) {
  void* img = smcIl2Cpp.assembly_get_image(asms[i]);
  if (!img) continue;
  const size_t clsCount = smcIl2Cpp.image_get_class_count(img);
  for (size_t j = 0; j < clsCount; ++j) {
   void* k = smcIl2Cpp.image_get_class(img, j);
   if (!k) continue;
   const char* cn = smcIl2Cpp.class_get_name(k);
   if (!cn || std::strcmp(cn, wantedName) != 0) continue;
   const char* ns = smcIl2Cpp.class_get_namespace(k);
   if (std::strcmp(ns ? ns : "", wantedNs) == 0) return k;
  }
 }
 return nullptr;
}

bool SmcTypeMatchesClass(void* il2cppType, const char* space, const char* name) {
 if (!il2cppType || !smcIl2Cpp.loaded) return false;
 void* k = smcIl2Cpp.class_from_type(il2cppType);
 if (!k) return false;
 const char* cn = smcIl2Cpp.class_get_name(k);
 const char* ns = smcIl2Cpp.class_get_namespace(k);
 return cn && ns && std::strcmp(cn, name) == 0 && std::strcmp(ns, space) == 0;
}

bool EnsureSmcSchemaValidated() {
 if (smcSchema.checked) return smcSchema.valid;
 smcSchema.checked = true;
 if (sizeof(void*) != 8 || !smcIl2Cpp.EnsureLoaded()) return false;

 void* smcCls = SmcFindClassInLoadedAssemblies("Beyond.Gameplay.View.SkeletalMorph", "SkeletalMorphCore");
 if (!smcCls) smcCls = SmcFindClassInLoadedAssemblies("Beyond.Gameplay.View", "SkeletalMorphCore");
 if (!smcCls) smcCls = SmcFindClassInLoadedAssemblies("Beyond.Gameplay.Core", "SkeletalMorphCore");
 if (!smcCls) {
  Log("Expression SMC: SkeletalMorphCore class not found; using bone-space fallback");
  return false;
 }

 void* boneDataCls = SmcFindClassInLoadedAssemblies("Beyond.Gameplay.Core", "FSkeletalMorphBoneData");
 void* mapDataCls = SmcFindClassInLoadedAssemblies("Beyond.Gameplay.Core", "FSkeletalMorphMappingData");
 if (!boneDataCls || !mapDataCls) {
  Log("Expression SMC: native struct classes missing; using bone-space fallback");
  return false;
 }

 auto checkValueField = [](void* klass, const char* fieldName, size_t expectedOff, const char* ns, const char* typeName) {
  void* it = nullptr;
  while (void* f = smcIl2Cpp.class_get_fields(klass, &it)) {
   const char* fn = smcIl2Cpp.field_get_name(f);
   if (!fn || std::strcmp(fn, fieldName) != 0) continue;
   return smcIl2Cpp.field_get_offset(f) == expectedOff + 16 &&
          SmcTypeMatchesClass(smcIl2Cpp.field_get_type(f), ns, typeName);
  }
  return false;
 };

 uint32_t align = 0;
 const bool boneLayoutOk =
  smcIl2Cpp.class_value_size(boneDataCls, &align) == static_cast<int32_t>(sizeof(SmcBoneDeltaEntry)) &&
  checkValueField(boneDataCls, "boneNameHash", 0, "System", "Int32") &&
  checkValueField(boneDataCls, "boneID", 4, "System", "Int32") &&
  checkValueField(boneDataCls, "position", 8, "UnityEngine", "Vector3") &&
  checkValueField(boneDataCls, "rotation", 20, "UnityEngine", "Vector3") &&
  checkValueField(boneDataCls, "scale", 32, "UnityEngine", "Vector3");

 const bool mapLayoutOk =
  smcIl2Cpp.class_value_size(mapDataCls, &align) == static_cast<int32_t>(sizeof(SmcMorphMappingEntry)) &&
  checkValueField(mapDataCls, "id", 0, "System", "Int32") &&
  checkValueField(mapDataCls, "nameHash", 4, "System", "Int32") &&
  checkValueField(mapDataCls, "boneOffset", 16, "System", "Int32") &&
  checkValueField(mapDataCls, "boneLen", 20, "System", "Int32");

 if (!boneLayoutOk || !mapLayoutOk) {
  Log("Expression SMC: native struct layout mismatch; using bone-space fallback");
  return false;
 }

 auto findInstanceFieldOffset = [&](void* klass, const char* name, bool requireBoolean = false) -> int {
  void* cur = klass;
  for (int depth = 0; cur && depth < 12; ++depth, cur = smcIl2Cpp.class_get_parent(cur)) {
   void* it = nullptr;
   while (void* f = smcIl2Cpp.class_get_fields(cur, &it)) {
    const char* fn = smcIl2Cpp.field_get_name(f);
    if (!fn || std::strcmp(fn, name) != 0) continue;
    if (smcIl2Cpp.field_get_flags(f) & 0x10) return -1;
    if (requireBoolean && smcIl2Cpp.type_get_type(smcIl2Cpp.field_get_type(f)) != 2) return -1;
    const size_t off = smcIl2Cpp.field_get_offset(f);
    return (off >= 16 && off < 4096) ? static_cast<int>(off) : -1;
   }
  }
  return -1;
 };

 smcSchema.smcClass = smcCls;
 smcSchema.offBigList = findInstanceFieldOffset(smcCls, "m_morphNameHashToMorphDataBoneBigList");
 smcSchema.offHashMap = findInstanceFieldOffset(smcCls, "m_morphNameHashToMorphData");
 smcSchema.offAvatarData = findInstanceFieldOffset(smcCls, "m_avatarData");
 if (smcSchema.offAvatarData < 0) smcSchema.offAvatarData = findInstanceFieldOffset(smcCls, "morphData");
 smcSchema.offAllBones = findInstanceFieldOffset(smcCls, "m_allBonesTransforms");
 smcSchema.offBoneIdToIdx = findInstanceFieldOffset(smcCls, "m_boneIDToIdx");
 smcSchema.offBaseBonePose = findInstanceFieldOffset(smcCls, "m_baseBonePose");
 smcSchema.offAllMorphs = findInstanceFieldOffset(smcCls, "m_allMorphs");
 smcSchema.offPauseAutoBlink = findInstanceFieldOffset(smcCls, "m_pauseEmotionAutoBlink", true);
 smcSchema.offPauseEmotion = findInstanceFieldOffset(smcCls, "m_pauseEmotion", true);

 smcSchema.valid =
  smcSchema.offBigList >= 16 &&
  smcSchema.offHashMap >= 16 &&
  smcSchema.offAllBones >= 16 &&
  smcSchema.offBoneIdToIdx >= 16;

 Log("Expression SMC schema: valid=" + std::to_string(smcSchema.valid) +
     " bigList=" + std::to_string(smcSchema.offBigList) +
     " hashMap=" + std::to_string(smcSchema.offHashMap) +
     " bones=" + std::to_string(smcSchema.offAllBones) +
     " boneMap=" + std::to_string(smcSchema.offBoneIdToIdx) +
     " basePose=" + std::to_string(smcSchema.offBaseBonePose) +
     " pauseEmo=" + std::to_string(smcSchema.offPauseEmotion) +
     " pauseBlink=" + std::to_string(smcSchema.offPauseAutoBlink));
 return smcSchema.valid;
}

void ProbeSmcLiveMorphWeightLayout(void* smcCore) {
 if (smcSchema.morphWeightProbed || !smcCore || smcSchema.offAllMorphs < 16 || !smcIl2Cpp.loaded) return;
 smcSchema.morphWeightProbed = true;
 void* am = nullptr;
 if (!SmcReadPointerAtRaw(smcCore, smcSchema.offAllMorphs, &am) || !am) return;
 void* const* elems = nullptr;
 int len = 0;
 if (!SmcReadManagedArrayRaw(am, &elems, &len, 4096)) return;
 void* amCls = smcIl2Cpp.object_get_class(am);
 const char* amName = amCls ? smcIl2Cpp.class_get_name(amCls) : nullptr;
 if (amName && (std::strstr(amName, "Single") || std::strstr(amName, "Float"))) {
  smcSchema.allMorphsFloatArray = true;
  return;
 }
 void* elem0 = nullptr;
 if (!SmcCopyMemoryRaw(&elem0, elems, sizeof(void*)) || !elem0) return;
 void* elemCls = smcIl2Cpp.object_get_class(elem0);
 if (!elemCls) return;
 void* it = nullptr;
 int firstFloat = -1;
 while (void* f = smcIl2Cpp.class_get_fields(elemCls, &it)) {
  if (smcIl2Cpp.field_get_flags(f) & 0x10) continue;
  const int fo = static_cast<int>(smcIl2Cpp.field_get_offset(f));
  if (fo < 0x10 || fo > 0x80) continue;
  void* ft = smcIl2Cpp.field_get_type(f);
  if (!ft || smcIl2Cpp.type_get_type(ft) != 0x0c) continue; // IL2CPP_TYPE_R4 (float)
  if (firstFloat < 0) firstFloat = fo;
  const char* fn = smcIl2Cpp.field_get_name(f);
  if (fn && (std::strstr(fn, "weight") || std::strstr(fn, "Weight") || std::strstr(fn, "value") || std::strstr(fn, "Value"))) {
   smcSchema.allMorphsWeightOff = fo;
  }
 }
 if (smcSchema.allMorphsWeightOff < 0) smcSchema.allMorphsWeightOff = firstFloat;
}

int CountSmcBoneOverlap(void* smcCore, const std::set<void*>& headBones) {
 if (!smcCore || headBones.empty() || !EnsureSmcSchemaValidated()) return 0;
 void* arr = nullptr;
 if (!SmcReadPointerAtRaw(smcCore, smcSchema.offAllBones, &arr) || !arr) return 0;
 void* const* rawBones = nullptr;
 int count = 0;
 if (!SmcReadManagedArrayRaw(arr, &rawBones, &count, SmcCharacterBinding::kMaxFaceBones)) return 0;
 int hits = 0;
 for (int i = 0; i < count; ++i) {
  void* b = nullptr;
  if (SmcCopyMemoryRaw(&b, &rawBones[i], sizeof(void*)) && b && headBones.contains(b)) {
   ++hits;
  }
 }
 return hits;
}

void RestoreSmcAutomationFlags(SmcCharacterBinding& smc) {
 if (smc.core) {
  if (smc.pausedEmotionActive && smc.pauseEmotionCaptured && smcSchema.offPauseEmotion >= 16) {
   SmcWriteBooleanRaw(smc.core, smcSchema.offPauseEmotion, smc.origPauseEmotion);
  }
  if (smc.pausedBlinkActive && smc.pauseBlinkCaptured && smcSchema.offPauseAutoBlink >= 16) {
   SmcWriteBooleanRaw(smc.core, smcSchema.offPauseAutoBlink, smc.origPauseBlink);
  }
 }
 smc.pausedEmotionActive = false;
 smc.pausedBlinkActive = false;
}

bool TryBindSmcCoreData(SmcCharacterBinding& smc, Pins& pins, const std::string& targetId) {
 if (!smc.core || !EnsureSmcSchemaValidated()) return false;
 if (smc.ready) return true;

 // 1. Read m_allBonesTransforms
 void* bonesArr = nullptr;
 if (!SmcReadPointerAtRaw(smc.core, smcSchema.offAllBones, &bonesArr) || !bonesArr) return false;
 void* const* rawBones = nullptr;
 int boneCount = 0;
 if (!SmcReadManagedArrayRaw(bonesArr, &rawBones, &boneCount, SmcCharacterBinding::kMaxFaceBones)) return false;

 // 2. Read m_morphNameHashToMorphDataBoneBigList (static morph delta entries)
 const void* bigBuf = nullptr;
 int bigLen = 0;
 constexpr int kMaxEntries = (8 * 1024 * 1024) / static_cast<int>(sizeof(SmcBoneDeltaEntry));
 if (!SmcReadNativeArrayHeaderRaw(smc.core, smcSchema.offBigList, &bigBuf, &bigLen) || bigLen <= 0 || bigLen > kMaxEntries) {
  return false;
 }

 // 3. Read m_boneIDToIdx (avatar bone ID -> index in m_allBonesTransforms)
 const void* idMapBuf = nullptr;
 int idMapLen = 0;
 if (!SmcReadNativeArrayHeaderRaw(smc.core, smcSchema.offBoneIdToIdx, &idMapBuf, &idMapLen) ||
     idMapLen <= 0 || idMapLen > SmcCharacterBinding::kMaxBoneIds) {
  return false;
 }
 smc.boneIdToIdx.fill(-1);
 std::vector<int32_t> rawIdMap(static_cast<size_t>(idMapLen), -1);
 if (!SmcCopyMemoryRaw(rawIdMap.data(), idMapBuf, rawIdMap.size() * sizeof(int32_t))) return false;
 int mappedBones = 0;
 for (int i = 0; i < idMapLen; ++i) {
  if (rawIdMap[i] >= 0 && rawIdMap[i] < boneCount) {
   smc.boneIdToIdx[static_cast<size_t>(i)] = rawIdMap[i];
   ++mappedBones;
  }
 }
 if (mappedBones <= 0) return false;

 // 4. Copy static morph delta entries
 smc.entries.resize(static_cast<size_t>(bigLen));
 if (!SmcCopyMemoryRaw(smc.entries.data(), bigBuf, smc.entries.size() * sizeof(SmcBoneDeltaEntry))) {
  smc.entries.clear();
  return false;
 }

 // 5. Build bone list + optional Maya Euler baseline from m_baseBonePose
 std::vector<SmcNativeBasePose> basePoses;
 if (smcSchema.offBaseBonePose >= 16) {
  const void* basePoseBuf = nullptr;
  int basePoseLen = 0;
  if (SmcReadNativeArrayHeaderRaw(smc.core, smcSchema.offBaseBonePose, &basePoseBuf, &basePoseLen) && basePoseLen == boneCount) {
   basePoses.resize(static_cast<size_t>(boneCount));
   if (!SmcCopyMemoryRaw(basePoses.data(), basePoseBuf, basePoses.size() * sizeof(SmcNativeBasePose))) {
    basePoses.clear();
   }
  }
 }

 smc.bones.clear();
 smc.bones.resize(static_cast<size_t>(boneCount));
 for (int i = 0; i < boneCount; ++i) {
  void* tr = nullptr;
  if (!SmcCopyMemoryRaw(&tr, &rawBones[i], sizeof(void*)) || !Living(tr)) continue;
  void* pinnedTr = pins.Keep(tr);
  if (!pinnedTr) continue;
  auto& slot = smc.bones[static_cast<size_t>(i)];
  slot.state.bone = pinnedTr;
  slot.category = AhegaoExpression::ClassifySmcBoneCategory(ObjectName(pinnedTr));
  if (i < static_cast<int>(basePoses.size())) {
   const auto& bp = basePoses[static_cast<size_t>(i)];
   if (PoseMath::Finite(bp.euler) && AhegaoExpression::Length(bp.euler) < 10000.f) {
    slot.refEuler = bp.euler;
    slot.hasRefEuler = true;
   }
  }
 }

 // 6. Resolve vowels (A/I/U/E/O) and extra eye/brow morphs from NativeHashMap + AvatarData.morphMappingNames
 SmcHashMapHeaderRaw hm{};
 if (!SmcReadHashMapHeaderRaw(smc.core, smcSchema.offHashMap, &hm)) {
  smc.entries.clear();
  smc.bones.clear();
  return false;
 }

 for (auto& ch : smc.channels) ch = {};

 struct VowelDef { SmcChannelId id; const char* name; int32_t hash; };
 constexpr VowelDef kVowels[5]{
  {SmcChannelId::MouthA, "A", 299073642},
  {SmcChannelId::MouthI, "I", 1271943943},
  {SmcChannelId::MouthU, "U", 1701661734},
  {SmcChannelId::MouthE, "E", -781522180},
  {SmcChannelId::MouthO, "O", -348812070},
 };

 auto validSlice = [&](const SmcMorphMappingEntry& e) {
  return e.boneOffset >= 0 && e.boneLen > 0 && e.boneLen <= 512 && e.boneOffset + e.boneLen <= bigLen;
 };

 int resolvedVowels = 0;
 for (const auto& vd : kVowels) {
  SmcMorphMappingEntry entry{};
  if (SmcLookupHashRaw(hm, vd.hash, &entry) && validSlice(entry)) {
   auto& ch = smc.channels[static_cast<size_t>(vd.id)];
   ch.targetCount = 1;
   ch.targets[0] = {entry.id, entry.boneOffset, entry.boneLen, true};
   ++resolvedVowels;
  }
 }

 struct ExtraDef { SmcChannelId id; const char* leftName; const char* rightName; };
 constexpr ExtraDef kExtras[7]{
  {SmcChannelId::EyeClose,  "eye_thinkcloseeyes_a_L_ctrl", "eye_thinkcloseeyes_a_R_ctrl"},
  {SmcChannelId::EyeSmile,  "eye_relax_a_L_ctrl",          "eye_relax_a_R_ctrl"},
  {SmcChannelId::EyeAttack, "eye_attack_a_L_ctrl",         "eye_attack_a_R_ctrl"},
  {SmcChannelId::BrowAngry, "brow_attack_a_L_ctrl",        "brow_attack_a_R_ctrl"},
  {SmcChannelId::BrowSad,   "brow_relax_a_L_ctrl",         "brow_relax_a_R_ctrl"},
  {SmcChannelId::BrowUp,    "brow_offset_u_L_ctrl",        "brow_offset_u_R_ctrl"},
  {SmcChannelId::BrowDown,  "brow_offset_d_L_ctrl",        "brow_offset_d_R_ctrl"},
 };
 for (const auto& ed : kExtras) {
  smc.channels[static_cast<size_t>(ed.id)].targetCount = 2;
 }

 if (smcSchema.offAvatarData >= 16) {
  void* avatarData = nullptr;
  if (SmcReadPointerAtRaw(smc.core, smcSchema.offAvatarData, &avatarData) && avatarData) {
   if (smcSchema.offMorphMappingNames < 0) {
    void* adCls = smcIl2Cpp.object_get_class(avatarData);
    void* it = nullptr;
    while (adCls && (it != nullptr || true)) {
     void* f = smcIl2Cpp.class_get_fields(adCls, &it);
     if (!f) break;
     const char* fn = smcIl2Cpp.field_get_name(f);
     if (fn && std::strcmp(fn, "morphMappingNames") == 0) {
      smcSchema.offMorphMappingNames = static_cast<int>(smcIl2Cpp.field_get_offset(f));
      break;
     }
    }
   }
   void* nameArr = nullptr;
   void* const* namePtrs = nullptr;
   int nameLen = 0;
   if (smcSchema.offMorphMappingNames >= 16 &&
       SmcReadPointerAtRaw(avatarData, smcSchema.offMorphMappingNames, &nameArr) &&
       SmcReadManagedArrayRaw(nameArr, &namePtrs, &nameLen, 1024)) {
    for (int eIdx = 0; eIdx < hm.allocLen && eIdx < hm.keyCapacity; ++eIdx) {
     int32_t keyHash = 0;
     SmcMorphMappingEntry entry{};
     if (!SmcReadMappingEntryAtRaw(hm, eIdx, &keyHash, &entry) || !validSlice(entry)) continue;
     if (entry.id < 0 || entry.id >= nameLen) continue;
     void* strObj = nullptr;
     char mName[128]{};
     if (!SmcCopyMemoryRaw(&strObj, &namePtrs[entry.id], sizeof(void*)) ||
         !SmcReadAsciiStringRaw(strObj, mName, sizeof(mName))) {
      continue;
     }
     for (const auto& vd : kVowels) {
      auto& ch = smc.channels[static_cast<size_t>(vd.id)];
      if (!ch.Ready() && _stricmp(mName, vd.name) == 0) {
       ch.targetCount = 1;
       ch.targets[0] = {entry.id, entry.boneOffset, entry.boneLen, true};
       ++resolvedVowels;
      }
     }
     for (const auto& ed : kExtras) {
      auto& ch = smc.channels[static_cast<size_t>(ed.id)];
      if (!ch.targets[0].resolved && std::strcmp(mName, ed.leftName) == 0) {
       ch.targets[0] = {entry.id, entry.boneOffset, entry.boneLen, true};
      } else if (!ch.targets[1].resolved && std::strcmp(mName, ed.rightName) == 0) {
       ch.targets[1] = {entry.id, entry.boneOffset, entry.boneLen, true};
      }
     }
    }
   }
  }
 }

 ProbeSmcLiveMorphWeightLayout(smc.core);

 int readyEyes = 0, readyBrows = 0;
 for (auto id : {SmcChannelId::EyeClose, SmcChannelId::EyeSmile, SmcChannelId::EyeAttack}) {
  if (smc.channels[static_cast<size_t>(id)].Ready()) ++readyEyes;
 }
 for (auto id : {SmcChannelId::BrowAngry, SmcChannelId::BrowSad, SmcChannelId::BrowUp, SmcChannelId::BrowDown}) {
  if (smc.channels[static_cast<size_t>(id)].Ready()) ++readyBrows;
 }

 smc.vowelsReady = resolvedVowels >= 3;
 smc.eyesReady = smc.channels[static_cast<size_t>(SmcChannelId::EyeClose)].Ready();
 smc.browsReady = readyBrows >= 2;
 smc.ready = smc.vowelsReady || smc.eyesReady || smc.browsReady;

 Log("Expression SMC bound: " + targetId +
     " bones=" + std::to_string(boneCount) +
     " mapped=" + std::to_string(mappedBones) +
     " entries=" + std::to_string(bigLen) +
     " vowels=" + std::to_string(resolvedVowels) + "/5" +
     " eyes=" + std::to_string(readyEyes) + "/3" +
     " brows=" + std::to_string(readyBrows) + "/4");
 return smc.ready;
}

void ScanComponentsForSmcCore(void* model, const std::set<void*>& headBones, SmcCharacterBinding& smc, Pins& pins, const std::string& targetId) {
 if (smc.core || !Living(model) || !componentClass.type_object || !EnsureSmcSchemaValidated()) return;
 bool includeInactive = true;
 void* compArgs[]{componentClass.type_object, &includeInactive};
 void* comps = pins.Keep(Call(Components, model, compArgs));
 if (!comps) return;
 int zero = 0, cCount = 0;
 void* lenArgs[]{&zero};
 if (!Value(Length, comps, cCount, lenArgs) || cCount <= 0 || cCount > 512) return;

 for (int i = 0; i < cCount && !smc.core; ++i) {
  void* itemArgs[]{&i};
  void* comp = Call(Item, comps, itemArgs);
  if (!Living(comp)) continue;
  void* curCls = smcIl2Cpp.object_get_class(comp);
  for (int depth = 0; curCls && depth < 5 && !smc.core; ++depth, curCls = smcIl2Cpp.class_get_parent(curCls)) {
   const char* ns = smcIl2Cpp.class_get_namespace(curCls);
   if (ns && (std::strncmp(ns, "UnityEngine", 11) == 0 || std::strncmp(ns, "System", 6) == 0)) break;
   void* it = nullptr;
   while (void* f = smcIl2Cpp.class_get_fields(curCls, &it)) {
    if (smcIl2Cpp.field_get_flags(f) & 0x10) continue;
    void* ft = smcIl2Cpp.field_get_type(f);
    void* fk = ft ? smcIl2Cpp.class_from_type(ft) : nullptr;
    if (fk != smcSchema.smcClass) continue;
    const int off = static_cast<int>(smcIl2Cpp.field_get_offset(f));
    void* candidate = nullptr;
    if (off >= 16 && SmcReadPointerAtRaw(comp, off, &candidate) && candidate &&
        CountSmcBoneOverlap(candidate, headBones) >= 3) {
     smc.core = pins.Keep(candidate);
     if (smc.core) TryBindSmcCoreData(smc, pins, targetId);
     break;
    }
   }
  }
 }
}
