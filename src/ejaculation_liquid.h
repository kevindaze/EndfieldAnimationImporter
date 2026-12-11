#pragma once
#include "pose_math.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

namespace EjaculationLiquid {

struct BodyCollider {
 int boneId = -1;            // 0=Head/Face, 1=Chest, 2=Pelvis, 3=LThigh, 4=RThigh
 PoseMath::Vector3 a{};      // sphere center or capsule start (bone world anchor)
 PoseMath::Vector3 b{};      // equal to a for sphere, or capsule end
 PoseMath::Quaternion rot{}; // bone world rotation for local-space sticking
 float radius = 0.09f;
};

struct Node {
 PoseMath::Vector3 pos{};
 PoseMath::Vector3 vel{};
 float radius = 0.005f;
 float restLen = 0.018f;
 bool pinnedToTip = false;
 bool grounded = false;
 int stuckBone = -1;
 PoseMath::Vector3 localPos{};
 PoseMath::Vector3 localNormal{0.f, 1.f, 0.f};
 PoseMath::Vector3 surfaceNormal{0.f, 1.f, 0.f};
 float stuckAge = 0.0f;
};

enum class EmitMode {
 ExternalShoot = 0, // Outside body: parabolic viscous bursts from penis tip
 PelvisOoze    = 1, // Inside pelvis/vagina: thick slow overflow & clinging drips from orifice
 MouthOoze     = 2  // Inside mouth: viscous white overflow dripping from both mouth corners
};

struct Strand {
 std::vector<Node> nodes;
 float age = 0.0f;
 float lifetime = 4.2f;
 float tetherDuration = 0.24f;
 bool isDroop = false;
 bool isOoze = false;
 uint8_t tetherSlot = 0; // 0 = primary origin (tip / pelvis / left mouth), 1 = secondary (right mouth)
 PoseMath::Vector3 tetherOffset{};
};

struct Droplet {
 PoseMath::Vector3 pos{};
 PoseMath::Vector3 vel{};
 float radius = 0.0045f;
 float age = 0.0f;
 float lifetime = 3.8f;
 bool grounded = false;
 int stuckBone = -1;
 PoseMath::Vector3 localPos{};
 PoseMath::Vector3 localNormal{0.f, 1.f, 0.f};
 PoseMath::Vector3 surfaceNormal{0.f, 1.f, 0.f};
 float stuckAge = 0.0f;
};

struct ProjectedNode {
 float x = 0.0f; // normalized viewport X (0..1)
 float y = 0.0f; // normalized viewport Y (0=top..1=bottom)
 float radiusPx = 2.0f;
 float alpha = 1.0f;
};

struct ProjectedStrand {
 std::vector<ProjectedNode> nodes;
};

struct ProjectedDrop {
 float x = 0.0f;
 float y = 0.0f;
 float radiusPx = 3.0f;
 float alpha = 1.0f;
};

struct MeshData {
 std::vector<PoseMath::Vector3> verts;
 std::vector<PoseMath::Vector3> norms;
 std::vector<PoseMath::Quaternion> tangents; // Unity Vector4 layout (x,y,z,w)
 std::vector<int32_t> tris;
 void Clear() { verts.clear(); norms.clear(); tangents.clear(); tris.clear(); }
};

struct FluidVertex {
 float px = 0.0f, py = 0.0f, pz = 0.0f;
 float nx = 0.0f, ny = 1.0f, nz = 0.0f;
 float thickness = 0.7f; // 0.15 (thin watery tendril) .. 1.0 (thick creamy head/pool)
 float fade = 1.0f;      // 0..1 lifetime fade
};

struct FluidMeshData {
 std::vector<FluidVertex> verts;
 std::vector<uint32_t> indices;
 void Clear() { verts.clear(); indices.clear(); }
 bool Empty() const { return verts.empty() || indices.empty(); }
};

struct Simulation {
 std::vector<Strand> strands;
 std::vector<Droplet> droplets;
 EmitMode mode = EmitMode::ExternalShoot;
 int pendingPulses = 0;
 float pulseTimer = 0.0f;
 int pulseIndex = 0;
 bool pendingDroop = false;
 float droopTimer = 0.0f;
 float shaftRadiusScale = 1.0f;
 uint32_t rng = 0x51A7F32Du;

 float Rand01() {
  rng = rng * 1664525u + 1013904223u;
  return float((rng >> 8) & 0xFFFFFFu) / float(0x1000000u);
 }
 float RandSigned() { return Rand01() * 2.0f - 1.0f; }

 void Reset() {
  strands.clear();
  droplets.clear();
  pendingPulses = 0;
  pulseTimer = 0.0f;
  pulseIndex = 0;
  pendingDroop = false;
  droopTimer = 0.0f;
 }

 void Trigger(EmitMode emitMode = EmitMode::ExternalShoot) {
  mode = emitMode;
  if (emitMode == EmitMode::ExternalShoot) {
   pendingPulses = 4;
   pulseTimer = 0.0f;
   pulseIndex = 0;
   pendingDroop = true;
   droopTimer = 1.15f;
  } else {
   pendingPulses = 5;
   pulseTimer = 0.0f;
   pulseIndex = 0;
   pendingDroop = true;
   droopTimer = 1.65f;
  }
 }

 bool Active() const {
  return pendingPulses > 0 || pendingDroop || !strands.empty() || !droplets.empty();
 }

 static PoseMath::Vector3 NormalizeSafe(PoseMath::Vector3 v, PoseMath::Vector3 fallback) {
  const float len = std::sqrt(v.x * v.x + v.y * v.y + v.z * v.z);
  if (!std::isfinite(len) || len < 1e-5f) return fallback;
  return {v.x / len, v.y / len, v.z / len};
 }

 static PoseMath::Vector3 Cross(PoseMath::Vector3 a, PoseMath::Vector3 b) {
  return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
 }

