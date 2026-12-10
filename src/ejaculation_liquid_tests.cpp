#include "ejaculation_liquid.h"
#include "ejaculation_liquid_d3d11.h"
#include "external_mesh.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

namespace {

int gFailures = 0;

void Check(bool cond, const char* msg) {
 if (!cond) {
  std::fprintf(stderr, "FAIL: %s\n", msg);
  ++gFailures;
 }
}

void MulMatVec4(const EaiVr::UnityMatrix4x4& m, const float v[4], float out[4]) {
 for (int row = 0; row < 4; ++row) {
  out[row] = m.m[0 * 4 + row] * v[0] +
             m.m[1 * 4 + row] * v[1] +
             m.m[2 * 4 + row] * v[2] +
             m.m[3 * 4 + row] * v[3];
 }
}

void TestLiveHlslCompilation() {
 std::string err;
 const bool ok = EaiLiquidD3D::VerifyCompileShaders(err);
 if (!ok) {
  std::fprintf(stderr, "HLSL compile error: %s\n", err.c_str());
 }
 Check(ok, "d3dcompiler_47 live HLSL 5.0 compile (VSMain + PSMain)");
}

void TestGpuViewProjMatrix() {
 // Camera at (1, 2, 3) looking along +Z (identity rotation)
 const EaiVr::UnityPose pose{{1.0f, 2.0f, 3.0f}, {0.0f, 0.0f, 0.0f, 1.0f}};
 const auto view = EaiVr::BuildUnityViewMatrix(pose);
 const EaiVr::XrFov fov{-0.785398f, 0.785398f, 0.785398f, -0.785398f}; // 90 deg symmetric
 const float zNear = 0.1f;
 const float zFar = 100.0f;
 const auto proj = EaiVr::BuildUnityAsymmetricProjection(fov, zNear, zFar);

 const auto vpRevFlip = EaiLiquidD3D::BuildGpuViewProj(view, proj, true, true);
 const auto vpStdUpright = EaiLiquidD3D::BuildGpuViewProj(view, proj, false, false);

 // Point at near plane center: world (1, 2, 3 + zNear)
 {
  const float p[4]{1.0f, 2.0f, 3.0f + zNear, 1.0f};
  float cRev[4]{}, cStd[4]{};
  MulMatVec4(vpRevFlip, p, cRev);
  MulMatVec4(vpStdUpright, p, cStd);
  Check(std::abs(cRev[2] / cRev[3] - 1.0f) < 1e-4f, "Reverse-Z near plane maps to z_ndc == 1.0");
  Check(std::abs(cStd[2] / cStd[3] - 0.0f) < 1e-4f, "Standard-Z near plane maps to z_ndc == 0.0");
 }

 // Point at far plane center: world (1, 2, 3 + zFar)
 {
  const float p[4]{1.0f, 2.0f, 3.0f + zFar, 1.0f};
  float cRev[4]{}, cStd[4]{};
  MulMatVec4(vpRevFlip, p, cRev);
  MulMatVec4(vpStdUpright, p, cStd);
  Check(std::abs(cRev[2] / cRev[3] - 0.0f) < 1e-4f, "Reverse-Z far plane maps to z_ndc == 0.0");
  Check(std::abs(cStd[2] / cStd[3] - 1.0f) < 1e-4f, "Standard-Z far plane maps to z_ndc == 1.0");
 }

 // Upper-right point in front of camera: world (1 + 1, 2 + 1, 3 + 2) -> x_ndc = +0.5, y_ndc = +/-0.5
 {
  const float p[4]{2.0f, 3.0f, 5.0f, 1.0f};
  float cFlip[4]{}, cUp[4]{};
  MulMatVec4(vpRevFlip, p, cFlip);
  MulMatVec4(vpStdUpright, p, cUp);
  Check(std::abs(cUp[0] / cUp[3] - 0.5f) < 1e-3f, "Upright X projection == +0.5");
  Check(std::abs(cUp[1] / cUp[3] - 0.5f) < 1e-3f, "Upright Y projection == +0.5");
  Check(std::abs(cFlip[0] / cFlip[3] - 0.5f) < 1e-3f, "Y-flipped X projection == +0.5");
  Check(std::abs(cFlip[1] / cFlip[3] + 0.5f) < 1e-3f, "Y-flipped Y projection == -0.5");
 }
}

void VerifyMeshIntegrity(const EjaculationLiquid::FluidMeshData& mesh,
                         const PoseMath::Vector3& center,
                         float radius,
                         const char* label) {
 Check(!mesh.Empty(), label);
 Check(mesh.verts.size() >= 100, "Smooth fluid mesh has sufficient vertex detail");
 Check((mesh.indices.size() % 3) == 0 && mesh.indices.size() >= 150, "Smooth fluid mesh has valid triangle list");
 Check(std::isfinite(center.x) && std::isfinite(center.y) && std::isfinite(center.z), "Fluid center is finite");
 Check(std::isfinite(radius) && radius > 0.01f, "Fluid radius is finite positive");

 bool allFinite = true;
 bool allNormUnit = true;
 bool allParamValid = true;
 bool allInBounds = true;
 for (const auto& v : mesh.verts) {
  if (!std::isfinite(v.px) || !std::isfinite(v.py) || !std::isfinite(v.pz) ||
      !std::isfinite(v.nx) || !std::isfinite(v.ny) || !std::isfinite(v.nz) ||
      !std::isfinite(v.thickness) || !std::isfinite(v.fade)) {
   allFinite = false;
   break;
  }
  const float nLen = std::sqrt(v.nx * v.nx + v.ny * v.ny + v.nz * v.nz);
  if (nLen < 0.95f || nLen > 1.05f) allNormUnit = false;
  if (v.thickness < -1e-4f || v.thickness > 1.0001f || v.fade < -1e-4f || v.fade > 1.0001f) allParamValid = false;
  const float dx = v.px - center.x, dy = v.py - center.y, dz = v.pz - center.z;
  if (std::sqrt(dx * dx + dy * dy + dz * dz) > radius + 1e-3f) allInBounds = false;
 }
 Check(allFinite, "All fluid vertices & normals are finite");
 Check(allNormUnit, "All fluid normals are unit length");
 Check(allParamValid, "All fluid thickness & fade values are within [0, 1]");
 Check(allInBounds, "Bounding center & radius enclose all fluid vertices");

 bool indicesValid = true;
 bool windingOutward = true;
 for (size_t i = 0; i + 2 < mesh.indices.size(); i += 3) {
  const uint32_t i0 = mesh.indices[i];
  const uint32_t i1 = mesh.indices[i + 1];
  const uint32_t i2 = mesh.indices[i + 2];
  if (i0 >= mesh.verts.size() || i1 >= mesh.verts.size() || i2 >= mesh.verts.size()) {
   indicesValid = false;
   break;
  }
  const auto& v0 = mesh.verts[i0];
  const auto& v1 = mesh.verts[i1];
  const auto& v2 = mesh.verts[i2];
  const PoseMath::Vector3 e1{v1.px - v0.px, v1.py - v0.py, v1.pz - v0.pz};
  const PoseMath::Vector3 e2{v2.px - v0.px, v2.py - v0.py, v2.pz - v0.pz};
  const PoseMath::Vector3 triN = EjaculationLiquid::Simulation::Cross(e1, e2);
  const PoseMath::Vector3 avgN{v0.nx + v1.nx + v2.nx, v0.ny + v1.ny + v2.ny, v0.nz + v1.nz + v2.nz};
  if (triN.x * avgN.x + triN.y * avgN.y + triN.z * avgN.z < -1e-6f) {
   windingOutward = false;
   break;
  }
 }
 Check(indicesValid, "All fluid triangle indices are within bounds");
 Check(windingOutward, "100% of fluid triangles have verified outward winding");
}

void TestSmoothFluidMeshModes() {
 // 1. ExternalShoot hitting a partner head collider -> body-clinging streaks + grounded puddles
 {
  EjaculationLiquid::Simulation sim;
  sim.Trigger(EjaculationLiquid::EmitMode::ExternalShoot);
  std::vector<EjaculationLiquid::BodyCollider> colliders;
  EjaculationLiquid::BodyCollider head{};
  head.boneId = 0;
  head.a = {0.0f, 1.15f, 0.45f};
  head.b = head.a;
  head.rot = {0.0f, 0.0f, 0.0f, 1.0f};
  head.radius = 0.14f;
  colliders.push_back(head);

  const PoseMath::Vector3 tip{0.0f, 1.05f, 0.0f};
  const PoseMath::Vector3 dir{0.0f, 0.25f, 0.968f};
  for (int step = 0; step < 90; ++step) {
   sim.Step(1.0f / 60.0f, tip, tip, dir, 0.0f, colliders);
  }
  EjaculationLiquid::FluidMeshData mesh;
  PoseMath::Vector3 center{};
  float radius = 0.0f;
  sim.BuildSmoothFluidMesh(mesh, center, radius);
  VerifyMeshIntegrity(mesh, center, radius, "ExternalShoot smooth fluid mesh non-empty");
 }

 // 2. PelvisOoze (tethered orifice overflow)
 {
  EjaculationLiquid::Simulation sim;
  sim.Trigger(EjaculationLiquid::EmitMode::PelvisOoze);
  const PoseMath::Vector3 orifice{0.0f, 0.92f, 0.0f};
  const PoseMath::Vector3 shaftDir{0.0f, 0.1f, 0.995f};
  for (int step = 0; step < 60; ++step) {
   sim.Step(1.0f / 60.0f, orifice, orifice, shaftDir, 0.0f);
  }
  EjaculationLiquid::FluidMeshData mesh;
  PoseMath::Vector3 center{};
  float radius = 0.0f;
  sim.BuildSmoothFluidMesh(mesh, center, radius);
  VerifyMeshIntegrity(mesh, center, radius, "PelvisOoze smooth fluid mesh non-empty");
 }

 // 3. MouthOoze (dual mouth corners)
 {
  EjaculationLiquid::Simulation sim;
  sim.Trigger(EjaculationLiquid::EmitMode::MouthOoze);
  const PoseMath::Vector3 cornerL{-0.03f, 1.35f, 0.0f};
  const PoseMath::Vector3 cornerR{0.03f, 1.35f, 0.0f};
  const PoseMath::Vector3 fwd{0.0f, 0.0f, 1.0f};
  for (int step = 0; step < 60; ++step) {
   sim.Step(1.0f / 60.0f, cornerL, cornerR, fwd, 0.0f);
  }
  EjaculationLiquid::FluidMeshData mesh;
  PoseMath::Vector3 center{};
  float radius = 0.0f;
  sim.BuildSmoothFluidMesh(mesh, center, radius);
  VerifyMeshIntegrity(mesh, center, radius, "MouthOoze smooth fluid mesh non-empty");
 }
}

void TestGlansTipLiveScaling() {
 // Simulate Ryu / endmin dih out bind-space base & glans tip (20cm shaft along -Y)
 const ExternalMesh::Vec base{0.0f, 0.10f, 0.0f};
 const ExternalMesh::Vec tip{0.0f, -0.10f, 0.0f};
 // Default values: pos(0,0,0), rot(0,0,0), scale(1,1,1), pivot(0,0,0)
 std::array<float, 12> vals{0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 1.f, 1.f, 1.f, 0.f, 0.f, 0.f};

 // 1. Scale 2.0x -> glans tip moves twice as far from pivot, length doubles from 20cm to 40cm
 vals[6] = 2.0f; vals[7] = 2.0f; vals[8] = 2.0f;
 const auto b2 = ExternalMesh::Transform(base, vals);
 const auto t2 = ExternalMesh::Transform(tip, vals);
 const float len2 = std::hypot(t2[0] - b2[0], std::hypot(t2[1] - b2[1], t2[2] - b2[2]));
 Check(std::abs(len2 - 0.40f) < 1e-4f, "2.0x penis scale doubles base-to-glans-tip length to 40cm");
 Check(std::abs(t2[1] - (-0.20f)) < 1e-4f, "2.0x penis scale moves glans tip proportionally");

 // 2. Scale 0.5x + translate +3cm in Z -> glans tip tracks both shrink and offset
 vals[6] = 0.5f; vals[7] = 0.5f; vals[8] = 0.5f;
 vals[2] = 3.0f; // +3cm in Z
 const auto bHalf = ExternalMesh::Transform(base, vals);
 const auto tHalf = ExternalMesh::Transform(tip, vals);
 const float lenHalf = std::hypot(tHalf[0] - bHalf[0], std::hypot(tHalf[1] - bHalf[1], tHalf[2] - bHalf[2]));
 Check(std::abs(lenHalf - 0.10f) < 1e-4f, "0.5x penis scale halves base-to-glans-tip length to 10cm");
 Check(std::abs(tHalf[2] - 0.03f) < 1e-4f, "Glans tip follows live translation offset accurately");
}

} // namespace

int main() {
 TestLiveHlslCompilation();
 TestGpuViewProjMatrix();
 TestSmoothFluidMeshModes();
 TestGlansTipLiveScaling();
 if (gFailures == 0) {
  std::printf("ejaculation_liquid_tests: ALL PASSED\n");
  return 0;
 }
 std::fprintf(stderr, "ejaculation_liquid_tests: %d FAILED\n", gFailures);
 return 1;
}
