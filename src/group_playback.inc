// All scene operations run under the gameplay-thread gate. Each generated pair owns its two visuals.
struct GroupPair {
 Pins pins;
 void* owner=nullptr;
 void* main=nullptr;
 void* partner=nullptr;
 Pose playback;
 MouthRuntime contact;
 AhegaoRuntime expression;
 BreastRuntime breastState;
 InteractionAudio audio;
 AttachmentMarkerState marker;
 Presets::Entry entry;
 Grip::Settings smoothedGrip;
 std::string clip,mainClip;
 int slot=-1;
 bool calibration=false,removeRequested=false,prevClimaxBurst=false;
 EjaculationLiquid::Simulation liquidSim;
 PoseMath::Vector3 liquidOriginA{},liquidOriginB{},liquidDir{0.f,0.25f,1.f};
 float liquidFloorY=0.f;
 bool liquidHasOrigin=false;
};
std::vector<std::unique_ptr<GroupPair>> groupPairs;
std::set<uint64_t> groupPassthroughSlots;
struct GroupScope {
 GroupPair& pair;
 explicit GroupScope(GroupPair& value):pair(value){
  Exchange();groupMainModel=pair.main;groupPartnerModel=pair.partner;
 }
 ~GroupScope(){groupMainModel=nullptr;groupPartnerModel=nullptr;Exchange();}
 void Exchange(){
  using std::swap;
  swap(pose,pair.playback);swap(mouthContact,pair.contact);swap(ahegao,pair.expression);
  swap(breast,pair.breastState);swap(interactionAudio,pair.audio);swap(attachmentMarker,pair.marker);
  swap(selectedIdentity,pair.entry.target);swap(activePreset,pair.slot);
  swap(selectedClip,pair.clip);swap(selectedControlledClip,pair.mainClip);
  swap(controlledPose,pair.entry.controlledPose);swap(controlledSupport,pair.entry.controlledSupport);
  swap(supportTarget,pair.entry.support);swap(boneTarget,pair.entry.bones);
  swap(gripTarget,pair.entry.grip);swap(gripCurrent,pair.smoothedGrip);swap(calibrationMode,pair.calibration);
 }
};
// The generated visual is independent of the player. Keep its appearance LOD,
// Animator, and SkinnedMeshRenderer bounds active when the camera or player moves far or at oblique angles.
void KeepGroupAppearance(void* visual,Pins& pins){
 if(!runtime||!runtime->resolve_class||!runtime->resolve_method)return;
 // Imported clips write bones directly. Lock the clone permanently to LOD0 by
 // disabling LOD1-3 renderers and the LODGroup itself, preventing Endfield's
 // LOD switching from hiding LOD0-only EFMI appearances at distance.
 if(skinnedRenderer.type_object){
  BE_ResolvedMethodV1 update{},setBounds{},setEnabled{};
  BE_MethodDescriptorV1 descriptor{core,"UnityEngine","SkinnedMeshRenderer","set_updateWhenOffscreen","System.Boolean","System.Void",1};
  BE_MethodDescriptorV1 boundsSpec{core,"UnityEngine","SkinnedMeshRenderer","set_localBounds","UnityEngine.Bounds","System.Void",1};
  BE_MethodDescriptorV1 rendererBoundsSpec{core,"UnityEngine","Renderer","set_localBounds","UnityEngine.Bounds","System.Void",1};
  BE_MethodDescriptorV1 enabledSpec{core,"UnityEngine","Renderer","set_enabled","System.Boolean","System.Void",1};
  const bool hasUpdate=runtime->resolve_method(runtime->context,&descriptor,&update)==BE_Result_Ok&&update.method_info;
  const bool hasBounds=(runtime->resolve_method(runtime->context,&boundsSpec,&setBounds)==BE_Result_Ok&&setBounds.method_info)||
                       (runtime->resolve_method(runtime->context,&rendererBoundsSpec,&setBounds)==BE_Result_Ok&&setBounds.method_info);
  const bool hasEnabled=runtime->resolve_method(runtime->context,&enabledSpec,&setEnabled)==BE_Result_Ok&&setEnabled.method_info;
  if(hasUpdate||hasBounds||hasEnabled){
   bool enabled=true,disabled=false;void* query[]{skinnedRenderer.type_object,&enabled};
   auto meshes=pins.Keep(Call(Components,visual,query));
   int dimension=0,count=0,updated=0,bounded=0,lod0Kept=0,lodHidden=0;void* dim[]{&dimension};
   void* onArg[]{&enabled};void* offArg[]{&disabled};
   struct UnityBounds{float cx,cy,cz,ex,ey,ez;} largeBounds{0.f,1.f,0.f,50.f,50.f,50.f};
   void* boundsArg[]{&largeBounds};
   if(meshes&&Value(Length,meshes,count,dim)&&count>=0&&count<=512){
    for(int i=0;i<count;++i){
     void* index[]{&i};auto mesh=Call(Item,meshes,index);
     if(!mesh)continue;
     if(hasEnabled){
      auto nm=ObjectName(mesh);
      for(char& ch:nm)if(ch>='A'&&ch<='Z')ch=static_cast<char>(ch-'A'+'a');
      if(nm.find("lod1")!=std::string::npos||nm.find("lod2")!=std::string::npos||nm.find("lod3")!=std::string::npos){
       bool ok=false;SpawnInvoke(setEnabled,mesh,offArg,&ok);if(ok)++lodHidden;
       continue;
      }
      if(nm.find("lod0")!=std::string::npos){
       bool ok=false;SpawnInvoke(setEnabled,mesh,onArg,&ok);if(ok)++lod0Kept;
      }
     }
     if(hasUpdate){bool ok=false;SpawnInvoke(update,mesh,onArg,&ok);if(ok)++updated;}
     if(hasBounds){bool ok=false;SpawnInvoke(setBounds,mesh,boundsArg,&ok);if(ok)++bounded;}
    }
   }
   Log("Group main skinned renderers: offscreen="+std::to_string(updated)+" bounds="+std::to_string(bounded)+
       " lod0_kept="+std::to_string(lod0Kept)+" lod123_disabled="+std::to_string(lodHidden));
  }
 }
 if(animator.type_object){
  BE_ResolvedMethodV1 setCulling{};
  BE_MethodDescriptorV1 cullSpec{"UnityEngine.AnimationModule.dll","UnityEngine","Animator","set_cullingMode","UnityEngine.AnimatorCullingMode","System.Void",1};
  if(runtime->resolve_method(runtime->context,&cullSpec,&setCulling)==BE_Result_Ok&&setCulling.method_info){
   bool inactive=true;void* query[]{animator.type_object,&inactive};
   auto animators=pins.Keep(Call(Components,visual,query));
   int dimension=0,count=0,applied=0,alwaysAnimate=0;void* dim[]{&dimension};void* modeArg[]{&alwaysAnimate};
   if(animators&&Value(Length,animators,count,dim)&&count>=0&&count<=128){
    for(int i=0;i<count;++i){
     void* index[]{&i};auto anim=Call(Item,animators,index);bool ok=false;
     if(anim){SpawnInvoke(setCulling,anim,modeArg,&ok);if(ok)++applied;}
    }
   }
   Log("Group main animators AlwaysAnimate: "+std::to_string(applied));
  }
 }
 BE_ResolvedClassV1 lod{};
 BE_ResolvedMethodV1 force{},lodSetEnabled{};
 BE_MethodDescriptorV1 spec{core,"UnityEngine","LODGroup","ForceLOD","System.Int32","System.Void",1};
 BE_MethodDescriptorV1 lodEnSpec{core,"UnityEngine","LODGroup","set_enabled","System.Boolean","System.Void",1};
 if(runtime->resolve_class(runtime->context,core,"UnityEngine","LODGroup",&lod)!=BE_Result_Ok||!lod.type_object||
    runtime->resolve_method(runtime->context,&spec,&force)!=BE_Result_Ok||!force.method_info){Log("Group LOD override unavailable");return;}
 const bool hasLodEnable=runtime->resolve_method(runtime->context,&lodEnSpec,&lodSetEnabled)==BE_Result_Ok&&lodSetEnabled.method_info;
 bool inactive=true;void* args[]{lod.type_object,&inactive};
 auto groups=pins.Keep(Call(Components,visual,args));int dimension=0,count=0;void* dim[]{&dimension};
 if(!groups||!Value(Length,groups,count,dim)||count<0||count>512)return;
 int level=0;void* which[]{&level};bool off=false;void* offArg[]{&off};int applied=0,disabledGroups=0;
 for(int index=0;index<count;++index){
  void* at[]{&index};auto group=Call(Item,groups,at);bool ok=false;
  if(group){
   SpawnInvoke(force,group,which,&ok);if(ok)++applied;
   if(hasLodEnable){bool dok=false;SpawnInvoke(lodSetEnabled,group,offArg,&dok);if(dok)++disabledGroups;}
  }
 }
 Log("Group main appearance LODs pinned: "+std::to_string(applied)+" disabled="+std::to_string(disabledGroups));
}
void DestroyGroupVisual(void* go){
 if(!Living(go))return;
 bool off=false;void* disable[]{&off};SpawnInvoke(spawnContracts.setActive,go,disable);
 void* args[]{go};SpawnInvoke(spawnContracts.destroy,nullptr,args);
}
void ReplayGroupBreasts(void* animatorInstance,bool checkAnimator){
 for(auto& g:groupPairs){
  auto& b=g->breastState;
  if(!b.enabled||b.reset||!b.cached||!b.root)continue;
  if(checkAnimator){
   if(!BreastAnimatorMatchesRoot(animatorInstance,b.root))continue;
   ++breastHooks.matched;
  }
  ReplayBreastTargetFor(b,BreastContextFor(g->playback,b));
 }
}
void DestroyGroup(GroupPair& g){
 if(g.playback.pins){
  GroupScope scope(g);
  ClearBreast();ClearAhegao();StopPose("remove generated pair",true);
 }
 g.audio.Clear();DestroyGroupVisual(g.partner);DestroyGroupVisual(g.main);
}
void RemoveLastGroup(){
 for(auto it=groupPairs.rbegin();it!=groupPairs.rend();++it){
  if(!(*it)->removeRequested){(*it)->removeRequested=true;break;}
 }
}
void SetGroupEnabled(bool enabled){
 if(enabled==groupEnabled)return;
 groupEnabled=enabled;
 if(enabled&&pose.pins)restoreRequested=true;
 if(!enabled)for(auto& g:groupPairs)g->removeRequested=true;
 pairedUiPending=true;
}
void SpawnGroupPair(int index){
 Presets::Entry entry;
 if(!ResolvePreset(index,entry))return;
 if(!Presets::Administrator(entry.controlled)||!SpawnableCharacter(entry.target)||!ResolveSpawnContracts()){
  panelStatus="角色生成接口或所選角色不可用";return;
 }
 // Use the selected partner even when this pair has no saved variant for that character.
 const auto& chosen=workflow.draft.target;
 if(SpawnableCharacter(chosen)&&chosen!=entry.target)entry.target=chosen;
 auto g=std::make_unique<GroupPair>();
 auto entity=g->pins.Keep(Call(Main));auto model=entity?g->pins.Keep(Call(Model,entity)):nullptr;
 g->owner=model?g->pins.Keep(Call(ModelGo,model)):nullptr;
 auto transform=Living(g->owner)?g->pins.Keep(Call(GoTransform,g->owner)):nullptr;
 PoseMath::Vector3 position{};PoseMath::Quaternion rotation{};
 if(!transform||!Value(Position,transform,position)||!Value(WorldRotation,transform,rotation)){panelStatus="請先進入可操作的遊戲場景";return;}
 if(Presets::Identity(ObjectName(g->owner))!=entry.controlled){panelStatus="主控角色與配對動畫不符";return;}
 auto ready=g->pins.Keep(SpawnInvoke(spawnContracts.ready));auto flag=ready?runtime->object_unbox(runtime->context,ready):nullptr;
 if(!flag||!*static_cast<bool*>(flag)){panelStatus="遊戲角色資源尚未就緒";return;}
 g->main=CreateVisualPrefab(g->pins,entry.controlled,panelStatus);
 if(!g->main)return;
 g->partner=CreateVisualPrefab(g->pins,entry.target,panelStatus);
 bool ok=false;
 if(g->partner){
  auto place=[&](void* object,PoseMath::Vector3 pos,PoseMath::Quaternion rot){
   auto t=g->pins.Keep(Call(GoTransform,object));bool on=true,success=false;void* args[]{&on};
   SpawnInvoke(spawnContracts.setActive,object,args,&success);
   return success&&t&&WriteValue(SetPosition,t,pos)&&WriteValue(SetWorldRotation,t,rot);
  };
  ok=place(g->main,position,rotation)&&place(g->partner,Handshake::Add(position,PoseMath::Rotate(rotation,{0,0,1.2f})),PoseMath::Multiply(rotation,PoseMath::YawPitch(180,0)));
  if(!ok)panelStatus="生成角色定位失敗";
 }
 if(ok){
  KeepGroupAppearance(g->main,g->pins);
  g->entry=entry;g->smoothedGrip=entry.grip;g->slot=index;
  if(entry.controlledPose=="imported"&&entry.controlledAnimation.starts_with("clip:"))g->mainClip=entry.controlledAnimation.substr(5);
  if(entry.animation.starts_with("clip:"))g->clip=entry.animation.substr(5);else g->clip=g->mainClip;
  g->expression.settings=ahegao.settings;g->expression.studio=ahegao.studio;g->expression.enabled=ahegao.enabled;
  GroupScope scope(*g);
  ApplyAttachmentEntry(entry);
  ok=BeginPose(selectedClip.empty()?PresetMode(entry.animation):Mode::Custom);
 }
 if(!ok){auto reason=panelStatus;DestroyGroup(*g);panelStatus=reason;return;}
 groupPairs.push_back(std::move(g));groupCount=groupPairs.size();panelStatus="已生成群P動畫";pairedUiPending=true;
}
void PumpGroupPairs(float dt){
 auto resolveSubmit=[&]() -> MouthRuntime::SubmitInstance {
  if(!mouthContact.submitInstance)ConnectMouthRenderer();
  return mouthContact.submitInstance;
 };
 const auto clearPassthrough=[&]{
  if(!groupPassthroughSlots.empty()){
   if(auto submitFn=resolveSubmit()){
    for(uint64_t key:groupPassthroughSlots)submitFn(nullptr,key,0.f,0.f,0.f,nullptr,0);
   }
  }
  groupPassthroughSlots.clear();
 };
 liquidState.extraSims.clear();
 if(groupPairs.empty()){clearPassthrough();return;}
 auto entity=Call(Main);auto model=entity?Call(Model,entity):nullptr;auto owner=model?Call(ModelGo,model):nullptr;
 for(size_t n=groupPairs.size();n>0;--n){
  auto& g=*groupPairs[n-1];
  bool remove=!groupEnabled||g.removeRequested||owner!=g.owner||!Living(g.main)||!Living(g.partner);
  if(!remove){
   g.breastState.enabled=breast.enabled;
   g.breastState.automatic=true;
   g.breastState.automaticMain=false;
   if(breast.reset)g.breastState.reset=true;
   GroupScope scope(g);
   RemoveBreastLayer();RemoveAhegaoLayer();RemoveMouthLayer();
   if(!RemoveBoneLayer(true))remove=true;
   else{
    ApplyPose(dt);
    if(pose.pins){
     ApplyBoneLayer();
     remove=!ApplySupport()||!ApplySupport(0)||(pose.support.mode!="none"&&!ApplyManagerMotion(0,1));
     if(!remove){
      PumpMouth(dt);PumpAhegao(dt);PumpBreast(dt);
      const bool grpBurst=(pose.mode==Mode::Custom)&&(ahegao.weights.burstLeft>0.f);
      UpdateInteractionVoice(pose.mode==Mode::Custom,grpBurst);
      const bool triggerLiquid=g.prevClimaxBurst&&!grpBurst&&soundSettings.climaxLiquidLink;
      StepExtraLiquidSim(g.liquidSim,g.liquidOriginA,g.liquidOriginB,g.liquidDir,g.liquidFloorY,g.liquidHasOrigin,triggerLiquid,"group_climax_end",dt);
      g.prevClimaxBurst=grpBurst;
     }
    }else remove=true;
   }
  }
  if(remove){DestroyGroup(g);groupPairs.erase(groupPairs.begin()+n-1);pairedUiPending=true;}
 }
 const std::filesystem::path* activeFollowFile=nullptr;
 MouthRuntime::SubmitInstance submitFn=nullptr;
 for(const auto& g:groupPairs){
  if(g->contact.submitted&&!g->contact.bufferFile.empty()){
   activeFollowFile=&g->contact.bufferFile;
   submitFn=g->contact.submitInstance;
   break;
  }
 }
 if(!submitFn&&activeFollowFile)submitFn=resolveSubmit();
 if(activeFollowFile&&submitFn){
  std::set<uint64_t> desired;
  const unsigned char markerByte=1;
  auto markPassthrough=[&](void* transform){
   if(!Living(transform))return;
   PoseMath::Vector3 pos{};
   if(!Value(Position,transform,pos)||!PoseMath::Finite(pos))return;
   const uint64_t key=static_cast<uint64_t>(reinterpret_cast<uintptr_t>(transform))|1ULL;
   if(submitFn(activeFollowFile->c_str(),key,pos.x,pos.y,pos.z,&markerByte,0))desired.insert(key);
  };
  if(!pose.pins&&Living(owner)){
   Pins ownerPins;
   auto ownerTransform=ownerPins.Keep(Call(GoTransform,owner));
   if(ownerTransform)markPassthrough(ownerTransform);
  }
  for(const auto& g:groupPairs){
   if(!g->contact.submitted&&g->playback.root)markPassthrough(g->playback.root);
  }
  for(uint64_t oldKey:groupPassthroughSlots){
   if(!desired.contains(oldKey))submitFn(nullptr,oldKey,0.f,0.f,0.f,nullptr,0);
  }
  groupPassthroughSlots=std::move(desired);
 }else{
  clearPassthrough();
 }
 groupCount=groupPairs.size();if(!groupCount)restored.notify_all();
}
void AbandonGroupPairs(){
 // No gameplay tick on shutdown. Unity owns the visuals until scene unload.
 groupPassthroughSlots.clear();
 for(auto& g:groupPairs){g->audio.Clear();if(g->breastState.owned&&g->breastState.root&&leases)leases->release(g->breastState.root,id,g->breastState.lease);if(g->playback.lease)leases->release(g->playback.root,id,g->playback.lease);if(g->playback.reverse.lease)leases->release(g->playback.reverse.root,id,g->playback.reverse.lease);}
 groupPairs.clear();groupCount=0;
}
