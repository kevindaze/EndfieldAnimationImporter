// Viscous stringy ejaculation liquid runtime:
// Renders via a reusable pool of collider-free native Unity 3D Capsules & Spheres using
// Endfield's verified-visible HGRP/LitForward glossy milky-white material -> 100% guaranteed
// visibility, 100% real hardware Z-buffer foreground occlusion, zero physics collision,
// real game lighting/reflections, and native VR Dual-Eye Stereo!
struct LiquidPoolItem {
 void* go = nullptr;
 void* tr = nullptr;
 bool active = false;
};

struct LiquidRuntimeState {
 EjaculationLiquid::Simulation sim;
 std::unique_ptr<Pins> tipPins;
 void* tipPelvis = nullptr;
 void* tipModelGo = nullptr;
 ReferenceMatrix tipInverseBind{};
 bool tipInverseReady = false;
 PoseMath::Vector3 lastTipPos{};
 PoseMath::Vector3 lastTipDir{0.f, 0.25f, 1.f};
 float lastFloorY = 0.f;
 bool hasOrigin = false;
 bool sentNonEmpty = false;
 std::atomic_bool triggerPending{false};

 // Unity 3D collider-free primitive pool (verified visible in Endfield HGRenderPipeline!)
 std::unique_ptr<Pins> poolPins;
 void* material = nullptr;
 void* haloMaterial = nullptr;
 std::vector<LiquidPoolItem> capsules;
 std::vector<LiquidPoolItem> spheres;
 std::vector<LiquidPoolItem> halos;
 bool poolReady = false;
 bool poolFailed = false;
 bool shadersLogged = false;
 bool prevClimaxBurst = false;
 bool triedPrepareGeom = false;
 bool tipBindLogged = false;
 PoseMath::Vector3 lastOriginB{};

 // Partner body-collider bone cache for sticking anime cum streaks to face/hair/chest/pelvis/thighs!
 std::unique_ptr<Pins> partnerPins;
 void* partnerRoot = nullptr;
 void* partnerHead = nullptr;
 void* partnerSpine2 = nullptr;
 void* partnerPelvis = nullptr;
 void* partnerLThigh = nullptr;
 void* partnerLCalf = nullptr;
 void* partnerRThigh = nullptr;
 void* partnerRCalf = nullptr;
 std::vector<EjaculationLiquid::BodyCollider> bodyColliders;

 // Direct D3D11 custom HLSL smooth-fluid marker (1 single GameObject + unique 4x4 RenderTexture!)
 std::unique_ptr<Pins> d3dMarkerPins;
 void* d3dMarkerGo = nullptr;
 void* d3dMarkerTr = nullptr;
 void* d3dMarkerMat = nullptr;
 void* d3dMarkerRt = nullptr;
 bool d3dMarkerActive = false;
 bool d3dMarkerReady = false;
 bool d3dMarkerFailed = false;
 bool d3dTriedLitRetry = false;
 bool d3dDrawLogged = false;
 uint32_t d3dWaitFrames = 0;
 EjaculationLiquid::FluidMeshData fluidMesh;
 std::vector<const EjaculationLiquid::Simulation*> extraSims;
} liquidState;

void ClearLiquidOriginCache() {
 liquidState.tipPins.reset();
 liquidState.tipPelvis = nullptr;
 liquidState.tipModelGo = nullptr;
 liquidState.tipInverseReady = false;
 liquidState.tipBindLogged = false;
}

void ClearLiquidPartnerCache() {
 liquidState.partnerPins.reset();
 liquidState.partnerRoot = nullptr;
 liquidState.partnerHead = nullptr;
 liquidState.partnerSpine2 = nullptr;
 liquidState.partnerPelvis = nullptr;
 liquidState.partnerLThigh = nullptr;
 liquidState.partnerLCalf = nullptr;
 liquidState.partnerRThigh = nullptr;
 liquidState.partnerRCalf = nullptr;
 liquidState.bodyColliders.clear();
}

void ReleaseLiquidUnityMesh() {
 for (auto& it : liquidState.capsules) {
  if (it.go && Living(it.go)) { void* arg[]{it.go}; Call(ObjDestroy, nullptr, arg); }
 }
 for (auto& it : liquidState.spheres) {
  if (it.go && Living(it.go)) { void* arg[]{it.go}; Call(ObjDestroy, nullptr, arg); }
 }
 for (auto& it : liquidState.halos) {
  if (it.go && Living(it.go)) { void* arg[]{it.go}; Call(ObjDestroy, nullptr, arg); }
 }
 if (liquidState.material && Living(liquidState.material)) {
  void* arg[]{liquidState.material};
  Call(ObjDestroy, nullptr, arg);
 }
 if (liquidState.haloMaterial && Living(liquidState.haloMaterial)) {
  void* arg[]{liquidState.haloMaterial};
  Call(ObjDestroy, nullptr, arg);
 }
 liquidState.capsules.clear();
 liquidState.spheres.clear();
 liquidState.halos.clear();
 liquidState.poolPins.reset();
 liquidState.material = nullptr;
 liquidState.haloMaterial = nullptr;
 liquidState.poolReady = false;
}

void* MakeIl2CppArray(const void* elemClass, const void* srcBytes, size_t count, size_t elemSize) {
 if (!elemClass || !srcBytes || count == 0) return nullptr;
 HMODULE mod = GetModuleHandleW(L"GameAssembly.dll");
 if (!mod) return nullptr;
 using ArrayNewFn = void*(__fastcall*)(const void*, uintptr_t);
 auto arrayNew = reinterpret_cast<ArrayNewFn>(GetProcAddress(mod, "il2cpp_array_new"));
 if (!arrayNew) return nullptr;
 void* arr = arrayNew(elemClass, uintptr_t(count));
 if (!arr) return nullptr;
 // IL2CPP x64 Il2CppArraySize header is always 32 bytes (klass, monitor, bounds, max_length).
 std::memcpy(reinterpret_cast<uint8_t*>(arr) + 32, srcBytes, count * elemSize);
 return arr;
}

int LiquidShaderPropId(const char* name) {
 if (!runtime || !runtime->string_new || !methods[ShaderPropertyToId].resolved.method_info) return 0;
 void* s = runtime->string_new(runtime->context, name);
 if (!s) return 0;
 void* args[]{s};
 int idVal = 0;
 return Value(ShaderPropertyToId, nullptr, idVal, args) ? idVal : 0;
}

struct UnityColor { float r, g, b, a; };
struct UnityVec2 { float x, y; };
struct UnityBounds { PoseMath::Vector3 center; PoseMath::Vector3 extents; };

void TuneLiquidMaterial(void* mat) {
 if (!mat || !Living(mat)) return;
 // Minimal safe tuning: only tint _BaseColor & bind white albedo, WITHOUT stripping HGRP keywords or render-state flags!
 std::string applied;
 auto hasProp = [&](int pid) -> bool {
  if (!pid) return false;
  if (!methods[MaterialHasProperty].resolved.method_info) return true;
  bool has = false;
  void* hasArgs[]{&pid};
  return Value(MaterialHasProperty, mat, has, hasArgs) && has;
 };
 void* whiteTex = methods[Tex2DWhite].resolved.method_info ? Call(Tex2DWhite, nullptr) : nullptr;
 void* blackTex = methods[Tex2DBlack].resolved.method_info ? Call(Tex2DBlack, nullptr) : nullptr;
 auto setTex = [&](const char* name, void* tex, const char* tag) {
  if (!methods[MatSetTexId].resolved.method_info) return;
  int pid = LiquidShaderPropId(name);
  if (!hasProp(pid)) return;
  void* args[]{&pid, tex};
  Call(MatSetTexId, mat, args);
  applied += std::string(" ") + tag + ":" + name;
 };
 auto setCol = [&](const char* name, UnityColor c) {
  int pid = LiquidShaderPropId(name);
  if (!hasProp(pid)) return;
  void* args[]{&pid, &c};
  Call(MatSetColorId, mat, args);
  applied += std::string(" ") + name;
 };

 auto readStr = [&](void* s) -> std::string {
  char buf[256]{};
  if (s && runtime && runtime->copy_managed_string) {
   runtime->copy_managed_string(runtime->context, s, buf, sizeof(buf));
  }
  return buf;
 };
 // Enumerate EVERY texture slot on the cloned HGRP material so we catch Endfield's exact PBR/metallic map name!
 bool enumeratedTex = false;
 if (methods[MatGetTexPropNames].resolved.method_info && methods[Length].resolved.method_info &&
     methods[Item].resolved.method_info) {
  void* arr = Call(MatGetTexPropNames, mat);
  int count = 0, dim = 0;
  void* lenArgs[]{&dim};
  if (arr && Value(Length, arr, count, lenArgs) && count > 0 && count < 128) {
   enumeratedTex = true;
   for (int i = 0; i < count; ++i) {
    void* idxArgs[]{&i};
    void* strObj = Call(Item, arr, idxArgs);
    const std::string propName = readStr(strObj);
    if (propName.empty()) continue;
    if (propName == "_BaseMap" || propName == "_BaseColorMap" || propName == "_MainTex") {
     if (whiteTex) setTex(propName.c_str(), whiteTex, "white");
    } else if (propName.find("Normal") != std::string::npos || propName.find("Bump") != std::string::npos ||
               propName.find("bump") != std::string::npos || propName.find("normal") != std::string::npos) {
     setTex(propName.c_str(), nullptr, "clear");
    } else {
     // Bind blackTexture (R=0,G=0,B=0,A=1) to all metallic/PBR/mask/detail/emission maps -> ZERO metallic chrome!
     setTex(propName.c_str(), blackTex, "black");
    }
   }
  }
 }
 if (!enumeratedTex) {
  if (whiteTex) {
   setTex("_BaseMap", whiteTex, "white");
   setTex("_BaseColorMap", whiteTex, "white");
   setTex("_MainTex", whiteTex, "white");
  }
  setTex("_NormalMap", nullptr, "clear");
  setTex("_BumpMap", nullptr, "clear");
 }

 // Log shader float/color/texture property names once so we know Endfield's exact HGRP/LitForward controls
 if (methods[MaterialShader].resolved.method_info && methods[ShaderGetPropCount].resolved.method_info &&
     methods[ShaderGetPropName].resolved.method_info) {
  void* sh = Call(MaterialShader, mat);
  int pCount = 0;
  if (Living(sh) && Value(ShaderGetPropCount, sh, pCount) && pCount > 0 && pCount < 256) {
   std::string pList;
   const int lim = std::min(pCount, 48);
   for (int i = 0; i < lim; ++i) {
    void* idxArgs[]{&i};
    void* pStr = Call(ShaderGetPropName, sh, idxArgs);
    const std::string pn = readStr(pStr);
    if (!pn.empty()) {
     if (!pList.empty()) pList += ", ";
     pList += pn;
    }
   }
   Log("[Liquid] Shader properties (" + std::to_string(pCount) + "): " + pList);
  }
 }

 // Bright luminous anime milky-white (crisp bright warm ivory-white like cel-shaded anime cum, zero gray/green dullness!)
 setCol("_BaseColor", {2.35f, 2.32f, 2.24f, 1.00f});
 setCol("_Color", {2.35f, 2.32f, 2.24f, 1.00f});
 setCol("_EmissiveColor", {1.35f, 1.33f, 1.26f, 1.00f});
 setCol("_EmissionColor", {1.35f, 1.33f, 1.26f, 1.00f});
 auto setFlt = [&](const char* name, float v) {
  int pid = LiquidShaderPropId(name);
  if (!hasProp(pid)) return;
  void* args[]{&pid, &v};
  Call(MatSetFloatId, mat, args);
  applied += std::string(" ") + name + "=" + std::to_string(v).substr(0, 4);
 };
 // Keep HGRP/LitForward in its verified-visible Opaque forward pass (DO NOT force rq=3000 / _SURFACE_TYPE_TRANSPARENT!)
 setFlt("_Metallic", 0.00f);
 setFlt("_MetallicScale", 0.00f);
 setFlt("_OcclusionStrength", 0.00f);
 setFlt("_AOStrength", 0.00f);
 setFlt("_Smoothness", 0.86f);
 setFlt("_Roughness", 0.14f);
 setFlt("_CullMode", 0.0f);
 setFlt("_Cull", 0.0f);
 Log("[Liquid] Warm creamy HGRP/LitForward tune:" + (applied.empty() ? " (none)" : applied));
}

