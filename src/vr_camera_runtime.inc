// VR camera, True Same-Frame Dual-Eye Stereo (Camera.Render -> RenderTexture[2]),
// GF2VR-style controller locomotion, and hotkey integration on the Unity main thread.

struct VrRuntimeState {
 EaiVr::Settings settings{};
 EaiVr::LocomotionState loco{};
 bool active=false;
 bool firstCameraLog=false;
 ULONGLONG lastAutoConnectTry=0;
 bool recenterPending=true;
 bool prevF7=false;
 bool wroteCamera=false,fovSaved=false;
 float savedFov=60.f;
 float writtenFov=-1.f;
 void* savedCamera=nullptr;
 PoseMath::Vector3 recenterOrigin{};
 float recenterYawDeg=0.f;
 PoseMath::Vector3 freeAnchorPos{};
 PoseMath::Quaternion freeAnchorRot{};
 bool freeAnchorValid=false;
 PoseMath::Vector3 baseCamPos{};
 PoseMath::Quaternion baseCamRot{};
 PoseMath::Vector3 writtenPos{};
 PoseMath::Quaternion writtenRot{};
 int currentEye=-1;
 int nextEye=0;
 uint64_t pairSequence=0;
 EaiVr::UnityPose pairHead{};
 bool pairHeadValid=false;
 bool uiHiddenByVr=false;

 // True Same-Frame Dual-Eye RenderTextures & dedicated offscreen eye Cameras (GF2VR-style isolation)
 std::unique_ptr<Pins> eyeRtPins;
 void* eyeRt[2]{};
 void* eyeNativePtr[2]{};
 void* eyeGo[2]{};
 void* eyeCam[2]{};
 void* eyeTr[2]{};
 void* eyeHgData[2]{};
 void* eyeSourceCam=nullptr;
 bool useDedicatedEyeCams=false;
 int eyeRtW=0,eyeRtH=0;
 bool dualEyeFailed=false;
 bool dualEyeLogged=false;
 bool dualEyeAsymmetric=true;
 bool dualEyeProjChecked=false;
 ULONGLONG worldReadySince=0;
 EaiVr::UnityMatrix4x4 eyeAsymProj[2]{};
 std::atomic_bool hgProjHookInstalled{false};
 std::atomic_bool hgProjHookActive{false};
 std::atomic_bool hgProjLogged{false};
 uint64_t hgJitterHookHandle=0;
 uint64_t hgBuildProjHookHandle=0;
 BE_ResolvedFieldV1 hgCamAdditionalDataField{};

 // First-Person VR Body (Ryu / Main Character): hide head, lock eye camera, dual-arm VR IK, palm touch tracking
 std::unique_ptr<Pins> fpPins;
 void* fpModelGo=nullptr;
 void* fpRoot=nullptr;
 void* fpHead=nullptr;
 void* fpSpine2=nullptr;
 void* fpUpperArm[2]{};
 void* fpForearm[2]{};
 void* fpHand[2]{};
 void* fpFinger2[2]{};
 void* fpFinger1[2]{};
 void* fpFinger4[2]{};
 bool fpHeadHidden=false;
 PoseMath::Vector3 fpBaseHeadScale{1.f,1.f,1.f};
 bool fpEyeValid=false;
 PoseMath::Vector3 fpEyeWorldPos{};
 PoseMath::Quaternion fpEyeWorldRot{};
 PoseMath::Vector3 fpLocalFingerFwd[2]{{-1.f,0.f,0.f},{-1.f,0.f,0.f}};
 PoseMath::Vector3 fpLocalPalmUp[2]{{0.f,1.f,0.f},{0.f,1.f,0.f}};
 bool fpHandCalibrated[2]{};
 bool fpPrevPalmValid[2]{};
 PoseMath::Vector3 fpPrevPalmPos[2]{};
 bool fpLogged=false;
} vrState;

using HgProj0Fn=EaiVr::UnityMatrix4x4(__fastcall*)(void*,void*);
using HgProj1PtrFn=EaiVr::UnityMatrix4x4(__fastcall*)(void*,const void*,void*);
using HgProj1FltFn=EaiVr::UnityMatrix4x4(__fastcall*)(void*,float,void*);
using HgProj2PtrFn=EaiVr::UnityMatrix4x4(__fastcall*)(void*,const void*,uintptr_t,void*);
using HgProj2FltFn=EaiVr::UnityMatrix4x4(__fastcall*)(void*,float,float,void*);
HgProj0Fn hgBuildProj0Next=nullptr;
HgProj1PtrFn hgBuildProj1PtrNext=nullptr;
HgProj1FltFn hgBuildProj1FltNext=nullptr;
HgProj2FltFn hgBuildProj2FltNext=nullptr;
HgProj0Fn hgJitterProj0Next=nullptr;
HgProj1PtrFn hgJitterProj1PtrNext=nullptr;
HgProj2PtrFn hgJitterProj2PtrNext=nullptr;

inline int MatchVrEyeFromHgCamera(void* hgCamSelf){
 if(!hgCamSelf||!vrState.useDedicatedEyeCams||!vrState.hgCamAdditionalDataField.field_info||
    vrState.hgCamAdditionalDataField.offset<=0)return -1;
 void* hgData=*reinterpret_cast<void* const*>(reinterpret_cast<const uint8_t*>(hgCamSelf)+vrState.hgCamAdditionalDataField.offset);
 if(!hgData)return -1;
 if(hgData==vrState.eyeHgData[0])return 0;
 if(hgData==vrState.eyeHgData[1])return 1;
 return -1;
}

inline EaiVr::UnityMatrix4x4 PatchProjForVrEye(const char* hookName,const EaiVr::UnityMatrix4x4& orig,int eye){
 EaiVr::UnityMatrix4x4 out=orig;
 const auto& p=vrState.eyeAsymProj[eye];
 const float ySign=(orig.m[5]<0.0f)?-1.0f:1.0f;
 const float zSign=(orig.m[11]>0.0f)?-1.0f:1.0f;
 out.m[0]=p.m[0];
 out.m[5]=ySign*p.m[5];
 out.m[8]=zSign*p.m[8];
 out.m[9]=ySign*zSign*p.m[9];
 vrState.hgProjHookActive=true;
 if(!vrState.hgProjLogged.exchange(true)){
  char msg[384]{};
  snprintf(msg,sizeof(msg),
   "[VR] %s hooked! orig(m0=%.3f m5=%.3f m8=%.3f m9=%.3f m10=%.4f m11=%.1f m14=%.4f) -> vrAsym(m0=%.3f m5=%.3f m8=%.3f m9=%.3f)",
   hookName,orig.m[0],orig.m[5],orig.m[8],orig.m[9],orig.m[10],orig.m[11],orig.m[14],
   out.m[0],out.m[5],out.m[8],out.m[9]);
  Log(msg);
 }
 return out;
}

