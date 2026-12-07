// Multi-channel facial expression layer (adapted from efmi-touch-physics-liquid FaceAddon, minus Heart Iris).
// Enforces strict priority: MouthAttachment > EaiExpression > Arknights default expression.
// Included inside diagnostic.cpp's anonymous namespace so it shares IL2CPP helpers and state.

struct AhegaoTrackedBone {
 void* bone = nullptr;
 PoseMath::Quaternion parentFromHead{};
 PoseMath::Vector3 basePos{}, writtenPos{};
 PoseMath::Quaternion baseRot{}, writtenRot{};
 PoseMath::Vector3 baseScale{1, 1, 1}, writtenScale{1, 1, 1};
 bool moved = false, rotated = false, scaled = false;
};

#include "smc_expression_driver.inc"

struct AhegaoRuntime {
 using TrackedBone = AhegaoTrackedBone;

 AhegaoExpression::Settings settings{.autoLink=true, .climaxPreset=static_cast<int>(AhegaoExpression::ClimaxPreset::DazedEcstasy)};
 AhegaoExpression::StudioState studio = AhegaoExpression::MakeDefaultStudioState();
 bool enabled = true;
 bool mouthYielded = false;
 bool holdCaptured = false;
 AhegaoExpression::BlendWeights weights{};
 std::string status = "請先連接遊戲入口";
 std::string identity;
 std::unique_ptr<Pins> pins;
 void* model = nullptr;
 void* root = nullptr;
 void* head = nullptr;
 AhegaoExpression::HeadFrame autoBaseFrame{};
 AhegaoExpression::HeadFrame frame{};
 float baseMouthTravelScale = 1.f;
 float mouthTravelScale = 1.f;
 ULONGLONG lastScan = 0;

 struct EyeBone {
  TrackedBone state;
  PoseMath::Quaternion restRot{};
  PoseMath::Quaternion holdRot{};
  bool left = true;
 };
 struct UpperLidBone { TrackedBone state; int index = 0; bool irisShadow = false; };
 struct LidBone { TrackedBone state; int index = 0; };
 struct BrowBone { TrackedBone state; bool left = true, line = false; int index = 0; };
 struct MouthBone {
  TrackedBone state;
  AhegaoExpression::SpatialMouthRole role = AhegaoExpression::SpatialMouthRole::None;
  float lateralRatio = 0.f;
 };
 struct BlushSlot {
  void* renderer = nullptr;
  int matIndex = 0;
  bool hasIndexProp = false;
  bool isFaceMesh = false;
  bool hasEmotionAtlas = false;
  float defaultBlend = 0.f;
  float defaultIndex = 0.f;
  float prevBlend = 0.f;
  float prevIndex = 0.f;
  bool hadBlock = false;
  bool wrote = false;
 };

 std::set<void*> headBoneSet;
 SmcCharacterBinding smc{};

 std::vector<EyeBone> eyes;
 std::vector<TrackedBone> highlights;
 std::vector<TrackedBone> pupils;
 std::vector<UpperLidBone> upperLids;
 std::vector<LidBone> lowerLids;
 std::vector<BrowBone> brows;
 std::vector<MouthBone> calibratedMouth;
 TrackedBone jawHinge{};
 TrackedBone fallbackJaw{};
 std::vector<TrackedBone> tongues;

 void* mpb = nullptr;
 int propEmotionBlend = 0;
 int propEmotionIndex = 0;
 std::vector<BlushSlot> blushSlots;
} ahegao;

void __fastcall SmcExpressionDetour(void* instance, float dt, void* method) {
 if (smcHook.next) smcHook.next(instance, dt, method);
 if (!active.load() || !instance) return;
 std::unique_lock lock(gate, std::try_to_lock);
 if (!lock.owns_lock() || !active.load() || !unityThread || unityThread != GetCurrentThreadId()) return;
 if (!ahegao.pins || !Living(ahegao.head) || ahegao.headBoneSet.empty()) return;
 if (!ahegao.smc.core) {
  if (CountSmcBoneOverlap(instance, ahegao.headBoneSet) >= 3) {
   ahegao.smc.core = ahegao.pins->Keep(instance);
   if (ahegao.smc.core) TryBindSmcCoreData(ahegao.smc, *ahegao.pins, ahegao.identity);
  }
 } else if (ahegao.smc.core == instance && !ahegao.smc.ready) {
  TryBindSmcCoreData(ahegao.smc, *ahegao.pins, ahegao.identity);
 }
}

void StopSmcExpressionHook() {
 if (host && host->hooks && smcHook.handle) {
  host->hooks->disable(host->hooks->context, smcHook.handle);
 }
 smcHook = {};
}

bool InstallSmcExpressionHook() {
 if (smcHook.ready) return true;
 StopSmcExpressionHook();
 if (!runtime || !host || !host->hooks || !host->hooks->create) return false;
 const char* assemblies[]{game, "Assembly-CSharp.dll"};
 const char* spaces[]{"Beyond.Gameplay.View.SkeletalMorph", "Beyond.Gameplay.View", "Beyond.Gameplay.Core"};
 for (const char* ns : spaces) {
  for (const char* asmName : assemblies) {
   BE_MethodDescriptorV1 spec{asmName, ns, "SkeletalMorphCore", "Update", "System.Single", "System.Void", 1};
   BE_ResolvedMethodV1 resolved{};
   if (runtime->resolve_method(runtime->context, &spec, &resolved) != BE_Result_Ok || !resolved.method_pointer) continue;
   const auto res = host->hooks->create(
    host->hooks->context,
    id,
    resolved.method_pointer,
    reinterpret_cast<void*>(&SmcExpressionDetour),
    reinterpret_cast<void**>(&smcHook.next),
    &smcHook.handle);
   if (res == BE_Result_Ok && smcHook.handle && smcHook.next) {
    smcHook.ready = true;
    Log(std::string("Expression SMC hook SkeletalMorphCore.Update=ready ns=") + ns + " assembly=" + asmName);
    return true;
   }
   if (smcHook.handle) host->hooks->disable(host->hooks->context, smcHook.handle);
   smcHook = {};
  }
 }
 Log("Expression SMC hook unavailable; retaining upgraded bone-space driver");
 return false;
}

bool MouthAttachmentOwnsMouth() {
 return mouthContact.target == MouthContact::Attachment::Mouth &&
  (mouthContact.following || mouthContact.lips.touching || mouthContact.lips.opening >= 0.002f || mouthContact.wrote);
}

bool SameExpressionPos(PoseMath::Vector3 a, PoseMath::Vector3 b) {
 return std::abs(a.x - b.x) < 2e-5f && std::abs(a.y - b.y) < 2e-5f && std::abs(a.z - b.z) < 2e-5f;
}

bool SameExpressionRot(const PoseMath::Quaternion& a, const PoseMath::Quaternion& b) {
 const float minus = (a.x - b.x) * (a.x - b.x) + (a.y - b.y) * (a.y - b.y) + (a.z - b.z) * (a.z - b.z) + (a.w - b.w) * (a.w - b.w);
 const float plus = (a.x + b.x) * (a.x + b.x) + (a.y + b.y) * (a.y + b.y) + (a.z + b.z) * (a.z + b.z) + (a.w + b.w) * (a.w + b.w);
 return minus < 1e-7f || plus < 1e-7f;
}

bool BlushRuntimeAvailable() {
 return runtime && runtime->object_new && runtime->string_new &&
  rendererClass.type_object && mpbClass.class_info &&
  methods[Components].resolved.method_info &&
  methods[Length].resolved.method_info &&
  methods[Item].resolved.method_info &&
  methods[ShaderPropertyToId].resolved.method_info &&
  methods[RendererSharedMaterials].resolved.method_info &&
  methods[MaterialHasProperty].resolved.method_info &&
  methods[MpbCtor].resolved.method_info &&
  methods[MpbSetFloat].resolved.method_info &&
  ((methods[RendererGetPropertyBlockIdx].resolved.method_info && methods[RendererSetPropertyBlockIdx].resolved.method_info) ||
   (methods[RendererGetPropertyBlockAll].resolved.method_info && methods[RendererSetPropertyBlockAll].resolved.method_info));
}

int ShaderPropId(const char* name) {
 if (!runtime || !runtime->string_new || !methods[ShaderPropertyToId].resolved.method_info) return 0;
 void* managedStr = runtime->string_new(runtime->context, name);
 if (!managedStr) return 0;
 void* args[]{managedStr};
 int propId = 0;
 return Value(ShaderPropertyToId, nullptr, propId, args) ? propId : 0;
}

// Resolves a bone's position in Bip001_Head space and the rotation from Bip001_Head space into the bone's immediate parent space.
// Handles direct Bip001_Head children as well as intermediate containers (face_Head, Face_Head, head_mid_jnt, head_dn_jnt, etc.).
bool ResolveBoneHeadSpace(void* bone, void* head, PoseMath::Vector3& outPosInHead, PoseMath::Quaternion& outParentFromHead) {
 outPosInHead = {};
 outParentFromHead = {};
 if (!Living(bone) || !Living(head) || !Value(LocalPosition, bone, outPosInHead) || !PoseMath::Finite(outPosInHead)) return false;
 PoseMath::Quaternion parentToHead{};
 const bool canReadScale = methods[LocalScale].resolved.method_info != nullptr;
 void* cur = Call(Parent, bone);
 int steps = 0;
 while (cur && cur != head && steps < 8) {
  if (!Living(cur)) return false;
  PoseMath::Vector3 lp{}, ls{1.f, 1.f, 1.f};
  PoseMath::Quaternion lr{};
  if (!Value(LocalPosition, cur, lp) || !PoseMath::Finite(lp) || !Rotation(cur, lr)) return false;
  if (canReadScale && Value(LocalScale, cur, ls) && PoseMath::Finite(ls)) {
   outPosInHead = {outPosInHead.x * ls.x, outPosInHead.y * ls.y, outPosInHead.z * ls.z};
  }
  outPosInHead = AhegaoExpression::Add(lp, PoseMath::Rotate(lr, outPosInHead));
  parentToHead = PoseMath::Multiply(lr, parentToHead);
  PoseMath::Normalize(parentToHead);
  cur = Call(Parent, cur);
  ++steps;
 }
 if (cur != head) return false;
 outParentFromHead = PoseMath::Inverse(parentToHead);
 PoseMath::Normalize(outParentFromHead);
 return true;
}

