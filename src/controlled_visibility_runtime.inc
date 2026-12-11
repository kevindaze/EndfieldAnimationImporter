// Controlled character visibility modes:
//   0 = Full (主控全部顯示)
//   1 = HideHead (主控頭部隱藏)
//   2 = PenisOnly (主控僅陰莖顯示 — zero-scales non-penis Ryu submeshes live via EFMI buffer, plus vanilla D3D11 skip for endmin dih out)
//   3 = HideAll (主控不顯示 — Unity Renderer.enabled = false, keeps Bip001 bones live)

struct ControlledVisibilityState {
 int mode = 0;
 std::unique_ptr<Pins> pins;
 void* modelGo = nullptr;
 void* headBone = nullptr;
 bool headHidden = false;
 PoseMath::Vector3 baseHeadScale{1.f, 1.f, 1.f};
 std::vector<void*> hiddenRenderers;
 bool drawFilterBuilt = false;
 void* drawFilterModelGo = nullptr;
 uint64_t efmiScanVersion = 0;
 bool liveMeshZeroed = false;
} controlledVis;

uint64_t efmiScanGeneration = 0;

bool IsPenisAttachmentLabel(const std::string& lowerLabel) {
 return lowerLabel == "component 10 ryu mat06_07" ||
        lowerLabel == "component 10 ryu mat06" ||
        lowerLabel == "component 10 ryu mat07" ||
        lowerLabel == "component 9 / dih" ||
        lowerLabel == "component 9 / weap";
}

// Applies zero-scale (all-zero transform) to non-penis submeshes of the Ryu mod inside a temporary Scan copy.
// Keeps penis & testicles (Mat06_07 / Mat06+Mat07) completely untouched with the user's live scale/offset/rotation.
bool ApplyPenisOnlyLiveOverlay(EfmiBridge::Scan& scan, bool restoreOriginal = false) {
 const auto att = FindAttachmentMesh(scan);
 if (!att.mesh || !att.mod || !att.ryu) return false;
 for (auto& mod : scan.mods) {
  if (mod.file != att.mod->file) continue;
  bool touched = false;
  for (auto& m : mod.meshes) {
   if (!m.supported) continue;
   const auto lower = EfmiBridge::Lower(EfmiBridge::MeshLabel(m.name));
   if (IsPenisAttachmentLabel(lower)) continue;
   if (!restoreOriginal) {
    m.values = {0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f};
   }
   m.dirty = true;
   touched = true;
  }
  return touched;
 }
 return false;
}

void RestorePenisOnlyLiveMesh() {
 if (!controlledVis.liveMeshZeroed) return;
 controlledVis.liveMeshZeroed = false;
 if (efmiScan.mods.empty()) return;
 auto scanCopy = efmiScan;
 if (ApplyPenisOnlyLiveOverlay(scanCopy, true)) {
  if (!liveExternalMesh) liveExternalMesh = new ExternalMesh::LiveBuffers;
  liveExternalMesh->Queue(scanCopy, false);
  liveExternalMesh->Flush();
  if (!mouthContact.sourceBytes.empty()) PrepareMouthGeometry();
  Log("[ControlledVis] Restored Ryu live mesh buffer from PenisOnly");
 }
}

void RestoreControlledVisibilityHead() {
 if (controlledVis.headHidden && Living(controlledVis.headBone)) {
  WriteValue(SetLocalScale, controlledVis.headBone, controlledVis.baseHeadScale);
 }
 controlledVis.headHidden = false;
}

void RestoreControlledVisibilityRenderers() {
 if (methods[RendererSetEnabled].resolved.method_info) {
  for (void* r : controlledVis.hiddenRenderers) {
   if (!Living(r)) continue;
   bool en = true;
   void* args[]{&en};
   Call(RendererSetEnabled, r, args);
  }
 }
 controlledVis.hiddenRenderers.clear();
}

void ClearControlledVisibilityCache() {
 RestoreControlledVisibilityHead();
 RestoreControlledVisibilityRenderers();
 RestorePenisOnlyLiveMesh();
 EaiLiquidD3D::ClearDrawSkipRules();
 controlledVis.pins.reset();
 controlledVis.modelGo = nullptr;
 controlledVis.headBone = nullptr;
 controlledVis.drawFilterBuilt = false;
 controlledVis.drawFilterModelGo = nullptr;
}

void RemoveControlledVisibilityLayer() {
 RestoreControlledVisibilityHead();
}

void SetControlledVisibilityMode(int newMode) {
 newMode = std::clamp(newMode, 0, 3);
 if (newMode == controlledVis.mode) return;
 controlledVis.mode = newMode;
 controlledVis.drawFilterBuilt = false;
 if (newMode != 2) {
  EaiLiquidD3D::ClearDrawSkipRules();
  RestorePenisOnlyLiveMesh();
 }
}

