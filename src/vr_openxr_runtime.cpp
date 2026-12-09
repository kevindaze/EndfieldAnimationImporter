#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <Windows.h>
#include <d3d11.h>
#include <dxgi1_2.h>
#include <d3dcompiler.h>
#include <shlobj.h>

#define XR_USE_GRAPHICS_API_D3D11
#define XR_NO_PROTOTYPES
#include <openxr/openxr.h>
#include <openxr/openxr_platform.h>

#include "vr_openxr_runtime.h"
#include "overlay_panel.h"
#include "app_data_paths.h"
#include <nlohmann/json.hpp>

#include <array>
#include <atomic>
#include <cmath>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <mutex>
#include <string>
#include <vector>

namespace EaiVr {
namespace {

using Json = nlohmann::json;
using PresentFn = HRESULT(STDMETHODCALLTYPE*)(IDXGISwapChain*, UINT, UINT);
using Present1Fn = HRESULT(STDMETHODCALLTYPE*)(IDXGISwapChain1*, UINT, UINT, const DXGI_PRESENT_PARAMETERS*);
using D3D11CreateDeviceAndSwapChainFn = HRESULT(WINAPI*)(
 IDXGIAdapter*, D3D_DRIVER_TYPE, HMODULE, UINT, const D3D_FEATURE_LEVEL*, UINT, UINT,
 const DXGI_SWAP_CHAIN_DESC*, IDXGISwapChain**, ID3D11Device**, D3D_FEATURE_LEVEL*, ID3D11DeviceContext**);
using D3DCompileFn = HRESULT(WINAPI*)(
 LPCVOID, SIZE_T, LPCSTR, const D3D_SHADER_MACRO*, ID3DInclude*, LPCSTR, LPCSTR, UINT, UINT, ID3DBlob**, ID3DBlob**);

struct BeamConstants {
 float viewProj[16];
 float startPos[4];
 float endPos[4];
 float sideA[4];
 float sideB[4];
 float color[4];
};

constexpr const char* kBeamVsHlsl = R"(
cbuffer BeamCB : register(b0) {
 row_major float4x4 viewProj;
 float4 startPos;
 float4 endPos;
 float4 sideA;
 float4 sideB;
 float4 color;
};
struct VSOut {
 float4 pos : SV_POSITION;
 float4 col : COLOR0;
};
VSOut main(uint id : SV_VertexID) {
 // 12 vertices = 2 crossed ribbons (6 verts each) so the laser is visible from any angle
 bool second = (id >= 6);
 uint lid = second ? (id - 6) : id;
 float3 side = second ? sideB.xyz : sideA.xyz;
 float3 p0 = startPos.xyz - side;
 float3 p1 = startPos.xyz + side;
 float3 p2 = endPos.xyz   + side;
 float3 p3 = endPos.xyz   - side;
 float3 wp = p0;
 float fade = 1.0;
 if (lid == 0) { wp = p0; fade = 1.0; }
 else if (lid == 1) { wp = p1; fade = 1.0; }
 else if (lid == 2) { wp = p2; fade = 0.75; }
 else if (lid == 3) { wp = p0; fade = 1.0; }
 else if (lid == 4) { wp = p2; fade = 0.75; }
 else { wp = p3; fade = 0.75; }
 VSOut o;
 o.pos = mul(viewProj, float4(wp, 1.0));
 o.col = float4(color.rgb, color.a * fade);
 return o;
}
)";

constexpr const char* kBeamPsHlsl = R"(
struct VSOut {
 float4 pos : SV_POSITION;
 float4 col : COLOR0;
};
float4 main(VSOut i) : SV_TARGET {
 return i.col;
}
)";

struct BlitConstants {
 float uvScaleX;
 float uvScaleY;
 float uvOffsetX;
 float uvOffsetY;
 float texelX;
 float texelY;
 float sharpen;
 float srgbToLinear;
};

constexpr const char* kBlitVsHlsl = R"(
struct VSOut {
 float4 pos : SV_POSITION;
 float2 uv  : TEXCOORD0;
};
VSOut main(uint id : SV_VertexID) {
 VSOut o;
 float2 uv = float2((id << 1) & 2, id & 2);
 o.pos = float4(uv * float2(2.0, -2.0) + float2(-1.0, 1.0), 0.0, 1.0);
 o.uv = uv;
 return o;
}
)";

constexpr const char* kBlitPsHlsl = R"(
Texture2D srcTex : register(t0);
SamplerState srcSamp : register(s0);
cbuffer BlitCB : register(b0) {
 float2 uvScale;
 float2 uvOffset;
 float2 texel;
 float sharpen;
 float srgbToLinear;
};

float3 SrgbToLinear(float3 c) {
 float3 lo = c / 12.92;
 float3 hi = pow(max((c + 0.055) / 1.055, 0.0), 2.4);
 return lerp(lo, hi, step(0.04045, c));
}

float4 main(float4 pos : SV_POSITION, float2 uv : TEXCOORD0) : SV_TARGET {
 float2 suv = uv * uvScale + uvOffset;
 if (suv.x < 0.0 || suv.x > 1.0 || suv.y < 0.0 || suv.y > 1.0) {
  return float4(0.0, 0.0, 0.0, 1.0);
 }
 float3 col = srcTex.Sample(srcSamp, suv).rgb;
 if (sharpen > 0.001) {
  // Fast 4-tap RCAS-style contrast-adaptive sharpening
  float3 n = srcTex.Sample(srcSamp, suv + float2(0, -texel.y)).rgb;
  float3 s = srcTex.Sample(srcSamp, suv + float2(0,  texel.y)).rgb;
  float3 w = srcTex.Sample(srcSamp, suv + float2(-texel.x, 0)).rgb;
  float3 e = srcTex.Sample(srcSamp, suv + float2( texel.x, 0)).rgb;
  float3 mn = min(col, min(min(n, s), min(w, e)));
  float3 mx = max(col, max(max(n, s), max(w, e)));
  float3 amp = sqrt(saturate(min(mn, 1.0 - mx) / max(mx, 1e-4)));
  float3 weight = amp * (-0.22 * sharpen);
  col = saturate((col + (n + s + w + e) * weight) / (1.0 + 4.0 * weight));
 }
 if (srgbToLinear > 0.5) {
  col = SrgbToLinear(col);
 }
 return float4(col, 1.0);
}
)";

struct XrProcs {
 PFN_xrGetInstanceProcAddr getProc = nullptr;
 PFN_xrCreateInstance createInstance = nullptr;
 PFN_xrDestroyInstance destroyInstance = nullptr;
 PFN_xrGetInstanceProperties getInstanceProperties = nullptr;
 PFN_xrGetSystem getSystem = nullptr;
 PFN_xrEnumerateViewConfigurationViews enumViewConfigs = nullptr;
 PFN_xrGetD3D11GraphicsRequirementsKHR getD3d11Reqs = nullptr;
 PFN_xrCreateSession createSession = nullptr;
 PFN_xrDestroySession destroySession = nullptr;
 PFN_xrCreateReferenceSpace createReferenceSpace = nullptr;
 PFN_xrDestroySpace destroySpace = nullptr;
 PFN_xrEnumerateSwapchainFormats enumSwapchainFormats = nullptr;
 PFN_xrCreateSwapchain createSwapchain = nullptr;
 PFN_xrDestroySwapchain destroySwapchain = nullptr;
 PFN_xrEnumerateSwapchainImages enumSwapchainImages = nullptr;
 PFN_xrPollEvent pollEvent = nullptr;
 PFN_xrBeginSession beginSession = nullptr;
 PFN_xrEndSession endSession = nullptr;
 PFN_xrWaitFrame waitFrame = nullptr;
 PFN_xrBeginFrame beginFrame = nullptr;
 PFN_xrEndFrame endFrame = nullptr;
 PFN_xrLocateViews locateViews = nullptr;
 PFN_xrAcquireSwapchainImage acquireImage = nullptr;
 PFN_xrWaitSwapchainImage waitImage = nullptr;
 PFN_xrReleaseSwapchainImage releaseImage = nullptr;
 PFN_xrStringToPath stringToPath = nullptr;
 PFN_xrCreateActionSet createActionSet = nullptr;
 PFN_xrDestroyActionSet destroyActionSet = nullptr;
 PFN_xrCreateAction createAction = nullptr;
 PFN_xrDestroyAction destroyAction = nullptr;
 PFN_xrSuggestInteractionProfileBindings suggestBindings = nullptr;
 PFN_xrAttachSessionActionSets attachActionSets = nullptr;
 PFN_xrCreateActionSpace createActionSpace = nullptr;
 PFN_xrSyncActions syncActions = nullptr;
 PFN_xrGetActionStateVector2f getActionVec2 = nullptr;
 PFN_xrGetActionStateFloat getActionFloat = nullptr;
 PFN_xrGetActionStateBoolean getActionBool = nullptr;
 PFN_xrLocateSpace locateSpace = nullptr;
};

struct EyeSwapchain {
 XrSwapchain handle = XR_NULL_HANDLE;
 uint32_t width = 0;
 uint32_t height = 0;
 std::vector<XrSwapchainImageD3D11KHR> images;
 std::vector<ID3D11RenderTargetView*> rtvs;
};

struct SavedD3DState {
 ID3D11RenderTargetView* rtv = nullptr;
 ID3D11DepthStencilView* dsv = nullptr;
 D3D11_VIEWPORT vp{};
 UINT numVp = 1;
 ID3D11VertexShader* vs = nullptr;
 ID3D11PixelShader* ps = nullptr;
 ID3D11ShaderResourceView* psSrv = nullptr;
 ID3D11SamplerState* psSamp = nullptr;
 ID3D11Buffer* psCb = nullptr;
 ID3D11Buffer* vsCb = nullptr;
 ID3D11InputLayout* il = nullptr;
 D3D11_PRIMITIVE_TOPOLOGY topo = D3D11_PRIMITIVE_TOPOLOGY_UNDEFINED;
 ID3D11BlendState* blend = nullptr;
 float blendFactor[4]{};
 UINT sampleMask = 0xFFFFFFFFu;
 ID3D11DepthStencilState* dss = nullptr;
 UINT stencilRef = 0;
 ID3D11RasterizerState* rs = nullptr;

 void Capture(ID3D11DeviceContext* ctx) {
  ctx->OMGetRenderTargets(1, &rtv, &dsv);
  numVp = 1;
  ctx->RSGetViewports(&numVp, &vp);
  ctx->VSGetShader(&vs, nullptr, nullptr);
  ctx->PSGetShader(&ps, nullptr, nullptr);
  ctx->PSGetShaderResources(0, 1, &psSrv);
  ctx->PSGetSamplers(0, 1, &psSamp);
  ctx->PSGetConstantBuffers(0, 1, &psCb);
  ctx->VSGetConstantBuffers(0, 1, &vsCb);
  ctx->IAGetInputLayout(&il);
  ctx->IAGetPrimitiveTopology(&topo);
  ctx->OMGetBlendState(&blend, blendFactor, &sampleMask);
  ctx->OMGetDepthStencilState(&dss, &stencilRef);
  ctx->RSGetState(&rs);
 }

 void Restore(ID3D11DeviceContext* ctx) {
  ID3D11ShaderResourceView* nullSrv = nullptr;
  ctx->PSSetShaderResources(0, 1, &nullSrv);
  ctx->OMSetRenderTargets(1, &rtv, dsv);
  if (numVp) ctx->RSSetViewports(numVp, &vp);
  ctx->VSSetShader(vs, nullptr, 0);
  ctx->PSSetShader(ps, nullptr, 0);
  ctx->PSSetShaderResources(0, 1, &psSrv);
  ctx->PSSetSamplers(0, 1, &psSamp);
  ctx->PSSetConstantBuffers(0, 1, &psCb);
  ctx->VSSetConstantBuffers(0, 1, &vsCb);
  ctx->IASetInputLayout(il);
  ctx->IASetPrimitiveTopology(topo);
  ctx->OMSetBlendState(blend, blendFactor, sampleMask);
  ctx->OMSetDepthStencilState(dss, stencilRef);
  ctx->RSSetState(rs);
  if (rtv) rtv->Release();
  if (dsv) dsv->Release();
  if (vs) vs->Release();
  if (ps) ps->Release();
  if (psSrv) psSrv->Release();
  if (psSamp) psSamp->Release();
  if (psCb) psCb->Release();
  if (vsCb) vsCb->Release();
  if (il) il->Release();
  if (blend) blend->Release();
  if (dss) dss->Release();
  if (rs) rs->Release();
 }
};

struct RuntimeState {
 const BE_ThirdPartyHostV1* host = nullptr;
 std::string moduleId;
 bool launchModeEnabled = false;
 bool hookInstalled = false;
 uint64_t presentHookHandle = 0;
 uint64_t present1HookHandle = 0;
 PresentFn originalPresent = nullptr;
 Present1Fn originalPresent1 = nullptr;

 std::atomic_bool wantStreaming{false};
 std::atomic<int> renderedEye{-1};
 std::atomic<uint64_t> pairSeq{0};

 std::mutex settingsMutex;
 Settings settings{};

 std::mutex trackingMutex;
 TrackingSnapshot tracking{};
 std::mutex controllerMutex;
 ControllerInput controller{};

 std::mutex statusMutex;
 std::string runtimeName;
 std::string status = "VR 未啟用";
 std::string lastError;
 uint32_t eyeWidth = 0;
 uint32_t eyeHeight = 0;
 bool sessionRunning = false;

 // Render-thread owned OpenXR + D3D11 resources
 IDXGISwapChain* primarySwapChain = nullptr;
 bool firstPresentLogged = false;
 bool prevF8Present = false;
 HMODULE openxrModule = nullptr;
 HMODULE compilerModule = nullptr;
 XrProcs xr{};
 XrInstance instance = XR_NULL_HANDLE;
 XrSystemId systemId = XR_NULL_SYSTEM_ID;
 XrSession session = XR_NULL_HANDLE;
 XrSpace localSpace = XR_NULL_HANDLE;
 XrActionSet actionSet = XR_NULL_HANDLE;
 XrAction moveStickAction = XR_NULL_HANDLE;
 XrAction turnStickAction = XR_NULL_HANDLE;
 XrAction rightGripAction = XR_NULL_HANDLE;
 XrAction leftGripAction = XR_NULL_HANDLE;
 XrAction leftStickClickAction = XR_NULL_HANDLE;
 XrAction leftPoseAction = XR_NULL_HANDLE;
 XrAction rightPoseAction = XR_NULL_HANDLE;
 XrAction rightAClickAction = XR_NULL_HANDLE;
 XrAction leftTriggerAction = XR_NULL_HANDLE;
 XrAction rightTriggerAction = XR_NULL_HANDLE;
 XrAction leftAimPoseAction = XR_NULL_HANDLE;
 XrAction rightAimPoseAction = XR_NULL_HANDLE;
 XrSpace leftHandSpace = XR_NULL_HANDLE;
 XrSpace rightHandSpace = XR_NULL_HANDLE;
 XrSpace leftAimSpace = XR_NULL_HANDLE;
 XrSpace rightAimSpace = XR_NULL_HANDLE;
 bool actionsReady = false;

 // Floating EAI Panel in VR (toggled by Right A button, clicked by Left/Right Trigger)
 bool vrPanelActive = false;
 bool prevRightAClick = false;
 XrPosef vrPanelPose{{0, 0, 0, 1}, {0, 0, -0.7f}};
 float vrPanelWidthM = 0.56f;
 float vrPanelHeightM = 0.56f;
 bool prevGameTriggerDown = false;
 bool vrPanelHit = false;
 float vrPanelHitU = 0.5f;
 float vrPanelHitV = 0.5f;
 bool vrPanelTriggerDown = false;
 EyeSwapchain panelSwapchain{};
 std::vector<uint8_t> panelPixelBuf;
 // Persistent 3D controller laser beams (Left=0, Right=1)
 struct LaserBeamState {
  bool valid = false;
  XrVector3f origin{};
  XrVector3f dir{0, 0, -1};
  float length = 2.5f;
  bool triggerDown = false;
 };
 LaserBeamState laserBeams[2]{};
 ID3D11Texture2D* panelStagingTex = nullptr;
 uint32_t panelStagingW = 0, panelStagingH = 0;

