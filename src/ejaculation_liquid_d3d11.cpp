#include "ejaculation_liquid_d3d11.h"
#include <windows.h>
#include <d3d11.h>
#include <d3dcompiler.h>
#include <algorithm>
#include <atomic>
#include <cstring>
#include <filesystem>
#include <mutex>
#include <vector>

namespace EaiLiquidD3D {
namespace {

using D3D11CreateDeviceFn = HRESULT(WINAPI*)(
 IDXGIAdapter*, D3D_DRIVER_TYPE, HMODULE, UINT, const D3D_FEATURE_LEVEL*, UINT, UINT,
 ID3D11Device**, D3D_FEATURE_LEVEL*, ID3D11DeviceContext**);
using D3DCompileFn = HRESULT(WINAPI*)(
 LPCVOID, SIZE_T, LPCSTR, const D3D_SHADER_MACRO*, ID3DInclude*, LPCSTR, LPCSTR,
 UINT, UINT, ID3DBlob**, ID3DBlob**);
using DrawIndexedFn = void(STDMETHODCALLTYPE*)(ID3D11DeviceContext*, UINT, UINT, INT);
using DrawIndexedInstancedFn = void(STDMETHODCALLTYPE*)(ID3D11DeviceContext*, UINT, UINT, UINT, INT, UINT);

struct alignas(16) LiquidCBData {
 float viewProj[16]{};
 float camPos[4]{};   // xyz = camera world pos, w = 1.0
 float lightDir[4]{}; // xyz = normalized key light dir, w = hdrBoost
};

// Stylized Anime Translucent Glossy Viscous Liquid Shader (HLSL 5.0):
// - True alpha-blended translucency (thin stretched tendrils clearer ~0.42, thick blobs creamier ~0.78)
// - Bright creamy Fresnel meniscus rim (thick luminous milky-white silhouette edge)
// - Dual-lobe glossy anime wet specular highlights (razor-sharp wet shine + soft broad glaze)
// - Soft warm-ivory to cool-milk cel-wrap shading with subsurface glow (ZERO matte gray or chrome metal!)
constexpr const char* kLiquidVsHlsl = R"(
cbuffer LiquidCB : register(b0) {
 column_major float4x4 gViewProj;
 float4 gCamPos;
 float4 gLightDir;
};

struct VSIn {
 float3 pos   : POSITION;
 float3 norm  : NORMAL;
 float2 param : TEXCOORD0;
};

struct VSOut {
 float4 svPos    : SV_POSITION;
 float3 worldPos : TEXCOORD0;
 float3 worldNrm : TEXCOORD1;
 float2 param    : TEXCOORD2;
};

VSOut VSMain(VSIn i) {
 VSOut o;
 o.svPos = mul(gViewProj, float4(i.pos, 1.0));
 o.worldPos = i.pos;
 o.worldNrm = i.norm;
 o.param = i.param;
 return o;
}
)";

constexpr const char* kLiquidPsHlsl = R"(
cbuffer LiquidCB : register(b0) {
 column_major float4x4 gViewProj;
 float4 gCamPos;
 float4 gLightDir;
};

struct VSOut {
 float4 svPos    : SV_POSITION;
 float3 worldPos : TEXCOORD0;
 float3 worldNrm : TEXCOORD1;
 float2 param    : TEXCOORD2;
};

float4 PSMain(VSOut i) : SV_TARGET {
 float3 N = normalize(i.worldNrm);
 float3 V = normalize(gCamPos.xyz - i.worldPos);
 if (dot(N, V) < 0.0) N = -N;

 float3 L = normalize(gLightDir.xyz);
 float3 H = normalize(L + V);
 // Secondary studio-fill wet reflection light slightly above & left of camera so droplets ALWAYS gleam!
 float3 L2 = normalize(V * 0.62 + float3(0.28, 0.74, 0.0));
 float3 H2 = normalize(L2 + V);

 float NdotV  = saturate(dot(N, V));
 float NdotL  = dot(N, L) * 0.5 + 0.5;
 float NdotH  = saturate(dot(N, H));
 float NdotH2 = saturate(dot(N, H2));

 float thickness = saturate(i.param.x);
 float fade      = saturate(i.param.y);

 // 1. Linear HDR anime creamy milky-white body (warm ivory highlight -> cool-milky translucent shade)
 //    Calibrated for Endfield's linear HDR Forward RT -> ACES Filmic Tonemapping + Bloom!
 float3 litCream  = float3(1.22, 1.18, 1.08);
 float3 shadeMilk = float3(0.46, 0.50, 0.58);
 float wrapTone   = smoothstep(0.18, 0.80, NdotL);
 float3 bodyColor = lerp(shadeMilk, litCream, wrapTone);

 // Subtle subsurface cream translucency in thin & mid-angle regions
 float sss = pow(saturate(1.0 - NdotV), 1.35) * (1.0 - thickness * 0.42);
 bodyColor += float3(0.26, 0.24, 0.19) * sss;

 // 2. Thick glossy Fresnel meniscus rim (signature wet gel/cum luminous white silhouette border!)
 float fresnel = pow(saturate(1.0 - NdotV), 2.0);
 float3 rimColor = float3(1.95, 1.92, 1.84);
 bodyColor = lerp(bodyColor, rimColor, fresnel * 0.78);

 // 3. Sharp glossy anime wet specular highlights (crisp paint-like shine + soft wet glaze + HDR gleam)
 float sharpSpec1 = smoothstep(0.922, 0.966, NdotH);
 float sharpSpec2 = smoothstep(0.932, 0.978, NdotH2) * 0.88;
 float broadSheen = pow(max(NdotH, NdotH2), 32.0) * 0.28;
 float spec = saturate(max(sharpSpec1, sharpSpec2) + broadSheen);
 float3 finalRgb = (bodyColor + float3(3.20, 3.18, 3.10) * spec) * gLightDir.w;

 // 4. True translucent alpha (~60% opacity): silky see-through body with glossy Fresnel rim & wet highlights
 float baseAlpha = lerp(0.36, 0.58, thickness);
 float finalAlpha = clamp(baseAlpha + fresnel * 0.16 + max(sharpSpec1, sharpSpec2) * 0.22, 0.0, 0.74) * fade;
 return float4(finalRgb, finalAlpha);
}
)";

