#pragma once
#include "pose_math.h"
#include "handshake_motion.h"
#include <algorithm>
#include <cmath>
#include <string>

namespace EaiVr {

constexpr float kPi = 3.14159265358979323846f;
constexpr float kRadToDeg = 180.0f / kPi;
constexpr float kDegToRad = kPi / 180.0f;

enum class RenderMode : int {
 PairedAer = 0,
 FastAer = 1,
 Mono6Dof = 2,
 TrueDualEye = 3,
};

enum class AnchorMode : int {
 FollowCamera = 0,
 FirstPerson = 1,
 FreeView = 2,
};

enum class UiMode : int {
 Passthrough = 0,
 HideGameUi = 1,
};

struct Settings {
 int renderMode = static_cast<int>(RenderMode::TrueDualEye);
 int anchorMode = static_cast<int>(AnchorMode::FreeView);
 int uiMode = static_cast<int>(UiMode::Passthrough);
 int squareResMode = 0; // 0=keep window, 1=1440x1440, 2=1800x1800, 3=2160x2160
 float renderScale = 1.0f; // OpenXR swapchain & dual-eye RT resolution multiplier (0.5..1.2)
 bool dualEyeFlipY = true;
 float worldScale = 3.0f;
 float ipdScale = 0.15f;
 float moveSpeed = 1.6f; // meters/sec for left stick locomotion
 bool snapTurn = true;
 float snapTurnDeg = 30.0f;
 bool worldGrip = true;
 bool followPitch = false;
 float fpEyeForward = 0.08f;
 float fpEyeUp = 0.06f;
 float sharpen = 0.55f;

 void Clamp() {
  renderMode = std::clamp(renderMode, 0, 3);
  anchorMode = std::clamp(anchorMode, 0, 2);
  uiMode = std::clamp(uiMode, 0, 1);
  squareResMode = std::clamp(squareResMode, 0, 3);
  renderScale = std::clamp(renderScale, 0.50f, 1.20f);
  worldScale = std::clamp(worldScale, 0.25f, 3.0f);
  ipdScale = std::clamp(ipdScale, 0.0f, 2.5f);
  moveSpeed = std::clamp(moveSpeed, 0.2f, 8.0f);
  snapTurnDeg = std::clamp(snapTurnDeg, 15.0f, 90.0f);
  fpEyeForward = std::clamp(fpEyeForward, -0.25f, 0.35f);
  fpEyeUp = std::clamp(fpEyeUp, -0.25f, 0.35f);
  sharpen = std::clamp(sharpen, 0.0f, 1.0f);
 }
};

struct XrVec3 { float x = 0, y = 0, z = 0; };
struct XrQuat { float x = 0, y = 0, z = 0, w = 1; };
struct XrFov { float angleLeft = -0.785398f, angleRight = 0.785398f, angleUp = 0.785398f, angleDown = -0.785398f; };

struct UnityPose {
 PoseMath::Vector3 position{};
 PoseMath::Quaternion rotation{};
};

// OpenXR is right-handed (+X right, +Y up, -Z forward).
// Unity is left-handed (+X right, +Y up, +Z forward).
// Z-reflection converts position and orientation cleanly.
inline UnityPose OpenXrPoseToUnity(const XrVec3& pos, const XrQuat& quat) {
 UnityPose out{};
 out.position = {pos.x, pos.y, -pos.z};
 out.rotation = {-quat.x, -quat.y, quat.z, quat.w};
 if (!PoseMath::Normalize(out.rotation)) out.rotation = {};
 return out;
}

inline float ExtractYawDegrees(const PoseMath::Quaternion& q) {
 const float x = 2.0f * (q.x * q.z + q.w * q.y);
 const float z = 1.0f - 2.0f * (q.x * q.x + q.y * q.y);
 if (std::hypot(x, z) < 1e-6f) return 0.0f;
 return std::atan2(x, z) * kRadToDeg;
}

inline PoseMath::Quaternion YawOnlyQuaternion(const PoseMath::Quaternion& q) {
 return PoseMath::YawPitch(ExtractYawDegrees(q), 0.0f);
}

struct LocomotionState {
 PoseMath::Vector3 offsetWorld{};
 float yawOffsetDeg = 0.0f;
 bool snapLatched = false;
 bool worldGripActive = false;
 PoseMath::Vector3 gripStartHandUnity{};
 PoseMath::Vector3 gripStartOffsetWorld{};
 bool prevLeftStickClick = false;
 bool prevLeftGrip = false;