EaiVr::UnityMatrix4x4 __fastcall HgBuildProj0Detour(void* self,void* method){
 const auto orig=hgBuildProj0Next?hgBuildProj0Next(self,method):EaiVr::UnityMatrix4x4{};
 const int eye=MatchVrEyeFromHgCamera(self);
 return (eye>=0&&vrState.active)?PatchProjForVrEye("HGCamera.BuildSceneRTAspectProjection(0)",orig,eye):orig;
}
EaiVr::UnityMatrix4x4 __fastcall HgBuildProj1PtrDetour(void* self,const void* arg0,void* method){
 const auto orig=hgBuildProj1PtrNext?hgBuildProj1PtrNext(self,arg0,method):EaiVr::UnityMatrix4x4{};
 const int eye=MatchVrEyeFromHgCamera(self);
 return (eye>=0&&vrState.active)?PatchProjForVrEye("HGCamera.BuildSceneRTAspectProjection(1p)",orig,eye):orig;
}
EaiVr::UnityMatrix4x4 __fastcall HgBuildProj1FltDetour(void* self,float arg0,void* method){
 const auto orig=hgBuildProj1FltNext?hgBuildProj1FltNext(self,arg0,method):EaiVr::UnityMatrix4x4{};
 const int eye=MatchVrEyeFromHgCamera(self);
 return (eye>=0&&vrState.active)?PatchProjForVrEye("HGCamera.BuildSceneRTAspectProjection(1f)",orig,eye):orig;
}
EaiVr::UnityMatrix4x4 __fastcall HgBuildProj2FltDetour(void* self,float arg0,float arg1,void* method){
 const auto orig=hgBuildProj2FltNext?hgBuildProj2FltNext(self,arg0,arg1,method):EaiVr::UnityMatrix4x4{};
 const int eye=MatchVrEyeFromHgCamera(self);
 return (eye>=0&&vrState.active)?PatchProjForVrEye("HGCamera.BuildSceneRTAspectProjection(2f)",orig,eye):orig;
}
EaiVr::UnityMatrix4x4 __fastcall HgJitterProj0Detour(void* self,void* method){
 const auto orig=hgJitterProj0Next?hgJitterProj0Next(self,method):EaiVr::UnityMatrix4x4{};
 const int eye=MatchVrEyeFromHgCamera(self);
 return (eye>=0&&vrState.active)?PatchProjForVrEye("HGCamera.GetJitteredProjectionMatrix(0)",orig,eye):orig;
}
EaiVr::UnityMatrix4x4 __fastcall HgJitterProj1PtrDetour(void* self,const void* arg0,void* method){
 const auto orig=hgJitterProj1PtrNext?hgJitterProj1PtrNext(self,arg0,method):EaiVr::UnityMatrix4x4{};
 const int eye=MatchVrEyeFromHgCamera(self);
 return (eye>=0&&vrState.active)?PatchProjForVrEye("HGCamera.GetJitteredProjectionMatrix(1p)",orig,eye):orig;
}
EaiVr::UnityMatrix4x4 __fastcall HgJitterProj2PtrDetour(void* self,const void* arg0,uintptr_t arg1,void* method){
 const auto orig=hgJitterProj2PtrNext?hgJitterProj2PtrNext(self,arg0,arg1,method):EaiVr::UnityMatrix4x4{};
 const int eye=MatchVrEyeFromHgCamera(self);
 return (eye>=0&&vrState.active)?PatchProjForVrEye("HGCamera.GetJitteredProjectionMatrix(2p)",orig,eye):orig;
}

void InstallHgCameraProjectionHooks(){
 if(vrState.hgProjHookInstalled.load()||!host||!host->hooks||!runtime)return;
 BE_FieldDescriptorV1 fdesc{"HG.RenderPipelines.Runtime.dll","HG.Rendering.Runtime","HGCamera","m_AdditionalCameraData","HG.Rendering.Runtime.HGAdditionalCameraData"};
 if(runtime->resolve_field(runtime->context,&fdesc,&vrState.hgCamAdditionalDataField)!=BE_Result_Ok||
    !vrState.hgCamAdditionalDataField.field_info||vrState.hgCamAdditionalDataField.offset<=0){
  Log("[VR] HGCamera.m_AdditionalCameraData field unavailable; keeping sym-crop mode");
  return;
 }
 BE_ResolvedClassV1 hgCamClass{};
 if(runtime->resolve_class(runtime->context,"HG.RenderPipelines.Runtime.dll","HG.Rendering.Runtime","HGCamera",&hgCamClass)!=BE_Result_Ok||
    !hgCamClass.class_info){
  Log("[VR] HGCamera class unavailable; keeping sym-crop mode");
  return;
 }
 HMODULE mod=GetModuleHandleW(L"GameAssembly.dll");
 using NextMethodFn=void*(__fastcall*)(const void*,void**);
 using MethodNameFn=const char*(__fastcall*)(const void*);
 using ParamCountFn=uint32_t(__fastcall*)(const void*);
 using ParamTypeFn=const void*(__fastcall*)(const void*,uint32_t);
 using ReturnTypeFn=const void*(__fastcall*)(const void*);
 using TypeNameFn=char*(__fastcall*)(const void*);
 using FreeFn=void(__fastcall*)(void*);
 auto nextMethod=mod?reinterpret_cast<NextMethodFn>(GetProcAddress(mod,"il2cpp_class_get_methods")):nullptr;
 auto methodName=mod?reinterpret_cast<MethodNameFn>(GetProcAddress(mod,"il2cpp_method_get_name")):nullptr;
 auto paramCount=mod?reinterpret_cast<ParamCountFn>(GetProcAddress(mod,"il2cpp_method_get_param_count")):nullptr;
 auto paramType=mod?reinterpret_cast<ParamTypeFn>(GetProcAddress(mod,"il2cpp_method_get_param")):nullptr;
 auto returnType=mod?reinterpret_cast<ReturnTypeFn>(GetProcAddress(mod,"il2cpp_method_get_return_type")):nullptr;
 auto typeName=mod?reinterpret_cast<TypeNameFn>(GetProcAddress(mod,"il2cpp_type_get_name")):nullptr;
 auto il2cppFree=mod?reinterpret_cast<FreeFn>(GetProcAddress(mod,"il2cpp_free")):nullptr;

 auto typeStr=[&](const void* t)->std::string{
  if(!t||!typeName)return "?";
  char* s=typeName(t);
  std::string r=s?s:"?";
  if(s&&il2cppFree)il2cppFree(s);
  return r;
 };

 bool any=false;
 if(nextMethod&&methodName&&paramCount&&paramType&&returnType&&typeName){
  void* iter=nullptr;
  while(void* mi=nextMethod(hgCamClass.class_info,&iter)){
   const char* nm=methodName(mi);
   if(!nm||!nm[0])continue;
   const std::string_view sv(nm);
   const bool interesting=
    sv.find("Proj")!=std::string_view::npos||sv.find("Aspect")!=std::string_view::npos||
    sv.find("ViewConstants")!=std::string_view::npos||sv.find("Frustum")!=std::string_view::npos||
    sv.find("Jitter")!=std::string_view::npos;
   if(!interesting)continue;
   const uint32_t pc=paramCount(mi);
   const std::string ret=typeStr(returnType(mi));
   std::vector<std::string> ptypes;
   std::string sig=std::string(sv)+"(";
   for(uint32_t i=0;i<pc;++i){
    std::string pt=typeStr(paramType(mi,i));
    ptypes.push_back(pt);
    if(i>0)sig+=", ";
    sig+=pt;
   }
   sig+=") -> "+ret;
   Log("[VR] HGCamera method: "+sig);

   const bool retMat=ret.find("Matrix4x4")!=std::string::npos;
   if(!retMat)continue;
   if(sv!="BuildSceneRTAspectProjection"&&sv!="GetJitteredProjectionMatrix")continue;

   BE_MethodDescriptorV1 mdesc{"HG.RenderPipelines.Runtime.dll","HG.Rendering.Runtime","HGCamera",nm,nullptr,nullptr,pc};
   BE_ResolvedMethodV1 found{};
   if(runtime->resolve_method(runtime->context,&mdesc,&found)!=BE_Result_Ok||!found.method_pointer)continue;

   void* detour=nullptr;
   void** nextOut=nullptr;
   uint64_t* handleOut=nullptr;
   if(sv=="BuildSceneRTAspectProjection"&&!vrState.hgBuildProjHookHandle){
    handleOut=&vrState.hgBuildProjHookHandle;
    if(pc==0){detour=reinterpret_cast<void*>(&HgBuildProj0Detour);nextOut=reinterpret_cast<void**>(&hgBuildProj0Next);}
    else if(pc==1&&ptypes[0]=="System.Single"){detour=reinterpret_cast<void*>(&HgBuildProj1FltDetour);nextOut=reinterpret_cast<void**>(&hgBuildProj1FltNext);}
    else if(pc==1&&ptypes[0]!="System.Double"){detour=reinterpret_cast<void*>(&HgBuildProj1PtrDetour);nextOut=reinterpret_cast<void**>(&hgBuildProj1PtrNext);}
    else if(pc==2&&ptypes[0]=="System.Single"&&ptypes[1]=="System.Single"){detour=reinterpret_cast<void*>(&HgBuildProj2FltDetour);nextOut=reinterpret_cast<void**>(&hgBuildProj2FltNext);}
   } else if(sv=="GetJitteredProjectionMatrix"&&!vrState.hgJitterHookHandle){
    handleOut=&vrState.hgJitterHookHandle;
    if(pc==0){detour=reinterpret_cast<void*>(&HgJitterProj0Detour);nextOut=reinterpret_cast<void**>(&hgJitterProj0Next);}
    else if(pc==1&&ptypes[0]!="System.Single"&&ptypes[0]!="System.Double"){detour=reinterpret_cast<void*>(&HgJitterProj1PtrDetour);nextOut=reinterpret_cast<void**>(&hgJitterProj1PtrNext);}
    else if(pc==2&&ptypes[0]!="System.Single"&&ptypes[0]!="System.Double"&&ptypes[1]!="System.Single"&&ptypes[1]!="System.Double"){detour=reinterpret_cast<void*>(&HgJitterProj2PtrDetour);nextOut=reinterpret_cast<void**>(&hgJitterProj2PtrNext);}
   }
   if(detour&&nextOut&&handleOut&&
      host->hooks->create(host->hooks->context,id,found.method_pointer,detour,nextOut,handleOut)==BE_Result_Ok){
    Log("[VR] Hooked "+sig+" for exact VR asymmetric projection");
    any=true;
   }
  }
 }
 if(any)vrState.hgProjHookInstalled=true;
 else Log("[VR] HGCamera projection methods not matched; keeping sym-crop mode");
}