 void SpawnOozeWave(const PoseMath::Vector3& posA, const PoseMath::Vector3& posB,
                    const PoseMath::Vector3& outDir, int idx, bool dualCorner) {
  const PoseMath::Vector3 fwd = NormalizeSafe(outDir, {0.0f, -0.3f, 1.0f});
  const PoseMath::Vector3 worldUp{0.0f, 1.0f, 0.0f};
  const PoseMath::Vector3 right = NormalizeSafe(Cross(worldUp, fwd), {1.0f, 0.0f, 0.0f});
  // World-down projected onto the plane perpendicular to the penis shaft axis (bottom of the shaft cross-section)
  const float downDot = -fwd.y;
  const PoseMath::Vector3 shaftDown = NormalizeSafe({
   -fwd.x * downDot,
   -1.0f - fwd.y * downDot,
   -fwd.z * downDot
  }, Cross(right, fwd));

  // PelvisOoze emits right along the penis-radius perimeter at the vaginal orifice junction;
  // MouthOoze emits from the left & right mouth corners.
  constexpr float kRimAnglesRad[5] = {0.42f, 1.05f, 0.22f, 0.85f, 0.62f}; // ~13°..60° from bottom around shaft
  const int streams = 2;
  for (int c = 0; c < streams; ++c) {
   if (dualCorner && idx > 0 && (idx % 2 == 1) && c == (idx / 2) % 2) continue;
   const float lateralSign = (c == 0) ? -1.0f : 1.0f;
   PoseMath::Vector3 rimOffset{};
   PoseMath::Vector3 radialDir{};
   if (!dualCorner) {
    const float angle = lateralSign * (kRimAnglesRad[idx % 5] + RandSigned() * 0.14f);
    const float sinA = std::sin(angle);
    const float cosA = std::cos(angle);
    radialDir = NormalizeSafe({
     right.x * sinA + shaftDown.x * cosA,
     right.y * sinA + shaftDown.y * cosA,
     right.z * sinA + shaftDown.z * cosA
    }, shaftDown);
    const float shaftRimRadius = 0.023f * std::clamp(shaftRadiusScale, 0.25f, 3.0f);
    rimOffset = {
     radialDir.x * shaftRimRadius,
     radialDir.y * shaftRimRadius,
     radialDir.z * shaftRimRadius
    };
   }
   const PoseMath::Vector3 baseAnchor = dualCorner ? ((c == 0) ? posA : posB) : posA;
   const PoseMath::Vector3 orig{
    baseAnchor.x + rimOffset.x,
    baseAnchor.y + rimOffset.y,
    baseAnchor.z + rimOffset.z
   };

   Strand s{};
   s.age = 0.0f;
   s.lifetime = 10.2f + Rand01() * 1.0f;
   s.tetherDuration = 1.45f + Rand01() * 1.05f;
   s.isDroop = true;
   s.isOoze = true;
   s.tetherSlot = static_cast<uint8_t>(dualCorner ? c : 0);
   s.tetherOffset = rimOffset;

   constexpr int kNodes = 12;
   s.nodes.resize(kNodes);
   const float oozeSpd = (dualCorner ? 0.14f : 0.22f) * (0.85f + Rand01() * 0.35f);
   const PoseMath::Vector3 emitDir = dualCorner
    ? NormalizeSafe({
       fwd.x * 0.72f + right.x * (lateralSign * 0.28f),
       fwd.y * 0.30f - 0.45f,
       fwd.z * 0.72f + right.z * (lateralSign * 0.28f)
      }, {0.0f, -1.0f, 0.0f})
    : NormalizeSafe({
       fwd.x * 0.55f + radialDir.x * 0.65f,
       fwd.y * 0.55f + radialDir.y * 0.65f - 0.35f,
       fwd.z * 0.55f + radialDir.z * 0.65f
      }, {0.0f, -1.0f, 0.0f});

   for (int i = 0; i < kNodes; ++i) {
    const float t = float(i) / float(kNodes - 1);
    Node& n = s.nodes[i];
    n.pos = {
     orig.x + emitDir.x * (1.0f - t) * 0.018f,
     orig.y + emitDir.y * (1.0f - t) * 0.018f,
     orig.z + emitDir.z * (1.0f - t) * 0.018f
    };
    const float vScale = 1.0f - t * 0.80f;
    n.vel = {emitDir.x * oozeSpd * vScale, emitDir.y * oozeSpd * vScale, emitDir.z * oozeSpd * vScale};
    const float headR = dualCorner ? 0.0072f : 0.0105f;
    const float midR = dualCorner ? 0.0038f : 0.0054f;
    n.radius = (i == 0) ? headR : (midR - 0.0018f * std::sin(t * 3.14159f));
    n.restLen = 0.015f;
    n.pinnedToTip = (i == kNodes - 1);
   }
   strands.push_back(std::move(s));

   const int beadCount = dualCorner ? 2 : 3;
   for (int b = 0; b < beadCount; ++b) {
    Droplet dr{};
    dr.pos = {
     orig.x + radialDir.x * (0.004f + Rand01() * 0.006f),
     orig.y - 0.004f,
     orig.z + radialDir.z * (0.004f + Rand01() * 0.006f)
    };
    dr.vel = {
     emitDir.x * oozeSpd * 0.90f + right.x * RandSigned() * 0.06f,
     -0.08f - Rand01() * 0.10f,
     emitDir.z * oozeSpd * 0.90f + right.z * RandSigned() * 0.06f
    };
    dr.radius = (dualCorner ? 0.0040f : 0.0054f) + Rand01() * 0.0030f;
    dr.lifetime = 9.8f + Rand01() * 1.0f;
    droplets.push_back(dr);
   }
  }
 }

 void SpawnPulse(const PoseMath::Vector3& tipPos, const PoseMath::Vector3& tipDir, int idx) {
  const PoseMath::Vector3 fwd = NormalizeSafe(tipDir, {0.0f, 0.25f, 1.0f});
  const PoseMath::Vector3 refUp = (std::abs(fwd.y) < 0.92f) ? PoseMath::Vector3{0.0f, 1.0f, 0.0f} : PoseMath::Vector3{1.0f, 0.0f, 0.0f};
  const PoseMath::Vector3 right = NormalizeSafe(Cross(refUp, fwd), {1.0f, 0.0f, 0.0f});
  const PoseMath::Vector3 up = NormalizeSafe(Cross(fwd, right), {0.0f, 1.0f, 0.0f});

  // Decreasing pulse strength across 4 rhythmic spurts
  const float power = std::max(0.55f, 1.0f - float(idx) * 0.14f);
  const float baseSpeed = (1.65f + Rand01() * 0.55f) * power;
  const float spreadX = RandSigned() * 0.14f;
  const float spreadY = 0.16f + Rand01() * 0.14f; // slight upward arc

  const PoseMath::Vector3 jetDir = NormalizeSafe({
   fwd.x + right.x * spreadX + up.x * spreadY,
   fwd.y + right.y * spreadX + up.y * spreadY,
   fwd.z + right.z * spreadX + up.z * spreadY
  }, fwd);

  // Main viscous connected strand (head blob + stretching stringy tail)
  Strand s{};
  s.age = 0.0f;
  s.lifetime = 10.2f + Rand01() * 0.9f;
  s.tetherDuration = 0.20f + Rand01() * 0.16f;
  constexpr int kNodes = 14;
  s.nodes.resize(kNodes);
  for (int i = 0; i < kNodes; ++i) {
   const float t = float(i) / float(kNodes - 1); // 0 = leading blob, 1 = tail at tip
   Node& n = s.nodes[i];
   const float leadDist = (1.0f - t) * 0.024f;
   n.pos = {
    tipPos.x + jetDir.x * leadDist,
    tipPos.y + jetDir.y * leadDist,
    tipPos.z + jetDir.z * leadDist
   };
   // Velocity gradient from head to tail stretches the liquid into a viscous string!
   const float vScale = (1.0f - t * 0.72f);
   const float wobble = (1.0f - t) * 0.08f;
   n.vel = {
    jetDir.x * baseSpeed * vScale + right.x * RandSigned() * wobble,
    jetDir.y * baseSpeed * vScale + up.y * RandSigned() * wobble,
    jetDir.z * baseSpeed * vScale + right.z * RandSigned() * wobble
   };
   // Thick leading head blob -> thin stretched middle -> small bulbous tail
   if (i == 0) n.radius = 0.0105f * power;
   else if (i == 1) n.radius = 0.0080f * power;
   else if (i == kNodes - 1) n.radius = 0.0042f;
   else n.radius = (0.0052f - 0.0026f * std::sin(t * 3.14159f)) * (0.85f + 0.15f * power);
   n.restLen = 0.016f;
   n.pinnedToTip = (i == kNodes - 1);
  }
  strands.push_back(std::move(s));

  // Secondary thinner viscous filament trailing beside main jet
  if (idx < 3) {
   Strand sub{};
   sub.age = 0.0f;
   sub.lifetime = 9.8f + Rand01() * 0.9f;
   sub.tetherDuration = 0.28f + Rand01() * 0.15f;
   constexpr int kSub = 10;
   sub.nodes.resize(kSub);
   const float sx = RandSigned() * 0.22f;
   const float sy = 0.10f + Rand01() * 0.18f;
   const PoseMath::Vector3 subDir = NormalizeSafe({
    fwd.x + right.x * sx + up.x * sy,
    fwd.y + right.y * sx + up.y * sy,
    fwd.z + right.z * sx + up.z * sy
   }, fwd);
   const float subSpeed = baseSpeed * (0.72f + Rand01() * 0.22f);
   for (int i = 0; i < kSub; ++i) {
    const float t = float(i) / float(kSub - 1);
    Node& n = sub.nodes[i];
    n.pos = {
     tipPos.x + subDir.x * (1.0f - t) * 0.015f,
     tipPos.y + subDir.y * (1.0f - t) * 0.015f,
     tipPos.z + subDir.z * (1.0f - t) * 0.015f
    };
    const float vScale = 1.0f - t * 0.78f;
    n.vel = {subDir.x * subSpeed * vScale, subDir.y * subSpeed * vScale, subDir.z * subSpeed * vScale};
    n.radius = (i == 0) ? 0.0068f : (0.0032f - 0.0014f * std::sin(t * 3.14159f));
    n.restLen = 0.014f;
    n.pinnedToTip = (i == kSub - 1);
   }
   strands.push_back(std::move(sub));
  }

  // Satellite glossy droplets
  const int dropCount = 4 + (idx == 0 ? 3 : 0);
  for (int d = 0; d < dropCount; ++d) {
   Droplet dr{};
   const float dx = RandSigned() * 0.28f;
   const float dy = 0.08f + Rand01() * 0.25f;
   const PoseMath::Vector3 dDir = NormalizeSafe({
    fwd.x + right.x * dx + up.x * dy,
    fwd.y + right.y * dx + up.y * dy,
    fwd.z + right.z * dx + up.z * dy
   }, fwd);
   const float spd = baseSpeed * (0.75f + Rand01() * 0.45f);
   dr.pos = tipPos;
   dr.vel = {dDir.x * spd, dDir.y * spd, dDir.z * spd};
   dr.radius = 0.0035f + Rand01() * 0.0042f;
   dr.lifetime = 9.6f + Rand01() * 1.0f;
   droplets.push_back(dr);
  }
 }

