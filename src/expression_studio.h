#pragma once
// Included inside namespace AhegaoExpression in ahegao_expression.h.

inline constexpr int StudioSlotCount = 9;

enum class StudioField : int {
 // Global limits (0..2) & active character overrides (3..6)
 GlobalRollUpDeg = 0,
 GlobalCrossDeg = 1,
 GlobalDownDeg = 2,
 RoleRollUpDeg = 3,
 RoleCrossScale = 4,
 RoleLidCloseScale = 5,
 RoleMouthScale = 6,

 // Eyes & Brows (10..20)
 GazeUp = 10,
 GazeCross = 11,
 GazeDown = 12,
 PupilShrink = 13,
 Tremor = 14,
 EyeClose = 15,
 EyeSmile = 16,
 EyeAttack = 17,
 BrowSad = 18,
 BrowAngry = 19,
 BrowOffset = 20,

 // Native SMC / Vowel basis (30..34)
 VowelA = 30,
 VowelI = 31,
 VowelU = 32,
 VowelE = 33,
 VowelO = 34,

 // Mouth Micro-Sculpt mm (40..49)
 LowerCenterUpMm = 40,
 UpperCenterUpMm = 41,
 CornerUpMm = 42,
 CornerWideMm = 43,
 ArchNarrow = 44,
 LowerMidPinchMm = 45,
 LipsFwdMm = 46,
 TeethUpMm = 47,
 JawDeg = 48,
 BreathAmp = 49,

 // Tongue & Blush (60..64)
 TongueWeight = 60,
 TongueFwdMm = 61,
 TongueUpMm = 62,
 BlushWeight = 63,
 BlushCap = 64
};

inline constexpr const char* StudioSlotId(int slotIndex) {
 switch (slotIndex) {
 case 0: return "reluctant_stage1";
 case 1: return "reluctant_stage2";
 case 2: return "reluctant_stage3";
 case 3: return "playful_stage1";
 case 4: return "playful_stage2";
 case 5: return "playful_stage3";
 case 6: return "dazed_stage1";
 case 7: return "dazed_stage2";
 case 8: return "dazed_stage3";
 default: return "unknown";
 }
}

inline constexpr const char* StudioSlotLabelUtf8(int slotIndex) {
 switch (slotIndex) {
 case 0: return "1-1 羞憤忍耐 · 階段 1";
 case 1: return "1-2 羞憤忍耐 · 階段 2";
 case 2: return "1-3 羞憤忍耐 · 階段 3";
 case 3: return "2-1 嬌羞愉悅 · 階段 1";
 case 4: return "2-2 嬌羞愉悅 · 階段 2";
 case 5: return "2-3 嬌羞愉悅 · 階段 3";
 case 6: return "3-1 迷離沉淪 · 階段 1";
 case 7: return "3-2 迷離沉淪 · 階段 2";
 case 8: return "3-3 迷離沉淪 · 階段 3";
 default: return "未知槽位";
 }
}

namespace MouthLimits {
inline constexpr float LowerLip = 24.0f;
inline constexpr float UpperLip = 12.0f;
inline constexpr float Corner = 12.0f;
inline constexpr float Arch = 2.0f;
inline constexpr float Pinch = 8.0f;
inline constexpr float Protrusion = 8.0f;
inline constexpr float Teeth = 16.0f;
inline constexpr float Jaw = 16.0f;
}

struct StudioSlot {
 bool modified = false;
 int blushChannel = 0; // 0=臉紅, 1=噁心, 3=害羞
 float blushCap = 1.0f;
 float blush = 0.f;

 // Eyes & Brows
 float gazeUp = 0.f;
 float gazeCross = 0.f;
 float gazeDown = 0.f;
 float shrink = 0.f;
 float tremor = 0.f;
 float eyeClose = 0.f;
 float eyeSmile = 0.f;
 float eyeAttack = 0.f;
 float browSad = 0.f;
 float browAngry = 0.f;
 float browOffset = 0.f; // + = browUp, - = browDown

 // Native Vowels
 float mouthA = 0.f;
 float mouthI = 0.f;
 float mouthU = 0.f;
 float mouthE = 0.f;
 float mouthO = 0.f;