void* CreateLiquidMaterial(Pins& pins) {
 // Clone a REAL, forward/VFX-rendered HGRP Material from the live Endfield scene!
 // Unlike deferred static props (HGRP/Lit) or HGCharacter-bound skin (HGRP/CharacterNPR_Skin),
 // Endfield's Forward/VFX/LitWater shaders draw arbitrary dynamic MeshRenderers on Layer 0
 // with full hardware Z-buffer depth occlusion and native VR dual-eye stereo.
 if (materialClass.type_object && materialClass.class_info &&
     methods[ResourcesFindAll].resolved.method_info && methods[MatCtorCopy].resolved.method_info &&
     methods[MaterialShader].resolved.method_info &&
     methods[Length].resolved.method_info && methods[Item].resolved.method_info) {
  void* findArgs[]{materialClass.type_object};
  void* arr = Call(ResourcesFindAll, nullptr, findArgs);
  int count = 0, dim = 0;
  void* lenArgs[]{&dim};
  if (arr && Value(Length, arr, count, lenArgs) && count > 0 && count < 32768) {
   void* bestPrio[6]{};
   std::string bestName[6], bestShader[6];
   std::vector<std::string> uniqueShaders;
   for (int i = 0; i < count; ++i) {
    void* idxArgs[]{&i};
    void* cand = Call(Item, arr, idxArgs);
    if (!Living(cand)) continue;
    void* sh = Call(MaterialShader, cand);
    if (!Living(sh)) continue;
    const std::string shName = ObjectName(sh);
    if (shName.empty()) continue;
    if (uniqueShaders.size() < 35 &&
        std::find(uniqueShaders.begin(), uniqueShaders.end(), shName) == uniqueShaders.end()) {
     uniqueShaders.push_back(shName);
    }
    const std::string matName = ObjectName(cand);
    const bool looksMetallic =
     matName.find("chest") != std::string::npos || matName.find("metal") != std::string::npos ||
     matName.find("iron") != std::string::npos || matName.find("gold") != std::string::npos ||
     matName.find("steel") != std::string::npos;
    int prio = -1;
    // Always prefer verified-visible HGRP/LitForward first (HGRP/LitTransparent foliage materials do not draw on primitives!)
    if (shName == "HGRP/LitForward" && !looksMetallic) prio = 0;
    else if (shName == "HGRP/LitForward") prio = 1;
    else if (shName == "HGRP/LitWater") prio = 2;
    else if (shName == "HGRP/LitEffect") prio = 3;
    else if (shName == "HGRP/Unlit" || shName == "HGRP/SingleColor") prio = 4;
    if (prio >= 0 && !bestPrio[prio]) {
     bestPrio[prio] = pins.Keep(cand);
     bestName[prio] = matName;
     bestShader[prio] = shName;
    }
   }
   if (!liquidState.shadersLogged) {
    liquidState.shadersLogged = true;
    std::string list;
    for (size_t i = 0; i < uniqueShaders.size(); ++i) {
     if (i > 0) list += ", ";
     list += uniqueShaders[i];
    }
    Log("[Liquid] Scene material shaders: " + list);
   }
   for (int p = 0; p < 6; ++p) {
    if (!Living(bestPrio[p])) continue;
    // Prefer creating a BRAND NEW Material(shader) from HGRP/LitForward so ZERO metallic chest textures or keywords are inherited!
    if (methods[MatCtorShader].resolved.method_info) {
     void* sh = Call(MaterialShader, bestPrio[p]);
     if (Living(sh)) {
      void* freshMat = pins.Keep(runtime->object_new(runtime->context, materialClass.class_info));
      bool okFresh = false;
      void* shArgs[]{sh};
      if (freshMat) Call(MatCtorShader, freshMat, shArgs, &okFresh);
      if (freshMat && okFresh) {
       Log("[Liquid] Created FRESH clean Material from shader '" + bestShader[p] + "' (source='" + bestName[p] + "')");
       TuneLiquidMaterial(freshMat);
       return freshMat;
      }
     }
    }
    void* mat = pins.Keep(runtime->object_new(runtime->context, materialClass.class_info));
    bool ok = false;
    void* ctorArgs[]{bestPrio[p]};
    if (mat) Call(MatCtorCopy, mat, ctorArgs, &ok);
    if (mat && ok) {
     Log("[Liquid] Cloned Forward/VFX Material '" + bestName[p] + "' (shader=" + bestShader[p] + ")");
     TuneLiquidMaterial(mat);
     return mat;
    }
   }
  }
 }

 // 2. Fallback: clone HGRenderPipelineAsset.defaultMaterial
 if (methods[GraphicsGetPipeline].resolved.method_info && methods[PipelineGetDefaultMat].resolved.method_info &&
     methods[MatCtorCopy].resolved.method_info && materialClass.class_info) {
  void* pipe = Call(GraphicsGetPipeline, nullptr);
  void* defMat = pipe ? Call(PipelineGetDefaultMat, pipe) : nullptr;
  if (Living(defMat)) {
   void* mat = pins.Keep(runtime->object_new(runtime->context, materialClass.class_info));
   bool ok = false;
   void* ctorArgs[]{defMat};
   if (mat) Call(MatCtorCopy, mat, ctorArgs, &ok);
   if (mat && ok) {
    void* sh = methods[MaterialShader].resolved.method_info ? Call(MaterialShader, mat) : nullptr;
    Log("[Liquid] Cloned HGRenderPipeline defaultMaterial (shader=" + (Living(sh) ? ObjectName(sh) : std::string("?")) + ")");
    TuneLiquidMaterial(mat);
    return mat;
   }
  }
 }
 return nullptr;
}

