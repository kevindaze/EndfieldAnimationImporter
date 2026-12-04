// All scene operations run under the gameplay-thread gate. Each generated pair owns its two visuals.
struct GroupPair {
 Pins pins;
 void* owner=nullptr;
 void* main=nullptr;
 void* partner=nullptr;
 Pose playback;
 MouthRuntime contact;
 AhegaoRuntime expression;
 InteractionAudio audio;
 AttachmentMarkerState marker;
 Presets::Entry entry;
 Grip::Settings smoothedGrip;
 std::string clip,mainClip;
 int slot=-1;
 bool calibration=false,corrected=false,removeRequested=false;
 PoseMath::Vector3 rootPosition{};
 PoseMath::Quaternion rootRotation{};
};
std::vector<std::unique_ptr<GroupPair>> groupPairs;
GroupPair* currentGroup=nullptr;
struct GroupScope {
 GroupPair& pair;
 explicit GroupScope(GroupPair& value):pair(value){
  Exchange();currentGroup=&pair;groupMainModel=pair.main;groupPartnerModel=pair.partner;
 }
 ~GroupScope(){currentGroup=nullptr;groupMainModel=nullptr;groupPartnerModel=nullptr;Exchange();}
 void Exchange(){
  using std::swap;
  swap(pose,pair.playback);swap(mouthContact,pair.contact);swap(ahegao,pair.expression);
  swap(interactionAudio,pair.audio);swap(attachmentMarker,pair.marker);
  swap(selectedIdentity,pair.entry.target);swap(activePreset,pair.slot);
  swap(selectedClip,pair.clip);swap(selectedControlledClip,pair.mainClip);
  swap(controlledPose,pair.entry.controlledPose);swap(controlledSupport,pair.entry.controlledSupport);
  swap(supportTarget,pair.entry.support);swap(boneTarget,pair.entry.bones);
  swap(gripTarget,pair.entry.grip);swap(gripCurrent,pair.smoothedGrip);swap(calibrationMode,pair.calibration);
 }
};
bool AimGroupRoot(PoseMath::Vector3 pivot,PoseMath::Vector3 tip,PoseMath::Vector3 aimed){
 auto& g=*currentGroup;
 if(!Value(Position,pose.root,g.rootPosition)||!Value(WorldRotation,pose.root,g.rootRotation))return false;
 auto delta=MouthContact::AimRotation(Handshake::Sub(tip,pivot),Handshake::Sub(aimed,pivot));
 auto position=Handshake::Add(pivot,PoseMath::Rotate(delta,Handshake::Sub(g.rootPosition,pivot)));
 if(!WriteValue(SetPosition,pose.root,position))return false;
 if(!WriteValue(SetWorldRotation,pose.root,PoseMath::Multiply(delta,g.rootRotation))){
  WriteValue(SetPosition,pose.root,g.rootPosition);return false;
 }
 g.corrected=true;return true;
}
void UndoGroupAim(GroupPair& g){
 if(g.corrected&&Living(pose.root)){
  WriteValue(SetPosition,pose.root,g.rootPosition);WriteValue(SetWorldRotation,pose.root,g.rootRotation);
 }
 g.corrected=false;
}
void DestroyGroupVisual(void* go){
 if(!Living(go))return;
 bool off=false;void* disable[]{&off};SpawnInvoke(spawnContracts.setActive,go,disable);
 void* args[]{go};SpawnInvoke(spawnContracts.destroy,nullptr,args);
}
void DestroyGroup(GroupPair& g){
 if(g.playback.pins){
  GroupScope scope(g);
  UndoGroupAim(g);ClearAhegao();StopPose("remove generated pair",true);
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
 if(groupPairs.empty())return;
 auto entity=Call(Main);auto model=entity?Call(Model,entity):nullptr;auto owner=model?Call(ModelGo,model):nullptr;
 for(size_t n=groupPairs.size();n>0;--n){
  auto& g=*groupPairs[n-1];
  bool remove=!groupEnabled||g.removeRequested||owner!=g.owner||!Living(g.main)||!Living(g.partner);
  if(!remove){
   GroupScope scope(g);
   UndoGroupAim(g);RemoveAhegaoLayer();RemoveMouthLayer();
   if(!RemoveBoneLayer(true))remove=true;
   else{
    ApplyPose(dt);
    if(pose.pins){
     ApplyBoneLayer();
     remove=!ApplySupport()||!ApplySupport(0)||(pose.support.mode!="none"&&!ApplyManagerMotion(0,1));
     if(!remove){PumpMouth(dt);PumpAhegao(dt);UpdateInteractionVoice(pose.mode==Mode::Custom,ahegao.weights.burstLeft>0.f);}
    }else remove=true;
   }
  }
  if(remove){DestroyGroup(g);groupPairs.erase(groupPairs.begin()+n-1);pairedUiPending=true;}
 }
 groupCount=groupPairs.size();if(!groupCount)restored.notify_all();
}
void AbandonGroupPairs(){
 // No gameplay tick on shutdown. Unity owns the visuals until scene unload.
 for(auto& g:groupPairs){g->audio.Clear();if(g->playback.lease)leases->release(g->playback.root,id,g->playback.lease);if(g->playback.reverse.lease)leases->release(g->playback.reverse.root,id,g->playback.reverse.lease);}
 groupPairs.clear();groupCount=0;
}
