#pragma once
#include "ejaculation_liquid.h"
#include "vr_math.h"
#include <BetterEndfield/ThirdPartyModule.h>
#include <cstdint>
#include <string>

namespace EaiLiquidD3D {

struct CameraSnapshot {
 EaiVr::UnityMatrix4x4 view{};
 EaiVr::UnityMatrix4x4 proj{};
 PoseMath::Vector3 camPos{};
 bool valid = false;
};

struct RenderStats {
 bool hookReady = false;
 uint64_t drawsRendered = 0;
 uint32_t lastRtvFmt = 0;
 uint32_t lastDsvFmt = 0;
 bool lastReverseZ = true;
 bool lastFlipY = true;
 uint32_t lastVerts = 0;
 uint32_t lastIndices = 0;
};

struct DrawSkipRule {
 uint32_t indexCount = 0;
 uint32_t startIndex = 0;
 int32_t baseVertex = 0;
 uint32_t ibByteWidth = 0;        // 0 = match any IB; >0 = require IB.ByteWidth >= ibByteWidth
 uint32_t excludeIbByteWidth = 0; // non-zero = never skip when IB.ByteWidth == this
 bool matchBaseVertex = false;
};

struct DrawSkipStats {
 uint64_t skipped = 0;
 uint64_t nearMiss = 0;
 uint32_t lastIdxCount = 0;
 uint32_t lastStartIdx = 0;
 int32_t lastBaseVert = 0;
 uint32_t lastIbWidth = 0;
};

// Exact column-major Unity -> D3D11 GPU ViewProjection matrix builder (Reverse-Z & RenderTexture Y-Flip).
inline EaiVr::UnityMatrix4x4 BuildGpuViewProj(const EaiVr::UnityMatrix4x4& view,
                                              const EaiVr::UnityMatrix4x4& proj,
                                              bool reverseZ,
                                              bool flipY) {
 EaiVr::UnityMatrix4x4 p = proj;
 for (int col = 0; col < 4; ++col) {
  const int c = col * 4;
  if (flipY) p.m[c + 1] = -proj.m[c + 1];
  const float zRow = proj.m[c + 2];
  const float wRow = proj.m[c + 3];
  p.m[c + 2] = reverseZ ? (-0.5f * zRow + 0.5f * wRow) : (0.5f * zRow + 0.5f * wRow);
 }
 EaiVr::UnityMatrix4x4 vp{};
 for (int col = 0; col < 4; ++col) {
  for (int row = 0; row < 4; ++row) {
   float sum = 0.0f;
   for (int k = 0; k < 4; ++k) {
    sum += p.m[k * 4 + row] * view.m[col * 4 + k];
   }
   vp.m[col * 4 + row] = sum;
  }
 }
 return vp;
}

#ifdef INTERACTION_NO_OVERLAY
inline bool Initialize(const BE_ThirdPartyHostV1*, const char*) { return false; }
inline void Shutdown() {}
inline bool IsHookReady() { return false; }
inline bool SetMarker(void*, uint32_t) { return false; }
inline void ClearMarker() {}
inline void PublishFrame(const EjaculationLiquid::FluidMeshData&, const CameraSnapshot&,
                         const CameraSnapshot*, const CameraSnapshot*, uint32_t, uint32_t,
                         const PoseMath::Vector3&) {}
inline void ClearFrame() {}
inline RenderStats GetStats() { return {}; }
inline bool VerifyCompileShaders(std::string&) { return true; }
inline void SetDrawSkipRules(const std::vector<DrawSkipRule>&) {}
inline void ClearDrawSkipRules() {}
inline DrawSkipStats GetDrawSkipStats() { return {}; }
#else
bool Initialize(const BE_ThirdPartyHostV1* host, const char* moduleId);
void Shutdown();
bool IsHookReady();

// Register the Unity marker's native texture pointer (ID3D11Texture2D* or ID3D11ShaderResourceView*)
// and its exact DrawIndexed IndexCount so the D3D11 hook intercepts ONLY our single marker draw call.
bool SetMarker(void* nativeTexPtr, uint32_t indexCount);
void ClearMarker();

// Called from Unity main thread each frame while liquid simulation is active.
void PublishFrame(const EjaculationLiquid::FluidMeshData& mesh,
                  const CameraSnapshot& mainCam,
                  const CameraSnapshot* leftEye,
                  const CameraSnapshot* rightEye,
                  uint32_t vrEyeW,
                  uint32_t vrEyeH,
                  const PoseMath::Vector3& lightDir);
void ClearFrame();

RenderStats GetStats();

// Standalone HLSL compiler verification helper for unit tests.
bool VerifyCompileShaders(std::string& outError);

// Optional downstream D3D11 DrawIndexed skip filter (e.g. Penis-Only visibility mode).
void SetDrawSkipRules(const std::vector<DrawSkipRule>& rules);
void ClearDrawSkipRules();
DrawSkipStats GetDrawSkipStats();
#endif

} // namespace EaiLiquidD3D