 XrSessionState sessionState = XR_SESSION_STATE_UNKNOWN;
 bool xrSessionBegan = false;
 bool sessionInitAttempted = false;
 ULONGLONG lastInitAttemptTick = 0;
 EyeSwapchain swapchains[2]{};
 int64_t swapchainFormat = DXGI_FORMAT_R8G8B8A8_UNORM_SRGB;

 ID3D11Device* device = nullptr;
 ID3D11DeviceContext* context = nullptr;
 ID3D11VertexShader* blitVs = nullptr;
 ID3D11PixelShader* blitPs = nullptr;
 ID3D11VertexShader* beamVs = nullptr;
 ID3D11PixelShader* beamPs = nullptr;
 ID3D11Buffer* beamCb = nullptr;
 ID3D11BlendState* beamBlend = nullptr;
 ID3D11SamplerState* linearSamp = nullptr;
 ID3D11Buffer* blitCb = nullptr;
 ID3D11RasterizerState* blitRs = nullptr;
 ID3D11BlendState* blitBlend = nullptr;
 ID3D11DepthStencilState* blitDss = nullptr;

 // Captured eye copies so Paired/Fast AER always has both eyes ready for OpenXR submission
 ID3D11Texture2D* eyeCopyTex[2]{};
 ID3D11ShaderResourceView* eyeCopySrv[2]{};
 uint32_t eyeCopyW = 0, eyeCopyH = 0;
 DXGI_FORMAT eyeCopyFmt = DXGI_FORMAT_UNKNOWN;
 bool eyeCopyValid[2]{};
 XrPosef eyeCapturedPose[2]{};
 bool eyeCapturedPoseValid[2]{};
 XrPosef lastLocatedPose[2]{};
 bool lastLocatedPoseValid = false;

 // True Same-Frame Dual-Eye Stereo (Unity RenderTexture native pointers -> cached SRVs)
 std::mutex dualEyeMutex;
 void* dualEyeRawPtr[2]{};
 uint64_t dualEyeSeq = 0;
 bool dualEyeAsymmetric = true;
 float dualEyeVfov = 90.0f;
 float dualEyeAspect = 0.0f;
 XrPosef dualEyeXrPose[2]{};
 bool dualEyeXrPoseValid = false;
 std::atomic_bool dualEyeClearPending{false};
 void* dualEyeBoundPtr[2]{};
 ID3D11ShaderResourceView* dualEyeSrv[2]{};
 uint32_t dualEyeW[2]{};
 uint32_t dualEyeH[2]{};
 DXGI_FORMAT dualEyeFmt[2]{DXGI_FORMAT_UNKNOWN, DXGI_FORMAT_UNKNOWN};

 // Optional 1:1 square high-res game window state
 HWND gameWindow = nullptr;
 bool windowResized = false;
 int appliedSquareMode = 0;
 RECT savedWindowRect{};
 LONG_PTR savedWindowStyle = 0;
};

RuntimeState g_vr;

void LogVr(const std::string& msg) {
 if (g_vr.host && g_vr.host->log) {
  const std::string line = "[VR] " + msg;
  g_vr.host->log(g_vr.host->context, line.c_str());
 }
}

void SetStatus(const std::string& s, const std::string& err = {}) {
 std::lock_guard lock(g_vr.statusMutex);
 g_vr.status = s;
 g_vr.lastError = err;
}

std::filesystem::path DllDirectory() {
 HMODULE self = nullptr;
 if (!GetModuleHandleExW(
      GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
      reinterpret_cast<LPCWSTR>(&DllDirectory), &self) || !self) {
  return {};
 }
 wchar_t buf[MAX_PATH * 4]{};
 DWORD len = GetModuleFileNameW(self, buf, static_cast<DWORD>(std::size(buf)));
 if (!len || len >= std::size(buf)) return {};
 return std::filesystem::path(buf).parent_path();
}

bool ReadLaunchModeFlag() {
 wchar_t envBuf[16]{};
 const DWORD envLen = GetEnvironmentVariableW(L"EAI_VR_MODE", envBuf, static_cast<DWORD>(std::size(envBuf)));
 if (envLen > 0 && envLen < std::size(envBuf)) {
  if (wcscmp(envBuf, L"1") == 0) return true;
  if (wcscmp(envBuf, L"0") == 0) return false;
 }
 wchar_t localBuf[MAX_PATH]{};
 if (FAILED(SHGetFolderPathW(nullptr, CSIDL_LOCAL_APPDATA, nullptr, SHGFP_TYPE_CURRENT, localBuf))) return false;
 const auto flagPath = EaiPaths::AppDataDir(std::filesystem::path(localBuf)) / L"vr-launch.json";
 std::error_code ec;
 if (!std::filesystem::is_regular_file(flagPath, ec)) return false;
 try {
  std::ifstream in(flagPath, std::ios::binary);
  auto j = Json::parse(in);
  return j.value("vr_mode", false);
 } catch (...) {
  return false;
 }
}

bool LoadOpenXrLoader() {
 if (g_vr.openxrModule && g_vr.xr.getProc) return true;
 const auto dllPath = DllDirectory() / L"openxr_loader.dll";
 HMODULE mod = LoadLibraryExW(dllPath.c_str(), nullptr, LOAD_WITH_ALTERED_SEARCH_PATH);
 if (!mod) mod = LoadLibraryW(L"openxr_loader.dll");
 if (!mod) {
  SetStatus("找不到 openxr_loader.dll", "Missing openxr_loader.dll beside Endfield.Interaction.dll");
  LogVr("Failed to load openxr_loader.dll");
  return false;
 }
 auto getProc = reinterpret_cast<PFN_xrGetInstanceProcAddr>(GetProcAddress(mod, "xrGetInstanceProcAddr"));
 if (!getProc) {
  FreeLibrary(mod);
  SetStatus("openxr_loader.dll 無效", "xrGetInstanceProcAddr export missing");
  return false;
 }
 g_vr.openxrModule = mod;
 g_vr.xr.getProc = getProc;
 return true;
}

template <typename Fn>
bool ResolveXr(XrInstance inst, const char* name, Fn& out) {
 PFN_xrVoidFunction fn = nullptr;
 if (XR_FAILED(g_vr.xr.getProc(inst, name, &fn)) || !fn) return false;
 out = reinterpret_cast<Fn>(fn);
 return true;
}

void ReleaseDualEyeSrvs() {
 for (int i = 0; i < 2; ++i) {
  if (g_vr.dualEyeSrv[i]) { g_vr.dualEyeSrv[i]->Release(); g_vr.dualEyeSrv[i] = nullptr; }
  g_vr.dualEyeBoundPtr[i] = nullptr;
  g_vr.dualEyeW[i] = g_vr.dualEyeH[i] = 0;
  g_vr.dualEyeFmt[i] = DXGI_FORMAT_UNKNOWN;
 }
}

void ReleaseEyeCopies() {
 ReleaseDualEyeSrvs();
 for (int i = 0; i < 2; ++i) {
  if (g_vr.eyeCopySrv[i]) { g_vr.eyeCopySrv[i]->Release(); g_vr.eyeCopySrv[i] = nullptr; }
  if (g_vr.eyeCopyTex[i]) { g_vr.eyeCopyTex[i]->Release(); g_vr.eyeCopyTex[i] = nullptr; }
  g_vr.eyeCopyValid[i] = false;
 }
 g_vr.eyeCopyW = g_vr.eyeCopyH = 0;
 g_vr.eyeCopyFmt = DXGI_FORMAT_UNKNOWN;
}

void ReleaseBlitPipeline() {
 ReleaseEyeCopies();
 if (g_vr.panelStagingTex) { g_vr.panelStagingTex->Release(); g_vr.panelStagingTex = nullptr; }
 g_vr.panelStagingW = g_vr.panelStagingH = 0;
 if (g_vr.beamVs) { g_vr.beamVs->Release(); g_vr.beamVs = nullptr; }
 if (g_vr.beamPs) { g_vr.beamPs->Release(); g_vr.beamPs = nullptr; }
 if (g_vr.beamCb) { g_vr.beamCb->Release(); g_vr.beamCb = nullptr; }
 if (g_vr.beamBlend) { g_vr.beamBlend->Release(); g_vr.beamBlend = nullptr; }
 if (g_vr.blitVs) { g_vr.blitVs->Release(); g_vr.blitVs = nullptr; }
 if (g_vr.blitPs) { g_vr.blitPs->Release(); g_vr.blitPs = nullptr; }
 if (g_vr.linearSamp) { g_vr.linearSamp->Release(); g_vr.linearSamp = nullptr; }
 if (g_vr.blitCb) { g_vr.blitCb->Release(); g_vr.blitCb = nullptr; }
 if (g_vr.blitRs) { g_vr.blitRs->Release(); g_vr.blitRs = nullptr; }
 if (g_vr.blitBlend) { g_vr.blitBlend->Release(); g_vr.blitBlend = nullptr; }
 if (g_vr.blitDss) { g_vr.blitDss->Release(); g_vr.blitDss = nullptr; }
 if (g_vr.context) { g_vr.context->Release(); g_vr.context = nullptr; }
 if (g_vr.device) { g_vr.device->Release(); g_vr.device = nullptr; }
}

void RestoreGameWindow() {
 if (g_vr.windowResized && g_vr.gameWindow && IsWindow(g_vr.gameWindow)) {
  SetWindowLongPtrW(g_vr.gameWindow, GWL_STYLE, g_vr.savedWindowStyle);
  SetWindowPos(
   g_vr.gameWindow, nullptr,
   g_vr.savedWindowRect.left, g_vr.savedWindowRect.top,
   g_vr.savedWindowRect.right - g_vr.savedWindowRect.left,
   g_vr.savedWindowRect.bottom - g_vr.savedWindowRect.top,
   SWP_NOZORDER | SWP_NOACTIVATE | SWP_FRAMECHANGED);
 }
 g_vr.windowResized = false;
 g_vr.appliedSquareMode = 0;
}

void ApplySquareWindowMode(IDXGISwapChain* swapChain, int mode) {
 if (mode == g_vr.appliedSquareMode) return;
 if (mode <= 0) {
  RestoreGameWindow();
  return;
 }
 DXGI_SWAP_CHAIN_DESC desc{};
 if (!swapChain || FAILED(swapChain->GetDesc(&desc)) || !desc.OutputWindow || !IsWindow(desc.OutputWindow)) return;
 if (!g_vr.windowResized) {
  g_vr.gameWindow = desc.OutputWindow;
  GetWindowRect(g_vr.gameWindow, &g_vr.savedWindowRect);
  g_vr.savedWindowStyle = GetWindowLongPtrW(g_vr.gameWindow, GWL_STYLE);
 }
 const int sizes[] = {0, 1440, 1800, 2160};
 const int side = sizes[std::clamp(mode, 1, 3)];
 LONG_PTR borderless = (g_vr.savedWindowStyle & ~(WS_CAPTION | WS_THICKFRAME | WS_MINIMIZEBOX | WS_MAXIMIZEBOX | WS_SYSMENU)) | WS_POPUP;
 SetWindowLongPtrW(g_vr.gameWindow, GWL_STYLE, borderless);
 SetWindowPos(g_vr.gameWindow, nullptr, 0, 0, side, side, SWP_NOZORDER | SWP_NOACTIVATE | SWP_FRAMECHANGED);
 g_vr.windowResized = true;
 g_vr.appliedSquareMode = mode;
 LogVr("Applied VR square window: " + std::to_string(side) + "x" + std::to_string(side));
}

void DestroyXrSession() {
 RestoreGameWindow();
 if (g_vr.vrPanelActive) {
  g_vr.vrPanelActive = false;
  InteractionPanel::SetVrPanelOpen(false);
 }
 if (g_vr.panelSwapchain.handle != XR_NULL_HANDLE && g_vr.xr.destroySwapchain) {
  g_vr.xr.destroySwapchain(g_vr.panelSwapchain.handle);
 }
 g_vr.panelSwapchain = {};
 if (g_vr.leftAimSpace != XR_NULL_HANDLE && g_vr.xr.destroySpace) {
  g_vr.xr.destroySpace(g_vr.leftAimSpace);
  g_vr.leftAimSpace = XR_NULL_HANDLE;
 }
 if (g_vr.rightAimSpace != XR_NULL_HANDLE && g_vr.xr.destroySpace) {
  g_vr.xr.destroySpace(g_vr.rightAimSpace);
  g_vr.rightAimSpace = XR_NULL_HANDLE;
 }
 if (g_vr.leftHandSpace != XR_NULL_HANDLE && g_vr.xr.destroySpace) {
  g_vr.xr.destroySpace(g_vr.leftHandSpace);
  g_vr.leftHandSpace = XR_NULL_HANDLE;
 }
 if (g_vr.rightHandSpace != XR_NULL_HANDLE && g_vr.xr.destroySpace) {
  g_vr.xr.destroySpace(g_vr.rightHandSpace);
  g_vr.rightHandSpace = XR_NULL_HANDLE;
 }
 if (g_vr.actionSet != XR_NULL_HANDLE && g_vr.xr.destroyActionSet) {
  g_vr.xr.destroyActionSet(g_vr.actionSet);
  g_vr.actionSet = XR_NULL_HANDLE;
 }
 g_vr.moveStickAction = g_vr.turnStickAction = g_vr.rightGripAction = g_vr.leftGripAction =
  g_vr.leftStickClickAction = g_vr.leftPoseAction = g_vr.rightPoseAction = g_vr.rightAClickAction =
  g_vr.leftTriggerAction = g_vr.rightTriggerAction = g_vr.leftAimPoseAction = g_vr.rightAimPoseAction = XR_NULL_HANDLE;
 g_vr.actionsReady = false;
 g_vr.eyeCapturedPoseValid[0] = g_vr.eyeCapturedPoseValid[1] = false;
 g_vr.lastLocatedPoseValid = false;
 {
  std::lock_guard lock(g_vr.controllerMutex);
  g_vr.controller = {};
 }
 for (auto& sc : g_vr.swapchains) {
  for (auto* rtv : sc.rtvs) if (rtv) rtv->Release();
  sc.rtvs.clear();
  sc.images.clear();
  if (sc.handle != XR_NULL_HANDLE && g_vr.xr.destroySwapchain) g_vr.xr.destroySwapchain(sc.handle);
  sc.handle = XR_NULL_HANDLE;
  sc.width = sc.height = 0;
 }
 if (g_vr.localSpace != XR_NULL_HANDLE && g_vr.xr.destroySpace) {
  g_vr.xr.destroySpace(g_vr.localSpace);
  g_vr.localSpace = XR_NULL_HANDLE;
 }
 if (g_vr.session != XR_NULL_HANDLE && g_vr.xr.destroySession) {
  g_vr.xr.destroySession(g_vr.session);
  g_vr.session = XR_NULL_HANDLE;
 }
 if (g_vr.instance != XR_NULL_HANDLE && g_vr.xr.destroyInstance) {
  g_vr.xr.destroyInstance(g_vr.instance);
  g_vr.instance = XR_NULL_HANDLE;
 }
 g_vr.systemId = XR_NULL_SYSTEM_ID;
 g_vr.sessionState = XR_SESSION_STATE_UNKNOWN;
 g_vr.xrSessionBegan = false;
 ReleaseBlitPipeline();
 {
  std::lock_guard lock(g_vr.statusMutex);
  g_vr.sessionRunning = false;
  g_vr.eyeWidth = 0;
  g_vr.eyeHeight = 0;
 }
 {
  std::lock_guard lock(g_vr.trackingMutex);
  g_vr.tracking.valid = false;
 }
}

