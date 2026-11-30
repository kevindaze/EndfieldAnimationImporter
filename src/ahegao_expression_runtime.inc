// Test Ahegao expression layer.
// Enforces strict priority: MouthAttachment > EaiExpression > Arknights default expression.
// Included inside diagnostic.cpp's anonymous namespace so it shares IL2CPP helpers and state.

struct AhegaoRuntime {
 bool enabled = false;
 bool mouthYielded = false;
 AhegaoExpression::BlendWeights weights{};
 std::string status = "啊黑顏未啟用";
 std::string identity;
 std::unique_ptr<Pins> pins;
 void* model = nullptr;
 void* root = nullptr;
 void* head = nullptr;
 AhegaoExpression::HeadFrame frame{};
 float mouthTravelScale = 1.f;
 ULONGLONG lastScan = 0;

 struct TrackedBone {
  void* bone = nullptr;
  PoseMath::Vector3 basePos{}, writtenPos{};
  PoseMath::Quaternion baseRot{}, writtenRot{};
  PoseMath::Vector3 baseScale{1, 1, 1}, writtenScale{1, 1, 1};
  bool moved = false, rotated = false, scaled = false;
 };
 struct EyeBone { TrackedBone state; bool left = true; };
 struct LidBone { TrackedBone state; int index = 0; };
 struct BrowBone { TrackedBone state; bool left = true, line = false; int index = 0; };
 struct MouthBone { TrackedBone state; const AhegaoExpression::NativeMouthPoseBone* open = nullptr; const AhegaoExpression::NativeMouthPoseBone* rest = nullptr; };
 struct TongueBone { TrackedBone state; int segment = 0; };

 std::vector<EyeBone> eyes;
 std::vector<TrackedBone> highlights;
 std::vector<TrackedBone> pupils;
 std::vector<LidBone> lowerLids;
 std::vector<BrowBone> brows;
 std::vector<MouthBone> calibratedMouth;
 TrackedBone fallbackJaw{};
 std::vector<TongueBone> tongues;
} ahegao;

bool MouthAttachmentOwnsMouth() {
 return mouthContact.target == MouthContact::Attachment::Mouth &&
  (mouthContact.following || mouthContact.lips.touching || mouthContact.lips.opening >= 0.002f || mouthContact.wrote);
}

void RestoreAhegaoBone(AhegaoRuntime::TrackedBone& bone) {
 if (!bone.moved && !bone.rotated && !bone.scaled) return;
 if (Living(bone.bone)) {
  PoseMath::Vector3 currentPos{};
  PoseMath::Quaternion currentRot{};
  if (bone.moved && Value(LocalPosition, bone.bone, currentPos) && PoseMath::SamePosition(currentPos, bone.writtenPos)) {
   void* args[]{&bone.basePos};
   Call(SetLocalPosition, bone.bone, args);
  }
  if (bone.rotated && Rotation(bone.bone, currentRot) && PoseMath::SameRotation(currentRot, bone.writtenRot)) {
   WriteRotation(bone.bone, bone.baseRot);
  }
  if (bone.scaled && methods[LocalScale].resolved.method_info && methods[SetLocalScale].resolved.method_info &&
      Value(LocalScale, bone.bone, currentPos) && PoseMath::SamePosition(currentPos, bone.writtenScale)) {
   void* args[]{&bone.baseScale};
   Call(SetLocalScale, bone.bone, args);
  }
 }
 bone.moved = bone.rotated = bone.scaled = false;
}

void RemoveAhegaoLayer() {
 for (auto& b : ahegao.tongues) RestoreAhegaoBone(b.state);
 RestoreAhegaoBone(ahegao.fallbackJaw);
 for (auto& b : ahegao.calibratedMouth) RestoreAhegaoBone(b.state);
 for (auto& b : ahegao.brows) RestoreAhegaoBone(b.state);
 for (auto& b : ahegao.lowerLids) RestoreAhegaoBone(b.state);
 for (auto& b : ahegao.pupils) RestoreAhegaoBone(b);
 for (auto& b : ahegao.highlights) RestoreAhegaoBone(b);
 for (auto& b : ahegao.eyes) RestoreAhegaoBone(b.state);
}

void ClearAhegao(bool restore = true) {
 if (restore) RemoveAhegaoLayer();
 ahegao.pins.reset();
 ahegao.model = ahegao.root = ahegao.head = nullptr;
 ahegao.identity.clear();
 ahegao.frame = {};
 ahegao.mouthTravelScale = 1.f;
 ahegao.mouthYielded = false;
 ahegao.eyes.clear();
 ahegao.highlights.clear();
 ahegao.pupils.clear();
 ahegao.lowerLids.clear();
 ahegao.brows.clear();
 ahegao.calibratedMouth.clear();
 ahegao.fallbackJaw = {};
 ahegao.tongues.clear();
}

