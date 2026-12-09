struct VrHandTouchState {
 bool active=false;
 bool valid[2]{};
 PoseMath::Vector3 pos[2]{};
 PoseMath::Vector3 vel[2]{};
} vrHandTouch;

struct BreastShift {
 PoseMath::Vector3 base{},written{},delta{};
 bool active=false;
 void Restore(void* bone){
  PoseMath::Vector3 current{};
  if(active&&Living(bone)&&Value(LocalPosition,bone,current)&&PoseMath::SamePosition(current,written))
   WriteValue(SetLocalPosition,bone,base);
  active=false;
 }
 bool ApplyVec(void* bone,PoseMath::Vector3 worldDelta){
  if(BreastPhysics::Length(worldDelta)<=.00001f)return true;
  PoseMath::Vector3 world{};
  if(!Value(LocalPosition,bone,base)||!Value(Position,bone,world))return false;
  world={world.x+worldDelta.x,world.y+worldDelta.y,world.z+worldDelta.z};
  if(!WriteValue(SetPosition,bone,world))return false;
  if(!Value(LocalPosition,bone,written)){WriteValue(SetLocalPosition,bone,base);return false;}
  delta=Handshake::Sub(written,base);
  active=true;
  return true;
 }
 bool Apply(void* bone,float drop){
  return ApplyVec(bone,{0.f,-drop,0.f});
 }
 bool Replay(void* bone){
  if(!active)return true;
  PoseMath::Vector3 current{};
  if(!Value(LocalPosition,bone,current))return false;
  if(PoseMath::SamePosition(current,written))return true;
  base=current;written=Handshake::Add(base,delta);
  return WriteValue(SetLocalPosition,bone,written);
 }
};
struct BreastRuntime {
 bool enabled=false,automatic=true,automaticMain=false,reset=true;std::string manual,status="胸部物理未啟用",identity;
 std::unique_ptr<Pins> pins;void* root=nullptr;void* chest=nullptr;void* right=nullptr;void* left=nullptr;void* entity=nullptr;void* model=nullptr;void* head=nullptr;void* shoulderL=nullptr;void* shoulderR=nullptr;PoseMath::Vector3 lever{0,-.04f,.1f};PoseMath::Quaternion chestReference{};bool chestReferenceReady=false,leverReady=false;
 uint64_t lease=0;bool owned=false,wrote=false;PoseMath::Quaternion baseR{},baseL{},writtenR{},writtenL{};
 BreastShift shiftR,shiftL;float actualDropCm=0;
 BreastPhysics::DirectionalResponse spring;BreastPhysics::TouchSpring touchR,touchL;float time=0;unsigned loops=0;bool wasPose=false;ULONGLONG scanned=0;
 bool cached=false;ULONGLONG cachedAt=0,loggedAt=0;unsigned long long replays=0;float outputDegrees=0;
} breast;
const Presets::Json& BreastDefaults(){static auto value=Presets::Json::parse(breastDefaultData);return value;}
const Presets::Json& BreastFallbackProfile(){
 static auto value=Presets::Json{{"enabled",true},{"fallback",true},{"frequency",1.8f},{"damping",0.52f},{"limit",30.f},{"gain",0.1667f},{"animation_up",12.f},{"animation_down",15.f}};
 return value;
}
const Presets::Json& BreastProfileFor(const std::string& target){
 const auto& data=BreastDefaults();
 return data.contains(target)?data.at(target):BreastFallbackProfile();
}
void RemoveBreastLayerFor(BreastRuntime& b){b.shiftR.Restore(b.right);b.shiftL.Restore(b.left);if(!b.wrote)return;PoseMath::Quaternion q{};if(Living(b.right)&&Rotation(b.right,q)&&PoseMath::SameRotation(q,b.writtenR))WriteRotation(b.right,b.baseR);if(Living(b.left)&&Rotation(b.left,q)&&PoseMath::SameRotation(q,b.writtenL))WriteRotation(b.left,b.baseL);b.wrote=false;}
void RemoveBreastLayer(){RemoveBreastLayerFor(breast);}
void ClearBreast(){const bool hadRoot=breast.root!=nullptr;RemoveBreastLayer();breast.cached=false;breast.chestReferenceReady=breast.leverReady=false;breast.outputDegrees=0;breast.actualDropCm=0;if(breast.owned&&breast.root&&leases)leases->release(breast.root,id,breast.lease);breast.pins.reset();breast.root=breast.chest=breast.right=breast.left=breast.entity=breast.model=breast.head=breast.shoulderL=breast.shoulderR=nullptr;breast.owned=false;breast.lease=0;breast.spring.Reset();breast.touchR.Reset();breast.touchL.Reset();breast.identity.clear();breast.wasPose=false;if(hadRoot)breast.scanned=0;}
void* BreastFind(void* node,const std::string& name,Pins& pins,int& budget,int depth=0){if(name.empty()||!node||depth>48||--budget<0)return nullptr;if(ObjectName(node)==name)return node;int count=0;if(!Value(ChildCount,node,count)||count<0||count>2048)return nullptr;for(int i=0;i<count&&budget>0;++i){void* args[]{&i};auto child=pins.Keep(Call(Child,node,args));if(auto found=BreastFind(child,name,pins,budget,depth+1))return found;}return nullptr;}
bool BindBreast(const std::string& target,bool checkMain=false,bool* outFoundInScene=nullptr){
 if(outFoundInScene)*outFoundInScene=false;
 ClearBreast();if(target.empty()){breast.status="請選擇套用角色";return false;}
 auto pins=std::make_unique<Pins>();int matches=0;void* root=nullptr;void* entity=nullptr;void* model=nullptr;
 auto consider=[&](void* member){if(!member)return;auto m=pins->Keep(Call(Model,member));auto go=m?pins->Keep(Call(ModelGo,m)):nullptr;if(!Living(go)||Presets::Identity(ObjectName(go))!=target)return;root=pins->Keep(Call(GoTransform,go));entity=member;model=go;++matches;};
 if(groupPartnerModel){
  if(Living(groupPartnerModel)&&Presets::Identity(ObjectName(groupPartnerModel))==target){
   root=pins->Keep(Call(GoTransform,groupPartnerModel));entity=nullptr;model=groupPartnerModel;matches=1;
  }
 }else if(checkMain)consider(pins->Keep(Call(Main)));
 else EachPartner(*pins,[&](void* member,void* go,int){if(Presets::Identity(ObjectName(go))!=target)return;root=pins->Keep(Call(GoTransform,go));entity=member;model=go;++matches;});

 if(matches!=1||!Living(root)){breast.status="找不到唯一的指定角色";return false;}
 if(outFoundInScene)*outFoundInScene=true;
 const auto& p=BreastProfileFor(target);
 if(!p.value("enabled",true)){breast.status="原模組未啟用此角色的預設";return false;}
 auto find=[&](const std::string& name){int budget=4096;return BreastFind(root,name,*pins,budget);};
 void* right=find(p.value("right",std::string{})),*left=find(p.value("left",std::string{}));
 if((!right||!left)&&p.value("fallback",true)){
  const char* pairs[][2]={
   {"breast_R_01_jnt","breast_L_01_jnt"},
   {"R_breast_01_jnt","L_breast_01_jnt"},
   {"xiong_R_0_skin_jnt","xiong_L_0_skin_jnt"},
   {"breast_base_R_a_01_jnt","breast_base_L_a_01_jnt"},
   {"breast_R_base_a_01_jnt","breast_L_base_a_01_jnt"},
   {"breast_base_R_a_01_jnt_ctrl","breast_base_L_a_01_jnt_ctrl"},
   {"breast_R_01","breast_L_01"},
   {"R_breast_01","L_breast_01"},
   {"xiong_R_0_skin","xiong_L_0_skin"}
  };
  for(auto& pair:pairs){right=find(pair[0]);left=find(pair[1]);if(right&&left)break;}
 }
 auto chest=right?pins->Keep(Call(Parent,right)):nullptr;
 if(!right||!left||!Living(chest)){
  breast.status=BreastDefaults().contains(target)?"角色缺少胸部骨架，無法套用物理":"此角色沒有胸部骨架";
  return false;
 }
 breast.head=find("Bip001_Head");breast.shoulderL=find("Bip001_L_Clavicle");breast.shoulderR=find("Bip001_R_Clavicle");if(!breast.shoulderL||!breast.shoulderR){breast.shoulderL=find("Bip001_L_UpperArm");breast.shoulderR=find("Bip001_R_UpperArm");}if(!breast.head||!breast.shoulderL||!breast.shoulderR){breast.status="缺少胸腔方向骨架，無法套用物理";breast.head=breast.shoulderL=breast.shoulderR=nullptr;return false;}
 breast.root=root;breast.entity=entity;breast.model=model;breast.right=right;breast.left=left;breast.chest=chest;breast.identity=target;breast.pins=std::move(pins);Log("Breast bones bound: "+target+" right="+ObjectName(right)+" left="+ObjectName(left)+" driver="+ObjectName(chest));return true;
}
struct BreastPoseContext {bool borrowed=false,animated=false,paused=false,stopped=false;bool main=false;uint64_t lease=0;float time=0;unsigned loops=0;};
BreastPoseContext BreastContextFor(const Pose& p,const BreastRuntime& b){BreastPoseContext c;if(!p.pins)return c;c.main=p.root==b.root;c.borrowed=c.main||p.reverse.root==b.root;if(!c.borrowed)return c;c.lease=c.main?p.lease:p.reverse.lease;c.stopped=c.main?p.mainStopped:p.partnerStopped;bool controlled=c.main&&bool(p.controlledClip);c.animated=p.mode==Mode::Custom&&!c.stopped&&(controlled||p.clip&&(c.main?p.clip->targetActor==0:p.clip->targetActor==1));c.paused=c.animated&&(controlled?p.mainPaused:p.clipPaused);c.time=controlled?p.mainTime:p.clipTime;c.loops=c.main?0:p.loopCount;return c;}
BreastPoseContext BreastContext(){return BreastContextFor(pose,breast);}
std::string BreastActivePartner(){
 if(pose.pins&&Living(pose.targetModel)){
  auto activeId=Presets::Identity(ObjectName(pose.targetModel));
  if(!activeId.empty())return activeId;
 }
 if(!workflow.draft.target.empty())return workflow.draft.target;
 if(!selectedIdentity.empty())return selectedIdentity;
 if(spawnedCharacter.object&&Living(spawnedCharacter.object)&&!spawnedCharacter.identity.empty())return spawnedCharacter.identity;
 return {};
}
std::string BreastTarget(bool* outCheckMain=nullptr){
 if(outCheckMain)*outCheckMain=false;
 if(breast.automaticMain){
  Pins pins;auto main=pins.Keep(Call(Main));auto model=main?pins.Keep(Call(Model,main)):nullptr;auto go=model?pins.Keep(Call(ModelGo,model)):nullptr;
  auto mainId=Living(go)?Presets::Identity(ObjectName(go)):std::string{};
  // When controlling Male Endministrator during an active partner interaction, fall back to the female partner.
  if(mainId=="chr_0002_endminm"&&pose.pins&&Living(pose.targetModel)){
   auto partnerId=BreastActivePartner();
   if(!partnerId.empty())return partnerId;
  }
  if(outCheckMain)*outCheckMain=true;
  return mainId;
 }
 if(breast.automatic||breast.manual.empty())return BreastActivePartner();
 return breast.manual;
}
#include "breast_physics_hooks.inc"
std::string BreastDiagnostics(){return "動畫回呼："+std::to_string(breastHooks.calls[0])+" / "+std::to_string(breastHooks.calls[1])+" / "+std::to_string(breastHooks.calls[2])+" · 配角回呼："+std::to_string(breastHooks.matched)+" · 重播："+std::to_string(breast.replays)+" · 角度："+std::to_string(breast.outputDegrees)+" · ΔY (cm): "+std::to_string(-breast.actualDropCm);}
Presets::Json BreastJson(){auto characters=Presets::Json::array();for(auto& [key,p]:BreastDefaults().items())if(p.value("enabled",true))characters.push_back({{"id",key},{"name",p.value("name",key)}});return {{"enabled",breast.enabled},{"automatic",breast.automatic},{"automatic_main",breast.automaticMain},{"manual",breast.manual},{"status",breast.status},{"diagnostic",BreastDiagnostics()},{"output_degrees",breast.outputDegrees},{"hooks_ready",breastHooks.ready},{"replays",breast.replays},{"characters",characters}};}
void PumpBreast(float dt){
 const bool vrTouchActive=vrHandTouch.active&&(vrHandTouch.valid[0]||vrHandTouch.valid[1]);
 if(!breast.enabled&&!vrTouchActive){ClearBreast();breast.status="胸部物理未啟用";return;}
 if(!breastHooks.ready){ClearBreast();breast.status=breastHooks.error.empty()?"胸部物理動畫入口尚未就緒":breastHooks.error;return;}
 bool checkMain=false;
 auto target=groupPartnerModel?(Living(groupPartnerModel)?Presets::Identity(ObjectName(groupPartnerModel)):std::string{}):BreastTarget(&checkMain);
 const auto partnerFallback=(!groupPartnerModel&&!checkMain&&!breast.automatic&&!breast.manual.empty())?BreastActivePartner():std::string{};
 if(breast.reset){ClearBreast();breast.scanned=0;breast.reset=false;}
 if(target.empty()){ClearBreast();breast.status="請選擇套用角色";return;}
 if(breast.root){
  bool found=false;
  if(groupPartnerModel){
   found=Living(groupPartnerModel)&&breast.model==groupPartnerModel;
  }else if(breast.entity==nullptr){
   found=!checkMain&&breast.model==GeneratedPartner(breast.identity);
  }else if(checkMain){
   auto main=Call(Main);auto model=main==breast.entity?Call(Model,main):nullptr;
   found=model&&Call(ModelGo,model)==breast.model;
  }else{
   Pins pins;
   EachPartner(pins,[&](void* member,void* go,int){if(member==breast.entity&&go==breast.model)found=true;});
  }
  const bool isFallback=!checkMain&&!partnerFallback.empty()&&breast.identity==partnerFallback&&breast.identity!=target;
  const bool matchesWanted=(breast.identity==target)||isFallback;
  if(!found||!Living(breast.root)||!matchesWanted)ClearBreast();
  else if(isFallback){
   // Re-check every 1s in case the manually chosen character enters the scene later.
   if(GetTickCount64()-breast.scanned>=1000){
    breast.scanned=GetTickCount64();
    Pins probe;int primaryMatches=0;
    EachPartner(probe,[&](void*,void* go,int){if(Presets::Identity(ObjectName(go))==target)++primaryMatches;});
    if(primaryMatches==1&&BreastProfileFor(target).value("enabled",true))ClearBreast();
   }
  }
 }

 if(!breast.root){
  if(GetTickCount64()-breast.scanned<500)return;
  breast.scanned=GetTickCount64();
  bool foundInScene=false;
  if(!BindBreast(target,checkMain,&foundInScene)){
   if(!foundInScene&&!partnerFallback.empty()&&partnerFallback!=target&&BindBreast(partnerFallback,false)){
    target=partnerFallback;
   }else{
    return;
   }
  }
 }
 const std::string activeTarget=breast.identity.empty()?target:breast.identity;
 auto context=BreastContext();
 if(breast.owned&&context.borrowed){ClearBreast();return;}
 if(!context.borrowed&&!breast.owned){breast.lease=leases->acquire(breast.root,id);breast.owned=breast.lease!=0;}
 if(!(context.borrowed?leases->owns(breast.root,id,context.lease):breast.owned&&leases->owns(breast.root,id,breast.lease))){breast.status="角色骨架控制權暫不可用";return;}
 bool discontinuity=context.animated!=breast.wasPose||(context.animated&&(context.loops!=breast.loops||context.time<breast.time||std::abs(context.time-breast.time)>std::max(.12f,dt*2)));breast.wasPose=context.animated;breast.time=context.time;breast.loops=context.loops;if(discontinuity)breast.spring.Reset();
 PoseMath::Vector3 p{},head{},left{},right{},positionR{},positionL{};PoseMath::Quaternion frame{},chestWorld{},worldR{},worldL{};
 if(!Value(Position,breast.chest,p)||!Value(WorldRotation,breast.chest,chestWorld)||!PoseMath::Normalize(chestWorld)||!Rotation(breast.right,breast.baseR)||!Rotation(breast.left,breast.baseL)||!Value(WorldRotation,breast.right,worldR)||!Value(WorldRotation,breast.left,worldL)){ClearBreast();breast.status="胸腔方向或骨架讀取失敗";return;}
 if(!breast.chestReferenceReady){if(!Value(Position,breast.head,head)||!Value(Position,breast.shoulderL,left)||!Value(Position,breast.shoulderR,right)||!BreastPhysics::ChestFrame(p,head,left,right,frame)){ClearBreast();breast.status="胸腔方向或骨架讀取失敗";return;}breast.chestReference=PoseMath::Multiply(PoseMath::Inverse(chestWorld),frame);breast.chestReferenceReady=true;}
 frame=PoseMath::Multiply(chestWorld,breast.chestReference);

 if(!breast.leverReady&&Value(Position,breast.right,positionR)&&Value(Position,breast.left,positionL)){auto arm=PoseMath::Rotate(PoseMath::Inverse(frame),{(positionR.x+positionL.x)*.5f-p.x,(positionR.y+positionL.y)*.5f-p.y,(positionR.z+positionL.z)*.5f-p.z});breast.lever={0,std::clamp(arm.y,-.15f,.15f),std::clamp(arm.z,.04f,.2f)};if(std::abs(breast.lever.y)<.01f)breast.lever.y=-.04f;breast.leverReady=true;}
 const auto& profile=BreastProfileFor(activeTarget);float limit=std::max(profile.value("animation_up",0.f),profile.value("animation_down",0.f))*.01745329252f*2.f;
 auto baseAngles=breast.enabled?breast.spring.Step(p,frame,breast.lever,dt,profile.value("frequency",2.f),profile.value("damping",.52f),limit,context.paused,context.animated?.55f:0.f):PoseMath::Vector3{};
 PoseMath::Vector3 touchAngR{},touchAngL{},touchShiftR{},touchShiftL{};
 if(vrTouchActive&&Value(Position,breast.right,positionR)&&Value(Position,breast.left,positionL)){
  const float touchLimit=std::max(limit,0.55f);
  breast.touchR.Step(positionR,frame,breast.lever,vrHandTouch.pos,vrHandTouch.vel,vrHandTouch.valid,dt,touchLimit,touchAngR,touchShiftR);
  breast.touchL.Step(positionL,frame,breast.lever,vrHandTouch.pos,vrHandTouch.vel,vrHandTouch.valid,dt,touchLimit,touchAngL,touchShiftL);
 } else {
  breast.touchR.Reset();breast.touchL.Reset();
 }
 const PoseMath::Vector3 anglesR{baseAngles.x+touchAngR.x,baseAngles.y+touchAngR.y,baseAngles.z+touchAngR.z};
 const PoseMath::Vector3 anglesL{baseAngles.x+touchAngL.x,baseAngles.y+touchAngL.y,baseAngles.z+touchAngL.z};
 breast.writtenR=BreastPhysics::BoneOutput(breast.baseR,worldR,frame,anglesR);breast.writtenL=BreastPhysics::BoneOutput(breast.baseL,worldL,frame,anglesL);float angle=std::max(BreastPhysics::Length(anglesR),BreastPhysics::Length(anglesL));
 bool wroteRight=WriteRotation(breast.right,breast.writtenR);breast.wrote=wroteRight;if(!wroteRight||!WriteRotation(breast.left,breast.writtenL)){RemoveBreastLayer();ClearBreast();breast.status="胸部物理寫入失敗";return;}
 // A side-lying chest needs a translation at the pivot as well as rotation; VR hand touch also squishes/shifts locally.
 const float up=PoseMath::Rotate(frame,{0,1,0}).y;
 const float drop=breast.enabled?(.03f*std::clamp((.98f-up)/.98f,0.f,1.f)):0.f;
 const PoseMath::Vector3 shiftVecR{touchShiftR.x,touchShiftR.y-drop,touchShiftR.z};
 const PoseMath::Vector3 shiftVecL{touchShiftL.x,touchShiftL.y-drop,touchShiftL.z};
 breast.actualDropCm=0;
 if(BreastPhysics::Length(shiftVecR)>.00001f||BreastPhysics::Length(shiftVecL)>.00001f){
  PoseMath::Vector3 before{},after{};
  if(!Value(Position,breast.right,before)||!breast.shiftR.ApplyVec(breast.right,shiftVecR)||
     !breast.shiftL.ApplyVec(breast.left,shiftVecL)||!Value(Position,breast.right,after)){
   ClearBreast();breast.status="胸部位移寫入失敗";return;
  }
  breast.actualDropCm=(before.y-after.y)*100.f;
 }
 breast.wrote=true;breast.cached=true;breast.cachedAt=GetTickCount64();breast.outputDegrees=angle*57.29577951f;breast.status="胸部物理已套用："+CharacterNames::Name(activeTarget);if(GetTickCount64()-breast.loggedAt>2000){breast.loggedAt=GetTickCount64();Log("Breast physics: "+activeTarget+" "+BreastDiagnostics());}
}