struct HookSlot {
 void* target = nullptr;
 uint64_t handle = 0;
};

struct LiquidGpuResources {
 ID3D11Device* device = nullptr;
 ID3D11VertexShader* vs = nullptr;
 ID3D11PixelShader* ps = nullptr;
 ID3D11InputLayout* il = nullptr;
 ID3D11Buffer* cb = nullptr;
 ID3D11Buffer* vb = nullptr;
 ID3D11Buffer* ib = nullptr;
 size_t vbCapacity = 0;
 size_t ibCapacity = 0;
 ID3D11BlendState* blendAlpha = nullptr;
 ID3D11DepthStencilState* dssRevZ = nullptr;
 ID3D11DepthStencilState* dssStdZ = nullptr;
 ID3D11RasterizerState* rsFrontCCW = nullptr;
 ID3D11RasterizerState* rsFrontCW = nullptr;
 bool initFailed = false;

 void Release() {
  if (vs) { vs->Release(); vs = nullptr; }
  if (ps) { ps->Release(); ps = nullptr; }
  if (il) { il->Release(); il = nullptr; }
  if (cb) { cb->Release(); cb = nullptr; }
  if (vb) { vb->Release(); vb = nullptr; }
  if (ib) { ib->Release(); ib = nullptr; }
  if (blendAlpha) { blendAlpha->Release(); blendAlpha = nullptr; }
  if (dssRevZ) { dssRevZ->Release(); dssRevZ = nullptr; }
  if (dssStdZ) { dssStdZ->Release(); dssStdZ = nullptr; }
  if (rsFrontCCW) { rsFrontCCW->Release(); rsFrontCCW = nullptr; }
  if (rsFrontCW) { rsFrontCW->Release(); rsFrontCW = nullptr; }
  if (device) { device->Release(); device = nullptr; }
  vbCapacity = 0;
  ibCapacity = 0;
  initFailed = false;
 }
};

struct State {
 const BE_ThirdPartyHostV1* host = nullptr;
 std::string moduleId;
 bool hookReady = false;

 HookSlot drawImm{};
 HookSlot drawDef{};
 HookSlot drawInstImm{};
 HookSlot drawInstDef{};
 DrawIndexedFn origDrawImm = nullptr;
 DrawIndexedFn origDrawDef = nullptr;
 DrawIndexedInstancedFn origDrawInstImm = nullptr;
 DrawIndexedInstancedFn origDrawInstDef = nullptr;

 std::atomic_bool active{false};
 std::atomic<uint32_t> markerIndexCount{0};
 std::atomic<uint32_t> eyeDrawToggle{0};

 std::mutex markerMutex;
 ID3D11ShaderResourceView* markerSrv = nullptr;
 ID3D11Resource* markerRes = nullptr;

 std::mutex frameMutex;
 EjaculationLiquid::FluidMeshData mesh;
 CameraSnapshot mainCam{};
 CameraSnapshot eyeCam[2]{};
 uint32_t vrEyeW = 0;
 uint32_t vrEyeH = 0;
 PoseMath::Vector3 lightDir{0.35f, 0.85f, 0.38f};

 std::mutex gpuMutex;
 LiquidGpuResources gpu{};

 std::atomic<uint64_t> drawsRendered{0};
 std::atomic<uint32_t> lastRtvFmt{0};
 std::atomic<uint32_t> lastDsvFmt{0};
 std::atomic<bool> lastReverseZ{true};
 std::atomic<bool> lastFlipY{true};
 std::atomic<uint32_t> lastVerts{0};
 std::atomic<uint32_t> lastIndices{0};

 std::atomic_bool drawSkipActive{false};
 std::mutex drawSkipMutex;
 std::vector<DrawSkipRule> drawSkipRules;
 std::atomic<uint64_t> drawSkippedCount{0};
 std::atomic<uint64_t> drawNearMissCount{0};
 std::atomic<uint32_t> drawLastIdxCount{0};
 std::atomic<uint32_t> drawLastStartIdx{0};
 std::atomic<int32_t> drawLastBaseVert{0};
 std::atomic<uint32_t> drawLastIbWidth{0};
} g;

D3DCompileFn LoadD3DCompile() {
 HMODULE mod = GetModuleHandleW(L"d3dcompiler_47.dll");
 if (!mod) mod = LoadLibraryW(L"d3dcompiler_47.dll");
 if (!mod) {
  wchar_t sysDir[MAX_PATH]{};
  if (GetSystemDirectoryW(sysDir, MAX_PATH)) {
   const auto p = std::filesystem::path(sysDir) / L"d3dcompiler_47.dll";
   mod = LoadLibraryW(p.c_str());
  }
 }
 return mod ? reinterpret_cast<D3DCompileFn>(GetProcAddress(mod, "D3DCompile")) : nullptr;
}

bool CompileShaderPair(ID3DBlob** outVs, ID3DBlob** outPs, std::string& outErr) {
 *outVs = nullptr;
 *outPs = nullptr;
 auto compileFn = LoadD3DCompile();
 if (!compileFn) {
  outErr = "d3dcompiler_47.dll unavailable";
  return false;
 }
 ID3DBlob* errBlob = nullptr;
 HRESULT hr = compileFn(kLiquidVsHlsl, std::strlen(kLiquidVsHlsl), "EaiLiquidVS",
                        nullptr, nullptr, "VSMain", "vs_5_0", D3DCOMPILE_OPTIMIZATION_LEVEL3, 0, outVs, &errBlob);
 if (FAILED(hr) || !*outVs) {
  outErr = "VS compile failed";
  if (errBlob) {
   outErr += ": ";
   outErr.append(static_cast<const char*>(errBlob->GetBufferPointer()), errBlob->GetBufferSize());
   errBlob->Release();
  }
  return false;
 }
 if (errBlob) { errBlob->Release(); errBlob = nullptr; }

 hr = compileFn(kLiquidPsHlsl, std::strlen(kLiquidPsHlsl), "EaiLiquidPS",
                nullptr, nullptr, "PSMain", "ps_5_0", D3DCOMPILE_OPTIMIZATION_LEVEL3, 0, outPs, &errBlob);
 if (FAILED(hr) || !*outPs) {
  outErr = "PS compile failed";
  if (errBlob) {
   outErr += ": ";
   outErr.append(static_cast<const char*>(errBlob->GetBufferPointer()), errBlob->GetBufferSize());
   errBlob->Release();
  }
  (*outVs)->Release();
  *outVs = nullptr;
  return false;
 }
 if (errBlob) errBlob->Release();
 return true;
}