// Copy ONLY safe value-type configuration fields of HGAdditionalCameraData from Camera.main onto an
// isolated VR eye camera (never shares mutable reference objects with Camera.main).
bool CopyHgAdditionalCameraData(void* srcData,void* dstData,void* dstCamera,bool logSummary){
 if(!srcData||!dstData||!dstCamera)return false;
 HMODULE mod=GetModuleHandleW(L"GameAssembly.dll");
 if(!mod)return false;
 using ObjClassFn=void*(__fastcall*)(void*);
 using NextFieldFn=void*(__fastcall*)(void*,void**);
 using FieldNameFn=const char*(__fastcall*)(void*);
 using FieldFlagsFn=int(__fastcall*)(void*);
 using FieldTypeFn=void*(__fastcall*)(void*);
 using ClassFromTypeFn=void*(__fastcall*)(void*);
 using TypeIsValueFn=bool(__fastcall*)(void*);
 using ValueSizeFn=int32_t(__fastcall*)(void*,uint32_t*);
 using FieldGetFn=void(__fastcall*)(void*,void*,void*);
 using FieldSetFn=void(__fastcall*)(void*,void*,void*);
 auto objClass=reinterpret_cast<ObjClassFn>(GetProcAddress(mod,"il2cpp_object_get_class"));
 auto nextField=reinterpret_cast<NextFieldFn>(GetProcAddress(mod,"il2cpp_class_get_fields"));
 auto fieldName=reinterpret_cast<FieldNameFn>(GetProcAddress(mod,"il2cpp_field_get_name"));
 auto fieldFlags=reinterpret_cast<FieldFlagsFn>(GetProcAddress(mod,"il2cpp_field_get_flags"));
 auto fieldType=reinterpret_cast<FieldTypeFn>(GetProcAddress(mod,"il2cpp_field_get_type"));
 auto classFromType=reinterpret_cast<ClassFromTypeFn>(GetProcAddress(mod,"il2cpp_class_from_type"));
 auto classIsValue=reinterpret_cast<TypeIsValueFn>(GetProcAddress(mod,"il2cpp_class_is_valuetype"));
 auto valueSize=reinterpret_cast<ValueSizeFn>(GetProcAddress(mod,"il2cpp_class_value_size"));
 auto fieldGet=reinterpret_cast<FieldGetFn>(GetProcAddress(mod,"il2cpp_field_get_value"));
 auto fieldSet=reinterpret_cast<FieldSetFn>(GetProcAddress(mod,"il2cpp_field_set_value"));
 if(!objClass||!nextField||!fieldName||!fieldFlags||!fieldType||!classFromType||!classIsValue||!valueSize||!fieldGet||!fieldSet){
  if(logSummary)Log("[VR] CopyHgAdditionalCameraData: IL2CPP field API unavailable");
  return false;
 }
 void* klass=objClass(srcData);
 if(!klass||klass!=objClass(dstData))return false;
 void* iter=nullptr;
 int copied=0,hgPathVal=-1,volMaskVal=-1,clearVal=-1;
 std::vector<uint8_t> buf;
 while(void* field=nextField(klass,&iter)){
  const int flags=fieldFlags(field);
  if(flags&(0x0010|0x0040))continue;
  const char* name=fieldName(field);
  if(!name||!name[0])continue;
  const std::string_view sv(name);
  if(sv=="m_Camera"){
   void* camPtr=dstCamera;
   fieldSet(dstData,field,&camPtr);
   ++copied;
   continue;
  }
  if(sv=="antialiasing"){
   // FastApproximateAntialiasing (FXAA = 1): crisp spatial AA with ZERO temporal jitter/history.
   int32_t fxaa=1;
   fieldSet(dstData,field,&fxaa);
   ++copied;
   continue;
  }
  if(sv=="allowDynamicResolution"||sv=="hasPersistentHistory"||sv=="customRenderingSettings"){
   uint8_t off=0;
   fieldSet(dstData,field,&off);
   ++copied;
   continue;
  }
  // Strict allowlist of pure value-type rendering/lighting configuration fields.
  const bool allowed=
   sv=="hgRenderPath"||sv=="clearColorMode"||sv=="backgroundColorHDR"||sv=="enableAlpha"||
   sv=="volumeLayerMask"||sv=="probeLayerMask"||sv=="flipYMode"||sv=="overrideCullingFOV"||
   sv=="fullscreenPassthrough"||sv=="invertFaceCulling"||sv=="materialMipBias"||
   sv=="probeCustomFixedExposure"||sv=="deExposureMultiplier";
  if(!allowed)continue;
  void* ftype=fieldType(field);
  void* fklass=ftype?classFromType(ftype):nullptr;
  if(!fklass||!classIsValue(fklass))continue;
  uint32_t align=0;
  const int32_t vs=valueSize(fklass,&align);
  if(vs<=0||vs>256)continue;
  buf.assign(std::max<size_t>(size_t(vs),16),0);
  fieldGet(srcData,field,buf.data());
  fieldSet(dstData,field,buf.data());
  if(sv=="hgRenderPath"&&vs>=4)std::memcpy(&hgPathVal,buf.data(),4);
  if(sv=="volumeLayerMask"&&vs>=4)std::memcpy(&volMaskVal,buf.data(),4);
  if(sv=="clearColorMode"&&vs>=4)std::memcpy(&clearVal,buf.data(),4);
  ++copied;
 }
 if(logSummary){
  char msg[256]{};
  snprintf(msg,sizeof(msg),
   "[VR] Copied HGAdditionalCameraData safe values (%d fields: hgRenderPath=%d clearColorMode=%d volumeLayerMask=0x%X aa=0)",
   copied,hgPathVal,clearVal,uint32_t(volMaskVal));
  Log(msg);
 }
 return copied>0;
}

void SetVrEyeCamerasEnabled(bool enabled){
 bool val=enabled;
 void* arg[]{&val};
 for(int i=0;i<2;++i){
  if(vrState.eyeCam[i]&&Living(vrState.eyeCam[i])){
   Call(BehaviourSetEnabled,vrState.eyeCam[i],arg);
  }
 }
}

void ReleaseVrDualEyeRts(){
 EaiVr::ClearDualEyeTextures();
 SetVrEyeCamerasEnabled(false);
 for(int i=0;i<2;++i){
  if(vrState.eyeCam[i]&&Living(vrState.eyeCam[i])){
   void* nullArg[]{nullptr};
   Call(CameraSetTargetTex,vrState.eyeCam[i],nullArg);
  }
  if(vrState.eyeGo[i]&&Living(vrState.eyeGo[i])){
   void* destroyArg[]{vrState.eyeGo[i]};
   Call(ObjDestroy,nullptr,destroyArg);
  }
  if(vrState.eyeRt[i]&&Living(vrState.eyeRt[i]))Call(RtRelease,vrState.eyeRt[i]);
  vrState.eyeRt[i]=nullptr;
  vrState.eyeNativePtr[i]=nullptr;
  vrState.eyeGo[i]=nullptr;
  vrState.eyeCam[i]=nullptr;
  vrState.eyeTr[i]=nullptr;
  vrState.eyeHgData[i]=nullptr;
 }
 vrState.eyeSourceCam=nullptr;
 vrState.useDedicatedEyeCams=false;
 vrState.eyeRtPins.reset();
 vrState.eyeRtW=vrState.eyeRtH=0;
 vrState.dualEyeLogged=false;
 vrState.dualEyeAsymmetric=true;
 vrState.dualEyeProjChecked=false;
}

