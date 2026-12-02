#pragma once
#include "pose_math.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <string>
#include <string_view>
#include <vector>

namespace AhegaoExpression {

enum class PriorityLayer {
 GameDefault,
 EaiExpression,
 MouthAttachment
};

struct ChannelPriority {
 PriorityLayer eyes = PriorityLayer::GameDefault;
 PriorityLayer mouth = PriorityLayer::GameDefault;
 PriorityLayer blush = PriorityLayer::GameDefault;
};

// Gaze modes modeled after efmi-touch-physics-liquid FaceAddon (minus Heart Iris).
enum class GazeMode : int {
 Normal = 0,
 RollUp = 1,
 CrossEye = 2,
 Ahegao = 3,
 Dazed = 4
};

// 3-state mode for auxiliary channels: Off / Auto / Always On.
enum class TriMode : int {
 Off = 0,
 Auto = 1,
 On = 2
};

enum class MouthMode : int {
 Off = 0,
 Breathing = 1,
 Climax = 2
};

enum class BlushMode : int {
 Off = 0,
 Light = 1,
 Deep = 2
};

enum class ClimaxPreset : int {
 None = 0,
 Reluctant = 1,    // 1~3: 羞憤忍耐 (噁心 channel 1, blush <= 50%, furrowed brows -> round gasp -> clenched teeth)
 Playful = 2,      // 4~6: 嬌羞愉悅 (臉紅 channel 0, smug smile -> open fang pant -> shy clenched grin)
 DazedEcstasy = 3  // 7~9: 迷離沉淪 (害羞 channel 3, 迷離 -> 翻白眼, D-pant -> narrow O moan -> V-climax + tongue)
};

inline constexpr int NormalizeBlushChannel(int index) {
 return (index == 1 || index == 3) ? index : 0;
}

struct Settings {
 int gazeMode = 0;       // 0=Normal, 1=RollUp, 2=CrossEye, 3=Ahegao, 4=Dazed
 bool pupilShrink = false;
 int tremorMode = 1;     // 0=Off, 1=Auto (Ahegao + Climax mouth / AutoLink climax), 2=On
 bool gazeHold = false;  // Lock eye base rotation to rest neutral (keeps natural blinking)
 int browsMode = 1;      // 0=Off, 1=Auto (follows gaze), 2=On
 int mouthMode = 0;      // 0=Off, 1=Breathing (48% + slow wave), 2=Climax (100% + fast wave)
 int tongueMode = 1;     // 0=Off, 1=Auto (Climax mouth), 2=On
 int blushMode = 0;      // 0=Off, 1=Light (0.48), 2=Deep (1.0)
 int blushIndex = 0;     // Native _EmotionIndex: 0=臉紅(Blush), 1=噁心(Disgust), 3=害羞(Shy)
 bool autoLink = false;  // Progressive arousal/climax linkage during active interaction
 int climaxPreset = 0;   // 0=None, 1=羞憤忍耐, 2=嬌羞愉悅, 3=迷離沉淪
 int presetStage = 3;    // Static preview stage (1..3) when climaxPreset != 0 && !autoLink

 void Clamp() {
  gazeMode = std::clamp(gazeMode, 0, 4);
  tremorMode = std::clamp(tremorMode, 0, 2);
  browsMode = std::clamp(browsMode, 0, 2);
  mouthMode = std::clamp(mouthMode, 0, 2);
  tongueMode = std::clamp(tongueMode, 0, 2);
  blushMode = std::clamp(blushMode, 0, 2);
  blushIndex = NormalizeBlushChannel(blushIndex);
  climaxPreset = (climaxPreset >= 0 && climaxPreset <= 3) ? climaxPreset : 0;
  presetStage = std::clamp(presetStage, 1, 3);
 }

 bool AnyManualActive() const {
  return gazeMode != 0 || pupilShrink || tremorMode == 2 || gazeHold ||
   browsMode == 2 || mouthMode != 0 || tongueMode == 2 || blushMode != 0 ||
   (climaxPreset != 0 && !autoLink);
 }

 bool AnyEnabled() const {
  return AnyManualActive() || autoLink;
 }
};

inline constexpr int EffectiveBlushChannel(const Settings& settings) {
 switch (settings.climaxPreset) {
 case static_cast<int>(ClimaxPreset::Reluctant): return 1;
 case static_cast<int>(ClimaxPreset::Playful): return 0;
 case static_cast<int>(ClimaxPreset::DazedEcstasy): return 3;
 default: return NormalizeBlushChannel(settings.blushIndex);
 }
}

inline constexpr float MaxBlushWeight(const Settings& settings) {
 return settings.climaxPreset == static_cast<int>(ClimaxPreset::Reluctant) ? 0.50f : 1.0f;
}

struct NativeMorphWeights {
 float mouthA = 0.f;
 float mouthI = 0.f;
 float mouthU = 0.f;
 float mouthE = 0.f;
 float mouthO = 0.f;
 float eyeClose = 0.f;   // eye_thinkcloseeyes_a_L/R_ctrl (native upper/lower lid close / 半目)
 float eyeSmile = 0.f;   // eye_relax_a_L/R_ctrl (curved smiling / watery lids)
 float eyeAttack = 0.f;  // eye_attack_a_L/R_ctrl (sharp glare / squint)
 float browAngry = 0.f;  // brow_attack_a_L/R_ctrl (furrowed angry brows)
 float browSad = 0.f;    // brow_relax_a_L/R_ctrl (worried / pleading 八字困擾眉)
 float browUp = 0.f;     // brow_offset_u_L/R_ctrl
 float browDown = 0.f;   // brow_offset_d_L/R_ctrl