bool EnsureBlitPipeline(ID3D11Device* dev) {
 if (g_vr.blitVs && g_vr.blitPs && g_vr.device == dev) return true;
 ReleaseBlitPipeline();
 g_vr.device = dev;
 g_vr.device->AddRef();
 g_vr.device->GetImmediateContext(&g_vr.context);
 if (!g_vr.context) return false;

 if (!g_vr.compilerModule) {
  g_vr.compilerModule = LoadLibraryW(L"d3dcompiler_47.dll");
  if (!g_vr.compilerModule) {
   const auto efmiCompiler = DllDirectory().parent_path().parent_path() / L"runtime" / L"efmi" / L"d3dcompiler_47.dll";
   g_vr.compilerModule = LoadLibraryW(efmiCompiler.c_str());
  }
 }
 if (!g_vr.compilerModule) {
  LogVr("d3dcompiler_47.dll unavailable");
  return false;
 }
 auto compile = reinterpret_cast<D3DCompileFn>(GetProcAddress(g_vr.compilerModule, "D3DCompile"));
 if (!compile) return false;

 ID3DBlob* vsBlob = nullptr;
 ID3DBlob* psBlob = nullptr;
 ID3DBlob* errBlob = nullptr;
 HRESULT hrVs = compile(kBlitVsHlsl, std::strlen(kBlitVsHlsl), "vr_blit_vs", nullptr, nullptr, "main", "vs_5_0", 0, 0, &vsBlob, &errBlob);
 if (errBlob) { errBlob->Release(); errBlob = nullptr; }
 HRESULT hrPs = compile(kBlitPsHlsl, std::strlen(kBlitPsHlsl), "vr_blit_ps", nullptr, nullptr, "main", "ps_5_0", 0, 0, &psBlob, &errBlob);
 if (errBlob) { errBlob->Release(); errBlob = nullptr; }
 if (FAILED(hrVs) || FAILED(hrPs) || !vsBlob || !psBlob) {
  if (vsBlob) vsBlob->Release();
  if (psBlob) psBlob->Release();
  LogVr("Failed to compile VR blit shaders");
  return false;
 }
 HRESULT hr1 = dev->CreateVertexShader(vsBlob->GetBufferPointer(), vsBlob->GetBufferSize(), nullptr, &g_vr.blitVs);
 HRESULT hr2 = dev->CreatePixelShader(psBlob->GetBufferPointer(), psBlob->GetBufferSize(), nullptr, &g_vr.blitPs);
 vsBlob->Release();
 psBlob->Release();
 if (FAILED(hr1) || FAILED(hr2)) return false;

 D3D11_SAMPLER_DESC samp{};
 samp.Filter = D3D11_FILTER_MIN_MAG_MIP_LINEAR;
 samp.AddressU = samp.AddressV = samp.AddressW = D3D11_TEXTURE_ADDRESS_CLAMP;
 dev->CreateSamplerState(&samp, &g_vr.linearSamp);

 D3D11_BUFFER_DESC cb{};
 cb.ByteWidth = sizeof(BlitConstants);
 cb.Usage = D3D11_USAGE_DYNAMIC;
 cb.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
 cb.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
 dev->CreateBuffer(&cb, nullptr, &g_vr.blitCb);

 D3D11_RASTERIZER_DESC rs{};
 rs.FillMode = D3D11_FILL_SOLID;
 rs.CullMode = D3D11_CULL_NONE;
 rs.DepthClipEnable = FALSE;
 dev->CreateRasterizerState(&rs, &g_vr.blitRs);

 D3D11_BLEND_DESC bd{};
 bd.RenderTarget[0].BlendEnable = FALSE;
 bd.RenderTarget[0].RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_ALL;
 dev->CreateBlendState(&bd, &g_vr.blitBlend);

 D3D11_DEPTH_STENCIL_DESC ds{};
 ds.DepthEnable = FALSE;
 ds.StencilEnable = FALSE;
 dev->CreateDepthStencilState(&ds, &g_vr.blitDss);

 // Compile lightweight 3D persistent laser beam shader
 ID3DBlob* bVs = nullptr;
 ID3DBlob* bPs = nullptr;
 if (SUCCEEDED(compile(kBeamVsHlsl, std::strlen(kBeamVsHlsl), "vr_beam_vs", nullptr, nullptr, "main", "vs_5_0", 0, 0, &bVs, &errBlob)) && bVs) {
  if (errBlob) { errBlob->Release(); errBlob = nullptr; }
  if (SUCCEEDED(compile(kBeamPsHlsl, std::strlen(kBeamPsHlsl), "vr_beam_ps", nullptr, nullptr, "main", "ps_5_0", 0, 0, &bPs, &errBlob)) && bPs) {
   dev->CreateVertexShader(bVs->GetBufferPointer(), bVs->GetBufferSize(), nullptr, &g_vr.beamVs);
   dev->CreatePixelShader(bPs->GetBufferPointer(), bPs->GetBufferSize(), nullptr, &g_vr.beamPs);
   bPs->Release();
  }
  bVs->Release();
 }
 if (errBlob) { errBlob->Release(); errBlob = nullptr; }
 D3D11_BUFFER_DESC bcb{};
 bcb.ByteWidth = sizeof(BeamConstants);
 bcb.Usage = D3D11_USAGE_DYNAMIC;
 bcb.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
 bcb.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
 dev->CreateBuffer(&bcb, nullptr, &g_vr.beamCb);

 D3D11_BLEND_DESC bbd{};
 bbd.RenderTarget[0].BlendEnable = TRUE;
 bbd.RenderTarget[0].SrcBlend = D3D11_BLEND_SRC_ALPHA;
 bbd.RenderTarget[0].DestBlend = D3D11_BLEND_INV_SRC_ALPHA;
 bbd.RenderTarget[0].BlendOp = D3D11_BLEND_OP_ADD;
 bbd.RenderTarget[0].SrcBlendAlpha = D3D11_BLEND_ONE;
 bbd.RenderTarget[0].DestBlendAlpha = D3D11_BLEND_ZERO;
 bbd.RenderTarget[0].BlendOpAlpha = D3D11_BLEND_OP_ADD;
 bbd.RenderTarget[0].RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_ALL;
 dev->CreateBlendState(&bbd, &g_vr.beamBlend);

 return g_vr.blitVs && g_vr.blitPs && g_vr.linearSamp && g_vr.blitCb;
}

DXGI_FORMAT MakeSrvFormat(DXGI_FORMAT fmt) {
 switch (fmt) {
  case DXGI_FORMAT_R8G8B8A8_TYPELESS: return DXGI_FORMAT_R8G8B8A8_UNORM;
  case DXGI_FORMAT_B8G8R8A8_TYPELESS: return DXGI_FORMAT_B8G8R8A8_UNORM;
  case DXGI_FORMAT_R10G10B10A2_TYPELESS: return DXGI_FORMAT_R10G10B10A2_UNORM;
  case DXGI_FORMAT_R16G16B16A16_TYPELESS: return DXGI_FORMAT_R16G16B16A16_FLOAT;
  default: return fmt;
 }
}

bool CaptureBackbufferToEyeCopy(ID3D11Texture2D* backBuffer, int slot) {
 if (!backBuffer || !g_vr.device || !g_vr.context || slot < 0 || slot > 1) return false;
 D3D11_TEXTURE2D_DESC desc{};
 backBuffer->GetDesc(&desc);
 if (desc.Width == 0 || desc.Height == 0) return false;
 if (desc.Width != g_vr.eyeCopyW || desc.Height != g_vr.eyeCopyH || desc.Format != g_vr.eyeCopyFmt || !g_vr.eyeCopyTex[0]) {
  ReleaseEyeCopies();
  D3D11_TEXTURE2D_DESC copyDesc{};
  copyDesc.Width = desc.Width;
  copyDesc.Height = desc.Height;
  copyDesc.MipLevels = 1;
  copyDesc.ArraySize = 1;
  copyDesc.Format = desc.Format;
  copyDesc.SampleDesc.Count = 1;
  copyDesc.Usage = D3D11_USAGE_DEFAULT;
  copyDesc.BindFlags = D3D11_BIND_SHADER_RESOURCE;
  D3D11_SHADER_RESOURCE_VIEW_DESC srvDesc{};
  srvDesc.Format = MakeSrvFormat(desc.Format);
  srvDesc.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2D;
  srvDesc.Texture2D.MipLevels = 1;
  for (int i = 0; i < 2; ++i) {
   if (FAILED(g_vr.device->CreateTexture2D(&copyDesc, nullptr, &g_vr.eyeCopyTex[i])) ||
       FAILED(g_vr.device->CreateShaderResourceView(g_vr.eyeCopyTex[i], &srvDesc, &g_vr.eyeCopySrv[i]))) {
    ReleaseEyeCopies();
    return false;
   }
  }
  g_vr.eyeCopyW = desc.Width;
  g_vr.eyeCopyH = desc.Height;
  g_vr.eyeCopyFmt = desc.Format;
 }
 if (desc.SampleDesc.Count > 1) {
  g_vr.context->ResolveSubresource(g_vr.eyeCopyTex[slot], 0, backBuffer, 0, MakeSrvFormat(desc.Format));
 } else {
  g_vr.context->CopyResource(g_vr.eyeCopyTex[slot], backBuffer);
 }
 g_vr.eyeCopyValid[slot] = true;
 return true;
}

bool ResolveDualEyeSrv(int eye, void* nativePtr) {
 if (!nativePtr || !g_vr.device || eye < 0 || eye > 1) return false;
 if (g_vr.dualEyeBoundPtr[eye] == nativePtr && g_vr.dualEyeSrv[eye]) return true;
 if (g_vr.dualEyeSrv[eye]) { g_vr.dualEyeSrv[eye]->Release(); g_vr.dualEyeSrv[eye] = nullptr; }
 g_vr.dualEyeBoundPtr[eye] = nullptr;

 auto* unk = reinterpret_cast<IUnknown*>(nativePtr);
 ID3D11ShaderResourceView* srv = nullptr;
 ID3D11Texture2D* tex = nullptr;
 if (SUCCEEDED(unk->QueryInterface(__uuidof(ID3D11ShaderResourceView), reinterpret_cast<void**>(&srv))) && srv) {
  ID3D11Resource* res = nullptr;
  srv->GetResource(&res);
  if (res) {
   res->QueryInterface(__uuidof(ID3D11Texture2D), reinterpret_cast<void**>(&tex));
   res->Release();
  }
 } else if (SUCCEEDED(unk->QueryInterface(__uuidof(ID3D11Texture2D), reinterpret_cast<void**>(&tex))) && tex) {
  D3D11_TEXTURE2D_DESC td{};
  tex->GetDesc(&td);
  D3D11_SHADER_RESOURCE_VIEW_DESC sd{};
  sd.Format = MakeSrvFormat(td.Format);
  sd.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2D;
  sd.Texture2D.MipLevels = 1;
  g_vr.device->CreateShaderResourceView(tex, &sd, &srv);
 }
 if (!srv || !tex) {
  if (srv) srv->Release();
  if (tex) tex->Release();
  return false;
 }
 D3D11_TEXTURE2D_DESC td{};
 tex->GetDesc(&td);
 tex->Release();
 g_vr.dualEyeSrv[eye] = srv;
 g_vr.dualEyeBoundPtr[eye] = nativePtr;
 g_vr.dualEyeW[eye] = td.Width;
 g_vr.dualEyeH[eye] = td.Height;
 g_vr.dualEyeFmt[eye] = td.Format;
 LogVr("Bound Unity True Dual-Eye RT[" + std::to_string(eye) + "] (" + std::to_string(td.Width) + "x" +
       std::to_string(td.Height) + " fmt=" + std::to_string(int(td.Format)) + ")");
 return true;
}

void BlitDirectEyeToRtv(ID3D11ShaderResourceView* srv, ID3D11RenderTargetView* rtv,
                        uint32_t srcW, uint32_t srcH, DXGI_FORMAT srcFmt,
                        uint32_t dstW, uint32_t dstH, bool flipY, float sharpen) {
 if (!srv || !rtv || !g_vr.context || !g_vr.blitVs || !g_vr.blitPs) return;
 const bool needsSrgbToLinear =
  (g_vr.swapchainFormat == DXGI_FORMAT_R8G8B8A8_UNORM_SRGB || g_vr.swapchainFormat == DXGI_FORMAT_B8G8R8A8_UNORM_SRGB) &&
  (srcFmt == DXGI_FORMAT_R8G8B8A8_UNORM || srcFmt == DXGI_FORMAT_B8G8R8A8_UNORM ||
   srcFmt == DXGI_FORMAT_R8G8B8A8_TYPELESS || srcFmt == DXGI_FORMAT_B8G8R8A8_TYPELESS);

 D3D11_MAPPED_SUBRESOURCE mapped{};
 if (SUCCEEDED(g_vr.context->Map(g_vr.blitCb, 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped))) {
  auto* cb = static_cast<BlitConstants*>(mapped.pData);
  cb->uvScaleX = 1.0f;
  cb->uvScaleY = flipY ? -1.0f : 1.0f;
  cb->uvOffsetX = 0.0f;
  cb->uvOffsetY = flipY ? 1.0f : 0.0f;
  cb->texelX = srcW ? 1.0f / float(srcW) : 0.0f;
  cb->texelY = srcH ? 1.0f / float(srcH) : 0.0f;
  cb->sharpen = sharpen;
  cb->srgbToLinear = needsSrgbToLinear ? 1.0f : 0.0f;
  g_vr.context->Unmap(g_vr.blitCb, 0);
 }
 D3D11_VIEWPORT vp{0.0f, 0.0f, float(dstW), float(dstH), 0.0f, 1.0f};
 g_vr.context->RSSetViewports(1, &vp);
 g_vr.context->RSSetState(g_vr.blitRs);
 const float blendFactor[4]{0, 0, 0, 0};
 g_vr.context->OMSetBlendState(g_vr.blitBlend, blendFactor, 0xFFFFFFFFu);
 g_vr.context->OMSetDepthStencilState(g_vr.blitDss, 0);
 g_vr.context->OMSetRenderTargets(1, &rtv, nullptr);
 g_vr.context->IASetInputLayout(nullptr);
 g_vr.context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
 g_vr.context->VSSetShader(g_vr.blitVs, nullptr, 0);
 g_vr.context->PSSetShader(g_vr.blitPs, nullptr, 0);
 g_vr.context->PSSetShaderResources(0, 1, &srv);
 g_vr.context->PSSetSamplers(0, 1, &g_vr.linearSamp);
 g_vr.context->PSSetConstantBuffers(0, 1, &g_vr.blitCb);
 g_vr.context->Draw(3, 0);
 ID3D11ShaderResourceView* nullSrv = nullptr;
 g_vr.context->PSSetShaderResources(0, 1, &nullSrv);
}