void* CreateLiquidHaloMaterial(Pins& pins) {
 // Optional secondary translucent milky-white outer halo layer using Endfield's native HGRP/Effect/VFXAdvance shader.
 if (!materialClass.type_object || !materialClass.class_info ||
     !methods[ResourcesFindAll].resolved.method_info || !methods[MaterialShader].resolved.method_info ||
     !methods[Length].resolved.method_info || !methods[Item].resolved.method_info) {
  return nullptr;
 }
 void* findArgs[]{materialClass.type_object};
 void* arr = Call(ResourcesFindAll, nullptr, findArgs);
 int count = 0, dim = 0;
 void* lenArgs[]{&dim};
 if (!arr || !Value(Length, arr, count, lenArgs) || count <= 0 || count >= 32768) return nullptr;
 void* vfxCand = nullptr;
 std::string vfxName;
 for (int i = 0; i < count; ++i) {
  void* idxArgs[]{&i};
  void* cand = Call(Item, arr, idxArgs);
  if (!Living(cand)) continue;
  void* sh = Call(MaterialShader, cand);
  if (!Living(sh)) continue;
  if (ObjectName(sh) == "HGRP/Effect/VFXAdvance") {
   vfxCand = pins.Keep(cand);
   vfxName = ObjectName(cand);
   break;
  }
 }
 if (!Living(vfxCand)) return nullptr;
 void* mat = nullptr;
 if (methods[MatCtorShader].resolved.method_info) {
  void* sh = Call(MaterialShader, vfxCand);
  if (Living(sh)) {
   void* m = pins.Keep(runtime->object_new(runtime->context, materialClass.class_info));
   bool ok = false;
   void* args[]{sh};
   if (m) Call(MatCtorShader, m, args, &ok);
   if (m && ok) mat = m;
  }
 }
 if (!Living(mat)) return nullptr;
 std::string applied;
 auto hasProp = [&](int pid) -> bool {
  if (!pid) return false;
  if (!methods[MaterialHasProperty].resolved.method_info) return true;
  bool has = false;
  void* hasArgs[]{&pid};
  return Value(MaterialHasProperty, mat, has, hasArgs) && has;
 };
 void* whiteTex = methods[Tex2DWhite].resolved.method_info ? Call(Tex2DWhite, nullptr) : nullptr;
 auto setT = [&](const char* n) {
  if (!whiteTex || !methods[MatSetTexId].resolved.method_info) return;
  int pid = LiquidShaderPropId(n);
  if (!hasProp(pid)) return;
  void* a[]{&pid, whiteTex};
  Call(MatSetTexId, mat, a);
  applied += std::string(" white:") + n;
 };
 auto setC = [&](const char* n, UnityColor c) {
  int pid = LiquidShaderPropId(n);
  if (!hasProp(pid)) return;
  void* a[]{&pid, &c};
  Call(MatSetColorId, mat, a);
  applied += std::string(" ") + n;
 };
 auto setF = [&](const char* n, float v) {
  int pid = LiquidShaderPropId(n);
  if (!hasProp(pid)) return;
  void* a[]{&pid, &v};
  Call(MatSetFloatId, mat, a);
  applied += std::string(" ") + n + "=" + std::to_string(v).substr(0, 4);
 };
 setT("_MainTex");
 setT("_BaseMap");
 setT("_BaseColorMap");
 setC("_Color", {1.00f, 0.99f, 0.95f, 0.45f});
 setC("_BaseColor", {1.00f, 0.99f, 0.95f, 0.45f});
 setC("_TintColor", {1.00f, 0.99f, 0.95f, 0.45f});
 setC("_MainColor", {1.00f, 0.99f, 0.95f, 0.45f});
 setF("_Alpha", 0.45f);
 setF("_Opacity", 0.45f);
 setF("_SrcBlend", 5.0f);
 setF("_DstBlend", 10.0f);
 setF("_ZWrite", 0.0f);
 setF("_CullMode", 0.0f);
 setF("_Cull", 0.0f);
 Log("[Liquid] Created translucent VFXAdvance halo material (src='" + vfxName + "'):" + (applied.empty() ? " (none)" : applied));
 return mat;
}

PoseMath::Quaternion LiquidQuatFromY(const PoseMath::Vector3& dir) {
 const float d = std::clamp(dir.y, -1.0f, 1.0f);
 if (d > 0.9999f) return {0.f, 0.f, 0.f, 1.f};
 if (d < -0.9999f) return {1.f, 0.f, 0.f, 0.f};
 // Cross((0,1,0), dir) = (dir.z, 0, -dir.x); normalize directly because PoseMath::Normalize rejects |q|^2 > 1.5!
 PoseMath::Quaternion q{dir.z, 0.f, -dir.x, 1.0f + d};
 const float lenSq = q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w;
 if (!std::isfinite(lenSq) || lenSq < 1e-8f) return {0.f, 0.f, 0.f, 1.f};
 const float inv = 1.0f / std::sqrt(lenSq);
 return {q.x * inv, q.y * inv, q.z * inv, q.w * inv};
}

PoseMath::Quaternion LiquidQuatFromBasis(const PoseMath::Vector3& x, const PoseMath::Vector3& y, const PoseMath::Vector3& z) {
 // Orthonormal basis columns (x, y, z) -> unit quaternion
 const float m00 = x.x, m01 = y.x, m02 = z.x;
 const float m10 = x.y, m11 = y.y, m12 = z.y;
 const float m20 = x.z, m21 = y.z, m22 = z.z;
 const float tr = m00 + m11 + m22;
 PoseMath::Quaternion q{};
 if (tr > 0.0f) {
  const float s = std::sqrt(tr + 1.0f) * 2.0f;
  q.w = 0.25f * s;
  q.x = (m21 - m12) / s;
  q.y = (m02 - m20) / s;
  q.z = (m10 - m01) / s;
 } else if (m00 > m11 && m00 > m22) {
  const float s = std::sqrt(1.0f + m00 - m11 - m22) * 2.0f;
  q.w = (m21 - m12) / s;
  q.x = 0.25f * s;
  q.y = (m01 + m10) / s;
  q.z = (m02 + m20) / s;
 } else if (m11 > m22) {
  const float s = std::sqrt(1.0f + m11 - m00 - m22) * 2.0f;
  q.w = (m02 - m20) / s;
  q.x = (m01 + m10) / s;
  q.y = 0.25f * s;
  q.z = (m12 + m21) / s;
 } else {
  const float s = std::sqrt(1.0f + m22 - m00 - m11) * 2.0f;
  q.w = (m10 - m01) / s;
  q.x = (m02 + m20) / s;
  q.y = (m12 + m21) / s;
  q.z = 0.25f * s;
 }
 const float lenSq = q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w;
 if (!std::isfinite(lenSq) || lenSq < 1e-8f) return {0.f, 0.f, 0.f, 1.f};
 const float inv = 1.0f / std::sqrt(lenSq);
 return {q.x * inv, q.y * inv, q.z * inv, q.w * inv};
}

void SetPoolItemActive(LiquidPoolItem& it, bool on) {
 if (it.active == on || !it.go || !Living(it.go)) return;
 if (methods[GoSetActive].resolved.method_info) {
  void* arg[]{&on};
  Call(GoSetActive, it.go, arg);
 }
 it.active = on;
}

void HideLiquidPool() {
 for (auto& it : liquidState.capsules) SetPoolItemActive(it, false);
 for (auto& it : liquidState.spheres) SetPoolItemActive(it, false);
 for (auto& it : liquidState.halos) SetPoolItemActive(it, false);
}

bool EnsureLiquidPool() {
 if (liquidState.poolFailed) return false;
 if (liquidState.poolReady && Living(liquidState.material) &&
     !liquidState.capsules.empty() && Living(liquidState.capsules[0].go)) {
  return true;
 }
 ReleaseLiquidUnityMesh();
 if (!runtime || !runtime->object_new || !meshRendererClass.type_object || !materialClass.class_info ||
     !methods[GoCreatePrimitive].resolved.method_info || !methods[CompGetComponent].resolved.method_info ||
     !methods[RendererSetMat].resolved.method_info || !methods[GoSetActive].resolved.method_info) {
  liquidState.poolFailed = true;
  Log("[Liquid] Unity 3D primitive pool contracts unavailable; falling back to 2D overlay");
  return false;
 }

 auto pins = std::make_unique<Pins>();
 void* mat = CreateLiquidMaterial(*pins);
 if (!Living(mat)) {
  liquidState.poolFailed = true;
  Log("[Liquid] Failed to create Endfield HGRP/LitForward material; falling back to 2D overlay");
  return false;
 }
 void* haloMat = CreateLiquidHaloMaterial(*pins);

 int collidersDestroyed = 0;
 auto spawnPrimitive = [&](int primType, void* useMat) -> LiquidPoolItem {
  LiquidPoolItem item{};
  void* pArgs[]{&primType};
  void* p = Call(GoCreatePrimitive, nullptr, pArgs);
  if (!Living(p)) return item;
  item.go = pins->Keep(p);
  item.tr = pins->Keep(Call(GoTransform, item.go));
  if (Living(item.tr)) {
   // Destroy the default Collider immediately so liquid NEVER pushes characters!
   if (colliderClass.type_object) {
    void* colA[]{colliderClass.type_object};
    void* col = Call(CompGetComponent, item.tr, colA);
    if (Living(col)) {
     void* dCol[]{col};
     Call(ObjDestroy, nullptr, dCol);
     ++collidersDestroyed;
    }
   }
   void* mrA[]{meshRendererClass.type_object};
   void* mr = Call(CompGetComponent, item.tr, mrA);
   if (Living(mr)) {
    void* matArg[]{useMat};
    Call(RendererSetMat, mr, matArg);
   }
  }
  bool off = false;
  void* offArg[]{&off};
  Call(GoSetActive, item.go, offArg);
  item.active = false;
  return item;
 };

 constexpr int kMaxCapsules = 144;
 constexpr int kMaxSpheres = 72;
 constexpr int kMaxHalos = 32;
 liquidState.capsules.reserve(kMaxCapsules);
 liquidState.spheres.reserve(kMaxSpheres);
 for (int i = 0; i < kMaxCapsules; ++i) {
  auto it = spawnPrimitive(1, mat); // PrimitiveType.Capsule
  if (it.go) liquidState.capsules.push_back(it);
 }
 for (int i = 0; i < kMaxSpheres; ++i) {
  auto it = spawnPrimitive(0, mat); // PrimitiveType.Sphere
  if (it.go) liquidState.spheres.push_back(it);
 }
 if (Living(haloMat)) {
  liquidState.halos.reserve(kMaxHalos);
  for (int i = 0; i < kMaxHalos; ++i) {
   auto it = spawnPrimitive(0, haloMat); // Soft translucent outer halo Sphere
   if (it.go) liquidState.halos.push_back(it);
  }
 }
 if (liquidState.capsules.empty() || liquidState.spheres.empty()) {
  ReleaseLiquidUnityMesh();
  liquidState.poolFailed = true;
  return false;
 }

 liquidState.material = mat;
 liquidState.haloMaterial = haloMat;
 liquidState.poolPins = std::move(pins);
 liquidState.poolReady = true;
 {
  char msg[200]{};
  snprintf(msg, sizeof(msg), "[Liquid] Created collider-free 3D liquid pool: capsules=%zu spheres=%zu halos=%zu collidersDestroyed=%d",
   liquidState.capsules.size(), liquidState.spheres.size(), liquidState.halos.size(), collidersDestroyed);
  Log(msg);
 }
 return true;
}