bool EnsureVrDualEyeRts(void* mainCam,int targetW,int targetH){
 if(vrState.dualEyeFailed)return false;
 if(!runtime||!runtime->object_new||!renderTextureClass.class_info||
    !methods[RtCtor].resolved.method_info||!methods[RtCreate].resolved.method_info||
    !methods[TexGetNativePtr].resolved.method_info||!methods[CameraRender].resolved.method_info||
    !methods[CameraSetTargetTex].resolved.method_info||!methods[CameraSetProj].resolved.method_info||
    !methods[CameraResetProj].resolved.method_info){
  vrState.dualEyeFailed=true;
  Log("[VR] True Dual-Eye contracts unavailable; falling back to Mono 6DoF");
  return false;
 }
 const int w=int(EaiVr::AlignEyeDimension(uint32_t(std::max(targetW,512))));
 const int h=int(EaiVr::AlignEyeDimension(uint32_t(std::max(targetH,512))));
 const bool rtsAlive=vrState.eyeRt[0]&&vrState.eyeRt[1]&&vrState.eyeRtW==w&&vrState.eyeRtH==h&&
  Living(vrState.eyeRt[0])&&Living(vrState.eyeRt[1])&&vrState.eyeNativePtr[0]&&vrState.eyeNativePtr[1];
 const bool camsAlive=!vrState.useDedicatedEyeCams||
  (vrState.eyeCam[0]&&vrState.eyeCam[1]&&Living(vrState.eyeCam[0])&&Living(vrState.eyeCam[1])&&
   Living(vrState.eyeTr[0])&&Living(vrState.eyeTr[1]));
 if(rtsAlive&&camsAlive){
  return true;
 }
 ReleaseVrDualEyeRts();
 auto pins=std::make_unique<Pins>();
 bool usedHdr=false;
 for(int eye=0;eye<2;++eye){
  void* raw=runtime->object_new(runtime->context,renderTextureClass.class_info);
  void* pinned=pins->Keep(raw);
  if(!pinned){ReleaseVrDualEyeRts();vrState.dualEyeFailed=true;return false;}
  int cw=w,ch=h,depth=24,hdrFmt=2; // RenderTextureFormat.ARGBHalf (16-bit float HDR)
  bool ok=false;
  if(methods[RtCtorFormat].resolved.method_info){
   void* hdrArgs[]{&cw,&ch,&depth,&hdrFmt};
   Call(RtCtorFormat,pinned,hdrArgs,&ok);
   if(ok)usedHdr=true;
  }
  if(!ok){
   void* ctorArgs[]{&cw,&ch,&depth};
   Call(RtCtor,pinned,ctorArgs,&ok);
  }
  if(!ok){ReleaseVrDualEyeRts();vrState.dualEyeFailed=true;Log("[VR] RenderTexture..ctor failed");return false;}
  int aa=1;
  void* aaArg[]{&aa};
  Call(RtSetAntiAliasing,pinned,aaArg);
  bool created=false;
  if(!Value(RtCreate,pinned,created)||!created){ReleaseVrDualEyeRts();vrState.dualEyeFailed=true;Log("[VR] RenderTexture.Create failed");return false;}
  void* nativePtr=nullptr;
  if(!Value(TexGetNativePtr,pinned,nativePtr)||!nativePtr){ReleaseVrDualEyeRts();vrState.dualEyeFailed=true;Log("[VR] GetNativeTexturePtr failed");return false;}
  vrState.eyeRt[eye]=pinned;
  vrState.eyeNativePtr[eye]=nativePtr;
 }
 // Create two isolated offscreen eye Cameras with HGAdditionalCameraData attached so HGRenderPipeline
 // renders both eyes cleanly WITHOUT mutating Camera.main.targetTexture (which corrupts DoF/TAA & crashes).
 const bool canCreateEyeCams=gameObjectClass.class_info&&cameraClass.type_object&&
  hgAdditionalCamDataClass.type_object&&
  methods[GoCtor].resolved.method_info&&methods[GoAddComponent].resolved.method_info&&
  methods[CameraCopyFrom].resolved.method_info&&methods[BehaviourSetEnabled].resolved.method_info&&Living(mainCam);
 if(!canCreateEyeCams){
  ReleaseVrDualEyeRts();
  vrState.dualEyeFailed=true;
  Log("[VR] Isolated HGAdditionalCameraData eye camera contracts unavailable; falling back safely");
  return false;
 }
 void* srcHgData=nullptr;
 if(hgAdditionalCamDataClass.type_object&&methods[CompGetComponent].resolved.method_info){
  void* hgArg[]{hgAdditionalCamDataClass.type_object};
  srcHgData=pins->Keep(Call(CompGetComponent,mainCam,hgArg));
 }
 bool createdBoth=true;
 for(int eye=0;eye<2;++eye){
  void* go=pins->Keep(runtime->object_new(runtime->context,gameObjectClass.class_info));
  bool ok=false;
  if(go)Call(GoCtor,go,nullptr,&ok);
  if(!go||!ok){createdBoth=false;break;}
  // Keep GameObject ACTIVE so HGAdditionalCameraData.Awake/OnEnable runs; disable Camera component so
  // Unity never auto-renders it during the normal pass (only our explicit Camera.Render() draws it).
  void* camTypeArg[]{cameraClass.type_object};
  void* camObj=pins->Keep(Call(GoAddComponent,go,camTypeArg));
  void* trObj=camObj?pins->Keep(Call(ComponentTransform,camObj)):nullptr;
  if(!camObj||!trObj){createdBoth=false;break;}
  void* copyArg[]{mainCam};
  Call(CameraCopyFrom,camObj,copyArg);
  bool off=false;
  void* offArg[]{&off};
  Call(BehaviourSetEnabled,camObj,offArg);
  Call(CameraSetPhysical,camObj,offArg);
  Call(CameraResetAspect,camObj);
  Call(CameraResetView,camObj);
  Call(CameraResetProj,camObj);
  float nearC=0.05f;
  void* nearArg[]{&nearC};
  Call(CameraSetNearClip,camObj,nearArg);
  float depth=-100.0f+float(eye);
  void* depthArg[]{&depth};
  Call(CameraSetDepth,camObj,depthArg);
  void* hgTypeArg[]{hgAdditionalCamDataClass.type_object};
  void* hgData=pins->Keep(Call(GoAddComponent,go,hgTypeArg));
  if(hgData&&srcHgData){
   CopyHgAdditionalCameraData(srcHgData,hgData,camObj,eye==0);
  }
  void* rtArg[]{vrState.eyeRt[eye]};
  Call(CameraSetTargetTex,camObj,rtArg);
  vrState.eyeGo[eye]=go;
  vrState.eyeCam[eye]=camObj;
  vrState.eyeTr[eye]=trObj;
  vrState.eyeHgData[eye]=hgData;
 }
 if(!createdBoth){
  ReleaseVrDualEyeRts();
  vrState.dualEyeFailed=true;
  Log("[VR] Failed to construct isolated HGAdditionalCameraData eye cameras; falling back safely");
  return false;
 }
 vrState.useDedicatedEyeCams=true;
 vrState.eyeSourceCam=mainCam;
 InstallHgCameraProjectionHooks();
 Log("[VR] Created isolated HGAdditionalCameraData Dual-Eye Cameras + RTs ("+std::to_string(w)+"x"+std::to_string(h)+(usedHdr?", HDR16F)":", LDR8)"));
 vrState.eyeRtPins=std::move(pins);
 vrState.eyeRtW=w;
 vrState.eyeRtH=h;
 return true;
}

void RemoveVrFirstPersonBodyLayer(){
 if(vrState.fpHeadHidden&&Living(vrState.fpHead)){
  WriteValue(SetLocalScale,vrState.fpHead,vrState.fpBaseHeadScale);
 }
 vrState.fpHeadHidden=false;
 vrState.fpEyeValid=false;
 vrHandTouch.active=false;
 vrHandTouch.valid[0]=vrHandTouch.valid[1]=false;
}

void ClearVrFirstPersonBones(){
 RemoveVrFirstPersonBodyLayer();
 vrState.fpPins.reset();
 vrState.fpModelGo=vrState.fpRoot=vrState.fpHead=vrState.fpSpine2=nullptr;
 for(int i=0;i<2;++i){
  vrState.fpUpperArm[i]=vrState.fpForearm[i]=vrState.fpHand[i]=nullptr;
  vrState.fpFinger2[i]=vrState.fpFinger1[i]=vrState.fpFinger4[i]=nullptr;
  vrState.fpHandCalibrated[i]=false;
  vrState.fpPrevPalmValid[i]=false;
 }
 vrState.fpLogged=false;
}