 void Reset() {
  offsetWorld = {};
  yawOffsetDeg = 0.0f;
  snapLatched = false;
  worldGripActive = false;
 }
};

struct ControllerInput {
 bool valid = false;
 float moveX = 0.0f; // left stick X (-1..1)
 float moveY = 0.0f; // left stick Y (-1..1)
 float turnX = 0.0f; // right stick X (-1..1)
 float rightGrip = 0.0f; // 0..1
 bool leftHandPoseValid = false;
 UnityPose leftHandUnity{};
 bool rightHandPoseValid = false;
 UnityPose rightHandUnity{};
 bool leftStickClick = false;
 bool leftGripPressed = false;
};

// Apply GF2VR-style controller locomotion:
// - Left stick moves along current HMD view direction (including vertical pitch look)
// - Right stick performs 30-deg snap turn (or smooth turn)
// - Right side Grip grabs and drags the world in 3D space for fine positioning
inline void StepLocomotion(
 LocomotionState& loco,
 const ControllerInput& input,
 const PoseMath::Quaternion& baseAnchorRot,
 float recenterYawDeg,
 const PoseMath::Quaternion& hmdRotUnity,
 float worldScale,
 float moveSpeed,
 bool snapTurn,
 float snapTurnDeg,
 bool worldGripEnabled,
 float dt) {
 if (!input.valid || !std::isfinite(dt) || dt <= 0.0f) return;
 const float safeDt = std::clamp(dt, 0.0f, 0.1f);
 const float safeScale = std::clamp(worldScale, 0.25f, 3.0f);

 // 1. Right stick turn (snap or smooth)
 constexpr float kTurnDeadzone = 0.22f;
 constexpr float kSnapEngage = 0.65f;
 constexpr float kSnapRelease = 0.35f;
 if (snapTurn) {
  if (!loco.snapLatched && std::abs(input.turnX) >= kSnapEngage) {
   loco.yawOffsetDeg += (input.turnX > 0.0f ? snapTurnDeg : -snapTurnDeg);
   loco.snapLatched = true;
  } else if (loco.snapLatched && std::abs(input.turnX) <= kSnapRelease) {
   loco.snapLatched = false;
  }
 } else if (std::abs(input.turnX) >= kTurnDeadzone) {
  const float norm = (std::abs(input.turnX) - kTurnDeadzone) / (1.0f - kTurnDeadzone);
  const float sign = input.turnX > 0.0f ? 1.0f : -1.0f;
  loco.yawOffsetDeg += sign * norm * 90.0f * safeDt;
 }

 // Effective rig base rotation including user's snap/smooth turn yaw.
 const PoseMath::Quaternion turnRot = PoseMath::YawPitch(loco.yawOffsetDeg, 0.0f);
 const PoseMath::Quaternion rigRot = PoseMath::Multiply(YawOnlyQuaternion(baseAnchorRot), turnRot);
 const PoseMath::Quaternion invRecenter = PoseMath::YawPitch(-recenterYawDeg, 0.0f);
 PoseMath::Quaternion hmdLocalRot = PoseMath::Multiply(invRecenter, hmdRotUnity);
 if (!PoseMath::Normalize(hmdLocalRot)) hmdLocalRot = {};
 PoseMath::Quaternion viewWorldRot = PoseMath::Multiply(rigRot, hmdLocalRot);
 if (!PoseMath::Normalize(viewWorldRot)) viewWorldRot = rigRot;

 // 2. Left stick view-directed movement (includes vertical movement when looking up/down)
 constexpr float kMoveDeadzone = 0.15f;
 const float mag = std::hypot(input.moveX, input.moveY);
 if (mag >= kMoveDeadzone) {
  const float scaled = std::clamp((mag - kMoveDeadzone) / (1.0f - kMoveDeadzone), 0.0f, 1.0f);
  const float nx = (input.moveX / mag) * scaled;
  const float ny = (input.moveY / mag) * scaled;
  const PoseMath::Vector3 localMove{nx * moveSpeed * safeScale * safeDt, 0.0f, ny * moveSpeed * safeScale * safeDt};
  const PoseMath::Vector3 worldMove = PoseMath::Rotate(viewWorldRot, localMove);
  loco.offsetWorld.x += worldMove.x;
  loco.offsetWorld.y += worldMove.y;
  loco.offsetWorld.z += worldMove.z;
 }

 // 3. Right Grip World Drag (hold grip and pull the world around you)
 const bool gripHeld = worldGripEnabled && input.rightGrip >= 0.65f && input.rightHandPoseValid;
 if (gripHeld) {
  if (!loco.worldGripActive) {
   loco.worldGripActive = true;
   loco.gripStartHandUnity = input.rightHandUnity.position;
   loco.gripStartOffsetWorld = loco.offsetWorld;
  } else {
   const PoseMath::Vector3 handDelta{
    input.rightHandUnity.position.x - loco.gripStartHandUnity.x,
    input.rightHandUnity.position.y - loco.gripStartHandUnity.y,
    input.rightHandUnity.position.z - loco.gripStartHandUnity.z
   };
   const PoseMath::Vector3 recenteredHand = PoseMath::Rotate(invRecenter, handDelta);
   const PoseMath::Vector3 worldPull = PoseMath::Rotate(rigRot, {
    -recenteredHand.x * safeScale,
    -recenteredHand.y * safeScale,
    -recenteredHand.z * safeScale
   });
   loco.offsetWorld = {
    loco.gripStartOffsetWorld.x + worldPull.x,
    loco.gripStartOffsetWorld.y + worldPull.y,
    loco.gripStartOffsetWorld.z + worldPull.z
   };
  }
 } else {
  loco.worldGripActive = false;
 }
}

// Compute vertical FOV in degrees from OpenXR asymmetric frustum angles.
inline float VerticalFovDegrees(const XrFov& fov) {
 const float up = std::tan(std::clamp(fov.angleUp, 0.1f, 1.48f));
 const float down = std::tan(std::clamp(-fov.angleDown, 0.1f, 1.48f));
 const float halfMax = std::max(up, down);
 const float vfov = 2.0f * std::atan(halfMax) * kRadToDeg;
 return std::clamp(vfov, 45.0f, 130.0f);
}

// Compute the minimum symmetric vertical FOV (degrees) so that BOTH eyes' full asymmetric OpenXR
// frustums fit inside [0, 1] x [0, 1] of a RenderTexture with aspect ratio rtAspect (width / height).
inline float RequiredSymmetricVfovDegrees(const XrFov& fovL, const XrFov& fovR, float rtAspect) {
 auto tanAbs = [](float rad) { return std::abs(std::tan(std::clamp(rad, -1.48f, 1.48f))); };
 const float maxTanV = std::max({tanAbs(fovL.angleUp), tanAbs(fovL.angleDown),
                                 tanAbs(fovR.angleUp), tanAbs(fovR.angleDown)});
 const float maxTanH = std::max({tanAbs(fovL.angleLeft), tanAbs(fovL.angleRight),
                                 tanAbs(fovR.angleLeft), tanAbs(fovR.angleRight)});
 const float reqHalfH = std::max(maxTanV, maxTanH / std::max(0.5f, rtAspect));
 return std::clamp(2.0f * std::atan(reqHalfH) * kRadToDeg, 50.0f, 130.0f);
}

// Compose final Unity camera pose for a given eye (eyeOffsetLocalUnity & eyeRotLocal are in HMD-local Unity space).
inline UnityPose ComposeCameraPose(
 const PoseMath::Vector3& anchorPosition,
 const PoseMath::Quaternion& anchorRotation,
 bool followPitch,
 const PoseMath::Vector3& recenterOriginUnity,
 float recenterYawDeg,
 const UnityPose& hmdUnity,
 const PoseMath::Vector3& eyeOffsetLocalUnity,
 float worldScale,
 float ipdScale,
 const PoseMath::Quaternion& eyeRotLocal = {}) {
 const float safeScale = std::clamp(worldScale, 0.25f, 3.0f);
 const float safeIpd = std::clamp(ipdScale, 0.0f, 2.5f);

 const PoseMath::Quaternion baseRot = followPitch ? anchorRotation : YawOnlyQuaternion(anchorRotation);
 const PoseMath::Quaternion invRecenter = PoseMath::YawPitch(-recenterYawDeg, 0.0f);

 // Relative HMD translation in recentered space, scaled by worldScale.
 const PoseMath::Vector3 rawDelta{
  hmdUnity.position.x - recenterOriginUnity.x,
  hmdUnity.position.y - recenterOriginUnity.y,
  hmdUnity.position.z - recenterOriginUnity.z
 };
 const PoseMath::Vector3 recenteredDelta = PoseMath::Rotate(invRecenter, rawDelta);
 const PoseMath::Vector3 scaledDelta{
  recenteredDelta.x * safeScale,
  recenteredDelta.y * safeScale,
  recenteredDelta.z * safeScale
 };

 // HMD rotation in recentered space, then composed onto game anchor rotation.
 PoseMath::Quaternion hmdLocalRot = PoseMath::Multiply(invRecenter, hmdUnity.rotation);
 if (!PoseMath::Normalize(hmdLocalRot)) hmdLocalRot = {};
 PoseMath::Quaternion worldHeadRot = PoseMath::Multiply(baseRot, hmdLocalRot);
 if (!PoseMath::Normalize(worldHeadRot)) worldHeadRot = baseRot;

 // Eye offset from HMD center in Unity local space, scaled by worldScale * ipdScale.
 const PoseMath::Vector3 scaledEyeLocal{
  eyeOffsetLocalUnity.x * safeScale * safeIpd,
  eyeOffsetLocalUnity.y * safeScale * safeIpd,
  eyeOffsetLocalUnity.z * safeScale * safeIpd
 };
 const PoseMath::Vector3 worldEyeOffset = PoseMath::Rotate(worldHeadRot, scaledEyeLocal);
 const PoseMath::Vector3 worldHeadDelta = PoseMath::Rotate(baseRot, scaledDelta);

 // Preserve per-eye canting/calibration rotation relative to HMD center.
 PoseMath::Quaternion eyeWorldRot = PoseMath::Multiply(worldHeadRot, eyeRotLocal);
 if (!PoseMath::Normalize(eyeWorldRot)) eyeWorldRot = worldHeadRot;

 UnityPose result{};
 result.position = {
  anchorPosition.x + worldHeadDelta.x + worldEyeOffset.x,
  anchorPosition.y + worldHeadDelta.y + worldEyeOffset.y,
  anchorPosition.z + worldHeadDelta.z + worldEyeOffset.z
 };
 result.rotation = eyeWorldRot;
 return result;
}

// Intersect a 3D ray in OpenXR right-handed space (origin + t * forward, where forward = rot * (0,0,-1))
// with a floating quad centered at quadPos with orientation quadRot (+X right, +Y up, +Z normal toward viewer)
// and physical size (quadWidth, quadHeight) in meters.
// Returns true if hit in front of ray and within [0,1]x[0,1] UV (u: left->right, v: top->bottom).
inline bool IntersectRayQuadXr(
 const XrVec3& rayOrigin,
 const XrQuat& rayRot,
 const XrVec3& quadPos,
 const XrQuat& quadRot,
 float quadWidth,
 float quadHeight,
 float& outU,
 float& outV,
 float& outDist) {
 auto qNorm = [](const XrQuat& q) -> PoseMath::Quaternion {
  PoseMath::Quaternion r{q.x, q.y, q.z, q.w};
  if (!PoseMath::Normalize(r)) r = {};
  return r;
 };
 const PoseMath::Quaternion rQ = qNorm(rayRot);
 const PoseMath::Quaternion qQ = qNorm(quadRot);
 const PoseMath::Vector3 rayDir = PoseMath::Rotate(rQ, {0.0f, 0.0f, -1.0f});
 const PoseMath::Vector3 quadNormal = PoseMath::Rotate(qQ, {0.0f, 0.0f, 1.0f});
 const float denom = rayDir.x * quadNormal.x + rayDir.y * quadNormal.y + rayDir.z * quadNormal.z;
 if (std::abs(denom) < 1e-5f) return false;
 const PoseMath::Vector3 diff{quadPos.x - rayOrigin.x, quadPos.y - rayOrigin.y, quadPos.z - rayOrigin.z};
 const float t = (diff.x * quadNormal.x + diff.y * quadNormal.y + diff.z * quadNormal.z) / denom;
 if (t <= 0.02f || t > 8.0f) return false;
 const PoseMath::Vector3 hitWorld{rayOrigin.x + rayDir.x * t, rayOrigin.y + rayDir.y * t, rayOrigin.z + rayDir.z * t};
 const PoseMath::Vector3 relWorld{hitWorld.x - quadPos.x, hitWorld.y - quadPos.y, hitWorld.z - quadPos.z};
 const PoseMath::Vector3 relLocal = PoseMath::Rotate(PoseMath::Inverse(qQ), relWorld);
 const float u = relLocal.x / std::max(0.05f, quadWidth) + 0.5f;
 const float v = 0.5f - relLocal.y / std::max(0.05f, quadHeight);
 if (u < 0.0f || u > 1.0f || v < 0.0f || v > 1.0f) return false;
 outU = u;
 outV = v;
 outDist = t;
 return true;
}

// Build column-major 4x4 View-Projection matrix for an OpenXR eye (right-handed, -Z forward, D3D clip Z in [0,1]).
inline void BuildOpenXrEyeViewProj(
 const XrVec3& eyePos,
 const XrQuat& eyeRot,
 const XrFov& fov,
 float zNear,
 float zFar,
 float outRowMajor[16]) {
 // Asymmetric projection (D3D clip Z: 0 at near, 1 at far)
 const float tanL = std::tan(fov.angleLeft);
 const float tanR = std::tan(fov.angleRight);
 const float tanU = std::tan(fov.angleUp);
 const float tanD = std::tan(fov.angleDown);
 const float w = std::max(1e-4f, tanR - tanL);
 const float h = std::max(1e-4f, tanU - tanD);

 float P[16]{};
 P[0]  = 2.0f / w;
 P[2]  = (tanR + tanL) / w;
 P[5]  = 2.0f / h;
 P[6]  = (tanU + tanD) / h;
 P[10] = -zFar / (zFar - zNear);
 P[11] = -(zFar * zNear) / (zFar - zNear);
 P[14] = -1.0f;

 // Inverse eye pose = View matrix (row-major)
 PoseMath::Quaternion q{eyeRot.x, eyeRot.y, eyeRot.z, eyeRot.w};
 if (!PoseMath::Normalize(q)) q = {};
 const PoseMath::Quaternion invQ = PoseMath::Inverse(q);
 const PoseMath::Vector3 rx = PoseMath::Rotate(invQ, {1, 0, 0});
 const PoseMath::Vector3 ry = PoseMath::Rotate(invQ, {0, 1, 0});
 const PoseMath::Vector3 rz = PoseMath::Rotate(invQ, {0, 0, 1});
 const PoseMath::Vector3 t = PoseMath::Rotate(invQ, {-eyePos.x, -eyePos.y, -eyePos.z});

 float V[16]{
  rx.x, ry.x, rz.x, t.x,
  rx.y, ry.y, rz.y, t.y,
  rx.z, ry.z, rz.z, t.z,
  0.0f, 0.0f, 0.0f, 1.0f
 };

 // out = P * V (row-major, multiply by column vector)
 for (int r = 0; r < 4; ++r) {
  for (int c = 0; c < 4; ++c) {
   float sum = 0.0f;
   for (int k = 0; k < 4; ++k) sum += P[r * 4 + k] * V[k * 4 + c];
   outRowMajor[r * 4 + c] = sum;
  }
 }
}

// Build UnityEngine.Matrix4x4 (16 floats, column-major, OpenGL clip convention as expected by Camera.projectionMatrix)
// from an OpenXR asymmetric eye frustum (angleLeft, angleRight, angleUp, angleDown).
struct UnityMatrix4x4 {
 float m[16]{};
};

// Round VR eye texture / swapchain dimensions to a clean multiple of 16 (prevents SRP odd-height divide-by-zero).
inline uint32_t AlignEyeDimension(uint32_t dim) {
 return std::clamp((dim + 8u) & ~15u, 512u, 2560u);
}

// Build UnityEngine.Matrix4x4 for Camera.worldToCameraMatrix:
// diag(1, 1, -1) * inverse(TR), turning Unity +Z Transform forward into OpenGL camera -Z forward.
inline UnityMatrix4x4 BuildUnityViewMatrix(const UnityPose& pose) {
 PoseMath::Quaternion q = pose.rotation;
 if (!PoseMath::Normalize(q)) q = {};
 const double x = q.x, y = q.y, z = q.z, w = q.w;
 const double rot[3][3] = {
  {1.0 - 2.0 * (y * y + z * z), 2.0 * (x * y - z * w),       2.0 * (x * z + y * w)},
  {2.0 * (x * y + z * w),       1.0 - 2.0 * (x * x + z * z), 2.0 * (y * z - x * w)},
  {2.0 * (x * z - y * w),       2.0 * (y * z + x * w),       1.0 - 2.0 * (x * x + y * y)}
 };
 const double pos[3] = {pose.position.x, pose.position.y, pose.position.z};
 UnityMatrix4x4 out{};
 for (int row = 0; row < 3; ++row) {
  const double sign = (row == 2) ? -1.0 : 1.0;
  double trans = 0.0;
  for (int col = 0; col < 3; ++col) {
   const double coeff = sign * rot[col][row];
   out.m[col * 4 + row] = static_cast<float>(coeff);
   trans -= coeff * pos[col];
  }
  out.m[12 + row] = static_cast<float>(trans);
 }
 out.m[15] = 1.0f;
 return out;
}

inline UnityMatrix4x4 BuildUnityAsymmetricProjection(const XrFov& fov, float zNear, float zFar) {
 const float n = std::clamp(zNear, 0.02f, 1.0f);
 const float f = std::max(n + 10.0f, zFar);
 const float tanL = std::tan(std::clamp(fov.angleLeft, -1.48f, -0.05f));
 const float tanR = std::tan(std::clamp(fov.angleRight, 0.05f, 1.48f));
 const float tanU = std::tan(std::clamp(fov.angleUp, 0.05f, 1.48f));
 const float tanD = std::tan(std::clamp(fov.angleDown, -1.48f, -0.05f));
 const float w = std::max(1e-4f, tanR - tanL);
 const float h = std::max(1e-4f, tanU - tanD);

 UnityMatrix4x4 out{};
 // Column 0: m00, m10, m20, m30
 out.m[0] = 2.0f / w;
 // Column 1: m01, m11, m21, m31
 out.m[5] = 2.0f / h;
 // Column 2: m02, m12, m22, m32
 out.m[8] = (tanR + tanL) / w;
 out.m[9] = (tanU + tanD) / h;
 out.m[10] = -(f + n) / (f - n);
 out.m[11] = -1.0f;
 // Column 3: m03, m13, m23, m33
 out.m[14] = -(2.0f * f * n) / (f - n);
 return out;
}

} // namespace EaiVr