bool UpdateLiquid3DPool() {
 if (!EnsureLiquidPool()) return false;
 size_t capIdx = 0;
 size_t sphIdx = 0;
 size_t haloIdx = 0;

 // 1. Viscous stringy strands: seamless overlapping 3D Capsules + bulbous leading Sphere head
 for (const auto& s : liquidState.sim.strands) {
  const size_t nCount = s.nodes.size();
  if (nCount < 2) continue;
  const float fade = std::clamp((s.lifetime - s.age) / 2.2f, 0.f, 1.f);
  if (fade <= 0.02f) continue;

  // Bulbous leading droplet head (flattened cleanly when stuck to skin/hair or floor!)
  if (sphIdx < liquidState.spheres.size()) {
   const auto& head = s.nodes[0];
   const float hr = std::max(0.0035f, head.radius * 1.45f * (0.35f + 0.65f * fade));
   auto& it = liquidState.spheres[sphIdx++];
   WriteValue(SetPosition, it.tr, head.pos);
   if (head.stuckBone >= 0) {
    WriteValue(SetWorldRotation, it.tr, LiquidQuatFromY(head.surfaceNormal));
    PoseMath::Vector3 sc{hr * 2.6f, hr * 0.55f, hr * 2.6f};
    WriteValue(SetLocalScale, it.tr, sc);
    if (haloIdx < liquidState.halos.size()) {
     auto& hIt = liquidState.halos[haloIdx++];
     WriteValue(SetPosition, hIt.tr, head.pos);
     WriteValue(SetWorldRotation, hIt.tr, LiquidQuatFromY(head.surfaceNormal));
     PoseMath::Vector3 hsc{hr * 3.8f, hr * 0.42f, hr * 3.8f};
     WriteValue(SetLocalScale, hIt.tr, hsc);
     SetPoolItemActive(hIt, true);
    }
   } else if (head.grounded) {
    PoseMath::Quaternion idQ{0.f, 0.f, 0.f, 1.f};
    WriteValue(SetWorldRotation, it.tr, idQ);
    PoseMath::Vector3 sc{hr * 2.8f, hr * 0.72f, hr * 2.8f};
    WriteValue(SetLocalScale, it.tr, sc);
   } else {
    PoseMath::Vector3 sc{hr * 2.1f, hr * 2.1f, hr * 2.1f};
    WriteValue(SetLocalScale, it.tr, sc);
   }
   SetPoolItemActive(it, true);
  }

  // Tapered viscous string segments between consecutive nodes
  for (size_t i = 0; i + 1 < nCount && capIdx < liquidState.capsules.size(); ++i) {
   const auto& a = s.nodes[i];
   const auto& b = s.nodes[i + 1];
   const PoseMath::Vector3 diff{b.pos.x - a.pos.x, b.pos.y - a.pos.y, b.pos.z - a.pos.z};
   const float len = std::sqrt(diff.x * diff.x + diff.y * diff.y + diff.z * diff.z);
   if (len < 1e-4f || len > 1.5f) continue;
   const PoseMath::Vector3 dir{diff.x / len, diff.y / len, diff.z / len};
   const PoseMath::Vector3 mid{(a.pos.x + b.pos.x) * 0.5f, (a.pos.y + b.pos.y) * 0.5f, (a.pos.z + b.pos.z) * 0.5f};

   // Stretch-thinning: stretched mid-air mucus becomes visibly thinner & stringy!
   const float stretchThin = std::clamp(a.restLen / std::max(a.restLen, len), 0.36f, 1.0f);
   const float baseR = (a.radius + b.radius) * 0.5f;
   const float r = std::max(0.0022f, baseR * 1.40f * stretchThin * (0.35f + 0.65f * fade));
   const float diam = r * 2.0f;
   const float yScale = std::max(r, len * 0.52f + r);

   auto& it = liquidState.capsules[capIdx++];
   WriteValue(SetPosition, it.tr, mid);
   const bool stuckSurf = (a.stuckBone >= 0 || b.stuckBone >= 0);
   if (stuckSurf) {
    const PoseMath::Vector3 rawN = (a.stuckBone >= 0 && b.stuckBone >= 0)
     ? EjaculationLiquid::Simulation::NormalizeSafe({
        a.surfaceNormal.x + b.surfaceNormal.x,
        a.surfaceNormal.y + b.surfaceNormal.y,
        a.surfaceNormal.z + b.surfaceNormal.z
       }, a.surfaceNormal)
     : (a.stuckBone >= 0 ? a.surfaceNormal : b.surfaceNormal);
    const float nd = rawN.x * dir.x + rawN.y * dir.y + rawN.z * dir.z;
    const PoseMath::Vector3 zAxis = EjaculationLiquid::Simulation::NormalizeSafe({
     rawN.x - dir.x * nd, rawN.y - dir.y * nd, rawN.z - dir.z * nd
    }, rawN);
    const PoseMath::Vector3 xAxis = EjaculationLiquid::Simulation::NormalizeSafe(
     EjaculationLiquid::Simulation::Cross(dir, zAxis), {1.f, 0.f, 0.f});
    WriteValue(SetWorldRotation, it.tr, LiquidQuatFromBasis(xAxis, dir, zAxis));
    // Flatten flush against skin/hair (wide & smooth anime streak, thin against surface!)
    PoseMath::Vector3 sc{diam * 1.65f, yScale, diam * 0.45f};
    WriteValue(SetLocalScale, it.tr, sc);
   } else if (a.grounded && b.grounded) {
    const PoseMath::Vector3 zAxis{0.f, 1.f, 0.f};
    const PoseMath::Vector3 xAxis = EjaculationLiquid::Simulation::NormalizeSafe(
     EjaculationLiquid::Simulation::Cross(dir, zAxis), {1.f, 0.f, 0.f});
    WriteValue(SetWorldRotation, it.tr, LiquidQuatFromBasis(xAxis, dir, zAxis));
    PoseMath::Vector3 sc{diam * 1.65f, yScale, diam * 0.42f};
    WriteValue(SetLocalScale, it.tr, sc);
   } else {
    WriteValue(SetWorldRotation, it.tr, LiquidQuatFromY(dir));
    PoseMath::Vector3 sc{diam, yScale, diam};
    WriteValue(SetLocalScale, it.tr, sc);
   }
   SetPoolItemActive(it, true);
  }
 }

 // 2. Satellite elongated droplets, body-clinging anime drops, & grounded puddles
 for (const auto& d : liquidState.sim.droplets) {
  if (sphIdx >= liquidState.spheres.size()) break;
  const float fade = std::clamp((d.lifetime - d.age) / 1.8f, 0.f, 1.f);
  if (fade <= 0.02f) continue;
  const float r = std::max(0.0028f, d.radius * 1.48f * (0.35f + 0.65f * fade));
  const float speed = std::sqrt(d.vel.x * d.vel.x + d.vel.y * d.vel.y + d.vel.z * d.vel.z);
  auto& it = liquidState.spheres[sphIdx++];
  WriteValue(SetPosition, it.tr, d.pos);
  if (d.stuckBone >= 0) {
   WriteValue(SetWorldRotation, it.tr, LiquidQuatFromY(d.surfaceNormal));
   PoseMath::Vector3 sc{r * 2.5f, r * 0.48f, r * 2.5f};
   WriteValue(SetLocalScale, it.tr, sc);
   if (haloIdx < liquidState.halos.size()) {
    auto& hIt = liquidState.halos[haloIdx++];
    WriteValue(SetPosition, hIt.tr, d.pos);
    WriteValue(SetWorldRotation, hIt.tr, LiquidQuatFromY(d.surfaceNormal));
    PoseMath::Vector3 hsc{r * 3.6f, r * 0.36f, r * 3.6f};
    WriteValue(SetLocalScale, hIt.tr, hsc);
    SetPoolItemActive(hIt, true);
   }
  } else if (d.grounded) {
   PoseMath::Quaternion idQ{0.f, 0.f, 0.f, 1.f};
   WriteValue(SetWorldRotation, it.tr, idQ);
   PoseMath::Vector3 sc{r * 3.0f, r * 0.65f, r * 3.0f};
   WriteValue(SetLocalScale, it.tr, sc);
   if (haloIdx < liquidState.halos.size()) {
    auto& hIt = liquidState.halos[haloIdx++];
    WriteValue(SetPosition, hIt.tr, d.pos);
    WriteValue(SetWorldRotation, hIt.tr, idQ);
    PoseMath::Vector3 hsc{r * 4.2f, r * 0.45f, r * 4.2f};
    WriteValue(SetLocalScale, hIt.tr, hsc);
    SetPoolItemActive(hIt, true);
   }
  } else {
   const PoseMath::Vector3 dir = (speed > 0.1f)
    ? PoseMath::Vector3{d.vel.x / speed, d.vel.y / speed, d.vel.z / speed}
    : PoseMath::Vector3{0.f, -1.f, 0.f};
   const float stretch = std::clamp(1.0f + speed * 0.45f, 1.0f, 2.3f);
   const auto rot = LiquidQuatFromY(dir);
   WriteValue(SetWorldRotation, it.tr, rot);
   PoseMath::Vector3 sc{r * 1.9f, r * 1.9f * stretch, r * 1.9f};
   WriteValue(SetLocalScale, it.tr, sc);
  }
  SetPoolItemActive(it, true);
 }

 // Hide unused pool slots
 for (; capIdx < liquidState.capsules.size(); ++capIdx) SetPoolItemActive(liquidState.capsules[capIdx], false);
 for (; sphIdx < liquidState.spheres.size(); ++sphIdx) SetPoolItemActive(liquidState.spheres[sphIdx], false);
 for (; haloIdx < liquidState.halos.size(); ++haloIdx) SetPoolItemActive(liquidState.halos[haloIdx], false);
 return true;
}