bool EnsureVrFirstPersonBones(){
 auto entity=Call(Main);
 auto model=entity?Call(Model,entity):nullptr;
 auto go=model?Call(ModelGo,model):nullptr;
 auto root=go?Call(GoTransform,go):nullptr;
 if(!Living(go)||!Living(root)){ClearVrFirstPersonBones();return false;}
 if(vrState.fpModelGo==go&&Living(vrState.fpHead)&&Living(vrState.fpRoot))return true;
 ClearVrFirstPersonBones();
 auto pins=std::make_unique<Pins>();
 void* pGo=pins->Keep(go);
 void* pRoot=pins->Keep(root);
 auto find=[&](const char* name)->void*{int budget=4096;return BreastFind(pRoot,name,*pins,budget);};
 void* head=find("Bip001_Head");
 if(!Living(head))return false;
 void* spine2=find("Bip001_Spine2");
 if(!Living(spine2))spine2=find("Bip001_Spine1");
 if(!Living(spine2))spine2=find("Bip001_Spine");
 vrState.fpModelGo=pGo;
 vrState.fpRoot=pRoot;
 vrState.fpHead=head;
 vrState.fpSpine2=spine2;
 const char* uNames[2]{"Bip001_L_UpperArm","Bip001_R_UpperArm"};
 const char* fNames[2]{"Bip001_L_Forearm","Bip001_R_Forearm"};
 const char* hNames[2]{"Bip001_L_Hand","Bip001_R_Hand"};
 const char* f2Names[2]{"Bip001_L_Finger2","Bip001_R_Finger2"};
 const char* f1Names[2]{"Bip001_L_Finger1","Bip001_R_Finger1"};
 const char* f4Names[2]{"Bip001_L_Finger4","Bip001_R_Finger4"};
 for(int s=0;s<2;++s){
  vrState.fpUpperArm[s]=find(uNames[s]);
  vrState.fpForearm[s]=find(fNames[s]);
  vrState.fpHand[s]=find(hNames[s]);
  vrState.fpFinger2[s]=find(f2Names[s]);
  vrState.fpFinger1[s]=find(f1Names[s]);
  vrState.fpFinger4[s]=find(f4Names[s]);
 }
 vrState.fpPins=std::move(pins);
 if(!vrState.fpLogged){
  vrState.fpLogged=true;
  Log("[VR-FP] Bound main character head & dual-arm bones for First-Person VR ("+ObjectName(pGo)+
      ", L="+std::string(vrState.fpHand[0]?"ok":"missing")+", R="+std::string(vrState.fpHand[1]?"ok":"missing")+")");
 }
 return true;
}

bool IsVrWorldReady();

void ApplyVrFirstPersonBody(float dt){
 const bool fpActive=vrState.active&&
  vrState.settings.anchorMode==static_cast<int>(EaiVr::AnchorMode::FirstPerson)&&
  IsVrWorldReady();
 if(!fpActive){
  if(vrState.fpHeadHidden||vrHandTouch.active)RemoveVrFirstPersonBodyLayer();
  return;
 }
 if(!EnsureVrFirstPersonBones())return;

 // 1. Compute exact chest/head orientation frame BEFORE shrinking head (head position stays exact).
 PoseMath::Vector3 headPos{},chestPos{},shL{},shR{};
 PoseMath::Quaternion chestFrame{};
 bool hasFrame=false;
 if(Value(Position,vrState.fpHead,headPos)){
  if(Living(vrState.fpSpine2)&&Living(vrState.fpUpperArm[0])&&Living(vrState.fpUpperArm[1])&&
     Value(Position,vrState.fpSpine2,chestPos)&&
     Value(Position,vrState.fpUpperArm[0],shL)&&
     Value(Position,vrState.fpUpperArm[1],shR)){
   hasFrame=BreastPhysics::ChestFrame(chestPos,headPos,shL,shR,chestFrame);
  }
  if(!hasFrame&&Value(WorldRotation,vrState.fpRoot,chestFrame)&&PoseMath::Normalize(chestFrame)){
   hasFrame=true;
  }
  if(hasFrame){
   // Position VR eyes at Ryu's eyes (slightly up & forward from Bip001_Head neck/head pivot).
   const auto eyeOff=PoseMath::Rotate(chestFrame,{0.f,0.08f+vrState.settings.fpEyeUp,0.07f+vrState.settings.fpEyeForward});
   vrState.fpEyeWorldPos={headPos.x+eyeOff.x,headPos.y+eyeOff.y,headPos.z+eyeOff.z};
   vrState.fpEyeWorldRot=chestFrame;
   vrState.fpEyeValid=true;
  }
 }

 // 2. Hide main character head cleanly by scaling Bip001_Head to 0.001 (restored automatically on exit).
 PoseMath::Vector3 curHeadScale{1.f,1.f,1.f};
 if(Value(LocalScale,vrState.fpHead,curHeadScale)){
  if(!vrState.fpHeadHidden&&curHeadScale.x>0.05f&&curHeadScale.y>0.05f&&curHeadScale.z>0.05f){
   vrState.fpBaseHeadScale=curHeadScale;
  }
  const PoseMath::Vector3 tiny{0.001f,0.001f,0.001f};
  if(WriteValue(SetLocalScale,vrState.fpHead,tiny)){
   vrState.fpHeadHidden=true;
  }
 }

 // 3. Override BOTH arms (UpperArm, Forearm, Hand) with VR controllers via 2-bone analytical IK!
 const auto track=EaiVr::ReadTracking();
 const auto ctrl=EaiVr::ReadControllerInput();
 if(!track.valid||!ctrl.valid||!vrState.fpEyeValid){
  vrHandTouch.active=false;
  vrHandTouch.valid[0]=vrHandTouch.valid[1]=false;
  return;
 }

 const PoseMath::Quaternion baseRot=vrState.settings.followPitch?vrState.fpEyeWorldRot:EaiVr::YawOnlyQuaternion(vrState.fpEyeWorldRot);
 const PoseMath::Quaternion invRecenter=PoseMath::YawPitch(-vrState.recenterYawDeg,0.f);
 const auto centerEyePose=EaiVr::ComposeCameraPose(
  vrState.fpEyeWorldPos,vrState.fpEyeWorldRot,vrState.settings.followPitch,
  vrState.recenterOrigin,vrState.recenterYawDeg,
  track.head,{0.f,0.f,0.f},vrState.settings.worldScale,vrState.settings.ipdScale);

 vrHandTouch.active=true;
 const float safeDt=std::clamp(dt,0.004f,0.1f);

 for(int s=0;s<2;++s){
  vrHandTouch.valid[s]=false;
  const bool poseOk=(s==0)?ctrl.leftHandPoseValid:ctrl.rightHandPoseValid;
  if(!poseOk||!Living(vrState.fpUpperArm[s])||!Living(vrState.fpForearm[s])||!Living(vrState.fpHand[s])){
   vrState.fpPrevPalmValid[s]=false;
   continue;
  }

  // Calibrate local hand finger-forward and palm-up axes once from actual character bone geometry.
  if(!vrState.fpHandCalibrated[s]){
   PoseMath::Vector3 hPos{},f2Pos{},f1Pos{},f4Pos{};
   PoseMath::Quaternion hRot{};
   if(Value(Position,vrState.fpHand[s],hPos)&&Value(WorldRotation,vrState.fpHand[s],hRot)&&PoseMath::Normalize(hRot)){
    const auto invH=PoseMath::Inverse(hRot);
    if(Living(vrState.fpFinger2[s])&&Value(Position,vrState.fpFinger2[s],f2Pos)){
     auto lf=PoseMath::Rotate(invH,Handshake::Sub(f2Pos,hPos));
     if(Handshake::Unit(lf))vrState.fpLocalFingerFwd[s]=lf;
    }
    if(Living(vrState.fpFinger1[s])&&Living(vrState.fpFinger4[s])&&
       Value(Position,vrState.fpFinger1[s],f1Pos)&&Value(Position,vrState.fpFinger4[s],f4Pos)){
     auto sideV=PoseMath::Rotate(invH,Handshake::Sub(f1Pos,f4Pos));
     if(Handshake::Unit(sideV)){
      // Index minus pinky -> thumb side (up in grip pose!).
      vrState.fpLocalPalmUp[s]=sideV;
     }
    }
    vrState.fpHandCalibrated[s]=true;
   }
  }

  // Map VR controller hand into Unity world space at 1:1 human arm scale relative to Ryu's eyes!
  const auto& hPose=(s==0)?ctrl.leftHandUnity:ctrl.rightHandUnity;
  const PoseMath::Vector3 relFromHead{
   hPose.position.x-track.head.position.x,
   hPose.position.y-track.head.position.y,
   hPose.position.z-track.head.position.z
  };
  const auto relWorld=PoseMath::Rotate(baseRot,PoseMath::Rotate(invRecenter,relFromHead));
  const PoseMath::Vector3 targetWrist{
   centerEyePose.position.x+relWorld.x,
   centerEyePose.position.y+relWorld.y,
   centerEyePose.position.z+relWorld.z
  };
  PoseMath::Quaternion targetHandRot=PoseMath::Multiply(baseRot,PoseMath::Multiply(invRecenter,hPose.rotation));
  if(!PoseMath::Normalize(targetHandRot))targetHandRot=baseRot;

  // Solve 2-bone analytical IK (UpperArm + Forearm).
  PoseMath::Vector3 shPos{},elPos{},wrPos{};
  PoseMath::Quaternion uRot{};
  if(!Value(Position,vrState.fpUpperArm[s],shPos)||
     !Value(Position,vrState.fpForearm[s],elPos)||
     !Value(Position,vrState.fpHand[s],wrPos)||
     !Value(WorldRotation,vrState.fpUpperArm[s],uRot)||!PoseMath::Normalize(uRot)){
   continue;
  }
  const float upperLen=std::clamp(Handshake::Length(Handshake::Sub(elPos,shPos)),0.15f,0.55f);
  const float foreLen=std::clamp(Handshake::Length(Handshake::Sub(wrPos,elPos)),0.15f,0.55f);
  PoseMath::Vector3 toTarget=Handshake::Sub(targetWrist,shPos);
  const float rawDist=Handshake::Length(toTarget);
  const float minDist=std::abs(upperLen-foreLen)+0.015f;
  const float maxDist=upperLen+foreLen-0.010f;
  PoseMath::Vector3 clampedWrist=targetWrist;
  if(rawDist>1e-4f){
   const float clampedDist=std::clamp(rawDist,minDist,maxDist);
   clampedWrist=Handshake::Add(shPos,Handshake::Scale(toTarget,clampedDist/rawDist));
  }

  const float sideSign=(s==0)?-1.f:1.f;
  const PoseMath::Vector3 pole=PoseMath::Rotate(chestFrame,{sideSign*0.65f,-0.80f,-0.55f});
  PoseMath::Vector3 solvedElbow{};
  if(Handshake::Elbow(shPos,clampedWrist,upperLen,foreLen,pole,solvedElbow)){
   // Write UpperArm world rotation.
   const PoseMath::Quaternion dUpper=Handshake::Aim(Handshake::Sub(elPos,shPos),Handshake::Sub(solvedElbow,shPos));
   PoseMath::Quaternion newURot=PoseMath::Multiply(dUpper,uRot);
   if(PoseMath::Normalize(newURot)){
    WriteValue(SetWorldRotation,vrState.fpUpperArm[s],newURot);
   }
   // Re-read Forearm & Hand after UpperArm update, then write Forearm world rotation.
   PoseMath::Vector3 elPos2{},wrPos2{};
   PoseMath::Quaternion fRot{};
   if(Value(Position,vrState.fpForearm[s],elPos2)&&
      Value(Position,vrState.fpHand[s],wrPos2)&&
      Value(WorldRotation,vrState.fpForearm[s],fRot)&&PoseMath::Normalize(fRot)){
    const PoseMath::Quaternion dFore=Handshake::Aim(Handshake::Sub(wrPos2,elPos2),Handshake::Sub(clampedWrist,elPos2));
    PoseMath::Quaternion newFRot=PoseMath::Multiply(dFore,fRot);
    if(PoseMath::Normalize(newFRot)){
     WriteValue(SetWorldRotation,vrState.fpForearm[s],newFRot);
    }
   }
  }

  // Write Hand world rotation aligned to VR controller orientation.
  PoseMath::Quaternion curHRot{};
  if(Value(WorldRotation,vrState.fpHand[s],curHRot)&&PoseMath::Normalize(curHRot)){
   const PoseMath::Vector3 ctrlFwd=PoseMath::Rotate(targetHandRot,{0.f,0.f,1.f});
   const PoseMath::Vector3 ctrlUp=PoseMath::Rotate(targetHandRot,{0.f,1.f,0.f});
   PoseMath::Quaternion newHRot=Handshake::PalmRotation(curHRot,vrState.fpLocalFingerFwd[s],vrState.fpLocalPalmUp[s],ctrlFwd,ctrlUp);
   if(PoseMath::Normalize(newHRot)){
    WriteValue(SetWorldRotation,vrState.fpHand[s],newHRot);
   }
  }

  // Record final palm center position & velocity for real-time breast touch physics ("摸奶").
  PoseMath::Vector3 finalHandPos{},finalF2Pos{};
  if(Value(Position,vrState.fpHand[s],finalHandPos)){
   PoseMath::Vector3 palmPos=finalHandPos;
   if(Living(vrState.fpFinger2[s])&&Value(Position,vrState.fpFinger2[s],finalF2Pos)){
    palmPos=PoseMath::Lerp(finalHandPos,finalF2Pos,0.55f);
   } else {
    const auto fwd=PoseMath::Rotate(targetHandRot,{0.f,0.f,0.055f});
    palmPos=Handshake::Add(finalHandPos,fwd);
   }
   PoseMath::Vector3 vel{};
   if(vrState.fpPrevPalmValid[s]){
    vel={
     (palmPos.x-vrState.fpPrevPalmPos[s].x)/safeDt,
     (palmPos.y-vrState.fpPrevPalmPos[s].y)/safeDt,
     (palmPos.z-vrState.fpPrevPalmPos[s].z)/safeDt
    };
   }
   vrState.fpPrevPalmPos[s]=palmPos;
   vrState.fpPrevPalmValid[s]=true;
   vrHandTouch.pos[s]=palmPos;
   vrHandTouch.vel[s]=vel;
   vrHandTouch.valid[s]=true;
  }
 }
}