void BlitSrvToRtv(ID3D11ShaderResourceView* srv, ID3D11RenderTargetView* rtv,
                  uint32_t srcW, uint32_t srcH, DXGI_FORMAT srcFmt,
                  uint32_t dstW, uint32_t dstH,
                  const XrFovf& eyeFov, float renderedVfovDeg, bool flipY, float sharpen,
                  float renderedAspectOverride = 0.0f) {
 if (!srv || !rtv || !g_vr.context || !g_vr.blitVs || !g_vr.blitPs) return;
 // Map OpenXR asymmetric eye frustum rays to Unity's symmetric rendered frame so optical centers align cleanly.
 const float srcAspect = (renderedAspectOverride > 0.1f)
  ? renderedAspectOverride
  : (srcH ? float(srcW) / float(srcH) : (16.0f / 9.0f));
 const float halfH = std::tan(std::clamp(renderedVfovDeg, 40.0f, 130.0f) * 0.5f * kDegToRad);
 const float halfW = std::max(0.1f, halfH * srcAspect);
 const float tanL = std::tan(std::clamp(eyeFov.angleLeft, -1.48f, -0.05f));
 const float tanR = std::tan(std::clamp(eyeFov.angleRight, 0.05f, 1.48f));
 const float tanU = std::tan(std::clamp(eyeFov.angleUp, 0.05f, 1.48f));
 const float tanD = std::tan(std::clamp(eyeFov.angleDown, -1.48f, -0.05f));

 const float scaleX = (tanR - tanL) / (2.0f * halfW);
 const float scaleY = (tanU - tanD) / (2.0f * halfH);
 const float offsetX = 0.5f + tanL / (2.0f * halfW);
 const float offsetY = 0.5f - tanU / (2.0f * halfH);

 const bool needsSrgbToLinear =
  (g_vr.swapchainFormat == DXGI_FORMAT_R8G8B8A8_UNORM_SRGB || g_vr.swapchainFormat == DXGI_FORMAT_B8G8R8A8_UNORM_SRGB) &&
  (srcFmt == DXGI_FORMAT_R8G8B8A8_UNORM || srcFmt == DXGI_FORMAT_B8G8R8A8_UNORM ||
   srcFmt == DXGI_FORMAT_R8G8B8A8_TYPELESS || srcFmt == DXGI_FORMAT_B8G8R8A8_TYPELESS);

 D3D11_MAPPED_SUBRESOURCE mapped{};
 if (SUCCEEDED(g_vr.context->Map(g_vr.blitCb, 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped))) {
  auto* cb = static_cast<BlitConstants*>(mapped.pData);
  cb->uvScaleX = scaleX;
  cb->uvScaleY = flipY ? -scaleY : scaleY;
  cb->uvOffsetX = offsetX;
  cb->uvOffsetY = flipY ? (1.0f - offsetY) : offsetY;
  cb->texelX = srcW ? 1.0f / float(srcW) : 0.0f;
  cb->texelY = srcH ? 1.0f / float(srcH) : 0.0f;
  cb->sharpen = sharpen;
  cb->srgbToLinear = needsSrgbToLinear ? 1.0f : 0.0f;
  g_vr.context->Unmap(g_vr.blitCb, 0);
 }
 D3D11_VIEWPORT vp{0.0f, 0.0f, float(dstW), float(dstH), 0.0f, 1.0f};
 g_vr.context->RSSetViewports(1, &vp);
 g_vr.context->RSSetState(g_vr.blitRs);
 const float blendFactor[4]{0, 0, 0, 0};
 g_vr.context->OMSetBlendState(g_vr.blitBlend, blendFactor, 0xFFFFFFFFu);
 g_vr.context->OMSetDepthStencilState(g_vr.blitDss, 0);
 g_vr.context->OMSetRenderTargets(1, &rtv, nullptr);
 g_vr.context->IASetInputLayout(nullptr);
 g_vr.context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
 g_vr.context->VSSetShader(g_vr.blitVs, nullptr, 0);
 g_vr.context->PSSetShader(g_vr.blitPs, nullptr, 0);
 g_vr.context->PSSetShaderResources(0, 1, &srv);
 g_vr.context->PSSetSamplers(0, 1, &g_vr.linearSamp);
 g_vr.context->PSSetConstantBuffers(0, 1, &g_vr.blitCb);
 g_vr.context->Draw(3, 0);
 ID3D11ShaderResourceView* nullSrv = nullptr;
 g_vr.context->PSSetShaderResources(0, 1, &nullSrv);
}

void DrawLaserBeamsToRtv(ID3D11RenderTargetView* rtv, uint32_t dstW, uint32_t dstH, const XrView& eyeView) {
 if (!rtv || !g_vr.context || !g_vr.beamVs || !g_vr.beamPs || !g_vr.beamCb || !g_vr.beamBlend) return;
 float vpMat[16]{};
 BuildOpenXrEyeViewProj(
  {eyeView.pose.position.x, eyeView.pose.position.y, eyeView.pose.position.z},
  {eyeView.pose.orientation.x, eyeView.pose.orientation.y, eyeView.pose.orientation.z, eyeView.pose.orientation.w},
  {eyeView.fov.angleLeft, eyeView.fov.angleRight, eyeView.fov.angleUp, eyeView.fov.angleDown},
  0.02f, 20.0f, vpMat);

 D3D11_VIEWPORT vp{0.0f, 0.0f, float(dstW), float(dstH), 0.0f, 1.0f};
 g_vr.context->RSSetViewports(1, &vp);
 g_vr.context->RSSetState(g_vr.blitRs);
 const float blendFactor[4]{0, 0, 0, 0};
 g_vr.context->OMSetBlendState(g_vr.beamBlend, blendFactor, 0xFFFFFFFFu);
 g_vr.context->OMSetDepthStencilState(g_vr.blitDss, 0);
 g_vr.context->OMSetRenderTargets(1, &rtv, nullptr);
 g_vr.context->IASetInputLayout(nullptr);
 g_vr.context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
 g_vr.context->VSSetShader(g_vr.beamVs, nullptr, 0);
 g_vr.context->PSSetShader(g_vr.beamPs, nullptr, 0);
 g_vr.context->VSSetConstantBuffers(0, 1, &g_vr.beamCb);

 for (int h = 0; h < 2; ++h) {
  const auto& b = g_vr.laserBeams[h];
  if (!b.valid) continue;
  // Build two orthogonal ribbon half-width vectors around beam direction
  PoseMath::Vector3 d{b.dir.x, b.dir.y, b.dir.z};
  PoseMath::Vector3 ref = std::abs(d.y) < 0.9f ? PoseMath::Vector3{0, 1, 0} : PoseMath::Vector3{1, 0, 0};
  PoseMath::Vector3 sA = Handshake::Cross(d, ref);
  if (!Handshake::Unit(sA)) sA = {1, 0, 0};
  PoseMath::Vector3 sB = Handshake::Cross(d, sA);
  if (!Handshake::Unit(sB)) sB = {0, 1, 0};
  const float halfW = b.triggerDown ? 0.0032f : 0.0022f;

  D3D11_MAPPED_SUBRESOURCE mapped{};
  if (SUCCEEDED(g_vr.context->Map(g_vr.beamCb, 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped))) {
   auto* cb = static_cast<BeamConstants*>(mapped.pData);
   std::memcpy(cb->viewProj, vpMat, sizeof(vpMat));
   cb->startPos[0] = b.origin.x + d.x * 0.03f;
   cb->startPos[1] = b.origin.y + d.y * 0.03f;
   cb->startPos[2] = b.origin.z + d.z * 0.03f;
   cb->startPos[3] = 1.0f;
   cb->endPos[0] = b.origin.x + d.x * b.length;
   cb->endPos[1] = b.origin.y + d.y * b.length;
   cb->endPos[2] = b.origin.z + d.z * b.length;
   cb->endPos[3] = 1.0f;
   cb->sideA[0] = sA.x * halfW; cb->sideA[1] = sA.y * halfW; cb->sideA[2] = sA.z * halfW; cb->sideA[3] = 0.0f;
   cb->sideB[0] = sB.x * halfW; cb->sideB[1] = sB.y * halfW; cb->sideB[2] = sB.z * halfW; cb->sideB[3] = 0.0f;
   if (b.triggerDown) {
    cb->color[0] = 1.0f; cb->color[1] = 0.55f; cb->color[2] = 0.10f; cb->color[3] = 0.95f;
   } else {
    cb->color[0] = 0.15f; cb->color[1] = 0.92f; cb->color[2] = 1.0f; cb->color[3] = 0.85f;
   }
   g_vr.context->Unmap(g_vr.beamCb, 0);
   g_vr.context->Draw(12, 0);
  }
 }
}

void InitXrActions() {
 g_vr.actionsReady = false;
 bool hasActionProcs =
  ResolveXr(g_vr.instance, "xrStringToPath", g_vr.xr.stringToPath) &&
  ResolveXr(g_vr.instance, "xrCreateActionSet", g_vr.xr.createActionSet) &&
  ResolveXr(g_vr.instance, "xrDestroyActionSet", g_vr.xr.destroyActionSet) &&
  ResolveXr(g_vr.instance, "xrCreateAction", g_vr.xr.createAction) &&
  ResolveXr(g_vr.instance, "xrDestroyAction", g_vr.xr.destroyAction) &&
  ResolveXr(g_vr.instance, "xrSuggestInteractionProfileBindings", g_vr.xr.suggestBindings) &&
  ResolveXr(g_vr.instance, "xrAttachSessionActionSets", g_vr.xr.attachActionSets) &&
  ResolveXr(g_vr.instance, "xrCreateActionSpace", g_vr.xr.createActionSpace) &&
  ResolveXr(g_vr.instance, "xrSyncActions", g_vr.xr.syncActions) &&
  ResolveXr(g_vr.instance, "xrGetActionStateVector2f", g_vr.xr.getActionVec2) &&
  ResolveXr(g_vr.instance, "xrGetActionStateFloat", g_vr.xr.getActionFloat) &&
  ResolveXr(g_vr.instance, "xrGetActionStateBoolean", g_vr.xr.getActionBool) &&
  ResolveXr(g_vr.instance, "xrLocateSpace", g_vr.xr.locateSpace);
 if (!hasActionProcs) return;

 XrActionSetCreateInfo asci{XR_TYPE_ACTION_SET_CREATE_INFO};
 std::strncpy(asci.actionSetName, "eai_vr_locomotion", XR_MAX_ACTION_SET_NAME_SIZE - 1);
 std::strncpy(asci.localizedActionSetName, "EAI VR Locomotion", XR_MAX_LOCALIZED_ACTION_SET_NAME_SIZE - 1);
 asci.priority = 0;
 if (XR_FAILED(g_vr.xr.createActionSet(g_vr.instance, &asci, &g_vr.actionSet))) return;

 auto makeAction = [](const char* name, const char* localized, XrActionType type, XrAction& out) -> bool {
  XrActionCreateInfo aci{XR_TYPE_ACTION_CREATE_INFO};
  aci.actionType = type;
  std::strncpy(aci.actionName, name, XR_MAX_ACTION_NAME_SIZE - 1);
  std::strncpy(aci.localizedActionName, localized, XR_MAX_LOCALIZED_ACTION_NAME_SIZE - 1);
  return XR_SUCCEEDED(g_vr.xr.createAction(g_vr.actionSet, &aci, &out));
 };
 if (!makeAction("move_stick", "Move Stick", XR_ACTION_TYPE_VECTOR2F_INPUT, g_vr.moveStickAction) ||
     !makeAction("turn_stick", "Turn Stick", XR_ACTION_TYPE_VECTOR2F_INPUT, g_vr.turnStickAction) ||
     !makeAction("right_grip", "Right Grip", XR_ACTION_TYPE_FLOAT_INPUT, g_vr.rightGripAction) ||
     !makeAction("left_grip", "Left Grip", XR_ACTION_TYPE_FLOAT_INPUT, g_vr.leftGripAction) ||
     !makeAction("left_stick_click", "Left Stick Click", XR_ACTION_TYPE_BOOLEAN_INPUT, g_vr.leftStickClickAction) ||
     !makeAction("left_grip_pose", "Left Hand Pose", XR_ACTION_TYPE_POSE_INPUT, g_vr.leftPoseAction) ||
     !makeAction("right_grip_pose", "Right Hand Pose", XR_ACTION_TYPE_POSE_INPUT, g_vr.rightPoseAction) ||
     !makeAction("right_a_click", "Right A Toggle Panel", XR_ACTION_TYPE_BOOLEAN_INPUT, g_vr.rightAClickAction) ||
     !makeAction("left_trigger", "Left Trigger Click", XR_ACTION_TYPE_FLOAT_INPUT, g_vr.leftTriggerAction) ||
     !makeAction("right_trigger", "Right Trigger Click", XR_ACTION_TYPE_FLOAT_INPUT, g_vr.rightTriggerAction) ||
     !makeAction("left_aim_pose", "Left Aim Pose", XR_ACTION_TYPE_POSE_INPUT, g_vr.leftAimPoseAction) ||
     !makeAction("right_aim_pose", "Right Aim Pose", XR_ACTION_TYPE_POSE_INPUT, g_vr.rightAimPoseAction)) {
  return;
 }

 auto toPath = [](const char* s) -> XrPath {
  XrPath p = XR_NULL_PATH;
  g_vr.xr.stringToPath(g_vr.instance, s, &p);
  return p;
 };

 auto suggestProfile = [&](const char* profile, const std::vector<std::pair<XrAction, const char*>>& pairs) {
  XrPath profPath = toPath(profile);
  if (profPath == XR_NULL_PATH) return;
  std::vector<XrActionSuggestedBinding> bindings;
  bindings.reserve(pairs.size());
  for (const auto& [act, pathStr] : pairs) {
   XrPath bp = toPath(pathStr);
   if (bp != XR_NULL_PATH) bindings.push_back({act, bp});
  }
  if (bindings.empty()) return;
  XrInteractionProfileSuggestedBinding ipsb{XR_TYPE_INTERACTION_PROFILE_SUGGESTED_BINDING};
  ipsb.interactionProfile = profPath;
  ipsb.suggestedBindings = bindings.data();
  ipsb.countSuggestedBindings = static_cast<uint32_t>(bindings.size());
  g_vr.xr.suggestBindings(g_vr.instance, &ipsb);
 };

 const std::vector<std::pair<XrAction, const char*>> touchBindings{
  {g_vr.moveStickAction, "/user/hand/left/input/thumbstick"},
  {g_vr.turnStickAction, "/user/hand/right/input/thumbstick"},
  {g_vr.rightGripAction, "/user/hand/right/input/squeeze/value"},
  {g_vr.leftGripAction, "/user/hand/left/input/squeeze/value"},
  {g_vr.leftStickClickAction, "/user/hand/left/input/thumbstick/click"},
  {g_vr.leftPoseAction, "/user/hand/left/input/grip/pose"},
  {g_vr.rightPoseAction, "/user/hand/right/input/grip/pose"},
  {g_vr.rightAClickAction, "/user/hand/right/input/a/click"},
  {g_vr.leftTriggerAction, "/user/hand/left/input/trigger/value"},
  {g_vr.rightTriggerAction, "/user/hand/right/input/trigger/value"},
  {g_vr.leftAimPoseAction, "/user/hand/left/input/aim/pose"},
  {g_vr.rightAimPoseAction, "/user/hand/right/input/aim/pose"},
 };
 suggestProfile("/interaction_profiles/oculus/touch_controller", touchBindings);
 suggestProfile("/interaction_profiles/bytedance/pico4_controller", touchBindings);
 suggestProfile("/interaction_profiles/bytedance/pico_neo3_controller", touchBindings);
 suggestProfile("/interaction_profiles/valve/index_controller", touchBindings);
 suggestProfile("/interaction_profiles/khr/simple_controller", {
  {g_vr.leftPoseAction, "/user/hand/left/input/grip/pose"},
  {g_vr.rightPoseAction, "/user/hand/right/input/grip/pose"},
  {g_vr.leftAimPoseAction, "/user/hand/left/input/aim/pose"},
  {g_vr.rightAimPoseAction, "/user/hand/right/input/aim/pose"},
 });

 XrSessionActionSetsAttachInfo attach{XR_TYPE_SESSION_ACTION_SETS_ATTACH_INFO};
 attach.countActionSets = 1;
 attach.actionSets = &g_vr.actionSet;
 if (XR_FAILED(g_vr.xr.attachActionSets(g_vr.session, &attach))) return;

 auto makeSpace = [](XrAction act, XrSpace& out) {
  XrActionSpaceCreateInfo spaceCi{XR_TYPE_ACTION_SPACE_CREATE_INFO};
  spaceCi.action = act;
  spaceCi.poseInActionSpace.orientation = {0, 0, 0, 1};
  spaceCi.poseInActionSpace.position = {0, 0, 0};
  g_vr.xr.createActionSpace(g_vr.session, &spaceCi, &out);
 };
 makeSpace(g_vr.leftPoseAction, g_vr.leftHandSpace);
 makeSpace(g_vr.rightPoseAction, g_vr.rightHandSpace);
 makeSpace(g_vr.leftAimPoseAction, g_vr.leftAimSpace);
 makeSpace(g_vr.rightAimPoseAction, g_vr.rightAimSpace);

 g_vr.actionsReady = true;
 LogVr("OpenXR controller actions attached (GF2VR locomotion + Right-A floating panel + L/R trigger)");
}