bool ResolveLiquidOrigin(PoseMath::Vector3& outTip, PoseMath::Vector3& outDir, float& outFloorY,
                         float* outShaftScale = nullptr) {
 void* go = Living(groupMainModel) ? groupMainModel : nullptr;
 if (!go) {
  auto entity = Call(Main);
  auto model = entity ? Call(Model, entity) : nullptr;
  go = model ? Call(ModelGo, model) : nullptr;
 }
 auto root = go ? Call(GoTransform, go) : nullptr;
 if (!Living(go) || !Living(root)) {
  ClearLiquidOriginCache();
  return false;
 }
 PoseMath::Vector3 rootPos{};
 PoseMath::Quaternion rootRot{};
 if (!Value(Position, root, rootPos) || !Value(WorldRotation, root, rootRot) || !PoseMath::Normalize(rootRot)) {
  return false;
 }
 outFloorY = rootPos.y;

 float geomLen = MouthContact::Length(MouthContact::Subtract(mouthContact.geometry.tip, mouthContact.geometry.base));
 bool hasGeom = geomLen > 0.02f && !mouthContact.meshName.empty();
 // Auto-discover & load Ryu / endmin dih out attachment geometry when standing idle so the glans tip is ALWAYS exact!
 if (!hasGeom && !liquidState.triedPrepareGeom) {
  liquidState.triedPrepareGeom = true;
  if (efmiScan.folder.empty()) EnsureAttachmentCatalog();
  if (!efmiScan.mods.empty()) {
   PrepareMouthGeometry();
   geomLen = MouthContact::Length(MouthContact::Subtract(mouthContact.geometry.tip, mouthContact.geometry.base));
   hasGeom = geomLen > 0.02f && !mouthContact.meshName.empty();
  }
 }

 if (liquidState.tipModelGo != go || !Living(liquidState.tipPelvis) || (hasGeom && !liquidState.tipInverseReady)) {
  ClearLiquidOriginCache();
  auto pins = std::make_unique<Pins>();
  void* pGo = pins->Keep(go);
  void* pRoot = pins->Keep(root);
  int budget = 4096;
  void* pelvis = BreastFind(pRoot, "Bip001_Pelvis", *pins, budget);
  if (Living(pelvis)) {
   liquidState.tipModelGo = pGo;
   liquidState.tipPelvis = pelvis;
   liquidState.tipInverseReady = hasGeom && MouthInverseBind(*pins, pelvis, liquidState.tipInverseBind, pGo);
   liquidState.tipPins = std::move(pins);
  }
 }

 if (hasGeom && Living(liquidState.tipPelvis) && liquidState.tipInverseReady) {
  ReferenceMatrix pelvisWorld{};
  if (Value(LocalToWorld, liquidState.tipPelvis, pelvisWorld)) {
   const EfmiBridge::Mesh* mesh = nullptr;
   const EfmiBridge::Mesh* rootMesh = nullptr;
   for (auto& mod : efmiScan.mods) {
    if (mod.file != mouthContact.meshIni) continue;
    for (auto& candidate : mod.meshes) {
     if (candidate.name == mouthContact.meshName) mesh = &candidate;
     if (!mouthContact.rootMeshName.empty() && candidate.name == mouthContact.rootMeshName) rootMesh = &candidate;
    }
   }
   if (!rootMesh) rootMesh = mesh;
   if (mesh) {
    const float sc = std::clamp((mesh->values[6] + mesh->values[8]) * 0.5f, 0.25f, 3.0f);
    if (outShaftScale) *outShaftScale = sc;
    else liquidState.sim.shaftRadiusScale = sc;
   }
   auto bufferWorld = [&](PoseMath::Vector3 a) {
    return MouthTransformPoint(pelvisWorld, MouthTransformPoint(liquidState.tipInverseBind, a));
   };
   auto applyMesh = [](PoseMath::Vector3 a, const EfmiBridge::Mesh* m) {
    if (!m) return a;
    auto v = ExternalMesh::Transform({a.x, a.y, a.z}, m->values);
    return PoseMath::Vector3{v[0], v[1], v[2]};
   };
   const PoseMath::Vector3 baseLocal = applyMesh(mouthContact.geometry.base, rootMesh);
   PoseMath::Vector3 tipLocal = applyMesh(mouthContact.geometry.tip, mesh);
   if (mouthContact.following) {
    const auto& r = mouthContact.followRotation;
    if (r.x * r.x + r.y * r.y + r.z * r.z > 1e-7f) {
     tipLocal = MouthContact::RotateAround(baseLocal, r, tipLocal);
    }
   }
   const PoseMath::Vector3 base = bufferWorld(baseLocal);
   const PoseMath::Vector3 tip = bufferWorld(tipLocal);
   const PoseMath::Vector3 diff{tip.x - base.x, tip.y - base.y, tip.z - base.z};
   const float len = std::sqrt(diff.x * diff.x + diff.y * diff.y + diff.z * diff.z);
   if (PoseMath::Finite(tip) && len > 0.005f && len < 2.0f) {
    if (!liquidState.tipBindLogged) {
     liquidState.tipBindLogged = true;
     char msg[240]{};
     const float sx = mesh ? mesh->values[6] : 1.0f;
     const float sy = mesh ? mesh->values[7] : 1.0f;
     const float sz = mesh ? mesh->values[8] : 1.0f;
     snprintf(msg, sizeof(msg),
      "[Liquid] Bound glans tip (%s): mesh='%s' live_len_cm=%.2f scale=(%.2f,%.2f,%.2f)",
      attachmentUsesRyu ? "Ryu" : "endmin_dih_out",
      mouthContact.meshName.c_str(), len * 100.0f, sx, sy, sz);
     Log(msg);
    }
    outTip = tip;
    outDir = {diff.x / len, diff.y / len, diff.z / len};
    return true;
   }
  }
 }

 // Safe fallback if Ryu attachment is not loaded: emit from pelvis forward
 PoseMath::Vector3 pPos = rootPos;
 if (Living(liquidState.tipPelvis)) Value(Position, liquidState.tipPelvis, pPos);
 const auto fwd = PoseMath::Rotate(rootRot, {0.f, 0.08f, 1.f});
 outTip = {pPos.x + fwd.x * 0.16f, pPos.y + 0.02f, pPos.z + fwd.z * 0.16f};
 outDir = EjaculationLiquid::Simulation::NormalizeSafe(fwd, {0.f, 0.15f, 1.f});
 return true;
}

void CollectPartnerBodyColliders(std::vector<EjaculationLiquid::BodyCollider>& out) {
 out.clear();
 void* targetRoot = Living(pose.reverse.root) ? pose.reverse.root : nullptr;
 if (!targetRoot) {
  if (liquidState.partnerRoot) ClearLiquidPartnerCache();
  return;
 }
 if (liquidState.partnerRoot != targetRoot || !Living(liquidState.partnerHead)) {
  ClearLiquidPartnerCache();
  auto pins = std::make_unique<Pins>();
  void* pRoot = pins->Keep(targetRoot);
  auto findBone = [&](const char* name) -> void* {
   int budget = 4096;
   return BreastFind(pRoot, name, *pins, budget);
  };
  liquidState.partnerRoot = pRoot;
  liquidState.partnerHead = findBone("Bip001_Head");
  liquidState.partnerSpine2 = findBone("Bip001_Spine2");
  if (!Living(liquidState.partnerSpine2)) liquidState.partnerSpine2 = findBone("Bip001_Spine1");
  liquidState.partnerPelvis = findBone("Bip001_Pelvis");
  liquidState.partnerLThigh = findBone("Bip001_L_Thigh");
  liquidState.partnerLCalf = findBone("Bip001_L_Calf");
  liquidState.partnerRThigh = findBone("Bip001_R_Thigh");
  liquidState.partnerRCalf = findBone("Bip001_R_Calf");
  liquidState.partnerPins = std::move(pins);
 }
 auto addSphere = [&](int id, void* bone, float yOff, float radius) {
  if (!Living(bone)) return;
  PoseMath::Vector3 p{};
  PoseMath::Quaternion q{};
  if (!Value(Position, bone, p) || !Value(WorldRotation, bone, q) || !PoseMath::Finite(p)) return;
  if (!PoseMath::Normalize(q)) q = {0.f, 0.f, 0.f, 1.f};
  const PoseMath::Vector3 c{p.x, p.y + yOff, p.z};
  out.push_back({id, c, c, q, radius});
 };
 auto addCapsule = [&](int id, void* boneA, void* boneB, float radius) {
  if (!Living(boneA) || !Living(boneB)) return;
  PoseMath::Vector3 pa{}, pb{};
  PoseMath::Quaternion q{};
  if (!Value(Position, boneA, pa) || !Value(Position, boneB, pb) || !Value(WorldRotation, boneA, q)) return;
  if (!PoseMath::Finite(pa) || !PoseMath::Finite(pb)) return;
  if (!PoseMath::Normalize(q)) q = {0.f, 0.f, 0.f, 1.f};
  out.push_back({id, pa, pb, q, radius});
 };
 // 0=Head/Face/Hair, 1=Chest/Breasts, 2=Pelvis/Belly, 3=LThigh, 4=RThigh
 addSphere(0, liquidState.partnerHead, 0.055f, 0.105f);
 addSphere(1, liquidState.partnerSpine2, 0.03f, 0.115f);
 addSphere(2, liquidState.partnerPelvis, 0.0f, 0.115f);
 addCapsule(3, liquidState.partnerLThigh, liquidState.partnerLCalf, 0.072f);
 addCapsule(4, liquidState.partnerRThigh, liquidState.partnerRCalf, 0.072f);
}