 constexpr float MouthSum() const {
  return mouthA + mouthI + mouthU + mouthE + mouthO;
 }
 constexpr float EyeBrowMax() const {
  return std::max({eyeClose, eyeSmile, eyeAttack, browAngry, browSad, browUp, browDown});
 }
 constexpr bool AnyActive(float eps = 0.001f) const {
  return MouthSum() > eps || EyeBrowMax() > eps;
 }
};

inline constexpr NativeMorphWeights NormalizeSmcVowels(NativeMorphWeights w) {
 auto clamp01 = [](float v) { return std::clamp(v, 0.f, 1.f); };
 w.mouthA = clamp01(w.mouthA);
 w.mouthI = clamp01(w.mouthI);
 w.mouthU = clamp01(w.mouthU);
 w.mouthE = clamp01(w.mouthE);
 w.mouthO = clamp01(w.mouthO);
 const float sum = w.MouthSum();
 if (sum > 1.f) {
  const float inv = 1.f / sum;
  w.mouthA *= inv;
  w.mouthI *= inv;
  w.mouthU *= inv;
  w.mouthE *= inv;
  w.mouthO *= inv;
 }
 w.eyeClose = clamp01(w.eyeClose);
 w.eyeSmile = clamp01(w.eyeSmile);
 w.eyeAttack = clamp01(w.eyeAttack);
 w.browAngry = clamp01(w.browAngry);
 w.browSad = clamp01(w.browSad);
 w.browUp = clamp01(w.browUp);
 w.browDown = clamp01(w.browDown);
 return w;
}

inline constexpr NativeMorphWeights LerpNativeMorphWeights(const NativeMorphWeights& a, const NativeMorphWeights& b, float t) {
 const float u = std::clamp(t, 0.f, 1.f);
 auto mix = [u](float x, float y) { return x + (y - x) * u; };
 return {
  mix(a.mouthA, b.mouthA),
  mix(a.mouthI, b.mouthI),
  mix(a.mouthU, b.mouthU),
  mix(a.mouthE, b.mouthE),
  mix(a.mouthO, b.mouthO),
  mix(a.eyeClose, b.eyeClose),
  mix(a.eyeSmile, b.eyeSmile),
  mix(a.eyeAttack, b.eyeAttack),
  mix(a.browAngry, b.browAngry),
  mix(a.browSad, b.browSad),
  mix(a.browUp, b.browUp),
  mix(a.browDown, b.browDown)
 };
}

struct MouthStageParams {
 float lowerCenterUpMm = 0.f;
 float lowerCenterFwdMm = 0.f;
 float upperCenterUpMm = 0.f;
 float upperCenterFwdMm = 0.f;
 float cornerUpMm = 0.f;
 float cornerWideMm = 0.f;      // + = stretch corners wider, - = pinch corners narrower ('O')
 float cornerFwdMm = 0.f;
 float lowerMidPinchMm = 0.f;   // Mid-lower-lip inward rounding / V-taper (0 at center and corners)
 float archNarrow = 0.f;        // >0 narrows arch into central oval; <0 widens flat tooth-showing arch
 float teethUpMm = 0.f;
 float teethFwdMm = 0.f;
 float chinUpMm = 0.f;
 float chinFwdMm = 0.f;
 float jawDeg = 0.f;
 float breathAmp = 0.f;
};

struct PresetStageSpec {
 float gazeUp = 0.f;
 float gazeCross = 0.f;
 float gazeDown = 0.f;
 float shrink = 0.f;
 float tremor = 0.f;
 float brows = 0.f;         // Worried / pleading upturned inner brows (fallback)
 float browFurrow = 0.f;    // Furrowed / glaring downturned inner brows (fallback)
 float upperLidClose = 0.f; // Half-lidded upper-eyelid closure (半目 / ジト目 / トロン目)
 float lowerLid = 0.f;      // Lower eyelid lift (fallback)
 float tongue = 0.f;        // Inner-lower-lip tongue glide
 float blush = 0.f;         // Native blush blend
 NativeMorphWeights native{};
 MouthStageParams microMouth{}; // Precision micro-sculpt refinement layered on top of native SMC vowels
 MouthStageParams mouth{};      // Full HeadFrame sculpted mouth fallback when SMC vowels are absent
};

inline constexpr MouthStageParams LerpMouthStageParams(const MouthStageParams& a, const MouthStageParams& b, float t) {
 const float u = std::clamp(t, 0.f, 1.f);
 auto mix = [u](float x, float y) { return x + (y - x) * u; };
 return {
  mix(a.lowerCenterUpMm, b.lowerCenterUpMm),
  mix(a.lowerCenterFwdMm, b.lowerCenterFwdMm),
  mix(a.upperCenterUpMm, b.upperCenterUpMm),
  mix(a.upperCenterFwdMm, b.upperCenterFwdMm),
  mix(a.cornerUpMm, b.cornerUpMm),
  mix(a.cornerWideMm, b.cornerWideMm),
  mix(a.cornerFwdMm, b.cornerFwdMm),
  mix(a.lowerMidPinchMm, b.lowerMidPinchMm),
  mix(a.archNarrow, b.archNarrow),
  mix(a.teethUpMm, b.teethUpMm),
  mix(a.teethFwdMm, b.teethFwdMm),
  mix(a.chinUpMm, b.chinUpMm),
  mix(a.chinFwdMm, b.chinFwdMm),
  mix(a.jawDeg, b.jawDeg),
  mix(a.breathAmp, b.breathAmp)
 };
}

inline constexpr PresetStageSpec LerpPresetStageSpec(const PresetStageSpec& a, const PresetStageSpec& b, float t) {
 const float u = std::clamp(t, 0.f, 1.f);
 auto mix = [u](float x, float y) { return x + (y - x) * u; };
 return {
  mix(a.gazeUp, b.gazeUp),
  mix(a.gazeCross, b.gazeCross),
  mix(a.gazeDown, b.gazeDown),
  mix(a.shrink, b.shrink),
  mix(a.tremor, b.tremor),
  mix(a.brows, b.brows),
  mix(a.browFurrow, b.browFurrow),
  mix(a.upperLidClose, b.upperLidClose),
  mix(a.lowerLid, b.lowerLid),
  mix(a.tongue, b.tongue),
  mix(a.blush, b.blush),
  LerpNativeMorphWeights(a.native, b.native, u),
  LerpMouthStageParams(a.microMouth, b.microMouth, u),
  LerpMouthStageParams(a.mouth, b.mouth, u)
 };
}

// Returns the sculpted stage specification for preset (1..3) and stage (1..3),
// combining Endfield's native SkeletalMorphCore channels with micro-sculpted lip/lid contours matching Images 1~9.
inline constexpr PresetStageSpec SculptedPresetStageSpec(int preset, int stage) {
 const int s = std::clamp(stage, 1, 3);
 switch (preset) {
 case static_cast<int>(ClimaxPreset::Reluctant):
  // 圖 1~3: [噁心] channel (index 1), blush strictly <= 0.50, furrowed brows -> small round gasp -> clenched endurance
  if (s == 1) {
   // Img 1: V-furrowed glaring brows, shrunk pupils, reluctant trapezoid 'E' open mouth showing upper fang
   return {
    0.12f, 0.06f, 0.0f, 0.42f, 0.0f, 0.0f, 0.85f, 0.16f, 0.32f, 0.0f, 0.28f,
    {0.16f, 0.0f, 0.0f, 0.72f, 0.0f, 0.16f, 0.12f, 0.58f, 0.86f, 0.0f, 0.0f, 0.36f},
    {-0.3f, 0.0f, +0.4f, +0.1f, -1.4f, -0.6f, -0.3f, 0.2f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.08f},
    {-4.2f, -1.2f, +1.8f, +0.4f, -1.6f, +0.8f, -0.6f, 0.3f, 0.0f, -3.6f, -1.2f, -1.8f, -0.6f, 1.2f, 0.10f}
   };
  }
  if (s == 2) {
   // Img 2: Deeply furrowed glaring brows, focused upward glare, small compact circular 'o' gasping mouth (U + O)
   return {
    0.18f, 0.08f, 0.0f, 0.28f, 0.20f, 0.0f, 0.94f, 0.14f, 0.28f, 0.0f, 0.40f,
    {0.0f, 0.0f, 0.68f, 0.0f, 0.32f, 0.14f, 0.08f, 0.68f, 0.95f, 0.0f, 0.0f, 0.46f},
    {-0.5f, 0.0f, +0.3f, +0.3f, -0.6f, -1.5f, +0.3f, 0.8f, 0.65f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.12f},
    {-4.8f, -1.0f, +1.1f, +0.6f, -0.9f, -2.5f, +0.4f, 1.2f, 0.65f, -4.2f, -1.4f, -2.1f, -0.7f, 1.4f, 0.16f}
   };
  }
  // Img 3: Tense squinting upper+lower lids, shrunk trembling pupils, native 'I' wide clenched-teeth endurance, 50% blush cap
  return {
   0.22f, 0.16f, 0.0f, 0.78f, 0.85f, 0.0f, 1.00f, 0.28f, 0.92f, 0.0f, 0.50f,
   {0.0f, 0.96f, 0.0f, 0.0f, 0.0f, 0.28f, 0.32f, 0.90f, 1.00f, 0.22f, 0.0f, 0.50f},
   {-0.2f, 0.0f, +0.4f, +0.1f, -1.5f, +1.0f, -0.4f, 0.0f, -0.25f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.05f},
   {-2.7f, -0.7f, +2.3f, +0.4f, -1.5f, +1.7f, -0.9f, 0.0f, -0.25f, -0.5f, -0.2f, -0.5f, -0.2f, 0.3f, 0.05f}
  };

 case static_cast<int>(ClimaxPreset::Playful):
  // 圖 4~6: [臉紅] channel (index 0), sultry closed cat-smile -> cheerful open fang pant -> flustered shy clenched grin
  if (s == 1) {
   // Img 4: Relaxed half-lidded eyes (半目 35%), warm gaze, closed teasing smug cat-smile with upturned corners
   return {
    0.0f, 0.05f, 0.24f, 0.0f, 0.0f, 0.18f, 0.0f, 0.35f, 0.55f, 0.0f, 0.40f,
    {0.0f, 0.05f, 0.0f, 0.0f, 0.0f, 0.35f, 0.42f, 0.0f, 0.0f, 0.22f, 0.18f, 0.0f},
    {+0.4f, +0.1f, +0.5f, +0.2f, +2.6f, +1.3f, -0.4f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.03f},
    {+0.3f, +0.1f, +0.5f, +0.2f, +2.4f, +1.2f, -0.4f, 0.0f, 0.0f, -0.2f, 0.0f, 0.0f, 0.0f, 0.0f, 0.03f}
   };
  }
  if (s == 2) {
   // Img 5: Bright sparkling happy eyes, native 'A + E' wide cheerful open mouth showing fangs & pink oral tongue
   return {
    0.14f, 0.10f, 0.0f, 0.0f, 0.18f, 0.48f, 0.0f, 0.10f, 0.55f, 0.12f, 0.74f,
    {0.82f, 0.0f, 0.0f, 0.18f, 0.0f, 0.10f, 0.54f, 0.0f, 0.0f, 0.48f, 0.22f, 0.0f},
    {-0.6f, -0.2f, +0.4f, +0.1f, +1.8f, +1.1f, -0.3f, 0.4f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.12f},
    {-6.8f, -1.9f, +1.7f, +0.5f, +1.6f, +1.2f, -0.6f, 0.9f, 0.0f, -5.5f, -1.7f, -2.9f, -0.9f, 2.0f, 0.14f}
   };
  }
  // Img 6: Full shy worried 八字困擾眉, watery half-lidded eyes, native 'I + E' flustered shy teeth-showing grin
  return {
   0.28f, 0.30f, 0.0f, 0.28f, 0.65f, 0.98f, 0.0f, 0.28f, 0.85f, 0.0f, 1.00f,
   {0.0f, 0.90f, 0.0f, 0.10f, 0.0f, 0.28f, 0.58f, 0.0f, 0.0f, 1.00f, 0.0f, 0.16f},
   {-0.2f, 0.0f, +0.3f, +0.1f, +1.4f, +0.9f, -0.3f, 0.1f, -0.20f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.06f},
   {-3.1f, -0.8f, +2.2f, +0.4f, +1.1f, +1.4f, -0.7f, 0.2f, -0.20f, -0.9f, -0.3f, -0.8f, -0.3f, 0.5f, 0.08f}
  };

 default:
  return {};
 }
}

struct BlendWeights {
 float gazeUp = 0.f;
 float gazeCross = 0.f;
 float gazeDown = 0.f;
 float shrink = 0.f;
 float tremor = 0.f;
 float brows = 0.f;
 float browFurrow = 0.f;
 float upperLid = 0.f;
 float lowerLid = 0.f;
 float mouth = 0.f;
 float tongue = 0.f;
 float tongueFwdMm = 0.f;
 float tongueUpMm = 0.f;
 float blush = 0.f;
 float presetMouthGate = 0.f;
 NativeMorphWeights native{};
 MouthStageParams microMouth{};
 MouthStageParams sculptedMouth{};
 float pleasure = 0.f; // 0..1 normalized arousal gauge when autoLink is active
 float climax = 0.f;   // 0..1 climax intensity
 float clock = 0.f;    // Accumulated seconds for breathing & eye tremor waves
 float idle = 0.f;     // Idle timer for pleasure decay
 float burstLeft = 0.f;