void RestoreVrCamera(){
 ClearVrFirstPersonBones();
 ReleaseVrDualEyeRts();
 if(vrState.fovSaved&&Living(vrState.savedCamera)){
  WriteValue(CameraSetFov,vrState.savedCamera,vrState.savedFov);
 }
 if(vrState.wroteCamera&&Living(vrState.savedCamera)){
  auto tr=Call(ComponentTransform,vrState.savedCamera);
  if(Living(tr)){
   WriteValue(SetPosition,tr,vrState.baseCamPos);
   WriteValue(SetWorldRotation,tr,vrState.baseCamRot);
  }
 }
 if(vrState.uiHiddenByVr){
  vrState.uiHiddenByVr=false;
  if(!freeCamera.enabled||!freeCamera.hideUi)RestoreCameraUi();
 }
 vrState.wroteCamera=false;
 vrState.fovSaved=false;
 vrState.writtenFov=-1.f;
 vrState.savedCamera=nullptr;
 vrState.freeAnchorValid=false;
 vrState.pairHeadValid=false;
 vrState.currentEye=-1;
 vrState.loco.Reset();
 EaiVr::SetRenderedEye(-1,0);
}

bool ToggleVrStreaming(bool enable){
 if(enable==vrState.active)return true;
 if(enable){
  if(!EaiVr::IsLaunchModeEnabled()){
   EaiVr::SetStreaming(true);
   return false;
  }
  InstallCameraOutput();
  EaiVr::UpdateSettings(vrState.settings);
  if(!EaiVr::SetStreaming(true))return false;
  vrState.active=true;
  vrState.recenterPending=true;
  vrState.freeAnchorValid=false;
  vrState.pairHeadValid=false;
  vrState.dualEyeFailed=false;
  vrState.loco.Reset();
  vrState.nextEye=0;
  Log("VR streaming enabled");
  return true;
 }
 vrState.active=false;
 EaiVr::SetStreaming(false);
 RestoreVrCamera();
 Log("VR streaming disabled");
 return true;
}

void RecenterVrView(){
 vrState.recenterPending=true;
 vrState.freeAnchorValid=false;
 vrState.loco.Reset();
}

bool IsVrWorldReady(){
 if(!Call(Main))return false;
 if(lookContracts){
  auto player=Call(Player);
  auto manager=player?runtime->field_get_value_object(runtime->context,squad.field_info,player):nullptr;
  bool loading=true;
  if(!manager||!Value(Loading,manager,loading)||loading)return false;
 }
 return true;
}