 void SpawnDroopStrand(const PoseMath::Vector3& tipPos, const PoseMath::Vector3& tipDir) {
  Strand d{};
  d.age = 0.0f;
  d.lifetime = 10.5f;
  d.tetherDuration = 2.6f; // hangs & stretches slowly from the tip!
  d.isDroop = true;
  constexpr int kDroop = 11;
  d.nodes.resize(kDroop);
  const PoseMath::Vector3 fwd = NormalizeSafe(tipDir, {0.0f, 0.0f, 1.0f});
  for (int i = 0; i < kDroop; ++i) {
   const float t = float(i) / float(kDroop - 1);
   Node& n = d.nodes[i];
   n.pos = {
    tipPos.x + fwd.x * 0.008f * (1.0f - t),
    tipPos.y - 0.010f * (1.0f - t),
    tipPos.z + fwd.z * 0.008f * (1.0f - t)
   };
   n.vel = {fwd.x * 0.12f * (1.0f - t), -0.05f * (1.0f - t), fwd.z * 0.12f * (1.0f - t)};
   n.radius = (i == 0) ? 0.0072f : (0.0036f - 0.0020f * std::sin(t * 3.14159f));
   n.restLen = 0.014f;
   n.pinnedToTip = (i == kDroop - 1);
  }
  strands.push_back(std::move(d));
 }

 static bool ProjectOntoCollider(const PoseMath::Vector3& pt, const BodyCollider& col,
                                 bool requireHit, PoseMath::Vector3& outSurf, PoseMath::Vector3& outNorm) {
  const PoseMath::Vector3 ab{col.b.x - col.a.x, col.b.y - col.a.y, col.b.z - col.a.z};
  const float abLenSq = ab.x * ab.x + ab.y * ab.y + ab.z * ab.z;
  float t = 0.0f;
  if (abLenSq > 1e-6f) {
   t = std::clamp(((pt.x - col.a.x) * ab.x + (pt.y - col.a.y) * ab.y + (pt.z - col.a.z) * ab.z) / abLenSq, 0.0f, 1.0f);
  }
  const PoseMath::Vector3 closest{col.a.x + ab.x * t, col.a.y + ab.y * t, col.a.z + ab.z * t};
  const PoseMath::Vector3 diff{pt.x - closest.x, pt.y - closest.y, pt.z - closest.z};
  const float dist = std::sqrt(diff.x * diff.x + diff.y * diff.y + diff.z * diff.z);
  if (requireHit && dist > col.radius + 0.006f) return false;
  outNorm = (dist > 1e-5f) ? PoseMath::Vector3{diff.x / dist, diff.y / dist, diff.z / dist}
                           : PoseMath::Vector3{0.0f, 1.0f, 0.0f};
  const float surfR = col.radius + 0.0022f;
  outSurf = {closest.x + outNorm.x * surfR, closest.y + outNorm.y * surfR, closest.z + outNorm.z * surfR};
  return true;
 }

 static const BodyCollider* FindCollider(const std::vector<BodyCollider>& cols, int boneId) {
  for (const auto& c : cols) {
   if (c.boneId == boneId) return &c;
  }
  return nullptr;
 }

 static void StickToCollider(const PoseMath::Vector3& surfPos, const PoseMath::Vector3& surfNorm,
                             const BodyCollider& col, int& outBone,
                             PoseMath::Vector3& outLocalPos, PoseMath::Vector3& outLocalNorm,
                             PoseMath::Vector3& outWorldNorm) {
  const PoseMath::Quaternion invRot = PoseMath::Inverse(col.rot);
  const PoseMath::Vector3 rel{surfPos.x - col.a.x, surfPos.y - col.a.y, surfPos.z - col.a.z};
  outBone = col.boneId;
  outLocalPos = PoseMath::Rotate(invRot, rel);
  outLocalNorm = NormalizeSafe(PoseMath::Rotate(invRot, surfNorm), {0.f, 1.f, 0.f});
  outWorldNorm = surfNorm;
 }