XrQuaternionf MakeQuadFacingHead(const XrVector3f& quadPos, const XrVector3f& headPos) {
 // In OpenXR right-handed coords, +Z is quad front normal toward head, +Y is up.
 const float dx = headPos.x - quadPos.x;
 const float dz = headPos.z - quadPos.z;
 const float horiz = std::hypot(dx, dz);
 const float yaw = horiz > 1e-4f ? std::atan2(dx, dz) : 0.0f;
 const float dy = headPos.y - quadPos.y;
 const float pitch = horiz > 1e-4f ? std::clamp(-std::atan2(dy, horiz), -0.45f, 0.45f) : 0.0f;
 const float hy = yaw * 0.5f, hp = pitch * 0.5f;
 const PoseMath::Quaternion qy{0.0f, std::sin(hy), 0.0f, std::cos(hy)};
 const PoseMath::Quaternion qp{std::sin(hp), 0.0f, 0.0f, std::cos(hp)};
 PoseMath::Quaternion q = PoseMath::Multiply(qy, qp);
 if (!PoseMath::Normalize(q)) q = {};
 return {q.x, q.y, q.z, q.w};
}

void DrawPanelReticle(std::vector<uint8_t>& bgra, int w, int h, float u, float v, bool clicked) {
 const int cx = std::clamp(int(std::lround(u * float(w - 1))), 0, w - 1);
 const int cy = std::clamp(int(std::lround(v * float(h - 1))), 0, h - 1);
 const int rOuter = clicked ? 11 : 10;
 const int rInner = clicked ? 0 : 5;
 for (int dy = -rOuter - 2; dy <= rOuter + 2; ++dy) {
  const int py = cy + dy;
  if (py < 0 || py >= h) continue;
  for (int dx = -rOuter - 2; dx <= rOuter + 2; ++dx) {
   const int px = cx + dx;
   if (px < 0 || px >= w) continue;
   const float d = std::hypot(float(dx), float(dy));
   uint8_t* p = bgra.data() + (size_t(py) * size_t(w) + size_t(px)) * 4;
   if (d >= float(rInner) && d <= float(rOuter)) {
    // Bright orange when Trigger is pressed, bright cyan ring while aiming
    p[0] = clicked ? 40 : 255;
    p[1] = clicked ? 175 : 230;
    p[2] = clicked ? 255 : 50;
    p[3] = 255;
   } else if (d > float(rOuter) && d <= float(rOuter) + 2.0f) {
    // High-contrast dark outline
    p[0] = 10; p[1] = 16; p[2] = 24; p[3] = 255;
   }
  }
 }
}

bool EnsurePanelSwapchain(uint32_t w, uint32_t h) {
 if (g_vr.panelSwapchain.handle != XR_NULL_HANDLE && g_vr.panelSwapchain.width == w && g_vr.panelSwapchain.height == h) return true;
 if (g_vr.panelSwapchain.handle != XR_NULL_HANDLE && g_vr.xr.destroySwapchain) {
  g_vr.xr.destroySwapchain(g_vr.panelSwapchain.handle);
 }
 g_vr.panelSwapchain = {};
 XrSwapchainCreateInfo swci{XR_TYPE_SWAPCHAIN_CREATE_INFO};
 swci.usageFlags = XR_SWAPCHAIN_USAGE_COLOR_ATTACHMENT_BIT | XR_SWAPCHAIN_USAGE_SAMPLED_BIT | XR_SWAPCHAIN_USAGE_TRANSFER_DST_BIT;
 swci.format = g_vr.swapchainFormat;
 swci.sampleCount = 1;
 swci.width = w;
 swci.height = h;
 swci.faceCount = 1;
 swci.arraySize = 1;
 swci.mipCount = 1;
 if (XR_FAILED(g_vr.xr.createSwapchain(g_vr.session, &swci, &g_vr.panelSwapchain.handle))) return false;
 g_vr.panelSwapchain.width = w;
 g_vr.panelSwapchain.height = h;
 uint32_t imgCount = 0;
 g_vr.xr.enumSwapchainImages(g_vr.panelSwapchain.handle, 0, &imgCount, nullptr);
 g_vr.panelSwapchain.images.assign(imgCount, {XR_TYPE_SWAPCHAIN_IMAGE_D3D11_KHR});
 g_vr.xr.enumSwapchainImages(g_vr.panelSwapchain.handle, imgCount, &imgCount,
  reinterpret_cast<XrSwapchainImageBaseHeader*>(g_vr.panelSwapchain.images.data()));
 return !g_vr.panelSwapchain.images.empty();
}

void PollXrControllers(XrTime displayTime) {
 if (!g_vr.actionsReady || g_vr.session == XR_NULL_HANDLE) return;
 XrActiveActionSet activeSet{g_vr.actionSet, XR_NULL_PATH};
 XrActionsSyncInfo syncInfo{XR_TYPE_ACTIONS_SYNC_INFO};
 syncInfo.countActiveActionSets = 1;
 syncInfo.activeActionSets = &activeSet;
 if (XR_FAILED(g_vr.xr.syncActions(g_vr.session, &syncInfo))) return;

 ControllerInput ci{};
 ci.valid = true;

 XrActionStateGetInfo gi{XR_TYPE_ACTION_STATE_GET_INFO};
 XrActionStateVector2f vec2{XR_TYPE_ACTION_STATE_VECTOR2F};
 gi.action = g_vr.moveStickAction;
 if (XR_SUCCEEDED(g_vr.xr.getActionVec2(g_vr.session, &gi, &vec2)) && vec2.isActive) {
  ci.moveX = vec2.currentState.x;
  ci.moveY = vec2.currentState.y;
 }
 gi.action = g_vr.turnStickAction;
 vec2 = {XR_TYPE_ACTION_STATE_VECTOR2F};
 if (XR_SUCCEEDED(g_vr.xr.getActionVec2(g_vr.session, &gi, &vec2)) && vec2.isActive) {
  ci.turnX = vec2.currentState.x;
 }
 XrActionStateFloat flt{XR_TYPE_ACTION_STATE_FLOAT};
 gi.action = g_vr.rightGripAction;
 if (XR_SUCCEEDED(g_vr.xr.getActionFloat(g_vr.session, &gi, &flt)) && flt.isActive) {
  ci.rightGrip = flt.currentState;
 }
 flt = {XR_TYPE_ACTION_STATE_FLOAT};
 gi.action = g_vr.leftGripAction;
 if (XR_SUCCEEDED(g_vr.xr.getActionFloat(g_vr.session, &gi, &flt)) && flt.isActive) {
  ci.leftGripPressed = flt.currentState >= 0.65f;
 }
 float leftTrig = 0.0f, rightTrig = 0.0f;
 flt = {XR_TYPE_ACTION_STATE_FLOAT};
 gi.action = g_vr.leftTriggerAction;
 if (XR_SUCCEEDED(g_vr.xr.getActionFloat(g_vr.session, &gi, &flt)) && flt.isActive) leftTrig = flt.currentState;
 flt = {XR_TYPE_ACTION_STATE_FLOAT};
 gi.action = g_vr.rightTriggerAction;
 if (XR_SUCCEEDED(g_vr.xr.getActionFloat(g_vr.session, &gi, &flt)) && flt.isActive) rightTrig = flt.currentState;

 XrActionStateBoolean bl{XR_TYPE_ACTION_STATE_BOOLEAN};
 gi.action = g_vr.leftStickClickAction;
 if (XR_SUCCEEDED(g_vr.xr.getActionBool(g_vr.session, &gi, &bl)) && bl.isActive) {
  ci.leftStickClick = bl.currentState != XR_FALSE;
 }
 bool rightAClick = false;
 bl = {XR_TYPE_ACTION_STATE_BOOLEAN};
 gi.action = g_vr.rightAClickAction;
 if (XR_SUCCEEDED(g_vr.xr.getActionBool(g_vr.session, &gi, &bl)) && bl.isActive) {
  rightAClick = bl.currentState != XR_FALSE;
 }

 XrSpaceLocation leftHandLoc{XR_TYPE_SPACE_LOCATION};
 if (g_vr.leftHandSpace != XR_NULL_HANDLE && g_vr.localSpace != XR_NULL_HANDLE) {
  if (XR_SUCCEEDED(g_vr.xr.locateSpace(g_vr.leftHandSpace, g_vr.localSpace, displayTime, &leftHandLoc)) &&
      (leftHandLoc.locationFlags & XR_SPACE_LOCATION_POSITION_VALID_BIT)) {
   ci.leftHandPoseValid = true;
   ci.leftHandUnity = OpenXrPoseToUnity(
    {leftHandLoc.pose.position.x, leftHandLoc.pose.position.y, leftHandLoc.pose.position.z},
    {leftHandLoc.pose.orientation.x, leftHandLoc.pose.orientation.y, leftHandLoc.pose.orientation.z, leftHandLoc.pose.orientation.w});
  }
 }

 XrSpaceLocation rightHandLoc{XR_TYPE_SPACE_LOCATION};
 bool rightHandOk = false;
 if (g_vr.rightHandSpace != XR_NULL_HANDLE && g_vr.localSpace != XR_NULL_HANDLE) {
  if (XR_SUCCEEDED(g_vr.xr.locateSpace(g_vr.rightHandSpace, g_vr.localSpace, displayTime, &rightHandLoc)) &&
      (rightHandLoc.locationFlags & XR_SPACE_LOCATION_POSITION_VALID_BIT)) {
   rightHandOk = true;
   ci.rightHandPoseValid = true;
   ci.rightHandUnity = OpenXrPoseToUnity(
    {rightHandLoc.pose.position.x, rightHandLoc.pose.position.y, rightHandLoc.pose.position.z},
    {rightHandLoc.pose.orientation.x, rightHandLoc.pose.orientation.y, rightHandLoc.pose.orientation.z, rightHandLoc.pose.orientation.w});
  }
 }

 // Right A button toggles Floating EAI Panel at Right Hand position facing the user's head.
 if (rightAClick && !g_vr.prevRightAClick) {
  g_vr.vrPanelActive = !g_vr.vrPanelActive;
  InteractionPanel::SetVrPanelOpen(g_vr.vrPanelActive);
  if (g_vr.vrPanelActive) {
   XrVector3f headPos{0.0f, 0.0f, 0.0f};
   if (g_vr.lastLocatedPoseValid) {
    headPos.x = (g_vr.lastLocatedPose[0].position.x + g_vr.lastLocatedPose[1].position.x) * 0.5f;
    headPos.y = (g_vr.lastLocatedPose[0].position.y + g_vr.lastLocatedPose[1].position.y) * 0.5f;
    headPos.z = (g_vr.lastLocatedPose[0].position.z + g_vr.lastLocatedPose[1].position.z) * 0.5f;
   }
   XrVector3f spawnPos{headPos.x, headPos.y - 0.05f, headPos.z - 0.65f};
   if (rightHandOk) {
    spawnPos = {rightHandLoc.pose.position.x, rightHandLoc.pose.position.y + 0.14f, rightHandLoc.pose.position.z};
   }
   g_vr.vrPanelPose.position = spawnPos;
   g_vr.vrPanelPose.orientation = MakeQuadFacingHead(spawnPos, headPos);
   LogVr("Floating VR EAI panel OPENED at right hand");
  } else {
   g_vr.vrPanelHit = false;
   g_vr.vrPanelTriggerDown = false;
   LogVr("Floating VR EAI panel CLOSED");
  }
 }
 g_vr.prevRightAClick = rightAClick;

 // Always update persistent 3D laser beam poses for BOTH controllers, and raycast against floating panel if open.
 g_vr.vrPanelHit = false;
 g_vr.vrPanelTriggerDown = false;
 {
  struct HandRay { XrSpace space; float trigger; int idx; };
  HandRay rays[2]{{g_vr.leftAimSpace, leftTrig, 0}, {g_vr.rightAimSpace, rightTrig, 1}};
  float bestDist = 999.0f;
  float bestU = 0.5f, bestV = 0.5f;
  bool bestTrig = false;
  bool anyHit = false;
  for (const auto& hr : rays) {
   auto& beam = g_vr.laserBeams[hr.idx];
   beam.valid = false;
   if (hr.space == XR_NULL_HANDLE || g_vr.localSpace == XR_NULL_HANDLE) continue;
   XrSpaceLocation aimLoc{XR_TYPE_SPACE_LOCATION};
   if (XR_SUCCEEDED(g_vr.xr.locateSpace(hr.space, g_vr.localSpace, displayTime, &aimLoc)) &&
       (aimLoc.locationFlags & XR_SPACE_LOCATION_POSITION_VALID_BIT) &&
       (aimLoc.locationFlags & XR_SPACE_LOCATION_ORIENTATION_VALID_BIT)) {
    PoseMath::Quaternion aq{aimLoc.pose.orientation.x, aimLoc.pose.orientation.y, aimLoc.pose.orientation.z, aimLoc.pose.orientation.w};
    if (!PoseMath::Normalize(aq)) aq = {};
    const PoseMath::Vector3 fwd = PoseMath::Rotate(aq, {0.0f, 0.0f, -1.0f});
    beam.valid = true;
    beam.origin = aimLoc.pose.position;
    beam.dir = {fwd.x, fwd.y, fwd.z};
    beam.length = 2.5f;
    beam.triggerDown = hr.trigger >= 0.55f;

    if (g_vr.vrPanelActive) {
     float u = 0, v = 0, dist = 0;
     if (IntersectRayQuadXr(
          {aimLoc.pose.position.x, aimLoc.pose.position.y, aimLoc.pose.position.z},
          {aimLoc.pose.orientation.x, aimLoc.pose.orientation.y, aimLoc.pose.orientation.z, aimLoc.pose.orientation.w},
          {g_vr.vrPanelPose.position.x, g_vr.vrPanelPose.position.y, g_vr.vrPanelPose.position.z},
          {g_vr.vrPanelPose.orientation.x, g_vr.vrPanelPose.orientation.y, g_vr.vrPanelPose.orientation.z, g_vr.vrPanelPose.orientation.w},
          g_vr.vrPanelWidthM, g_vr.vrPanelHeightM, u, v, dist)) {
      beam.length = dist;
      const bool trig = hr.trigger >= 0.55f;
      if (!anyHit || (trig && !bestTrig) || (trig == bestTrig && dist < bestDist)) {
       anyHit = true;
       bestDist = dist;
       bestU = u;
       bestV = v;
       bestTrig = trig;
      }
     }
    }
   }
  }
  if (g_vr.vrPanelActive) {
   g_vr.prevGameTriggerDown = false;
   if (anyHit) {
    g_vr.vrPanelHit = true;
    g_vr.vrPanelHitU = bestU;
    g_vr.vrPanelHitV = bestV;
    g_vr.vrPanelTriggerDown = bestTrig;
    int wheel = 0;
    if (std::abs(ci.moveY) > 0.55f) wheel = ci.moveY > 0.0f ? 60 : -60;
    InteractionPanel::InjectVrPointer(bestU, bestV, bestTrig, wheel);
    ci.moveX = 0.0f;
    ci.moveY = 0.0f;
   } else {
    InteractionPanel::InjectVrPointer(g_vr.vrPanelHitU, g_vr.vrPanelHitV, false, 0);
   }
  } else {
   // Floating panel is closed: allow Left or Right Index Trigger to synthesize a real Win32 mouse click
   // on the game window (e.g. clicking "Enter Game" on the title screen or 2D menus without a desktop mouse).
   const bool trigDown = (leftTrig >= 0.60f) || (rightTrig >= 0.60f);
   if (trigDown != g_vr.prevGameTriggerDown) {
    g_vr.prevGameTriggerDown = trigDown;
    HWND targetHwnd = g_vr.gameWindow;
    if (!targetHwnd || !IsWindow(targetHwnd)) {
     DXGI_SWAP_CHAIN_DESC sd{};
     if (g_vr.primarySwapChain && SUCCEEDED(g_vr.primarySwapChain->GetDesc(&sd))) targetHwnd = sd.OutputWindow;
    }
    if (targetHwnd && IsWindow(targetHwnd)) {
     RECT rc{};
     POINT origin{0, 0};
     if (GetClientRect(targetHwnd, &rc) && ClientToScreen(targetHwnd, &origin) && rc.right > 0 && rc.bottom > 0) {
      // Project active aiming hand ray onto game screen if available, otherwise click center of game window.
      float su = 0.5f, sv = 0.5f;
      const int activeIdx = (rightTrig >= 0.60f) ? 1 : (leftTrig >= 0.60f ? 0 : (g_vr.laserBeams[1].valid ? 1 : 0));
      if (g_vr.laserBeams[activeIdx].valid && g_vr.lastLocatedPoseValid) {
       PoseMath::Quaternion hq{
        g_vr.lastLocatedPose[0].orientation.x, g_vr.lastLocatedPose[0].orientation.y,
        g_vr.lastLocatedPose[0].orientation.z, g_vr.lastLocatedPose[0].orientation.w};
       if (PoseMath::Normalize(hq)) {
        const auto& d = g_vr.laserBeams[activeIdx].dir;
        const PoseMath::Vector3 localDir = PoseMath::Rotate(PoseMath::Inverse(hq), {d.x, d.y, d.z});
        if (localDir.z < -0.05f) {
         const float tx = localDir.x / (-localDir.z);
         const float ty = localDir.y / (-localDir.z);
         su = std::clamp(0.5f + tx * 0.55f, 0.05f, 0.95f);
         sv = std::clamp(0.5f - ty * 0.55f, 0.05f, 0.95f);
        }
       }
      }
      const int sx = origin.x + int(std::lround(su * float(rc.right - 1)));
      const int sy = origin.y + int(std::lround(sv * float(rc.bottom - 1)));
      SetCursorPos(sx, sy);
      INPUT inp{};
      inp.type = INPUT_MOUSE;
      inp.mi.dwFlags = trigDown ? MOUSEEVENTF_LEFTDOWN : MOUSEEVENTF_LEFTUP;
      SendInput(1, &inp, sizeof(INPUT));
     }
    }
   }
  }
 }

 std::lock_guard lock(g_vr.controllerMutex);
 g_vr.controller = ci;
}