 // Mouth Micro-Sculpt (mm / deg)
 float lowerCenterUpMm = 0.f;
 float upperCenterUpMm = 0.f;
 float cornerUpMm = 0.f;
 float cornerWideMm = 0.f;
 float archNarrow = 0.f;
 float lowerMidPinchMm = 0.f;
 float lipsFwdMm = 0.f;
 float teethUpMm = 0.f;
 float jawDeg = 0.f;
 float breathAmp = 0.10f;

 // Tongue
 float tongue = 0.f;
 float tongueFwdMm = 0.f;
 float tongueUpMm = 0.f;

 bool operator==(const StudioSlot&) const = default;

 void Clamp() {
  auto fin = [](float v, float defVal = 0.f) { return std::isfinite(v) ? v : defVal; };
  blushChannel = NormalizeBlushChannel(blushChannel);
  blushCap = std::clamp(fin(blushCap, 1.f), 0.10f, 1.0f);
  blush = std::clamp(fin(blush), 0.f, 1.0f);

  gazeUp = std::clamp(fin(gazeUp), 0.f, 1.50f);
  gazeCross = std::clamp(fin(gazeCross), -0.50f, 1.50f);
  gazeDown = std::clamp(fin(gazeDown), 0.f, 1.50f);
  shrink = std::clamp(fin(shrink), 0.f, 1.20f);
  tremor = std::clamp(fin(tremor), 0.f, 1.50f);
  eyeClose = std::clamp(fin(eyeClose), 0.f, 1.0f);
  eyeSmile = std::clamp(fin(eyeSmile), 0.f, 1.0f);
  eyeAttack = std::clamp(fin(eyeAttack), 0.f, 1.0f);
  browSad = std::clamp(fin(browSad), 0.f, 1.20f);
  browAngry = std::clamp(fin(browAngry), 0.f, 1.20f);
  browOffset = std::clamp(fin(browOffset), -1.0f, 1.0f);

  mouthA = std::clamp(fin(mouthA), 0.f, 1.20f);
  mouthI = std::clamp(fin(mouthI), 0.f, 1.20f);
  mouthU = std::clamp(fin(mouthU), 0.f, 1.20f);
  mouthE = std::clamp(fin(mouthE), 0.f, 1.20f);
  mouthO = std::clamp(fin(mouthO), 0.f, 1.20f);

  lowerCenterUpMm = std::clamp(fin(lowerCenterUpMm), -MouthLimits::LowerLip, MouthLimits::LowerLip);
  upperCenterUpMm = std::clamp(fin(upperCenterUpMm), -MouthLimits::UpperLip, MouthLimits::UpperLip);
  cornerUpMm = std::clamp(fin(cornerUpMm), -MouthLimits::Corner, MouthLimits::Corner);
  cornerWideMm = std::clamp(fin(cornerWideMm), -MouthLimits::Corner, MouthLimits::Corner);
  archNarrow = std::clamp(fin(archNarrow), -MouthLimits::Arch, MouthLimits::Arch);
  lowerMidPinchMm = std::clamp(fin(lowerMidPinchMm), -MouthLimits::Pinch, MouthLimits::Pinch);
  lipsFwdMm = std::clamp(fin(lipsFwdMm), -MouthLimits::Protrusion, MouthLimits::Protrusion);
  teethUpMm = std::clamp(fin(teethUpMm), -MouthLimits::Teeth, MouthLimits::Teeth);
  jawDeg = std::clamp(fin(jawDeg), -MouthLimits::Jaw, MouthLimits::Jaw);
  breathAmp = std::clamp(fin(breathAmp, 0.10f), 0.f, 0.50f);

  tongue = std::clamp(fin(tongue), 0.f, 1.50f);
  tongueFwdMm = std::clamp(fin(tongueFwdMm), -4.0f, 6.0f);
  tongueUpMm = std::clamp(fin(tongueUpMm), -5.0f, 4.0f);
 }
};

struct StudioCharacterOverride {
 std::string characterId;
 std::string characterName;
 bool enabled = true;
 float maxRollUpDeg = 6.9f;
 float crossScale = 1.0f;
 float lidCloseScale = 1.0f;
 float mouthScale = 1.0f;
};

struct StudioState {
 bool previewEnabled = false;
 int activeSlot = 0; // 0..8
 float globalMaxRollUpDeg = 6.9f;
 float globalMaxCrossDeg = 4.2f;
 float globalMaxDownDeg = 6.8f;
 std::array<StudioSlot, StudioSlotCount> slots{};
 std::vector<StudioCharacterOverride> characterOverrides;
 StudioSlot clipboard{};
 bool hasClipboard = false;
 std::string savedPath;