 void Step(float dt, const PoseMath::Vector3& originA, const PoseMath::Vector3& originB,
           const PoseMath::Vector3& emitDir, float floorY,
           const std::vector<BodyCollider>& bodyColliders = {}) {
  if (!std::isfinite(dt) || dt <= 0.0f) return;
  const float safeDt = std::min(dt, 0.05f);

  if (pendingPulses > 0) {
   pulseTimer -= safeDt;
   if (pulseTimer <= 0.0f) {
    if (mode == EmitMode::ExternalShoot) {
     SpawnPulse(originA, emitDir, pulseIndex);
     pulseTimer = 0.26f + Rand01() * 0.08f;
    } else {
     SpawnOozeWave(originA, originB, emitDir, pulseIndex, mode == EmitMode::MouthOoze);
     pulseTimer = 0.42f + Rand01() * 0.12f;
    }
    ++pulseIndex;
    --pendingPulses;
   }
  }
  if (pendingDroop) {
   droopTimer -= safeDt;
   if (droopTimer <= 0.0f) {
    if (mode == EmitMode::ExternalShoot) {
     SpawnDroopStrand(originA, emitDir);
    } else {
     SpawnOozeWave(originA, originB, emitDir, 0, mode == EmitMode::MouthOoze);
    }
    pendingDroop = false;
   }
  }

  constexpr float kGravity = 9.81f;
  const int substeps = std::max(1, int(std::ceil(safeDt / 0.008f)));
  const float h = safeDt / float(substeps);
  const float airDrag = std::exp(-0.85f * h);
  const float droopDrag = std::exp(-3.2f * h);

  auto advanceStuck = [&](PoseMath::Vector3& pos, PoseMath::Vector3& surfNorm,
                          int& stuckBone, PoseMath::Vector3& localPos,
                          PoseMath::Vector3& localNorm, float& stuckAge, float stepDt) -> bool {
   const BodyCollider* col = FindCollider(bodyColliders, stuckBone);
   if (!col) {
    stuckBone = -1;
    return false;
   }
   stuckAge += stepDt;
   const PoseMath::Vector3 worldRel = PoseMath::Rotate(col->rot, localPos);
   pos = {col->a.x + worldRel.x, col->a.y + worldRel.y, col->a.z + worldRel.z};
   surfNorm = NormalizeSafe(PoseMath::Rotate(col->rot, localNorm), {0.f, 1.f, 0.f});

   // Viscous slow downward creeping along the skin/hair surface tangent (like thick anime cum streaks!)
   const float slideSpd = 0.028f * std::exp(-stuckAge * 0.42f);
   if (slideSpd > 0.0015f) {
    const float downDot = -surfNorm.y;
    const PoseMath::Vector3 tanDown = NormalizeSafe({
     -surfNorm.x * downDot,
     -1.0f - surfNorm.y * downDot,
     -surfNorm.z * downDot
    }, {0.f, -1.f, 0.f});
    const PoseMath::Vector3 moved{
     pos.x + tanDown.x * slideSpd * stepDt,
     pos.y + tanDown.y * slideSpd * stepDt,
     pos.z + tanDown.z * slideSpd * stepDt
    };
    PoseMath::Vector3 projPos{}, projNorm{};
    if (ProjectOntoCollider(moved, *col, false, projPos, projNorm)) {
     pos = projPos;
     surfNorm = projNorm;
     const PoseMath::Quaternion invRot = PoseMath::Inverse(col->rot);
     localPos = PoseMath::Rotate(invRot, {pos.x - col->a.x, pos.y - col->a.y, pos.z - col->a.z});
     localNorm = NormalizeSafe(PoseMath::Rotate(invRot, surfNorm), {0.f, 1.f, 0.f});
    }
   }
   return true;
  };

  for (auto& s : strands) {
   s.age += safeDt;
   const bool tetherActive = (s.age < s.tetherDuration);
   const PoseMath::Vector3& anchorPos = (s.tetherSlot == 1) ? originB : originA;
   const size_t nCount = s.nodes.size();
   bool anyNewlyStuck = false;
   for (int step = 0; step < substeps; ++step) {
    for (size_t i = 0; i < nCount; ++i) {
     auto& n = s.nodes[i];
     if (n.pinnedToTip && tetherActive) {
      const PoseMath::Vector3 targetPos{
       anchorPos.x + s.tetherOffset.x,
       anchorPos.y + s.tetherOffset.y,
       anchorPos.z + s.tetherOffset.z
      };
      const float tdx = targetPos.x - n.pos.x;
      const float tdy = targetPos.y - n.pos.y;
      const float tdz = targetPos.z - n.pos.z;
      if (tdx * tdx + tdy * tdy + tdz * tdz < 0.30f * 0.30f) {
       n.pos = targetPos;
      }
      n.vel = {};
      continue;
     }
     if (n.stuckBone >= 0) {
      if (advanceStuck(n.pos, n.surfaceNormal, n.stuckBone, n.localPos, n.localNormal, n.stuckAge, h)) {
       n.vel = {};
       continue;
      }
     }
     if (n.grounded) {
      n.vel.x *= 0.85f;
      n.vel.z *= 0.85f;
      n.vel.y = 0.0f;
      continue;
     }
     const float g = s.isOoze ? (kGravity * 0.30f) : (s.isDroop ? (kGravity * 0.35f) : kGravity);
     n.vel.y -= g * h;
     const float drag = s.isDroop ? droopDrag : airDrag;
     n.vel.x *= drag;
     n.vel.y *= drag;
     n.vel.z *= drag;
     n.pos.x += n.vel.x * h;
     n.pos.y += n.vel.y * h;
     n.pos.z += n.vel.z * h;
    }

    // Viscoelastic strand constraint (allows smooth curvy stretching without jagged straight sticks)
    const float stiffness = s.isDroop ? 32.0f : 42.0f;
    const float maxStretch = s.isDroop ? 0.036f : 0.044f;
    for (size_t i = 0; i + 1 < nCount; ++i) {
     auto& a = s.nodes[i];
     auto& b = s.nodes[i + 1];
     const bool aFixed = (a.pinnedToTip && tetherActive) || a.grounded || (a.stuckBone >= 0);
     const bool bFixed = (b.pinnedToTip && tetherActive) || b.grounded || (b.stuckBone >= 0);
     if (aFixed && bFixed) continue;
     const float dx = b.pos.x - a.pos.x;
     const float dy = b.pos.y - a.pos.y;
     const float dz = b.pos.z - a.pos.z;
     const float dist = std::sqrt(dx * dx + dy * dy + dz * dz);
     if (dist <= a.restLen || dist < 1e-5f) continue;
     const float nx = dx / dist, ny = dy / dist, nz = dz / dist;
     const float excess = dist - a.restLen;
     const float pull = excess * stiffness * h;
     if (!aFixed) {
      a.vel.x += nx * pull;
      a.vel.y += ny * pull;
      a.vel.z += nz * pull;
     }
     if (!bFixed) {
      b.vel.x -= nx * pull;
      b.vel.y -= ny * pull;
      b.vel.z -= nz * pull;
     }
     if (dist > maxStretch) {
      const float corr = (dist - maxStretch) * 0.48f;
      if (!aFixed && !bFixed) {
       a.pos.x += nx * corr; a.pos.y += ny * corr; a.pos.z += nz * corr;
       b.pos.x -= nx * corr; b.pos.y -= ny * corr; b.pos.z -= nz * corr;
      } else if (!aFixed) {
       a.pos.x += nx * corr * 2.0f; a.pos.y += ny * corr * 2.0f; a.pos.z += nz * corr * 2.0f;
      } else if (!bFixed) {
       b.pos.x -= nx * corr * 2.0f; b.pos.y -= ny * corr * 2.0f; b.pos.z -= nz * corr * 2.0f;
      }
     }
    }

    // Partner body sticking + floor collision
    for (auto& n : s.nodes) {
     if (!n.grounded && n.stuckBone < 0 && !(n.pinnedToTip && tetherActive) && !bodyColliders.empty()) {
      for (const auto& col : bodyColliders) {
       // Skip pelvis sticking on PelvisOoze during the first 0.25s so it exits cleanly before clinging to thighs/pelvis
       if (s.isOoze && mode == EmitMode::PelvisOoze && col.boneId == 2 && s.age < 0.28f) continue;
       PoseMath::Vector3 surfPos{}, surfNorm{};
       if (ProjectOntoCollider(n.pos, col, true, surfPos, surfNorm)) {
        n.pos = surfPos;
        n.vel = {};
        StickToCollider(surfPos, surfNorm, col, n.stuckBone, n.localPos, n.localNormal, n.surfaceNormal);
        anyNewlyStuck = true;
        break;
       }
      }
     }
     if (n.stuckBone < 0 && n.pos.y <= floorY + 0.005f) {
      n.pos.y = floorY + 0.005f;
      n.vel.y = 0.0f;
      n.grounded = true;
     }
    }
   }
   if (anyNewlyStuck) {
    s.lifetime = std::max(s.lifetime, s.age + 9.5f);
    s.lifetime = std::min(s.lifetime, 11.5f);
   }
  }

  for (auto& d : droplets) {
   d.age += safeDt;
   if (d.stuckBone >= 0) {
    if (advanceStuck(d.pos, d.surfaceNormal, d.stuckBone, d.localPos, d.localNormal, d.stuckAge, safeDt)) {
     d.vel = {};
     continue;
    }
   }
   if (!d.grounded) {
    d.vel.y -= kGravity * safeDt;
    const float drag = std::exp(-0.6f * safeDt);
    d.vel.x *= drag; d.vel.y *= drag; d.vel.z *= drag;
    d.pos.x += d.vel.x * safeDt;
    d.pos.y += d.vel.y * safeDt;
    d.pos.z += d.vel.z * safeDt;
    if (!bodyColliders.empty()) {
     for (const auto& col : bodyColliders) {
      if (mode == EmitMode::PelvisOoze && col.boneId == 2 && d.age < 0.25f) continue;
      PoseMath::Vector3 surfPos{}, surfNorm{};
      if (ProjectOntoCollider(d.pos, col, true, surfPos, surfNorm)) {
       d.pos = surfPos;
       d.vel = {};
       StickToCollider(surfPos, surfNorm, col, d.stuckBone, d.localPos, d.localNormal, d.surfaceNormal);
       d.lifetime = std::min(11.5f, std::max(d.lifetime, d.age + 9.5f));
       break;
      }
     }
    }
    if (d.stuckBone < 0 && d.pos.y <= floorY + 0.004f) {
     d.pos.y = floorY + 0.004f;
     d.vel = {};
     d.grounded = true;
    }
   }
  }

  strands.erase(std::remove_if(strands.begin(), strands.end(),
   [](const Strand& s) { return s.age >= s.lifetime; }), strands.end());
  droplets.erase(std::remove_if(droplets.begin(), droplets.end(),
   [](const Droplet& d) { return d.age >= d.lifetime; }), droplets.end());
 }