bool InitXrSession(ID3D11Device* nativeDevice) {
 if (g_vr.session != XR_NULL_HANDLE) return true;
 const ULONGLONG now = GetTickCount64();
 if (g_vr.sessionInitAttempted && now - g_vr.lastInitAttemptTick < 3000) return false;
 g_vr.sessionInitAttempted = true;
 g_vr.lastInitAttemptTick = now;

 if (!LoadOpenXrLoader()) return false;
 if (!ResolveXr(XR_NULL_HANDLE, "xrCreateInstance", g_vr.xr.createInstance)) {
  SetStatus("OpenXR 初始化失敗", "xrCreateInstance unavailable");
  return false;
 }

 const char* exts[] = {XR_KHR_D3D11_ENABLE_EXTENSION_NAME};
 XrInstanceCreateInfo ici{XR_TYPE_INSTANCE_CREATE_INFO};
 std::strncpy(ici.applicationInfo.applicationName, "EndfieldAnimationImporter", XR_MAX_APPLICATION_NAME_SIZE - 1);
 ici.applicationInfo.applicationVersion = 1;
 std::strncpy(ici.applicationInfo.engineName, "EAI-OpenXR", XR_MAX_ENGINE_NAME_SIZE - 1);
 ici.applicationInfo.engineVersion = 1;
 ici.applicationInfo.apiVersion = XR_MAKE_VERSION(1, 0, 0);
 ici.enabledExtensionCount = 1;
 ici.enabledExtensionNames = exts;

 XrResult res = g_vr.xr.createInstance(&ici, &g_vr.instance);
 if (XR_FAILED(res) || g_vr.instance == XR_NULL_HANDLE) {
  SetStatus("無法連線 OpenXR（請先開啟 SteamVR / VDXR）", "xrCreateInstance failed: " + std::to_string(int(res)));
  LogVr("xrCreateInstance failed: " + std::to_string(int(res)));
  return false;
 }

 bool ok =
  ResolveXr(g_vr.instance, "xrDestroyInstance", g_vr.xr.destroyInstance) &&
  ResolveXr(g_vr.instance, "xrGetInstanceProperties", g_vr.xr.getInstanceProperties) &&
  ResolveXr(g_vr.instance, "xrGetSystem", g_vr.xr.getSystem) &&
  ResolveXr(g_vr.instance, "xrEnumerateViewConfigurationViews", g_vr.xr.enumViewConfigs) &&
  ResolveXr(g_vr.instance, "xrGetD3D11GraphicsRequirementsKHR", g_vr.xr.getD3d11Reqs) &&
  ResolveXr(g_vr.instance, "xrCreateSession", g_vr.xr.createSession) &&
  ResolveXr(g_vr.instance, "xrDestroySession", g_vr.xr.destroySession) &&
  ResolveXr(g_vr.instance, "xrCreateReferenceSpace", g_vr.xr.createReferenceSpace) &&
  ResolveXr(g_vr.instance, "xrDestroySpace", g_vr.xr.destroySpace) &&
  ResolveXr(g_vr.instance, "xrEnumerateSwapchainFormats", g_vr.xr.enumSwapchainFormats) &&
  ResolveXr(g_vr.instance, "xrCreateSwapchain", g_vr.xr.createSwapchain) &&
  ResolveXr(g_vr.instance, "xrDestroySwapchain", g_vr.xr.destroySwapchain) &&
  ResolveXr(g_vr.instance, "xrEnumerateSwapchainImages", g_vr.xr.enumSwapchainImages) &&
  ResolveXr(g_vr.instance, "xrPollEvent", g_vr.xr.pollEvent) &&
  ResolveXr(g_vr.instance, "xrBeginSession", g_vr.xr.beginSession) &&
  ResolveXr(g_vr.instance, "xrEndSession", g_vr.xr.endSession) &&
  ResolveXr(g_vr.instance, "xrWaitFrame", g_vr.xr.waitFrame) &&
  ResolveXr(g_vr.instance, "xrBeginFrame", g_vr.xr.beginFrame) &&
  ResolveXr(g_vr.instance, "xrEndFrame", g_vr.xr.endFrame) &&
  ResolveXr(g_vr.instance, "xrLocateViews", g_vr.xr.locateViews) &&
  ResolveXr(g_vr.instance, "xrAcquireSwapchainImage", g_vr.xr.acquireImage) &&
  ResolveXr(g_vr.instance, "xrWaitSwapchainImage", g_vr.xr.waitImage) &&
  ResolveXr(g_vr.instance, "xrReleaseSwapchainImage", g_vr.xr.releaseImage);
 if (!ok) {
  DestroyXrSession();
  SetStatus("OpenXR 函式解析失敗", "Missing required OpenXR entry points");
  return false;
 }

 XrInstanceProperties props{XR_TYPE_INSTANCE_PROPERTIES};
 if (XR_SUCCEEDED(g_vr.xr.getInstanceProperties(g_vr.instance, &props))) {
  std::lock_guard lock(g_vr.statusMutex);
  g_vr.runtimeName = props.runtimeName;
 }

 XrSystemGetInfo sgi{XR_TYPE_SYSTEM_GET_INFO};
 sgi.formFactor = XR_FORM_FACTOR_HEAD_MOUNTED_DISPLAY;
 res = g_vr.xr.getSystem(g_vr.instance, &sgi, &g_vr.systemId);
 if (XR_FAILED(res) || g_vr.systemId == XR_NULL_SYSTEM_ID) {
  DestroyXrSession();
  SetStatus("偵測不到 VR 頭顯", "xrGetSystem failed: " + std::to_string(int(res)));
  return false;
 }

 XrGraphicsRequirementsD3D11KHR reqs{XR_TYPE_GRAPHICS_REQUIREMENTS_D3D11_KHR};
 res = g_vr.xr.getD3d11Reqs(g_vr.instance, g_vr.systemId, &reqs);
 if (XR_FAILED(res)) {
  DestroyXrSession();
  SetStatus("OpenXR D3D11 需求查詢失敗", "xrGetD3D11GraphicsRequirementsKHR failed");
  return false;
 }

 if (!EnsureBlitPipeline(nativeDevice)) {
  DestroyXrSession();
  SetStatus("VR D3D11 著色器初始化失敗", "EnsureBlitPipeline failed");
  return false;
 }

 XrGraphicsBindingD3D11KHR binding{XR_TYPE_GRAPHICS_BINDING_D3D11_KHR};
 binding.device = nativeDevice;
 XrSessionCreateInfo sci{XR_TYPE_SESSION_CREATE_INFO};
 sci.next = &binding;
 sci.systemId = g_vr.systemId;
 res = g_vr.xr.createSession(g_vr.instance, &sci, &g_vr.session);
 if (XR_FAILED(res) || g_vr.session == XR_NULL_HANDLE) {
  DestroyXrSession();
  SetStatus("建立 OpenXR 工作階段失敗", "xrCreateSession failed: " + std::to_string(int(res)));
  return false;
 }

 XrReferenceSpaceCreateInfo rsci{XR_TYPE_REFERENCE_SPACE_CREATE_INFO};
 rsci.referenceSpaceType = XR_REFERENCE_SPACE_TYPE_LOCAL;
 rsci.poseInReferenceSpace.orientation = {0, 0, 0, 1};
 rsci.poseInReferenceSpace.position = {0, 0, 0};
 res = g_vr.xr.createReferenceSpace(g_vr.session, &rsci, &g_vr.localSpace);
 if (XR_FAILED(res)) {
  DestroyXrSession();
  SetStatus("建立 OpenXR 參考空間失敗", "xrCreateReferenceSpace failed");
  return false;
 }

 uint32_t fmtCount = 0;
 g_vr.xr.enumSwapchainFormats(g_vr.session, 0, &fmtCount, nullptr);
 std::vector<int64_t> fmts(fmtCount);
 if (fmtCount) g_vr.xr.enumSwapchainFormats(g_vr.session, fmtCount, &fmtCount, fmts.data());
 g_vr.swapchainFormat = DXGI_FORMAT_R8G8B8A8_UNORM_SRGB;
 bool foundSrgb = false, foundUnorm = false;
 for (auto f : fmts) {
  if (f == DXGI_FORMAT_R8G8B8A8_UNORM_SRGB) foundSrgb = true;
  if (f == DXGI_FORMAT_R8G8B8A8_UNORM) foundUnorm = true;
 }
 if (!foundSrgb && foundUnorm) g_vr.swapchainFormat = DXGI_FORMAT_R8G8B8A8_UNORM;
 else if (!foundSrgb && !fmts.empty()) g_vr.swapchainFormat = fmts.front();

 uint32_t viewCount = 0;
 g_vr.xr.enumViewConfigs(g_vr.instance, g_vr.systemId, XR_VIEW_CONFIGURATION_TYPE_PRIMARY_STEREO, 0, &viewCount, nullptr);
 if (viewCount < 2) {
  DestroyXrSession();
  SetStatus("頭顯不支援雙眼立體視圖", "View count < 2");
  return false;
 }
 std::vector<XrViewConfigurationView> viewConfigs(viewCount, {XR_TYPE_VIEW_CONFIGURATION_VIEW});
 g_vr.xr.enumViewConfigs(g_vr.instance, g_vr.systemId, XR_VIEW_CONFIGURATION_TYPE_PRIMARY_STEREO, viewCount, &viewCount, viewConfigs.data());

 float rScale = 0.85f;
 { std::lock_guard lock(g_vr.settingsMutex); rScale = std::clamp(g_vr.settings.renderScale, 0.50f, 1.20f); }
 for (int eye = 0; eye < 2; ++eye) {
  auto& sc = g_vr.swapchains[eye];
  sc.width = AlignEyeDimension(uint32_t(std::lround(viewConfigs[eye].recommendedImageRectWidth * rScale)));
  sc.height = AlignEyeDimension(uint32_t(std::lround(viewConfigs[eye].recommendedImageRectHeight * rScale)));
  XrSwapchainCreateInfo swci{XR_TYPE_SWAPCHAIN_CREATE_INFO};
  swci.usageFlags = XR_SWAPCHAIN_USAGE_COLOR_ATTACHMENT_BIT | XR_SWAPCHAIN_USAGE_SAMPLED_BIT;
  swci.format = g_vr.swapchainFormat;
  swci.sampleCount = 1;
  swci.width = sc.width;
  swci.height = sc.height;
  swci.faceCount = 1;
  swci.arraySize = 1;
  swci.mipCount = 1;
  res = g_vr.xr.createSwapchain(g_vr.session, &swci, &sc.handle);
  if (XR_FAILED(res)) {
   DestroyXrSession();
   SetStatus("建立 OpenXR Swapchain 失敗", "xrCreateSwapchain failed");
   return false;
  }
  uint32_t imgCount = 0;
  g_vr.xr.enumSwapchainImages(sc.handle, 0, &imgCount, nullptr);
  sc.images.assign(imgCount, {XR_TYPE_SWAPCHAIN_IMAGE_D3D11_KHR});
  g_vr.xr.enumSwapchainImages(sc.handle, imgCount, &imgCount, reinterpret_cast<XrSwapchainImageBaseHeader*>(sc.images.data()));
  sc.rtvs.resize(imgCount, nullptr);
  D3D11_RENDER_TARGET_VIEW_DESC rtvDesc{};
  rtvDesc.Format = static_cast<DXGI_FORMAT>(g_vr.swapchainFormat);
  rtvDesc.ViewDimension = D3D11_RTV_DIMENSION_TEXTURE2D;
  for (uint32_t i = 0; i < imgCount; ++i) {
   if (FAILED(nativeDevice->CreateRenderTargetView(sc.images[i].texture, &rtvDesc, &sc.rtvs[i]))) {
    DestroyXrSession();
    SetStatus("建立 VR 渲染目標失敗", "CreateRenderTargetView failed");
    return false;
   }
  }
 }

 InitXrActions();
 {
  std::lock_guard lock(g_vr.statusMutex);
  g_vr.eyeWidth = g_vr.swapchains[0].width;
  g_vr.eyeHeight = g_vr.swapchains[0].height;
  g_vr.status = "OpenXR 已連線，等待頭顯就緒…";
  g_vr.lastError.clear();
 }
 LogVr("OpenXR session initialized (" + std::to_string(g_vr.swapchains[0].width) + "x" + std::to_string(g_vr.swapchains[0].height) + ")");
 return true;
}