 const StudioCharacterOverride* FindRoleOverride(std::string_view charId) const {
  if (charId.empty()) return nullptr;
  for (const auto& o : characterOverrides) {
   if (o.characterId == charId) return &o;
  }
  return nullptr;
 }

 StudioCharacterOverride* FindRoleOverrideMut(std::string_view charId) {
  if (charId.empty()) return nullptr;
  for (auto& o : characterOverrides) {
   if (o.characterId == charId) return &o;
  }
  return nullptr;
 }
};

// Synthesizes a clean bone-space sculpted mouth from Vowel weights (A/I/U/E/O) + microMouth so non-SMC rigs respond identically to SMC rigs.
inline MouthStageParams SynthesizeFallbackMouth(const NativeMorphWeights& rawVowels, const MouthStageParams& micro) {
 const auto v = NormalizeSmcVowels(rawVowels);
 MouthStageParams out{};
 // Basis A: wide climax open mouth
 out.lowerCenterUpMm += -6.8f * v.mouthA - 2.4f * v.mouthI - 3.6f * v.mouthU - 4.4f * v.mouthE - 6.6f * v.mouthO;
 out.lowerCenterFwdMm += -1.8f * v.mouthA - 0.6f * v.mouthI - 0.5f * v.mouthU - 1.2f * v.mouthE - 1.4f * v.mouthO;
 out.upperCenterUpMm += +1.2f * v.mouthA + 1.8f * v.mouthI + 0.6f * v.mouthU + 1.5f * v.mouthE + 1.5f * v.mouthO;
 out.upperCenterFwdMm += +0.3f * v.mouthA + 0.3f * v.mouthI + 0.4f * v.mouthU + 0.3f * v.mouthE + 0.6f * v.mouthO;
 out.cornerUpMm += +0.0f * v.mouthA + 0.0f * v.mouthI - 0.2f * v.mouthU - 0.1f * v.mouthE - 0.4f * v.mouthO;
 out.cornerWideMm += +0.2f * v.mouthA + 1.0f * v.mouthI - 1.2f * v.mouthU + 1.4f * v.mouthE - 1.2f * v.mouthO;
 out.cornerFwdMm += -0.4f * v.mouthA - 0.5f * v.mouthI + 0.2f * v.mouthU - 0.4f * v.mouthE + 0.3f * v.mouthO;
 out.lowerMidPinchMm += +0.3f * v.mouthA + 0.0f * v.mouthI + 0.5f * v.mouthU + 0.2f * v.mouthE + 0.8f * v.mouthO;
 out.archNarrow += +0.0f * v.mouthA - 0.05f * v.mouthI + 0.45f * v.mouthU + 0.0f * v.mouthE + 0.45f * v.mouthO;
 out.teethUpMm += -5.4f * v.mouthA - 0.5f * v.mouthI - 3.4f * v.mouthU - 3.6f * v.mouthE - 5.6f * v.mouthO;
 out.teethFwdMm += -1.6f * v.mouthA - 0.2f * v.mouthI - 1.0f * v.mouthU - 1.2f * v.mouthE - 1.7f * v.mouthO;
 out.chinUpMm += -3.0f * v.mouthA - 0.6f * v.mouthI - 1.7f * v.mouthU - 1.9f * v.mouthE - 3.0f * v.mouthO;
 out.chinFwdMm += -0.9f * v.mouthA - 0.2f * v.mouthI - 0.5f * v.mouthU - 0.6f * v.mouthE - 0.9f * v.mouthO;
 out.jawDeg += +2.0f * v.mouthA + 0.3f * v.mouthI + 1.1f * v.mouthU + 1.3f * v.mouthE + 2.0f * v.mouthO;

 // Layer micro-sculpt parameters directly on top.
 out.lowerCenterUpMm += micro.lowerCenterUpMm;
 out.lowerCenterFwdMm += micro.lowerCenterFwdMm;
 out.upperCenterUpMm += micro.upperCenterUpMm;
 out.upperCenterFwdMm += micro.upperCenterFwdMm;
 out.cornerUpMm += micro.cornerUpMm;
 out.cornerWideMm += micro.cornerWideMm;
 out.cornerFwdMm += micro.cornerFwdMm;
 out.lowerMidPinchMm += micro.lowerMidPinchMm;
 out.archNarrow = std::clamp(out.archNarrow + micro.archNarrow, -MouthLimits::Arch, MouthLimits::Arch);
 out.teethUpMm += micro.teethUpMm;
 out.teethFwdMm += micro.teethFwdMm;
 out.chinUpMm += micro.chinUpMm - 0.35f * std::min(0.f, micro.lowerCenterUpMm);
 out.chinFwdMm += micro.chinFwdMm;
 out.jawDeg += micro.jawDeg;
 out.breathAmp = micro.breathAmp;
 return out;
}

