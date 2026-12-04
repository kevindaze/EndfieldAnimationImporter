#include "ahegao_expression.h"
#include "expression_studio_json.h"
#include <cstdlib>
#include <cmath>
#include <iostream>

#define CHECK(cond) do { if (!(cond)) { std::cerr << "FAIL at line " << __LINE__ << ": " << #cond << "\n"; return 1; } } while (0)

int main(int argc, char** argv) {
 using namespace AhegaoExpression;
 if (argc == 2) {
  std::ifstream in(argv[1]);
  const auto saved = nlohmann::json::parse(in);
  const auto defaults = EncodeStudioJson(MakeDefaultStudioState());
  for (int i = 0; i < StudioSlotCount; ++i) {
   auto expected = saved.at("slots").at(i);
   expected["modified"] = false;
   CHECK(defaults.at("slots").at(i) == expected);
  }
 }

 // 1. Strict priority: MouthAttachment > EaiExpression > GameDefault.
 {
  const auto offNoMouth = ResolvePriority(false, false);
  CHECK(offNoMouth.eyes == PriorityLayer::GameDefault);
  CHECK(offNoMouth.mouth == PriorityLayer::GameDefault);
  CHECK(offNoMouth.blush == PriorityLayer::GameDefault);

  const auto offWithMouth = ResolvePriority(false, true);
  CHECK(offWithMouth.eyes == PriorityLayer::GameDefault);
  CHECK(offWithMouth.mouth == PriorityLayer::MouthAttachment);

  const auto onNoMouth = ResolvePriority(true, false);
  CHECK(onNoMouth.eyes == PriorityLayer::EaiExpression);
  CHECK(onNoMouth.mouth == PriorityLayer::EaiExpression);

  const auto onWithMouth = ResolvePriority(true, true);
  CHECK(onWithMouth.eyes == PriorityLayer::EaiExpression);
  CHECK(onWithMouth.mouth == PriorityLayer::MouthAttachment);

  Settings blushOnly{};
  blushOnly.blushMode = 2;
  const auto blushPrio = ResolvePriority(blushOnly, true);
  CHECK(blushPrio.eyes == PriorityLayer::GameDefault);
  CHECK(blushPrio.mouth == PriorityLayer::MouthAttachment);
  CHECK(blushPrio.blush == PriorityLayer::EaiExpression);

  // Blush channel normalization keeps only {0: 臉紅, 1: 噁心, 3: 害羞}.
  CHECK(NormalizeBlushChannel(0) == 0);
  CHECK(NormalizeBlushChannel(1) == 1);
  CHECK(NormalizeBlushChannel(3) == 3);
  CHECK(NormalizeBlushChannel(2) == 0);
  CHECK(NormalizeBlushChannel(7) == 0);
  CHECK(NormalizeBlushChannel(-1) == 0);
  blushOnly.blushIndex = 3;
  blushOnly.Clamp();
  CHECK(blushOnly.blushIndex == 3);
  blushOnly.blushIndex = 2;
  blushOnly.Clamp();
  CHECK(blushOnly.blushIndex == 0);
 }

 // 2. Weight stepping: asymmetric rise/fall, immediate mouth & tongue yield, smooth recovery, exact zero cutoff.
 {
  BlendWeights w{};
  for (int i = 0; i < 90; ++i) w = StepWeights(w, true, false, 1.f / 60.f);
  CHECK(w.eye() > 0.99f && w.mouth > 0.99f && w.tongue > 0.99f);

  // Mouth attachment engages -> mouth & tongue yield immediately while eyes remain active.
  w = StepWeights(w, true, true, 1.f / 60.f);
  CHECK(w.mouth == 0.f && w.tongue == 0.f);
  CHECK(w.eye() > 0.99f);

  // Mouth attachment releases -> mouth smoothly blends back up.
  w = StepWeights(w, true, false, 1.f / 60.f);
  CHECK(w.mouth > 0.05f && w.mouth < 0.5f);
  for (int i = 0; i < 90; ++i) w = StepWeights(w, true, false, 1.f / 60.f);
  CHECK(w.mouth > 0.99f);

  // Disabled -> all channels reach exact zero.
  for (int i = 0; i < 240; ++i) w = StepWeights(w, false, false, 1.f / 30.f);
  CHECK(!w.AnyActive(0.f));
  CHECK(w.eye() == 0.f && w.mouth == 0.f && w.tongue == 0.f && w.blush == 0.f);
 }

 // 3. Multi-channel independent modes, forced tongue anti-clipping, blush levels, and Auto-Link progression.
 {
  Settings s{};
  s.gazeMode = static_cast<int>(GazeMode::Dazed);
  s.tongueMode = static_cast<int>(TriMode::On);
  s.blushMode = static_cast<int>(BlushMode::Light);
  BlendWeights w{};
  for (int i = 0; i < 90; ++i) w = StepExpression(w, s, false, false, 1.f / 60.f);
  CHECK(w.gazeDown > 0.98f && w.gazeUp == 0.f && w.gazeCross == 0.f);
  CHECK(w.tongue > 0.98f && w.mouth > 0.65f); // Forced tongue opens mouth >= 0.68 to avoid lip clipping
  CHECK(std::abs(w.blush - 0.48f) < 0.02f);

  // Mouth attachment yields forced tongue + mouth too.
  w = StepExpression(w, s, true, false, 1.f / 60.f);
  CHECK(w.mouth == 0.f && w.tongue == 0.f);
  CHECK(w.gazeDown > 0.98f && w.blush > 0.45f);

  // Auto-Link gauge builds pleasure over active interaction, bursts into climax, then decays when idle.
  Settings autoSet{};
  autoSet.autoLink = true;
  BlendWeights aw{};
  const auto normal=StepExpression(aw,autoSet,false,true,.05f);
  const auto faster=StepExpression(aw,autoSet,false,true,.05f,nullptr,2.f);
  CHECK(normal.pleasure>0 && std::abs(faster.pleasure-2.f*normal.pleasure)<.00001f);
  for (int i = 0; i < 300; ++i) aw = StepExpression(aw, autoSet, false, true, 0.05f); // 15s -> reaches climax burst
  CHECK(aw.climax > 0.99f && aw.blush > 0.9f && aw.gazeUp > 0.8f);
  // Wait out 8s burst + 4s idle + 15s decay
  for (int i = 0; i < 600; ++i) aw = StepExpression(aw, autoSet, false, false, 0.05f);
  CHECK(aw.pleasure == 0.f && aw.climax == 0.f && !aw.AnyActive(0.01f));
 }

 // 4. Breathing mouth modulation oscillates cleanly within [0, 1].
 {
  const float m0 = BreathingMouthWeight(0.f, 0.f, 1.f);
  CHECK(m0 == 0.f);
  const float mA = BreathingMouthWeight(0.48f, 0.f, 0.2f);
  const float mB = BreathingMouthWeight(0.48f, 0.f, 1.1f);
  CHECK(mA > 0.35f && mA < 0.65f && std::abs(mA - mB) > 0.02f);
  const float mFull = BreathingMouthWeight(1.0f, 1.0f, 0.3f);
  CHECK(mFull > 0.7f && mFull <= 1.0f);
 }

 // 5. HeadFrame on Pelica's measured Bip001_Head local coordinates.
 const PoseMath::Vector3 pelicaEyeLf{-0.04107f, 0.02201f, 0.02665f};
 const PoseMath::Vector3 pelicaEyeRt{-0.04108f, 0.02200f, -0.02665f};
 const PoseMath::Vector3 pelicaLipMup{0.01026f, 0.08485f, 0.0f};
 const auto frame = ComputeHeadFrame(pelicaEyeLf, pelicaEyeRt, pelicaLipMup);
 CHECK(frame.valid);
 CHECK(std::abs(frame.right.z + 1.f) < 0.01f);
 CHECK(std::abs(frame.up.x + 1.f) < 0.01f);
 CHECK(std::abs(frame.forward.y - 1.f) < 0.01f);
 CHECK(std::abs(frame.eyeScale - 1.f) < 0.02f);

 // 6. Eye gaze modes (RollUp, CrossEye, Dazed down, Tremor).
 {
  const auto leftDelta = EyeDeltaRotation(frame, true, 1.f);
  const auto rightDelta = EyeDeltaRotation(frame, false, 1.f);
  const auto leftGaze = PoseMath::Rotate(leftDelta, frame.forward);
  const auto rightGaze = PoseMath::Rotate(rightDelta, frame.forward);
  // Both eyes roll upward (+up) to ~60% sweet spot (~6.9 deg -> sin ~ 0.120) and cross inward cleanly.
  CHECK(Dot(leftGaze, frame.up) > 0.105f && Dot(leftGaze, frame.up) < 0.135f);
  CHECK(Dot(rightGaze, frame.up) > 0.105f && Dot(rightGaze, frame.up) < 0.135f);
  CHECK(Dot(leftGaze, frame.right) > 0.05f);
  CHECK(Dot(rightGaze, frame.right) < -0.05f);
  CHECK(std::abs(Dot(leftGaze, frame.right) + Dot(rightGaze, frame.right)) < 0.005f);

  // Dazed mode tilts gaze downward (-up) with zero inward cross.
  const auto dazedDelta = EyeGazeDeltaRotation(frame, true, 0.f, 0.f, 1.f, 0.f, 0.f);
  const auto dazedGaze = PoseMath::Rotate(dazedDelta, frame.forward);
  CHECK(Dot(dazedGaze, frame.up) < -0.08f);
  CHECK(std::abs(Dot(dazedGaze, frame.right)) < 0.005f);

  // Tremor produces high-frequency micro-oscillation across time.
  const auto tremA = PoseMath::Rotate(EyeGazeDeltaRotation(frame, true, 0.f, 0.f, 0.f, 1.f, 0.10f), frame.forward);
  const auto tremB = PoseMath::Rotate(EyeGazeDeltaRotation(frame, true, 0.f, 0.f, 0.f, 1.f, 0.16f), frame.forward);
  CHECK(Length(Subtract(tremA, tremB)) > 0.002f);
 }

 // 7. Highlights & pupils shrink cleanly.
 {
  const auto hl = HighlightScale({1.f, 1.f, 1.f}, 1.f);
  CHECK(std::abs(hl.x - HighlightScaleMin) < 1e-4f);
  const auto pu = PupilScale({1.f, 1.f, 1.f}, 1.f);
  CHECK(std::abs(pu.x - PupilScaleMin) < 1e-4f);
 }

 // 8. Lower eyelids lift upward; inner brows move up & inward, outer brows move down.
 {
  const auto lidCenter = LowerLidOffset(frame, 7, 1.f);
  CHECK(Dot(lidCenter, frame.up) > 0.002f);
  CHECK(Dot(lidCenter, frame.forward) > 0.0005f);

  const auto leftInnerBrow = BrowOffset(frame, true, false, 1, 1.f);
  const auto leftOuterBrow = BrowOffset(frame, true, false, 5, 1.f);
  CHECK(Dot(leftInnerBrow, frame.up) > 0.003f);
  CHECK(Dot(leftInnerBrow, frame.right) > 0.001f);
  CHECK(Dot(leftOuterBrow, frame.up) < -0.003f);
 }

 // 9. Oral-cavity tongue follows open mouth (-3.8 mm down, -1.0 mm back), and subtly glides to inner lower lip (+3.6 mm net forward, zero rotation) when Tongue is enabled.
 {
  const auto innerOnly = InnerLipTongueOffset(frame, 1.f, 1.f, 0.f, 0.f);
  CHECK(std::abs(Dot(innerOnly, frame.up) - (-0.0038f)) < 1e-4f);
  CHECK(std::abs(Dot(innerOnly, frame.forward) - (-0.0010f)) < 1e-4f);

  const auto innerLip = InnerLipTongueOffset(frame, 1.f, 1.f, 1.f, 0.f);
  CHECK(Dot(innerLip, frame.forward) > 0.0030f && Dot(innerLip, frame.forward) < 0.0045f);
  CHECK(Dot(innerLip, frame.up) < -0.0050f && Dot(innerLip, frame.up) > -0.0060f);

  // When mouth is closed (mouthWeight = 0), forward protrusion is gated off to prevent lip clipping.
  const auto closedGuard = InnerLipTongueOffset(frame, 1.f, 0.f, 1.f, 0.f);
  CHECK(Dot(closedGuard, frame.forward) <= 0.f);

  const auto legacyDelta = TongueDelta(frame, 1, 1.f, 1.f, 0.f);
  CHECK(Dot(legacyDelta.positionOffset, frame.forward) > 0.0025f && Dot(legacyDelta.positionOffset, frame.forward) < 0.0045f);
  CHECK(PoseMath::SameRotation(legacyDelta.headRotationDelta, PoseMath::Quaternion{}));
 }

 // 10. Dynamic spatial bell-curve mouth displacement across 4-segment (Pelica) and 8-segment (Sweetpie) lip rigs.
 {
  CHECK(ClassifySpatialMouthBone("lipL1Joint") == SpatialMouthRole::Corner);
  CHECK(ClassifySpatialMouthBone("lipLdn5Joint") == SpatialMouthRole::LowerLip);
  CHECK(ClassifySpatialMouthBone("lipLup8Joint") == SpatialMouthRole::UpperLip);
  CHECK(ClassifySpatialMouthBone("faceMdToothDnJoint") == SpatialMouthRole::LowerTeeth);
  CHECK(ClassifySpatialMouthBone("faceLfToothDnJoint") == SpatialMouthRole::LowerTeeth);
  CHECK(ClassifySpatialMouthBone("faceMdJawDnJoint") == SpatialMouthRole::Chin);
  CHECK(ClassifySpatialMouthBone("jawJoint") == SpatialMouthRole::JawHinge);
  CHECK(ClassifySpatialMouthBone("lineJoint") == SpatialMouthRole::None);
  CHECK(ClassifySpatialMouthBone("line_toothJoint") == SpatialMouthRole::None);
  CHECK(ClassifySpatialMouthBone("clip_base_L_a_01_jnt") == SpatialMouthRole::None);
  CHECK(IsTongueBoneName("TongueMd01Joint") && IsTongueBoneName("TongueMd04Joint") && IsTongueBoneName("TongueMd05Joint"));

  // Co-located corner bones (u = 1.0) on Pelica/Sweetpie receive identical offsets so corners never split.
  const auto upCorner = SpatialMouthOffset(frame, SpatialMouthRole::UpperLip, -1.0f, 1.f, 1.f);
  const auto dnCorner = SpatialMouthOffset(frame, SpatialMouthRole::LowerLip, -1.0f, 1.f, 1.f);
  const auto singleCorner = SpatialMouthOffset(frame, SpatialMouthRole::Corner, -1.0f, 1.f, 1.f);
  CHECK(PoseMath::SamePosition(upCorner, dnCorner));
  CHECK(PoseMath::SamePosition(upCorner, singleCorner));

  // Sweetpie's 8-segment lower lip ratios from corner (-1.0) to center (0.0) form a strictly monotonic smooth arch.
  const float ratios[]{-1.0f, -0.98f, -0.91f, -0.81f, -0.63f, -0.46f, -0.28f, -0.15f, 0.0f};
  float prevUp = 1.f;
  for (float r : ratios) {
   const float curUp = Dot(SpatialMouthOffset(frame, SpatialMouthRole::LowerLip, r, 1.f, 1.f), frame.up);
   CHECK(curUp <= prevUp + 1e-6f);
   prevUp = curUp;
  }
  // Center lower lip drops -7.2 mm; center upper lip lifts +1.2 mm; lower teeth drop -5.6 mm; chin drops -3.2 mm.
  CHECK(std::abs(prevUp - (-0.0072f)) < 1e-4f);
  const float centerUpLift = Dot(SpatialMouthOffset(frame, SpatialMouthRole::UpperLip, 0.f, 1.f, 1.f), frame.up);
  CHECK(std::abs(centerUpLift - 0.0012f) < 1e-4f);
  const float lowerTeethDrop = Dot(SpatialMouthOffset(frame, SpatialMouthRole::LowerTeeth, 0.f, 1.f, 1.f), frame.up);
  CHECK(std::abs(lowerTeethDrop - (-0.0056f)) < 1e-4f);
  const float chinDrop = Dot(SpatialMouthOffset(frame, SpatialMouthRole::Chin, 0.f, 1.f, 1.f), frame.up);
  CHECK(std::abs(chinDrop - (-0.0032f)) < 1e-4f);
 }

 // 11. Mifu (face_Head), Antal (jawDn_01_jnt), and Dapan (90-deg rotated head_mid_jnt) coordinate frame invariance.
 {
  const auto mifuFrame = ComputeHeadFrame({-0.046f, 0.012f, 0.021f}, {-0.046f, 0.012f, -0.021f}, {0.014f, 0.078f, 0.0f}, {-0.193f, 0.f, 0.f});
  CHECK(mifuFrame.valid);
  CHECK(std::abs(mifuFrame.right.z + 1.f) < 0.01f);
  CHECK(std::abs(mifuFrame.up.x + 1.f) < 0.01f);
  CHECK(std::abs(mifuFrame.forward.y - 1.f) < 0.01f);

  const auto antalFrame = ComputeHeadFrame({-0.058f, 0.077f, 0.014f}, {-0.058f, 0.077f, -0.014f}, {-0.017f, 0.023f, 0.0f}, {-0.193f, 0.f, 0.f});
  CHECK(antalFrame.valid);
  CHECK(std::abs(antalFrame.right.z + 1.f) < 0.01f);
  CHECK(std::abs(antalFrame.up.x + 1.f) < 0.01f);
  CHECK(std::abs(antalFrame.forward.y - 1.f) < 0.01f);

  // Dapan's head_mid_jnt has ~90 deg rotation relative to Bip001_Head; verify ToParentSpace preserves upward gaze in head space.
  PoseMath::Quaternion parentToHead{-0.49665f, 0.5033276f, 0.49664852f, 0.5033292f};
  PoseMath::Normalize(parentToHead);
  const auto parentFromHead = PoseMath::Inverse(parentToHead);
  const auto headDelta = EyeGazeDeltaRotation(mifuFrame, true, 1.f, 1.f, 0.f, 0.f, 0.f);
  const auto parentDelta = ToParentSpace(parentFromHead, headDelta);
  const auto fwdInParent = ToParentSpace(parentFromHead, mifuFrame.forward);
  const auto rotatedInParent = PoseMath::Rotate(parentDelta, fwdInParent);
  const auto rotatedBackToHead = PoseMath::Rotate(parentToHead, rotatedInParent);
  CHECK(Dot(rotatedBackToHead, mifuFrame.up) > 0.105f && Dot(rotatedBackToHead, mifuFrame.up) < 0.135f);
  CHECK(Dot(rotatedBackToHead, mifuFrame.right) > 0.05f);

  // Per-character eye-socket calibration: Pelica keeps full 6.9 deg (~60%) roll-up, while Mifu's narrow phoenix slit + long eyeball lever arm
  // automatically caps roll-up (~3.1 deg) and scales upper-lid close (~0.58x) so her iris center stays strictly below her upper eyelid margin.
  auto pelicaCal = frame;
  CalibrateEyeSocketFrame(
   pelicaCal,
   pelicaEyeLf,
   {-0.04107f, 0.07256f, 0.02665f}, true,
   {-0.05551f, 0.07256f, 0.02665f}, {-0.02434f, 0.07256f, 0.02665f}, true);
  CHECK(std::abs(pelicaCal.maxRollUpDeg - EyeRollUpDegrees) < 0.05f);
  CHECK(std::abs(pelicaCal.lidCloseScale - 1.0f) < 0.02f);

  auto mifuCal = mifuFrame;
  const PoseMath::Vector3 mifuEye{-0.0460f, 0.0120f, 0.0210f};
  const PoseMath::Vector3 mifuIris{-0.0460f, 0.0826f, 0.0210f};     // 70.6 mm eyeball-to-iris lever arm
  const PoseMath::Vector3 mifuLidUp03{-0.05279f, 0.0826f, 0.0210f}; // +6.79 mm rest clearance above iris center
  const PoseMath::Vector3 mifuLidDn07{-0.03218f, 0.0826f, 0.0210f}; // 20.61 mm narrow vertical slit
  CalibrateEyeSocketFrame(mifuCal, mifuEye, mifuIris, true, mifuLidUp03, mifuLidDn07, true);
  CHECK(mifuCal.maxRollUpDeg > 2.8f && mifuCal.maxRollUpDeg < 3.5f);
  CHECK(mifuCal.lidCloseScale > 0.52f && mifuCal.lidCloseScale < 0.65f);
  const auto mifuRollDelta = EyeDeltaRotation(mifuCal, true, 1.f);
  const auto mifuRolledIris = Add(mifuEye, PoseMath::Rotate(mifuRollDelta, Subtract(mifuIris, mifuEye)));
  const float mifuEffLid = 0.25f * EffectiveUpperLidScale(mifuCal, 1.f);
  const auto mifuLoweredUpLid = Add(mifuLidUp03, UpperLidOffset(mifuCal, 3, false, mifuEffLid));
  // Lowered upper eyelid remains > 2.2 mm above Mifu's rolled-up iris center -> pupil & lower iris stay clearly visible!
  CHECK(Dot(Subtract(mifuLoweredUpLid, mifuRolledIris), mifuCal.up) > 0.0022f);
 }

 // 12. 3-group × 3-stage Climax Presets (static preview + progressive Auto-Link + channel/50% cap + sculpted mouth corner convergence).
 {
  // Corner convergence invariant across all 9 sculpted mouths (3 presets × 3 stages): UpperLip, LowerLip, and Corner never split.
  for (int preset = 1; preset <= 3; ++preset) {
   for (int stage = 1; stage <= 3; ++stage) {
    const auto spec = GetPresetStageSpec(preset, stage);
    for (float sign : {-1.f, 1.f}) {
     const auto upC = SculptedSpatialMouthOffset(frame, SpatialMouthRole::UpperLip, sign, 1.f, spec.mouth, 1.f);
     const auto dnC = SculptedSpatialMouthOffset(frame, SpatialMouthRole::LowerLip, sign, 1.f, spec.mouth, 1.f);
     const auto coC = SculptedSpatialMouthOffset(frame, SpatialMouthRole::Corner, sign, 1.f, spec.mouth, 1.f);
     CHECK(PoseMath::SamePosition(upC, dnC));
     CHECK(PoseMath::SamePosition(upC, coC));
    }
   }
  }

  // Preset 1 (羞憤忍耐): channel 1 (噁心), blush strictly <= 0.50 even with blushMode=2, furrowed brows, clenched-teeth stage 3.
  {
   Settings p1{};
   p1.climaxPreset = static_cast<int>(ClimaxPreset::Reluctant);
   p1.blushMode = static_cast<int>(BlushMode::Deep);
   p1.presetStage = 3;
   CHECK(EffectiveBlushChannel(p1) == 1);
   CHECK(std::abs(MaxBlushWeight(p1) - 0.50f) < 1e-5f);
   CHECK(p1.AnyEnabled());
   BlendWeights w1{};
   for (int i = 0; i < 90; ++i) w1 = StepExpression(w1, p1, false, false, 1.f / 60.f);
   CHECK(w1.blush <= 0.5001f && w1.blush > 0.48f);
   CHECK(w1.browFurrow > 0.98f && w1.lowerLid > 0.90f);
   CHECK(w1.presetMouthGate > 0.98f);
   CHECK(w1.sculptedMouth.cornerWideMm > 1.2f && w1.sculptedMouth.teethUpMm >= -0.8f);
   CHECK(w1.tongue == 0.f);
   // Furrowed inner brow (#1) pulls DOWN (< 0 on frame.up) and INWARD (> 0 on frame.right for left brow).
   const auto furrowBrow = CombinedBrowOffset(frame, true, false, 1, w1.brows, w1.browFurrow);
   CHECK(Dot(furrowBrow, frame.up) < -0.003f);
   CHECK(Dot(furrowBrow, frame.right) > 0.0015f);

   // Stage 2 static preview: small round 'o' gasp narrows corners inward.
   p1.presetStage = 2;
   for (int i = 0; i < 90; ++i) w1 = StepExpression(w1, p1, false, false, 1.f / 60.f);
   CHECK(w1.sculptedMouth.cornerWideMm < -2.0f && w1.blush <= 0.5001f);
  }

  // Preset 2 (嬌羞愉悅): channel 0 (臉紅), Stage 1 closed smile -> Stage 2 open fang -> Stage 3 flustered shy grin.
  {
   Settings p2{};
   p2.climaxPreset = static_cast<int>(ClimaxPreset::Playful);
   CHECK(EffectiveBlushChannel(p2) == 0);
   p2.presetStage = 1;
   BlendWeights w2{};
   for (int i = 0; i < 90; ++i) w2 = StepExpression(w2, p2, false, false, 1.f / 60.f);
   CHECK(w2.sculptedMouth.cornerUpMm > 1.8f && std::abs(w2.sculptedMouth.teethUpMm) < 0.5f);
   p2.presetStage = 2;
   for (int i = 0; i < 90; ++i) w2 = StepExpression(w2, p2, false, false, 1.f / 60.f);
   CHECK(std::abs(w2.sculptedMouth.lowerCenterUpMm - GetPresetStageSpec(2, 2).mouth.lowerCenterUpMm) < .05f && w2.sculptedMouth.cornerUpMm > 1.0f);
   p2.presetStage = 3;
   for (int i = 0; i < 90; ++i) w2 = StepExpression(w2, p2, false, false, 1.f / 60.f);
   CHECK(w2.brows > 0.90f && w2.blush > 0.98f);
  }

  // Preset 3 (迷離沉淪): channel 3 (害羞), progressive Auto-Link: 迷離 (Stage 1) -> 窄圓 O 口 (Stage 2) -> 翻白眼＋吐舌 (Stage 3).
  {
   Settings p3{};
   p3.climaxPreset = static_cast<int>(ClimaxPreset::DazedEcstasy);
   p3.autoLink = true;
   CHECK(EffectiveBlushChannel(p3) == 3);
   BlendWeights w3{};
   // Idle before interaction -> completely inactive.
   w3 = StepExpression(w3, p3, false, false, 1.f / 60.f);
   CHECK(!w3.AnyActive(0.001f) && ActiveAutoStage(p3, w3) == 0);

   // Advance ~3.5s (pleasure ~ 0.28 -> Stage 1): 迷離 downward gaze + D-shape open pant.
   for (int i = 0; i < 70; ++i) w3 = StepExpression(w3, p3, false, true, 0.05f);
   CHECK(ActiveAutoStage(p3, w3) == 1);
   CHECK(w3.gazeDown > 0.55f && w3.gazeUp == 0.f);
   CHECK(w3.sculptedMouth.lowerCenterUpMm < -6.0f && w3.sculptedMouth.cornerWideMm > 0.f);

   // Advance another ~5.5s (pleasure ~ 0.72 -> Stage 2): pleading brows + narrow upright 'O' moan.
   for (int i = 0; i < 110; ++i) w3 = StepExpression(w3, p3, false, true, 0.05f);
   CHECK(ActiveAutoStage(p3, w3) == 2);
   CHECK(w3.brows > 0.85f);
   CHECK(w3.native.mouthO > 0.60f && w3.sculptedMouth.archNarrow > 0.15f);
   const auto oRightCorner = SculptedSpatialMouthOffset(frame, SpatialMouthRole::Corner, 1.f, 1.f, w3.sculptedMouth, w3.presetMouthGate);
   CHECK(Dot(oRightCorner, frame.right) < -0.0020f);

   // Advance into Climax burst (pleasure = 1.0, climax = 1.0 -> Stage 3): 翻白眼 + V-tapered climax mouth + inner-lip tongue.
   for (int i = 0; i < 90; ++i) w3 = StepExpression(w3, p3, false, true, 0.05f);
   CHECK(ActiveAutoStage(p3, w3) == 3 && w3.climax > 0.99f);
   CHECK(w3.gazeUp > 0.90f && w3.gazeDown < 0.02f);
   CHECK(w3.tongue > 0.95f && w3.blush > 0.98f);
   CHECK(w3.native.mouthI > 0.95f && w3.sculptedMouth.lowerCenterUpMm < -2.0f);

   // Mouth Attachment yields presetMouthGate, native vowels & tongue immediately while preserving RollUp eyes, half-lids & Shy blush.
   w3 = StepExpression(w3, p3, true, true, 1.f / 60.f);
   CHECK(w3.presetMouthGate == 0.f && w3.tongue == 0.f && w3.native.MouthSum() == 0.f);
   CHECK(w3.gazeUp > 0.90f && w3.native.eyeClose > 0.22f && w3.blush > 0.95f);
  }
 }

 // 13. Native SkeletalMorphCore (SMC) vowel normalization, Maya Euler rotation deltas, and 9-image native+micro recipes.
 {
  // Vowel normalization preserves sum <= 1 and normalizes sum > 1 proportionally.
  const auto vSub = NormalizeSmcVowels({0.4f, 0.f, 0.f, 0.2f, 0.f});
  CHECK(std::abs(vSub.mouthA - 0.4f) < 1e-5f && std::abs(vSub.mouthE - 0.2f) < 1e-5f);
  const auto vOver = NormalizeSmcVowels({0.8f, 0.f, 0.f, 0.4f, 0.4f});
  CHECK(std::abs(vOver.MouthSum() - 1.0f) < 1e-5f);
  CHECK(std::abs(vOver.mouthA - 0.5f) < 1e-5f && std::abs(vOver.mouthE - 0.25f) < 1e-5f);

  // Maya Euler roundtrip & branch-preserving delta rotation.
  const PoseMath::Vector3 eulerRef{14.5f, -22.0f, 38.0f};
  const auto qRef = FromMayaEulerDegrees(eulerRef);
  const auto eulerBack = ToMayaEulerDegrees(qRef);
  CHECK(std::abs(eulerBack.x - eulerRef.x) < 0.02f);
  CHECK(std::abs(eulerBack.y - eulerRef.y) < 0.02f);
  CHECK(std::abs(eulerBack.z - eulerRef.z) < 0.02f);

  const PoseMath::Vector3 deltaDeg{-6.0f, 3.5f, -8.0f};
  const auto corr = MayaRotationDelta(eulerRef, true, qRef, deltaDeg);
  auto composed = PoseMath::Multiply(corr, qRef);
  PoseMath::Normalize(composed);
  const auto expectedQ = FromMayaEulerDegrees(Add(eulerRef, deltaDeg));
  CHECK(PoseMath::SameRotation(composed, expectedQ));

  // Bounded scale clamping.
  const auto sc = AddBoundedScale({1.f, 1.f, 1.f}, {-2.0f, 0.25f, 9.0f});
  CHECK(std::abs(sc.x - 0.01f) < 1e-5f && std::abs(sc.y - 1.25f) < 1e-5f && std::abs(sc.z - 4.0f) < 1e-5f);

  // SMC bone category classification ensures Eyeball & Mouth separation.
  CHECK(ClassifySmcBoneCategory("eyeLfJoint") == SmcBoneCategory::Eyeball);
  CHECK(ClassifySmcBoneCategory("eyeLf03Joint") == SmcBoneCategory::EyeLid);
  CHECK(ClassifySmcBoneCategory("eyeLf03IrisSdJoint") == SmcBoneCategory::EyeLid);
  CHECK(ClassifySmcBoneCategory("browLf01Joint") == SmcBoneCategory::Brow);
  CHECK(ClassifySmcBoneCategory("lipMdnJoint") == SmcBoneCategory::Mouth);
  CHECK(ClassifySmcBoneCategory("lineJoint") == SmcBoneCategory::Mouth);
  CHECK(ClassifySmcBoneCategory("TongueMd01Joint") == SmcBoneCategory::Mouth);

  // Verify native SMC + microMouth signatures across all 9 reference stages.
  const auto r11 = GetPresetStageSpec(1, 1); // Img 1: angry brows + downturned micro-sculpted lips
  const auto r12 = GetPresetStageSpec(1, 2); // Img 2: compact 'o' micro-sculpted gasp
  const auto r13 = GetPresetStageSpec(1, 3); // Img 3: I clenched teeth + downturned grit
  CHECK(r11.native.MouthSum() == 0.f && r11.native.browAngry == 0.86f && r11.microMouth.upperCenterUpMm == -0.4f && r11.microMouth.cornerUpMm == -1.4f);
  CHECK(r12.native.MouthSum() == 0.f && r12.microMouth.lowerCenterUpMm == -4.3f && r12.microMouth.cornerWideMm == -5.1f && r12.microMouth.teethUpMm == -5.3f && r12.microMouth.lowerCenterFwdMm == -1.0f);
  CHECK(r13.native.mouthI > 0.90f && r13.native.eyeAttack > 0.85f && r13.microMouth.cornerUpMm < -1.2f && r13.blush <= 0.50f);

  const auto r21 = GetPresetStageSpec(2, 1); // Img 4: 半目 + closed smug cat-smile
  const auto r22 = GetPresetStageSpec(2, 2); // Img 5: cheerful wide A+E open fang
  const auto r23 = GetPresetStageSpec(2, 3); // Img 6: 八字困擾眉 + shy I-grin
  CHECK(r21.native.eyeClose > 0.30f && r21.native.MouthSum() < 0.10f && r21.microMouth.cornerUpMm > 2.2f);
  CHECK(r22.native.mouthA == 0.59f && r22.native.mouthE == 0.15f && r22.microMouth.teethUpMm == -.9f && r22.microMouth.cornerUpMm > 1.5f);
  CHECK(r23.native.browSad > 0.95f && r23.native.mouthI > 0.85f && r23.microMouth.cornerUpMm > 1.0f);

  const auto r31 = GetPresetStageSpec(3, 1); // Img 7: 半目 + 迷離 + D-shaped A+E pant
  const auto r32 = GetPresetStageSpec(3, 2); // Img 8: 八字眉 + 半目 + tall narrow O+U moan
  const auto r33 = GetPresetStageSpec(3, 3); // Img 9: 半目 + 翻白眼 + V-tapered A climax + tongue
  CHECK(r31.native.eyeClose > 0.30f && r31.gazeDown > 0.65f && r31.native.mouthE == 0.96f);
  CHECK(r32.native.browSad > 0.90f && r32.native.mouthO == 0.64f && r32.microMouth.cornerWideMm == -1.6f);
  CHECK(r33.native.eyeClose > 0.22f && r33.gazeUp > 0.90f && r33.native.mouthI == 1.16f && r33.microMouth.lowerMidPinchMm == 0.f && r33.tongue > 0.95f);

  // Fallback helpers: upper eyelid half-close drops downward & forward; lineJoint retracts backward; SMC tongue glides forward.
  const auto ulCenter = UpperLidOffset(frame, 3, false, 0.38f);
  const auto ulShadow = UpperLidOffset(frame, 3, true, 0.38f);
  CHECK(Dot(ulCenter, frame.up) < -0.0015f && Dot(ulCenter, frame.forward) > 0.0003f);
  CHECK(Dot(ulShadow, frame.up) < -0.0005f && Dot(ulShadow, frame.forward) > 0.0003f);

  const auto lineRetract = MouthLineRetractOffset(frame, 1.f, 0.8f);
  CHECK(Dot(lineRetract, frame.forward) < -0.0025f);

  const auto smcTongue = SmcGlideTongueOffset(frame, 1.f, 0.9f, 1.f, 0.f);
  CHECK(Dot(smcTongue, frame.forward) > 0.0035f && Dot(smcTongue, frame.up) < -0.0008f);
 }

 // 14. Expression Studio: 9 slots, vowel+micro fallback synthesis, instant live preview, character overrides, and JSON round-trip.
 {
  auto studio = MakeDefaultStudioState();
  CHECK(studio.slots.size() == StudioSlotCount);
  // Untouched slots 0..8 match stock GetPresetStageSpec identically.
  const auto stock8 = GetPresetStageSpec(3, 3);
  const auto built8 = BuildSpecFromStudioSlot(studio.slots[8], 8);
  CHECK(std::abs(built8.gazeUp - stock8.gazeUp) < 1e-5f && std::abs(built8.mouth.lowerCenterUpMm - stock8.mouth.lowerCenterUpMm) < 1e-5f);

  // Editing blank-canvas slot 12 marks modified=true, synthesizes fallback mouth from Vowels + microMouth, and previews rapidly (< 0.25s).
  studio.activeSlot = 0;
  studio.slots[0] = StudioSlot{};
  studio.previewEnabled = true;
  WriteStudioSlotField(studio.slots[0], StudioField::GazeUp, 1.15f);
  WriteStudioSlotField(studio.slots[0], StudioField::GazeCross, -0.25f); // Outward divergence supported!
  WriteStudioSlotField(studio.slots[0], StudioField::VowelO, 0.85f);
  WriteStudioSlotField(studio.slots[0], StudioField::CornerWideMm, -1.8f);
  WriteStudioSlotField(studio.slots[0], StudioField::TongueWeight, 0.90f);
  WriteStudioSlotField(studio.slots[0], StudioField::TongueFwdMm, 1.5f);
  WriteStudioSlotField(studio.slots[0], StudioField::BlushWeight, 0.80f);
  WriteStudioSlotField(studio.slots[0], StudioField::BlushCap, 0.60f);
  studio.slots[0].blushChannel = 3;
  CHECK(studio.slots[0].modified);

  Settings idleSettings{};
  BlendWeights sw{};
  for (int i = 0; i < 15; ++i) sw = StepExpression(sw, idleSettings, false, false, 1.f / 60.f, &studio);
  CHECK(sw.gazeUp > 1.10f && sw.gazeCross < -0.22f);
  CHECK(sw.native.mouthO > 0.80f && sw.sculptedMouth.lowerCenterUpMm < -5.0f && sw.sculptedMouth.cornerWideMm < -2.5f);
  CHECK(sw.tongue > 0.85f && sw.tongueFwdMm > 1.4f);
  CHECK(sw.blush <= 0.6001f && sw.blush > 0.58f);
  CHECK(EffectiveBlushChannel(idleSettings, &studio) == 3);

  // Mouth Attachment still strictly overrides mouth/tongue even during Studio Preview!
  sw = StepExpression(sw, idleSettings, true, false, 1.f / 60.f, &studio);
  CHECK(sw.presetMouthGate == 0.f && sw.tongue == 0.f && sw.tongueFwdMm == 0.f && sw.native.MouthSum() == 0.f);
  CHECK(sw.gazeUp > 1.10f);

  for (float sign : {-1.f, 1.f}) {
   auto extremes = MakeDefaultStudioState();
   auto& slot = extremes.slots[0];
   slot = StudioSlot{};
   WriteStudioSlotField(slot, StudioField::LowerCenterUpMm, sign * 24.f);
   WriteStudioSlotField(slot, StudioField::JawDeg, sign * 16.f);
   WriteStudioSlotField(slot, StudioField::ArchNarrow, sign * 2.f);
   StudioState loaded{};
   CHECK(DecodeStudioJson(EncodeStudioJson(extremes), loaded));
   const auto spec = BuildSpecFromStudioSlot(loaded.slots[0], 0);
   CHECK(spec.mouth.lowerCenterUpMm == sign * 24.f);
   CHECK(spec.mouth.jawDeg == sign * 16.f);
   CHECK(spec.mouth.archNarrow == sign * 2.f);
  }

  // Character override + JSON round-trip verification.
  studio.globalMaxRollUpDeg = 7.4f;
  studio.characterOverrides.push_back({"chr_0031_mifu", "弭弗", true, 3.4f, 0.82f, 0.55f, 0.95f});
  const auto encoded = EncodeStudioJson(studio, "3.11.0");
  StudioState decoded{};
  CHECK(DecodeStudioJson(encoded, decoded));
  CHECK(std::abs(decoded.globalMaxRollUpDeg - 7.4f) < 1e-3f);
  CHECK(decoded.slots[0].modified && std::abs(decoded.slots[0].gazeCross - (-0.25f)) < 1e-3f);
  CHECK(decoded.slots[0].blushChannel == 3 && std::abs(decoded.slots[0].blushCap - 0.60f) < 1e-3f);
  const auto* mifuOv = decoded.FindRoleOverride("chr_0031_mifu");
  CHECK(mifuOv != nullptr && mifuOv->enabled && std::abs(mifuOv->maxRollUpDeg - 3.4f) < 1e-3f && std::abs(mifuOv->lidCloseScale - 0.55f) < 1e-3f);
 }

 std::cout << "PASS: ahegao_expression_tests\n";
 return 0;
}