 // Legacy aggregate helpers
 float eye() const {
  return std::max({gazeUp, std::abs(gazeCross), gazeDown, shrink, tremor, brows, browFurrow, upperLid, lowerLid, native.EyeBrowMax()});
 }
 bool AnyActive(float eps = 0.001f) const {
  return eye() > eps || mouth > eps || presetMouthGate > eps || native.MouthSum() > eps ||
   tongue > eps || std::abs(tongueFwdMm) > 0.01f || std::abs(tongueUpMm) > 0.01f || blush > eps;
 }
};

inline constexpr int ActiveAutoStage(const Settings& settings, const BlendWeights& weights) {
 if (settings.climaxPreset == 0) return 0;
 if (!settings.autoLink) return std::clamp(settings.presetStage, 1, 3);
 if (weights.climax > 0.01f) return 3;
 if (weights.pleasure >= 0.49f) return 2;
 if (weights.pleasure > 0.01f) return 1;
 return 0;
}

struct HeadFrame {
 PoseMath::Vector3 right{0, 0, -1};
 PoseMath::Vector3 up{-1, 0, 0};
 PoseMath::Vector3 forward{0, 1, 0};
 float eyeScale = 1.f;
 float maxRollUpDeg = 6.9f;
 float maxCrossDeg = 4.2f;
 float maxDownDeg = 6.8f;
 float lidCloseScale = 1.f;
 float crossScale = 1.f;
 bool valid = false;
};

struct NativeMouthPoseBone {
 const char* name;
 PoseMath::Vector3 position;
 PoseMath::Quaternion rotation;
 PoseMath::Vector3 scale;
};

// Pelica's rest and opening poses, measured from native dialogue on the stock rig.
// Local transforms are relative to Bip001_Head.
inline constexpr NativeMouthPoseBone PerlicaOpenMouth[] = {
 {"faceMdJawDnJoint", {0.04399548f, 0.06594596f, 0.00000022f}, {-0.10106985f, 0.69989651f, 0.10108955f, 0.69979328f}, {1.00000095f, 1.00000095f, 1.00000203f}},
 {"faceMdToothDnJoint", {0.02619647f, 0.06290192f, -0.00004948f}, {-0.47254369f, 0.52601141f, 0.47255218f, 0.52603137f}, {0.99905384f, 0.22096753f, 1.0f}},
 {"faceMdToothUpJoint", {0.00840608f, 0.07046475f, 0.00000024f}, {-0.50000238f, 0.49999249f, 0.49999738f, 0.50000775f}, {0.91723764f, 1.0f, 1.0f}},
 {"jawJoint", {-0.00944412f, 0.02085181f, 0.0000003f}, {-0.39624715f, 0.58566207f, 0.39627051f, 0.58562601f}, {1.0f, 1.0f, 1.0f}},
 {"lipLdn1Joint", {0.01608425f, 0.07277494f, 0.0097677f}, {-0.37996066f, 0.38371348f, 0.59223306f, 0.59804171f}, {1.00000095f, 1.0f, 1.00000095f}},
 {"lipLdn2Joint", {0.01989929f, 0.07203411f, 0.00865172f}, {-0.32899809f, 0.36036006f, 0.58868909f, 0.64447349f}, {1.00000095f, 1.0f, 0.99999899f}},
 {"lipLdn3Joint", {0.02314066f, 0.07267775f, 0.00613894f}, {-0.3158024f, 0.36633986f, 0.57161844f, 0.66280943f}, {1.00000095f, 1.0f, 1.0f}},
 {"lipLdn4Joint", {0.02529075f, 0.07362552f, 0.00280278f}, {-0.34724507f, 0.416807f, 0.53765208f, 0.64546347f}, {1.0f, 1.00000095f, 1.00000095f}},
 {"lipLup1Joint", {0.01546046f, 0.07180847f, 0.01002379f}, {-0.21334162f, 0.21521503f, 0.67092162f, 0.67678064f}, {1.00000095f, 1.0f, 1.00000095f}},
 {"lipLup2Joint", {0.01140759f, 0.07525705f, 0.00976009f}, {-0.21296559f, 0.21400642f, 0.67268312f, 0.67553264f}, {1.00000095f, 1.0f, 0.99999899f}},
 {"lipLup3Joint", {0.00830593f, 0.08026235f, 0.0063287f}, {-0.23087005f, 0.23129612f, 0.66765517f, 0.66890782f}, {0.99999899f, 0.99999899f, 1.0f}},
 {"lipLup4Joint", {0.00691329f, 0.08410186f, 0.00277426f}, {-0.28661901f, 0.28675109f, 0.6462186f, 0.64654845f}, {1.0f, 1.0f, 1.0f}},
 {"lipMdnJoint", {0.02602534f, 0.07414835f, 0.00000022f}, {-0.4500317f, 0.54637849f, 0.44895282f, 0.54532874f}, {1.0f, 1.0f, 1.0f}},
 {"lipMupJoint", {0.00645019f, 0.08581311f, 0.0008014f}, {-0.49998656f, 0.5000174f, 0.50001222f, 0.49998385f}, {1.0f, 1.0f, 1.0f}},
 {"lipRdn1Joint", {0.01610242f, 0.07280891f, -0.00969701f}, {-0.59603137f, 0.60182965f, 0.37403774f, 0.37768173f}, {0.99999899f, 1.0f, 0.99999899f}},
 {"lipRdn2Joint", {0.01992869f, 0.0720577f, -0.00871737f}, {-0.59086072f, 0.64666867f, 0.32511517f, 0.35637537f}, {1.0f, 1.00000095f, 1.0f}},
 {"lipRdn3Joint", {0.02315674f, 0.0727237f, -0.00618092f}, {-0.57300138f, 0.66429728f, 0.3132152f, 0.36369619f}, {1.0f, 1.00000095f, 1.00000095f}},
 {"lipRdn4Joint", {0.02529676f, 0.07364355f, -0.00283762f}, {-0.538396f, 0.64650404f, 0.34560791f, 0.41559297f}, {1.0f, 1.0f, 1.00000095f}},
 {"lipRup1Joint", {0.01550776f, 0.07181225f, -0.00996696f}, {-0.67307091f, 0.67877907f, 0.20680191f, 0.20848854f}, {1.0f, 1.0f, 0.99999899f}},
 {"lipRup2Joint", {0.01148248f, 0.07527247f, -0.00975831f}, {-0.67408192f, 0.67694122f, 0.20855629f, 0.20944795f}, {1.0f, 1.0f, 0.99999899f}},
 {"lipRup3Joint", {0.00843197f, 0.08030194f, -0.00642246f}, {-0.66845554f, 0.67010367f, 0.22788748f, 0.22846359f}, {1.00000095f, 1.0f, 1.00000095f}},
 {"lipRup4Joint", {0.00700162f, 0.08413029f, -0.00285343f}, {-0.64696729f, 0.64750546f, 0.2847034f, 0.28480527f}, {1.00000203f, 1.00000095f, 1.00000203f}},
};

inline constexpr NativeMouthPoseBone PerlicaRestMouth[] = {
 {"faceMdJawDnJoint", {0.04310928f, 0.06699827f, 0.00000022f}, {-0.10818308f, 0.69876611f, 0.10818618f, 0.6987977f}, {1.00000095f, 1.00000095f, 1.00000203f}},
 {"faceMdToothDnJoint", {0.01477446f, 0.06684623f, -0.00002492f}, {-0.49999669f, 0.49999189f, 0.50001132f, 0.50000012f}, {1.00064206f, 1.00000262f, 1.0f}},
 {"faceMdToothUpJoint", {0.01088692f, 0.06823903f, 0.00000024f}, {-0.50000238f, 0.49999249f, 0.49999738f, 0.50000775f}, {0.99928057f, 1.0f, 1.0f}},
 {"jawJoint", {-0.00944412f, 0.02085181f, 0.0000003f}, {-0.40228537f, 0.58153266f, 0.4022893f, 0.58150649f}, {1.0f, 1.0f, 1.0f}},
 {"lipLdn1Joint", {0.01475445f, 0.0742159f, 0.01028441f}, {-0.38179493f, 0.38179189f, 0.59516275f, 0.59518814f}, {1.00000095f, 1.0f, 1.00000095f}},
 {"lipLdn2Joint", {0.01586722f, 0.0754454f, 0.0079513f}, {-0.34442618f, 0.3444196f, 0.6175639f, 0.617544f}, {1.00000095f, 1.0f, 0.99999899f}},
 {"lipLdn3Joint", {0.01702537f, 0.07695293f, 0.00556526f}, {-0.34127933f, 0.34129634f, 0.61928457f, 0.61929947f}, {1.00000095f, 1.0f, 1.0f}},
 {"lipLdn4Joint", {0.0178686f, 0.07839521f, 0.00304473f}, {-0.38302928f, 0.3830606f, 0.5943315f, 0.59441f}, {1.0f, 1.00000095f, 1.00000095f}},
 {"lipLup1Joint", {0.01473406f, 0.07423314f, 0.01026904f}, {-0.21432577f, 0.21433295f, 0.67380953f, 0.67387432f}, {1.00000095f, 1.0f, 1.00000095f}},
 {"lipLup2Joint", {0.0126602f, 0.0771711f, 0.00823687f}, {-0.20964225f, 0.21739888f, 0.67286944f, 0.67530334f}, {1.00000095f, 1.0f, 0.99999899f}},
 {"lipLup3Joint", {0.01150548f, 0.08026984f, 0.00596425f}, {-0.23285711f, 0.22909479f, 0.66896212f, 0.66766971f}, {0.99999899f, 0.99999899f, 1.0f}},
 {"lipLup4Joint", {0.01096843f, 0.08318007f, 0.00340609f}, {-0.2863878f, 0.28636181f, 0.64652169f, 0.64652044f}, {1.0f, 1.0f, 1.0f}},
 {"lipMdnJoint", {0.01834691f, 0.07914881f, 0.00000022f}, {-0.50000226f, 0.50000912f, 0.49999571f, 0.49999291f}, {1.0f, 1.0f, 1.0f}},
 {"lipMupJoint", {0.01026161f, 0.08484633f, -0.00007589f}, {-0.49998656f, 0.5000174f, 0.50001222f, 0.49998385f}, {1.0f, 1.0f, 1.0f}},
 {"lipRdn1Joint", {0.01387168f, 0.07414034f, -0.01032032f}, {-0.59519553f, 0.59510863f, 0.38185561f, 0.38180402f}, {0.99999899f, 1.0f, 0.99999899f}},
 {"lipRdn2Joint", {0.01551943f, 0.07543494f, -0.00791475f}, {-0.61761338f, 0.61756241f, 0.34437725f, 0.34434697f}, {1.0f, 1.00000095f, 1.0f}},
 {"lipRdn3Joint", {0.01687067f, 0.07694359f, -0.00554175f}, {-0.61930376f, 0.6193164f, 0.34125629f, 0.34125385f}, {1.0f, 1.00000095f, 1.00000095f}},
 {"lipRdn4Joint", {0.01780736f, 0.07839873f, -0.0030602f}, {-0.59443003f, 0.59439278f, 0.38296792f, 0.38299572f}, {1.0f, 1.0f, 1.00000095f}},
 {"lipRup1Joint", {0.01390286f, 0.07415646f, -0.01030482f}, {-0.67384058f, 0.67387402f, 0.21425556f, 0.21430637f}, {1.0f, 1.0f, 0.99999899f}},
 {"lipRup2Joint", {0.01224909f, 0.07718447f, -0.00820478f}, {-0.67411548f, 0.67412513f, 0.21346776f, 0.21343695f}, {1.0f, 1.0f, 0.99999899f}},
 {"lipRup3Joint", {0.01140369f, 0.08029014f, -0.00593841f}, {-0.66832656f, 0.66832852f, 0.23094448f, 0.2309572f}, {1.00000095f, 1.0f, 1.00000095f}},
 {"lipRup4Joint", {0.01074173f, 0.08318253f, -0.00338739f}, {-0.64647287f, 0.64650798f, 0.28641927f, 0.28646865f}, {1.00000203f, 1.00000095f, 1.00000203f}},
};

static_assert(std::size(PerlicaOpenMouth) == std::size(PerlicaRestMouth));

inline constexpr float ReferenceEyeSpan = 0.0533f;
inline constexpr float ReferenceEyeToMouth = 0.0835f;
inline constexpr float ReferenceMouthWidth = 0.02059f;
inline constexpr float DegreesToRadians = 0.01745329252f;
inline constexpr float RadiansToDegrees = 57.29577951f;
inline constexpr float EyeRollUpDegrees = 6.9f;
inline constexpr float EyeDazedDownDegrees = 6.8f;
inline constexpr float EyeCrossInwardDegrees = 4.2f;
inline constexpr float EyeTremorYawDegrees = 0.62f;
inline constexpr float EyeTremorPitchDegrees = 0.52f;
inline constexpr float HighlightScaleMin = 0.14f;
inline constexpr float PupilScaleMin = 0.78f;
inline constexpr float FallbackJawOpenDegrees = 18.0f;
inline constexpr float SubtleJawHingeDegrees = 1.5f;

inline PoseMath::Vector3 Add(PoseMath::Vector3 a, PoseMath::Vector3 b) {
 return {a.x + b.x, a.y + b.y, a.z + b.z};
}
inline PoseMath::Vector3 Subtract(PoseMath::Vector3 a, PoseMath::Vector3 b) {
 return {a.x - b.x, a.y - b.y, a.z - b.z};
}
inline PoseMath::Vector3 Scale(PoseMath::Vector3 v, float s) {
 return {v.x * s, v.y * s, v.z * s};
}
inline float Dot(PoseMath::Vector3 a, PoseMath::Vector3 b) {
 return a.x * b.x + a.y * b.y + a.z * b.z;
}
inline PoseMath::Vector3 Cross(PoseMath::Vector3 a, PoseMath::Vector3 b) {
 return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
}
inline float Length(PoseMath::Vector3 v) {
 return std::sqrt(Dot(v, v));
}
inline bool Normalize(PoseMath::Vector3& v) {
 const float len = Length(v);
 if (!std::isfinite(len) || len < 1e-6f) return false;
 v = Scale(v, 1.f / len);
 return true;
}

inline float SmoothStep(float e0, float e1, float x) {
 if (std::abs(e1 - e0) < 1e-6f) return x >= e1 ? 1.f : 0.f;
 const float t = std::clamp((x - e0) / (e1 - e0), 0.f, 1.f);
 return t * t * (3.f - 2.f * t);
}

inline PoseMath::Quaternion AxisAngle(PoseMath::Vector3 axis, float radians) {
 if (!Normalize(axis) || !std::isfinite(radians)) return {};
 const float half = radians * 0.5f;
 const float s = std::sin(half);
 return {axis.x * s, axis.y * s, axis.z * s, std::cos(half)};
}

#include "expression_studio.h"

inline constexpr int EffectiveBlushChannel(const Settings& settings, const StudioState* studio) {
 if (studio) {
  if (studio->previewEnabled) {
   const int idx = std::clamp(studio->activeSlot, 0, StudioSlotCount - 1);
   return NormalizeBlushChannel(studio->slots[static_cast<size_t>(idx)].blushChannel);
  }
  if (settings.climaxPreset >= 1 && settings.climaxPreset <= 3) {
   const int stg = std::clamp(settings.presetStage, 1, 3) - 1;
   const int idx = (settings.climaxPreset - 1) * 3 + stg;
   return NormalizeBlushChannel(studio->slots[static_cast<size_t>(idx)].blushChannel);
  }
 }
 return EffectiveBlushChannel(settings);
}

inline constexpr float MaxBlushWeight(const Settings& settings, const StudioState* studio) {
 if (studio) {
  if (studio->previewEnabled) {
   const int idx = std::clamp(studio->activeSlot, 0, StudioSlotCount - 1);
   return studio->slots[static_cast<size_t>(idx)].blushCap;
  }
  if (settings.climaxPreset >= 1 && settings.climaxPreset <= 3) {
   const int stg = std::clamp(settings.presetStage, 1, 3) - 1;
   const int idx = (settings.climaxPreset - 1) * 3 + stg;
   return studio->slots[static_cast<size_t>(idx)].blushCap;
  }
 }
 return MaxBlushWeight(settings);
}

// Enforce strict priority: MouthAttachment > EaiExpression > GameDefault.
inline ChannelPriority ResolvePriority(const Settings& settings, bool mouthAttachmentActive, bool interactionStimulus = false) {
 const bool staticPreset = settings.climaxPreset != 0 && !settings.autoLink;
 const bool eyeWanted = staticPreset || settings.gazeMode != 0 || settings.pupilShrink || settings.tremorMode == 2 ||
  settings.gazeHold || settings.browsMode == 2 || (settings.autoLink && interactionStimulus);
 const bool mouthWanted = staticPreset || settings.mouthMode != 0 || settings.tongueMode == 2 ||
  (settings.autoLink && interactionStimulus);
 const bool blushWanted = staticPreset || settings.blushMode != 0 || (settings.autoLink && interactionStimulus);

 ChannelPriority out;
 out.eyes = eyeWanted ? PriorityLayer::EaiExpression : PriorityLayer::GameDefault;
 out.mouth = mouthAttachmentActive
  ? PriorityLayer::MouthAttachment
  : (mouthWanted ? PriorityLayer::EaiExpression : PriorityLayer::GameDefault);
 out.blush = blushWanted ? PriorityLayer::EaiExpression : PriorityLayer::GameDefault;
 return out;
}

// Backward-compatible helper for boolean Ahegao tests.
inline ChannelPriority ResolvePriority(bool ahegaoEnabled, bool mouthAttachmentActive) {
 Settings s;
 if (ahegaoEnabled) {
  s.gazeMode = static_cast<int>(GazeMode::Ahegao);
  s.mouthMode = static_cast<int>(MouthMode::Climax);
 }
 return ResolvePriority(s, mouthAttachmentActive, false);
}

// Asymmetric rise (0.18s) / fall (0.55s) smoothing & optional Auto-Link gauge from FaceAutoState.hlsl.
// When Studio Preview is active, directly evaluates the selected Studio slot with rapid 0.035s tracking for instant slider feedback.
inline BlendWeights StepExpression(
 BlendWeights current,
 Settings settings,
 bool mouthAttachmentActive,
 bool interactionActive,
 float dt,
 const StudioState* studio = nullptr, float accumulationScale = 1.f) {
 settings.Clamp();
 const float clampedDt = (std::isfinite(dt) && dt > 0.f) ? std::min(dt, 0.05f) : 0.f;
 current.clock = std::fmod(current.clock + clampedDt, 3600.f);

 auto resolveStageSpec = [&](int preset, int stage, float& outTgFwd, float& outTgUp) -> PresetStageSpec {
  outTgFwd = 0.f;
  outTgUp = 0.f;
  if (preset >= 1 && preset <= 3) {
   const int idx = (preset - 1) * 3 + (std::clamp(stage, 1, 3) - 1);
   if (studio) {
    const auto& sl = studio->slots[static_cast<size_t>(idx)];
    outTgFwd = sl.tongueFwdMm;
    outTgUp = sl.tongueUpMm;
    return BuildSpecFromStudioSlot(sl, idx);
   }
   const auto sl = MakeDefaultStudioSlot(idx);
   outTgFwd = sl.tongueFwdMm;
   outTgUp = sl.tongueUpMm;
  }
  return GetPresetStageSpec(preset, stage);
 };

 // Manual targets
 float tUp = (settings.gazeMode == 1 || settings.gazeMode == 3) ? 1.f : 0.f;
 float tCross = (settings.gazeMode == 2 || settings.gazeMode == 3) ? 1.f : 0.f;
 float tDown = (settings.gazeMode == 4) ? 1.f : 0.f;
 float tShrink = settings.pupilShrink
  ? 1.f
  : (settings.gazeMode == 3 ? 0.45f : (settings.gazeMode == 4 ? 0.30f : 0.f));
 float tTremor = settings.tremorMode == 2
  ? 1.f
  : (settings.tremorMode == 1 && settings.gazeMode == 3 && settings.mouthMode >= 2 ? 0.45f : 0.f);
 float tBrows = settings.browsMode == 2
  ? 1.f
  : (settings.browsMode == 1 && (settings.gazeMode == 1 || settings.gazeMode == 3 || settings.gazeMode == 4) ? 1.f : 0.f);
 float tFurrow = 0.f;
 float tUpperLid = settings.gazeMode == 4 ? 0.34f : (settings.gazeMode == 3 ? 0.17f : 0.f);
 float tLowerLid = tBrows;
 float tMouth = settings.mouthMode >= 2 ? 1.f : (settings.mouthMode == 1 ? 0.48f : 0.f);
 float tTongue = settings.tongueMode == 2
  ? 1.f
  : (settings.tongueMode == 1 && settings.mouthMode >= 2 ? 1.f : 0.f);
 float tTongueFwd = 0.f;
 float tTongueUp = 0.f;
 // Prevent tongue clipping through closed lips when tongue is forced ON manually.
 if (tTongue > 0.01f && tMouth < 0.68f && settings.climaxPreset == 0) tMouth = 0.68f;
 float tBlush = settings.blushMode >= 2 ? 1.f : (settings.blushMode == 1 ? 0.48f : 0.f);
 float tPresetMouthGate = 0.f;
 NativeMorphWeights tNative{};
 tNative.eyeClose = tUpperLid;
 tNative.eyeSmile = std::max(settings.gazeMode == 4 ? 0.26f : (settings.gazeMode == 3 ? 0.36f : 0.f), 0.42f * tBrows);
 tNative.browSad = tBrows;
 if (settings.climaxPreset == 0 && tMouth > 0.001f) {
  tNative.mouthA = tMouth * 0.90f;
  tNative.mouthO = tMouth * 0.10f;
 }
 MouthStageParams tMicroMouth = current.microMouth;
 MouthStageParams tSculptedMouth = current.sculptedMouth;

 const bool studioPreview = studio && studio->previewEnabled;
 if (studioPreview) {
  current.pleasure = 0.f;
  current.climax = 0.f;
  current.idle = 0.f;
  current.burstLeft = 0.f;
  const int idx = std::clamp(studio->activeSlot, 0, StudioSlotCount - 1);
  const auto& sl = studio->slots[static_cast<size_t>(idx)];
  const auto spec = BuildSpecFromStudioSlot(sl, idx);
  tUp = spec.gazeUp;
  tCross = spec.gazeCross;
  tDown = spec.gazeDown;
  tShrink = spec.shrink;
  tTremor = spec.tremor;
  tBrows = spec.brows;
  tFurrow = spec.browFurrow;
  tUpperLid = spec.upperLidClose;
  tLowerLid = spec.lowerLid;
  tMouth = 0.f;
  tTongue = spec.tongue;
  tTongueFwd = sl.tongueFwdMm;
  tTongueUp = sl.tongueUpMm;
  tBlush = spec.blush;
  tNative = spec.native;
  tPresetMouthGate = 1.f;
  tMicroMouth = spec.microMouth;
  tSculptedMouth = spec.mouth;
 } else if (settings.autoLink) {
  if (current.burstLeft > 0.f) {
   current.burstLeft = std::max(0.f, current.burstLeft - clampedDt);
   current.pleasure = 1.f;
   current.idle = 0.f;
   if (current.burstLeft <= 0.f) current.pleasure = 0.f;
  } else if (interactionActive) {
   current.idle = 0.f;
   // Accumulate 0 -> 100% over ~12.5s of active interaction/contact.
   current.pleasure = std::min(1.f, current.pleasure + clampedDt * 0.08f * accumulationScale);
   if (current.pleasure >= 1.f) {
    current.pleasure = 1.f;
    current.burstLeft = 8.0f;
   }
  } else {
   current.idle += clampedDt;
   if (current.idle > 3.5f) {
    current.pleasure = std::max(0.f, current.pleasure - clampedDt * 0.08f);
   }
  }
  current.climax = current.burstLeft > 0.01f ? 1.f : 0.f;
  const float p = current.pleasure;
  const float c = current.climax;
  if (p > 0.001f || c > 0.001f) {
   if (settings.climaxPreset != 0) {
    float f1 = 0.f, u1 = 0.f, f2 = 0.f, u2 = 0.f, f3 = 0.f, u3 = 0.f;
    const auto s1 = resolveStageSpec(settings.climaxPreset, 1, f1, u1);
    const auto s2 = resolveStageSpec(settings.climaxPreset, 2, f2, u2);
    const auto s3 = resolveStageSpec(settings.climaxPreset, 3, f3, u3);
    PresetStageSpec blended{};
    float fadeGate = 1.f;
    if (c > 0.01f) {
     blended = s3;
     fadeGate = 1.f;
     tTongueFwd = f3;
     tTongueUp = u3;
    } else if (p < 0.42f) {
     fadeGate = SmoothStep(0.01f, 0.14f, p);
     blended = s1;
     tTongueFwd = f1 * fadeGate;
     tTongueUp = u1 * fadeGate;
    } else if (p < 0.88f) {
     const float t12 = SmoothStep(0.42f, 0.56f, p);
     blended = LerpPresetStageSpec(s1, s2, t12);
     tTongueFwd = f1 + (f2 - f1) * t12;
     tTongueUp = u1 + (u2 - u1) * t12;
    } else {
     const float t23 = SmoothStep(0.88f, 1.00f, p) * 0.65f;
     blended = LerpPresetStageSpec(s2, s3, t23);
     tTongueFwd = f2 + (f3 - f2) * t23;
     tTongueUp = u2 + (u3 - u2) * t23;
    }
    tUp = std::max(tUp, blended.gazeUp * fadeGate);
    tCross = std::abs(blended.gazeCross * fadeGate) > std::abs(tCross) ? (blended.gazeCross * fadeGate) : tCross;
    tDown = std::max(tDown, blended.gazeDown * fadeGate);
    tShrink = std::max(tShrink, blended.shrink * fadeGate);
    tUpperLid = std::max(tUpperLid, blended.upperLidClose * fadeGate);
    tNative.eyeClose = std::max(tNative.eyeClose, blended.native.eyeClose * fadeGate);
    tNative.eyeSmile = std::max(tNative.eyeSmile, blended.native.eyeSmile * fadeGate);
    tNative.eyeAttack = std::max(tNative.eyeAttack, blended.native.eyeAttack * fadeGate);
    if (settings.tremorMode != 0) tTremor = std::max(tTremor, blended.tremor * fadeGate);
    if (settings.browsMode != 0) {
     tBrows = std::max(tBrows, blended.brows * fadeGate);
     tFurrow = std::max(tFurrow, blended.browFurrow * fadeGate);
     tLowerLid = std::max(tLowerLid, blended.lowerLid * fadeGate);
     tNative.browAngry = std::max(tNative.browAngry, blended.native.browAngry * fadeGate);
     tNative.browSad = std::max(tNative.browSad, blended.native.browSad * fadeGate);
     tNative.browUp = std::max(tNative.browUp, blended.native.browUp * fadeGate);
     tNative.browDown = std::max(tNative.browDown, blended.native.browDown * fadeGate);
    } else {
     tNative.browSad = 0.f;
    }
    if (settings.tongueMode != 0) tTongue = std::max(tTongue, blended.tongue * fadeGate);
    tBlush = std::max(tBlush, blended.blush * fadeGate);
    tNative.mouthA = std::max(tMouth * 0.90f, blended.native.mouthA * fadeGate);
    tNative.mouthI = blended.native.mouthI * fadeGate;
    tNative.mouthU = blended.native.mouthU * fadeGate;
    tNative.mouthE = blended.native.mouthE * fadeGate;
    tNative.mouthO = std::max(tMouth * 0.10f, blended.native.mouthO * fadeGate);
    tPresetMouthGate = fadeGate;
    tMicroMouth = blended.microMouth;
    tSculptedMouth = blended.mouth;
   } else {
    tBlush = std::max(tBlush, std::clamp(SmoothStep(0.08f, 0.78f, p) * 0.75f + c * 0.65f, 0.f, 1.f));
    tMouth = std::max(tMouth, std::clamp(SmoothStep(0.16f, 0.90f, p) * 0.54f + c * 0.58f, 0.f, 1.f));
    tUp = std::max(tUp, std::clamp(SmoothStep(0.60f, 1.00f, p) * 0.42f + c * 0.92f, 0.f, 1.f));
    tCross = std::max(tCross, std::clamp(SmoothStep(0.70f, 1.00f, p) * 0.35f + c * 0.85f, 0.f, 1.f));
    tShrink = std::max(tShrink, std::clamp(c * 0.55f, 0.f, 1.f));
    const float autoHalfLid = std::clamp(SmoothStep(0.30f, 0.95f, p) * 0.18f + c * 0.06f, 0.f, 0.24f);
    tUpperLid = std::max(tUpperLid, autoHalfLid);
    tNative.eyeClose = std::max(tNative.eyeClose, autoHalfLid);
    tNative.mouthA = std::max(tNative.mouthA, tMouth * 0.90f);
    tNative.mouthO = std::max(tNative.mouthO, tMouth * 0.10f);
    if (settings.tremorMode != 0) tTremor = std::max(tTremor, c);
    if (settings.browsMode != 0) {
     const float bw = std::clamp(SmoothStep(0.35f, 0.95f, p) * 0.7f + c * 0.5f, 0.f, 1.f);
     tBrows = std::max(tBrows, bw);
     tLowerLid = std::max(tLowerLid, bw);
     tNative.browSad = std::max(tNative.browSad, bw);
     tNative.eyeSmile = std::max(tNative.eyeSmile, bw * 0.45f);
    }
    if (settings.tongueMode != 0) tTongue = std::max(tTongue, c);
   }
  }
 } else {
  current.pleasure = 0.f;
  current.climax = 0.f;
  current.idle = 0.f;
  current.burstLeft = 0.f;
  if (settings.climaxPreset != 0) {
   const auto spec = resolveStageSpec(settings.climaxPreset, settings.presetStage, tTongueFwd, tTongueUp);
   tUp = std::max(tUp, spec.gazeUp);
   tCross = std::abs(spec.gazeCross) > std::abs(tCross) ? spec.gazeCross : tCross;
   tDown = std::max(tDown, spec.gazeDown);
   tShrink = std::max(tShrink, spec.shrink);
   tUpperLid = std::max(tUpperLid, spec.upperLidClose);
   tNative.eyeClose = std::max(tNative.eyeClose, spec.native.eyeClose);
   tNative.eyeSmile = std::max(tNative.eyeSmile, spec.native.eyeSmile);
   tNative.eyeAttack = std::max(tNative.eyeAttack, spec.native.eyeAttack);
   if (settings.tremorMode != 0) tTremor = std::max(tTremor, spec.tremor);
   if (settings.browsMode != 0) {
    tBrows = std::max(tBrows, spec.brows);
    tFurrow = std::max(tFurrow, spec.browFurrow);
    tLowerLid = std::max(tLowerLid, spec.lowerLid);
    tNative.browAngry = std::max(tNative.browAngry, spec.native.browAngry);
    tNative.browSad = std::max(tNative.browSad, spec.native.browSad);
    tNative.browUp = std::max(tNative.browUp, spec.native.browUp);
    tNative.browDown = std::max(tNative.browDown, spec.native.browDown);
   } else {
    tNative.browSad = 0.f;
   }
   if (settings.tongueMode != 0) tTongue = std::max(tTongue, spec.tongue);
   tBlush = std::max(tBlush, spec.blush);
   tNative.mouthA = std::max(tMouth * 0.90f, spec.native.mouthA);
   tNative.mouthI = spec.native.mouthI;
   tNative.mouthU = spec.native.mouthU;
   tNative.mouthE = spec.native.mouthE;
   tNative.mouthO = std::max(tMouth * 0.10f, spec.native.mouthO);
   tPresetMouthGate = 1.f;
   tMicroMouth = spec.microMouth;
   tSculptedMouth = spec.mouth;
  }
 }

 const float blushCap = MaxBlushWeight(settings, studio);
 tBlush = std::min(tBlush, blushCap);

 const float riseTau = studioPreview ? 0.035f : 0.18f;
 const float fallTau = studioPreview ? 0.035f : 0.55f;
 const float kRise = clampedDt > 0.f ? (1.f - std::exp(-clampedDt / riseTau)) : 0.f;
 const float kFall = clampedDt > 0.f ? (1.f - std::exp(-clampedDt / fallTau)) : 0.f;
 auto stepRange = [&](float cur, float tgt, float lo, float hi) {
  const float k = std::abs(tgt) > std::abs(cur) ? kRise : kFall;
  float next = cur + (tgt - cur) * k;
  if (std::abs(tgt) <= 1e-4f && std::abs(next) < 0.001f) next = 0.f;
  if (std::abs(next - tgt) < 0.001f) next = tgt;
  return std::clamp(next, lo, hi);
 };
 auto stepChannel = [&](float cur, float tgt) {
  return stepRange(cur, tgt, 0.f, 1.f);
 };

 current.gazeUp = stepRange(current.gazeUp, tUp, 0.f, 1.5f);
 current.gazeCross = stepRange(current.gazeCross, tCross, -0.5f, 1.5f);
 current.gazeDown = stepRange(current.gazeDown, tDown, 0.f, 1.5f);
 current.shrink = stepRange(current.shrink, tShrink, 0.f, 1.2f);
 current.tremor = stepRange(current.tremor, tTremor, 0.f, 1.5f);
 current.brows = stepRange(current.brows, tBrows, 0.f, 1.2f);
 current.browFurrow = stepRange(current.browFurrow, tFurrow, 0.f, 1.2f);
 current.upperLid = stepChannel(current.upperLid, tUpperLid);
 current.lowerLid = stepChannel(current.lowerLid, tLowerLid);
 current.blush = std::min(stepChannel(current.blush, tBlush), blushCap);
 current.native.eyeClose = stepChannel(current.native.eyeClose, tNative.eyeClose);
 current.native.eyeSmile = stepChannel(current.native.eyeSmile, tNative.eyeSmile);
 current.native.eyeAttack = stepChannel(current.native.eyeAttack, tNative.eyeAttack);
 current.native.browAngry = stepRange(current.native.browAngry, tNative.browAngry, 0.f, 1.2f);
 current.native.browSad = stepRange(current.native.browSad, tNative.browSad, 0.f, 1.2f);
 current.native.browUp = stepChannel(current.native.browUp, tNative.browUp);
 current.native.browDown = stepChannel(current.native.browDown, tNative.browDown);

 if (mouthAttachmentActive) {
  // Strict priority: yield mouth and tongue immediately when Mouth Attachment engages.
  current.mouth = 0.f;
  current.tongue = 0.f;
  current.tongueFwdMm = 0.f;
  current.tongueUpMm = 0.f;
  current.presetMouthGate = 0.f;
  current.native.mouthA = 0.f;
  current.native.mouthI = 0.f;
  current.native.mouthU = 0.f;
  current.native.mouthE = 0.f;
  current.native.mouthO = 0.f;
 } else {
  current.mouth = stepChannel(current.mouth, tMouth);
  current.tongue = stepRange(current.tongue, tTongue, 0.f, 1.5f);
  current.tongueFwdMm = stepRange(current.tongueFwdMm, tTongueFwd, -4.f, 6.f);
  current.tongueUpMm = stepRange(current.tongueUpMm, tTongueUp, -5.f, 4.f);
  current.native.mouthA = stepRange(current.native.mouthA, tNative.mouthA, 0.f, 1.2f);
  current.native.mouthI = stepRange(current.native.mouthI, tNative.mouthI, 0.f, 1.2f);
  current.native.mouthU = stepRange(current.native.mouthU, tNative.mouthU, 0.f, 1.2f);
  current.native.mouthE = stepRange(current.native.mouthE, tNative.mouthE, 0.f, 1.2f);
  current.native.mouthO = stepRange(current.native.mouthO, tNative.mouthO, 0.f, 1.2f);
  if (tPresetMouthGate > 0.001f) {
   const float shapeRate = (current.presetMouthGate < 0.02f || studioPreview) ? (studioPreview ? kRise : 1.f) : kRise;
   current.microMouth = LerpMouthStageParams(current.microMouth, tMicroMouth, shapeRate);
   current.sculptedMouth = LerpMouthStageParams(current.sculptedMouth, tSculptedMouth, shapeRate);
  }
  current.presetMouthGate = stepChannel(current.presetMouthGate, tPresetMouthGate);
  if (current.presetMouthGate <= 0.f) {
   current.microMouth = {};
   current.sculptedMouth = {};
  }
 }
 return current;
}

// Backward-compatible wrapper for simple boolean Ahegao stepping.
inline BlendWeights StepWeights(BlendWeights current, bool ahegaoEnabled, bool mouthAttachmentActive, float dt) {
 Settings s;
 if (ahegaoEnabled) {
  s.gazeMode = static_cast<int>(GazeMode::Ahegao);
  s.mouthMode = static_cast<int>(MouthMode::Climax);
 }
 return StepExpression(current, s, mouthAttachmentActive, false, dt);
}

// Breathing / panting sine modulation from FaceMouthDeform.hlsl.
inline float BreathingMouthWeight(float baseMouthWeight, float climax, float clockSeconds) {
 if (!std::isfinite(baseMouthWeight) || baseMouthWeight <= 0.001f) return 0.f;
 const float c = std::clamp(std::isfinite(climax) ? climax : 0.f, 0.f, 1.f);
 const float effectiveClimax = std::max(c, SmoothStep(0.65f, 1.0f, baseMouthWeight));
 const float freq = 3.4f + (5.8f - 3.4f) * effectiveClimax;
 const float amp = 0.14f + 0.08f * effectiveClimax;
 const float breath = 1.f + amp * std::sin(clockSeconds * freq);
 return std::clamp(baseMouthWeight * breath, 0.f, 1.f);
}

inline HeadFrame ComputeHeadFrame(
 PoseMath::Vector3 eyeLeftPos,
 PoseMath::Vector3 eyeRightPos,
 PoseMath::Vector3 mouthAnchorPos,
 PoseMath::Vector3 headUpHint = {-1.f, 0.f, 0.f}) {
 HeadFrame frame;
 if (!PoseMath::Finite(eyeLeftPos) || !PoseMath::Finite(eyeRightPos) || !PoseMath::Finite(mouthAnchorPos)) return frame;
 auto right = Subtract(eyeRightPos, eyeLeftPos);
 const float eyeSpan = Length(right);
 if (!std::isfinite(eyeSpan) || eyeSpan < 0.01f || eyeSpan > 0.3f) return frame;
 right = Scale(right, 1.f / eyeSpan);

 const auto midEyes = Scale(Add(eyeLeftPos, eyeRightPos), 0.5f);
 const auto eyeFromMouth = Subtract(midEyes, mouthAnchorPos);
 auto up = PoseMath::Finite(headUpHint) ? Subtract(headUpHint, Scale(right, Dot(headUpHint, right))) : PoseMath::Vector3{};
 if (!Normalize(up)) {
  up = Subtract(eyeFromMouth, Scale(right, Dot(eyeFromMouth, right)));
  if (!Normalize(up)) return frame;
 }
 if (Dot(up, eyeFromMouth) < 0.f) up = Scale(up, -1.f);

 auto forward = Cross(right, up);
 if (!Normalize(forward)) return frame;
 // Ensure forward points toward the front of the face (both eyes and mouth sit forward of the head pivot, or mouth sits forward of eyes).
 const auto frontSum = Add(midEyes, mouthAnchorPos);
 const auto mouthFront = Subtract(mouthAnchorPos, midEyes);
 const float frontScore = std::abs(Dot(forward, frontSum)) > 0.01f ? Dot(forward, frontSum) : Dot(forward, mouthFront);
 if (frontScore < 0.f) forward = Scale(forward, -1.f);

 frame.right = right;
 frame.up = up;
 frame.forward = forward;
 frame.eyeScale = std::clamp(eyeSpan / ReferenceEyeSpan, 0.5f, 2.0f);
 frame.maxRollUpDeg = EyeRollUpDegrees;
 frame.lidCloseScale = 1.f;
 frame.crossScale = 1.f;
 frame.valid = true;
 return frame;
}

// Calibrates per-character eye-socket upward roll ceiling and upper-lid half-close scale from actual eye/iris/lid rest bones.
// Standard sockets (e.g. Pelica, Yvonne, Chen) keep the 6.9 deg (~60% of 11.5 deg) limit and 1.0 lid scale,
// while narrow-slit + long-lever-arm eyes (e.g. Mifu: lidGap=20.6mm, eyeRadius=70.6mm) automatically cap roll-up (~3.1 deg)
// and lid drop (~0.58x) so the lower half of the iris and pupil stay clearly visible beneath the upper lashes.
inline void CalibrateEyeSocketFrame(
 HeadFrame& frame,
 PoseMath::Vector3 eyePos,
 PoseMath::Vector3 irisPos,
 bool hasIris,
 PoseMath::Vector3 upperLid03Pos,
 PoseMath::Vector3 lowerLid07Pos,
 bool hasLids) {
 if (!frame.valid) return;
 frame.maxRollUpDeg = EyeRollUpDegrees;
 frame.lidCloseScale = 1.f;
 frame.crossScale = 1.f;
 if (!hasIris || !PoseMath::Finite(eyePos) || !PoseMath::Finite(irisPos)) {
  return;
 }
 const float eyeRadius = Length(Subtract(irisPos, eyePos));
 if (!std::isfinite(eyeRadius) || eyeRadius < 0.015f || eyeRadius > 0.15f) return;

 const float leverScale = std::clamp((0.0505f / eyeRadius) * frame.eyeScale, 0.48f, 1.0f);
 if (!hasLids || !PoseMath::Finite(upperLid03Pos) || !PoseMath::Finite(lowerLid07Pos)) {
  frame.maxRollUpDeg = EyeRollUpDegrees * leverScale;
  frame.lidCloseScale = leverScale;
  frame.crossScale = std::clamp(0.65f + 0.35f * leverScale, 0.78f, 1.0f);
  return;
 }

 const float lidGap = Dot(Subtract(upperLid03Pos, lowerLid07Pos), frame.up);
 // Guard against sampling eyeLf03Joint mid-blink (narrowest open eye slit in game is ~20.6mm on Mifu).
 if (!std::isfinite(lidGap) || lidGap < 0.014f || lidGap > 0.08f) {
  frame.maxRollUpDeg = EyeRollUpDegrees * leverScale;
  frame.lidCloseScale = leverScale;
  frame.crossScale = std::clamp(0.65f + 0.35f * leverScale, 0.78f, 1.0f);
  return;
 }

 const float apertureRatio = lidGap / eyeRadius;
 const float socketScale = std::clamp(apertureRatio / 0.50f, 0.48f, 1.0f);
 const float upClearance = Dot(Subtract(upperLid03Pos, irisPos), frame.up);
 float rollCap = EyeRollUpDegrees * socketScale;
 if (std::isfinite(upClearance) && upClearance > 0.001f) {
  const float clearanceDeg = std::atan2(upClearance, eyeRadius) * RadiansToDegrees;
  const float safeClearanceDeg = std::clamp(clearanceDeg * 0.56f, 2.6f, EyeRollUpDegrees);
  rollCap = std::min(rollCap, safeClearanceDeg);
 }
 frame.maxRollUpDeg = rollCap;
 frame.lidCloseScale = socketScale;
 frame.crossScale = std::clamp(0.65f + 0.35f * socketScale, 0.78f, 1.0f);
}

inline float EffectiveUpperLidScale(const HeadFrame& frame, float gazeUp) {
 const float lidScale = std::isfinite(frame.lidCloseScale) ? std::clamp(frame.lidCloseScale, 0.10f, 2.0f) : 1.f;
 const float upFactor = std::isfinite(gazeUp) ? std::clamp(gazeUp, 0.f, 1.f) : 0.f;
 const float neutralScale = 0.75f + 0.25f * lidScale;
 const float rollUpScale = lidScale * (1.f - 0.22f * upFactor);
 return neutralScale + (rollUpScale - neutralScale) * upFactor;
}

inline PoseMath::Vector3 ToParentSpace(PoseMath::Quaternion parentFromHead, PoseMath::Vector3 vHead) {
 return PoseMath::Normalize(parentFromHead) ? PoseMath::Rotate(parentFromHead, vHead) : vHead;
}

inline PoseMath::Quaternion ToParentSpace(PoseMath::Quaternion parentFromHead, PoseMath::Quaternion deltaHead) {
 if (!PoseMath::Normalize(parentFromHead)) return deltaHead;
 const auto inv = PoseMath::Inverse(parentFromHead);
 return PoseMath::Multiply(PoseMath::Multiply(parentFromHead, deltaHead), inv);
}

// Generalized eye delta rotation supporting RollUp, Dazed (down), CrossEye, and high-frequency Climax Tremor.
inline PoseMath::Quaternion EyeGazeDeltaRotation(
 const HeadFrame& frame,
 bool leftEye,
 float gazeUp,
 float gazeCross,
 float gazeDown,
 float tremor = 0.f,
 float clockSeconds = 0.f) {
 if (!frame.valid) return {};
 const float upW = std::clamp(gazeUp, 0.f, 1.5f);
 const float crossW = std::clamp(gazeCross, -0.5f, 1.5f);
 const float downW = std::clamp(gazeDown, 0.f, 1.5f);
 const float tremW = std::clamp(tremor, 0.f, 1.5f);
 if (upW <= 1e-4f && std::abs(crossW) <= 1e-4f && downW <= 1e-4f && tremW <= 1e-4f) return {};

 const float rollUpDeg = std::isfinite(frame.maxRollUpDeg) && frame.maxRollUpDeg >= 0.f ? frame.maxRollUpDeg : EyeRollUpDegrees;
 const float crossDeg = std::isfinite(frame.maxCrossDeg) && frame.maxCrossDeg >= 0.f ? frame.maxCrossDeg : EyeCrossInwardDegrees;
 const float downDeg = std::isfinite(frame.maxDownDeg) && frame.maxDownDeg >= 0.f ? frame.maxDownDeg : EyeDazedDownDegrees;
 const float crossScale = std::isfinite(frame.crossScale) && frame.crossScale > 0.f ? frame.crossScale : 1.f;
 float pitchDeg = rollUpDeg * upW - downDeg * downW;
 const float yawSign = leftEye ? 1.f : -1.f;
 float yawDeg = yawSign * crossDeg * crossScale * crossW;

 if (tremW > 0.01f && std::isfinite(clockSeconds)) {
  const float ph = leftEye ? 1.7f : 0.0f;
  const float tx = (0.65f * std::sin(clockSeconds * 46.f + ph) + 0.35f * std::sin(clockSeconds * 71.f - ph)) * EyeTremorYawDegrees * tremW;
  const float tz = (0.60f * std::cos(clockSeconds * 52.f - ph) + 0.40f * std::sin(clockSeconds * 83.f + ph)) * EyeTremorPitchDegrees * tremW;
  yawDeg += tx;
  pitchDeg += tz;
 }

 const auto pitchAxis = Cross(frame.forward, frame.up);
 const auto pitch = AxisAngle(pitchAxis, pitchDeg * DegreesToRadians);
 const auto yawAxis = Cross(frame.forward, frame.right);
 const auto yaw = AxisAngle(yawAxis, yawDeg * DegreesToRadians);
 return PoseMath::Multiply(yaw, pitch);
}

// Backward-compatible Ahegao eye delta helper.
inline PoseMath::Quaternion EyeDeltaRotation(const HeadFrame& frame, bool leftEye, float weight) {
 return EyeGazeDeltaRotation(frame, leftEye, weight, weight, 0.f, 0.f, 0.f);
}

inline PoseMath::Quaternion FallbackJawDelta(const HeadFrame& frame, float weight) {
 if (!frame.valid || !std::isfinite(weight) || weight <= 0.f) return {};
 const float w = std::clamp(weight, 0.f, 1.f);
 const auto openAxis = Cross(frame.up, frame.forward);
 return AxisAngle(openAxis, FallbackJawOpenDegrees * DegreesToRadians * w);
}

inline PoseMath::Vector3 HighlightScale(PoseMath::Vector3 base, float weight) {
 const float s = 1.f + (HighlightScaleMin - 1.f) * std::clamp(weight, 0.f, 1.f);
 return Scale(base, s);
}

inline PoseMath::Vector3 PupilScale(PoseMath::Vector3 base, float weight) {
 const float s = 1.f + (PupilScaleMin - 1.f) * std::clamp(weight, 0.f, 1.f);
 return Scale(base, s);
}

// Upper eyelid half-close & iris-shadow drop fallback (eyeLf01..05Joint, EyelashJoint, IrisSdJoint) when SMC is absent.
// Proportions calibrated from Pelica/Sweetpie eyelid curvature so upper lashes curve forward over the cornea without clipping.
inline PoseMath::Vector3 UpperLidOffset(const HeadFrame& frame, int lidIndex, bool irisShadow, float closeWeight) {
 if (!frame.valid || !std::isfinite(closeWeight) || closeWeight <= 0.f) return {};
 const float w = std::clamp(closeWeight, 0.f, 1.f) * frame.eyeScale;
 float upMm = 0.f, fwdMm = 0.f;
 if (irisShadow) {
  upMm = -2.0f;
  fwdMm = 1.2f;
 } else {
  switch (lidIndex) {
  case 1: upMm = +0.4f; fwdMm = 0.0f; break;
  case 2: upMm = -3.7f; fwdMm = 0.8f; break;
  case 3: upMm = -5.2f; fwdMm = 1.3f; break;
  case 4: upMm = -4.2f; fwdMm = 1.3f; break;
  case 5: upMm = -0.8f; fwdMm = 0.0f; break;
  default: return {};
  }
 }
 return Add(Scale(frame.up, upMm * 0.001f * w), Scale(frame.forward, fwdMm * 0.001f * w));
}

// Lower eyelid lift (eyeLf06..08Joint / eyeRt06..08Joint have no eyelashes, avoiding clipping).
inline PoseMath::Vector3 LowerLidOffset(const HeadFrame& frame, int lidIndex, float weight) {
 if (!frame.valid || weight <= 0.f) return {};
 const float w = std::clamp(weight, 0.f, 1.f) * frame.eyeScale;
 float upMm = 0.f, fwdMm = 0.f;
 if (lidIndex == 7) {
  upMm = 2.4f;
  fwdMm = 1.0f;
 } else if (lidIndex == 6 || lidIndex == 8) {
  upMm = 1.4f;
  fwdMm = 0.6f;
 } else {
  return {};
 }
 return Add(Scale(frame.up, upMm * 0.001f * w), Scale(frame.forward, fwdMm * 0.001f * w));
}

// Worried / pleasured upturned inner brows and downturned outer brows.
inline PoseMath::Vector3 BrowOffset(const HeadFrame& frame, bool leftSide, bool browLine, int index, float weight) {
 if (!frame.valid || weight <= 0.f) return {};
 const float w = std::clamp(weight, 0.f, 1.f) * frame.eyeScale;
 float upMm = 0.f, inwardMm = 0.f;
 if (browLine) {
  switch (index) {
  case 1: upMm = 3.5f; inwardMm = 1.0f; break;
  case 2: upMm = -0.3f; inwardMm = 0.0f; break;
  case 3: upMm = -2.5f; inwardMm = 0.0f; break;
  default: return {};
  }
 } else {
  switch (index) {
  case 1: upMm = 4.5f; inwardMm = 1.5f; break;
  case 2: upMm = 2.5f; inwardMm = 0.8f; break;
  case 3: upMm = -0.5f; inwardMm = 0.0f; break;
  case 4: upMm = -2.2f; inwardMm = 0.0f; break;
  case 5: upMm = -3.8f; inwardMm = 0.0f; break;
  default: return {};
  }
 }
 const float inwardSign = leftSide ? 1.f : -1.f;
 return Add(Scale(frame.up, upMm * 0.001f * w), Scale(frame.right, inwardSign * inwardMm * 0.001f * w));
}

// Furrowed / glaring downturned inner brows and upturned outer brows (for reluctant / disgusted endurance).
inline PoseMath::Vector3 FurrowedBrowOffset(const HeadFrame& frame, bool leftSide, bool browLine, int index, float weight) {
 if (!frame.valid || weight <= 0.f) return {};
 const float w = std::clamp(weight, 0.f, 1.f) * frame.eyeScale;
 float upMm = 0.f, inwardMm = 0.f;
 if (browLine) {
  switch (index) {
  case 1: upMm = -3.0f; inwardMm = 1.6f; break;
  case 2: upMm = 0.3f; inwardMm = 0.3f; break;
  case 3: upMm = 1.6f; inwardMm = 0.0f; break;
  default: return {};
  }
 } else {
  switch (index) {
  case 1: upMm = -3.8f; inwardMm = 2.2f; break;
  case 2: upMm = -2.2f; inwardMm = 1.4f; break;
  case 3: upMm = 0.4f; inwardMm = 0.4f; break;
  case 4: upMm = 1.6f; inwardMm = 0.0f; break;
  case 5: upMm = 2.2f; inwardMm = 0.0f; break;
  default: return {};
  }
 }
 const float inwardSign = leftSide ? 1.f : -1.f;
 return Add(Scale(frame.up, upMm * 0.001f * w), Scale(frame.right, inwardSign * inwardMm * 0.001f * w));
}

inline PoseMath::Vector3 CombinedBrowOffset(
 const HeadFrame& frame,
 bool leftSide,
 bool browLine,
 int index,
 float worriedWeight,
 float furrowWeight) {
 return Add(
  BrowOffset(frame, leftSide, browLine, index, worriedWeight),
  FurrowedBrowOffset(frame, leftSide, browLine, index, furrowWeight));
}

enum class SpatialMouthRole {
 None = 0,
 UpperLip,
 LowerLip,
 Corner,
 LowerTeeth,
 Chin,
 JawHinge
};

inline std::string AsciiLower(std::string_view text) {
 std::string out;
 out.reserve(text.size());
 for (char ch : text) {
  out.push_back((ch >= 'A' && ch <= 'Z') ? static_cast<char>(ch - 'A' + 'a') : ch);
 }
 return out;
}

// Dynamically classifies any Endfield facial mouth/lip/tooth/chin bone (4-segment or 8-segment lip rigs).
inline SpatialMouthRole ClassifySpatialMouthBone(std::string_view name) {
 const std::string nl = AsciiLower(name);
 if (nl.starts_with("lip") && !nl.starts_with("lips_") && (nl.ends_with("joint") || nl.ends_with("_jnt"))) {
  if (nl.find("dn") != std::string::npos) return SpatialMouthRole::LowerLip;
  if (nl.find("up") != std::string::npos) return SpatialMouthRole::UpperLip;
  return SpatialMouthRole::Corner;
 }
 if (nl == "facemdtoothdnjoint" || nl == "facelftoothdnjoint" || nl == "facerttoothdnjoint") {
  return SpatialMouthRole::LowerTeeth;
 }
 if (nl == "facemdjawdnjoint") {
  return SpatialMouthRole::Chin;
 }
 if (nl == "jawjoint") {
  return SpatialMouthRole::JawHinge;
 }
 return SpatialMouthRole::None;
}

inline bool IsTongueBoneName(std::string_view name) {
 const std::string nl = AsciiLower(name);
 return (nl.starts_with("tonguemd") && nl.ends_with("joint")) || nl.starts_with("tongue_base_");
}

// Generalized sculpted spatial mouth displacement in Bip001_Head space.
// Guarantees exact convergence of UpperLip, LowerLip, and Corner at |signedLateralRatio| == 1.0 so corners never split.
inline PoseMath::Vector3 SculptedSpatialMouthOffset(
 const HeadFrame& frame,
 SpatialMouthRole role,
 float signedLateralRatio,
 float mouthScale,
 const MouthStageParams& params,
 float gateWeight) {
 if (!frame.valid || !std::isfinite(gateWeight) || gateWeight <= 0.f) return {};
 const float w = std::clamp(gateWeight, 0.f, 1.25f);
 const float mscale = std::clamp(std::isfinite(mouthScale) && mouthScale > 0.f ? mouthScale : frame.eyeScale, 0.70f, 1.45f);
 const float rNorm = std::isfinite(signedLateralRatio) ? std::clamp(signedLateralRatio, -1.f, 1.f) : 0.f;
 const float u = std::abs(rNorm);

 const float narrow = std::clamp(params.archNarrow, -MouthLimits::Arch, MouthLimits::Arch);
 const float innerEdge = narrow >= 0.f
  ? std::clamp(0.16f - 0.10f * narrow, 0.0f, 0.20f)
  : std::clamp(0.16f + 0.28f * (-narrow), 0.16f, 0.72f);
 const float outerEdge = narrow > 0.f
  ? std::clamp(0.98f - 0.20f * narrow, 0.55f, 0.98f)
  : 0.98f;
 const float arch = 1.f - SmoothStep(innerEdge, outerEdge, u);

 float rightMm = 0.f, upMm = 0.f, fwdMm = 0.f;
 switch (role) {
 case SpatialMouthRole::LowerLip: {
  rightMm = rNorm * params.cornerWideMm;
  upMm = params.cornerUpMm + (params.lowerCenterUpMm - params.cornerUpMm) * arch;
  fwdMm = params.cornerFwdMm + (params.lowerCenterFwdMm - params.cornerFwdMm) * arch;
  if (u > 0.04f && std::abs(params.lowerMidPinchMm) > 1e-4f) {
   const float pinch = SmoothStep(0.16f, 0.52f, u) * (1.f - SmoothStep(0.54f, 0.95f, u));
   rightMm += (rNorm >= 0.f ? -params.lowerMidPinchMm : params.lowerMidPinchMm) * pinch;
  }
  break;
 }
 case SpatialMouthRole::UpperLip:
  rightMm = rNorm * params.cornerWideMm;
  upMm = params.cornerUpMm + (params.upperCenterUpMm - params.cornerUpMm) * arch;
  fwdMm = params.cornerFwdMm + (params.upperCenterFwdMm - params.cornerFwdMm) * arch;
  break;
 case SpatialMouthRole::Corner:
  rightMm = rNorm * params.cornerWideMm;
  upMm = params.cornerUpMm;
  fwdMm = params.cornerFwdMm;
  break;
 case SpatialMouthRole::LowerTeeth:
  upMm = params.teethUpMm;
  fwdMm = params.teethFwdMm;
  break;
 case SpatialMouthRole::Chin:
  upMm = params.chinUpMm;
  fwdMm = params.chinFwdMm;
  break;
 default:
  return {};
 }

 const float k = 0.001f * mscale * w;
 return Add(
  Add(Scale(frame.right, rightMm * k), Scale(frame.up, upMm * k)),
  Scale(frame.forward, fwdMm * k));
}

inline PoseMath::Quaternion SculptedJawHingeDelta(const HeadFrame& frame, const MouthStageParams& params, float gateWeight) {
 if (!frame.valid || !std::isfinite(gateWeight) || gateWeight <= 0.f || std::abs(params.jawDeg) <= 1e-4f) return {};
 const float w = std::clamp(gateWeight, 0.f, 1.25f);
 const auto openAxis = Cross(frame.up, frame.forward);
 return AxisAngle(openAxis, params.jawDeg * DegreesToRadians * w);
}

inline float SculptedBreathFactor(const MouthStageParams& params, float climax, float clockSeconds) {
 const float amp = std::clamp(params.breathAmp, 0.f, 0.25f);
 if (amp <= 0.001f || !std::isfinite(clockSeconds)) return 1.f;
 const float c = std::clamp(std::isfinite(climax) ? climax : 0.f, 0.f, 1.f);
 const float freq = 3.6f + 2.2f * c;
 return std::clamp(1.f + amp * std::sin(clockSeconds * freq), 0.75f, 1.25f);
}

// Smooth spatial bell-curve mouth displacement in Bip001_Head space (mirrors efmi-touch-physics-liquid bake_face.py).
// signedLateralRatio is normalized horizontal coordinate in [-1, 1] (-1 = left corner, 0 = mouth center, +1 = right corner).
inline PoseMath::Vector3 SpatialMouthOffset(
 const HeadFrame& frame,
 SpatialMouthRole role,
 float signedLateralRatio,
 float mouthScale,
 float weight) {
 constexpr MouthStageParams defaultOpen{
  -7.2f, -2.2f, +1.2f, +0.5f, -1.4f, 0.0f, -0.8f, 0.8f, 0.0f, -5.6f, -1.8f, -3.2f, -1.0f, SubtleJawHingeDegrees, 0.14f
 };
 if (!frame.valid || !std::isfinite(weight) || weight <= 0.f) return {};
 return SculptedSpatialMouthOffset(frame, role, signedLateralRatio, mouthScale, defaultOpen, std::clamp(weight, 0.f, 1.f));
}

inline PoseMath::Quaternion SubtleJawHingeDelta(const HeadFrame& frame, float weight) {
 if (!frame.valid || !std::isfinite(weight) || weight <= 0.f) return {};
 const float w = std::clamp(weight, 0.f, 1.f);
 const auto openAxis = Cross(frame.up, frame.forward);
 return AxisAngle(openAxis, SubtleJawHingeDegrees * DegreesToRadians * w);
}

struct TonguePoseDelta {
 PoseMath::Vector3 positionOffset{};
 PoseMath::Quaternion headRotationDelta{};
};

// Positions the oral-cavity tongue naturally inside the open mouth (-3.8 mm down, -1.0 mm back, matching liquid),
// and when tongueWeight > 0, gently glides it forward to rest right against the inner margin of the lower lip (+3.6 mm net forward, no clipping).
inline PoseMath::Vector3 InnerLipTongueOffset(
 const HeadFrame& frame,
 float mouthScale,
 float mouthWeight,
 float tongueWeight,
 float clockSeconds = 0.f) {
 if (!frame.valid) return {};
 const float mw = std::isfinite(mouthWeight) ? std::clamp(mouthWeight, 0.f, 1.f) : 0.f;
 const float tw = std::isfinite(tongueWeight) ? std::clamp(tongueWeight, 0.f, 1.f) : 0.f;
 if (mw <= 0.001f && tw <= 0.001f) return {};

 const float mscale = std::clamp(std::isfinite(mouthScale) && mouthScale > 0.f ? mouthScale : frame.eyeScale, 0.70f, 1.45f);
 // Gate forward glide on mouth opening so the tongue never pushes into closing lips.
 const float mouthGate = SmoothStep(0.25f, 0.62f, mw);
 const float effTongue = tw * mouthGate;
 const float wave = std::isfinite(clockSeconds) ? (1.f + 0.07f * std::sin(clockSeconds * 4.5f)) : 1.f;

 const float upMm = -3.8f * mw - 1.5f * effTongue;
 const float fwdMm = -1.0f * mw + 4.6f * effTongue * wave;
 const float k = 0.001f * mscale;
 return Add(Scale(frame.up, upMm * k), Scale(frame.forward, fwdMm * k));
}

// Legacy wrapper returning subtle inner-lip tongue pose (zero harsh rotation).
inline TonguePoseDelta TongueDelta(const HeadFrame& frame, int segment, float mouthScale, float weight, float clockSeconds = 0.f) {
 TonguePoseDelta out;
 if (segment < 1 || !frame.valid || weight <= 0.f) return out;
 const float w = std::clamp(weight, 0.f, 1.f);
 out.positionOffset = InnerLipTongueOffset(frame, mouthScale, std::max(0.68f, w), w, clockSeconds);
 return out;
}

// Forward-only inner-lower-lip tongue glide layered on top of native SMC vowels (which already drop the oral tongue inside the mouth).
inline PoseMath::Vector3 SmcGlideTongueOffset(
 const HeadFrame& frame,
 float mouthScale,
 float mouthOpenGate,
 float tongueWeight,
 float clockSeconds = 0.f) {
 if (!frame.valid) return {};
 const float mw = std::isfinite(mouthOpenGate) ? std::clamp(mouthOpenGate, 0.f, 1.f) : 0.f;
 const float tw = std::isfinite(tongueWeight) ? std::clamp(tongueWeight, 0.f, 1.f) : 0.f;
 if (mw <= 0.05f || tw <= 0.001f) return {};
 const float mscale = std::clamp(std::isfinite(mouthScale) && mouthScale > 0.f ? mouthScale : frame.eyeScale, 0.70f, 1.45f);
 const float eff = tw * SmoothStep(0.20f, 0.58f, mw);
 const float wave = std::isfinite(clockSeconds) ? (1.f + 0.06f * std::sin(clockSeconds * 4.5f)) : 1.f;
 const float k = 0.001f * mscale;
 return Add(Scale(frame.up, -1.2f * eff * k), Scale(frame.forward, 4.0f * eff * wave * k));
}

// Retracts detached closed-mouth line overlay (lineJoint / line_toothJoint) backward into the head when fallback opens the mouth.
inline PoseMath::Vector3 MouthLineRetractOffset(const HeadFrame& frame, float mouthScale, float openWeight) {
 if (!frame.valid || !std::isfinite(openWeight) || openWeight <= 0.02f) return {};
 const float gate = SmoothStep(0.02f, 0.22f, std::clamp(openWeight, 0.f, 1.f));
 const float mscale = std::clamp(std::isfinite(mouthScale) && mouthScale > 0.f ? mouthScale : frame.eyeScale, 0.70f, 1.45f);
 return Scale(frame.forward, -0.0032f * mscale * gate);
}

inline bool IsMouthLineBoneName(std::string_view name) {
 const std::string nl = AsciiLower(name);
 return nl == "linejoint" || nl == "line_toothjoint";
}

enum class SmcBoneCategory {
 Other = 0,
 Eyeball,
 EyeLid,
 Brow,
 Mouth
};

inline SmcBoneCategory ClassifySmcBoneCategory(std::string_view name) {
 const std::string nl = AsciiLower(name);
 if (nl == "eyelfjoint" || nl == "eyertjoint" || nl == "l_eyeball_01_jnt" || nl == "r_eyeball_01_jnt" ||
     nl == "face_stareye_l_a_01_jnt" || nl == "face_stareye_r_a_01_jnt") {
  return SmcBoneCategory::Eyeball;
 }
 if (nl.starts_with("lip") || nl.starts_with("tonguemd") || nl.starts_with("tongue_") ||
     nl.starts_with("facemdtooth") || nl.starts_with("facelftooth") || nl.starts_with("facerttooth") ||
     nl == "facemdjawdnjoint" || nl == "jawjoint" || nl == "jawdn_01_jnt" ||
     nl == "linejoint" || nl == "line_toothjoint" ||
     nl.starts_with("facelfcheek") || nl.starts_with("facertcheek")) {
  return SmcBoneCategory::Mouth;
 }
 if (nl.starts_with("browline") || nl.starts_with("eyeline") || nl.starts_with("eye")) {
  return SmcBoneCategory::EyeLid;
 }
 if (nl.starts_with("brow") || nl.starts_with("l_brow") || nl.starts_with("r_brow")) {
  return SmcBoneCategory::Brow;
 }
 return SmcBoneCategory::Other;
}

// Endfield's SkeletalMorphCore authors rotational deltas in Maya XYZ Euler degrees (reflected to Unity's left-handed Y/Z).
// Preserves the authored neutral Euler branch so additive degree deltas compose around the exact rig axes.
inline PoseMath::Quaternion FromMayaEulerDegrees(PoseMath::Vector3 degrees) {
 constexpr float kRad = 3.14159265358979323846f / 180.f;
 const auto qz = AxisAngle({0.f, 0.f, 1.f}, -degrees.z * kRad);
 const auto qy = AxisAngle({0.f, 1.f, 0.f}, -degrees.y * kRad);
 const auto qx = AxisAngle({1.f, 0.f, 0.f}, degrees.x * kRad);
 auto q = PoseMath::Multiply(PoseMath::Multiply(qz, qy), qx);
 PoseMath::Normalize(q);
 return q;
}

inline PoseMath::Vector3 ToMayaEulerDegrees(PoseMath::Quaternion q) {
 if (!PoseMath::Normalize(q)) return {};
 constexpr float kDeg = 180.f / 3.14159265358979323846f;
 const float sinY = std::clamp(2.f * (q.w * q.y - q.x * q.z), -1.f, 1.f);
 return {
  std::atan2(2.f * (q.w * q.x + q.y * q.z), 1.f - 2.f * (q.x * q.x + q.y * q.y)) * kDeg,
  -std::asin(sinY) * kDeg,
  -std::atan2(2.f * (q.w * q.z + q.x * q.y), 1.f - 2.f * (q.y * q.y + q.z * q.z)) * kDeg
 };
}

inline PoseMath::Quaternion MayaRotationDelta(
 PoseMath::Vector3 baseEulerDeg,
 bool hasBaseEuler,
 PoseMath::Quaternion neutralRot,
 PoseMath::Vector3 deltaEulerDeg) {
 if (!PoseMath::Finite(deltaEulerDeg) || Length(deltaEulerDeg) < 1e-6f) return {};
 const PoseMath::Vector3 base = (hasBaseEuler && PoseMath::Finite(baseEulerDeg))
  ? baseEulerDeg
  : ToMayaEulerDegrees(neutralRot);
 const auto targetQ = FromMayaEulerDegrees(Add(base, deltaEulerDeg));
 const auto baseQ = FromMayaEulerDegrees(base);
 auto corr = PoseMath::Multiply(targetQ, PoseMath::Inverse(baseQ));
 PoseMath::Normalize(corr);
 return corr;
}

inline PoseMath::Vector3 AddBoundedScale(PoseMath::Vector3 baseScale, PoseMath::Vector3 deltaScale) {
 auto addAxis = [](float a, float d) {
  if (!std::isfinite(a)) a = 1.f;
  if (!std::isfinite(d) || std::abs(d) < 1e-7f) return a;
  const float sign = a < 0.f ? -1.f : 1.f;
  return sign * std::clamp(sign * (a + d), 0.01f, 4.0f);
 };
 return {
  addAxis(baseScale.x, deltaScale.x),
  addAxis(baseScale.y, deltaScale.y),
  addAxis(baseScale.z, deltaScale.z)
 };
}

struct BoneTransform {
 PoseMath::Vector3 position{};
 PoseMath::Quaternion rotation{};
 PoseMath::Vector3 scale{1, 1, 1};
};

// Retargets a calibrated Pelica mouth pose delta onto any compatible Endfield face rig.
inline BoneTransform CalibratedMouthOutput(
 const BoneTransform& current,
 const NativeMouthPoseBone& rest,
 const NativeMouthPoseBone& open,
 float mouthTravelScale,
 float weight) {
 const float w = std::clamp(weight, 0.f, 1.f);
 BoneTransform out = current;
 if (w <= 0.f) return out;
 const float scale = std::clamp(mouthTravelScale > 0.f ? mouthTravelScale : 1.f, 0.5f, 2.0f);
 const auto posDelta = Subtract(open.position, rest.position);
 out.position = Add(current.position, Scale(posDelta, scale * w));

 auto restRot = rest.rotation;
 auto openRot = open.rotation;
 auto curRot = current.rotation;
 if (PoseMath::Normalize(restRot) && PoseMath::Normalize(openRot) && PoseMath::Normalize(curRot)) {
  const auto fullDelta = PoseMath::Multiply(PoseMath::Inverse(restRot), openRot);
  const auto blendedDelta = PoseMath::Nlerp(PoseMath::Quaternion{}, fullDelta, w);
  out.rotation = PoseMath::Multiply(curRot, blendedDelta);
  PoseMath::Normalize(out.rotation);
 }

 auto ratio = [](float o, float r) {
  return (std::isfinite(o) && std::isfinite(r) && std::abs(r) > 1e-4f) ? std::clamp(o / r, 0.1f, 3.f) : 1.f;
 };
 out.scale = {
  current.scale.x * (1.f + (ratio(open.scale.x, rest.scale.x) - 1.f) * w),
  current.scale.y * (1.f + (ratio(open.scale.y, rest.scale.y) - 1.f) * w),
  current.scale.z * (1.f + (ratio(open.scale.z, rest.scale.z) - 1.f) * w)
 };
 return out;
}

} // namespace AhegaoExpression