void RestoreAhegaoBone(AhegaoRuntime::TrackedBone& bone) {
 if (!bone.moved && !bone.rotated && !bone.scaled) return;
 if (Living(bone.bone)) {
  PoseMath::Vector3 currentPos{};
  PoseMath::Quaternion currentRot{};
  if (bone.moved && Value(LocalPosition, bone.bone, currentPos) && SameExpressionPos(currentPos, bone.writtenPos)) {
   void* args[]{&bone.basePos};
   Call(SetLocalPosition, bone.bone, args);
  }
  if (bone.rotated && Rotation(bone.bone, currentRot) && SameExpressionRot(currentRot, bone.writtenRot)) {
   WriteRotation(bone.bone, bone.baseRot);
  }
  if (bone.scaled && methods[LocalScale].resolved.method_info && methods[SetLocalScale].resolved.method_info &&
      Value(LocalScale, bone.bone, currentPos) && SameExpressionPos(currentPos, bone.writtenScale)) {
   void* args[]{&bone.baseScale};
   Call(SetLocalScale, bone.bone, args);
  }
 }
 bone.moved = bone.rotated = bone.scaled = false;
}

void RestoreAhegaoBlush() {
 if (ahegao.blushSlots.empty()) return;
 const bool hasIdxApi = methods[RendererGetPropertyBlockIdx].resolved.method_info && methods[RendererSetPropertyBlockIdx].resolved.method_info;
 const bool hasAllApi = methods[RendererGetPropertyBlockAll].resolved.method_info && methods[RendererSetPropertyBlockAll].resolved.method_info;
 for (auto& slot : ahegao.blushSlots) {
  if (!slot.wrote) continue;
  slot.wrote = false;
  if (!Living(slot.renderer)) continue;
  if (!slot.hadBlock) {
   void* nullBlock = nullptr;
   if (hasIdxApi) {
    void* idxArgs[]{nullBlock, &slot.matIndex};
    Call(RendererSetPropertyBlockIdx, slot.renderer, idxArgs);
   }
   if (hasAllApi) {
    void* allArgs[]{nullBlock};
    Call(RendererSetPropertyBlockAll, slot.renderer, allArgs);
   }
  } else if (ahegao.mpb) {
   if (hasIdxApi) {
    void* getArgs[]{ahegao.mpb, &slot.matIndex};
    Call(RendererGetPropertyBlockIdx, slot.renderer, getArgs);
    void* setBlend[]{&ahegao.propEmotionBlend, &slot.prevBlend};
    Call(MpbSetFloat, ahegao.mpb, setBlend);
    if (slot.hasIndexProp && ahegao.propEmotionIndex != 0) {
     void* setIdx[]{&ahegao.propEmotionIndex, &slot.prevIndex};
     Call(MpbSetFloat, ahegao.mpb, setIdx);
    }
    void* setArgs[]{ahegao.mpb, &slot.matIndex};
    Call(RendererSetPropertyBlockIdx, slot.renderer, setArgs);
   }
   if (hasAllApi) {
    void* getArgs[]{ahegao.mpb};
    Call(RendererGetPropertyBlockAll, slot.renderer, getArgs);
    void* setBlend[]{&ahegao.propEmotionBlend, &slot.prevBlend};
    Call(MpbSetFloat, ahegao.mpb, setBlend);
    if (slot.hasIndexProp && ahegao.propEmotionIndex != 0) {
     void* setIdx[]{&ahegao.propEmotionIndex, &slot.prevIndex};
     Call(MpbSetFloat, ahegao.mpb, setIdx);
    }
    void* setArgs[]{ahegao.mpb};
    Call(RendererSetPropertyBlockAll, slot.renderer, setArgs);
   }
  }
 }
}

void RemoveAhegaoLayer() {
 RestoreAhegaoBlush();
 for (auto& b : ahegao.tongues) RestoreAhegaoBone(b);
 RestoreAhegaoBone(ahegao.jawHinge);
 RestoreAhegaoBone(ahegao.fallbackJaw);
 for (auto& b : ahegao.calibratedMouth) RestoreAhegaoBone(b.state);
 for (auto& b : ahegao.brows) RestoreAhegaoBone(b.state);
 for (auto& b : ahegao.lowerLids) RestoreAhegaoBone(b.state);
 for (auto& b : ahegao.upperLids) RestoreAhegaoBone(b.state);
 for (auto& b : ahegao.pupils) RestoreAhegaoBone(b);
 for (auto& b : ahegao.highlights) RestoreAhegaoBone(b);
 for (auto& b : ahegao.eyes) RestoreAhegaoBone(b.state);
 for (auto& sb : ahegao.smc.bones) RestoreAhegaoBone(sb.state);
}

void ClearAhegao(bool restore = true) {
 if (restore) {
  RemoveAhegaoLayer();
  RestoreSmcAutomationFlags(ahegao.smc);
 } else {
  ahegao.smc.pausedEmotionActive = false;
  ahegao.smc.pausedBlinkActive = false;
 }
 ahegao.pins.reset();
 ahegao.model = ahegao.root = ahegao.head = nullptr;
 ahegao.identity.clear();
 ahegao.autoBaseFrame = {};
 ahegao.frame = {};
 ahegao.baseMouthTravelScale = 1.f;
 ahegao.mouthTravelScale = 1.f;
 ahegao.mouthYielded = false;
 ahegao.holdCaptured = false;
 ahegao.headBoneSet.clear();
 ahegao.smc = {};
 ahegao.eyes.clear();
 ahegao.highlights.clear();
 ahegao.pupils.clear();
 ahegao.upperLids.clear();
 ahegao.lowerLids.clear();
 ahegao.brows.clear();
 ahegao.calibratedMouth.clear();
 ahegao.jawHinge = {};
 ahegao.fallbackJaw = {};
 ahegao.tongues.clear();
 ahegao.mpb = nullptr;
 ahegao.propEmotionBlend = 0;
 ahegao.propEmotionIndex = 0;
 ahegao.blushSlots.clear();
}

std::filesystem::path DefaultExpressionStudioPath() {
 if (moduleFolder.empty()) return {};
 return (moduleFolder / "../../expression_studio.json").lexically_normal();
}

void LoadDefaultExpressionStudio() {
 const auto path = DefaultExpressionStudioPath();
 if (path.empty()) return;
 if (AhegaoExpression::LoadStudioFile(path, ahegao.studio)) {
  ahegao.studio.savedPath = EfmiBridge::Utf8(path);
  Log("Expression Studio loaded: " + ahegao.studio.savedPath);
 } else {
  ahegao.studio.savedPath = EfmiBridge::Utf8(path);
 }
}

bool SaveExpressionStudioToPath(const std::filesystem::path& path) {
 if (!AhegaoExpression::SaveStudioFile(path, ahegao.studio, "3.12.5")) return false;
 ahegao.studio.savedPath = EfmiBridge::Utf8(path);
 Log("Expression Studio saved: " + ahegao.studio.savedPath);
 return true;
}

std::string CurrentExpressionRoleId() {
 if (!ahegao.identity.empty()) return ahegao.identity;
 if (!selectedIdentity.empty()) return selectedIdentity;
 return workflow.draft.target;
}

void RefreshLiveStudioFrame() {
 if (!ahegao.autoBaseFrame.valid) return;
 auto f = ahegao.autoBaseFrame;
 const float autoRollRatio = AhegaoExpression::EyeRollUpDegrees > 0.01f
  ? (ahegao.autoBaseFrame.maxRollUpDeg / AhegaoExpression::EyeRollUpDegrees)
  : 1.f;
 f.maxRollUpDeg = ahegao.studio.globalMaxRollUpDeg * autoRollRatio;
 f.maxCrossDeg = ahegao.studio.globalMaxCrossDeg;
 f.maxDownDeg = ahegao.studio.globalMaxDownDeg;
 float mScale = ahegao.baseMouthTravelScale;

 if (const auto* ov = ahegao.studio.FindRoleOverride(ahegao.identity); ov && ov->enabled) {
  f.maxRollUpDeg = ov->maxRollUpDeg;
  f.crossScale = ov->crossScale;
  f.lidCloseScale = ov->lidCloseScale;
  mScale = std::clamp(ahegao.baseMouthTravelScale * ov->mouthScale, 0.35f, 2.50f);
 }
 ahegao.frame = f;
 ahegao.mouthTravelScale = mScale;
}

void SyncExpressionIdleStatus() {
 ahegao.settings.Clamp();
 ahegao.enabled = ahegao.settings.AnyEnabled() || ahegao.studio.previewEnabled;
 if (!ahegao.enabled) {
  ahegao.status = "表情設定未啟用";
 } else if (!hook) {
  ahegao.status = "請先連接遊戲入口";
 } else if (!ahegao.pins) {
  ahegao.status = "等待遊戲更新套用表情設定";
 }
}

void ResetExpressionSettings() {
 const bool hadGazeHold = ahegao.settings.gazeHold;
 ahegao.settings = {};
 ahegao.studio.previewEnabled = false;
 ahegao.enabled = false;
 if (hadGazeHold) ahegao.holdCaptured = false;
 SyncExpressionIdleStatus();
}

