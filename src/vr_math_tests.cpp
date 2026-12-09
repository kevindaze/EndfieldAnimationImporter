#include "vr_math.h"
#include <cmath>
#include <iostream>

namespace {
int failed = 0;
void Check(bool ok, const char* msg) {
 if (!ok) {
  std::cerr << "FAIL: " << msg << "\n";
  ++failed;
 }
}
bool Near(float a, float b, float eps = 1e-4f) {
 return std::abs(a - b) <= eps;
}
}

int main() {
 // 1. OpenXR right-handed (-Z forward) to Unity left-handed (+Z forward)
 {
  auto u = EaiVr::OpenXrPoseToUnity({0.5f, 1.6f, -2.0f}, {0.f, 0.f, 0.f, 1.f});
  Check(Near(u.position.x, 0.5f) && Near(u.position.y, 1.6f) && Near(u.position.z, 2.0f),
        "OpenXR position Z-reflection to Unity");
  Check(Near(u.rotation.w, 1.f), "Identity quaternion preserved");
 }

 // 2. Eye separation with IPD scale and world scale
 {
  EaiVr::UnityPose hmd{{0.f, 1.5f, 0.f}, {0.f, 0.f, 0.f, 1.f}};
  auto left = EaiVr::ComposeCameraPose(
   {10.f, 2.f, 5.f}, {0.f, 0.f, 0.f, 1.f}, false,
   {0.f, 1.5f, 0.f}, 0.f, hmd, {-0.032f, 0.f, 0.f}, 1.0f, 1.0f);
  auto right = EaiVr::ComposeCameraPose(
   {10.f, 2.f, 5.f}, {0.f, 0.f, 0.f, 1.f}, false,
   {0.f, 1.5f, 0.f}, 0.f, hmd, {0.032f, 0.f, 0.f}, 1.0f, 1.0f);
  Check(Near(right.position.x - left.position.x, 0.064f), "64mm IPD eye separation");
  Check(Near(left.position.y, 2.f) && Near(left.position.z, 5.f), "Recentered eye keeps anchor Y/Z");
 }

 // 3. Recenter yaw cancels initial HMD yaw
 {
  const auto yaw90 = PoseMath::YawPitch(90.f, 0.f);
  EaiVr::UnityPose hmd{{0.f, 1.5f, 0.f}, yaw90};
  auto pose = EaiVr::ComposeCameraPose(
   {0.f, 0.f, 0.f}, {0.f, 0.f, 0.f, 1.f}, false,
   {0.f, 1.5f, 0.f}, 90.f, hmd, {0.f, 0.f, 0.f}, 1.0f, 1.0f);
  Check(Near(EaiVr::ExtractYawDegrees(pose.rotation), 0.f, 0.05f), "Recenter yaw resets facing to 0 deg");
 }

 // 4. Vertical FOV calculation
 {
  EaiVr::XrFov fov{-0.785398f, 0.785398f, 0.785398f, -0.785398f};
  Check(Near(EaiVr::VerticalFovDegrees(fov), 90.f, 0.1f), "Symmetric 45-deg half-FOV gives 90-deg vertical FOV");
 }

 // 5. GF2VR-style locomotion: left stick forward + right stick snap turn + right grip world drag
 {
  EaiVr::LocomotionState loco{};
  EaiVr::ControllerInput in{};
  in.valid = true;
  in.moveY = 1.0f;
  EaiVr::StepLocomotion(loco, in, {0,0,0,1}, 0.f, {0,0,0,1}, 1.0f, 2.0f, true, 30.f, true, 0.1f);
  Check(Near(loco.offsetWorld.z, 0.2f, 1e-3f), "Left stick forward moves along +Z view direction");

  in = {};
  in.valid = true;
  in.turnX = 0.9f;
  EaiVr::StepLocomotion(loco, in, {0,0,0,1}, 0.f, {0,0,0,1}, 1.0f, 2.0f, true, 30.f, true, 0.05f);
  EaiVr::StepLocomotion(loco, in, {0,0,0,1}, 0.f, {0,0,0,1}, 1.0f, 2.0f, true, 30.f, true, 0.05f);
  Check(Near(loco.yawOffsetDeg, 30.f, 1e-3f), "Snap turn latches until stick returns to center");

  in = {};
  in.valid = true;
  in.rightGrip = 1.0f;
  in.rightHandPoseValid = true;
  in.rightHandUnity.position = {0.f, 1.0f, 0.f};
  EaiVr::StepLocomotion(loco, in, {0,0,0,1}, 0.f, {0,0,0,1}, 1.0f, 2.0f, true, 30.f, true, 0.05f);
  in.rightHandUnity.position = {0.f, 1.25f, 0.f};
  EaiVr::StepLocomotion(loco, in, {0,0,0,1}, 0.f, {0,0,0,1}, 1.0f, 2.0f, true, 30.f, true, 0.05f);
  Check(Near(loco.offsetWorld.y, -0.25f, 1e-3f), "World grip pulls viewpoint opposite to hand movement");
 }

 // 6. Ray-Quad intersection for floating VR EAI panel
 {
  float u = 0, v = 0, dist = 0;
  // Ray at origin pointing -Z hits quad at z=-1.0 centered at (0,0,-1)
  bool hit = EaiVr::IntersectRayQuadXr({0,0,0}, {0,0,0,1}, {0,0,-1.0f}, {0,0,0,1}, 0.6f, 0.8f, u, v, dist);
  Check(hit && Near(u, 0.5f) && Near(v, 0.5f) && Near(dist, 1.0f), "Center ray hits quad at (0.5, 0.5)");
  // Ray offset +0.15m right, +0.20m up -> u=0.75, v=0.25
  hit = EaiVr::IntersectRayQuadXr({0.15f, 0.20f, 0}, {0,0,0,1}, {0,0,-1.0f}, {0,0,0,1}, 0.6f, 0.8f, u, v, dist);
  Check(hit && Near(u, 0.75f) && Near(v, 0.25f), "Offset ray maps accurately to quad UV");
 }

 // 7. Unity column-major asymmetric projection matrix for True Dual-Eye VR
 {
  EaiVr::XrFov asym{-0.85f, 0.70f, 0.785398f, -0.785398f};
  auto mat = EaiVr::BuildUnityAsymmetricProjection(asym, 0.05f, 500.0f);
  Check(mat.m[0] > 0.5f && Near(mat.m[5], 1.0f, 0.02f) && Near(mat.m[11], -1.0f),
        "Unity asymmetric projection matrix has valid focal lengths and perspective divide");
  Check(mat.m[8] < 0.0f, "Left-shifted asymmetric FOV produces negative m02 offset");
 }

 // 8. Unity view matrix (worldToCameraMatrix) & 16-aligned eye dimensions
 {
  EaiVr::UnityPose pose{{1.0f, 2.0f, 3.0f}, {0, 0, 0, 1}};
  auto vm = EaiVr::BuildUnityViewMatrix(pose);
  Check(Near(vm.m[0], 1.0f) && Near(vm.m[5], 1.0f) && Near(vm.m[10], -1.0f) && Near(vm.m[15], 1.0f),
        "BuildUnityViewMatrix flips Z axis for OpenGL camera convention");
  Check(Near(vm.m[12], -1.0f) && Near(vm.m[13], -2.0f) && Near(vm.m[14], 3.0f),
        "BuildUnityViewMatrix translates camera position cleanly");
  Check(EaiVr::AlignEyeDimension(1754) == 1760 && EaiVr::AlignEyeDimension(1931) == 1936,
        "AlignEyeDimension rounds odd eye resolutions to multiples of 16");
  EaiVr::XrFov fL{-0.94f, 0.70f, 0.89f, -0.89f}, fR{-0.70f, 0.94f, 0.89f, -0.89f};
  const float reqVfov = EaiVr::RequiredSymmetricVfovDegrees(fL, fR, 1760.0f / 1936.0f);
  const float halfH = std::tan(reqVfov * 0.5f * EaiVr::kDegToRad);
  const float halfW = halfH * (1760.0f / 1936.0f);
  Check(halfW + 1e-3f >= std::abs(std::tan(fL.angleLeft)) && halfH + 1e-3f >= std::abs(std::tan(fL.angleUp)),
        "RequiredSymmetricVfovDegrees covers full asymmetric frustum without clipping");
 }

 return failed ? 1 : 0;
}