 // Build a unified 3D smooth-normal triangle mesh (tapered viscous tubes + elongated droplets)
 // in local space relative to `origin` so the Unity GameObject Transform sits right at the emitter
 // (proper culling bounds, Light/Reflection probes, and full floating-point precision).
 void BuildMesh(MeshData& out, const PoseMath::Vector3& origin = {}) const {
  out.Clear();
  constexpr float kTwoPi = 6.28318530718f;

  // 1. Tapered 3D tubes with rounded hemisphere caps for each viscous strand
  for (const auto& s : strands) {
   const size_t nCount = s.nodes.size();
   if (nCount < 2) continue;
   const float fade = std::clamp((s.lifetime - s.age) / 1.0f, 0.f, 1.f);
   if (fade <= 0.02f) continue;

   constexpr int kSides = 8;
   const int32_t baseVert = int32_t(out.verts.size());

   PoseMath::Vector3 prevRight{1.f, 0.f, 0.f};
   for (size_t i = 0; i < nCount; ++i) {
    const auto& n = s.nodes[i];
    PoseMath::Vector3 tan{};
    if (i == 0) {
     tan = {s.nodes[1].pos.x - n.pos.x, s.nodes[1].pos.y - n.pos.y, s.nodes[1].pos.z - n.pos.z};
    } else if (i + 1 == nCount) {
     tan = {n.pos.x - s.nodes[i - 1].pos.x, n.pos.y - s.nodes[i - 1].pos.y, n.pos.z - s.nodes[i - 1].pos.z};
    } else {
     tan = {s.nodes[i + 1].pos.x - s.nodes[i - 1].pos.x,
            s.nodes[i + 1].pos.y - s.nodes[i - 1].pos.y,
            s.nodes[i + 1].pos.z - s.nodes[i - 1].pos.z};
    }
    tan = NormalizeSafe(tan, {0.f, -1.f, 0.f});
    // Parallel-transport perpendicular frame
    PoseMath::Vector3 right{
     prevRight.x - tan.x * (prevRight.x * tan.x + prevRight.y * tan.y + prevRight.z * tan.z),
     prevRight.y - tan.y * (prevRight.x * tan.x + prevRight.y * tan.y + prevRight.z * tan.z),
     prevRight.z - tan.z * (prevRight.x * tan.x + prevRight.y * tan.y + prevRight.z * tan.z)
    };
    const float rLen = std::sqrt(right.x * right.x + right.y * right.y + right.z * right.z);
    if (rLen < 1e-4f) {
     const PoseMath::Vector3 alt = (std::abs(tan.y) < 0.9f) ? PoseMath::Vector3{0.f, 1.f, 0.f} : PoseMath::Vector3{1.f, 0.f, 0.f};
     right = NormalizeSafe(Cross(alt, tan), {1.f, 0.f, 0.f});
    } else {
     right = {right.x / rLen, right.y / rLen, right.z / rLen};
    }
    prevRight = right;
    const PoseMath::Vector3 up = NormalizeSafe(Cross(tan, right), {0.f, 1.f, 0.f});

    // Dynamic stretch thinning so pulled viscous strands visibly thin out in mid-air
    float stretchThin = 1.0f;
    if (i > 0 && i + 1 < nCount) {
     const auto& p0 = s.nodes[i - 1].pos;
     const auto& p1 = s.nodes[i + 1].pos;
     const float d1 = std::hypot(n.pos.x - p0.x, std::hypot(n.pos.y - p0.y, n.pos.z - p0.z));
     const float d2 = std::hypot(p1.x - n.pos.x, std::hypot(p1.y - n.pos.y, p1.z - n.pos.z));
     const float avg = (d1 + d2) * 0.5f;
     stretchThin = std::clamp(n.restLen / std::max(n.restLen, avg), 0.38f, 1.0f);
    }
    const float rad = std::max(0.0026f, n.radius * 1.45f * stretchThin * (0.35f + 0.65f * fade));
    const float yScale = n.grounded ? 0.55f : 1.0f;
    const float xzScale = n.grounded ? 1.35f : 1.0f;

    for (int k = 0; k < kSides; ++k) {
     const float ang = kTwoPi * float(k) / float(kSides);
     const float ca = std::cos(ang), sa = std::sin(ang);
     PoseMath::Vector3 dir{
      right.x * ca + up.x * sa,
      right.y * ca + up.y * sa,
      right.z * ca + up.z * sa
     };
     out.verts.push_back({
      (n.pos.x - origin.x) + dir.x * rad * xzScale,
      (n.pos.y - origin.y) + dir.y * rad * yScale,
      (n.pos.z - origin.z) + dir.z * rad * xzScale
     });
     out.norms.push_back(NormalizeSafe(dir, {0.f, 1.f, 0.f}));
     out.tangents.push_back({tan.x, tan.y, tan.z, 1.0f});
    }
   }

   // Connect rings (outward CW winding in Unity left-handed coordinates!)
   for (size_t i = 0; i + 1 < nCount; ++i) {
    const int32_t r0 = baseVert + int32_t(i) * kSides;
    const int32_t r1 = r0 + kSides;
    for (int k = 0; k < kSides; ++k) {
     const int kNext = (k + 1) % kSides;
     out.tris.push_back(r0 + k);
     out.tris.push_back(r1 + kNext);
     out.tris.push_back(r1 + k);
     out.tris.push_back(r0 + k);
     out.tris.push_back(r0 + kNext);
     out.tris.push_back(r1 + kNext);
    }
   }

   // Rounded leading head cap (i = 0) & tail cap (i = nCount - 1)
   const PoseMath::Vector3 headDir = NormalizeSafe({
    s.nodes[0].pos.x - s.nodes[1].pos.x,
    s.nodes[0].pos.y - s.nodes[1].pos.y,
    s.nodes[0].pos.z - s.nodes[1].pos.z
   }, {0.f, 0.f, 1.f});
   const float headRad = std::max(0.0032f, s.nodes[0].radius * 1.45f * (0.35f + 0.65f * fade));
   const int32_t headTipIdx = int32_t(out.verts.size());
   out.verts.push_back({
    (s.nodes[0].pos.x - origin.x) + headDir.x * headRad * 1.15f,
    (s.nodes[0].pos.y - origin.y) + headDir.y * headRad * 1.15f,
    (s.nodes[0].pos.z - origin.z) + headDir.z * headRad * 1.15f
   });
   out.norms.push_back(headDir);
   out.tangents.push_back({prevRight.x, prevRight.y, prevRight.z, 1.0f});
   for (int k = 0; k < kSides; ++k) {
    const int kNext = (k + 1) % kSides;
    out.tris.push_back(headTipIdx);
    out.tris.push_back(baseVert + kNext);
    out.tris.push_back(baseVert + k);
   }

   const int32_t lastRing = baseVert + int32_t(nCount - 1) * kSides;
   const PoseMath::Vector3 tailDir = NormalizeSafe({
    s.nodes[nCount - 1].pos.x - s.nodes[nCount - 2].pos.x,
    s.nodes[nCount - 1].pos.y - s.nodes[nCount - 2].pos.y,
    s.nodes[nCount - 1].pos.z - s.nodes[nCount - 2].pos.z
   }, {0.f, 0.f, -1.f});
   const float tailRad = std::max(0.0026f, s.nodes[nCount - 1].radius * 1.45f * (0.35f + 0.65f * fade));
   const int32_t tailTipIdx = int32_t(out.verts.size());
   out.verts.push_back({
    (s.nodes[nCount - 1].pos.x - origin.x) + tailDir.x * tailRad,
    (s.nodes[nCount - 1].pos.y - origin.y) + tailDir.y * tailRad,
    (s.nodes[nCount - 1].pos.z - origin.z) + tailDir.z * tailRad
   });
   out.norms.push_back(tailDir);
   out.tangents.push_back({prevRight.x, prevRight.y, prevRight.z, 1.0f});
   for (int k = 0; k < kSides; ++k) {
    const int kNext = (k + 1) % kSides;
    out.tris.push_back(tailTipIdx);
    out.tris.push_back(lastRing + k);
    out.tris.push_back(lastRing + kNext);
   }
  }

  // 2. Smooth 3D elongated ellipsoid droplets
  constexpr int kLat = 4, kLon = 6;
  for (const auto& d : droplets) {
   const float fade = std::clamp((d.lifetime - d.age) / 0.85f, 0.f, 1.f);
   if (fade <= 0.02f) continue;
   const float r = std::max(0.0032f, d.radius * 1.45f * (0.35f + 0.65f * fade));
   const float speed = std::sqrt(d.vel.x * d.vel.x + d.vel.y * d.vel.y + d.vel.z * d.vel.z);
   const PoseMath::Vector3 fwd = (speed > 0.1f && !d.grounded)
    ? NormalizeSafe(d.vel, {0.f, -1.f, 0.f})
    : PoseMath::Vector3{0.f, 1.f, 0.f};
   const PoseMath::Vector3 alt = (std::abs(fwd.y) < 0.9f) ? PoseMath::Vector3{0.f, 1.f, 0.f} : PoseMath::Vector3{1.f, 0.f, 0.f};
   const PoseMath::Vector3 right = NormalizeSafe(Cross(alt, fwd), {1.f, 0.f, 0.f});
   const PoseMath::Vector3 up = NormalizeSafe(Cross(fwd, right), {0.f, 0.f, 1.f});
   const float stretchFwd = d.grounded ? 0.45f : std::clamp(1.0f + speed * 0.45f, 1.0f, 2.2f);
   const float stretchRad = d.grounded ? 1.45f : 1.0f;

   const int32_t baseV = int32_t(out.verts.size());
   for (int lat = 0; lat <= kLat; ++lat) {
    const float phi = 3.14159265f * float(lat) / float(kLat);
    const float sp = std::sin(phi), cp = std::cos(phi);
    for (int lon = 0; lon < kLon; ++lon) {
     const float theta = kTwoPi * float(lon) / float(kLon);
     const float ct = std::cos(theta), st = std::sin(theta);
     const PoseMath::Vector3 nrm{
      fwd.x * cp + (right.x * ct + up.x * st) * sp,
      fwd.y * cp + (right.y * ct + up.y * st) * sp,
      fwd.z * cp + (right.z * ct + up.z * st) * sp
     };
     const PoseMath::Vector3 off{
      fwd.x * cp * r * stretchFwd + (right.x * ct + up.x * st) * sp * r * stretchRad,
      fwd.y * cp * r * stretchFwd + (right.y * ct + up.y * st) * sp * r * stretchRad,
      fwd.z * cp * r * stretchFwd + (right.z * ct + up.z * st) * sp * r * stretchRad
     };
     out.verts.push_back({
      (d.pos.x - origin.x) + off.x,
      (d.pos.y - origin.y) + off.y,
      (d.pos.z - origin.z) + off.z
     });
     out.norms.push_back(NormalizeSafe(nrm, {0.f, 1.f, 0.f}));
     const PoseMath::Vector3 tanVec = NormalizeSafe({-right.x * st + up.x * ct, -right.y * st + up.y * ct, -right.z * st + up.z * ct}, right);
     out.tangents.push_back({tanVec.x, tanVec.y, tanVec.z, 1.0f});
    }
   }
   for (int lat = 0; lat < kLat; ++lat) {
    for (int lon = 0; lon < kLon; ++lon) {
     const int lonNext = (lon + 1) % kLon;
     const int32_t a = baseV + lat * kLon + lon;
     const int32_t b = baseV + lat * kLon + lonNext;
     const int32_t c = baseV + (lat + 1) * kLon + lon;
     const int32_t dIdx = baseV + (lat + 1) * kLon + lonNext;
     out.tris.push_back(a); out.tris.push_back(c); out.tris.push_back(dIdx);
     out.tris.push_back(a); out.tris.push_back(dIdx); out.tris.push_back(b);
    }
   }
  }
 }