void ApplyExpressionPatch(const Presets::Json& payload) {
 auto& s = ahegao.settings;
 const bool prevHold = s.gazeHold;
 if (payload.contains("gaze_mode")) s.gazeMode = payload.at("gaze_mode").get<int>();
 if (payload.contains("pupil_shrink")) s.pupilShrink = payload.at("pupil_shrink").get<bool>();
 if (payload.contains("tremor_mode")) s.tremorMode = payload.at("tremor_mode").get<int>();
 if (payload.contains("gaze_hold")) s.gazeHold = payload.at("gaze_hold").get<bool>();
 if (payload.contains("brows_mode")) s.browsMode = payload.at("brows_mode").get<int>();
 if (payload.contains("mouth_mode")) s.mouthMode = payload.at("mouth_mode").get<int>();
 if (payload.contains("tongue_mode")) s.tongueMode = payload.at("tongue_mode").get<int>();
 if (payload.contains("blush_mode")) s.blushMode = payload.at("blush_mode").get<int>();
 if (payload.contains("blush_index")) s.blushIndex = payload.at("blush_index").get<int>();
 if (payload.contains("auto_link")) s.autoLink = payload.at("auto_link").get<bool>();
 if (payload.contains("climax_preset")) {
  const int nextPreset = std::clamp(payload.at("climax_preset").get<int>(), 0, 3);
  if (nextPreset != s.climaxPreset) {
   s.climaxPreset = nextPreset;
   if (nextPreset != 0) s.blushIndex = AhegaoExpression::EffectiveBlushChannel(s);
  }
 }
 if (payload.contains("preset_stage")) s.presetStage = payload.at("preset_stage").get<int>();
 s.Clamp();
 if (s.climaxPreset != 0 && !payload.contains("blush_index")) {
  s.blushIndex = AhegaoExpression::EffectiveBlushChannel(s);
 }
 if (s.gazeHold != prevHold) ahegao.holdCaptured = false;
 SyncExpressionIdleStatus();
}

bool InteractionPleasureActive() {
 if (mouthContact.insertedDuringPlayback) return true;
 if (!soundSettings.autoClimaxNoInsert) return false;
 return pose.pins && pose.mode == Mode::Custom && !pose.scrubbing &&
  ((!pose.partnerStopped && !pose.clipPaused) || (pose.controlledClip && !pose.mainStopped && !pose.mainPaused));
}

Presets::Json ExpressionJson() {
 const auto& s = ahegao.settings;
 return {
  {"enabled", s.AnyEnabled()},
  {"gaze_mode", s.gazeMode},
  {"pupil_shrink", s.pupilShrink},
  {"tremor_mode", s.tremorMode},
  {"gaze_hold", s.gazeHold},
  {"brows_mode", s.browsMode},
  {"mouth_mode", s.mouthMode},
  {"tongue_mode", s.tongueMode},
  {"blush_mode", s.blushMode},
  {"blush_index", AhegaoExpression::EffectiveBlushChannel(s)},
  {"auto_link", s.autoLink},
  {"climax_preset", s.climaxPreset},
  {"preset_stage", s.presetStage},
  {"active_stage", AhegaoExpression::ActiveAutoStage(s, ahegao.weights)},
  {"smc_ready", ahegao.smc.ready},
  {"blush_materials", static_cast<int>(ahegao.blushSlots.size())},
  {"mouth_yielded", ahegao.mouthYielded},
  {"pleasure", ahegao.weights.pleasure},
  {"inserted", InteractionPleasureActive()},
  {"climax", ahegao.weights.climax},
  {"active", ahegao.weights.AnyActive() || (s.gazeHold && ahegao.pins != nullptr)},
  {"status", ahegao.status}
 };
}

Presets::Json AhegaoJson() {
 return ExpressionJson();
}

void BindAhegaoBlushMaterials(void* model, Pins& pins) {
 if (!BlushRuntimeAvailable() || !Living(model)) return;
 const int propBlend = ShaderPropId("_EmotionBlend");
 if (propBlend == 0) return;
 const int propIndex = ShaderPropId("_EmotionIndex");
 const int propUseMap = ShaderPropId("_UseEmotionMap");

 void* rawMpb = runtime->object_new(runtime->context, mpbClass.class_info);
 if (!rawMpb) return;
 bool ctorOk = false;
 Call(MpbCtor, rawMpb, nullptr, &ctorOk);
 if (!ctorOk) return;
 void* pinnedMpb = pins.Keep(rawMpb);
 if (!pinnedMpb) return;

 bool includeInactive = true;
 void* compArgs[]{rendererClass.type_object, &includeInactive};
 void* renderers = pins.Keep(Call(Components, model, compArgs));
 if (!renderers) return;
 int zero = 0, rCount = 0;
 void* lenArgs[]{&zero};
 if (!Value(Length, renderers, rCount, lenArgs) || rCount <= 0 || rCount > 256) return;

 std::vector<AhegaoRuntime::BlushSlot> found;
 bool anyEmotionAtlas = false;
 bool anyFaceMesh = false;
 std::string shaderLog;
 for (int rIdx = 0; rIdx < rCount; ++rIdx) {
  void* itemArgs[]{&rIdx};
  void* renderer = Call(Item, renderers, itemArgs);
  if (!Living(renderer)) continue;
  const auto rNameLower = EfmiBridge::Lower(ObjectName(renderer));
  if (rNameLower.find("shadowproxy") != std::string::npos) continue;
  const bool isFace = rNameLower.find("face") != std::string::npos ||
   rNameLower.find("head") != std::string::npos ||
   rNameLower.find("emo") != std::string::npos ||
   rNameLower.find("blush") != std::string::npos;

  void* mats = pins.Keep(Call(RendererSharedMaterials, renderer));
  if (!mats) continue;
  int mCount = 0;
  if (!Value(Length, mats, mCount, lenArgs) || mCount <= 0 || mCount > 32) continue;
  for (int mIdx = 0; mIdx < mCount; ++mIdx) {
   void* mArgs[]{&mIdx};
   void* mat = Call(Item, mats, mArgs);
   if (!Living(mat)) continue;
   bool hasBlend = false;
   void* hbArgs[]{const_cast<int*>(&propBlend)};
   if (!Value(MaterialHasProperty, mat, hasBlend, hbArgs) || !hasBlend) continue;
   bool hasIndex = false;
   if (propIndex != 0) {
    void* hiArgs[]{const_cast<int*>(&propIndex)};
    Value(MaterialHasProperty, mat, hasIndex, hiArgs);
   }
   float defBlend = 0.f, defIndex = 0.f, useMap = 0.f;
   bool hasUseMap = false;
   if (methods[MaterialGetFloat].resolved.method_info) {
    Value(MaterialGetFloat, mat, defBlend, hbArgs);
    if (hasIndex) {
     void* hiArgs[]{const_cast<int*>(&propIndex)};
     Value(MaterialGetFloat, mat, defIndex, hiArgs);
    }
    if (propUseMap != 0) {
     void* umArgs[]{const_cast<int*>(&propUseMap)};
     if (Value(MaterialHasProperty, mat, hasUseMap, umArgs) && hasUseMap) {
      Value(MaterialGetFloat, mat, useMap, umArgs);
     }
    }
   }
   const bool emotionAtlas = hasUseMap && std::isfinite(useMap) && useMap > 0.5f;
   void* pinnedRenderer = pins.Keep(renderer);
   if (!pinnedRenderer) continue;
   AhegaoRuntime::BlushSlot slot;
   slot.renderer = pinnedRenderer;
   slot.matIndex = mIdx;
   slot.hasIndexProp = hasIndex;
   slot.isFaceMesh = isFace;
   slot.hasEmotionAtlas = emotionAtlas;
   slot.defaultBlend = std::isfinite(defBlend) ? defBlend : 0.f;
   slot.defaultIndex = std::isfinite(defIndex) ? defIndex : 0.f;
   slot.prevBlend = slot.defaultBlend;
   slot.prevIndex = slot.defaultIndex;
   found.push_back(slot);
   if (emotionAtlas) anyEmotionAtlas = true;
   if (isFace) anyFaceMesh = true;

   if (methods[MaterialShader].resolved.method_info) {
    if (void* sh = Call(MaterialShader, mat); Living(sh)) {
     if (!shaderLog.empty()) shaderLog += ",";
     shaderLog += ObjectName(renderer) + ":" + ObjectName(sh) + "#" + std::to_string(mIdx) + (emotionAtlas ? "(atlas)" : "");
    }
   }
  }
 }

 if (anyEmotionAtlas) {
  std::erase_if(found, [](const auto& slot) { return !slot.hasEmotionAtlas; });
 } else if (anyFaceMesh) {
  std::erase_if(found, [](const auto& slot) { return !slot.isFaceMesh; });
 }

 if (!found.empty()) {
  ahegao.mpb = pinnedMpb;
  ahegao.propEmotionBlend = propBlend;
  ahegao.propEmotionIndex = propIndex;
  ahegao.blushSlots = std::move(found);
  Log("Expression native emotion materials bound: count=" + std::to_string(ahegao.blushSlots.size()) +
      (shaderLog.empty() ? std::string{} : " candidates=" + shaderLog));
 } else {
  Log("Expression native emotion scan: 0 materials with _EmotionBlend on " + ObjectName(model));
 }
}