uint32_t EfmiResourceByteWidth(const EfmiBridge::Mod& mod, const std::string& resourceName) {
 if (resourceName.empty()) return 0;
 auto it = mod.resources.find(resourceName);
 if (it == mod.resources.end() || it->second.file.empty()) return 0;
 try {
  const auto path = ExternalMesh::ResourceFile(mod, it->second);
  const auto sz = std::filesystem::file_size(path);
  return sz > 0 && sz <= UINT32_MAX ? static_cast<uint32_t>(sz) : 0u;
 } catch (...) {
  return 0u;
 }
}

void ActivatePenisOnlyMode(void* currentModelGo) {
 if (efmiScan.folder.empty()) EnsureAttachmentCatalog();
 const auto att = FindAttachmentMesh(efmiScan);
 if (!att.mesh || !att.mod) {
  EaiLiquidD3D::ClearDrawSkipRules();
  RestorePenisOnlyLiveMesh();
  panelStatus = "未偵測到 Ryu 或 endmin dih out 陰莖模型";
  Log("[ControlledVis] PenisOnly: no Ryu / endmin dih out attachment mesh detected");
  return;
 }

 // Case 1: Ryu — collapse all non-penis submeshes (Mat00..Mat05, Mat08) to 0 scale in live EFMI VB0 buffer!
 // Penis + testicles (Mat06_07 / Mat06+Mat07) have 0 shared vertices with the body and stay 100% intact.
 if (att.ryu) {
  EaiLiquidD3D::ClearDrawSkipRules();
  auto scanCopy = efmiScan;
  if (ApplyPenisOnlyLiveOverlay(scanCopy, false)) {
   if (!liveExternalMesh) liveExternalMesh = new ExternalMesh::LiveBuffers;
   liveExternalMesh->Queue(scanCopy, false);
   liveExternalMesh->Flush();
   controlledVis.liveMeshZeroed = true;
   if (!mouthContact.sourceBytes.empty()) PrepareMouthGeometry();
   Log("[ControlledVis] PenisOnly active (Ryu live zero-scale): mod=" + att.mod->name);
  }
  return;
 }

 // Case 2: endmin dih out — skip vanilla Unity SkinnedMeshRenderer submeshes downstream of EFMI.
 std::vector<EaiLiquidD3D::DrawSkipRule> rules;
 const uint32_t attIbWidth = EfmiResourceByteWidth(*att.mod, att.mesh->indexResource);
 if (Living(currentModelGo) && skinnedRenderer.type_object &&
     methods[SharedMesh].resolved.method_info && methods[MeshGetIndexCount].resolved.method_info) {
  Pins localPins;
  bool includeInactive = true;
  void* compArgs[]{skinnedRenderer.type_object, &includeInactive};
  void* arr = localPins.Keep(Call(Components, currentModelGo, compArgs));
  int dim = 0, count = 0;
  void* lenArgs[]{&dim};
  if (arr && Value(Length, arr, count, lenArgs) && count > 0 && count <= 256) {
   for (int i = 0; i < count; ++i) {
    void* idxArgs[]{&i};
    void* ren = localPins.Keep(Call(Item, arr, idxArgs));
    if (!Living(ren)) continue;
    void* mesh = localPins.Keep(Call(SharedMesh, ren));
    if (!Living(mesh)) continue;
    int subCount = 1;
    if (methods[MeshGetSubMeshCount].resolved.method_info) {
     Value(MeshGetSubMeshCount, mesh, subCount);
     subCount = std::clamp(subCount, 1, 32);
    }
    for (int sub = 0; sub < subCount; ++sub) {
     uint32_t idxCount = 0;
     void* subArgs[]{&sub};
     if (!Value(MeshGetIndexCount, mesh, idxCount, subArgs) || idxCount == 0) continue;
     uint32_t idxStart = 0;
     if (methods[MeshGetIndexStart].resolved.method_info) {
      Value(MeshGetIndexStart, mesh, idxStart, subArgs);
     }
     if (idxCount == att.mesh->count && idxStart == att.mesh->start) continue;
     EaiLiquidD3D::DrawSkipRule rule{};
     rule.indexCount = idxCount;
     rule.startIndex = idxStart;
     rule.baseVertex = 0;
     rule.ibByteWidth = 0;
     rule.excludeIbByteWidth = attIbWidth;
     rule.matchBaseVertex = false;
     rules.push_back(rule);
    }
   }
  }
 }

 EaiLiquidD3D::SetDrawSkipRules(rules);
 Log("[ControlledVis] PenisOnly active (endmin dih out): mod=" + att.mod->name +
     " rules=" + std::to_string(rules.size()));
}