inline StudioSlot MakeStudioSlotFromPresetSpec(const PresetStageSpec& spec, int blushCh, float blushCapVal) {
 StudioSlot s{};
 s.modified = false;
 s.blushChannel = NormalizeBlushChannel(blushCh);
 s.blushCap = blushCapVal;
 s.blush = spec.blush;

 s.gazeUp = spec.gazeUp;
 s.gazeCross = spec.gazeCross;
 s.gazeDown = spec.gazeDown;
 s.shrink = spec.shrink;
 s.tremor = spec.tremor;
 s.eyeClose = std::max(spec.upperLidClose, spec.native.eyeClose);
 s.eyeSmile = spec.native.eyeSmile > 0.001f ? spec.native.eyeSmile : spec.lowerLid * 0.6f;
 s.eyeAttack = spec.native.eyeAttack;
 s.browSad = std::max(spec.brows, spec.native.browSad);
 s.browAngry = std::max(spec.browFurrow, spec.native.browAngry);
 s.browOffset = spec.native.browUp - spec.native.browDown;

 s.mouthA = spec.native.mouthA;
 s.mouthI = spec.native.mouthI;
 s.mouthU = spec.native.mouthU;
 s.mouthE = spec.native.mouthE;
 s.mouthO = spec.native.mouthO;

 s.lowerCenterUpMm = spec.microMouth.lowerCenterUpMm;
 s.upperCenterUpMm = spec.microMouth.upperCenterUpMm;
 s.cornerUpMm = spec.microMouth.cornerUpMm;
 s.cornerWideMm = spec.microMouth.cornerWideMm;
 s.archNarrow = spec.microMouth.archNarrow;
 s.lowerMidPinchMm = spec.microMouth.lowerMidPinchMm;
 s.lipsFwdMm = spec.microMouth.lowerCenterFwdMm;
 s.teethUpMm = spec.microMouth.teethUpMm;
 s.jawDeg = spec.microMouth.jawDeg;
 s.breathAmp = spec.microMouth.breathAmp;

 s.tongue = spec.tongue;
 s.tongueFwdMm = 0.f;
 s.tongueUpMm = 0.f;
 s.Clamp();
 return s;
}

inline constexpr StudioSlot DazedDefaults[] = {
  { // 3-1
   .blushChannel = 3,
   .blushCap = 1.0f,
   .blush = 0.48f,
   .gazeCross = 0.08f,
   .gazeDown = 0.72f,
   .eyeClose = 0.36f,
   .eyeSmile = 0.32f,
   .browSad = 0.44f,
   .mouthE = 0.96f,
   .lowerCenterUpMm = -1.8f,
   .cornerUpMm = 0.8f,
   .cornerWideMm = 1.7f,
   .archNarrow = -0.5f,
   .lowerMidPinchMm = -1.2f,
   .lipsFwdMm = 0.1f,
   .jawDeg = 0.4f,
   .breathAmp = 0.12f,
   .tongue = 0.18f
  },
  { // 3-2
   .blushChannel = 3,
   .blushCap = 1.0f,
   .blush = 0.8f,
   .gazeUp = 0.53f,
   .gazeCross = 0.67f,
   .shrink = 0.16f,
   .tremor = 0.38f,
   .eyeClose = 0.36f,
   .eyeSmile = 0.54f,
   .browSad = 0.96f,
   .mouthO = 0.64f,
   .lowerCenterUpMm = -0.3f,
   .upperCenterUpMm = 0.4f,
   .cornerUpMm = -0.6f,
   .cornerWideMm = -1.6f,
   .archNarrow = -0.08f,
   .lowerMidPinchMm = -0.7f,
   .breathAmp = 0.14f,
   .tongue = 0.22f
  },
  { // 3-3
   .blushChannel = 3,
   .blushCap = 1.0f,
   .blush = 1.0f,
   .gazeUp = 0.96f,
   .gazeCross = 0.4f,
   .shrink = 0.32f,
   .tremor = 0.88f,
   .eyeClose = 0.25f,
   .eyeSmile = 0.44f,
   .browSad = 1.0f,
   .mouthI = 1.16f,
   .breathAmp = 0.16f,
   .tongue = 1.0f
  }
};