bool BindAhegao(void* model, void* root, const std::string& targetId) {
 ClearAhegao();
 auto pins = std::make_unique<Pins>();
 model = pins->Keep(model);
 root = pins->Keep(root);
 if (!Living(model) || !Living(root)) {
  ahegao.status = "互動角色模型尚未就緒";
  return false;
 }
 void* head = FindBodyHead(root, *pins);
 if (!Living(head)) {
  ahegao.status = "找不到角色頭部骨架";
  return false;
 }

 std::vector<Pose::FullBone> bones;
 if (!WalkBones(head, 1, *pins, bones, true) || bones.empty()) {
  ahegao.status = "讀取角色臉部骨架失敗";
  return false;
 }

 auto findUnderHead = [&](std::initializer_list<std::string_view> names) -> void* {
  for (std::string_view wanted : names) {
   void* found = nullptr;
   bool duplicate = false;
   for (const auto& b : bones) {
    if (b.info.name != wanted) continue;
    if (found) { duplicate = true; break; }
    found = b.bone;
   }
   if (!duplicate && Living(found)) return found;
  }
  return nullptr;
 };

 auto makeTracked = [&](void* bone) -> AhegaoRuntime::TrackedBone {
  AhegaoRuntime::TrackedBone tb;
  tb.bone = bone;
  PoseMath::Vector3 dummyPos{};
  ResolveBoneHeadSpace(bone, head, dummyPos, tb.parentFromHead);
  return tb;
 };

 void* eyeLf = findUnderHead({"eyeLfJoint", "L_eyeball_01_jnt", "face_starEye_L_a_01_jnt"});
 void* eyeRt = findUnderHead({"eyeRtJoint", "R_eyeball_01_jnt", "face_starEye_R_a_01_jnt"});
 void* lipMup = findUnderHead({"lipMupJoint", "lips_base_F_a_01_jnt"});
 void* jaw = findUnderHead({"jawJoint", "jawDn_01_jnt"});
 void* mouthAnchorBone = Living(lipMup) ? lipMup : jaw;

 PoseMath::Vector3 eyeLfPos{}, eyeRtPos{}, anchorPos{};
 PoseMath::Quaternion eyeLfPfh{}, eyeRtPfh{}, ancPfh{};
 if (!Living(eyeLf) || !Living(eyeRt) || !Living(mouthAnchorBone) ||
     !ResolveBoneHeadSpace(eyeLf, head, eyeLfPos, eyeLfPfh) ||
     !ResolveBoneHeadSpace(eyeRt, head, eyeRtPos, eyeRtPfh) ||
     !ResolveBoneHeadSpace(mouthAnchorBone, head, anchorPos, ancPfh)) {
  ahegao.status = "角色缺少眼睛或嘴部骨架，無法套用表情設定";
  return false;
 }

 PoseMath::Vector3 upHint{-1.f, 0.f, 0.f};
 if (void* headNub = findUnderHead({"Bip001_HeadNub"}); Living(headNub)) {
  PoseMath::Vector3 nubPos{};
  PoseMath::Quaternion nubPfh{};
  if (ResolveBoneHeadSpace(headNub, head, nubPos, nubPfh) && AhegaoExpression::Length(nubPos) > 0.05f) {
   upHint = nubPos;
  }
 }
 auto frame = AhegaoExpression::ComputeHeadFrame(eyeLfPos, eyeRtPos, anchorPos, upHint);
 if (!frame.valid) {
  ahegao.status = "臉部座標軸無法建立";
  return false;
 }

 // Calibrate per-character eye-socket aperture & eyeball lever arm (e.g. chr_0031_mifu narrow phoenix slit + long eyeball-to-iris lever).
 {
  auto resolveHeadPoint = [&](std::initializer_list<std::string_view> lfNames, PoseMath::Vector3& outLf) -> bool {
   void* lfBone = findUnderHead(lfNames);
   PoseMath::Quaternion pfh{};
   if (!Living(lfBone) || !ResolveBoneHeadSpace(lfBone, head, outLf, pfh)) return false;
   return true;
  };
  PoseMath::Vector3 irisLfPos{}, lidUp03Pos{}, lidDn07Pos{};
  const bool hasIris = resolveHeadPoint(
   {"faceLfIrisJoint", "faceLfPupilJoint", "faceLfHighlightJoint"},
   irisLfPos);
  const bool hasUp03 = resolveHeadPoint({"eyeLf03Joint"}, lidUp03Pos);
  const bool hasDn07 = resolveHeadPoint({"eyeLf07Joint"}, lidDn07Pos);
  AhegaoExpression::CalibrateEyeSocketFrame(frame, eyeLfPos, irisLfPos, hasIris, lidUp03Pos, lidDn07Pos, hasUp03 && hasDn07);
 }

 PoseMath::Quaternion restLf{}, restRt{};
 Rotation(eyeLf, restLf);
 Rotation(eyeRt, restRt);
 AhegaoRuntime::TrackedBone tbLf{eyeLf, eyeLfPfh};
 AhegaoRuntime::TrackedBone tbRt{eyeRt, eyeRtPfh};
 ahegao.eyes.push_back({tbLf, restLf, restLf, true});
 ahegao.eyes.push_back({tbRt, restRt, restRt, false});

 for (auto names : {std::initializer_list<std::string_view>{"faceLfHighlightJoint", "face_starEyeHighlights_L_a_01_jnt"},
                    std::initializer_list<std::string_view>{"faceRtHighlightJoint", "face_starEyeHighlights_R_a_01_jnt"}}) {
  if (void* b = findUnderHead(names); Living(b)) ahegao.highlights.push_back(makeTracked(b));
 }
 for (const char* name : {"faceLfPupilJoint", "faceRtPupilJoint"}) {
  if (void* b = findUnderHead({name}); Living(b)) ahegao.pupils.push_back(makeTracked(b));
 }

 std::set<void*> upperLidSet;
 struct PendingUpperLid { void* bone = nullptr; int index = 0; bool irisShadow = false; };
 std::vector<PendingUpperLid> pendingUpperLids;
 for (const char* side : {"eyeLf0", "eyeRt0"}) {
  for (int idx = 1; idx <= 5; ++idx) {
   const std::string jointName = std::string(side) + std::to_string(idx) + "Joint";
   if (void* b = findUnderHead({jointName}); Living(b)) {
    upperLidSet.insert(b);
    pendingUpperLids.push_back({b, idx, false});
   }
   const std::string lashName = std::string(side) + std::to_string(idx) + "EyelashJoint";
   if (void* b = findUnderHead({lashName}); Living(b)) {
    upperLidSet.insert(b);
    pendingUpperLids.push_back({b, idx, false});
   }
  }
  const std::string irisSdCamel = std::string(side) + "3IrisSdJoint";
  const std::string irisSdLower = std::string(side) + "3IrissdJoint";
  if (void* b = findUnderHead({irisSdLower, irisSdCamel}); Living(b)) {
   upperLidSet.insert(b);
   pendingUpperLids.push_back({b, 3, true});
  }
  for (int idx : {6, 7, 8}) {
   const std::string name = std::string(side) + std::to_string(idx) + "Joint";
   if (void* b = findUnderHead({name}); Living(b)) ahegao.lowerLids.push_back({makeTracked(b), idx});
  }
 }

 for (bool leftSide : {true, false}) {
  const std::string prefix = leftSide ? "browLf0" : "browRt0";
  const std::string altPrefix = leftSide ? "L_brow_0" : "R_brow_0";
  for (int idx = 1; idx <= 5; ++idx) {
   const std::string primary = prefix + std::to_string(idx) + "Joint";
   const std::string alt = altPrefix + std::to_string(idx) + "_jnt";
   if (void* b = findUnderHead({primary, alt}); Living(b))
    ahegao.brows.push_back({makeTracked(b), leftSide, false, idx});
  }
  const std::string linePrefix = leftSide ? "browLineLf0" : "browLineRt0";
  for (int idx = 1; idx <= 3; ++idx) {
   const std::string name = linePrefix + std::to_string(idx) + "Joint";
   if (void* b = findUnderHead({name}); Living(b))
    ahegao.brows.push_back({makeTracked(b), leftSide, true, idx});
  }
 }

 // Dynamically bind all mouth, lip (including 1..8 segment rigs), lower teeth, chin, and root tongue bones in Bip001_Head space.
 struct MouthCandidate {
  void* bone = nullptr;
  AhegaoExpression::SpatialMouthRole role = AhegaoExpression::SpatialMouthRole::None;
  PoseMath::Vector3 posInHead{};
  PoseMath::Quaternion parentFromHead{};
 };
 std::vector<MouthCandidate> mouthCandidates;
 std::set<void*> mouthBoneSet;
 std::vector<void*> tongueCandidates;
 std::set<void*> tongueBoneSet;
 void* jawHingeBone = nullptr;

 for (const auto& b : bones) {
  if (!Living(b.bone)) continue;
  ahegao.headBoneSet.insert(b.bone);
  const auto role = AhegaoExpression::ClassifySpatialMouthBone(b.info.name);
  if (role == AhegaoExpression::SpatialMouthRole::JawHinge) {
   if (!jawHingeBone) jawHingeBone = b.bone;
  } else if (role != AhegaoExpression::SpatialMouthRole::None) {
   PoseMath::Vector3 posH{};
   PoseMath::Quaternion pfh{};
   if (ResolveBoneHeadSpace(b.bone, head, posH, pfh) && !mouthBoneSet.contains(b.bone)) {
    mouthBoneSet.insert(b.bone);
    mouthCandidates.push_back({b.bone, role, posH, pfh});
   }
  }
  if (AhegaoExpression::IsTongueBoneName(b.info.name) && !tongueBoneSet.contains(b.bone)) {
   tongueBoneSet.insert(b.bone);
   tongueCandidates.push_back(b.bone);
  }
 }

 auto hasGroupAncestor = [&](void* bone, const std::set<void*>& group) {
  void* cur = Call(Parent, bone);
  int steps = 0;
  while (cur && cur != head && steps < 8) {
   if (group.contains(cur)) return true;
   cur = Call(Parent, cur);
   ++steps;
  }
  return false;
 };

 // Deduplicate child EyelashJoint / IrissdJoint parented under eyeLf01..05Joint so upper eyelashes never drop twice.
 for (const auto& pul : pendingUpperLids) {
  if (hasGroupAncestor(pul.bone, upperLidSet)) continue;
  ahegao.upperLids.push_back({makeTracked(pul.bone), pul.index, pul.irisShadow});
 }

 bool jawHasChildren = false;
 if (Living(jawHingeBone)) {
  for (const auto& b : bones) {
   if (b.bone != jawHingeBone && Living(b.bone) && Call(Parent, b.bone) == jawHingeBone) {
    jawHasChildren = true;
    break;
   }
  }
 }

 bool hasUpperLip = false, hasLowerLip = false;
 PoseMath::Vector3 centerSum{};
 int centerCount = 0;
 if (void* mup = findUnderHead({"lipMupJoint"}); Living(mup)) {
  PoseMath::Vector3 p{};
  PoseMath::Quaternion q{};
  if (ResolveBoneHeadSpace(mup, head, p, q)) { centerSum = AhegaoExpression::Add(centerSum, p); ++centerCount; }
 }
 if (void* mdn = findUnderHead({"lipMdnJoint"}); Living(mdn)) {
  PoseMath::Vector3 p{};
  PoseMath::Quaternion q{};
  if (ResolveBoneHeadSpace(mdn, head, p, q)) { centerSum = AhegaoExpression::Add(centerSum, p); ++centerCount; }
 }
 const PoseMath::Vector3 mouthCenter = centerCount > 0
  ? AhegaoExpression::Scale(centerSum, 1.f / static_cast<float>(centerCount))
  : anchorPos;

 float mouthHalfWidth = 0.f;
 for (const auto& mc : mouthCandidates) {
  if (mc.role == AhegaoExpression::SpatialMouthRole::UpperLip) hasUpperLip = true;
  if (mc.role == AhegaoExpression::SpatialMouthRole::LowerLip) hasLowerLip = true;
  if (mc.role == AhegaoExpression::SpatialMouthRole::UpperLip ||
      mc.role == AhegaoExpression::SpatialMouthRole::LowerLip ||
      mc.role == AhegaoExpression::SpatialMouthRole::Corner) {
   const float lat = std::abs(AhegaoExpression::Dot(AhegaoExpression::Subtract(mc.posInHead, mouthCenter), frame.right));
   if (std::isfinite(lat)) mouthHalfWidth = std::max(mouthHalfWidth, lat);
  }
 }

 const auto midEyes = AhegaoExpression::Scale(AhegaoExpression::Add(eyeLfPos, eyeRtPos), 0.5f);
 const float eyeToMouthDist = AhegaoExpression::Length(AhegaoExpression::Subtract(midEyes, mouthCenter));
 const float emScale = (std::isfinite(eyeToMouthDist) && eyeToMouthDist > 0.02f && eyeToMouthDist < 0.25f)
  ? (eyeToMouthDist / AhegaoExpression::ReferenceEyeToMouth)
  : frame.eyeScale;
 const float mouthScale = std::clamp(0.5f * (frame.eyeScale + emScale), 0.70f, 1.45f);

 if (hasUpperLip && hasLowerLip && mouthHalfWidth >= 0.004f && mouthHalfWidth <= 0.12f) {
  for (const auto& mc : mouthCandidates) {
   if (hasGroupAncestor(mc.bone, mouthBoneSet)) continue;
   const float rawLat = AhegaoExpression::Dot(AhegaoExpression::Subtract(mc.posInHead, mouthCenter), frame.right);
   const float ratio = std::isfinite(rawLat) ? std::clamp(rawLat / mouthHalfWidth, -1.f, 1.f) : 0.f;
   AhegaoRuntime::TrackedBone tb;
   tb.bone = mc.bone;
   tb.parentFromHead = mc.parentFromHead;
   ahegao.calibratedMouth.push_back({tb, mc.role, ratio});
  }
  ahegao.mouthTravelScale = mouthScale;
  if (Living(jawHingeBone) && !jawHasChildren) {
   ahegao.jawHinge = makeTracked(jawHingeBone);
  }
 } else if (Living(jaw)) {
  ahegao.fallbackJaw = makeTracked(jaw);
  ahegao.mouthTravelScale = frame.eyeScale;
 }

 // Bind root tongue bones only (all sibling TongueMd01..04 on Sweetpie/Pelica, or TongueMd01 root on chained rigs like Mimino).
 for (void* tb : tongueCandidates) {
  if (hasGroupAncestor(tb, tongueBoneSet)) continue;
  PoseMath::Vector3 tPos{};
  PoseMath::Quaternion tPfh{};
  if (ResolveBoneHeadSpace(tb, head, tPos, tPfh)) {
   AhegaoRuntime::TrackedBone state;
   state.bone = tb;
   state.parentFromHead = tPfh;
   ahegao.tongues.push_back(state);
  }
 }

 BindAhegaoBlushMaterials(model, *pins);
 ScanComponentsForSmcCore(model, ahegao.headBoneSet, ahegao.smc, *pins, targetId);

 ahegao.pins = std::move(pins);
 ahegao.model = model;
 ahegao.root = root;
 ahegao.head = head;
 ahegao.identity = targetId;
 ahegao.autoBaseFrame = frame;
 ahegao.baseMouthTravelScale = ahegao.mouthTravelScale;
 ahegao.frame = frame;
 RefreshLiveStudioFrame();

 Log("Expression bound: " + targetId +
     " smc=" + std::to_string(ahegao.smc.ready) +
     " eyes=" + std::to_string(ahegao.eyes.size()) +
     " highlights=" + std::to_string(ahegao.highlights.size()) +
     " pupils=" + std::to_string(ahegao.pupils.size()) +
     " upper_lids=" + std::to_string(ahegao.upperLids.size()) +
     " lower_lids=" + std::to_string(ahegao.lowerLids.size()) +
     " brows=" + std::to_string(ahegao.brows.size()) +
     " mouth=" + std::to_string(ahegao.calibratedMouth.size()) +
     " fallback_jaw=" + std::to_string(Living(ahegao.fallbackJaw.bone)) +
     " tongue=" + std::to_string(ahegao.tongues.size()) +
     " emotion_mats=" + std::to_string(ahegao.blushSlots.size()) +
     " eye_scale=" + std::to_string(frame.eyeScale) +
     " rollup_deg=" + std::to_string(frame.maxRollUpDeg) +
     " lid_scale=" + std::to_string(frame.lidCloseScale) +
     " mouth_scale=" + std::to_string(ahegao.mouthTravelScale));
 return true;
}