Presets::Json AhegaoJson() {
 return {
  {"enabled", ahegao.enabled},
  {"status", ahegao.status},
  {"mouth_yielded", ahegao.mouthYielded},
  {"active", ahegao.weights.eye > 0.001f}
 };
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

 auto findDirectChild = [&](std::string_view name) -> void* {
  void* found = nullptr;
  for (const auto& b : bones) {
   if (b.info.name != name) continue;
   if (Call(Parent, b.bone) != head) continue;
   if (found) return nullptr;
   found = b.bone;
  }
  return found;
 };
 auto findAnyUnderHead = [&](std::string_view name) -> void* {
  void* found = nullptr;
  for (const auto& b : bones) {
   if (b.info.name != name) continue;
   if (found) return nullptr;
   found = b.bone;
  }
  return found;
 };

 void* eyeLf = findDirectChild("eyeLfJoint");
 void* eyeRt = findDirectChild("eyeRtJoint");
 void* lipMup = findDirectChild("lipMupJoint");
 void* jaw = findDirectChild("jawJoint");
 PoseMath::Vector3 eyeLfPos{}, eyeRtPos{}, anchorPos{};
 if (!Living(eyeLf) || !Living(eyeRt) ||
     !Value(LocalPosition, eyeLf, eyeLfPos) || !Value(LocalPosition, eyeRt, eyeRtPos) ||
     !(Living(lipMup) ? Value(LocalPosition, lipMup, anchorPos) : (Living(jaw) && Value(LocalPosition, jaw, anchorPos)))) {
  ahegao.status = "角色缺少眼睛或嘴部骨架，無法套用啊黑顏";
  return false;
 }
 auto frame = AhegaoExpression::ComputeHeadFrame(eyeLfPos, eyeRtPos, anchorPos);
 if (!frame.valid) {
  ahegao.status = "臉部座標軸無法建立";
  return false;
 }

 ahegao.eyes.push_back({{eyeLf}, true});
 ahegao.eyes.push_back({{eyeRt}, false});

 for (const char* name : {"faceLfHighlightJoint", "faceRtHighlightJoint"}) {
  if (void* b = findAnyUnderHead(name); Living(b)) ahegao.highlights.push_back({b});
 }
 for (const char* name : {"faceLfPupilJoint", "faceRtPupilJoint"}) {
  if (void* b = findAnyUnderHead(name); Living(b)) ahegao.pupils.push_back({b});
 }

 for (const char* side : {"eyeLf0", "eyeRt0"}) {
  for (int idx : {6, 7, 8}) {
   const std::string name = std::string(side) + std::to_string(idx) + "Joint";
   if (void* b = findDirectChild(name); Living(b)) ahegao.lowerLids.push_back({{b}, idx});
  }
 }

 for (bool leftSide : {true, false}) {
  const std::string prefix = leftSide ? "browLf0" : "browRt0";
  for (int idx = 1; idx <= 5; ++idx) {
   if (void* b = findDirectChild(prefix + std::to_string(idx) + "Joint"); Living(b))
    ahegao.brows.push_back({{b}, leftSide, false, idx});
  }
  const std::string linePrefix = leftSide ? "browLineLf0" : "browLineRt0";
  for (int idx = 1; idx <= 3; ++idx) {
   if (void* b = findDirectChild(linePrefix + std::to_string(idx) + "Joint"); Living(b))
    ahegao.brows.push_back({{b}, leftSide, true, idx});
  }
 }

 // Bind the 22-bone calibrated native mouth pose (verified in-game on Pelica and scaled by mouth width).
 std::vector<AhegaoRuntime::MouthBone> mouthBinding;
 PoseMath::Vector3 leftCorner{}, rightCorner{}, refLeft{}, refRight{};
 bool mouthComplete = true;
 for (size_t i = 0; i < std::size(AhegaoExpression::PerlicaOpenMouth); ++i) {
  const auto& openSample = AhegaoExpression::PerlicaOpenMouth[i];
  const auto& restSample = AhegaoExpression::PerlicaRestMouth[i];
  void* target = findDirectChild(openSample.name);
  if (!Living(target)) {
   mouthComplete = false;
   break;
  }
  mouthBinding.push_back({{target}, &openSample, &restSample});
  if (std::string_view(openSample.name) == "lipLup1Joint") {
   if (!Value(LocalPosition, target, leftCorner) || !PoseMath::Finite(leftCorner)) { mouthComplete = false; break; }
   refLeft = restSample.position;
  }
  if (std::string_view(openSample.name) == "lipRup1Joint") {
   if (!Value(LocalPosition, target, rightCorner) || !PoseMath::Finite(rightCorner)) { mouthComplete = false; break; }
   refRight = restSample.position;
  }
 }

 float mouthScale = 1.f;
 if (mouthComplete) {
  if (targetId != "chr_0004_pelica") {
   const auto span = AhegaoExpression::Subtract(leftCorner, rightCorner);
   const auto refSpan = AhegaoExpression::Subtract(refLeft, refRight);
   const float width = AhegaoExpression::Length(span);
   const float refWidth = AhegaoExpression::Length(refSpan);
   if (refWidth > 1e-5f && width > 1e-5f) {
    const float ratio = width / refWidth;
    if (ratio >= 0.5f && ratio <= 2.0f && AhegaoExpression::Dot(span, refSpan) >= 0.90f * width * refWidth) {
     mouthScale = ratio;
    } else {
     mouthComplete = false;
    }
   } else {
    mouthComplete = false;
   }
  }
 }
 if (mouthComplete) {
  ahegao.calibratedMouth = std::move(mouthBinding);
  ahegao.mouthTravelScale = mouthScale;
 } else if (Living(jaw)) {
  ahegao.fallbackJaw = {jaw};
  ahegao.mouthTravelScale = frame.eyeScale;
 }

 if (void* t1 = findDirectChild("TongueMd01Joint"); Living(t1)) ahegao.tongues.push_back({{t1}, 1});
 if (void* t2 = findDirectChild("TongueMd02Joint"); Living(t2)) ahegao.tongues.push_back({{t2}, 2});

 ahegao.pins = std::move(pins);
 ahegao.model = model;
 ahegao.root = root;
 ahegao.head = head;
 ahegao.identity = targetId;
 ahegao.frame = frame;

 Log("Ahegao bound: " + targetId +
     " eyes=" + std::to_string(ahegao.eyes.size()) +
     " highlights=" + std::to_string(ahegao.highlights.size()) +
     " pupils=" + std::to_string(ahegao.pupils.size()) +
     " lower_lids=" + std::to_string(ahegao.lowerLids.size()) +
     " brows=" + std::to_string(ahegao.brows.size()) +
     " mouth=" + std::to_string(ahegao.calibratedMouth.size()) +
     " fallback_jaw=" + std::to_string(Living(ahegao.fallbackJaw.bone)) +
     " tongue=" + std::to_string(ahegao.tongues.size()) +
     " eye_scale=" + std::to_string(frame.eyeScale) +
     " mouth_scale=" + std::to_string(ahegao.mouthTravelScale));
 return true;
}