inline constexpr bool IsBakedStudioDefaultSlot(int slotIndex) {
 return slotIndex == 0 || slotIndex == 1 || slotIndex == 4 || (slotIndex >= 6 && slotIndex <= 8);
}

inline StudioSlot MakeDefaultStudioSlot(int slotIndex) {
 if (slotIndex == 0) {
  StudioSlot slot{};
  slot.blushChannel = 1; slot.blushCap = 0.5f; slot.blush = 0.28f;
  slot.gazeUp = 0.12f; slot.gazeCross = 0.06f; slot.gazeDown = 0.f;
  slot.shrink = 0.42f; slot.tremor = 0.f;
  slot.eyeClose = 0.16f; slot.eyeSmile = 0.12f; slot.eyeAttack = 0.58f;
  slot.browSad = 0.f; slot.browAngry = 0.86f; slot.browOffset = -0.36f;
  slot.lowerCenterUpMm = -0.3f; slot.upperCenterUpMm = -0.4f;
  slot.cornerUpMm = -1.4f; slot.cornerWideMm = -0.6f;
  slot.archNarrow = 0.f; slot.lowerMidPinchMm = 0.2f;
  slot.lipsFwdMm = 0.f; slot.teethUpMm = 0.f; slot.jawDeg = 0.f; slot.breathAmp = 0.08f;
  slot.tongue = 0.f; slot.tongueFwdMm = 0.f; slot.tongueUpMm = 0.f;
  return slot;
 }
 if (slotIndex == 1) {
  StudioSlot slot{};
  slot.blushChannel = 1; slot.blushCap = 0.5f; slot.blush = 0.4f;
  slot.gazeUp = 0.18f; slot.gazeCross = 0.08f; slot.gazeDown = 0.f;
  slot.shrink = 0.28f; slot.tremor = 0.2f;
  slot.eyeClose = 0.14f; slot.eyeSmile = 0.08f; slot.eyeAttack = 0.68f;
  slot.browSad = 0.f; slot.browAngry = 0.95f; slot.browOffset = -0.46f;
  slot.lowerCenterUpMm = -4.3f; slot.upperCenterUpMm = 1.0f;
  slot.cornerUpMm = -0.1f; slot.cornerWideMm = -5.1f;
  slot.archNarrow = -0.04f; slot.lowerMidPinchMm = -2.6f;
  slot.lipsFwdMm = -1.0f; slot.teethUpMm = -5.3f; slot.jawDeg = -0.5f; slot.breathAmp = 0.f;
  slot.tongue = 0.f; slot.tongueFwdMm = -0.2f; slot.tongueUpMm = 0.f;
  return slot;
 }
 if (slotIndex == 4) {
  StudioSlot slot{};
  slot.blushChannel=0;slot.blushCap=1.f;slot.blush=.74f;
  slot.gazeUp=.14f;slot.gazeCross=.1f;slot.tremor=.18f;
  slot.eyeClose=.1f;slot.eyeSmile=.54f;slot.browSad=.48f;slot.browOffset=.22f;
  slot.mouthA=.59f;slot.mouthE=.15f;
  slot.lowerCenterUpMm=-.6f;slot.upperCenterUpMm=.2f;slot.cornerUpMm=1.8f;
  slot.cornerWideMm=2.f;slot.archNarrow=-.7f;slot.lowerMidPinchMm=-1.9f;
  slot.lipsFwdMm=-1.6f;slot.teethUpMm=-.9f;slot.jawDeg=0.f;slot.breathAmp=.12f;
  slot.tongue=.12f;
  return slot;
 }
 if (slotIndex >= 6 && slotIndex <= 8) return DazedDefaults[slotIndex - 6];
 if (slotIndex >= 0 && slotIndex < 6) {
  const int preset = (slotIndex / 3) + 1;
  const int stage = (slotIndex % 3) + 1;
  const int blushCh = preset == 1 ? 1 : (preset == 2 ? 0 : 3);
  const float blushCapVal = preset == 1 ? 0.50f : 1.0f;
  return MakeStudioSlotFromPresetSpec(SculptedPresetStageSpec(preset, stage), blushCh, blushCapVal);
 }
 return {};
}