void ApplyAhegaoBlush(float blushWeight, int blushIndex) {
 if (blushWeight <= 0.001f || ahegao.blushSlots.empty() || !ahegao.mpb) return;
 const bool hasIdxApi = methods[RendererGetPropertyBlockIdx].resolved.method_info && methods[RendererSetPropertyBlockIdx].resolved.method_info;
 const bool hasAllApi = methods[RendererGetPropertyBlockAll].resolved.method_info && methods[RendererSetPropertyBlockAll].resolved.method_info;
 const float maxBlush = AhegaoExpression::MaxBlushWeight(ahegao.settings, &ahegao.studio);
 const float blendVal = std::clamp(blushWeight, 0.f, maxBlush);
 const int effChannel = (ahegao.studio.previewEnabled || ahegao.settings.climaxPreset != 0)
  ? AhegaoExpression::EffectiveBlushChannel(ahegao.settings, &ahegao.studio)
  : AhegaoExpression::NormalizeBlushChannel(blushIndex);
 const float indexVal = static_cast<float>(effChannel);

 for (auto& slot : ahegao.blushSlots) {
  if (!Living(slot.renderer)) continue;
  bool hasExistingBlock = false;
  if (methods[RendererHasPropertyBlock].resolved.method_info) {
   Value(RendererHasPropertyBlock, slot.renderer, hasExistingBlock);
  }
  slot.hadBlock = hasExistingBlock;
  slot.prevBlend = slot.defaultBlend;
  slot.prevIndex = slot.defaultIndex;

  if (hasIdxApi) {
   void* getArgs[]{ahegao.mpb, &slot.matIndex};
   Call(RendererGetPropertyBlockIdx, slot.renderer, getArgs);
   if (hasExistingBlock && methods[MpbGetFloat].resolved.method_info) {
    void* gbArgs[]{&ahegao.propEmotionBlend};
    Value(MpbGetFloat, ahegao.mpb, slot.prevBlend, gbArgs);
    if (slot.hasIndexProp && ahegao.propEmotionIndex != 0) {
     void* giArgs[]{&ahegao.propEmotionIndex};
     Value(MpbGetFloat, ahegao.mpb, slot.prevIndex, giArgs);
    }
   }
   void* sbArgs[]{&ahegao.propEmotionBlend, const_cast<float*>(&blendVal)};
   Call(MpbSetFloat, ahegao.mpb, sbArgs);
   if (slot.hasIndexProp && ahegao.propEmotionIndex != 0) {
    void* siArgs[]{&ahegao.propEmotionIndex, const_cast<float*>(&indexVal)};
    Call(MpbSetFloat, ahegao.mpb, siArgs);
   }
   void* setArgs[]{ahegao.mpb, &slot.matIndex};
   bool ok = false;
   Call(RendererSetPropertyBlockIdx, slot.renderer, setArgs, &ok);
   slot.wrote = slot.wrote || ok;
  }

  if (hasAllApi) {
   void* getArgs[]{ahegao.mpb};
   Call(RendererGetPropertyBlockAll, slot.renderer, getArgs);
   if (!hasIdxApi && hasExistingBlock && methods[MpbGetFloat].resolved.method_info) {
    void* gbArgs[]{&ahegao.propEmotionBlend};
    Value(MpbGetFloat, ahegao.mpb, slot.prevBlend, gbArgs);
    if (slot.hasIndexProp && ahegao.propEmotionIndex != 0) {
     void* giArgs[]{&ahegao.propEmotionIndex};
     Value(MpbGetFloat, ahegao.mpb, slot.prevIndex, giArgs);
    }
   }
   void* sbArgs[]{&ahegao.propEmotionBlend, const_cast<float*>(&blendVal)};
   Call(MpbSetFloat, ahegao.mpb, sbArgs);
   if (slot.hasIndexProp && ahegao.propEmotionIndex != 0) {
    void* siArgs[]{&ahegao.propEmotionIndex, const_cast<float*>(&indexVal)};
    Call(MpbSetFloat, ahegao.mpb, siArgs);
   }
   void* setArgs[]{ahegao.mpb};
   bool ok = false;
   Call(RendererSetPropertyBlockAll, slot.renderer, setArgs, &ok);
   slot.wrote = slot.wrote || ok;
  }
 }
}