 // Build silky-smooth continuous tapered 3D fluid mesh (Catmull-Rom subdivided tubes, rounded teardrop caps,
 // surface-flattened skin/hair streaks, and wavy organic puddles) in world space for direct D3D11 custom HLSL rendering.
 void BuildSmoothFluidMesh(FluidMeshData& out, PoseMath::Vector3& outCenter, float& outRadius) const {
  out.Clear();
  outCenter = {};
  outRadius = 0.25f;
  constexpr float kPi = 3.14159265359f;
  constexpr float kTwoPi = 6.28318530718f;

  PoseMath::Vector3 bbMin{1e9f, 1e9f, 1e9f};
  PoseMath::Vector3 bbMax{-1e9f, -1e9f, -1e9f};
  auto expandBounds = [&](float x, float y, float z) {
   bbMin.x = std::min(bbMin.x, x); bbMin.y = std::min(bbMin.y, y); bbMin.z = std::min(bbMin.z, z);
   bbMax.x = std::max(bbMax.x, x); bbMax.y = std::max(bbMax.y, y); bbMax.z = std::max(bbMax.z, z);
  };

  auto pushTriOutward = [&](uint32_t i0, uint32_t i1, uint32_t i2) {
   const auto& v0 = out.verts[i0];
   const auto& v1 = out.verts[i1];
   const auto& v2 = out.verts[i2];
   const PoseMath::Vector3 e1{v1.px - v0.px, v1.py - v0.py, v1.pz - v0.pz};
   const PoseMath::Vector3 e2{v2.px - v0.px, v2.py - v0.py, v2.pz - v0.pz};
   const PoseMath::Vector3 triN = Cross(e1, e2);
   const PoseMath::Vector3 avgN{v0.nx + v1.nx + v2.nx, v0.ny + v1.ny + v2.ny, v0.nz + v1.nz + v2.nz};
   const float d = triN.x * avgN.x + triN.y * avgN.y + triN.z * avgN.z;
   out.indices.push_back(i0);
   if (d >= 0.0f) {
    out.indices.push_back(i1);
    out.indices.push_back(i2);
   } else {
    out.indices.push_back(i2);
    out.indices.push_back(i1);
   }
  };

  struct SpinePt {
   PoseMath::Vector3 pos{};
   PoseMath::Vector3 surfNorm{0.f, 1.f, 0.f};
   float radius = 0.005f;
   float thickness = 0.6f;
   float flatAmt = 0.0f; // 0 = round 3D tube, 1 = flat surface-clinging dome ribbon
  };

  // 1. Continuous Catmull-Rom smoothed tapered 3D strands (ZERO beads-on-a-stick!)
  constexpr int kSides = 10;
  size_t strandOrdinal = 0;
  for (const auto& s : strands) {
   ++strandOrdinal;
   const size_t nCount = s.nodes.size();
   if (nCount < 2) continue;
   const float fade = std::clamp((s.lifetime - s.age) / 3.5f, 0.f, 1.f);
   if (fade <= 0.01f) continue;

   const float phase = float(strandOrdinal) * 1.73f;
   std::vector<SpinePt> raw(nCount);
   for (size_t i = 0; i < nCount; ++i) {
    const auto& n = s.nodes[i];
    const float t = float(i) / float(nCount - 1);
    float stretchThin = 1.0f;
    if (i + 1 < nCount) {
     const auto& nxt = s.nodes[i + 1];
     const float d = std::sqrt((nxt.pos.x - n.pos.x) * (nxt.pos.x - n.pos.x) +
                               (nxt.pos.y - n.pos.y) * (nxt.pos.y - n.pos.y) +
                               (nxt.pos.z - n.pos.z) * (nxt.pos.z - n.pos.z));
     stretchThin = std::clamp(n.restLen / std::max(n.restLen, d), 0.42f, 1.0f);
    }
    // Organic viscous profile: full teardrop head (t=0) -> silky stretched waist -> gentle meniscus flare at orifice (t=1)
    const float organicWave = 1.0f + 0.12f * std::sin(t * 13.0f + phase);
    const float flareTail = (s.isOoze && s.age < s.tetherDuration) ? (1.0f + 0.55f * t * t * t) : 1.0f;
    const float r = std::max(0.0022f, n.radius * 1.38f * stretchThin * organicWave * flareTail * (0.65f + 0.35f * fade));
    const bool onSurf = (n.stuckBone >= 0 || n.grounded);
    raw[i].pos = n.pos;
    raw[i].surfNorm = (n.stuckBone >= 0) ? n.surfaceNormal : PoseMath::Vector3{0.f, 1.f, 0.f};
    raw[i].radius = r;
    raw[i].thickness = std::clamp(r / 0.0105f, 0.20f, 1.0f);
    raw[i].flatAmt = onSurf ? 1.0f : 0.0f;
   }

   // Catmull-Rom 2x subdivision for silky smooth curves
   auto catmull = [](float p0, float p1, float p2, float p3, float u) {
    const float u2 = u * u, u3 = u2 * u;
    return 0.5f * ((2.0f * p1) + (-p0 + p2) * u +
                   (2.0f * p0 - 5.0f * p1 + 4.0f * p2 - p3) * u2 +
                   (-p0 + 3.0f * p1 - 3.0f * p2 + p3) * u3);
   };
   std::vector<SpinePt> spine;
   spine.reserve(nCount * 2);
   for (size_t i = 0; i + 1 < nCount; ++i) {
    spine.push_back(raw[i]);
    const auto& p0 = raw[i > 0 ? i - 1 : 0];
    const auto& p1 = raw[i];
    const auto& p2 = raw[i + 1];
    const auto& p3 = raw[i + 2 < nCount ? i + 2 : nCount - 1];
    SpinePt mid{};
    mid.pos = {
     catmull(p0.pos.x, p1.pos.x, p2.pos.x, p3.pos.x, 0.5f),
     catmull(p0.pos.y, p1.pos.y, p2.pos.y, p3.pos.y, 0.5f),
     catmull(p0.pos.z, p1.pos.z, p2.pos.z, p3.pos.z, 0.5f)
    };
    mid.surfNorm = NormalizeSafe({p1.surfNorm.x + p2.surfNorm.x, p1.surfNorm.y + p2.surfNorm.y, p1.surfNorm.z + p2.surfNorm.z}, p1.surfNorm);
    mid.radius = 0.5f * (p1.radius + p2.radius);
    mid.thickness = 0.5f * (p1.thickness + p2.thickness);
    mid.flatAmt = 0.5f * (p1.flatAmt + p2.flatAmt);
    spine.push_back(mid);
   }
   spine.push_back(raw.back());

   const size_t sCount = spine.size();
   const uint32_t baseVert = uint32_t(out.verts.size());
   PoseMath::Vector3 prevRight{1.f, 0.f, 0.f};
   PoseMath::Vector3 firstTan{0.f, -1.f, 0.f}, lastTan{0.f, 1.f, 0.f};
   PoseMath::Vector3 firstRight{1.f, 0.f, 0.f}, firstUp{0.f, 0.f, 1.f};
   PoseMath::Vector3 lastRight{1.f, 0.f, 0.f}, lastUp{0.f, 0.f, 1.f};

   for (size_t i = 0; i < sCount; ++i) {
    const auto& sp = spine[i];
    PoseMath::Vector3 tan{};
    if (i == 0) {
     tan = {spine[1].pos.x - sp.pos.x, spine[1].pos.y - sp.pos.y, spine[1].pos.z - sp.pos.z};
    } else if (i + 1 == sCount) {
     tan = {sp.pos.x - spine[i - 1].pos.x, sp.pos.y - spine[i - 1].pos.y, sp.pos.z - spine[i - 1].pos.z};
    } else {
     tan = {spine[i + 1].pos.x - spine[i - 1].pos.x,
            spine[i + 1].pos.y - spine[i - 1].pos.y,
            spine[i + 1].pos.z - spine[i - 1].pos.z};
    }
    tan = NormalizeSafe(tan, {0.f, -1.f, 0.f});

    PoseMath::Vector3 up{}, right{};
    if (sp.flatAmt > 0.25f) {
     const float nd = sp.surfNorm.x * tan.x + sp.surfNorm.y * tan.y + sp.surfNorm.z * tan.z;
     up = NormalizeSafe({sp.surfNorm.x - tan.x * nd, sp.surfNorm.y - tan.y * nd, sp.surfNorm.z - tan.z * nd}, sp.surfNorm);
     right = NormalizeSafe(Cross(up, tan), {1.f, 0.f, 0.f});
     prevRight = right;
    } else {
     const float rd = prevRight.x * tan.x + prevRight.y * tan.y + prevRight.z * tan.z;
     right = {prevRight.x - tan.x * rd, prevRight.y - tan.y * rd, prevRight.z - tan.z * rd};
     const float rLen = std::sqrt(right.x * right.x + right.y * right.y + right.z * right.z);
     if (rLen < 1e-4f) {
      const PoseMath::Vector3 alt = (std::abs(tan.y) < 0.9f) ? PoseMath::Vector3{0.f, 1.f, 0.f} : PoseMath::Vector3{1.f, 0.f, 0.f};
      right = NormalizeSafe(Cross(alt, tan), {1.f, 0.f, 0.f});
     } else {
      right = {right.x / rLen, right.y / rLen, right.z / rLen};
     }
     prevRight = right;
     up = NormalizeSafe(Cross(tan, right), {0.f, 1.f, 0.f});
    }

    if (i == 0) { firstTan = tan; firstRight = right; firstUp = up; }
    if (i + 1 == sCount) { lastTan = tan; lastRight = right; lastUp = up; }

    const float rx = sp.radius * (1.0f + 0.85f * sp.flatAmt);
    const float ry = sp.radius * (1.0f - 0.62f * sp.flatAmt);
    const float surfLift = sp.flatAmt * ry * 0.45f;

    for (int k = 0; k < kSides; ++k) {
     const float ang = kTwoPi * float(k) / float(kSides);
     const float ca = std::cos(ang), sa = std::sin(ang);
     const float nrx = ca / std::max(rx, 1e-4f);
     const float nry = sa / std::max(ry, 1e-4f);
     const PoseMath::Vector3 nrm = NormalizeSafe({
      right.x * nrx + up.x * nry,
      right.y * nrx + up.y * nry,
      right.z * nrx + up.z * nry
     }, up);
     const float vx = sp.pos.x + right.x * (ca * rx) + up.x * (sa * ry + surfLift);
     const float vy = sp.pos.y + right.y * (ca * rx) + up.y * (sa * ry + surfLift);
     const float vz = sp.pos.z + right.z * (ca * rx) + up.z * (sa * ry + surfLift);
     expandBounds(vx, vy, vz);
     out.verts.push_back({vx, vy, vz, nrm.x, nrm.y, nrm.z, sp.thickness, fade});
    }
   }

   for (size_t i = 0; i + 1 < sCount; ++i) {
    const uint32_t r0 = baseVert + uint32_t(i) * kSides;
    const uint32_t r1 = baseVert + uint32_t(i + 1) * kSides;
    for (int k = 0; k < kSides; ++k) {
     const uint32_t kn = uint32_t((k + 1) % kSides);
     pushTriOutward(r0 + uint32_t(k), r1 + uint32_t(k), r0 + kn);
     pushTriOutward(r1 + uint32_t(k), r1 + kn, r0 + kn);
    }
   }

   auto buildCap = [&](uint32_t ringStart, const SpinePt& endPt, const PoseMath::Vector3& capOutDir,
                       const PoseMath::Vector3& cRight, const PoseMath::Vector3& cUp, float tipStretch) {
    const float rx = endPt.radius * (1.0f + 0.85f * endPt.flatAmt);
    const float ry = endPt.radius * (1.0f - 0.62f * endPt.flatAmt);
    const float surfLift = endPt.flatAmt * ry * 0.45f;
    const float capLen = endPt.radius * tipStretch;

    const uint32_t midRing = uint32_t(out.verts.size());
    constexpr float c45 = 0.70710678f;
    for (int k = 0; k < kSides; ++k) {
     const float ang = kTwoPi * float(k) / float(kSides);
     const float ca = std::cos(ang), sa = std::sin(ang);
     const PoseMath::Vector3 nrm = NormalizeSafe({
      (cRight.x * ca + cUp.x * sa) * c45 + capOutDir.x * c45,
      (cRight.y * ca + cUp.y * sa) * c45 + capOutDir.y * c45,
      (cRight.z * ca + cUp.z * sa) * c45 + capOutDir.z * c45
     }, capOutDir);
     const float vx = endPt.pos.x + cRight.x * (ca * rx * c45) + cUp.x * (sa * ry * c45 + surfLift) + capOutDir.x * (capLen * c45);
     const float vy = endPt.pos.y + cRight.y * (ca * rx * c45) + cUp.y * (sa * ry * c45 + surfLift) + capOutDir.y * (capLen * c45);
     const float vz = endPt.pos.z + cRight.z * (ca * rx * c45) + cUp.z * (sa * ry * c45 + surfLift) + capOutDir.z * (capLen * c45);
     expandBounds(vx, vy, vz);
     out.verts.push_back({vx, vy, vz, nrm.x, nrm.y, nrm.z, endPt.thickness, fade});
    }
    const uint32_t tipIdx = uint32_t(out.verts.size());
    const float tx = endPt.pos.x + cUp.x * surfLift + capOutDir.x * capLen;
    const float ty = endPt.pos.y + cUp.y * surfLift + capOutDir.y * capLen;
    const float tz = endPt.pos.z + cUp.z * surfLift + capOutDir.z * capLen;
    expandBounds(tx, ty, tz);
    out.verts.push_back({tx, ty, tz, capOutDir.x, capOutDir.y, capOutDir.z, endPt.thickness, fade});

    for (int k = 0; k < kSides; ++k) {
     const uint32_t kn = uint32_t((k + 1) % kSides);
     pushTriOutward(ringStart + uint32_t(k), midRing + uint32_t(k), ringStart + kn);
     pushTriOutward(midRing + uint32_t(k), midRing + kn, ringStart + kn);
     pushTriOutward(midRing + uint32_t(k), tipIdx, midRing + kn);
    }
   };

   buildCap(baseVert, spine.front(), {-firstTan.x, -firstTan.y, -firstTan.z}, firstRight, firstUp, 1.35f);
   buildCap(baseVert + uint32_t(sCount - 1) * kSides, spine.back(), lastTan, lastRight, lastUp, 1.0f);
  }

  // 2. Smooth glossy organic droplets, skin-clinging blobs, and wavy puddles
  constexpr int kLat = 7, kLon = 12;
  size_t dropOrdinal = 0;
  for (const auto& d : droplets) {
   ++dropOrdinal;
   const float fade = std::clamp((d.lifetime - d.age) / 3.5f, 0.f, 1.f);
   if (fade <= 0.01f) continue;
   const float r = std::max(0.0032f, d.radius * 1.48f * (0.65f + 0.35f * fade));
   const float speed = std::sqrt(d.vel.x * d.vel.x + d.vel.y * d.vel.y + d.vel.z * d.vel.z);
   const bool onSurf = (d.stuckBone >= 0 || d.grounded);
   const PoseMath::Vector3 fwd = (d.stuckBone >= 0)
    ? d.surfaceNormal
    : (d.grounded ? PoseMath::Vector3{0.f, 1.f, 0.f}
                  : (speed > 0.1f ? NormalizeSafe(d.vel, {0.f, -1.f, 0.f}) : PoseMath::Vector3{0.f, -1.f, 0.f}));
   const PoseMath::Vector3 alt = (std::abs(fwd.y) < 0.9f) ? PoseMath::Vector3{0.f, 1.f, 0.f} : PoseMath::Vector3{1.f, 0.f, 0.f};
   const PoseMath::Vector3 right = NormalizeSafe(Cross(alt, fwd), {1.f, 0.f, 0.f});
   const PoseMath::Vector3 up = NormalizeSafe(Cross(fwd, right), {0.f, 0.f, 1.f});

   const float stretchFwd = onSurf ? (d.grounded ? 0.36f : 0.42f) : std::clamp(1.0f + speed * 0.48f, 1.0f, 2.3f);
   const float stretchRad = onSurf ? (d.grounded ? 2.55f : 2.15f) : 0.95f;
   const float thickness = std::clamp(r / 0.0085f, 0.35f, 1.0f);
   const float phase = float(dropOrdinal) * 2.17f;
   const float surfLift = onSurf ? (r * stretchFwd * 0.35f) : 0.0f;

   const uint32_t baseV = uint32_t(out.verts.size());
   for (int lat = 0; lat <= kLat; ++lat) {
    const float phi = kPi * float(lat) / float(kLat);
    const float sp = std::sin(phi), cp = std::cos(phi);
    const float teardrop = onSurf ? 1.0f : (1.0f + 0.24f * cp);
    for (int lon = 0; lon < kLon; ++lon) {
     const float theta = kTwoPi * float(lon) / float(kLon);
     const float ct = std::cos(theta), st = std::sin(theta);
     const float waviness = onSurf ? (1.0f + 0.14f * std::sin(3.0f * theta + phase) + 0.07f * std::cos(5.0f * theta - phase)) : 1.0f;
     const float radHere = r * stretchRad * teardrop * waviness;
     const float fwdHere = r * stretchFwd;
     const PoseMath::Vector3 nrm = NormalizeSafe({
      fwd.x * (cp / std::max(fwdHere, 1e-4f)) + (right.x * ct + up.x * st) * (sp / std::max(radHere, 1e-4f)),
      fwd.y * (cp / std::max(fwdHere, 1e-4f)) + (right.y * ct + up.y * st) * (sp / std::max(radHere, 1e-4f)),
      fwd.z * (cp / std::max(fwdHere, 1e-4f)) + (right.z * ct + up.z * st) * (sp / std::max(radHere, 1e-4f))
     }, fwd);
     const float vx = d.pos.x + fwd.x * (cp * fwdHere + surfLift) + (right.x * ct + up.x * st) * (sp * radHere);
     const float vy = d.pos.y + fwd.y * (cp * fwdHere + surfLift) + (right.y * ct + up.y * st) * (sp * radHere);
     const float vz = d.pos.z + fwd.z * (cp * fwdHere + surfLift) + (right.z * ct + up.z * st) * (sp * radHere);
     expandBounds(vx, vy, vz);
     out.verts.push_back({vx, vy, vz, nrm.x, nrm.y, nrm.z, thickness, fade});
    }
   }
   for (int lat = 0; lat < kLat; ++lat) {
    for (int lon = 0; lon < kLon; ++lon) {
     const uint32_t lonNext = uint32_t((lon + 1) % kLon);
     const uint32_t a = baseV + uint32_t(lat * kLon + lon);
     const uint32_t b = baseV + uint32_t(lat * kLon) + lonNext;
     const uint32_t c = baseV + uint32_t((lat + 1) * kLon + lon);
     const uint32_t dIdx = baseV + uint32_t((lat + 1) * kLon) + lonNext;
     if (lat > 0) pushTriOutward(a, c, b);
     if (lat + 1 < kLat) pushTriOutward(c, dIdx, b);
    }
   }
  }

  if (!out.Empty()) {
   outCenter = {0.5f * (bbMin.x + bbMax.x), 0.5f * (bbMin.y + bbMax.y), 0.5f * (bbMin.z + bbMax.z)};
   const float dx = bbMax.x - bbMin.x, dy = bbMax.y - bbMin.y, dz = bbMax.z - bbMin.z;
   outRadius = std::clamp(0.5f * std::sqrt(dx * dx + dy * dy + dz * dz) + 0.5f, 0.5f, 12.0f);
  }
 }
};

} // namespace EjaculationLiquid