inline StudioState MakeDefaultStudioState() {
 StudioState st{};
 st.globalMaxRollUpDeg = EyeRollUpDegrees;
 st.globalMaxCrossDeg = EyeCrossInwardDegrees;
 st.globalMaxDownDeg = EyeDazedDownDegrees;
 for (int i = 0; i < StudioSlotCount; ++i) {
  st.slots[static_cast<size_t>(i)] = MakeDefaultStudioSlot(i);
 }
 return st;
}

inline PresetStageSpec BuildSpecFromStudioSlot(const StudioSlot& slot, int slotIndex) {
 // If untouched non-baked sculpted slot, return exact stock SculptedPresetStageSpec for 100% baseline fidelity.
 if (!slot.modified && !IsBakedStudioDefaultSlot(slotIndex) && slotIndex >= 0 && slotIndex < 6) {
  return SculptedPresetStageSpec((slotIndex / 3) + 1, (slotIndex % 3) + 1);
 }
 PresetStageSpec spec{};
 spec.gazeUp = slot.gazeUp;
 spec.gazeCross = slot.gazeCross;
 spec.gazeDown = slot.gazeDown;
 spec.shrink = slot.shrink;
 spec.tremor = slot.tremor;
 spec.brows = slot.browSad;
 spec.browFurrow = slot.browAngry;
 spec.upperLidClose = slot.eyeClose;
 spec.lowerLid = std::clamp(std::max(slot.eyeSmile * 1.35f, slot.browSad * 0.75f + slot.eyeAttack * 0.55f), 0.f, 1.0f);
 spec.tongue = slot.tongue;
 spec.blush = std::min(slot.blush, slot.blushCap);

 spec.native.mouthA = slot.mouthA;
 spec.native.mouthI = slot.mouthI;
 spec.native.mouthU = slot.mouthU;
 spec.native.mouthE = slot.mouthE;
 spec.native.mouthO = slot.mouthO;
 spec.native.eyeClose = slot.eyeClose;
 spec.native.eyeSmile = slot.eyeSmile;
 spec.native.eyeAttack = slot.eyeAttack;
 spec.native.browAngry = slot.browAngry;
 spec.native.browSad = slot.browSad;
 spec.native.browUp = std::max(0.f, slot.browOffset);
 spec.native.browDown = std::max(0.f, -slot.browOffset);

 spec.microMouth.lowerCenterUpMm = slot.lowerCenterUpMm;
 spec.microMouth.lowerCenterFwdMm = slot.lipsFwdMm;
 spec.microMouth.upperCenterUpMm = slot.upperCenterUpMm;
 spec.microMouth.upperCenterFwdMm = slot.lipsFwdMm;
 spec.microMouth.cornerUpMm = slot.cornerUpMm;
 spec.microMouth.cornerWideMm = slot.cornerWideMm;
 spec.microMouth.cornerFwdMm = slot.lipsFwdMm * 0.5f;
 spec.microMouth.lowerMidPinchMm = slot.lowerMidPinchMm;
 spec.microMouth.archNarrow = slot.archNarrow;
 spec.microMouth.teethUpMm = slot.teethUpMm;
 spec.microMouth.teethFwdMm = slot.lipsFwdMm * 0.3f;
 spec.microMouth.chinUpMm = 0.f;
 spec.microMouth.chinFwdMm = 0.f;
 spec.microMouth.jawDeg = slot.jawDeg;
 spec.microMouth.breathAmp = slot.breathAmp;

 spec.mouth = SynthesizeFallbackMouth(spec.native, spec.microMouth);
 return spec;
}

inline PresetStageSpec GetPresetStageSpec(int preset, int stage) {
 if (preset >= 1 && preset <= 3) {
  const int idx = (preset - 1) * 3 + (std::clamp(stage, 1, 3) - 1);
  if (IsBakedStudioDefaultSlot(idx)) return BuildSpecFromStudioSlot(MakeDefaultStudioSlot(idx), idx);
 }
 return SculptedPresetStageSpec(preset, stage);
}