void PumpAhegao(float dt) {
 const bool mouthOwned = MouthAttachmentOwnsMouth();
 ahegao.mouthYielded = ahegao.enabled && mouthOwned;
 ahegao.weights = AhegaoExpression::StepWeights(ahegao.weights, ahegao.enabled, mouthOwned, dt);

 if (!ahegao.enabled && ahegao.weights.eye <= 0.001f && ahegao.weights.mouth <= 0.001f) {
  if (ahegao.pins) ClearAhegao();
  ahegao.status = "啊黑顏未啟用";
  return;
 }

 // Locate active partner (prefer live playing pose partner, fallback to selected/spawned draft target).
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
   }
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

 const float eyeW = ahegao.weights.eye;
 const float mouthW = ahegao.weights.mouth;
 const bool canScale = methods[LocalScale].resolved.method_info && methods[SetLocalScale].resolved.method_info;

 if (eyeW > 0.001f) {
  for (auto& eye : ahegao.eyes) {
   if (!Living(eye.state.bone) || !Rotation(eye.state.bone, eye.state.baseRot)) continue;
   const auto delta = AhegaoExpression::EyeDeltaRotation(ahegao.frame, eye.left, eyeW);
   eye.state.writtenRot = PoseMath::Multiply(delta, eye.state.baseRot);
   if (PoseMath::Normalize(eye.state.writtenRot))
    eye.state.rotated = WriteRotation(eye.state.bone, eye.state.writtenRot);
  }
  if (canScale) {
   for (auto& hl : ahegao.highlights) {
    if (!Living(hl.bone) || !Value(LocalScale, hl.bone, hl.baseScale) || !PoseMath::Finite(hl.baseScale)) continue;
    hl.writtenScale = AhegaoExpression::HighlightScale(hl.baseScale, eyeW);
    void* args[]{&hl.writtenScale};
    Call(SetLocalScale, hl.bone, args, &hl.scaled);
   }
   for (auto& pupil : ahegao.pupils) {
    if (!Living(pupil.bone) || !Value(LocalScale, pupil.bone, pupil.baseScale) || !PoseMath::Finite(pupil.baseScale)) continue;
    pupil.writtenScale = AhegaoExpression::PupilScale(pupil.baseScale, eyeW);
    void* args[]{&pupil.writtenScale};
    Call(SetLocalScale, pupil.bone, args, &pupil.scaled);
   }
  }
  for (auto& lid : ahegao.lowerLids) {
   if (!Living(lid.state.bone) || !Value(LocalPosition, lid.state.bone, lid.state.basePos) || !PoseMath::Finite(lid.state.basePos)) continue;
   lid.state.writtenPos = AhegaoExpression::Add(lid.state.basePos, AhegaoExpression::LowerLidOffset(ahegao.frame, lid.index, eyeW));
   void* args[]{&lid.state.writtenPos};
   Call(SetLocalPosition, lid.state.bone, args, &lid.state.moved);
  }
  for (auto& brow : ahegao.brows) {
   if (!Living(brow.state.bone) || !Value(LocalPosition, brow.state.bone, brow.state.basePos) || !PoseMath::Finite(brow.state.basePos)) continue;
   brow.state.writtenPos = AhegaoExpression::Add(brow.state.basePos, AhegaoExpression::BrowOffset(ahegao.frame, brow.left, brow.line, brow.index, eyeW));
   void* args[]{&brow.state.writtenPos};
   Call(SetLocalPosition, brow.state.bone, args, &brow.state.moved);
  }
 }

 // Mouth & tongue are strictly yielded when Mouth Attachment owns the mouth.
 if (mouthW > 0.001f && !mouthOwned) {
  if (!ahegao.calibratedMouth.empty()) {
   for (auto& mb : ahegao.calibratedMouth) {
    if (!Living(mb.state.bone)) continue;
    if (!Value(LocalPosition, mb.state.bone, mb.state.basePos) || !PoseMath::Finite(mb.state.basePos)) continue;
    if (!Rotation(mb.state.bone, mb.state.baseRot)) continue;
    mb.state.baseScale = {1, 1, 1};
    const bool hasScale = canScale && Value(LocalScale, mb.state.bone, mb.state.baseScale) && PoseMath::Finite(mb.state.baseScale);
    const auto out = AhegaoExpression::CalibratedMouthOutput(
     {mb.state.basePos, mb.state.baseRot, mb.state.baseScale},
     *mb.rest, *mb.open, ahegao.mouthTravelScale, mouthW);
    if (PoseMath::Finite(out.position)) {
     mb.state.writtenPos = out.position;
     void* args[]{&mb.state.writtenPos};
     Call(SetLocalPosition, mb.state.bone, args, &mb.state.moved);
    }
    mb.state.writtenRot = out.rotation;
    mb.state.rotated = WriteRotation(mb.state.bone, mb.state.writtenRot);
    if (hasScale && PoseMath::Finite(out.scale) && !PoseMath::SamePosition(out.scale, mb.state.baseScale)) {
     mb.state.writtenScale = out.scale;
     void* args[]{&mb.state.writtenScale};
     Call(SetLocalScale, mb.state.bone, args, &mb.state.scaled);
    }
   }
  } else if (Living(ahegao.fallbackJaw.bone) && Rotation(ahegao.fallbackJaw.bone, ahegao.fallbackJaw.baseRot)) {
   const auto delta = AhegaoExpression::FallbackJawDelta(ahegao.frame, mouthW);
   ahegao.fallbackJaw.writtenRot = PoseMath::Multiply(delta, ahegao.fallbackJaw.baseRot);
   if (PoseMath::Normalize(ahegao.fallbackJaw.writtenRot))
    ahegao.fallbackJaw.rotated = WriteRotation(ahegao.fallbackJaw.bone, ahegao.fallbackJaw.writtenRot);
  }

  for (auto& tongue : ahegao.tongues) {
   if (!Living(tongue.state.bone)) continue;
   const auto delta = AhegaoExpression::TongueDelta(ahegao.frame, tongue.segment, ahegao.mouthTravelScale, mouthW);
   if (Value(LocalPosition, tongue.state.bone, tongue.state.basePos) && PoseMath::Finite(tongue.state.basePos)) {
    tongue.state.writtenPos = AhegaoExpression::Add(tongue.state.basePos, delta.positionOffset);
    void* args[]{&tongue.state.writtenPos};
    Call(SetLocalPosition, tongue.state.bone, args, &tongue.state.moved);
   }
   if (Rotation(tongue.state.bone, tongue.state.baseRot)) {
    tongue.state.writtenRot = PoseMath::Multiply(delta.headRotationDelta, tongue.state.baseRot);
    if (PoseMath::Normalize(tongue.state.writtenRot))
     tongue.state.rotated = WriteRotation(tongue.state.bone, tongue.state.writtenRot);
   }
  }
 }

 const std::string roleName = CharacterNames::Name(ahegao.identity);
 ahegao.status = mouthOwned
  ? ("啊黑顏已套用：" + roleName + "（嘴部吸附優先）")
  : ("啊黑顏已套用：" + roleName);
}