void ApplyVrCameraView(bool allowDualEyeRender){
 thread_local bool inDualEyeRender=false;
 if(!vrState.active||inDualEyeRender)return;
 if(!IsVrWorldReady()){
  vrState.worldReadySince=0;
  SetVrEyeCamerasEnabled(false);
  EaiVr::ClearDualEyeTextures();
  return;
 }
 const ULONGLONG nowTick=GetTickCount64();
 if(!vrState.worldReadySince)vrState.worldReadySince=nowTick;
 auto cam=Call(CameraMain);
 auto tr=cam?Call(ComponentTransform,cam):nullptr;
 if(!Living(cam)||!Living(tr))return;

 PoseMath::Vector3 curPos{};
 PoseMath::Quaternion curRot{};
 if(!Value(Position,tr,curPos)||!Value(WorldRotation,tr,curRot)||!PoseMath::Finite(curPos)||!PoseMath::Normalize(curRot))return;
 if(!vrState.wroteCamera||!PoseMath::SamePosition(curPos,vrState.writtenPos))vrState.baseCamPos=curPos;
 if(!vrState.wroteCamera||!PoseMath::SameRotation(curRot,vrState.writtenRot))vrState.baseCamRot=curRot;

 const auto track=EaiVr::ReadTracking();
 if(!track.valid)return;

 if(vrState.recenterPending){
  vrState.recenterOrigin=track.head.position;
  vrState.recenterYawDeg=EaiVr::ExtractYawDegrees(track.head.rotation);
  vrState.recenterPending=false;
 }

 // Determine camera anchor based on selected VR anchor mode (defaults to FreeView in VR mode).
 PoseMath::Vector3 anchorPos=vrState.baseCamPos;
 PoseMath::Quaternion anchorRot=vrState.baseCamRot;
 bool followPitch=vrState.settings.followPitch;
 if(vrState.settings.anchorMode==static_cast<int>(EaiVr::AnchorMode::FirstPerson)){
  if(vrState.fpEyeValid){
   anchorPos=vrState.fpEyeWorldPos;
   anchorRot=vrState.fpEyeWorldRot;
  } else {
   auto entity=Call(Main);
   auto model=entity?Call(Model,entity):nullptr;
   auto go=model?Call(ModelGo,model):nullptr;
   auto root=go?Call(GoTransform,go):nullptr;
   if(Living(root)){
    PoseMath::Vector3 rPos{};PoseMath::Quaternion rRot{};
    if(Value(Position,root,rPos)&&Value(WorldRotation,root,rRot)&&PoseMath::Normalize(rRot)){
     const auto fwd=PoseMath::Rotate(rRot,{0.f,1.52f+vrState.settings.fpEyeUp,vrState.settings.fpEyeForward});
     anchorPos={rPos.x+fwd.x,rPos.y+fwd.y,rPos.z+fwd.z};
     anchorRot=rRot;
     followPitch=false;
    }
   }
  }
 } else if(vrState.settings.anchorMode==static_cast<int>(EaiVr::AnchorMode::FreeView)){
  if(!vrState.freeAnchorValid){
   vrState.freeAnchorPos=vrState.baseCamPos;
   vrState.freeAnchorRot=EaiVr::YawOnlyQuaternion(vrState.baseCamRot);
   vrState.freeAnchorValid=true;
  }
  anchorPos=vrState.freeAnchorPos;
  anchorRot=vrState.freeAnchorRot;
  followPitch=false;
 }

 // Apply GF2VR-style locomotion offset & turn yaw on top of anchor (disabled in FirstPerson so head stays locked to Ryu's eyes).
 if(vrState.settings.anchorMode!=static_cast<int>(EaiVr::AnchorMode::FirstPerson)){
  anchorPos={
   anchorPos.x+vrState.loco.offsetWorld.x,
   anchorPos.y+vrState.loco.offsetWorld.y,
   anchorPos.z+vrState.loco.offsetWorld.z
  };
  anchorRot=PoseMath::Multiply(anchorRot,PoseMath::YawPitch(vrState.loco.yawOffsetDeg,0.f));
  if(!PoseMath::Normalize(anchorRot))anchorRot={};
 }

 // True Same-Frame Dual-Eye Stereo (Native Unity Render Loop — ZERO manual Camera.Render() calls!):
 // Enable two isolated HGAdditionalCameraData eye cameras with ResetAspect + usePhysicalProperties=false
 // so Unity's own native C++ render loop renders both eyes safely into eyeRt[0/1] every frame,
 // then BlitSrvToRtv applies exact OpenXR XrFovf asymmetric optical alignment.
 if(vrState.settings.renderMode==static_cast<int>(EaiVr::RenderMode::TrueDualEye)&&!vrState.dualEyeFailed&&
    vrState.worldReadySince&&nowTick-vrState.worldReadySince>=2500){
  if(allowDualEyeRender){
   const auto st=EaiVr::ReadStatus();
   const int rtW=st.eyeWidth?int(st.eyeWidth):1280;
   const int rtH=st.eyeHeight?int(st.eyeHeight):1280;
   if(EnsureVrDualEyeRts(cam,rtW,rtH)){
    float farClip=1000.f;
    Value(CameraFarClip,cam,farClip);
    const float rtAspect=vrState.eyeRtH>0?float(vrState.eyeRtW)/float(vrState.eyeRtH):1.0f;
    const float renderedVfov=EaiVr::RequiredSymmetricVfovDegrees(track.fov[0],track.fov[1],rtAspect);
    for(int eye=0;eye<2;++eye){
     void* renderCam=vrState.eyeCam[eye];
     void* renderTr=vrState.eyeTr[eye];
     const auto eyePose=EaiVr::ComposeCameraPose(
      anchorPos,anchorRot,followPitch,
      vrState.recenterOrigin,vrState.recenterYawDeg,
      track.head,track.eyeOffsetLocal[eye],
      vrState.settings.worldScale,vrState.settings.ipdScale,
      track.eyeRotLocal[eye]);
     vrState.eyeAsymProj[eye]=EaiVr::BuildUnityAsymmetricProjection(track.fov[eye],0.05f,farClip);
     WriteValue(SetPosition,renderTr,eyePose.position);
     WriteValue(SetWorldRotation,renderTr,eyePose.rotation);
     WriteValue(CameraSetFov,renderCam,renderedVfov);
    }
    SetVrEyeCamerasEnabled(true);
    const bool useDirectAsym=vrState.hgProjHookActive.load();
    // Measure actual rendered projection (m0, m5) from eyeCam[0] for sym-crop fallback.
    float submitVfov=renderedVfov;
    float submitAspect=rtAspect;
    EaiVr::UnityMatrix4x4 actualProj{};
    if(!useDirectAsym&&Value(CameraGetProj,vrState.eyeCam[0],actualProj)&&actualProj.m[0]>0.05f&&actualProj.m[5]>0.05f){
     const float actualHalfH=1.0f/actualProj.m[5];
     const float actualHalfW=1.0f/actualProj.m[0];
     submitVfov=std::clamp(2.0f*std::atan(actualHalfH)*EaiVr::kRadToDeg,40.0f,140.0f);
     submitAspect=std::clamp(actualHalfW/actualHalfH,0.3f,3.0f);
    }
    EaiVr::SubmitDualEyeTextures(
     vrState.eyeNativePtr[0],vrState.eyeNativePtr[1],++vrState.pairSequence,
     useDirectAsym,submitVfov,submitAspect,track.xrEyePose);
    if(!vrState.dualEyeLogged){
     vrState.dualEyeLogged=true;
     char dbg[512]{};
     snprintf(dbg,sizeof(dbg),
      "[VR] True Same-Frame Dual-Eye Stereo active (%dx%d, native-loop isolated-cams, FXAA, %s ipdX=(%.4f,%.4f) L_fov=(%.1f,%.1f,%.1f,%.1f) R_fov=(%.1f,%.1f,%.1f,%.1f) eye0Rot=(%.4f,%.4f,%.4f,%.4f))",
      vrState.eyeRtW,vrState.eyeRtH,useDirectAsym?"direct-asym":"sym-crop",
      track.eyeOffsetLocal[0].x,track.eyeOffsetLocal[1].x,
      track.fov[0].angleLeft*EaiVr::kRadToDeg,track.fov[0].angleRight*EaiVr::kRadToDeg,
      track.fov[0].angleUp*EaiVr::kRadToDeg,track.fov[0].angleDown*EaiVr::kRadToDeg,
      track.fov[1].angleLeft*EaiVr::kRadToDeg,track.fov[1].angleRight*EaiVr::kRadToDeg,
      track.fov[1].angleUp*EaiVr::kRadToDeg,track.fov[1].angleDown*EaiVr::kRadToDeg,
      track.eyeRotLocal[0].x,track.eyeRotLocal[0].y,track.eyeRotLocal[0].z,track.eyeRotLocal[0].w);
     Log(dbg);
    }
   }
  }
  if(!vrState.dualEyeFailed){
   const auto centerPose=EaiVr::ComposeCameraPose(
    anchorPos,anchorRot,followPitch,
    vrState.recenterOrigin,vrState.recenterYawDeg,
    track.head,{0,0,0},
    vrState.settings.worldScale,vrState.settings.ipdScale);
   if(!vrState.fovSaved||vrState.savedCamera!=cam){
    float f=60.f;
    if(Value(CameraGetFov,cam,f)){vrState.savedFov=f;vrState.fovSaved=true;vrState.savedCamera=cam;vrState.writtenFov=-1.f;}
   }
   if(WriteValue(SetPosition,tr,centerPose.position)&&WriteValue(SetWorldRotation,tr,centerPose.rotation)){
    vrState.wroteCamera=true;
    vrState.writtenPos=centerPose.position;
    vrState.writtenRot=centerPose.rotation;
    vrState.savedCamera=cam;
   }
   return;
  }
 } else {
  SetVrEyeCamerasEnabled(false);
  EaiVr::ClearDualEyeTextures();
 }

 // Fallback / Mono 6DoF / AER path
 int eyeToRender=vrState.currentEye;
 PoseMath::Vector3 eyeOffset{};
 EaiVr::UnityPose headPose=track.head;
 if(vrState.settings.renderMode==static_cast<int>(EaiVr::RenderMode::Mono6Dof)||
    vrState.settings.renderMode==static_cast<int>(EaiVr::RenderMode::TrueDualEye)||eyeToRender<0){
  eyeToRender=-1;
  eyeOffset={0,0,0};
  vrState.pairHeadValid=false;
 } else {
  eyeOffset=track.eyeOffsetLocal[eyeToRender];
  if(vrState.settings.renderMode==static_cast<int>(EaiVr::RenderMode::PairedAer)&&vrState.pairHeadValid){
   headPose=vrState.pairHead;
  }
 }

 const auto composed=EaiVr::ComposeCameraPose(
  anchorPos,anchorRot,followPitch,
  vrState.recenterOrigin,vrState.recenterYawDeg,
  headPose,eyeOffset,
  vrState.settings.worldScale,vrState.settings.ipdScale);

 if(!vrState.fovSaved||vrState.savedCamera!=cam){
  float f=60.f;
  if(Value(CameraGetFov,cam,f)){vrState.savedFov=f;vrState.fovSaved=true;vrState.savedCamera=cam;vrState.writtenFov=-1.f;}
 }
 if(WriteValue(SetPosition,tr,composed.position)&&WriteValue(SetWorldRotation,tr,composed.rotation)){
  vrState.wroteCamera=true;
  vrState.writtenPos=composed.position;
  vrState.writtenRot=composed.rotation;
  vrState.savedCamera=cam;
  if(std::abs(vrState.writtenFov-track.recommendedVerticalFov)>0.1f){
   WriteValue(CameraSetFov,cam,track.recommendedVerticalFov);
   vrState.writtenFov=track.recommendedVerticalFov;
  }
  EaiVr::SetRenderedEye(eyeToRender,vrState.pairSequence);
  if(!vrState.firstCameraLog){
   vrState.firstCameraLog=true;
   Log("[VR] 6DoF VR camera active (vfov="+std::to_string(int(track.recommendedVerticalFov))+")");
  }
 }
}