EjaculationLiquid::EmitMode DetectCurrentEmitMode(PoseMath::Vector3& outA, PoseMath::Vector3& outB,
                                                  PoseMath::Vector3& outDir, float& outFloorY, bool& hasOrigin,
                                                  float* outShaftScale = nullptr) {
 PoseMath::Vector3 tip{}, tipDir{};
 float floorY = liquidState.lastFloorY;
 if (ResolveLiquidOrigin(tip, tipDir, floorY, outShaftScale)) {
  outFloorY = floorY;
  hasOrigin = true;
 }
 if (mouthContact.liquidPelvisInserted && PoseMath::Finite(mouthContact.liquidPelvisPos)) {
  outA = mouthContact.liquidPelvisPos;
  outB = mouthContact.liquidPelvisPos;
  outDir = mouthContact.liquidPelvisOutDir;
  hasOrigin = true;
  return EjaculationLiquid::EmitMode::PelvisOoze;
 }
 if (mouthContact.liquidMouthInserted && PoseMath::Finite(mouthContact.liquidMouthLeftPos) &&
     PoseMath::Finite(mouthContact.liquidMouthRightPos)) {
  outA = mouthContact.liquidMouthLeftPos;
  outB = mouthContact.liquidMouthRightPos;
  outDir = mouthContact.liquidMouthOutDir;
  hasOrigin = true;
  return EjaculationLiquid::EmitMode::MouthOoze;
 }
 outA = tip;
 outB = tip;
 outDir = tipDir;
 return EjaculationLiquid::EmitMode::ExternalShoot;
}

void TriggerEjaculationBurst(const char* source) {
 PoseMath::Vector3 posA = liquidState.lastTipPos;
 PoseMath::Vector3 posB = liquidState.lastOriginB;
 PoseMath::Vector3 dir = liquidState.lastTipDir;
 float floorY = liquidState.lastFloorY;
 bool hasOrigin = liquidState.hasOrigin;
 const auto mode = DetectCurrentEmitMode(posA, posB, dir, floorY, hasOrigin);
 if (hasOrigin) {
  liquidState.lastTipPos = posA;
  liquidState.lastOriginB = posB;
  liquidState.lastTipDir = dir;
  liquidState.lastFloorY = floorY;
  liquidState.hasOrigin = true;
 }
 liquidState.sim.Trigger(mode);
 const char* modeLabel = (mode == EjaculationLiquid::EmitMode::PelvisOoze) ? "PelvisOoze" :
                         (mode == EjaculationLiquid::EmitMode::MouthOoze)  ? "MouthOoze" : "ExternalShoot";
 Log(std::string("[Liquid] Ejaculation burst triggered (source=") + source + ", mode=" + modeLabel + ")");
}

void StepExtraLiquidSim(EjaculationLiquid::Simulation& sim,
                        PoseMath::Vector3& lastA, PoseMath::Vector3& lastB,
                        PoseMath::Vector3& lastDir, float& lastFloorY, bool& hasOrigin,
                        bool triggerBurst, const char* source, float dt) {
 if (triggerBurst) {
  float shaftSc = sim.shaftRadiusScale;
  PoseMath::Vector3 posA = lastA, posB = lastB, dir = lastDir;
  float floorY = lastFloorY;
  bool liveHas = hasOrigin;
  const auto mode = DetectCurrentEmitMode(posA, posB, dir, floorY, liveHas, &shaftSc);
  sim.shaftRadiusScale = shaftSc;
  if (liveHas) {
   lastA = posA; lastB = posB; lastDir = dir; lastFloorY = floorY; hasOrigin = true;
  }
  sim.Trigger(mode);
  const char* modeLabel = (mode == EjaculationLiquid::EmitMode::PelvisOoze) ? "PelvisOoze" :
                          (mode == EjaculationLiquid::EmitMode::MouthOoze)  ? "MouthOoze" : "ExternalShoot";
  Log(std::string("[Liquid] Ejaculation burst triggered (source=") + source + ", mode=" + modeLabel + ")");
 }
 if (!sim.Active()) return;
 float shaftSc = sim.shaftRadiusScale;
 PoseMath::Vector3 posA = lastA, posB = lastB, dir = lastDir;
 float floorY = lastFloorY;
 bool liveHas = hasOrigin;
 const auto liveMode = DetectCurrentEmitMode(posA, posB, dir, floorY, liveHas, &shaftSc);
 sim.shaftRadiusScale = shaftSc;
 if (liveHas) {
  if (sim.mode == liveMode || liveMode == EjaculationLiquid::EmitMode::ExternalShoot) {
   lastA = posA; lastB = posB; lastDir = dir; lastFloorY = floorY; hasOrigin = true;
  } else {
   lastFloorY = floorY;
  }
 }
 if (!hasOrigin) return;
 std::vector<EjaculationLiquid::BodyCollider> colliders;
 CollectPartnerBodyColliders(colliders);
 sim.Step(dt, lastA, lastB, lastDir, lastFloorY, colliders);
 liquidState.extraSims.push_back(&sim);
}

void ReleaseLiquidD3DMarker() {
 EaiLiquidD3D::ClearMarker();
 EaiLiquidD3D::ClearFrame();
 if (liquidState.d3dMarkerGo && Living(liquidState.d3dMarkerGo)) {
  void* arg[]{liquidState.d3dMarkerGo};
  Call(ObjDestroy, nullptr, arg);
 }
 if (liquidState.d3dMarkerMat && Living(liquidState.d3dMarkerMat)) {
  void* arg[]{liquidState.d3dMarkerMat};
  Call(ObjDestroy, nullptr, arg);
 }
 if (liquidState.d3dMarkerRt && Living(liquidState.d3dMarkerRt)) {
  if (methods[RtRelease].resolved.method_info) Call(RtRelease, liquidState.d3dMarkerRt);
  void* arg[]{liquidState.d3dMarkerRt};
  Call(ObjDestroy, nullptr, arg);
 }
 liquidState.d3dMarkerPins.reset();
 liquidState.d3dMarkerGo = nullptr;
 liquidState.d3dMarkerTr = nullptr;
 liquidState.d3dMarkerMat = nullptr;
 liquidState.d3dMarkerRt = nullptr;
 liquidState.d3dMarkerActive = false;
 liquidState.d3dMarkerReady = false;
}

void SetD3DMarkerActive(bool on) {
 if (liquidState.d3dMarkerActive == on || !liquidState.d3dMarkerGo || !Living(liquidState.d3dMarkerGo)) return;
 if (methods[GoSetActive].resolved.method_info) {
  void* arg[]{&on};
  Call(GoSetActive, liquidState.d3dMarkerGo, arg);
 }
 liquidState.d3dMarkerActive = on;
}