void ApplyControlledVisibility() {
 void* main = Call(Main);
 void* model = main ? Call(Model, main) : nullptr;
 void* go = model ? Call(ModelGo, model) : nullptr;
 if (!Living(go)) {
  if (controlledVis.modelGo) ClearControlledVisibilityCache();
  return;
 }

 if (go != controlledVis.modelGo) {
  RestoreControlledVisibilityHead();
  RestoreControlledVisibilityRenderers();
  controlledVis.pins = std::make_unique<Pins>();
  controlledVis.modelGo = controlledVis.pins->Keep(go);
  controlledVis.headBone = nullptr;
  void* root = Call(GoTransform, go);
  if (Living(root)) {
   void* pRoot = controlledVis.pins->Keep(root);
   int budget = 4096;
   void* hb = BreastFind(pRoot, "Bip001_Head", *controlledVis.pins, budget);
   if (Living(hb)) controlledVis.headBone = hb;
  }
 }

 const int mode = controlledVis.mode;
 if (mode == 0) {
  if (!controlledVis.hiddenRenderers.empty()) RestoreControlledVisibilityRenderers();
  if (controlledVis.liveMeshZeroed) RestorePenisOnlyLiveMesh();
  if (controlledVis.drawFilterBuilt) {
   EaiLiquidD3D::ClearDrawSkipRules();
   controlledVis.drawFilterBuilt = false;
  }
  return;
 }

 if (mode == 1) {
  if (!controlledVis.hiddenRenderers.empty()) RestoreControlledVisibilityRenderers();
  if (controlledVis.liveMeshZeroed) RestorePenisOnlyLiveMesh();
  if (controlledVis.drawFilterBuilt) {
   EaiLiquidD3D::ClearDrawSkipRules();
   controlledVis.drawFilterBuilt = false;
  }
  if (!Living(controlledVis.headBone)) {
   void* root = Call(GoTransform, go);
   if (Living(root)) {
    void* pRoot = controlledVis.pins->Keep(root);
    int budget = 4096;
    void* hb = BreastFind(pRoot, "Bip001_Head", *controlledVis.pins, budget);
    if (Living(hb)) controlledVis.headBone = hb;
   }
  }
  if (Living(controlledVis.headBone)) {
   PoseMath::Vector3 curScale{1.f, 1.f, 1.f};
   if (Value(LocalScale, controlledVis.headBone, curScale)) {
    if (!controlledVis.headHidden && !vrState.fpHeadHidden &&
        curScale.x > 0.05f && curScale.y > 0.05f && curScale.z > 0.05f) {
     controlledVis.baseHeadScale = curScale;
    }
    const PoseMath::Vector3 tiny{0.001f, 0.001f, 0.001f};
    if (WriteValue(SetLocalScale, controlledVis.headBone, tiny)) {
     controlledVis.headHidden = true;
    }
   }
  }
  return;
 }

 if (mode == 2) {
  if (!controlledVis.hiddenRenderers.empty()) RestoreControlledVisibilityRenderers();
  if (!controlledVis.drawFilterBuilt ||
      controlledVis.drawFilterModelGo != controlledVis.modelGo ||
      controlledVis.efmiScanVersion != efmiScanGeneration) {
   ActivatePenisOnlyMode(go);
   controlledVis.drawFilterBuilt = true;
   controlledVis.drawFilterModelGo = controlledVis.modelGo;
   controlledVis.efmiScanVersion = efmiScanGeneration;
  }
  return;
 }

 if (mode == 3) {
  if (controlledVis.liveMeshZeroed) RestorePenisOnlyLiveMesh();
  if (controlledVis.drawFilterBuilt) {
   EaiLiquidD3D::ClearDrawSkipRules();
   controlledVis.drawFilterBuilt = false;
  }
  if (rendererClass.type_object &&
      methods[RendererGetEnabled].resolved.method_info &&
      methods[RendererSetEnabled].resolved.method_info) {
   Pins localPins;
   bool includeInactive = true;
   void* compArgs[]{rendererClass.type_object, &includeInactive};
   void* arr = localPins.Keep(Call(Components, go, compArgs));
   int dim = 0, count = 0;
   void* lenArgs[]{&dim};
   if (arr && Value(Length, arr, count, lenArgs) && count > 0 && count <= 256) {
    for (int i = 0; i < count; ++i) {
     void* idxArgs[]{&i};
     void* ren = localPins.Keep(Call(Item, arr, idxArgs));
     if (!Living(ren)) continue;
     bool en = false;
     if (!Value(RendererGetEnabled, ren, en) || !en) continue;
     bool off = false;
     void* offArgs[]{&off};
     Call(RendererSetEnabled, ren, offArgs);
     if (std::find(controlledVis.hiddenRenderers.begin(), controlledVis.hiddenRenderers.end(), ren) ==
         controlledVis.hiddenRenderers.end()) {
      void* pinned = controlledVis.pins->Keep(ren);
      if (pinned) controlledVis.hiddenRenderers.push_back(pinned);
     }
    }
   }
  }
 }
}