void PumpVrRuntime(float dt){
 if(!EaiVr::IsLaunchModeEnabled())return;
 if(!Call(Main)){
  if(vrState.active){vrState.active=false;RestoreVrCamera();}
  return;
 }
 const bool focused=GameFocused();
 const bool f7=(GetAsyncKeyState(VK_F7)&0x8000)!=0;
 if(focused&&!InteractionPanel::Editing()){
  if(f7&&!vrState.prevF7&&vrState.active)RecenterVrView();
 }
 vrState.prevF7=f7;

 const auto status=EaiVr::ReadStatus();
 if(status.streaming&&!vrState.active){
  InstallCameraOutput();
  EaiVr::UpdateSettings(vrState.settings);
  vrState.active=true;
  vrState.recenterPending=true;
  vrState.freeAnchorValid=false;
  vrState.pairHeadValid=false;
  vrState.dualEyeFailed=false;
  vrState.loco.Reset();
  vrState.nextEye=0;
  Log("VR camera tracking synced with active OpenXR stream (True Dual-Eye default + FreeView + GF2VR locomotion)");
 } else if(!status.streaming&&vrState.active){
  vrState.active=false;
  RestoreVrCamera();
  return;
 }
 if(!vrState.active)return;

 // Step GF2VR-style OpenXR controller locomotion & shortcuts.
 const auto ctrl=EaiVr::ReadControllerInput();
 const auto track=EaiVr::ReadTracking();
 if(ctrl.valid&&track.valid){
  if(ctrl.leftStickClick&&!vrState.loco.prevLeftStickClick)RecenterVrView();
  if(ctrl.leftGripPressed&&!vrState.loco.prevLeftGrip){
   vrState.settings.uiMode=vrState.settings.uiMode==0?1:0;
   EaiVr::UpdateSettings(vrState.settings);
  }
  vrState.loco.prevLeftStickClick=ctrl.leftStickClick;
  vrState.loco.prevLeftGrip=ctrl.leftGripPressed;
  if(vrState.settings.anchorMode!=static_cast<int>(EaiVr::AnchorMode::FirstPerson)){
   const auto baseRot=vrState.freeAnchorValid?vrState.freeAnchorRot:vrState.baseCamRot;
   EaiVr::StepLocomotion(
    vrState.loco,ctrl,baseRot,vrState.recenterYawDeg,track.head.rotation,
    vrState.settings.worldScale,vrState.settings.moveSpeed,
    vrState.settings.snapTurn,vrState.settings.snapTurnDeg,
    vrState.settings.worldGrip,dt);
  }
 }

 // Advance alternating eye ONCE per Unity frame (only used in Paired/Fast AER).
 if(vrState.settings.renderMode==static_cast<int>(EaiVr::RenderMode::Mono6Dof)||
    vrState.settings.renderMode==static_cast<int>(EaiVr::RenderMode::TrueDualEye)){
  vrState.currentEye=-1;
  vrState.pairHeadValid=false;
 } else {
  vrState.currentEye=vrState.nextEye;
  vrState.nextEye=1-vrState.nextEye;
  if(vrState.currentEye==0){
   ++vrState.pairSequence;
   if(track.valid){vrState.pairHead=track.head;vrState.pairHeadValid=true;}
  } else if(!vrState.pairHeadValid&&track.valid){
   vrState.pairHead=track.head;vrState.pairHeadValid=true;
  }
 }

 if(vrState.settings.uiMode==static_cast<int>(EaiVr::UiMode::HideGameUi)){
  if(!freeCamera.hideUi){
   freeCamera.hideUi=true;
   vrState.uiHiddenByVr=true;
  }
  PumpCameraUi();
 } else if(vrState.uiHiddenByVr){
  vrState.uiHiddenByVr=false;
  freeCamera.hideUi=false;
  RestoreCameraUi();
 }
 // Always trigger once-per-frame True Dual-Eye render cleanly at the end of TailLateTick.
 if(vrState.settings.renderMode==static_cast<int>(EaiVr::RenderMode::TrueDualEye)||!cameraPushReady){
  ApplyVrCameraView(true);
 }
}

Presets::Json VrJson(){
 const auto st=EaiVr::ReadStatus();
 return {
  {"launch_mode",st.launchModeEnabled},
  {"enabled",vrState.active&&st.streaming},
  {"session_running",st.sessionRunning},
  {"runtime_name",st.runtimeName},
  {"eye_width",st.eyeWidth},
  {"eye_height",st.eyeHeight},
  {"status",st.status},
  {"last_error",st.lastError},
  {"render_mode",vrState.settings.renderMode},
  {"anchor_mode",vrState.settings.anchorMode},
  {"ui_mode",vrState.settings.uiMode},
  {"square_res_mode",vrState.settings.squareResMode},
  {"render_scale",vrState.settings.renderScale},
  {"dual_eye_flip_y",vrState.settings.dualEyeFlipY},
  {"world_scale",vrState.settings.worldScale},
  {"ipd_scale",vrState.settings.ipdScale},
  {"move_speed",vrState.settings.moveSpeed},
  {"snap_turn",vrState.settings.snapTurn},
  {"world_grip",vrState.settings.worldGrip},
  {"follow_pitch",vrState.settings.followPitch},
  {"fp_eye_forward",vrState.settings.fpEyeForward},
  {"fp_eye_up",vrState.settings.fpEyeUp},
  {"sharpen",vrState.settings.sharpen},
 };
}