bool EnsureLiquidD3DMarker(bool preferLitForward = false) {
 if (liquidState.d3dMarkerFailed || !EaiLiquidD3D::IsHookReady()) return false;
 if (liquidState.d3dMarkerReady && Living(liquidState.d3dMarkerGo) &&
     Living(liquidState.d3dMarkerMat) && Living(liquidState.d3dMarkerRt)) {
  return true;
 }
 ReleaseLiquidD3DMarker();
 if (!runtime || !runtime->object_new || !renderTextureClass.class_info ||
     !materialClass.type_object || !materialClass.class_info ||
     !meshRendererClass.type_object || !methods[GoCreatePrimitive].resolved.method_info ||
     !methods[CompGetComponent].resolved.method_info || !methods[RendererSetMat].resolved.method_info ||
     !methods[GoSetActive].resolved.method_info || !methods[RtCtor].resolved.method_info ||
     !methods[RtCreate].resolved.method_info || !methods[TexGetNativePtr].resolved.method_info ||
     !methods[ResourcesFindAll].resolved.method_info || !methods[MaterialShader].resolved.method_info ||
     !methods[MatSetTexId].resolved.method_info) {
  liquidState.d3dMarkerFailed = true;
  return false;
 }

 auto pins = std::make_unique<Pins>();
 // 1. Create a tiny unique 4x4 RenderTexture whose native D3D11 SRV/Resource identifies ONLY our 1 marker draw call!
 void* rt = pins->Keep(runtime->object_new(runtime->context, renderTextureClass.class_info));
 int w = 4, h = 4, depth = 0;
 bool ctorOk = false;
 void* rtArgs[]{&w, &h, &depth};
 if (rt) Call(RtCtor, rt, rtArgs, &ctorOk);
 bool created = false;
 if (rt && ctorOk) Value(RtCreate, rt, created);
 void* nativeTexPtr = nullptr;
 if (rt && ctorOk && created) Value(TexGetNativePtr, rt, nativeTexPtr);
 if (!nativeTexPtr) {
  liquidState.d3dMarkerFailed = true;
  Log("[Liquid-D3D11] Failed to create unique marker RenderTexture");
  return false;
 }

 // 2. Find preferred forward marker material:
 //    Primary: HGRP/Effect/VFXAdvance (runs once per camera/eye in Forward Transparent pass AFTER all opaque characters!)
 //    Fallback / retry: HGRP/LitForward (100% proven forward pass on all maps!)
 void* findArgs[]{materialClass.type_object};
 void* arr = Call(ResourcesFindAll, nullptr, findArgs);
 int count = 0, dim = 0;
 void* lenArgs[]{&dim};
 void* candVfx = nullptr;
 void* candLit = nullptr;
 std::string vfxName, litName;
 if (arr && Value(Length, arr, count, lenArgs) && count > 0 && count < 32768) {
  for (int i = 0; i < count; ++i) {
   void* idxArgs[]{&i};
   void* cand = Call(Item, arr, idxArgs);
   if (!Living(cand)) continue;
   void* sh = Call(MaterialShader, cand);
   if (!Living(sh)) continue;
   const std::string shName = ObjectName(sh);
   if (!candVfx && shName == "HGRP/Effect/VFXAdvance") {
    candVfx = pins->Keep(cand);
    vfxName = ObjectName(cand);
   } else if (!candLit && shName == "HGRP/LitForward") {
    candLit = pins->Keep(cand);
    litName = ObjectName(cand);
   }
   if (candVfx && candLit) break;
  }
 }

 void* chosenCand = preferLitForward ? (candLit ? candLit : candVfx) : (candVfx ? candVfx : candLit);
 const std::string chosenShader = (chosenCand == candVfx && candVfx) ? "HGRP/Effect/VFXAdvance" : "HGRP/LitForward";
 const std::string chosenName = (chosenCand == candVfx && candVfx) ? vfxName : litName;
 if (!Living(chosenCand)) {
  liquidState.d3dMarkerFailed = true;
  Log("[Liquid-D3D11] No HGRP/Effect/VFXAdvance or HGRP/LitForward template found");
  return false;
 }

 void* mat = pins->Keep(runtime->object_new(runtime->context, materialClass.class_info));
 bool matOk = false;
 if (chosenCand == candVfx && methods[MatCtorCopy].resolved.method_info) {
  // Clone live VFXAdvance material so its _MainTex shader keywords stay intact!
  void* cArgs[]{chosenCand};
  if (mat) Call(MatCtorCopy, mat, cArgs, &matOk);
 } else if (methods[MatCtorShader].resolved.method_info) {
  void* sh = Call(MaterialShader, chosenCand);
  void* sArgs[]{sh};
  if (mat && Living(sh)) Call(MatCtorShader, mat, sArgs, &matOk);
 }
 if (!mat || !matOk) {
  liquidState.d3dMarkerFailed = true;
  Log("[Liquid-D3D11] Failed to instantiate marker Material");
  return false;
 }

 auto hasProp = [&](int pid) -> bool {
  if (!pid) return false;
  if (!methods[MaterialHasProperty].resolved.method_info) return true;
  bool has = false;
  void* hArgs[]{&pid};
  return Value(MaterialHasProperty, mat, has, hArgs) && has;
 };
 auto bindMarkerTex = [&](const char* prop) {
  int pid = LiquidShaderPropId(prop);
  if (!hasProp(pid)) return;
  void* tArgs[]{&pid, rt};
  Call(MatSetTexId, mat, tArgs);
 };
 bindMarkerTex("_MainTex");
 bindMarkerTex("_BaseColorMap");
 bindMarkerTex("_BaseMap");
 auto setC = [&](const char* prop, UnityColor c) {
  int pid = LiquidShaderPropId(prop);
  if (!hasProp(pid) || !methods[MatSetColorId].resolved.method_info) return;
  void* cArgs[]{&pid, &c};
  Call(MatSetColorId, mat, cArgs);
 };
 auto setF = [&](const char* prop, float v) {
  int pid = LiquidShaderPropId(prop);
  if (!hasProp(pid)) return;
  void* fArgs[]{&pid, &v};
  Call(MatSetFloatId, mat, fArgs);
 };
 // Keep Back-face culling (2.0) so Unity ALWAYS sets RasterizerState::FrontCounterClockwise accurately for Y-flip detection!
 setF("_CullMode", 2.0f);
 setF("_Cull", 2.0f);
 setF("_ZWrite", 0.0f);
 if (chosenCand == candVfx) {
  setC("_TintColor", {1.0f, 1.0f, 1.0f, 0.005f});
  setC("_Color", {1.0f, 1.0f, 1.0f, 0.005f});
 }

 // 3. Create 1 single collider-free Sphere marker GameObject & read its exact IndexCount
 int primSphere = 0;
 void* pArgs[]{&primSphere};
 void* go = Call(GoCreatePrimitive, nullptr, pArgs);
 if (!Living(go)) {
  liquidState.d3dMarkerFailed = true;
  return false;
 }
 go = pins->Keep(go);
 void* tr = pins->Keep(Call(GoTransform, go));
 if (Living(tr)) {
  if (colliderClass.type_object) {
   void* colA[]{colliderClass.type_object};
   void* col = Call(CompGetComponent, tr, colA);
   if (Living(col)) {
    void* dCol[]{col};
    Call(ObjDestroy, nullptr, dCol);
   }
  }
  void* mrA[]{meshRendererClass.type_object};
  void* mr = Call(CompGetComponent, tr, mrA);
  if (Living(mr)) {
   void* matArg[]{mat};
   Call(RendererSetMat, mr, matArg);
  }
 }

 uint32_t markerIdxCount = 2280; // Unity built-in Sphere default fallback
 if (Living(tr) && meshFilterClass.type_object && methods[MeshFilterGetMesh].resolved.method_info &&
     methods[MeshGetIndexCount].resolved.method_info) {
  void* mfA[]{meshFilterClass.type_object};
  void* mf = Call(CompGetComponent, tr, mfA);
  void* mesh = Living(mf) ? Call(MeshFilterGetMesh, mf) : nullptr;
  if (Living(mesh)) {
   int submesh = 0;
   void* smA[]{&submesh};
   uint32_t ic = 0;
   if (Value(MeshGetIndexCount, mesh, ic, smA) && ic > 0 && ic < 1000000u) {
    markerIdxCount = ic;
   }
  }
 }

 bool off = false;
 void* offArg[]{&off};
 Call(GoSetActive, go, offArg);

 if (!EaiLiquidD3D::SetMarker(nativeTexPtr, markerIdxCount)) {
  liquidState.d3dMarkerFailed = true;
  Log("[Liquid-D3D11] EaiLiquidD3D::SetMarker failed (nativeTexPtr invalid)");
  return false;
 }

 liquidState.d3dMarkerPins = std::move(pins);
 liquidState.d3dMarkerGo = go;
 liquidState.d3dMarkerTr = tr;
 liquidState.d3dMarkerMat = mat;
 liquidState.d3dMarkerRt = rt;
 liquidState.d3dMarkerActive = false;
 liquidState.d3dMarkerReady = true;
 liquidState.d3dWaitFrames = 0;
 {
  char msg[260]{};
  snprintf(msg, sizeof(msg), "[Liquid-D3D11] Marker ready: shader=%s src='%s' indexCount=%u nativeTex=%p",
   chosenShader.c_str(), chosenName.c_str(), markerIdxCount, nativeTexPtr);
  Log(msg);
 }
 return true;
}

bool CaptureUnityCameraSnapshot(void* cam, EaiLiquidD3D::CameraSnapshot& out) {
 out = {};
 if (!Living(cam) || !methods[CameraGetProj].resolved.method_info) return false;
 if (!Value(CameraGetProj, cam, out.proj)) return false;
 void* tr = Call(ComponentTransform, cam);
 if (!Living(tr) || !Value(Position, tr, out.camPos) || !PoseMath::Finite(out.camPos)) return false;
 bool hasView = false;
 if (methods[CameraGetView].resolved.method_info) {
  hasView = Value(CameraGetView, cam, out.view);
 }
 if (!hasView) {
  PoseMath::Quaternion rot{};
  if (!Value(WorldRotation, tr, rot) || !PoseMath::Normalize(rot)) return false;
  out.view = EaiVr::BuildUnityViewMatrix({out.camPos, rot});
 }
 out.valid = true;
 return true;
}

bool UpdateLiquidD3DCustom() {
 if (!EnsureLiquidD3DMarker(liquidState.d3dTriedLitRetry)) return false;

 PoseMath::Vector3 center{};
 float radius = 1.0f;
 liquidState.fluidMesh.Clear();
 PoseMath::Vector3 bbMin{1e9f, 1e9f, 1e9f}, bbMax{-1e9f, -1e9f, -1e9f};
 bool anyBounds = false;
 auto appendSim = [&](const EjaculationLiquid::Simulation& sim) {
  if (!sim.Active()) return;
  EjaculationLiquid::FluidMeshData tmp;
  PoseMath::Vector3 c{};
  float r = 0.f;
  sim.BuildSmoothFluidMesh(tmp, c, r);
  if (tmp.Empty()) return;
  const uint32_t baseV = static_cast<uint32_t>(liquidState.fluidMesh.verts.size());
  liquidState.fluidMesh.verts.insert(liquidState.fluidMesh.verts.end(), tmp.verts.begin(), tmp.verts.end());
  liquidState.fluidMesh.indices.reserve(liquidState.fluidMesh.indices.size() + tmp.indices.size());
  for (uint32_t idx : tmp.indices) liquidState.fluidMesh.indices.push_back(baseV + idx);
  bbMin.x = std::min(bbMin.x, c.x - r); bbMin.y = std::min(bbMin.y, c.y - r); bbMin.z = std::min(bbMin.z, c.z - r);
  bbMax.x = std::max(bbMax.x, c.x + r); bbMax.y = std::max(bbMax.y, c.y + r); bbMax.z = std::max(bbMax.z, c.z + r);
  anyBounds = true;
 };
 appendSim(liquidState.sim);
 for (const auto* extra : liquidState.extraSims) {
  if (extra) appendSim(*extra);
 }
 if (anyBounds) {
  center = {(bbMin.x + bbMax.x) * 0.5f, (bbMin.y + bbMax.y) * 0.5f, (bbMin.z + bbMax.z) * 0.5f};
  const float dx = bbMax.x - bbMin.x, dy = bbMax.y - bbMin.y, dz = bbMax.z - bbMin.z;
  radius = std::max(0.5f, 0.5f * std::sqrt(dx * dx + dy * dy + dz * dz));
 }
 if (liquidState.fluidMesh.Empty()) {
  SetD3DMarkerActive(false);
  EaiLiquidD3D::ClearFrame();
  return true;
 }

 EaiLiquidD3D::CameraSnapshot mainCam{};
 void* cam = Call(CameraMain);
 if (!CaptureUnityCameraSnapshot(cam, mainCam)) return false;

 EaiLiquidD3D::CameraSnapshot leftEye{}, rightEye{};
 uint32_t eyeW = 0, eyeH = 0;
 bool hasVrEyes = false;
 if (vrState.active && vrState.useDedicatedEyeCams && Living(vrState.eyeCam[0]) && Living(vrState.eyeCam[1])) {
  if (CaptureUnityCameraSnapshot(vrState.eyeCam[0], leftEye) &&
      CaptureUnityCameraSnapshot(vrState.eyeCam[1], rightEye)) {
   if (vrState.hgProjHookActive.load()) {
    if (vrState.eyeAsymProj[0].m[0] > 0.01f) leftEye.proj = vrState.eyeAsymProj[0];
    if (vrState.eyeAsymProj[1].m[0] > 0.01f) rightEye.proj = vrState.eyeAsymProj[1];
   }
   hasVrEyes = true;
   eyeW = uint32_t(std::max(vrState.eyeRtW, 0));
   eyeH = uint32_t(std::max(vrState.eyeRtH, 0));
  }
 }

 // Place the single marker at the fluid cloud center (VFXAdvance has _ZWrite=0, so generous scale prevents frustum culling;
 // if LitForward retry is used, keep it compact so DepthOnly/ShadowCaster never occludes the scene).
 WriteValue(SetPosition, liquidState.d3dMarkerTr, center);
 const float s = liquidState.d3dTriedLitRetry ? 0.08f : std::clamp(radius * 2.4f, 1.2f, 36.0f);
 PoseMath::Vector3 sc{s, s, s};
 WriteValue(SetLocalScale, liquidState.d3dMarkerTr, sc);
 SetD3DMarkerActive(true);

 const PoseMath::Vector3 lightDir{0.35f, 0.85f, 0.38f};
 EaiLiquidD3D::PublishFrame(liquidState.fluidMesh, mainCam,
                            hasVrEyes ? &leftEye : nullptr,
                            hasVrEyes ? &rightEye : nullptr,
                            eyeW, eyeH, lightDir);

 const auto st = EaiLiquidD3D::GetStats();
 if (st.drawsRendered > 0) {
  if (!liquidState.d3dDrawLogged) {
   liquidState.d3dDrawLogged = true;
   char msg[240]{};
   snprintf(msg, sizeof(msg),
    "[Liquid-D3D11] Active custom HLSL anime fluid rendering! draws=%llu rtvFmt=%u dsvFmt=%u revZ=%d flipY=%d verts=%u idx=%u",
    static_cast<unsigned long long>(st.drawsRendered), st.lastRtvFmt, st.lastDsvFmt,
    st.lastReverseZ ? 1 : 0, st.lastFlipY ? 1 : 0, st.lastVerts, st.lastIndices);
   Log(msg);
  }
  return true;
 }

 // Self-healing check: if after 30 active frames the VFXAdvance marker wasn't intercepted, retry once with HGRP/LitForward!
 ++liquidState.d3dWaitFrames;
 if (liquidState.d3dWaitFrames == 30 && !liquidState.d3dTriedLitRetry) {
  liquidState.d3dTriedLitRetry = true;
  Log("[Liquid-D3D11] VFXAdvance marker not intercepted after 30 frames; switching marker to HGRP/LitForward");
  ReleaseLiquidD3DMarker();
  EnsureLiquidD3DMarker(true);
 } else if (liquidState.d3dWaitFrames >= 65) {
  Log("[Liquid-D3D11] Marker still not intercepted after 65 frames; falling back to Unity 3D pool");
  ReleaseLiquidD3DMarker();
  liquidState.d3dMarkerFailed = true;
  return false;
 }
 return true;
}

