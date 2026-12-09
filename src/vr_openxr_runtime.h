#pragma once
#include "vr_math.h"
#include <BetterEndfield/ThirdPartyModule.h>
#include <cstdint>
#include <string>

namespace EaiVr {

struct XrPoseData {
 XrVec3 position{};
 XrQuat orientation{};
};

struct TrackingSnapshot {
 bool valid = false;
 UnityPose head{};
 PoseMath::Vector3 eyeOffsetLocal[2]{};
 PoseMath::Quaternion eyeRotLocal[2]{};
 XrPoseData xrEyePose[2]{};
 XrFov fov[2]{};
 float recommendedVerticalFov = 90.0f;
 uint64_t frameIndex = 0;
};

struct StatusSnapshot {
 bool launchModeEnabled = false;
 bool hookInstalled = false;
 bool streaming = false;
 bool sessionRunning = false;
 uint32_t eyeWidth = 0;
 uint32_t eyeHeight = 0;
 std::string runtimeName;
 std::string status;
 std::string lastError;
};

#ifdef INTERACTION_NO_OVERLAY
inline bool IsLaunchModeEnabled() { return false; }
inline void Initialize(const BE_ThirdPartyHostV1*, const char*) {}
inline void Shutdown() {}
inline bool SetStreaming(bool) { return false; }
inline void UpdateSettings(const Settings&) {}
inline void SetRenderedEye(int, uint64_t) {}
inline void SubmitDualEyeTextures(void*, void*, uint64_t, bool = true, float = 90.0f, float = 0.0f, const XrPoseData* = nullptr) {}
inline void ClearDualEyeTextures() {}
inline TrackingSnapshot ReadTracking() { return {}; }
inline ControllerInput ReadControllerInput() { return {}; }
inline StatusSnapshot ReadStatus() { StatusSnapshot s{}; s.status = "VR 未啟用"; return s; }
#else
// Check if EAI.Launcher launched the game with VR Mode enabled.
bool IsLaunchModeEnabled();

// Initialize the VR runtime subsystem (only installs DX11 Present hook if launchModeEnabled).
void Initialize(const BE_ThirdPartyHostV1* hostContext, const char* moduleId);

// Shutdown VR runtime, stop session, and unhook DX11 Present.
void Shutdown();

// Start or stop VR streaming session (safe to call from main thread or UI thread).
bool SetStreaming(bool enable);

// Update settings (render mode, sharpen, etc.).
void UpdateSettings(const Settings& settings);

// Tell the DX11 Present hook which eye the Unity main thread just rendered for the upcoming Present.
// eye: 0 = left, 1 = right, -1 = mono (both eyes).
void SetRenderedEye(int eye, uint64_t pairSequence);

// Submit Unity RenderTexture native pointers (GetNativeTexturePtr) for True Same-Frame Dual-Eye Stereo.
void SubmitDualEyeTextures(void* leftNativePtr, void* rightNativePtr, uint64_t frameSeq,
                           bool asymmetricProj = true, float renderedVfovDeg = 90.0f,
                           float renderedAspect = 0.0f, const XrPoseData* renderedPoses = nullptr);

// Clear submitted dual-eye pointers (e.g. when returning to title screen or stopping VR).
void ClearDualEyeTextures();

// Read latest HMD tracking poses & FOV for Unity camera composition.
TrackingSnapshot ReadTracking();

// Read latest OpenXR controller locomotion & grip state.
ControllerInput ReadControllerInput();

// Read human-readable runtime status for UI/overlay.
StatusSnapshot ReadStatus();
#endif

} // namespace EaiVr