void PollXrEvents() {
 if (g_vr.instance == XR_NULL_HANDLE) return;
 XrEventDataBuffer ev{XR_TYPE_EVENT_DATA_BUFFER};
 while (g_vr.xr.pollEvent(g_vr.instance, &ev) == XR_SUCCESS) {
  if (ev.type == XR_TYPE_EVENT_DATA_SESSION_STATE_CHANGED) {
   const auto* sc = reinterpret_cast<const XrEventDataSessionStateChanged*>(&ev);
   g_vr.sessionState = sc->state;
   if (sc->state == XR_SESSION_STATE_READY && !g_vr.xrSessionBegan) {
    XrSessionBeginInfo sbi{XR_TYPE_SESSION_BEGIN_INFO};
    sbi.primaryViewConfigurationType = XR_VIEW_CONFIGURATION_TYPE_PRIMARY_STEREO;
    if (XR_SUCCEEDED(g_vr.xr.beginSession(g_vr.session, &sbi))) {
     g_vr.xrSessionBegan = true;
     std::lock_guard lock(g_vr.statusMutex);
     g_vr.sessionRunning = true;
     g_vr.status = "VR 串流中 (" + g_vr.runtimeName + ")";
     g_vr.lastError.clear();
    }
   } else if (sc->state == XR_SESSION_STATE_STOPPING && g_vr.xrSessionBegan) {
    g_vr.xr.endSession(g_vr.session);
    g_vr.xrSessionBegan = false;
    std::lock_guard lock(g_vr.statusMutex);
    g_vr.sessionRunning = false;
    g_vr.status = "VR 已暫停";
   } else if (sc->state == XR_SESSION_STATE_EXITING || sc->state == XR_SESSION_STATE_LOSS_PENDING) {
    g_vr.wantStreaming = false;
    DestroyXrSession();
    SetStatus("VR 工作階段已結束");
    return;
   }
  }
  ev = {XR_TYPE_EVENT_DATA_BUFFER};
 }
}

void SubmitXrFrame(ID3D11Texture2D* backBuffer) {
 PollXrEvents();
 if (!g_vr.xrSessionBegan || g_vr.session == XR_NULL_HANDLE) return;

 Settings curSettings{};
 {
  std::lock_guard lock(g_vr.settingsMutex);
  curSettings = g_vr.settings;
 }

 if (g_vr.dualEyeClearPending.exchange(false)) {
  for (int i = 0; i < 2; ++i) {
   if (g_vr.dualEyeSrv[i]) { g_vr.dualEyeSrv[i]->Release(); g_vr.dualEyeSrv[i] = nullptr; }
   g_vr.dualEyeBoundPtr[i] = nullptr;
   g_vr.dualEyeW[i] = g_vr.dualEyeH[i] = 0;
  }
 }

 void* dualPtrs[2]{};
 bool dualAsym = true;
 float dualVfov = 90.0f;
 float dualAspect = 0.0f;
 XrPosef dualPose[2]{};
 bool dualPoseValid = false;
 {
  std::lock_guard lock(g_vr.dualEyeMutex);
  dualPtrs[0] = g_vr.dualEyeRawPtr[0];
  dualPtrs[1] = g_vr.dualEyeRawPtr[1];
  dualAsym = g_vr.dualEyeAsymmetric;
  dualVfov = g_vr.dualEyeVfov;
  dualAspect = g_vr.dualEyeAspect;
  dualPose[0] = g_vr.dualEyeXrPose[0];
  dualPose[1] = g_vr.dualEyeXrPose[1];
  dualPoseValid = g_vr.dualEyeXrPoseValid;
 }
 const bool useTrueDualEye =
  (curSettings.renderMode == static_cast<int>(RenderMode::TrueDualEye)) &&
  dualPtrs[0] && dualPtrs[1] &&
  ResolveDualEyeSrv(0, dualPtrs[0]) && ResolveDualEyeSrv(1, dualPtrs[1]);

 if (!useTrueDualEye) {
  const int eyeHint = g_vr.renderedEye.load();
  if (curSettings.renderMode == static_cast<int>(RenderMode::Mono6Dof) ||
      curSettings.renderMode == static_cast<int>(RenderMode::TrueDualEye) || eyeHint < 0) {
   CaptureBackbufferToEyeCopy(backBuffer, 0);
   CaptureBackbufferToEyeCopy(backBuffer, 1);
   if (g_vr.lastLocatedPoseValid) {
    g_vr.eyeCapturedPose[0] = g_vr.lastLocatedPose[0];
    g_vr.eyeCapturedPose[1] = g_vr.lastLocatedPose[1];
    g_vr.eyeCapturedPoseValid[0] = g_vr.eyeCapturedPoseValid[1] = true;
   }
  } else {
   const int slot = (eyeHint == 1) ? 1 : 0;
   CaptureBackbufferToEyeCopy(backBuffer, slot);
   if (g_vr.lastLocatedPoseValid) {
    g_vr.eyeCapturedPose[slot] = g_vr.lastLocatedPose[slot];
    g_vr.eyeCapturedPoseValid[slot] = true;
   }
   if (!g_vr.eyeCopyValid[1 - slot]) {
    CaptureBackbufferToEyeCopy(backBuffer, 1 - slot);
    if (g_vr.lastLocatedPoseValid) {
     g_vr.eyeCapturedPose[1 - slot] = g_vr.lastLocatedPose[1 - slot];
     g_vr.eyeCapturedPoseValid[1 - slot] = true;
    }
   }
  }
 }

 XrFrameWaitInfo fwi{XR_TYPE_FRAME_WAIT_INFO};
 XrFrameState fs{XR_TYPE_FRAME_STATE};
 if (XR_FAILED(g_vr.xr.waitFrame(g_vr.session, &fwi, &fs))) return;

 XrFrameBeginInfo fbi{XR_TYPE_FRAME_BEGIN_INFO};
 if (XR_FAILED(g_vr.xr.beginFrame(g_vr.session, &fbi))) return;

 PollXrControllers(fs.predictedDisplayTime);

 XrViewLocateInfo vli{XR_TYPE_VIEW_LOCATE_INFO};
 vli.viewConfigurationType = XR_VIEW_CONFIGURATION_TYPE_PRIMARY_STEREO;
 vli.displayTime = fs.predictedDisplayTime;
 vli.space = g_vr.localSpace;
 XrViewState vs{XR_TYPE_VIEW_STATE};
 XrView views[2]{{XR_TYPE_VIEW}, {XR_TYPE_VIEW}};
 uint32_t viewCount = 0;
 const bool located = XR_SUCCEEDED(g_vr.xr.locateViews(g_vr.session, &vli, &vs, 2, &viewCount, views)) && viewCount == 2;

 if (located && (vs.viewStateFlags & XR_VIEW_STATE_ORIENTATION_VALID_BIT)) {
  g_vr.lastLocatedPose[0] = views[0].pose;
  g_vr.lastLocatedPose[1] = views[1].pose;
  g_vr.lastLocatedPoseValid = true;
  const UnityPose leftU = OpenXrPoseToUnity(
   {views[0].pose.position.x, views[0].pose.position.y, views[0].pose.position.z},
   {views[0].pose.orientation.x, views[0].pose.orientation.y, views[0].pose.orientation.z, views[0].pose.orientation.w});
  const UnityPose rightU = OpenXrPoseToUnity(
   {views[1].pose.position.x, views[1].pose.position.y, views[1].pose.position.z},
   {views[1].pose.orientation.x, views[1].pose.orientation.y, views[1].pose.orientation.z, views[1].pose.orientation.w});

  UnityPose center{};
  center.position = {
   (leftU.position.x + rightU.position.x) * 0.5f,
   (leftU.position.y + rightU.position.y) * 0.5f,
   (leftU.position.z + rightU.position.z) * 0.5f
  };
  center.rotation = PoseMath::Nlerp(leftU.rotation, rightU.rotation, 0.5f);
  const auto invCenter = PoseMath::Inverse(center.rotation);

  TrackingSnapshot snap{};
  snap.valid = true;
  snap.head = center;
  snap.eyeOffsetLocal[0] = PoseMath::Rotate(invCenter, {
   leftU.position.x - center.position.x, leftU.position.y - center.position.y, leftU.position.z - center.position.z});
  snap.eyeOffsetLocal[1] = PoseMath::Rotate(invCenter, {
   rightU.position.x - center.position.x, rightU.position.y - center.position.y, rightU.position.z - center.position.z});
  snap.eyeRotLocal[0] = PoseMath::Multiply(invCenter, leftU.rotation);
  if (!PoseMath::Normalize(snap.eyeRotLocal[0])) snap.eyeRotLocal[0] = {};
  snap.eyeRotLocal[1] = PoseMath::Multiply(invCenter, rightU.rotation);
  if (!PoseMath::Normalize(snap.eyeRotLocal[1])) snap.eyeRotLocal[1] = {};
  for (int i = 0; i < 2; ++i) {
   snap.fov[i] = {views[i].fov.angleLeft, views[i].fov.angleRight, views[i].fov.angleUp, views[i].fov.angleDown};
   snap.xrEyePose[i].position = {views[i].pose.position.x, views[i].pose.position.y, views[i].pose.position.z};
   snap.xrEyePose[i].orientation = {views[i].pose.orientation.x, views[i].pose.orientation.y, views[i].pose.orientation.z, views[i].pose.orientation.w};
  }
  snap.recommendedVerticalFov = VerticalFovDegrees(snap.fov[0]);
  {
   std::lock_guard lock(g_vr.trackingMutex);
   snap.frameIndex = g_vr.tracking.frameIndex + 1;
   g_vr.tracking = snap;
  }
 }

 XrCompositionLayerProjection projLayer{XR_TYPE_COMPOSITION_LAYER_PROJECTION};
 XrCompositionLayerProjectionView projViews[2]{{XR_TYPE_COMPOSITION_LAYER_PROJECTION_VIEW}, {XR_TYPE_COMPOSITION_LAYER_PROJECTION_VIEW}};
 XrCompositionLayerQuad quadLayer{XR_TYPE_COMPOSITION_LAYER_QUAD};
 const XrCompositionLayerBaseHeader* layers[2]{};
 uint32_t layerCount = 0;

 if (fs.shouldRender && located && (useTrueDualEye || (g_vr.eyeCopyValid[0] && g_vr.eyeCopyValid[1]))) {
  SavedD3DState saved{};
  saved.Capture(g_vr.context);
  bool allRendered = true;
  for (int eye = 0; eye < 2; ++eye) {
   auto& sc = g_vr.swapchains[eye];
   uint32_t imgIndex = 0;
   XrSwapchainImageAcquireInfo ai{XR_TYPE_SWAPCHAIN_IMAGE_ACQUIRE_INFO};
   if (XR_FAILED(g_vr.xr.acquireImage(sc.handle, &ai, &imgIndex)) || imgIndex >= sc.rtvs.size()) { allRendered = false; break; }
   XrSwapchainImageWaitInfo wi{XR_TYPE_SWAPCHAIN_IMAGE_WAIT_INFO};
   wi.timeout = XR_INFINITE_DURATION;
   if (XR_FAILED(g_vr.xr.waitImage(sc.handle, &wi))) {
    XrSwapchainImageReleaseInfo ri{XR_TYPE_SWAPCHAIN_IMAGE_RELEASE_INFO};
    g_vr.xr.releaseImage(sc.handle, &ri);
    allRendered = false;
    break;
   }
   if (useTrueDualEye) {
    if (dualAsym) {
     BlitDirectEyeToRtv(g_vr.dualEyeSrv[eye], sc.rtvs[imgIndex],
                        g_vr.dualEyeW[eye], g_vr.dualEyeH[eye], g_vr.dualEyeFmt[eye],
                        sc.width, sc.height, curSettings.dualEyeFlipY, curSettings.sharpen);
    } else {
     BlitSrvToRtv(g_vr.dualEyeSrv[eye], sc.rtvs[imgIndex],
                  g_vr.dualEyeW[eye], g_vr.dualEyeH[eye], g_vr.dualEyeFmt[eye],
                  sc.width, sc.height, views[eye].fov, dualVfov, curSettings.dualEyeFlipY, curSettings.sharpen, dualAspect);
    }
   } else {
    const float renderedVfov = VerticalFovDegrees({views[0].fov.angleLeft, views[0].fov.angleRight, views[0].fov.angleUp, views[0].fov.angleDown});
    BlitSrvToRtv(g_vr.eyeCopySrv[eye], sc.rtvs[imgIndex],
                 g_vr.eyeCopyW, g_vr.eyeCopyH, g_vr.eyeCopyFmt,
                 sc.width, sc.height, views[eye].fov, renderedVfov, false, curSettings.sharpen);
   }
   DrawLaserBeamsToRtv(sc.rtvs[imgIndex], sc.width, sc.height, views[eye]);
   XrSwapchainImageReleaseInfo ri{XR_TYPE_SWAPCHAIN_IMAGE_RELEASE_INFO};
   g_vr.xr.releaseImage(sc.handle, &ri);

   if (useTrueDualEye && dualPoseValid) {
    // Submit the exact XrPosef that rendered this eye pair so OpenXR TimeWarp locks the world rock-solid!
    projViews[eye].pose = dualPose[eye];
   } else {
    const bool useLatestPose = useTrueDualEye || (curSettings.renderMode == static_cast<int>(RenderMode::Mono6Dof));
    projViews[eye].pose = (!useLatestPose && g_vr.eyeCapturedPoseValid[eye]) ? g_vr.eyeCapturedPose[eye] : views[eye].pose;
   }
   projViews[eye].fov = views[eye].fov;
   projViews[eye].subImage.swapchain = sc.handle;
   projViews[eye].subImage.imageRect.offset = {0, 0};
   projViews[eye].subImage.imageRect.extent = {int32_t(sc.width), int32_t(sc.height)};
   projViews[eye].subImage.imageArrayIndex = 0;
  }
  saved.Restore(g_vr.context);

  if (allRendered) {
   projLayer.space = g_vr.localSpace;
   projLayer.viewCount = 2;
   projLayer.views = projViews;
   layers[layerCount++] = reinterpret_cast<const XrCompositionLayerBaseHeader*>(&projLayer);
  }

  // Layer #2: Floating EAI Panel Quad (toggled by Right A button, clicked by L/R Trigger)
  if (g_vr.vrPanelActive && g_vr.context) {
   int pw = 0, ph = 0;
   if (InteractionPanel::CopyVrPanelBgra(g_vr.panelPixelBuf, pw, ph) && pw > 0 && ph > 0 &&
       EnsurePanelSwapchain(uint32_t(pw), uint32_t(ph))) {
    if (g_vr.vrPanelHit) {
     DrawPanelReticle(g_vr.panelPixelBuf, pw, ph, g_vr.vrPanelHitU, g_vr.vrPanelHitV, g_vr.vrPanelTriggerDown);
    }
    const bool swapToRgba =
     (g_vr.swapchainFormat == DXGI_FORMAT_R8G8B8A8_UNORM || g_vr.swapchainFormat == DXGI_FORMAT_R8G8B8A8_UNORM_SRGB);
    if (swapToRgba) {
     for (size_t i = 0; i + 3 < g_vr.panelPixelBuf.size(); i += 4) {
      std::swap(g_vr.panelPixelBuf[i], g_vr.panelPixelBuf[i + 2]);
     }
    }
    uint32_t pIdx = 0;
    XrSwapchainImageAcquireInfo ai{XR_TYPE_SWAPCHAIN_IMAGE_ACQUIRE_INFO};
    if (XR_SUCCEEDED(g_vr.xr.acquireImage(g_vr.panelSwapchain.handle, &ai, &pIdx))) {
     XrSwapchainImageWaitInfo wi{XR_TYPE_SWAPCHAIN_IMAGE_WAIT_INFO};
     wi.timeout = XR_INFINITE_DURATION;
     if (XR_SUCCEEDED(g_vr.xr.waitImage(g_vr.panelSwapchain.handle, &wi))) {
      // Upload via dynamic staging texture + CopyResource for 100% compatibility across VDXR/SteamVR swapchains.
      if (!g_vr.panelStagingTex || g_vr.panelStagingW != uint32_t(pw) || g_vr.panelStagingH != uint32_t(ph)) {
       if (g_vr.panelStagingTex) { g_vr.panelStagingTex->Release(); g_vr.panelStagingTex = nullptr; }
       D3D11_TEXTURE2D_DESC td{};
       td.Width = uint32_t(pw);
       td.Height = uint32_t(ph);
       td.MipLevels = 1;
       td.ArraySize = 1;
       td.Format = static_cast<DXGI_FORMAT>(g_vr.swapchainFormat);
       td.SampleDesc.Count = 1;
       td.Usage = D3D11_USAGE_DYNAMIC;
       td.BindFlags = D3D11_BIND_SHADER_RESOURCE;
       td.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
       if (SUCCEEDED(g_vr.device->CreateTexture2D(&td, nullptr, &g_vr.panelStagingTex))) {
        g_vr.panelStagingW = uint32_t(pw);
        g_vr.panelStagingH = uint32_t(ph);
       }
      }
      if (g_vr.panelStagingTex) {
       D3D11_MAPPED_SUBRESOURCE mapped{};
       if (SUCCEEDED(g_vr.context->Map(g_vr.panelStagingTex, 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped))) {
        const size_t rowBytes = size_t(pw) * 4;
        for (int row = 0; row < ph; ++row) {
         std::memcpy(static_cast<uint8_t*>(mapped.pData) + size_t(row) * mapped.RowPitch,
                     g_vr.panelPixelBuf.data() + size_t(row) * rowBytes, rowBytes);
        }
        g_vr.context->Unmap(g_vr.panelStagingTex, 0);
        if (pIdx < g_vr.panelSwapchain.images.size()) {
         g_vr.context->CopyResource(g_vr.panelSwapchain.images[pIdx].texture, g_vr.panelStagingTex);
        }
       }
      }
      XrSwapchainImageReleaseInfo ri{XR_TYPE_SWAPCHAIN_IMAGE_RELEASE_INFO};
      g_vr.xr.releaseImage(g_vr.panelSwapchain.handle, &ri);
      quadLayer.layerFlags = XR_COMPOSITION_LAYER_BLEND_TEXTURE_SOURCE_ALPHA_BIT;
      quadLayer.space = g_vr.localSpace;
      quadLayer.eyeVisibility = XR_EYE_VISIBILITY_BOTH;
      quadLayer.pose = g_vr.vrPanelPose;
      quadLayer.size = {g_vr.vrPanelWidthM, g_vr.vrPanelHeightM};
      quadLayer.subImage.swapchain = g_vr.panelSwapchain.handle;
      quadLayer.subImage.imageRect.offset = {0, 0};
      quadLayer.subImage.imageRect.extent = {pw, ph};
      quadLayer.subImage.imageArrayIndex = 0;
      layers[layerCount++] = reinterpret_cast<const XrCompositionLayerBaseHeader*>(&quadLayer);
     } else {
      XrSwapchainImageReleaseInfo ri{XR_TYPE_SWAPCHAIN_IMAGE_RELEASE_INFO};
      g_vr.xr.releaseImage(g_vr.panelSwapchain.handle, &ri);
     }
    }
   }
  }
 }

 XrFrameEndInfo fei{XR_TYPE_FRAME_END_INFO};
 fei.displayTime = fs.predictedDisplayTime;
 fei.environmentBlendMode = XR_ENVIRONMENT_BLEND_MODE_OPAQUE;
 fei.layerCount = layerCount;
 fei.layers = layerCount ? layers : nullptr;
 g_vr.xr.endFrame(g_vr.session, &fei);
}

