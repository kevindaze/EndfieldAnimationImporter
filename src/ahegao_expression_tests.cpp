#include "ahegao_expression.h"
#include <cassert>
#include <cmath>
#include <iostream>

int main() {
 using namespace AhegaoExpression;

 // 1. Strict priority: MouthAttachment > EaiExpression > GameDefault.
 {
  const auto offNoMouth = ResolvePriority(false, false);
  assert(offNoMouth.eyes == PriorityLayer::GameDefault);
  assert(offNoMouth.mouth == PriorityLayer::GameDefault);

  const auto offWithMouth = ResolvePriority(false, true);
  assert(offWithMouth.eyes == PriorityLayer::GameDefault);
  assert(offWithMouth.mouth == PriorityLayer::MouthAttachment);

  const auto onNoMouth = ResolvePriority(true, false);
  assert(onNoMouth.eyes == PriorityLayer::EaiExpression);
  assert(onNoMouth.mouth == PriorityLayer::EaiExpression);

  const auto onWithMouth = ResolvePriority(true, true);
  assert(onWithMouth.eyes == PriorityLayer::EaiExpression);
  assert(onWithMouth.mouth == PriorityLayer::MouthAttachment);
 }

 // 2. Weight stepping: smooth fade-in, immediate mouth yield, smooth recovery, exact zero cutoff.
 {
  BlendWeights w{};
  for (int i = 0; i < 60; ++i) w = StepWeights(w, true, false, 1.f / 60.f);
  assert(w.eye > 0.99f && w.mouth > 0.99f);

  // Mouth attachment engages -> mouth yields immediately while eyes remain active.
  w = StepWeights(w, true, true, 1.f / 60.f);
  assert(w.mouth == 0.f);
  assert(w.eye > 0.99f);

  // Mouth attachment releases -> mouth smoothly blends back up.
  w = StepWeights(w, true, false, 1.f / 60.f);
  assert(w.mouth > 0.05f && w.mouth < 0.5f);
  for (int i = 0; i < 60; ++i) w = StepWeights(w, true, false, 1.f / 60.f);
  assert(w.mouth > 0.99f);

  // Disabled -> both reach exact zero.
  for (int i = 0; i < 120; ++i) w = StepWeights(w, false, false, 1.f / 60.f);
  assert(w.eye == 0.f && w.mouth == 0.f);
 }

 // 3. HeadFrame on Pelica's measured Bip001_Head local coordinates.
 const PoseMath::Vector3 pelicaEyeLf{-0.04107f, 0.02201f, 0.02665f};
 const PoseMath::Vector3 pelicaEyeRt{-0.04108f, 0.02200f, -0.02665f};
 const PoseMath::Vector3 pelicaLipMup{0.01026f, 0.08485f, 0.0f};
 const auto frame = ComputeHeadFrame(pelicaEyeLf, pelicaEyeRt, pelicaLipMup);
 assert(frame.valid);
 assert(std::abs(frame.right.z + 1.f) < 0.01f);
 assert(std::abs(frame.up.x + 1.f) < 0.01f);
 assert(std::abs(frame.forward.y - 1.f) < 0.01f);
 assert(std::abs(frame.eyeScale - 1.f) < 0.02f);

 // 4. Eye roll-up + cross-eyed direction verification.
 {
  const auto leftDelta = EyeDeltaRotation(frame, true, 1.f);
  const auto rightDelta = EyeDeltaRotation(frame, false, 1.f);
  const auto leftGaze = PoseMath::Rotate(leftDelta, frame.forward);
  const auto rightGaze = PoseMath::Rotate(rightDelta, frame.forward);
  // Both eyes roll upward (+up).
  assert(Dot(leftGaze, frame.up) > 0.15f);
  assert(Dot(rightGaze, frame.up) > 0.15f);
  // Left eye turns inward toward +right; right eye turns inward toward -right.
  assert(Dot(leftGaze, frame.right) > 0.05f);
  assert(Dot(rightGaze, frame.right) < -0.05f);
  assert(std::abs(Dot(leftGaze, frame.right) + Dot(rightGaze, frame.right)) < 0.005f);
 }

 // 5. Highlights & pupils shrink cleanly.
 {
  const auto hl = HighlightScale({1.f, 1.f, 1.f}, 1.f);
  assert(std::abs(hl.x - HighlightScaleMin) < 1e-4f);
  const auto pu = PupilScale({1.f, 1.f, 1.f}, 1.f);
  assert(std::abs(pu.x - PupilScaleMin) < 1e-4f);
 }

 // 6. Lower eyelids lift upward; inner brows move up & inward, outer brows move down.
 {
  const auto lidCenter = LowerLidOffset(frame, 7, 1.f);
  assert(Dot(lidCenter, frame.up) > 0.002f);
  assert(Dot(lidCenter, frame.forward) > 0.0005f);

  const auto leftInnerBrow = BrowOffset(frame, true, false, 1, 1.f);
  const auto leftOuterBrow = BrowOffset(frame, true, false, 5, 1.f);
  assert(Dot(leftInnerBrow, frame.up) > 0.003f);
  assert(Dot(leftInnerBrow, frame.right) > 0.001f);
  assert(Dot(leftOuterBrow, frame.up) < -0.003f);
 }

 // 7. Tongue protrudes forward and downward, and pitches downward.
 {
  const auto t1 = TongueDelta(frame, 1, 1.f, 1.f);
  const auto t2 = TongueDelta(frame, 2, 1.f, 1.f);
  assert(Dot(t1.positionOffset, frame.forward) > 0.01f);
  assert(Dot(t1.positionOffset, frame.up) < -0.005f);
  assert(Dot(t2.positionOffset, frame.forward) > Dot(t1.positionOffset, frame.forward));
  const auto t2TipDir = PoseMath::Rotate(t2.headRotationDelta, frame.forward);
  assert(Dot(t2TipDir, frame.up) < -0.4f);
 }

 // 8. Calibrated 22-bone mouth retargeting: identity at w=0, scaled delta at w=1.
 {
  const auto& rest = PerlicaRestMouth[12]; // lipMdnJoint
  const auto& open = PerlicaOpenMouth[12];
  const BoneTransform base{rest.position, rest.rotation, rest.scale};
  const auto zero = CalibratedMouthOutput(base, rest, open, 1.f, 0.f);
  assert(PoseMath::SamePosition(zero.position, base.position));
  assert(PoseMath::SameRotation(zero.rotation, base.rotation));

  const auto pelicaFull = CalibratedMouthOutput(base, rest, open, 1.f, 1.f);
  assert(PoseMath::SamePosition(pelicaFull.position, open.position));
  assert(PoseMath::SameRotation(pelicaFull.rotation, open.rotation));

  const auto wideChar = CalibratedMouthOutput(base, rest, open, 1.25f, 1.f);
  const float pelicaDrop = pelicaFull.position.x - rest.position.x;
  const float wideDrop = wideChar.position.x - rest.position.x;
  assert(std::abs(wideDrop - pelicaDrop * 1.25f) < 1e-4f);
 }

 std::cout << "PASS: ahegao_expression_tests\n";
 return 0;
}