void PumpEjaculationLiquid(float dt) {
 // Auto-trigger ONLY at the end of climax burst (when burstLeft transitions active -> 0, synced with climaxBubble.wav)!
 const bool climaxBurstNow = (ahegao.weights.burstLeft > 0.01f);
 if (!climaxBurstNow && liquidState.prevClimaxBurst && soundSettings.climaxLiquidLink) {
  TriggerEjaculationBurst("climax_end");
 }
 liquidState.prevClimaxBurst = climaxBurstNow;

 if (liquidState.triggerPending.exchange(false)) {
  TriggerEjaculationBurst("test_button");
 }
 const bool mainActive = liquidState.sim.Active();
 const bool anyGroupActive = !liquidState.extraSims.empty();
 if (!mainActive && !anyGroupActive) {
  if (liquidState.d3dMarkerReady) {
   SetD3DMarkerActive(false);
   EaiLiquidD3D::ClearFrame();
  }
  if (liquidState.poolReady) HideLiquidPool();
  if (liquidState.sentNonEmpty) {
   InteractionPanel::UpdateLiquidOverlay({}, {});
   liquidState.sentNonEmpty = false;
  }
  return;
 }
 if (mainActive) {
  PoseMath::Vector3 posA = liquidState.lastTipPos;
  PoseMath::Vector3 posB = liquidState.lastOriginB;
  PoseMath::Vector3 dir = liquidState.lastTipDir;
  float floorY = liquidState.lastFloorY;
  bool hasOrigin = liquidState.hasOrigin;
  const auto liveMode = DetectCurrentEmitMode(posA, posB, dir, floorY, hasOrigin);
  // If the burst was triggered in an ooze mode and the anchor is still live, keep tracking that orifice/mouth;
  // if we are in ExternalShoot, keep tracking the live penis tip.
  if (hasOrigin) {
   if (liquidState.sim.mode == liveMode || liveMode == EjaculationLiquid::EmitMode::ExternalShoot) {
    liquidState.lastTipPos = posA;
    liquidState.lastOriginB = posB;
    liquidState.lastTipDir = dir;
    liquidState.lastFloorY = floorY;
    liquidState.hasOrigin = true;
   } else {
    liquidState.lastFloorY = floorY;
   }
  }
  if (liquidState.hasOrigin) {
   CollectPartnerBodyColliders(liquidState.bodyColliders);
   liquidState.sim.Step(dt, liquidState.lastTipPos, liquidState.lastOriginB, liquidState.lastTipDir, liquidState.lastFloorY, liquidState.bodyColliders);
  }
 }

 // Primary path: Custom D3D11 HLSL anime translucent glossy smooth-mesh renderer (inside Endfield Forward pass!)
 if (UpdateLiquidD3DCustom()) {
  if (liquidState.poolReady) HideLiquidPool();
  if (liquidState.sentNonEmpty) {
   InteractionPanel::UpdateLiquidOverlay({}, {});
   liquidState.sentNonEmpty = false;
  }
  return;
 }

 // Fallback path 1: Unity collider-free 3D Capsule+Sphere pool
 if (UpdateLiquid3DPool()) {
  if (liquidState.sentNonEmpty) {
   InteractionPanel::UpdateLiquidOverlay({}, {});
   liquidState.sentNonEmpty = false;
  }
  return;
 }

 // Fallback path: 2D projected overlay if Unity 3D Mesh contracts are unavailable
 auto cam = Call(CameraMain);
 if (!Living(cam) || !methods[WorldToViewportPoint].resolved.method_info) {
  return;
 }
 float vfovDeg = 60.f;
 Value(CameraGetFov, cam, vfovDeg);
 const float focalHalf = 1.0f / std::max(0.15f, std::tan(std::clamp(vfovDeg, 20.f, 130.f) * 0.5f * 0.01745329252f));
 const float focalScale = 0.5f * focalHalf;

 std::vector<EjaculationLiquid::ProjectedStrand> outStrands;
 std::vector<EjaculationLiquid::ProjectedDrop> outDrops;
 outStrands.reserve(liquidState.sim.strands.size());
 outDrops.reserve(liquidState.sim.droplets.size());

 auto projectPt = [&](const PoseMath::Vector3& world, float worldRadius, float& outX, float& outY, float& outRNorm) -> bool {
  PoseMath::Vector3 p = world;
  PoseMath::Vector3 vp{};
  void* args[]{&p};
  if (!Value(WorldToViewportPoint, cam, vp, args) || !PoseMath::Finite(vp)) return false;
  if (vp.z <= 0.04f || vp.z > 30.f) return false;
  if (vp.x < -0.25f || vp.x > 1.25f || vp.y < -0.25f || vp.y > 1.25f) return false;
  outX = vp.x;
  outY = 1.0f - vp.y;
  outRNorm = std::clamp((worldRadius * focalScale) / vp.z, 0.0012f, 0.035f);
  return true;
 };

 for (const auto& s : liquidState.sim.strands) {
  const float fade = std::clamp((s.lifetime - s.age) / 1.1f, 0.f, 1.f);
  if (fade <= 0.01f) continue;
  EjaculationLiquid::ProjectedStrand ps{};
  ps.nodes.reserve(s.nodes.size());
  for (size_t i = 0; i < s.nodes.size(); ++i) {
   const auto& n = s.nodes[i];
   float stretchThin = 1.0f;
   if (i > 0 && i + 1 < s.nodes.size()) {
    const auto& prev = s.nodes[i - 1];
    const auto& next = s.nodes[i + 1];
    const float d1 = std::hypot(n.pos.x - prev.pos.x, std::hypot(n.pos.y - prev.pos.y, n.pos.z - prev.pos.z));
    const float d2 = std::hypot(next.pos.x - n.pos.x, std::hypot(next.pos.y - n.pos.y, next.pos.z - n.pos.z));
    const float avg = (d1 + d2) * 0.5f;
    stretchThin = std::clamp(n.restLen / std::max(n.restLen, avg), 0.35f, 1.0f);
   }
   float x = 0, y = 0, rn = 0;
   if (projectPt(n.pos, n.radius * stretchThin, x, y, rn)) {
    ps.nodes.push_back({x, y, rn, fade});
   }
  }
  if (ps.nodes.size() >= 2) outStrands.push_back(std::move(ps));
 }

 for (const auto& d : liquidState.sim.droplets) {
  const float fade = std::clamp((d.lifetime - d.age) / 0.9f, 0.f, 1.f);
  if (fade <= 0.01f) continue;
  float x = 0, y = 0, rn = 0;
  if (projectPt(d.pos, d.radius, x, y, rn)) {
   outDrops.push_back({x, y, rn, fade});
  }
 }

 InteractionPanel::UpdateLiquidOverlay(outStrands, outDrops);
 liquidState.sentNonEmpty = !outStrands.empty() || !outDrops.empty();
}