void OnSwapChainPresent(IDXGISwapChain* swapChain) {
 thread_local bool inPresent = false;
 if (inPresent || !swapChain) return;
 inPresent = true;
 ID3D11Texture2D* backBuffer = nullptr;
 if (SUCCEEDED(swapChain->GetBuffer(0, __uuidof(ID3D11Texture2D), reinterpret_cast<void**>(&backBuffer))) && backBuffer) {
  D3D11_TEXTURE2D_DESC bbDesc{};
  backBuffer->GetDesc(&bbDesc);
  if (bbDesc.Width >= 320 && bbDesc.Height >= 240) {
   if (!g_vr.primarySwapChain) g_vr.primarySwapChain = swapChain;
   if (swapChain == g_vr.primarySwapChain) {
    if (!g_vr.firstPresentLogged) {
     g_vr.firstPresentLogged = true;
     LogVr("First main Present observed (" + std::to_string(bbDesc.Width) + "x" + std::to_string(bbDesc.Height) +
           " fmt=" + std::to_string(int(bbDesc.Format)) + ")");
    }
    const bool f8 = (GetAsyncKeyState(VK_F8) & 0x8000) != 0;
    if (f8 && !g_vr.prevF8Present) {
     const bool next = !g_vr.wantStreaming.load();
     SetStreaming(next);
     LogVr(next ? "F8 pressed: VR streaming requested ON" : "F8 pressed: VR streaming requested OFF");
    }
    g_vr.prevF8Present = f8;

    if (g_vr.wantStreaming.load()) {
     int sqMode = 0;
     { std::lock_guard lock(g_vr.settingsMutex); sqMode = g_vr.settings.squareResMode; }
     ApplySquareWindowMode(swapChain, sqMode);
     ID3D11Device* nativeDevice = nullptr;
     backBuffer->GetDevice(&nativeDevice);
     if (nativeDevice) {
      if (InitXrSession(nativeDevice)) {
       SubmitXrFrame(backBuffer);
      }
      nativeDevice->Release();
     }
    } else if (g_vr.session != XR_NULL_HANDLE || g_vr.instance != XR_NULL_HANDLE) {
     DestroyXrSession();
     SetStatus("VR 串流已關閉");
    }
   }
  }
  backBuffer->Release();
 }
 inPresent = false;
}

HRESULT STDMETHODCALLTYPE PresentDetour(IDXGISwapChain* swapChain, UINT syncInterval, UINT flags) {
 OnSwapChainPresent(swapChain);
 return g_vr.originalPresent ? g_vr.originalPresent(swapChain, syncInterval, flags) : S_OK;
}

HRESULT STDMETHODCALLTYPE Present1Detour(IDXGISwapChain1* swapChain, UINT syncInterval, UINT flags, const DXGI_PRESENT_PARAMETERS* params) {
 OnSwapChainPresent(swapChain);
 return g_vr.originalPresent1 ? g_vr.originalPresent1(swapChain, syncInterval, flags, params) : S_OK;
}

struct PresentAddrs { void* present = nullptr; void* present1 = nullptr; };

PresentAddrs ResolveDxgiPresentAddresses() {
 PresentAddrs out{};
 wchar_t sysDir[MAX_PATH]{};
 if (!GetSystemDirectoryW(sysDir, MAX_PATH)) return out;
 const auto sysD3d11 = std::filesystem::path(sysDir) / L"d3d11.dll";
 HMODULE d3dMod = LoadLibraryW(sysD3d11.c_str());
 if (!d3dMod) return out;
 auto createFn = reinterpret_cast<D3D11CreateDeviceAndSwapChainFn>(GetProcAddress(d3dMod, "D3D11CreateDeviceAndSwapChain"));
 if (!createFn) return out;

 WNDCLASSEXW wc{sizeof(wc)};
 wc.lpfnWndProc = DefWindowProcW;
 wc.hInstance = GetModuleHandleW(nullptr);
 wc.lpszClassName = L"EAI.VR.DummyDxgi";
 RegisterClassExW(&wc);
 HWND dummy = CreateWindowExW(0, wc.lpszClassName, L"", WS_OVERLAPPEDWINDOW, 0, 0, 16, 16, nullptr, nullptr, wc.hInstance, nullptr);
 if (!dummy) return out;

 DXGI_SWAP_CHAIN_DESC sd{};
 sd.BufferCount = 1;
 sd.BufferDesc.Width = 16;
 sd.BufferDesc.Height = 16;
 sd.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
 sd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
 sd.OutputWindow = dummy;
 sd.SampleDesc.Count = 1;
 sd.Windowed = TRUE;
 sd.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;

 IDXGISwapChain* sc = nullptr;
 ID3D11Device* dev = nullptr;
 ID3D11DeviceContext* ctx = nullptr;
 D3D_FEATURE_LEVEL fl{};
 if (SUCCEEDED(createFn(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, 0, nullptr, 0, D3D11_SDK_VERSION, &sd, &sc, &dev, &fl, &ctx)) && sc) {
  auto** vtable = *reinterpret_cast<void***>(sc);
  out.present = vtable[8];
  IDXGISwapChain1* sc1 = nullptr;
  if (SUCCEEDED(sc->QueryInterface(__uuidof(IDXGISwapChain1), reinterpret_cast<void**>(&sc1))) && sc1) {
   auto** vtable1 = *reinterpret_cast<void***>(sc1);
   out.present1 = vtable1[22];
   sc1->Release();
  }
  sc->Release();
  if (ctx) ctx->Release();
  if (dev) dev->Release();
 }
 DestroyWindow(dummy);
 UnregisterClassW(wc.lpszClassName, wc.hInstance);
 return out;
}

} // namespace

bool IsLaunchModeEnabled() {
 return g_vr.launchModeEnabled;
}

void Initialize(const BE_ThirdPartyHostV1* hostContext, const char* moduleId) {
 g_vr.host = hostContext;
 g_vr.moduleId = moduleId ? moduleId : "local.endfield.interaction";
 g_vr.launchModeEnabled = ReadLaunchModeFlag();
 if (!g_vr.launchModeEnabled) {
  SetStatus("未以 VR 模式啟動（請於啟動器勾選 VR 模式）");
  return;
 }
 if (!hostContext || !hostContext->hooks) {
  SetStatus("VR 初始化失敗：宿主掛鉤介面不可用", "Host hooks unavailable");
  return;
 }
 const auto addrs = ResolveDxgiPresentAddresses();
 if (!addrs.present) {
  SetStatus("VR 初始化失敗：無法解析 DXGI Present", "ResolveDxgiPresentAddresses failed");
  LogVr("Failed to resolve IDXGISwapChain::Present");
  return;
 }
 auto res = hostContext->hooks->create(
  hostContext->hooks->context,
  g_vr.moduleId.c_str(),
  addrs.present,
  reinterpret_cast<void*>(&PresentDetour),
  reinterpret_cast<void**>(&g_vr.originalPresent),
  &g_vr.presentHookHandle);
 if (res != BE_Result_Ok) {
  SetStatus("VR 初始化失敗：DXGI Present 掛鉤失敗", "Hook create failed: " + std::to_string(int(res)));
  LogVr("Failed to hook IDXGISwapChain::Present: " + std::to_string(int(res)));
  return;
 }
 if (addrs.present1 && addrs.present1 != addrs.present) {
  hostContext->hooks->create(
   hostContext->hooks->context,
   g_vr.moduleId.c_str(),
   addrs.present1,
   reinterpret_cast<void*>(&Present1Detour),
   reinterpret_cast<void**>(&g_vr.originalPresent1),
   &g_vr.present1HookHandle);
 }
 g_vr.hookInstalled = true;
 g_vr.sessionInitAttempted = false;
 g_vr.wantStreaming = true;
 SetStatus("VR 模式已啟動，正在自動連線 OpenXR 頭顯…");
 LogVr("VR mode initialized, DXGI Present/Present1 hooked, auto-connect armed");
}

void Shutdown() {
 g_vr.wantStreaming = false;
 if (g_vr.host && g_vr.host->hooks && g_vr.present1HookHandle) {
  g_vr.host->hooks->disable(g_vr.host->hooks->context, g_vr.present1HookHandle);
  g_vr.present1HookHandle = 0;
 }
 if (g_vr.host && g_vr.host->hooks && g_vr.presentHookHandle) {
  g_vr.host->hooks->disable(g_vr.host->hooks->context, g_vr.presentHookHandle);
  g_vr.presentHookHandle = 0;
 }
 g_vr.hookInstalled = false;
 DestroyXrSession();
 if (g_vr.openxrModule) {
  FreeLibrary(g_vr.openxrModule);
  g_vr.openxrModule = nullptr;
 }
 if (g_vr.compilerModule) {
  FreeLibrary(g_vr.compilerModule);
  g_vr.compilerModule = nullptr;
 }
 g_vr.host = nullptr;
}

bool SetStreaming(bool enable) {
 if (!g_vr.launchModeEnabled) {
  SetStatus("請先從啟動器勾選「VR 模式」後重新啟動遊戲", "Launched without VR Mode");
  return false;
 }
 if (!g_vr.hookInstalled) {
  SetStatus("VR 掛鉤未就緒", "DXGI Present hook not installed");
  return false;
 }
 if (enable) {
  g_vr.sessionInitAttempted = false;
  g_vr.wantStreaming = true;
  SetStatus("正在連線 OpenXR 頭顯…");
  return true;
 }
 g_vr.wantStreaming = false;
 SetStatus("正在關閉 VR 串流…");
 return true;
}

void UpdateSettings(const Settings& settings) {
 Settings clamped = settings;
 clamped.Clamp();
 std::lock_guard lock(g_vr.settingsMutex);
 g_vr.settings = clamped;
}

void SetRenderedEye(int eye, uint64_t pairSequence) {
 g_vr.renderedEye.store(eye);
 g_vr.pairSeq.store(pairSequence);
}

void SubmitDualEyeTextures(void* leftNativePtr, void* rightNativePtr, uint64_t frameSeq,
                           bool asymmetricProj, float renderedVfovDeg,
                           float renderedAspect, const XrPoseData* renderedPoses) {
 std::lock_guard lock(g_vr.dualEyeMutex);
 g_vr.dualEyeRawPtr[0] = leftNativePtr;
 g_vr.dualEyeRawPtr[1] = rightNativePtr;
 g_vr.dualEyeSeq = frameSeq;
 g_vr.dualEyeAsymmetric = asymmetricProj;
 g_vr.dualEyeVfov = renderedVfovDeg;
 g_vr.dualEyeAspect = renderedAspect;
 if (renderedPoses) {
  for (int i = 0; i < 2; ++i) {
   g_vr.dualEyeXrPose[i].position = {renderedPoses[i].position.x, renderedPoses[i].position.y, renderedPoses[i].position.z};
   g_vr.dualEyeXrPose[i].orientation = {renderedPoses[i].orientation.x, renderedPoses[i].orientation.y, renderedPoses[i].orientation.z, renderedPoses[i].orientation.w};
  }
  g_vr.dualEyeXrPoseValid = true;
 } else {
  g_vr.dualEyeXrPoseValid = false;
 }
}

void ClearDualEyeTextures() {
 std::lock_guard lock(g_vr.dualEyeMutex);
 g_vr.dualEyeRawPtr[0] = nullptr;
 g_vr.dualEyeRawPtr[1] = nullptr;
 g_vr.dualEyeSeq = 0;
 g_vr.dualEyeXrPoseValid = false;
 g_vr.dualEyeClearPending = true;
}

TrackingSnapshot ReadTracking() {
 std::lock_guard lock(g_vr.trackingMutex);
 return g_vr.tracking;
}

ControllerInput ReadControllerInput() {
 std::lock_guard lock(g_vr.controllerMutex);
 return g_vr.controller;
}

StatusSnapshot ReadStatus() {
 StatusSnapshot snap{};
 snap.launchModeEnabled = g_vr.launchModeEnabled;
 snap.hookInstalled = g_vr.hookInstalled;
 snap.streaming = g_vr.wantStreaming.load();
 std::lock_guard lock(g_vr.statusMutex);
 snap.sessionRunning = g_vr.sessionRunning;
 snap.eyeWidth = g_vr.eyeWidth;
 snap.eyeHeight = g_vr.eyeHeight;
 snap.runtimeName = g_vr.runtimeName;
 snap.status = g_vr.status;
 snap.lastError = g_vr.lastError;
 return snap;
}

} // namespace EaiVr