inline float ReadStudioSlotField(const StudioSlot& s, StudioField f) {
 switch (f) {
 case StudioField::GazeUp: return s.gazeUp;
 case StudioField::GazeCross: return s.gazeCross;
 case StudioField::GazeDown: return s.gazeDown;
 case StudioField::PupilShrink: return s.shrink;
 case StudioField::Tremor: return s.tremor;
 case StudioField::EyeClose: return s.eyeClose;
 case StudioField::EyeSmile: return s.eyeSmile;
 case StudioField::EyeAttack: return s.eyeAttack;
 case StudioField::BrowSad: return s.browSad;
 case StudioField::BrowAngry: return s.browAngry;
 case StudioField::BrowOffset: return s.browOffset;
 case StudioField::VowelA: return s.mouthA;
 case StudioField::VowelI: return s.mouthI;
 case StudioField::VowelU: return s.mouthU;
 case StudioField::VowelE: return s.mouthE;
 case StudioField::VowelO: return s.mouthO;
 case StudioField::LowerCenterUpMm: return s.lowerCenterUpMm;
 case StudioField::UpperCenterUpMm: return s.upperCenterUpMm;
 case StudioField::CornerUpMm: return s.cornerUpMm;
 case StudioField::CornerWideMm: return s.cornerWideMm;
 case StudioField::ArchNarrow: return s.archNarrow;
 case StudioField::LowerMidPinchMm: return s.lowerMidPinchMm;
 case StudioField::LipsFwdMm: return s.lipsFwdMm;
 case StudioField::TeethUpMm: return s.teethUpMm;
 case StudioField::JawDeg: return s.jawDeg;
 case StudioField::BreathAmp: return s.breathAmp;
 case StudioField::TongueWeight: return s.tongue;
 case StudioField::TongueFwdMm: return s.tongueFwdMm;
 case StudioField::TongueUpMm: return s.tongueUpMm;
 case StudioField::BlushWeight: return s.blush;
 case StudioField::BlushCap: return s.blushCap;
 default: return 0.f;
 }
}

inline void WriteStudioSlotField(StudioSlot& s, StudioField f, float val) {
 switch (f) {
 case StudioField::GazeUp: s.gazeUp = val; break;
 case StudioField::GazeCross: s.gazeCross = val; break;
 case StudioField::GazeDown: s.gazeDown = val; break;
 case StudioField::PupilShrink: s.shrink = val; break;
 case StudioField::Tremor: s.tremor = val; break;
 case StudioField::EyeClose: s.eyeClose = val; break;
 case StudioField::EyeSmile: s.eyeSmile = val; break;
 case StudioField::EyeAttack: s.eyeAttack = val; break;
 case StudioField::BrowSad: s.browSad = val; break;
 case StudioField::BrowAngry: s.browAngry = val; break;
 case StudioField::BrowOffset: s.browOffset = val; break;
 case StudioField::VowelA: s.mouthA = val; break;
 case StudioField::VowelI: s.mouthI = val; break;
 case StudioField::VowelU: s.mouthU = val; break;
 case StudioField::VowelE: s.mouthE = val; break;
 case StudioField::VowelO: s.mouthO = val; break;
 case StudioField::LowerCenterUpMm: s.lowerCenterUpMm = val; break;
 case StudioField::UpperCenterUpMm: s.upperCenterUpMm = val; break;
 case StudioField::CornerUpMm: s.cornerUpMm = val; break;
 case StudioField::CornerWideMm: s.cornerWideMm = val; break;
 case StudioField::ArchNarrow: s.archNarrow = val; break;
 case StudioField::LowerMidPinchMm: s.lowerMidPinchMm = val; break;
 case StudioField::LipsFwdMm: s.lipsFwdMm = val; break;
 case StudioField::TeethUpMm: s.teethUpMm = val; break;
 case StudioField::JawDeg: s.jawDeg = val; break;
 case StudioField::BreathAmp: s.breathAmp = val; break;
 case StudioField::TongueWeight: s.tongue = val; break;
 case StudioField::TongueFwdMm: s.tongueFwdMm = val; break;
 case StudioField::TongueUpMm: s.tongueUpMm = val; break;
 case StudioField::BlushWeight: s.blush = val; break;
 case StudioField::BlushCap: s.blushCap = val; break;
 default: return;
 }
 s.modified = true;
 s.Clamp();
}