bool EnsureGpuResources(ID3D11Device* dev) {
 if (!dev) return false;
 if (g.gpu.device == dev && g.gpu.vs && g.gpu.ps && g.gpu.il && g.gpu.cb && g.gpu.blendAlpha && g.gpu.dssRevZ && g.gpu.rsFrontCCW) {
  return true;
 }
 if (g.gpu.device != dev) {
  g.gpu.Release();
 }
 if (g.gpu.initFailed) return false;

 ID3DBlob* vsBlob = nullptr;
 ID3DBlob* psBlob = nullptr;
 std::string err;
 if (!CompileShaderPair(&vsBlob, &psBlob, err)) {
  g.gpu.initFailed = true;
  return false;
 }

 g.gpu.device = dev;
 g.gpu.device->AddRef();

 bool ok = SUCCEEDED(dev->CreateVertexShader(vsBlob->GetBufferPointer(), vsBlob->GetBufferSize(), nullptr, &g.gpu.vs)) &&
           SUCCEEDED(dev->CreatePixelShader(psBlob->GetBufferPointer(), psBlob->GetBufferSize(), nullptr, &g.gpu.ps));

 if (ok) {
  const D3D11_INPUT_ELEMENT_DESC layout[]{
   {"POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 0, D3D11_INPUT_PER_VERTEX_DATA, 0},
   {"NORMAL",   0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 12, D3D11_INPUT_PER_VERTEX_DATA, 0},
   {"TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT,    0, 24, D3D11_INPUT_PER_VERTEX_DATA, 0}
  };
  ok = SUCCEEDED(dev->CreateInputLayout(layout, 3, vsBlob->GetBufferPointer(), vsBlob->GetBufferSize(), &g.gpu.il));
 }
 vsBlob->Release();
 psBlob->Release();

 if (ok) {
  D3D11_BUFFER_DESC cbd{};
  cbd.ByteWidth = sizeof(LiquidCBData);
  cbd.Usage = D3D11_USAGE_DYNAMIC;
  cbd.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
  cbd.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
  ok = SUCCEEDED(dev->CreateBuffer(&cbd, nullptr, &g.gpu.cb));
 }

 if (ok) {
  D3D11_BLEND_DESC bd{};
  bd.RenderTarget[0].BlendEnable = TRUE;
  bd.RenderTarget[0].SrcBlend = D3D11_BLEND_SRC_ALPHA;
  bd.RenderTarget[0].DestBlend = D3D11_BLEND_INV_SRC_ALPHA;
  bd.RenderTarget[0].BlendOp = D3D11_BLEND_OP_ADD;
  bd.RenderTarget[0].SrcBlendAlpha = D3D11_BLEND_ONE;
  bd.RenderTarget[0].DestBlendAlpha = D3D11_BLEND_INV_SRC_ALPHA;
  bd.RenderTarget[0].BlendOpAlpha = D3D11_BLEND_OP_ADD;
  // Write RGB only so we never disturb HGRP's HDR RenderTarget alpha channel (FXAA luma / masks)
  bd.RenderTarget[0].RenderTargetWriteMask =
   D3D11_COLOR_WRITE_ENABLE_RED | D3D11_COLOR_WRITE_ENABLE_GREEN | D3D11_COLOR_WRITE_ENABLE_BLUE;
  ok = SUCCEEDED(dev->CreateBlendState(&bd, &g.gpu.blendAlpha));
 }

 if (ok) {
  D3D11_DEPTH_STENCIL_DESC dsd{};
  dsd.DepthEnable = TRUE;
  dsd.DepthWriteMask = D3D11_DEPTH_WRITE_MASK_ZERO;
  dsd.DepthFunc = D3D11_COMPARISON_GREATER_EQUAL;
  ok = SUCCEEDED(dev->CreateDepthStencilState(&dsd, &g.gpu.dssRevZ));
  if (ok) {
   dsd.DepthFunc = D3D11_COMPARISON_LESS_EQUAL;
   ok = SUCCEEDED(dev->CreateDepthStencilState(&dsd, &g.gpu.dssStdZ));
  }
 }

 if (ok) {
  D3D11_RASTERIZER_DESC rsd{};
  rsd.FillMode = D3D11_FILL_SOLID;
  rsd.CullMode = D3D11_CULL_BACK;
  rsd.DepthClipEnable = TRUE;
  rsd.FrontCounterClockwise = TRUE;
  ok = SUCCEEDED(dev->CreateRasterizerState(&rsd, &g.gpu.rsFrontCCW));
  if (ok) {
   rsd.FrontCounterClockwise = FALSE;
   ok = SUCCEEDED(dev->CreateRasterizerState(&rsd, &g.gpu.rsFrontCW));
  }
 }

 if (!ok) {
  g.gpu.Release();
  g.gpu.initFailed = true;
  return false;
 }
 return true;
}

bool EnsureDynamicMeshBuffers(ID3D11Device* dev, size_t vertCount, size_t idxCount) {
 if (vertCount > g.gpu.vbCapacity) {
  if (g.gpu.vb) { g.gpu.vb->Release(); g.gpu.vb = nullptr; }
  const size_t cap = std::max<size_t>(vertCount * 3 / 2, 4096);
  D3D11_BUFFER_DESC vbd{};
  vbd.ByteWidth = UINT(cap * sizeof(EjaculationLiquid::FluidVertex));
  vbd.Usage = D3D11_USAGE_DYNAMIC;
  vbd.BindFlags = D3D11_BIND_VERTEX_BUFFER;
  vbd.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
  if (FAILED(dev->CreateBuffer(&vbd, nullptr, &g.gpu.vb))) return false;
  g.gpu.vbCapacity = cap;
 }
 if (idxCount > g.gpu.ibCapacity) {
  if (g.gpu.ib) { g.gpu.ib->Release(); g.gpu.ib = nullptr; }
  const size_t cap = std::max<size_t>(idxCount * 3 / 2, 16384);
  D3D11_BUFFER_DESC ibd{};
  ibd.ByteWidth = UINT(cap * sizeof(uint32_t));
  ibd.Usage = D3D11_USAGE_DYNAMIC;
  ibd.BindFlags = D3D11_BIND_INDEX_BUFFER;
  ibd.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
  if (FAILED(dev->CreateBuffer(&ibd, nullptr, &g.gpu.ib))) return false;
  g.gpu.ibCapacity = cap;
 }
 return g.gpu.vb != nullptr && g.gpu.ib != nullptr;
}

bool IsColorFormat(DXGI_FORMAT fmt, bool& outIsHdr) {
 outIsHdr = false;
 switch (fmt) {
  case DXGI_FORMAT_R16G16B16A16_FLOAT:
  case DXGI_FORMAT_R11G11B10_FLOAT:
  case DXGI_FORMAT_R32G32B32A32_FLOAT:
   outIsHdr = true;
   return true;
  case DXGI_FORMAT_R8G8B8A8_UNORM:
  case DXGI_FORMAT_R8G8B8A8_UNORM_SRGB:
  case DXGI_FORMAT_B8G8R8A8_UNORM:
  case DXGI_FORMAT_B8G8R8A8_UNORM_SRGB:
  case DXGI_FORMAT_R10G10B10A2_UNORM:
  case DXGI_FORMAT_R16G16B16A16_UNORM:
   outIsHdr = false;
   return true;
  default:
   return false;
 }
}

bool MatchesMarkerDraw(ID3D11DeviceContext* ctx, UINT indexCount) {
 if (!g.active.load(std::memory_order_acquire)) return false;
 const uint32_t expectedIdx = g.markerIndexCount.load(std::memory_order_relaxed);
 if (expectedIdx == 0 || indexCount != expectedIdx) return false;

 ID3D11ShaderResourceView* targetSrv = nullptr;
 ID3D11Resource* targetRes = nullptr;
 {
  std::lock_guard lock(g.markerMutex);
  targetSrv = g.markerSrv;
  targetRes = g.markerRes;
 }
 if (!targetSrv && !targetRes) return false;

 ID3D11ShaderResourceView* srvs[64]{};
 ctx->PSGetShaderResources(0, 64, srvs);
 bool matched = false;
 for (int i = 0; i < 64; ++i) {
  if (!srvs[i]) continue;
  if (!matched) {
   if (targetSrv && srvs[i] == targetSrv) {
    matched = true;
   } else if (targetRes) {
    ID3D11Resource* res = nullptr;
    srvs[i]->GetResource(&res);
    if (res) {
     if (res == targetRes) matched = true;
     res->Release();
    }
   }
  }
  srvs[i]->Release();
 }
 return matched;
}

void RenderCustomLiquid(ID3D11DeviceContext* ctx, DrawIndexedFn realDrawIndexed) {
 // 1. Inspect currently bound RTV & DSV to ensure we only render into the 3D Scene Color + Depth pass
 ID3D11RenderTargetView* rtv = nullptr;
 ID3D11DepthStencilView* dsv = nullptr;
 ctx->OMGetRenderTargets(1, &rtv, &dsv);
 if (!rtv || !dsv) {
  if (rtv) rtv->Release();
  if (dsv) dsv->Release();
  return;
 }
 D3D11_RENDER_TARGET_VIEW_DESC rtvDesc{};
 rtv->GetDesc(&rtvDesc);
 D3D11_DEPTH_STENCIL_VIEW_DESC dsvDesc{};
 dsv->GetDesc(&dsvDesc);
 rtv->Release();
 dsv->Release();

 bool isHdr = false;
 if (!IsColorFormat(rtvDesc.Format, isHdr)) {
  return; // Skip motion vectors / shadow / mask passes cleanly
 }

 // 2. Copy latest mesh & camera snapshot under frameMutex (auto-matching VR Left/Right Eye viewport!)
 D3D11_VIEWPORT vp{};
 UINT numVp = 1;
 ctx->RSGetViewports(&numVp, &vp);
 std::vector<EjaculationLiquid::FluidVertex> localVerts;
 std::vector<uint32_t> localIndices;
 CameraSnapshot cam{};
 PoseMath::Vector3 lightDir{0.35f, 0.85f, 0.38f};
 {
  std::lock_guard lock(g.frameMutex);
  if (g.mesh.Empty()) return;
  const bool isVrEyeVp = (numVp >= 1 && g.vrEyeW > 0 && g.vrEyeH > 0 &&
                          g.eyeCam[0].valid && g.eyeCam[1].valid &&
                          uint32_t(vp.Width + 0.5f) == g.vrEyeW &&
                          uint32_t(vp.Height + 0.5f) == g.vrEyeH);
  if (isVrEyeVp) {
   const uint32_t eyeIdx = g.eyeDrawToggle.fetch_add(1, std::memory_order_relaxed) & 1u;
   cam = g.eyeCam[eyeIdx];
  } else {
   cam = g.mainCam;
  }
  if (!cam.valid) return;
  localVerts = g.mesh.verts;
  localIndices = g.mesh.indices;
  lightDir = g.lightDir;
 }

 // 3. Detect Reverse-Z and Y-Flip automatically from Unity's currently bound DSS & RasterizerState!
 ID3D11DepthStencilState* origDss = nullptr;
 UINT origStencilRef = 0;
 ctx->OMGetDepthStencilState(&origDss, &origStencilRef);
 bool reverseZ = true;
 if (origDss) {
  D3D11_DEPTH_STENCIL_DESC dd{};
  origDss->GetDesc(&dd);
  reverseZ = (dd.DepthFunc == D3D11_COMPARISON_GREATER || dd.DepthFunc == D3D11_COMPARISON_GREATER_EQUAL);
 }

 ID3D11RasterizerState* origRs = nullptr;
 ctx->RSGetState(&origRs);
 bool flipY = true;
 if (origRs) {
  D3D11_RASTERIZER_DESC rd{};
  origRs->GetDesc(&rd);
  if (rd.CullMode != D3D11_CULL_NONE) {
   flipY = (rd.FrontCounterClockwise != FALSE);
  } else {
   flipY = true;
  }
 }

 // 4. Capture remaining D3D11 state we will temporarily override
 ID3D11VertexShader* origVs = nullptr;
 ID3D11PixelShader* origPs = nullptr;
 ID3D11GeometryShader* origGs = nullptr;
 ID3D11HullShader* origHs = nullptr;
 ID3D11DomainShader* origDs = nullptr;
 ID3D11InputLayout* origIl = nullptr;
 D3D11_PRIMITIVE_TOPOLOGY origTopo = D3D11_PRIMITIVE_TOPOLOGY_UNDEFINED;
 ID3D11Buffer* origVb = nullptr;
 UINT origVbStride = 0, origVbOffset = 0;
 ID3D11Buffer* origIb = nullptr;
 DXGI_FORMAT origIbFmt = DXGI_FORMAT_UNKNOWN;
 UINT origIbOffset = 0;
 ID3D11Buffer* origVsCb = nullptr;
 ID3D11Buffer* origPsCb = nullptr;
 ID3D11BlendState* origBlend = nullptr;
 float origBlendFactor[4]{};
 UINT origSampleMask = 0xFFFFFFFFu;

 ctx->VSGetShader(&origVs, nullptr, nullptr);
 ctx->PSGetShader(&origPs, nullptr, nullptr);
 ctx->GSGetShader(&origGs, nullptr, nullptr);
 ctx->HSGetShader(&origHs, nullptr, nullptr);
 ctx->DSGetShader(&origDs, nullptr, nullptr);
 ctx->IAGetInputLayout(&origIl);
 ctx->IAGetPrimitiveTopology(&origTopo);
 ctx->IAGetVertexBuffers(0, 1, &origVb, &origVbStride, &origVbOffset);
 ctx->IAGetIndexBuffer(&origIb, &origIbFmt, &origIbOffset);
 ctx->VSGetConstantBuffers(0, 1, &origVsCb);
 ctx->PSGetConstantBuffers(0, 1, &origPsCb);
 ctx->OMGetBlendState(&origBlend, origBlendFactor, &origSampleMask);

 // 5. Upload & draw our smooth 3D anime viscous fluid mesh!
 {
  std::lock_guard gpuLock(g.gpuMutex);
  ID3D11Device* dev = nullptr;
  ctx->GetDevice(&dev);
  if (dev) {
   if (EnsureGpuResources(dev) && EnsureDynamicMeshBuffers(dev, localVerts.size(), localIndices.size())) {
    D3D11_MAPPED_SUBRESOURCE mapped{};
    bool uploaded = false;
    if (SUCCEEDED(ctx->Map(g.gpu.vb, 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped))) {
     std::memcpy(mapped.pData, localVerts.data(), localVerts.size() * sizeof(EjaculationLiquid::FluidVertex));
     ctx->Unmap(g.gpu.vb, 0);
     if (SUCCEEDED(ctx->Map(g.gpu.ib, 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped))) {
      std::memcpy(mapped.pData, localIndices.data(), localIndices.size() * sizeof(uint32_t));
      ctx->Unmap(g.gpu.ib, 0);
      if (SUCCEEDED(ctx->Map(g.gpu.cb, 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped))) {
       auto* cb = static_cast<LiquidCBData*>(mapped.pData);
       const auto gpuVp = BuildGpuViewProj(cam.view, cam.proj, reverseZ, flipY);
       std::memcpy(cb->viewProj, gpuVp.m, sizeof(gpuVp.m));
       cb->camPos[0] = cam.camPos.x;
       cb->camPos[1] = cam.camPos.y;
       cb->camPos[2] = cam.camPos.z;
       cb->camPos[3] = 1.0f;
       cb->lightDir[0] = lightDir.x;
       cb->lightDir[1] = lightDir.y;
       cb->lightDir[2] = lightDir.z;
       cb->lightDir[3] = isHdr ? 1.00f : 0.68f;
       ctx->Unmap(g.gpu.cb, 0);
       uploaded = true;
      }
     }
    }

    if (uploaded) {
     const UINT stride = sizeof(EjaculationLiquid::FluidVertex);
     const UINT offset = 0;
     ctx->IASetInputLayout(g.gpu.il);
     ctx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
     ctx->IASetVertexBuffers(0, 1, &g.gpu.vb, &stride, &offset);
     ctx->IASetIndexBuffer(g.gpu.ib, DXGI_FORMAT_R32_UINT, 0);
     ctx->VSSetShader(g.gpu.vs, nullptr, 0);
     ctx->PSSetShader(g.gpu.ps, nullptr, 0);
     ctx->GSSetShader(nullptr, nullptr, 0);
     ctx->HSSetShader(nullptr, nullptr, 0);
     ctx->DSSetShader(nullptr, nullptr, 0);
     ctx->VSSetConstantBuffers(0, 1, &g.gpu.cb);
     ctx->PSSetConstantBuffers(0, 1, &g.gpu.cb);
     const float bf[4]{0.f, 0.f, 0.f, 0.f};
     ctx->OMSetBlendState(g.gpu.blendAlpha, bf, 0xFFFFFFFFu);
     ctx->OMSetDepthStencilState(reverseZ ? g.gpu.dssRevZ : g.gpu.dssStdZ, 0);
     ctx->RSSetState(flipY ? g.gpu.rsFrontCCW : g.gpu.rsFrontCW);

     realDrawIndexed(ctx, UINT(localIndices.size()), 0, 0);

     g.drawsRendered.fetch_add(1, std::memory_order_relaxed);
     g.lastRtvFmt.store(uint32_t(rtvDesc.Format), std::memory_order_relaxed);
     g.lastDsvFmt.store(uint32_t(dsvDesc.Format), std::memory_order_relaxed);
     g.lastReverseZ.store(reverseZ, std::memory_order_relaxed);
     g.lastFlipY.store(flipY, std::memory_order_relaxed);
     g.lastVerts.store(uint32_t(localVerts.size()), std::memory_order_relaxed);
     g.lastIndices.store(uint32_t(localIndices.size()), std::memory_order_relaxed);
    }
   }
   dev->Release();
  }
 }

 // 6. Restore exact D3D11 state so Endfield's subsequent draw calls are 100% untouched
 ctx->VSSetShader(origVs, nullptr, 0);
 ctx->PSSetShader(origPs, nullptr, 0);
 ctx->GSSetShader(origGs, nullptr, 0);
 ctx->HSSetShader(origHs, nullptr, 0);
 ctx->DSSetShader(origDs, nullptr, 0);
 ctx->IASetInputLayout(origIl);
 ctx->IASetPrimitiveTopology(origTopo);
 ctx->IASetVertexBuffers(0, 1, &origVb, &origVbStride, &origVbOffset);
 ctx->IASetIndexBuffer(origIb, origIbFmt, origIbOffset);
 ctx->VSSetConstantBuffers(0, 1, &origVsCb);
 ctx->PSSetConstantBuffers(0, 1, &origPsCb);
 ctx->OMSetBlendState(origBlend, origBlendFactor, origSampleMask);
 ctx->OMSetDepthStencilState(origDss, origStencilRef);
 ctx->RSSetState(origRs);

 if (origVs) origVs->Release();
 if (origPs) origPs->Release();
 if (origGs) origGs->Release();
 if (origHs) origHs->Release();
 if (origDs) origDs->Release();
 if (origIl) origIl->Release();
 if (origVb) origVb->Release();
 if (origIb) origIb->Release();
 if (origVsCb) origVsCb->Release();
 if (origPsCb) origPsCb->Release();
 if (origBlend) origBlend->Release();
 if (origDss) origDss->Release();
 if (origRs) origRs->Release();
}

bool ShouldSkipDraw(ID3D11DeviceContext* ctx, UINT indexCount, UINT startIndex, INT baseVert) {
 if (!ctx || !g.drawSkipActive.load(std::memory_order_acquire)) return false;
 DrawSkipRule matched{};
 bool found = false;
 bool countOnlyMatch = false;
 {
  std::lock_guard lock(g.drawSkipMutex);
  for (const auto& rule : g.drawSkipRules) {
   if (rule.indexCount == indexCount) {
    if (rule.startIndex == startIndex && (!rule.matchBaseVertex || rule.baseVertex == baseVert)) {
     matched = rule;
     found = true;
     break;
    }
    countOnlyMatch = true;
   }
  }
 }
 if (!found) {
  if (countOnlyMatch && g.drawNearMissCount.load(std::memory_order_relaxed) < 64) {
   g.drawNearMissCount.fetch_add(1, std::memory_order_relaxed);
   g.drawLastIdxCount.store(indexCount, std::memory_order_relaxed);
   g.drawLastStartIdx.store(startIndex, std::memory_order_relaxed);
   g.drawLastBaseVert.store(baseVert, std::memory_order_relaxed);
  }
  return false;
 }
 if (matched.ibByteWidth == 0 && matched.excludeIbByteWidth == 0) {
  g.drawSkippedCount.fetch_add(1, std::memory_order_relaxed);
  return true;
 }
 ID3D11Buffer* ib = nullptr;
 DXGI_FORMAT fmt = DXGI_FORMAT_UNKNOWN;
 UINT offset = 0;
 ctx->IAGetIndexBuffer(&ib, &fmt, &offset);
 uint32_t actualWidth = 0;
 if (ib) {
  D3D11_BUFFER_DESC desc{};
  ib->GetDesc(&desc);
  actualWidth = desc.ByteWidth;
  ib->Release();
 }
 if (matched.excludeIbByteWidth != 0 && actualWidth == matched.excludeIbByteWidth) return false;
 if (matched.ibByteWidth != 0 && actualWidth < matched.ibByteWidth) {
  g.drawNearMissCount.fetch_add(1, std::memory_order_relaxed);
  g.drawLastIdxCount.store(indexCount, std::memory_order_relaxed);
  g.drawLastStartIdx.store(startIndex, std::memory_order_relaxed);
  g.drawLastBaseVert.store(baseVert, std::memory_order_relaxed);
  g.drawLastIbWidth.store(actualWidth, std::memory_order_relaxed);
  return false;
 }
 g.drawSkippedCount.fetch_add(1, std::memory_order_relaxed);
 g.drawLastIbWidth.store(actualWidth, std::memory_order_relaxed);
 return true;
}

void STDMETHODCALLTYPE DrawIndexedImmDetour(ID3D11DeviceContext* ctx, UINT indexCount, UINT startIndex, INT baseVert) {
 if (ctx && MatchesMarkerDraw(ctx, indexCount)) {
  RenderCustomLiquid(ctx, g.origDrawImm);
  return;
 }
 if (ShouldSkipDraw(ctx, indexCount, startIndex, baseVert)) return;
 if (g.origDrawImm) g.origDrawImm(ctx, indexCount, startIndex, baseVert);
}

void STDMETHODCALLTYPE DrawIndexedDefDetour(ID3D11DeviceContext* ctx, UINT indexCount, UINT startIndex, INT baseVert) {
 if (ctx && MatchesMarkerDraw(ctx, indexCount)) {
  RenderCustomLiquid(ctx, g.origDrawDef);
  return;
 }
 if (ShouldSkipDraw(ctx, indexCount, startIndex, baseVert)) return;
 if (g.origDrawDef) g.origDrawDef(ctx, indexCount, startIndex, baseVert);
}

void STDMETHODCALLTYPE DrawIndexedInstImmDetour(ID3D11DeviceContext* ctx, UINT indexCountPerInst, UINT instCount,
                                                UINT startIndex, INT baseVert, UINT startInst) {
 if (ctx && MatchesMarkerDraw(ctx, indexCountPerInst)) {
  // Call the non-instanced original DrawIndexed on this context (if immediate, use origDrawImm else fallback)
  DrawIndexedFn fn = g.origDrawImm ? g.origDrawImm : g.origDrawDef;
  if (fn) RenderCustomLiquid(ctx, fn);
  return;
 }
 if (ShouldSkipDraw(ctx, indexCountPerInst, startIndex, baseVert)) return;
 if (g.origDrawInstImm) g.origDrawInstImm(ctx, indexCountPerInst, instCount, startIndex, baseVert, startInst);
}

void STDMETHODCALLTYPE DrawIndexedInstDefDetour(ID3D11DeviceContext* ctx, UINT indexCountPerInst, UINT instCount,
                                                UINT startIndex, INT baseVert, UINT startInst) {
 if (ctx && MatchesMarkerDraw(ctx, indexCountPerInst)) {
  DrawIndexedFn fn = g.origDrawDef ? g.origDrawDef : g.origDrawImm;
  if (fn) RenderCustomLiquid(ctx, fn);
  return;
 }
 if (ShouldSkipDraw(ctx, indexCountPerInst, startIndex, baseVert)) return;
 if (g.origDrawInstDef) g.origDrawInstDef(ctx, indexCountPerInst, instCount, startIndex, baseVert, startInst);
}

struct DrawAddrs {
 void* drawImm = nullptr;
 void* drawInstImm = nullptr;
 void* drawDef = nullptr;
 void* drawInstDef = nullptr;
};

DrawAddrs ResolveSystemD3D11DrawAddrs() {
 DrawAddrs out{};
 wchar_t sysDir[MAX_PATH]{};
 if (!GetSystemDirectoryW(sysDir, MAX_PATH)) return out;
 const auto sysD3d11 = std::filesystem::path(sysDir) / L"d3d11.dll";
 HMODULE d3dMod = LoadLibraryW(sysD3d11.c_str());
 if (!d3dMod) return out;
 auto createFn = reinterpret_cast<D3D11CreateDeviceFn>(GetProcAddress(d3dMod, "D3D11CreateDevice"));
 if (!createFn) return out;

 ID3D11Device* dev = nullptr;
 ID3D11DeviceContext* immCtx = nullptr;
 D3D_FEATURE_LEVEL fl{};
 if (SUCCEEDED(createFn(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, 0, nullptr, 0,
                        D3D11_SDK_VERSION, &dev, &fl, &immCtx)) && dev && immCtx) {
  auto** immVt = *reinterpret_cast<void***>(immCtx);
  out.drawImm = immVt[12];
  out.drawInstImm = immVt[20];
  ID3D11DeviceContext* defCtx = nullptr;
  if (SUCCEEDED(dev->CreateDeferredContext(0, &defCtx)) && defCtx) {
   auto** defVt = *reinterpret_cast<void***>(defCtx);
   out.drawDef = defVt[12];
   out.drawInstDef = defVt[20];
   defCtx->Release();
  }
  immCtx->Release();
  dev->Release();
 }
 return out;
}

} // namespace

bool Initialize(const BE_ThirdPartyHostV1* host, const char* moduleId) {
 if (g.hookReady) return true;
 if (!host || !host->hooks || !host->hooks->create) return false;
 if (!LoadD3DCompile()) return false;

 const auto addrs = ResolveSystemD3D11DrawAddrs();
 if (!addrs.drawImm) return false;

 g.host = host;
 g.moduleId = moduleId ? moduleId : "local.endfield.interaction";
 auto hooks = host->hooks;

 if (hooks->create(hooks->context, g.moduleId.c_str(), addrs.drawImm,
                   reinterpret_cast<void*>(&DrawIndexedImmDetour),
                   reinterpret_cast<void**>(&g.origDrawImm), &g.drawImm.handle) != BE_Result_Ok) {
  return false;
 }
 g.drawImm.target = addrs.drawImm;

 if (addrs.drawDef && addrs.drawDef != addrs.drawImm) {
  if (hooks->create(hooks->context, g.moduleId.c_str(), addrs.drawDef,
                    reinterpret_cast<void*>(&DrawIndexedDefDetour),
                    reinterpret_cast<void**>(&g.origDrawDef), &g.drawDef.handle) == BE_Result_Ok) {
   g.drawDef.target = addrs.drawDef;
  }
 }
 if (addrs.drawInstImm && addrs.drawInstImm != addrs.drawImm) {
  if (hooks->create(hooks->context, g.moduleId.c_str(), addrs.drawInstImm,
                    reinterpret_cast<void*>(&DrawIndexedInstImmDetour),
                    reinterpret_cast<void**>(&g.origDrawInstImm), &g.drawInstImm.handle) == BE_Result_Ok) {
   g.drawInstImm.target = addrs.drawInstImm;
  }
 }
 if (addrs.drawInstDef && addrs.drawInstDef != addrs.drawInstImm && addrs.drawInstDef != addrs.drawDef) {
  if (hooks->create(hooks->context, g.moduleId.c_str(), addrs.drawInstDef,
                    reinterpret_cast<void*>(&DrawIndexedInstDefDetour),
                    reinterpret_cast<void**>(&g.origDrawInstDef), &g.drawInstDef.handle) == BE_Result_Ok) {
   g.drawInstDef.target = addrs.drawInstDef;
  }
 }

 g.hookReady = true;
 return true;
}

void Shutdown() {
 g.active.store(false, std::memory_order_release);
 ClearDrawSkipRules();
 ClearMarker();
 ClearFrame();
 if (g.host && g.host->hooks && g.host->hooks->disable) {
  auto disableSlot = [&](HookSlot& slot) {
   if (slot.handle) {
    g.host->hooks->disable(g.host->hooks->context, slot.handle);
    slot.handle = 0;
    slot.target = nullptr;
   }
  };
  disableSlot(g.drawImm);
  disableSlot(g.drawDef);
  disableSlot(g.drawInstImm);
  disableSlot(g.drawInstDef);
 }
 g.origDrawImm = nullptr;
 g.origDrawDef = nullptr;
 g.origDrawInstImm = nullptr;
 g.origDrawInstDef = nullptr;
 g.hookReady = false;
 {
  std::lock_guard gpuLock(g.gpuMutex);
  g.gpu.Release();
 }
}

bool IsHookReady() {
 return g.hookReady;
}

bool SetMarker(void* nativeTexPtr, uint32_t indexCount) {
 ClearMarker();
 if (!nativeTexPtr || indexCount == 0) return false;
 auto* unk = reinterpret_cast<IUnknown*>(nativeTexPtr);
 ID3D11ShaderResourceView* srv = nullptr;
 ID3D11Resource* res = nullptr;
 if (SUCCEEDED(unk->QueryInterface(__uuidof(ID3D11ShaderResourceView), reinterpret_cast<void**>(&srv))) && srv) {
  srv->GetResource(&res);
 } else if (SUCCEEDED(unk->QueryInterface(__uuidof(ID3D11Resource), reinterpret_cast<void**>(&res))) && res) {
  // Texture2D / Resource pointer directly
 }
 if (!srv && !res) return false;
 {
  std::lock_guard lock(g.markerMutex);
  g.markerSrv = srv;
  g.markerRes = res;
 }
 g.markerIndexCount.store(indexCount, std::memory_order_release);
 return true;
}

void ClearMarker() {
 g.active.store(false, std::memory_order_release);
 g.markerIndexCount.store(0, std::memory_order_release);
 std::lock_guard lock(g.markerMutex);
 if (g.markerSrv) { g.markerSrv->Release(); g.markerSrv = nullptr; }
 if (g.markerRes) { g.markerRes->Release(); g.markerRes = nullptr; }
}

void PublishFrame(const EjaculationLiquid::FluidMeshData& mesh,
                  const CameraSnapshot& mainCam,
                  const CameraSnapshot* leftEye,
                  const CameraSnapshot* rightEye,
                  uint32_t vrEyeW,
                  uint32_t vrEyeH,
                  const PoseMath::Vector3& lightDir) {
 {
  std::lock_guard lock(g.frameMutex);
  g.mesh = mesh;
  g.mainCam = mainCam;
  g.eyeCam[0] = leftEye ? *leftEye : CameraSnapshot{};
  g.eyeCam[1] = rightEye ? *rightEye : CameraSnapshot{};
  g.vrEyeW = vrEyeW;
  g.vrEyeH = vrEyeH;
  g.lightDir = lightDir;
 }
 g.eyeDrawToggle.store(0, std::memory_order_relaxed);
 g.active.store(!mesh.Empty() && mainCam.valid, std::memory_order_release);
}

void ClearFrame() {
 g.active.store(false, std::memory_order_release);
 std::lock_guard lock(g.frameMutex);
 g.mesh.Clear();
}

RenderStats GetStats() {
 RenderStats st{};
 st.hookReady = g.hookReady;
 st.drawsRendered = g.drawsRendered.load(std::memory_order_relaxed);
 st.lastRtvFmt = g.lastRtvFmt.load(std::memory_order_relaxed);
 st.lastDsvFmt = g.lastDsvFmt.load(std::memory_order_relaxed);
 st.lastReverseZ = g.lastReverseZ.load(std::memory_order_relaxed);
 st.lastFlipY = g.lastFlipY.load(std::memory_order_relaxed);
 st.lastVerts = g.lastVerts.load(std::memory_order_relaxed);
 st.lastIndices = g.lastIndices.load(std::memory_order_relaxed);
 return st;
}

bool VerifyCompileShaders(std::string& outError) {
 ID3DBlob* vs = nullptr;
 ID3DBlob* ps = nullptr;
 if (!CompileShaderPair(&vs, &ps, outError)) return false;
 if (vs) vs->Release();
 if (ps) ps->Release();
 return true;
}

void SetDrawSkipRules(const std::vector<DrawSkipRule>& rules) {
 {
  std::lock_guard lock(g.drawSkipMutex);
  g.drawSkipRules = rules;
 }
 g.drawSkippedCount.store(0, std::memory_order_relaxed);
 g.drawNearMissCount.store(0, std::memory_order_relaxed);
 g.drawLastIdxCount.store(0, std::memory_order_relaxed);
 g.drawLastStartIdx.store(0, std::memory_order_relaxed);
 g.drawLastBaseVert.store(0, std::memory_order_relaxed);
 g.drawLastIbWidth.store(0, std::memory_order_relaxed);
 g.drawSkipActive.store(!rules.empty(), std::memory_order_release);
}

void ClearDrawSkipRules() {
 g.drawSkipActive.store(false, std::memory_order_release);
 std::lock_guard lock(g.drawSkipMutex);
 g.drawSkipRules.clear();
}

DrawSkipStats GetDrawSkipStats() {
 DrawSkipStats st{};
 st.skipped = g.drawSkippedCount.load(std::memory_order_relaxed);
 st.nearMiss = g.drawNearMissCount.load(std::memory_order_relaxed);
 st.lastIdxCount = g.drawLastIdxCount.load(std::memory_order_relaxed);
 st.lastStartIdx = g.drawLastStartIdx.load(std::memory_order_relaxed);
 st.lastBaseVert = g.drawLastBaseVert.load(std::memory_order_relaxed);
 st.lastIbWidth = g.drawLastIbWidth.load(std::memory_order_relaxed);
 return st;
}

} // namespace EaiLiquidD3D