void PumpAhegao(float dt) {
 ahegao.settings.Clamp();
 ahegao.enabled = ahegao.settings.AnyEnabled() || ahegao.studio.previewEnabled;
 const bool mouthOwned = MouthAttachmentOwnsMouth();
 const bool interactionActive = InteractionPleasureActive();
 const bool wantsMouth = ahegao.studio.previewEnabled || ahegao.settings.mouthMode != 0 || ahegao.settings.tongueMode == 2 ||
  (ahegao.settings.climaxPreset != 0 && !ahegao.settings.autoLink) ||
  (ahegao.settings.autoLink && (interactionActive || ahegao.weights.pleasure > 0.01f || ahegao.weights.climax > 0.01f));
 ahegao.mouthYielded = wantsMouth && mouthOwned;
 ahegao.weights = AhegaoExpression::StepExpression(ahegao.weights, ahegao.settings, mouthOwned, interactionActive, dt, &ahegao.studio, animationSpeed/soundSettings.threshold);

 if (!ahegao.enabled && !ahegao.weights.AnyActive()) {
  if (ahegao.pins) ClearAhegao();
  ahegao.status = "表情設定未啟用";
  return;
 }

 // Locate active partner: live pose partner -> selected/draft partner -> directly spawned character fallback.
 Pins probePins;
 void* targetModel = nullptr;
 void* targetRoot = nullptr;
 std::string targetId;
 if (pose.pins && Living(pose.targetModel) && Living(pose.reverse.root)) {
  targetModel = pose.targetModel;
  targetRoot = pose.reverse.root;
  targetId = Presets::Identity(ObjectName(targetModel));
 } else {
  const std::string wanted = !selectedIdentity.empty() ? selectedIdentity : workflow.draft.target;
  if (!wanted.empty()) {
   int matches = 0;
   EachPartner(probePins, [&](void*, void* go, int) {
    if (Presets::Identity(ObjectName(go)) != wanted) return;
    targetModel = go;
    targetRoot = probePins.Keep(Call(GoTransform, go));
    targetId = wanted;
    ++matches;
   });
   if (matches != 1) {
    targetModel = targetRoot = nullptr;
    targetId.clear();
   }
  }
  if (!Living(targetModel) && spawnedCharacter.object && Living(spawnedCharacter.object) && !spawnedCharacter.identity.empty()) {
   targetModel = probePins.Keep(spawnedCharacter.object);
   targetRoot = probePins.Keep(Call(GoTransform, spawnedCharacter.object));
   targetId = spawnedCharacter.identity;
  }
 }

 if (!Living(targetModel) || !Living(targetRoot) || targetId.empty()) {
  ClearAhegao();
  ahegao.status = "找不到互動角色，請先連接入口並選擇互動角色";
  return;
 }

 if (ahegao.model != targetModel || ahegao.root != targetRoot || ahegao.identity != targetId || !Living(ahegao.head)) {
  const auto now = GetTickCount64();
  if (ahegao.model == nullptr && now - ahegao.lastScan < 400) return;
  ahegao.lastScan = now;
  if (!BindAhegao(targetModel, targetRoot, targetId)) return;
 }
 RefreshLiveStudioFrame();

 const auto& w = ahegao.weights;
 const bool canScale = methods[LocalScale].resolved.method_info && methods[SetLocalScale].resolved.method_info;
 const bool useSculptedMouth = !mouthOwned && w.presetMouthGate > 0.001f;
 const float liveMouthW = (!mouthOwned && !useSculptedMouth && w.mouth > 0.001f)
  ? AhegaoExpression::BreathingMouthWeight(w.mouth, w.climax, w.clock)
  : 0.f;
 const float breathFactor = useSculptedMouth
  ? AhegaoExpression::SculptedBreathFactor(w.sculptedMouth, w.climax, w.clock)
  : (w.mouth > 0.001f ? (liveMouthW / w.mouth) : 1.f);

 // Step A: Evaluate and apply Endfield's native SkeletalMorphCore (SMC) artist-authored morphs when available.
 bool smcVowelsApplied = false;
 bool smcEyesApplied = false;
 bool smcBrowsApplied = false;
 if (ahegao.smc.ready && ahegao.smc.core && !ahegao.smc.bones.empty()) {
  auto& smc = ahegao.smc;
  const bool wantEmotionPause = w.AnyActive(0.002f);
  if (wantEmotionPause && smcSchema.offPauseEmotion >= 16) {
   if (!smc.pauseEmotionCaptured) {
    smc.pauseEmotionCaptured = SmcReadBooleanRaw(smc.core, smcSchema.offPauseEmotion, &smc.origPauseEmotion);
   }
   if (smc.pauseEmotionCaptured) {
    SmcWriteBooleanRaw(smc.core, smcSchema.offPauseEmotion, true);
    smc.pausedEmotionActive = true;
   }
  } else if (!wantEmotionPause && smc.pausedEmotionActive) {
   if (smc.pauseEmotionCaptured) SmcWriteBooleanRaw(smc.core, smcSchema.offPauseEmotion, smc.origPauseEmotion);
   smc.pausedEmotionActive = false;
  }

  // Pause native auto-blink shader/lid twitch while holding a half-lidded expression, only latching when eyes are not mid-blink.
  const bool wantBlinkPause = w.native.eyeClose > 0.04f;
  if (wantBlinkPause && smcSchema.offPauseAutoBlink >= 16) {
   float liveBlink = 0.f;
   const auto& blinkCh = smc.channels[static_cast<size_t>(SmcChannelId::EyeClose)];
   const bool gotBlink = blinkCh.targets[0].resolved &&
    SmcReadLiveMorphWeightRaw(smc.core, smcSchema.offAllMorphs, smcSchema.allMorphsFloatArray, smcSchema.allMorphsWeightOff, blinkCh.targets[0].morphId, &liveBlink);
   if (!gotBlink || liveBlink < 0.08f || smc.pausedBlinkActive) {
    if (!smc.pauseBlinkCaptured) {
     smc.pauseBlinkCaptured = SmcReadBooleanRaw(smc.core, smcSchema.offPauseAutoBlink, &smc.origPauseBlink);
    }
    if (smc.pauseBlinkCaptured) {
     SmcWriteBooleanRaw(smc.core, smcSchema.offPauseAutoBlink, true);
     smc.pausedBlinkActive = true;
    }
   }
  } else if (!wantBlinkPause && smc.pausedBlinkActive) {
   if (smc.pauseBlinkCaptured) SmcWriteBooleanRaw(smc.core, smcSchema.offPauseAutoBlink, smc.origPauseBlink);
   smc.pausedBlinkActive = false;
  }

  AhegaoExpression::NativeMorphWeights nw = w.native;
  nw.eyeClose *= AhegaoExpression::EffectiveUpperLidScale(ahegao.frame, w.gazeUp);
  if (mouthOwned) {
   nw.mouthA = nw.mouthI = nw.mouthU = nw.mouthE = nw.mouthO = 0.f;
  } else {
   nw.mouthA *= breathFactor;
   nw.mouthI *= breathFactor;
   nw.mouthU *= breathFactor;
   nw.mouthE *= breathFactor;
   nw.mouthO *= breathFactor;
  }
  nw = AhegaoExpression::NormalizeSmcVowels(nw);

  const std::array<float, static_cast<size_t>(SmcChannelId::Count)> targetW{
   nw.mouthA, nw.mouthI, nw.mouthU, nw.mouthE, nw.mouthO,
   nw.eyeClose, nw.eyeSmile, nw.eyeAttack,
   nw.browAngry, nw.browSad, nw.browUp, nw.browDown
  };

  const size_t nBones = smc.bones.size();
  std::array<PoseMath::Vector3, SmcCharacterBinding::kMaxFaceBones> accPos{};
  std::array<PoseMath::Vector3, SmcCharacterBinding::kMaxFaceBones> accRot{};
  std::array<PoseMath::Vector3, SmcCharacterBinding::kMaxFaceBones> accScale{};
  std::array<bool, SmcCharacterBinding::kMaxFaceBones> touched{};

  for (size_t c = 0; c < targetW.size(); ++c) {
   const bool isMouthCh = c <= static_cast<size_t>(SmcChannelId::MouthO);
   if (isMouthCh && mouthOwned) continue;
   const auto& ch = smc.channels[c];
   if (!ch.Ready()) continue;
   for (int t = 0; t < ch.targetCount; ++t) {
    const auto& slice = ch.targets[t];
    if (!slice.resolved || slice.count <= 0) continue;
    float liveW = 0.f;
    const bool hasLive = SmcReadLiveMorphWeightRaw(
     smc.core, smcSchema.offAllMorphs, smcSchema.allMorphsFloatArray, smcSchema.allMorphsWeightOff, slice.morphId, &liveW);
    float netW = targetW[c];
    if (hasLive) {
     netW = (c == static_cast<size_t>(SmcChannelId::EyeClose))
      ? (std::max(targetW[c], liveW) - liveW)
      : (targetW[c] - liveW);
    }
    if (std::abs(netW) < 0.001f) continue;
    const int endIdx = std::min(slice.startIdx + slice.count, static_cast<int>(smc.entries.size()));
    for (int j = std::max(0, slice.startIdx); j < endIdx; ++j) {
     const auto& e = smc.entries[static_cast<size_t>(j)];
     if (e.boneId < 0 || e.boneId >= SmcCharacterBinding::kMaxBoneIds) continue;
     const int bIdx = smc.boneIdToIdx[static_cast<size_t>(e.boneId)];
     if (bIdx < 0 || static_cast<size_t>(bIdx) >= nBones) continue;
     const PoseMath::Vector3 dp{e.dPosX, e.dPosY, e.dPosZ};
     const PoseMath::Vector3 dr{e.dRotX, e.dRotY, e.dRotZ};
     const PoseMath::Vector3 ds{e.dScaleX, e.dScaleY, e.dScaleZ};
     if (PoseMath::Finite(dp) && std::abs(dp.x) <= 1.f && std::abs(dp.y) <= 1.f && std::abs(dp.z) <= 1.f) {
      accPos[static_cast<size_t>(bIdx)] = AhegaoExpression::Add(accPos[static_cast<size_t>(bIdx)], AhegaoExpression::Scale(dp, netW));
      touched[static_cast<size_t>(bIdx)] = true;
     }
     if (PoseMath::Finite(dr) && AhegaoExpression::Length(dr) < 3600.f) {
      accRot[static_cast<size_t>(bIdx)] = AhegaoExpression::Add(accRot[static_cast<size_t>(bIdx)], AhegaoExpression::Scale(dr, netW));
      touched[static_cast<size_t>(bIdx)] = true;
     }
     if (PoseMath::Finite(ds) && AhegaoExpression::Length(ds) < 8.f) {
      accScale[static_cast<size_t>(bIdx)] = AhegaoExpression::Add(accScale[static_cast<size_t>(bIdx)], AhegaoExpression::Scale(ds, netW));
      touched[static_cast<size_t>(bIdx)] = true;
     }
    }
   }
  }

  for (size_t i = 0; i < nBones; ++i) {
   if (!touched[i]) continue;
   auto& rb = smc.bones[i];
   if (!Living(rb.state.bone)) continue;
   if (rb.category == AhegaoExpression::SmcBoneCategory::Eyeball) continue;
   if (mouthOwned && rb.category == AhegaoExpression::SmcBoneCategory::Mouth) continue;
   if (AhegaoExpression::Length(accPos[i]) > 1e-6f &&
       Value(LocalPosition, rb.state.bone, rb.state.basePos) && PoseMath::Finite(rb.state.basePos)) {
    rb.state.writtenPos = AhegaoExpression::Add(rb.state.basePos, accPos[i]);
    if (PoseMath::Finite(rb.state.writtenPos)) {
     void* args[]{&rb.state.writtenPos};
     Call(SetLocalPosition, rb.state.bone, args, &rb.state.moved);
    }
   }
   if (AhegaoExpression::Length(accRot[i]) > 1e-4f && Rotation(rb.state.bone, rb.state.baseRot)) {
    const auto corr = AhegaoExpression::MayaRotationDelta(rb.refEuler, rb.hasRefEuler, rb.state.baseRot, accRot[i]);
    rb.state.writtenRot = PoseMath::Multiply(corr, rb.state.baseRot);
    if (PoseMath::Normalize(rb.state.writtenRot)) {
     rb.state.rotated = WriteRotation(rb.state.bone, rb.state.writtenRot);
    }
   }
   if (canScale && AhegaoExpression::Length(accScale[i]) > 1e-5f &&
       Value(LocalScale, rb.state.bone, rb.state.baseScale) && PoseMath::Finite(rb.state.baseScale)) {
    rb.state.writtenScale = AhegaoExpression::AddBoundedScale(rb.state.baseScale, accScale[i]);
    if (PoseMath::Finite(rb.state.writtenScale)) {
     void* args[]{&rb.state.writtenScale};
     Call(SetLocalScale, rb.state.bone, args, &rb.state.scaled);
    }
   }
  }

  smcVowelsApplied = smc.vowelsReady;
  smcEyesApplied = smc.eyesReady;
  smcBrowsApplied = smc.browsReady;
 }

 // Step B: Eyeball gaze, pupil/highlight shrink, micro-sculpt refinements, and automatic bone-space fallback.
 const bool needEyeRot = ahegao.settings.gazeHold || w.gazeUp > 0.001f || std::abs(w.gazeCross) > 0.001f || w.gazeDown > 0.001f || w.tremor > 0.001f;

 if (needEyeRot) {
  auto validQuat = [](PoseMath::Quaternion q) { return PoseMath::Normalize(q); };
  for (auto& eye : ahegao.eyes) {
   if (!Living(eye.state.bone) || !Rotation(eye.state.bone, eye.state.baseRot)) continue;
   if (ahegao.settings.gazeHold && !ahegao.holdCaptured) {
    eye.holdRot = validQuat(eye.state.baseRot) ? eye.state.baseRot : eye.restRot;
   }
   const auto baseRot = (ahegao.settings.gazeHold && validQuat(eye.holdRot)) ? eye.holdRot : eye.state.baseRot;
   const auto headDelta = AhegaoExpression::EyeGazeDeltaRotation(ahegao.frame, eye.left, w.gazeUp, w.gazeCross, w.gazeDown, w.tremor, w.clock);
   const auto delta = AhegaoExpression::ToParentSpace(eye.state.parentFromHead, headDelta);
   eye.state.writtenRot = PoseMath::Multiply(delta, baseRot);
   if (PoseMath::Normalize(eye.state.writtenRot))
    eye.state.rotated = WriteRotation(eye.state.bone, eye.state.writtenRot);
  }
  if (ahegao.settings.gazeHold) ahegao.holdCaptured = true;
 } else {
  ahegao.holdCaptured = false;
 }

 if (canScale && w.shrink > 0.001f) {
  for (auto& hl : ahegao.highlights) {
   if (!Living(hl.bone) || !Value(LocalScale, hl.bone, hl.baseScale) || !PoseMath::Finite(hl.baseScale)) continue;
   hl.writtenScale = AhegaoExpression::HighlightScale(hl.baseScale, w.shrink);
   void* args[]{&hl.writtenScale};
   Call(SetLocalScale, hl.bone, args, &hl.scaled);
  }
  for (auto& pupil : ahegao.pupils) {
   if (!Living(pupil.bone) || !Value(LocalScale, pupil.bone, pupil.baseScale) || !PoseMath::Finite(pupil.baseScale)) continue;
   pupil.writtenScale = AhegaoExpression::PupilScale(pupil.baseScale, w.shrink);
   void* args[]{&pupil.writtenScale};
   Call(SetLocalScale, pupil.bone, args, &pupil.scaled);
  }
 }

 if (!smcEyesApplied) {
  const float effUpperLid = std::clamp(w.upperLid + 0.20f * w.native.eyeAttack, 0.f, 1.f) *
   AhegaoExpression::EffectiveUpperLidScale(ahegao.frame, w.gazeUp);
  if (effUpperLid > 0.001f) {
   for (auto& ul : ahegao.upperLids) {
    if (!Living(ul.state.bone) || !Value(LocalPosition, ul.state.bone, ul.state.basePos) || !PoseMath::Finite(ul.state.basePos)) continue;
    const auto offset = AhegaoExpression::ToParentSpace(
     ul.state.parentFromHead,
     AhegaoExpression::UpperLidOffset(ahegao.frame, ul.index, ul.irisShadow, effUpperLid));
    ul.state.writtenPos = AhegaoExpression::Add(ul.state.basePos, offset);
    void* args[]{&ul.state.writtenPos};
    Call(SetLocalPosition, ul.state.bone, args, &ul.state.moved);
   }
  }
  const float effLowerLid = std::clamp(std::max(w.lowerLid, w.native.eyeSmile * 1.25f) + 0.50f * w.native.eyeAttack, 0.f, 1.f);
  if (effLowerLid > 0.001f) {
   for (auto& lid : ahegao.lowerLids) {
    if (!Living(lid.state.bone) || !Value(LocalPosition, lid.state.bone, lid.state.basePos) || !PoseMath::Finite(lid.state.basePos)) continue;
    const auto offset = AhegaoExpression::ToParentSpace(lid.state.parentFromHead, AhegaoExpression::LowerLidOffset(ahegao.frame, lid.index, effLowerLid));
    lid.state.writtenPos = AhegaoExpression::Add(lid.state.basePos, offset);
    void* args[]{&lid.state.writtenPos};
    Call(SetLocalPosition, lid.state.bone, args, &lid.state.moved);
   }
  }
 }

 const float browShift = w.native.browUp - w.native.browDown;
 if (!smcBrowsApplied && (w.brows > 0.001f || w.browFurrow > 0.001f || std::abs(browShift) > 0.001f)) {
  const auto extraUp = AhegaoExpression::Scale(ahegao.frame.up, browShift * 0.0028f * ahegao.frame.eyeScale);
  for (auto& brow : ahegao.brows) {
   if (!Living(brow.state.bone) || !Value(LocalPosition, brow.state.bone, brow.state.basePos) || !PoseMath::Finite(brow.state.basePos)) continue;
   const auto headBrow = AhegaoExpression::Add(
    AhegaoExpression::CombinedBrowOffset(ahegao.frame, brow.left, brow.line, brow.index, w.brows, w.browFurrow),
    extraUp);
   const auto offset = AhegaoExpression::ToParentSpace(brow.state.parentFromHead, headBrow);
   brow.state.writtenPos = AhegaoExpression::Add(brow.state.basePos, offset);
   void* args[]{&brow.state.writtenPos};
   Call(SetLocalPosition, brow.state.bone, args, &brow.state.moved);
  }
 }

 // Mouth & tongue are strictly yielded when Mouth Attachment owns the mouth.
 const auto applyJawAdjustment = [&](const AhegaoExpression::MouthStageParams& params, float gate) {
  if (std::abs(params.jawDeg) > 0.0001f && Living(ahegao.jawHinge.bone) && Rotation(ahegao.jawHinge.bone, ahegao.jawHinge.baseRot)) {
     const auto headDelta = AhegaoExpression::SculptedJawHingeDelta(ahegao.frame, params, gate);
     const auto delta = AhegaoExpression::ToParentSpace(ahegao.jawHinge.parentFromHead, headDelta);
     ahegao.jawHinge.writtenRot = PoseMath::Multiply(delta, ahegao.jawHinge.baseRot);
     if (PoseMath::Normalize(ahegao.jawHinge.writtenRot))
      ahegao.jawHinge.rotated = WriteRotation(ahegao.jawHinge.bone, ahegao.jawHinge.writtenRot);
    }
 };
 if (smcVowelsApplied) {
  // Native SMC vowels already drove lips, teeth, jaw, cheeks, oral tongue, and lineJoint.
  // Layer precision micro-sculpt adjustments (smug closed smile corners, reluctant grit corners, narrow 'O' pinch, V-taper) on top!
  if (useSculptedMouth && !ahegao.calibratedMouth.empty()) {
   const float microGate = w.presetMouthGate * breathFactor;
   applyJawAdjustment(w.microMouth, microGate);
   for (auto& mb : ahegao.calibratedMouth) {
    if (!Living(mb.state.bone) || !Value(LocalPosition, mb.state.bone, mb.state.basePos) || !PoseMath::Finite(mb.state.basePos)) continue;
    const auto headOffset = AhegaoExpression::SculptedSpatialMouthOffset(
     ahegao.frame, mb.role, mb.lateralRatio, ahegao.mouthTravelScale, w.microMouth, microGate);
    if (AhegaoExpression::Length(headOffset) < 1e-6f) continue;
    const auto localOffset = AhegaoExpression::ToParentSpace(mb.state.parentFromHead, headOffset);
    mb.state.writtenPos = AhegaoExpression::Add(mb.state.basePos, localOffset);
    if (PoseMath::Finite(mb.state.writtenPos)) {
     void* args[]{&mb.state.writtenPos};
     Call(SetLocalPosition, mb.state.bone, args, &mb.state.moved);
    }
   }
  }
  if (!mouthOwned && (w.tongue > 0.001f || std::abs(w.tongueFwdMm) > 0.01f || std::abs(w.tongueUpMm) > 0.01f)) {
   const float openGate = std::max(w.native.mouthA + w.native.mouthE + w.native.mouthO, liveMouthW);
   const float fineGate = AhegaoExpression::SmoothStep(0.05f, 0.35f, openGate);
   const auto fineOff = AhegaoExpression::Add(
    AhegaoExpression::Scale(ahegao.frame.forward, w.tongueFwdMm * 0.001f * ahegao.mouthTravelScale * fineGate),
    AhegaoExpression::Scale(ahegao.frame.up, w.tongueUpMm * 0.001f * ahegao.mouthTravelScale * fineGate));
   const auto headOffset = AhegaoExpression::Add(
    AhegaoExpression::SmcGlideTongueOffset(ahegao.frame, ahegao.mouthTravelScale, openGate, w.tongue, w.clock),
    fineOff);
   if (AhegaoExpression::Length(headOffset) > 1e-6f) {
    for (auto& tongue : ahegao.tongues) {
     if (!Living(tongue.bone) || !Value(LocalPosition, tongue.bone, tongue.basePos) || !PoseMath::Finite(tongue.basePos)) continue;
     const auto posOffset = AhegaoExpression::ToParentSpace(tongue.parentFromHead, headOffset);
     tongue.writtenPos = AhegaoExpression::Add(tongue.basePos, posOffset);
     if (PoseMath::Finite(tongue.writtenPos)) {
      void* args[]{&tongue.writtenPos};
      Call(SetLocalPosition, tongue.bone, args, &tongue.moved);
     }
    }
   }
  }
 } else {
  float tongueOralGate = liveMouthW;
  if (useSculptedMouth) {
   const float effGate = w.presetMouthGate * breathFactor;
   tongueOralGate = std::clamp(-w.sculptedMouth.teethUpMm / 5.6f, 0.f, 1.15f) * w.presetMouthGate;
   if (!ahegao.calibratedMouth.empty()) {
    for (auto& mb : ahegao.calibratedMouth) {
     if (!Living(mb.state.bone) || !Value(LocalPosition, mb.state.bone, mb.state.basePos) || !PoseMath::Finite(mb.state.basePos)) continue;
     const auto headOffset = AhegaoExpression::SculptedSpatialMouthOffset(
      ahegao.frame, mb.role, mb.lateralRatio, ahegao.mouthTravelScale, w.sculptedMouth, effGate);
     const auto localOffset = AhegaoExpression::ToParentSpace(mb.state.parentFromHead, headOffset);
     mb.state.writtenPos = AhegaoExpression::Add(mb.state.basePos, localOffset);
     if (PoseMath::Finite(mb.state.writtenPos)) {
      void* args[]{&mb.state.writtenPos};
      Call(SetLocalPosition, mb.state.bone, args, &mb.state.moved);
     }
    }
    applyJawAdjustment(w.sculptedMouth, effGate);
   } else if (Living(ahegao.fallbackJaw.bone) && Rotation(ahegao.fallbackJaw.bone, ahegao.fallbackJaw.baseRot)) {
    const float openEq = std::clamp(-w.sculptedMouth.lowerCenterUpMm / 7.2f, 0.f, 1.15f) * effGate;
    const auto headDelta = AhegaoExpression::FallbackJawDelta(ahegao.frame, openEq);
    const auto delta = AhegaoExpression::ToParentSpace(ahegao.fallbackJaw.parentFromHead, headDelta);
    ahegao.fallbackJaw.writtenRot = PoseMath::Multiply(delta, ahegao.fallbackJaw.baseRot);
    if (PoseMath::Normalize(ahegao.fallbackJaw.writtenRot))
     ahegao.fallbackJaw.rotated = WriteRotation(ahegao.fallbackJaw.bone, ahegao.fallbackJaw.writtenRot);
   }
  } else if (liveMouthW > 0.001f && !mouthOwned) {
   if (!ahegao.calibratedMouth.empty()) {
    for (auto& mb : ahegao.calibratedMouth) {
     if (!Living(mb.state.bone) || !Value(LocalPosition, mb.state.bone, mb.state.basePos) || !PoseMath::Finite(mb.state.basePos)) continue;
     const auto headOffset = AhegaoExpression::SpatialMouthOffset(
      ahegao.frame, mb.role, mb.lateralRatio, ahegao.mouthTravelScale, liveMouthW);
     const auto localOffset = AhegaoExpression::ToParentSpace(mb.state.parentFromHead, headOffset);
     mb.state.writtenPos = AhegaoExpression::Add(mb.state.basePos, localOffset);
     if (PoseMath::Finite(mb.state.writtenPos)) {
      void* args[]{&mb.state.writtenPos};
      Call(SetLocalPosition, mb.state.bone, args, &mb.state.moved);
     }
    }
    if (Living(ahegao.jawHinge.bone) && Rotation(ahegao.jawHinge.bone, ahegao.jawHinge.baseRot)) {
     const auto headDelta = AhegaoExpression::SubtleJawHingeDelta(ahegao.frame, liveMouthW);
     const auto delta = AhegaoExpression::ToParentSpace(ahegao.jawHinge.parentFromHead, headDelta);
     ahegao.jawHinge.writtenRot = PoseMath::Multiply(delta, ahegao.jawHinge.baseRot);
     if (PoseMath::Normalize(ahegao.jawHinge.writtenRot))
      ahegao.jawHinge.rotated = WriteRotation(ahegao.jawHinge.bone, ahegao.jawHinge.writtenRot);
    }
   } else if (Living(ahegao.fallbackJaw.bone) && Rotation(ahegao.fallbackJaw.bone, ahegao.fallbackJaw.baseRot)) {
    const auto headDelta = AhegaoExpression::FallbackJawDelta(ahegao.frame, liveMouthW);
    const auto delta = AhegaoExpression::ToParentSpace(ahegao.fallbackJaw.parentFromHead, headDelta);
    ahegao.fallbackJaw.writtenRot = PoseMath::Multiply(delta, ahegao.fallbackJaw.baseRot);
    if (PoseMath::Normalize(ahegao.fallbackJaw.writtenRot))
     ahegao.fallbackJaw.rotated = WriteRotation(ahegao.fallbackJaw.bone, ahegao.fallbackJaw.writtenRot);
   }
  }

  // Oral-cavity tongue follows open teeth naturally (-3.8 mm down), and subtly glides to the inner lower lip when Tongue toggle is ON.
  if ((tongueOralGate > 0.001f || w.tongue > 0.001f || std::abs(w.tongueFwdMm) > 0.01f || std::abs(w.tongueUpMm) > 0.01f) && !mouthOwned) {
   const float fineGate = AhegaoExpression::SmoothStep(0.05f, 0.35f, tongueOralGate);
   const auto fineOff = AhegaoExpression::Add(
    AhegaoExpression::Scale(ahegao.frame.forward, w.tongueFwdMm * 0.001f * ahegao.mouthTravelScale * fineGate),
    AhegaoExpression::Scale(ahegao.frame.up, w.tongueUpMm * 0.001f * ahegao.mouthTravelScale * fineGate));
   const auto headOffset = AhegaoExpression::Add(
    AhegaoExpression::InnerLipTongueOffset(ahegao.frame, ahegao.mouthTravelScale, tongueOralGate, w.tongue, w.clock),
    fineOff);
   if (AhegaoExpression::Length(headOffset) > 1e-6f) {
    for (auto& tongue : ahegao.tongues) {
     if (!Living(tongue.bone) || !Value(LocalPosition, tongue.bone, tongue.basePos) || !PoseMath::Finite(tongue.basePos)) continue;
     const auto posOffset = AhegaoExpression::ToParentSpace(tongue.parentFromHead, headOffset);
     tongue.writtenPos = AhegaoExpression::Add(tongue.basePos, posOffset);
     if (PoseMath::Finite(tongue.writtenPos)) {
      void* args[]{&tongue.writtenPos};
      Call(SetLocalPosition, tongue.bone, args, &tongue.moved);
     }
    }
   }
  }
 }

 if (w.blush > 0.001f) {
  ApplyAhegaoBlush(w.blush, ahegao.settings.blushIndex);
 }

 const std::string roleName = CharacterNames::Name(ahegao.identity);
 if (ahegao.mouthYielded) {
  ahegao.status = "表情已套用：" + roleName + "（嘴部吸附優先）";
 } else if ((ahegao.settings.blushMode != 0 || ahegao.settings.climaxPreset != 0) && w.blush > 0.01f && ahegao.blushSlots.empty()) {
  ahegao.status = "表情已套用：" + roleName + "（未偵測到原生臉紅材質）";
 } else {
  ahegao.status = "表情已套用：" + roleName;
 }
}
