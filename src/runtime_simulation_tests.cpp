// Exercise the real native module logic with managed invocations simulated.
// This does not validate game ABI, Unity thread ordering or visual behavior.
#include "diagnostic.cpp"
#include <cstdio>
#include <cstring>
#include <map>
namespace Fake {
struct Object {std::string name;Object* parent=nullptr;std::vector<Object*> children;PoseMath::Quaternion rotation{};PoseMath::Vector3 position{},scale{1,1,1};bool hierarchical=false;};
Object entity{},go{"chr_0003_endminf_postmodel(Clone)#test"},root{"root"},neck{"Bip001_Neck"},head{"Bip001_Head"},body{"body"},weapon{"weapon"},weaponRoot{"weapon-root"},array{"array"};
Object targetEntity{},targetGo{"chr_0004_pelica_postmodel(Clone)#test"},targetRoot{"target-root"},targetNeck{"Bip001_Neck"},targetHead{"Bip001_Head"},manager{};
Object targetBody{"target-body"},targetArray{"target-array"};
Object camera{"game-camera"},canvasA{"canvasA"},canvasB{"canvasB"},canvasArray{"canvas-array"};bool canvasAEnabled=true,canvasBEnabled=false;
int inputCalls=0;bool gameInputEnabled=true;
bool __fastcall InputBool(void*,uintptr_t,void*){++inputCalls;return true;}
float __fastcall InputAxis(void*,uintptr_t,void*){++inputCalls;return .75f;}
void __fastcall InputCheck(void*,void*){++inputCalls;}
std::map<const void*,uint64_t> owners;const void* busyRoot=nullptr;bool failPartner=false;uint64_t sequence=100;
bool failTargetPlacement=false;
const void* failedArm=nullptr;
bool controlledMoving=false,partnerMoving=false,partnerAirborne=false,movementUnavailable=false;
bool targetPresent=true;
BE_Result replyResult=BE_Result_Ok;std::string replyBody;
BE_Result BE_CALL Reply(void*,const char*,BE_Result result,const char* json){replyResult=result;replyBody=json;return BE_Result_Ok;}
bool leaseBusy=false;uint64_t token=0;int pins=0,writes=0,failures=0;bool failWrite=false;
alignas(16) unsigned char boxed[32]{};
bool Arm(Object* o){return o&&(o->name.find("UpArmTwist")!=std::string::npos||o->name=="Bip001_L_UpperArm"||o->name=="Bip001_L_Forearm"||o->name=="Bip001_L_Hand"||o->name.starts_with("Bip001_L_Finger")||o->name=="Bip001_R_UpperArm"||o->name=="Bip001_R_Forearm"||o->name=="Bip001_R_Hand"||o->name.starts_with("Bip001_R_Finger"));}
PoseMath::Quaternion World(Object* o){return (Arm(o)||o->hierarchical)&&o->parent?PoseMath::Multiply(World(o->parent),o->rotation):o->rotation;}
PoseMath::Vector3 WorldPosition(Object* o){return (Arm(o)||o->hierarchical)&&o->parent?Handshake::Add(WorldPosition(o->parent),PoseMath::Rotate(World(o->parent),o->position)):o->position;}
template<class T> void* Box(T value){std::memcpy(boxed,&value,sizeof(value));return boxed;}
// Minimal visual prefab/Animator graph for simultaneous pair lifetime tests.
struct GroupVisual {
 Object model,root{"root"},neck{"Bip001_Neck"},head{"Bip001_Head"},animator,array;
 bool destroyed=false;
 explicit GroupVisual(std::string name){
  model.name=std::move(name);root.children={&neck};neck.parent=&root;neck.children={&head};head.parent=&neck;
  neck.hierarchical=head.hierarchical=true;head.position={0,1.5f,0};
 }
};
std::vector<std::unique_ptr<GroupVisual>> visuals;
std::string testResource;Object testPrefab;
void* BE_CALL GroupString(void*,const char* text){testResource=text;return &testResource;}
void* BE_CALL Invoke(void*,const void* method,void* self,void** args,void** exception){
 auto key=static_cast<Key>(reinterpret_cast<uintptr_t>(method)-1);auto object=static_cast<Object*>(self);
 switch(reinterpret_cast<uintptr_t>(method)){
 case 16001:return Box(true);case 16002:case 16003:return Box(1);
 case 16004:{auto start=testResource.rfind('/')+1;testPrefab.name=testResource.substr(start,testResource.size()-start-7);return &testPrefab;}
 case 16005:visuals.push_back(std::make_unique<GroupVisual>(testPrefab.name+"(Clone)"));return &visuals.back()->model;
 case 16006:for(auto& v:visuals)if(args[0]==&v->model)v->destroyed=true;return nullptr;
 case 16007:return nullptr;
 }
 for(auto& v:visuals){
  if(key==GoTransform&&self==&v->model)return &v->root;
  if(key==Components&&self==&v->model)return &v->array;
  if(key==Length&&self==&v->array)return Box(1);
  if(key==Item&&self==&v->array)return &v->animator;
  if(key==ComponentTransform&&self==&v->animator)return &v->root;
 }
 switch(key){
 case FindCanvases:return &canvasArray;case UiEnabled:return Box(self==&canvasA?canvasAEnabled:canvasBEnabled);case SetUiEnabled:(self==&canvasA?canvasAEnabled:canvasBEnabled)=*static_cast<bool*>(args[0]);return nullptr;case CameraMain:return &camera;case InputRootGroup:return Box(1);case InputGroupEnabled:return Box(gameInputEnabled);case InputToggleAll:gameInputEnabled=*static_cast<bool*>(args[0]);return nullptr;
 case Main:return &entity;case Model:return self==&targetEntity?&targetGo:&go;case ModelGo:return self;
 case Name:return object?&object->name:nullptr;case GoTransform:return self==&targetGo?&targetRoot:(object&&object!=&go&&!object->children.empty())?object->children[0]:&root;
 case ComponentTransform:return self==&camera?&camera:self==&body?&root:self==&targetBody?&targetRoot:&weaponRoot;
 case Components:return self==&targetGo?&targetArray:&array;case Length:return Box(self==&targetArray?1:2);
 case Item:if(self==&canvasArray)return *static_cast<int*>(args[0])==0?&canvasA:&canvasB;return self==&targetArray?&targetBody:*static_cast<int*>(args[0])==0?&body:&weapon;
 case ChildCount:return Box(static_cast<int>(object->children.size()));
 case Child:return object->children.at(*static_cast<int*>(args[0]));
 case Parent:return object->parent;case Alive:return Box(args[0]!=nullptr);
 case LocalRotation:return Box(object->rotation);
 case Position:if(Arm(object)||object->hierarchical)return Box(WorldPosition(object));if(self==&head)return Box(PoseMath::Vector3{head.position.x+root.position.x,head.position.y+root.position.y,head.position.z+root.position.z});
  if(self==&targetHead)return Box(PoseMath::Vector3{targetHead.position.x+targetRoot.position.x,targetHead.position.y+targetRoot.position.y,targetHead.position.z+targetRoot.position.z});return Box(object->position);
 case LocalScale:return Box(object->scale);case SetLocalScale:object->scale=*static_cast<PoseMath::Vector3*>(args[0]);return nullptr;case LocalPosition:return Box(object->position);case WorldRotation:return Box(World(object));
 case SetPosition:
  if(object->hierarchical&&object->parent){
   if(failTargetPlacement&&self==&targetRoot){*exception=&entity;return nullptr;}
   auto relative=Handshake::Sub(*static_cast<PoseMath::Vector3*>(args[0]),WorldPosition(object->parent));
   object->position=PoseMath::Rotate(PoseMath::Inverse(World(object->parent)),relative);return nullptr;
  }
  [[fallthrough]];
 case SetLocalPosition:if(failTargetPlacement&&self==&targetRoot){*exception=&entity;return nullptr;}object->position=*static_cast<PoseMath::Vector3*>(args[0]);return nullptr;
 case SetWorldRotation:if(self==failedArm){*exception=&entity;return nullptr;}object->rotation=*static_cast<PoseMath::Quaternion*>(args[0]);return nullptr;
 case EntityValid:return Box(true);case Movement:return movementUnavailable?nullptr:self;
 case Moving:return Box(self==&targetEntity?partnerMoving:controlledMoving);
 case Airborne:return Box(self==&targetEntity&&partnerAirborne);
 case MoveMode:return Box(0);
 case Player:return &manager;case Loading:return Box(false);case SlotCount:return Box(targetPresent?2:1);
 case Member:return *static_cast<int*>(args[0])==0?&entity:&targetEntity;
 case SetLocalRotation:if(failWrite||self==failedArm||(failPartner&&self==&targetHead)){*exception=&entity;return nullptr;}object->rotation=*static_cast<PoseMath::Quaternion*>(args[0]);++writes;return nullptr;
 default:return nullptr;
 }
}
void* BE_CALL Field(void*,const void*,void*){return &manager;}
void* BE_CALL Unbox(void*,void* value){return value;}
int BE_CALL Copy(void*,const void* value,char* target,size_t size){const auto& s=*static_cast<const std::string*>(value);strncpy_s(target,size,s.c_str(),_TRUNCATE);return int(s.size());}
uint32_t BE_CALL Pin(void*,void*,int){++pins;return static_cast<uint32_t>(pins);}
void BE_CALL Free(void*,uint32_t){--pins;}
uint64_t BE_CALL Acquire(const void* root,const char*){if(leaseBusy||root==busyRoot||owners.contains(root))return 0;token=++sequence;owners[root]=token;return token;}
int BE_CALL Owns(const void* root,const char*,uint64_t t){auto it=owners.find(root);return t&&it!=owners.end()&&it->second==t;}
int BE_CALL Release(const void* root,const char*,uint64_t t){if(Owns(root,nullptr,t)){owners.erase(root);token=owners.empty()?0:owners.begin()->second;return 1;}return 0;}
void Check(bool ok,const char* name){if(!ok){++failures;std::fprintf(stderr,"FAIL: %s\n",name);}}
}
int main(){
 std::set_terminate([]{try{if(auto e=std::current_exception())std::rethrow_exception(e);}catch(const std::exception& e){std::fprintf(stderr,"Unhandled test exception: %s\n",e.what());}std::abort();});
 using namespace Fake;
 BE_HostApiV1 helpers{};helpers.runtime_invoke=Invoke;helpers.object_unbox=Unbox;helpers.copy_managed_string=Copy;helpers.gchandle_new=Pin;helpers.gchandle_free=Free;helpers.field_get_value_object=Field;
 EaiPose::Api leaseApi{1,Acquire,Owns,Release};runtime=&helpers;leases=&leaseApi;poseContracts=true;unityThread=GetCurrentThreadId();animator.type_object=&body;
 for(size_t i=0;i<std::size(methods);++i)methods[i].resolved.method_info=reinterpret_cast<void*>(i+1);
 root.children={&neck};neck.parent=&root;neck.children={&head};head.parent=&neck;
 leases=EaiPose::GetApi();Check(BeginPose(),"animation binds with EAI ownership without a BEM Host service");ApplyPose();StopPose("internal ownership integration",true);Check(!EaiPose::ownership.Acquire(nullptr,id)&&pins==0,"internal ownership integration releases handles");leases=&leaseApi;
 Check(BeginPose(),"verified Perlica body can bind despite a weapon Animator");
 for(int i=0;i<600;++i)ApplyPose();
 Check(PoseMath::SameRotation(head.rotation,PoseMath::Yaw20()),"real module does not accumulate yaw over 600 frames");
 StopPose("test toggle",true);Check(PoseMath::SameRotation(head.rotation,{}),"toggle restores last unmodified animation pose");
 Check(pins==0&&token==0,"toggle releases all GC handles and pose lease");
 Check(BeginPose(),"can start a second session");ApplyPose();
 PoseMath::Quaternion animated{0.1f,0,0,0.995f};PoseMath::Normalize(animated);head.rotation=animated;ApplyPose();StopPose("fresh animator",true);
 Check(PoseMath::SameRotation(head.rotation,animated),"restore uses current animated base, not activation snapshot");
 Check(BeginPose(),"bind before external animation");ApplyPose();head.rotation={};const int before=writes;StopPose("already animated",true);
 Check(writes==before,"restore never overwrites a fresh animator pose");
 go.name="chr_other(Clone)";Check(!BeginPose(),"other characters are rejected");Check(pins==0,"rejected character releases GC handles");go.name="chr_0003_endminf_postmodel(Clone)#test";
 leaseBusy=true;Check(!BeginPose(),"existing pose owner prevents modification");Check(pins==0,"busy pose releases GC handles");leaseBusy=false;
 Object duplicate{"Bip001_Head",&neck};neck.children.push_back(&duplicate);Check(!BeginPose(),"duplicate Head bones are refused");neck.children.pop_back();
 Check(BeginPose(),"bind for failed setter");failWrite=true;ApplyPose();failWrite=false;Check(!pose.pins&&pins==0&&token==0,"setter failure stops and releases resources");
 Check(BeginPose(),"bind for focus/character cleanup");ApplyPose();pose.started=GetTickCount64()-11000;PumpPose();Check(!pose.pins&&pins==0&&token==0,"timeout/focus cleanup clears control");
 lookContracts=true;squad.field_info=&manager;
 targetRoot.children={&targetNeck};targetNeck.parent=&targetRoot;targetNeck.children={&targetHead};targetHead.parent=&targetNeck;
 targetHead.position={2,0,2};head.rotation={};
 Check(BeginPose(Mode::LookAt),"LookAt binds scanned squad Endministrator head");
 ApplyPose();Check(pose.yaw>0&&pose.yaw<45,"LookAt starts smoothly toward right target");
 for(int i=0;i<600;++i)ApplyPose();
 Check(std::abs(pose.yaw-45)<0.01f,"LookAt converges without accumulating angle");
 targetHead.position={-2,1,2};for(int i=0;i<100;++i)ApplyPose();
 Check(pose.yaw<0&&pose.pitch<0,"moving target changes yaw and pitch");
 targetPresent=false;ApplyPose();Check(!pose.pins&&pins==0&&token==0,"target leaving squad stops and releases control");
 Check(!BeginPose(Mode::LookAt)&&pins==0,"missing LookAt target cannot start");targetPresent=true;
 targetHead.position={0,0,30};Check(BeginPose(Mode::LookAt),"distant gaze target can start");StopPose("distant gaze cleanup",true);
 targetHead.position={2,0,2};targetRoot.rotation=PoseMath::YawPitch(180,0);targetHead.rotation={};head.rotation={};
 Check(BeginPose(Mode::Mutual)&&owners.size()==2,"mutual mode acquires both Animator leases");
 ApplyPose();Check(pose.wrote&&pose.reverse.wrote&&pose.yaw>0&&pose.reverse.yaw>0,"both characters turn in their own body frames");
 for(int i=0;i<600;++i)ApplyPose();Check(std::abs(pose.yaw-45)<0.01f&&std::abs(pose.reverse.yaw-45)<0.01f,"both heads converge without accumulated rotation");
 StopPose("both stop",true);Check(PoseMath::SameRotation(head.rotation,{})&&PoseMath::SameRotation(targetHead.rotation,{})&&pins==0&&owners.empty(),"both heads restore and both leases/handles release");
 busyRoot=&targetRoot;Check(!BeginPose(Mode::Mutual)&&pins==0&&owners.empty(),"partner lease conflict rolls back first lease");busyRoot=nullptr;
 Check(BeginPose(Mode::Mutual),"bind both for partner setter failure");failPartner=true;ApplyPose();failPartner=false;
 Check(!pose.pins&&pins==0&&owners.empty()&&PoseMath::SameRotation(head.rotation,{}),"partner setter failure restores first write and releases both");
 Check(BeginPose(Mode::Mutual),"bind both for target removal");ApplyPose();targetPresent=false;ApplyPose();targetPresent=true;
 Check(!pose.pins&&pins==0&&owners.empty()&&PoseMath::SameRotation(targetHead.rotation,{}),"target removal restores both sides");
 Check(BeginPose(Mode::Mutual),"bind both for partner ownership loss");ApplyPose();owners.erase(&targetRoot);targetHead.rotation=PoseMath::Yaw20();ApplyPose();
 Check(!pose.pins&&pins==0&&owners.empty()&&PoseMath::SameRotation(targetHead.rotation,PoseMath::Yaw20()),"lost partner ownership preserves outsider pose and stops whole interaction");
 standingContracts=true;movementContracts=true;root.position={};targetRoot.position={2,0,0};root.rotation={};targetRoot.rotation={};head.position={0,1.5f,0};targetHead.position={0,1.5f,0};head.rotation={};targetHead.rotation={};
 Check(BeginPose(Mode::Standing),"standing binds nearby level-ground pair");
 for(int i=0;i<60;++i)ApplyPose();
 Check(PoseMath::SamePosition(targetRoot.position,{0,0,1.2f}),"standing converges to 1.2m spacing");
 Check(PoseMath::SameRotation(root.rotation,{})&&PoseMath::SameRotation(targetRoot.rotation,PoseMath::YawPitch(180,0)),"models face each other");
 StopPose("standing restore",true);
 Check(PoseMath::SamePosition(targetRoot.position,{2,0,0})&&PoseMath::SameRotation(root.rotation,{})&&PoseMath::SameRotation(targetRoot.rotation,{})&&owners.empty()&&pins==0,"both roots restore placement and release resources");
 Check(BeginPose(Mode::Standing),"standing bind before partner placement failure");failTargetPlacement=true;ApplyPose();failTargetPlacement=false;
 Check(!pose.pins&&PoseMath::SameRotation(root.rotation,{})&&owners.empty()&&pins==0,"partner placement failure rolls back first root");
 targetRoot.position={2,0.4f,0};Check(BeginPose(Mode::Standing),"uneven starting levels accepted");ApplyPose(0);Check(PoseMath::SamePosition(targetRoot.position,{0,0,1.2f}),"uneven partner places at controlled height immediately");StopPose("uneven placement cleanup",true);targetRoot.position={4,0,0};Check(BeginPose(Mode::Standing),"far starting placement accepted");StopPose("far standing cleanup",true);
 targetRoot.position={2,0,0};partnerMoving=true;controlledMoving=true;
 Check(BeginPose(Mode::Standing),"observed true moving flags do not falsely reject idle pair");
 for(int i=0;i<60;++i)ApplyPose();Check(pose.pins&&PoseMath::SamePosition(targetRoot.position,{0,0,1.2f}),"raw moving flags cannot cancel verified visual placement");
 StopPose("regression restore",true);partnerMoving=false;controlledMoving=false;
 Check(pins==0&&owners.empty()&&PoseMath::SamePosition(targetRoot.position,{2,0,0}),"false-positive flag regression still restores roots");
 movementUnavailable=true;Check(!ReadMovement(&entity).ready,"missing movement component is reported by diagnostic");
 Check(BeginPose(Mode::Standing),"optional movement diagnostics cannot disable standing preview");StopPose("missing diagnostic restore",true);movementUnavailable=false;
 Check(!BeginPose(Mode::Handshake)&&pins==0&&owners.empty(),"handshake missing assets rejected before ownership");
 handshakeA.frames.assign(303,Handshake::Frame{{0,0,1},{0,0,1}});handshakeB.frames=handshakeA.frames;
 Check(!BeginPose(Mode::Handshake)&&pins==0&&owners.empty(),"handshake missing arm mapping releases handles");
 Object upper{"Bip001_R_UpperArm",&root},fore{"Bip001_R_Forearm",&upper},hand{"Bip001_R_Hand",&fore};
 Object otherUpper{"Bip001_R_UpperArm",&targetRoot},otherFore{"Bip001_R_Forearm",&otherUpper},otherHand{"Bip001_R_Hand",&otherFore};
 Object finger{"Bip001_R_Finger2",&hand},otherFinger{"Bip001_R_Finger2",&otherHand};hand.children={&finger};otherHand.children={&otherFinger};finger.position={0.1f,0,0};otherFinger.position={0.1f,0,0};
 root.children.push_back(&upper);upper.children={&fore};fore.children={&hand};targetRoot.children.push_back(&otherUpper);otherUpper.children={&otherFore};otherFore.children={&otherHand};
 upper.position={0,1.3f,0};fore.position={0.3f,0,0};hand.position={0.3f,0,0};otherUpper.position={0,1.3f,0};otherFore.position={0.3f,0,0};otherHand.position={0.3f,0,0};
 Check(BeginPose(Mode::Handshake)&&pose.arms.size()==6&&owners.size()==2,"paired right-arm and hand binding owns both bodies");
 for(int i=0;i<90;++i)ApplyPose();
 Check(pose.pins&&pose.arms[0].wrote&&pose.arms[5].wrote,"both arms receive same playback clock");
 auto palmA=PoseMath::Lerp(WorldPosition(&hand),WorldPosition(&finger),0.5f),palmB=PoseMath::Lerp(WorldPosition(&otherHand),WorldPosition(&otherFinger),0.5f);
 Check(Handshake::Length(Handshake::Sub(palmA,palmB))<0.0001f,"hierarchical transforms place both palm proxies on shared target");
 auto stableUpper=upper.rotation;for(int i=0;i<30;++i){upper.rotation=PoseMath::YawPitch(i%2?25:-25,0);fore.rotation=PoseMath::YawPitch(i%2?-20:20,0);ApplyPose();}
 Check(PoseMath::SameRotation(upper.rotation,stableUpper),"alternating Animator twists cannot jitter fixed reference output");
 StopPose("handshake test stop",true);
 Check(PoseMath::SameRotation(upper.rotation,PoseMath::YawPitch(25,0))&&PoseMath::SameRotation(fore.rotation,PoseMath::YawPitch(-20,0))&&PoseMath::SameRotation(otherUpper.rotation,{})&&PoseMath::SameRotation(otherFore.rotation,{})&&pins==0&&owners.empty(),"fresh Animator bases and all partner arm bones restore and leases release");
 upper.rotation={};fore.rotation={};
 Check(BeginPose(Mode::Handshake),"bind before partner arm write failure");failedArm=&otherFore;for(int i=0;i<80&&pose.pins;++i)ApplyPose();failedArm=nullptr;
 Check(!pose.pins&&pins==0&&owners.empty()&&PoseMath::SameRotation(upper.rotation,{}),"partner arm failure rolls back preceding arm writes");
 Check(BeginPose(Mode::Handshake),"bind for playback completion");for(int i=0;i<1400&&pose.pins;++i)ApplyPose();
 Check(!pose.pins&&pins==0&&owners.empty(),"clip completion automatically restores and releases");
 // Reproduce real-client failure: short arms and opposing right-shoulder offsets.
 upper.position={0.18f,1.3f,0};otherUpper.position={0.18f,1.4f,0};fore.position={0.18f,0,0};otherFore.position={0.18f,0,0};hand.position={0.16f,0,0};otherHand.position={0.16f,0,0};
 Check(BeginPose(Mode::Handshake),"short-arm pair binds with measured lateral shoulder offsets");
 for(int i=0;i<120&&pose.pins;++i)ApplyPose();
 palmA=PoseMath::Lerp(WorldPosition(&hand),WorldPosition(&finger),0.5f);palmB=PoseMath::Lerp(WorldPosition(&otherHand),WorldPosition(&otherFinger),0.5f);
 Check(pose.pins&&Handshake::Length(Handshake::Sub(palmA,palmB))<0.0001f,"adaptive anchors keep short arms reachable and palms in contact");
 StopPose("short-arm cleanup",true);Check(pins==0&&owners.empty(),"short-arm preview cleanup releases pair");
 std::vector<Object> digits;digits.reserve(40);
 for(int actor=0;actor<2;++actor){auto palm=actor?&otherHand:&hand;auto middle=actor?&otherFinger:&finger;
  for(int digit=0;digit<5;++digit){std::string prefix="Bip001_R_Finger"+std::to_string(digit);Object* previous=middle;
   if(digit!=2){digits.push_back(Object{prefix,palm});previous=&digits.back();previous->position={0.1f,float(2-digit)*0.015f,0};palm->children.push_back(previous);}
   for(const std::string& suffix:{std::string("1"),std::string("2"),std::string("Nub")}){digits.push_back(Object{prefix+suffix,previous});auto node=&digits.back();node->position={0.025f,0,0};previous->children.push_back(node);previous=node;}
  }
 }
 Check(BeginPose(Mode::Handshake)&&pose.fingers.size()==30,"complete finger geometry calibrates 30 grip joints");
 for(int i=0;i<110&&pose.pins;++i)ApplyPose();
 Check(pose.pins&&pose.fingers[0].wrote&&!PoseMath::SameRotation(finger.rotation,{}),"grip curls progressively after contact");
 palmA=PoseMath::Lerp(WorldPosition(&hand),WorldPosition(&finger),0.5f);palmB=PoseMath::Lerp(WorldPosition(&otherHand),WorldPosition(&otherFinger),0.5f);
 Check(Handshake::Length(Handshake::Sub(palmA,palmB))<0.0001f,"palm roll and finger curling retain contact");
 StopPose("grip restore",true);bool fingersRestored=true;for(auto& node:digits)fingersRestored=fingersRestored&&PoseMath::SameRotation(node.rotation,{});
 Check(fingersRestored&&PoseMath::SameRotation(finger.rotation,{})&&pins==0&&owners.empty(),"all grip joints and resources restore");
 Check(BeginPose(Mode::Handshake),"grip binds before failed finger setter");failedArm=&finger;for(int i=0;i<90&&pose.pins;++i)ApplyPose();failedArm=nullptr;
 Check(!pose.pins&&pins==0&&owners.empty()&&PoseMath::SameRotation(upper.rotation,{}),"finger write failure restores pair and releases leases");
 Check(BeginPose(Mode::Handshake),"bind for live parameter update");
 Grip::Settings live;live.values[0]=2.5f;live.values[5]=20;live.values[12]=15;
 auto liveJson=std::string("{\"grip_values\":\"")+live.Encode()+"\"}";
 Check(Configure(liveJson.c_str())==BE_Result_Ok,"persisted configuration callback accepts live profile");
 for(int i=0;i<240&&pose.pins;++i)ApplyPose();
 palmA=PoseMath::Lerp(WorldPosition(&hand),WorldPosition(&finger),0.5f);palmB=PoseMath::Lerp(WorldPosition(&otherHand),WorldPosition(&otherFinger),0.5f);
 auto expectedOffset=PoseMath::Rotate(World(&root),{0.025f,0,0});
 Check(pose.pins&&Handshake::Length(Handshake::Sub(Handshake::Sub(palmA,palmB),expectedOffset))<0.0001f,"live offset and wrist roll preserve requested palm relationship without rebind");
 auto previousProfile=gripTarget.values;Configure("{\"grip_values\":\"bad\"}");Check(gripTarget.values==previousProfile,"invalid saved profile cannot overwrite live settings");
 StopPose("live tuning cleanup",true);gripTarget=Grip::Settings{};gripCurrent=gripTarget;
 BE_ThirdPartyHostV1 transport{};transport.reply=Reply;host=&transport;hook=0;
 Check(Message("tune","{\"command\":\"tune_on\"}")==BE_Result_Ok&&calibrationMode,"explicit calibration opt-in accepted without Unity work");
 Check(BeginPose(Mode::Handshake),"bind for calibration focus handling");pose.started=GetTickCount64()-35000;PumpPose();
 Check(pose.pins&&owners.size()==2,"calibration focus loss and ordinary 30s timeout retain valid owned pose");
 Message("tune","{\"command\":\"tune_off\"}");PumpPose();
 Check(!pose.pins&&owners.empty()&&pins==0,"leaving calibration restores ordinary focus/timeout cleanup");
 Check(Message("test","{\"command\":\"arm_lookat\"}")==BE_Result_Ok&&replyResult==BE_Result_NotReady&&replyBody.find("pose_unavailable")!=std::string::npos,"business failure details survive Host transport");
 hook=1;Targets();Check(targetChoices.size()==1&&targetChoices.at(1)==targetGo.name,"target discovery excludes controlled actor and returns instantiated partner");
 Check(Message("select","{\"command\":\"select_target\",\"target_slot\":1}")==BE_Result_Ok&&replyResult==BE_Result_Ok&&selectedModel==targetGo.name&&!armed,"select discovered target and require rearming");
 Check(BeginPose(Mode::Handshake),"explicit selected partner binds compatible skeleton");
 Message("select","{\"command\":\"select_target\",\"target_slot\":1}");Check(replyResult==BE_Result_Conflict,"cannot change partner during active pose");StopPose("selection cleanup",true);
 auto savedName=targetGo.name;targetGo.name="chr_other_postmodel(Clone)";
 Check(!BeginPose(Mode::Handshake)&&pins==0&&owners.empty(),"changed slot identity rejected without leaked pose leases");
 Targets();Message("select","{\"command\":\"select_target\",\"target_slot\":1}");Check(BeginPose(Mode::Handshake),"other discovered character identity uses verified compatible skeleton");StopPose("generic target cleanup",true);targetGo.name=savedName;
 Message("select","{\"command\":\"select_target\",\"target_slot\":99}");Check(replyResult==BE_Result_InvalidArgument,"unknown target slot rejected");selectedSlot=-1;selectedModel.clear();targetChoices.clear();hook=0;
 selectedIdentity.clear();Presets::Bank testBank;testBank.enabled=true;testBank.slots[0].enabled=true;testBank.slots[0].name="handshake";testBank.slots[0].grip.values[0]=1.5f;testBank.slots[1]=testBank.slots[0];testBank.slots[1].animation="mutual";
 Presets::Bank decoded;Check(decoded.Read(testBank.Encode())&&decoded.slots[0].grip.values[0]==1.5f,"preset bank roundtrip includes roles, action and calibration");auto validBank=decoded.Encode();auto bad=validBank;bad["slots"][0]["animation"]="unknown_clip";Check(!decoded.Read(bad)&&decoded.Encode()==validBank,"invalid animation import leaves previous bank intact");bad=validBank;bad["slots"][1]["controlled"]="chr_other";Check(!decoded.Read(bad),"unsupported controlled identity rejected");bad=validBank;bad["slots"].erase(0);Check(!decoded.Read(bad),"partial bank rejected atomically");
 auto legacy=validBank;legacy["schema"]=1;legacy["slots"].erase(8);for(auto& slot:legacy["slots"]){slot["controlled"]="chr_0004_pelica";slot["target"]="chr_0003_endminf";}Presets::Bank migrated;Check(migrated.Read(legacy)&&!migrated.enabled&&migrated.slots.size()==9&&migrated.slots[0].controlled=="chr_0003_endminf"&&migrated.slots[0].target=="chr_0004_pelica"&&migrated.slots[0].grip.values[21]==1.5f,"legacy eight-slot migration reverses actor calibration and disables changed shortcuts");
 presetBank=testBank;presetKeys.fill(false);std::array<bool,9> keys{};keys[0]=true;PumpPresetKeys(keys,false);Check(!pose.pins,"background shortcut cannot start pose");PumpPresetKeys(keys,true);Check(!pose.pins,"held key on focus return does not activate");keys.fill(false);PumpPresetKeys(keys,true);keys[0]=true;PumpPresetKeys(keys,true);Check(pose.pins&&pose.mode==Mode::Handshake&&activePreset==0&&gripCurrent.values[0]==1.5f,"Numpad1 rising edge applies full preset and starts handshake");PumpPresetKeys(keys,true);Check(bool(pose.pins),"held hotkey does not toggle repeatedly");keys[1]=true;PumpPresetKeys(keys,true);Check(pose.pins&&pose.mode==Mode::Mutual&&activePreset==1&&owners.size()==2,"other shortcut restores old animation and starts next preset");pose.started=GetTickCount64()-200000;PumpPose();Check(pose.pins&&activePreset==1,"switched preset ignores focus loss and timeout");keys.fill(false);PumpPresetKeys(keys,true);keys[1]=true;PumpPresetKeys(keys,true);Check(!pose.pins&&owners.empty()&&pins==0,"same shortcut toggles off and releases resources");
 presetBank.slots[8]=testBank.slots[0];keys.fill(false);PumpPresetKeys(keys,true);keys[8]=true;PumpPresetKeys(keys,true);Check(pose.pins&&activePreset==8,"ninth numpad slot starts");keys.fill(false);PumpPresetKeys(keys,true);keys[8]=true;PumpPresetKeys(keys,true);Check(!pose.pins&&owners.empty(),"ninth numpad slot toggles off");
 auto oldTarget=targetGo.name;targetGo.name="chr_missing_postmodel(Clone)";TriggerPreset(0);Check(!pose.pins&&pins==0,"missing preset partner rejects without resources");targetGo.name=oldTarget;presetBank.enabled=false;keys.fill(false);PumpPresetKeys(keys,true);keys[0]=true;PumpPresetKeys(keys,true);Check(!pose.pins,"master disabled prevents shortcuts");presetBank=Presets::Bank{};selectedIdentity.clear();armed=false;activePreset=-1;
 using PA=InteractionPanel::Action;active=true;hook=1;lastControlled="chr_0003_endminf";Targets();gripTarget.values[0]=2.0f;
 workflow.draft.grip=gripTarget;Check(workflow.Prepare(),"prepare calibration snapshot before assigning slot");PanelExecute({PA::Capture,0});Check(presetBank.slots[0].enabled&&presetBank.slots[0].grip.values[0]==2.0f,"overlay captures live grip into preset without Unity writes on UI thread");
 PanelExecute({PA::Grip,0,100.f});Check(gripTarget.values[0]==2.0f,"overlay rejects out-of-range grip");PanelExecute({PA::Grip,0,3.0f});Check(gripTarget.values[0]==3.0f,"overlay live slider updates desired pose");
 PanelExecute({PA::Target,0});Check(presetBank.slots[0].target=="chr_0004_pelica","overlay selects scanned target identity");PanelExecute({PA::Start,0});Check(pendingStart==0&&!pose.pins,"overlay queues start instead of touching Unity objects");PanelExecute({PA::Stop});Check(pendingStart==-1&&pendingPreset==-1&&restoreRequested,"overlay stop cancels queued starts");restoreRequested=false;
 Check(!InteractionPanel::PreviewReady(true,true,false)&&!InteractionPanel::PreviewReady(false,false,false)&&!InteractionPanel::PreviewReady(true,false,true)&&InteractionPanel::PreviewReady(true,false,false),"preview waits until panel closes and launch click releases");
 Check(InteractionPanel::PreviewReady(false,false,true,true)&&InteractionPanel::PreviewReady(false,true,false,true),"calibration starts in background and while overlay remains open");
 calibrationMode=false;PanelExecute({PA::Preview});Check(pendingPreview&&calibrationMode,"calibration play enables background editing before queueing");pendingPreview=false;
 auto panelState=PanelRead();Check(panelState.connected&&panelState.grip[0]==3.0f&&panelState.slots.size()==9,"overlay snapshot includes runtime roles and calibration");
 Check(InteractionPanel::SliderValue(0,-1.f)==-8.f&&InteractionPanel::SliderValue(3,2.f)==60.f&&InteractionPanel::SliderValue(6,1.f)==100.f,"slider math clamps all three range families");Check(!InteractionPanel::MouseCancelsPose(true,true)&&InteractionPanel::MouseCancelsPose(true,false),"overlay mouse clicks do not cancel the module pose");hook=0;pendingStart=pendingPreset=-1;active=false;
 std::ifstream animationFile(INTERACTION_EXAMPLE_PATH);auto animationData=Presets::Json::parse(animationFile);ImportedAnimation::Clip imported;Check(imported.Read(animationData)&&imported.tracks.size()==2,"animation schema validates paired bone tracks");auto middle=imported.tracks[0].Sample(.35f);Check(middle.z>0&&middle.z<.174f,"animation interpolates normalized quaternion keys");auto malformed=animationData;malformed["actors"][0]["tracks"].push_back(malformed["actors"][0]["tracks"][0]);Check(!imported.Read(malformed),"duplicate bone tracks rejected");malformed=animationData;malformed["actors"][0]["tracks"][0]["keys"][1]["time"]=0;Check(!imported.Read(malformed),"unordered keyframes rejected");Check(ImportAnimation(animationData)&&animationLibrary.count("arm_rotation_test"),"valid clip imports into library");
 presetBank.slots[0].enabled=true;presetBank.slots[0].animation="clip:arm_rotation_test";Check(PreparePreset(0)&&BeginPose(Mode::Custom)&&pose.customBones.size()>=2,"imported clip binds paired skeletons and leases");for(int i=0;i<110&&pose.pins;++i)ApplyPose();Check(pose.pins&&!PoseMath::SameRotation(fore.rotation,{}),"imported bone animation produces local rotation");StopPose("custom restore",true);Check(pins==0&&owners.empty()&&PoseMath::SameRotation(fore.rotation,{})&&PoseMath::SameRotation(otherFore.rotation,{}),"custom animation restores both actors and releases all resources");Check(PreparePreset(0)&&BeginPose(Mode::Custom),"custom clip binds before timeout test");for(int i=0;i<240&&pose.pins;++i)ApplyPose();Check(!pose.pins&&pins==0&&owners.empty(),"custom clip completion restores pair");
 auto missing=animationData;missing["id"]="missing_bone";missing["actors"][0]["tracks"][0]["bone"]="Bip001_Missing";Check(ImportAnimation(missing),"structurally valid unknown-bone clip can enter library");presetBank.slots[0].animation="clip:missing_bone";Check(PreparePreset(0)&&!BeginPose(Mode::Custom)&&pins==0&&owners.empty(),"runtime missing bone rejects without leaked leases");
 std::ifstream diagnosticFile(std::filesystem::path(INTERACTION_EXAMPLE_PATH).parent_path()/"arm_raise_diagnostic.interaction-animation.json");auto diagnosticData=Presets::Json::parse(diagnosticFile);Check(ImportAnimation(diagnosticData),"visible ten-second diagnostic imports");presetBank.slots[0].animation="clip:arm_raise_diagnostic";Check(PreparePreset(0)&&BeginPose(Mode::Custom)&&pose.customBones.size()>=4,"visible diagnostic binds upper arms and forearms");for(int i=0;i<160&&pose.pins;++i)ApplyPose();Check(pose.pins&&!PoseMath::SameRotation(upper.rotation,{})&&!PoseMath::SameRotation(otherUpper.rotation,{}),"both upper arms visibly rotate during diagnostic hold");for(int i=0;i<650&&pose.pins;++i)ApplyPose();Check(!pose.pins&&pins==0&&owners.empty()&&PoseMath::SameRotation(upper.rotation,{})&&PoseMath::SameRotation(otherUpper.rotation,{}),"long diagnostic completes and restores both upper arms");

 Workflow::State staged;staged.draft.animation="clip:arm_raise_diagnostic";staged.draft.grip.values[0]=2.5f;Presets::Bank stagedBank;Check(stagedBank.enabled&&!stagedBank.slots[0].enabled&&!staged.Apply(stagedBank,0),"hotkeys default enabled but empty slots cannot import unprepared settings");Check(staged.Prepare()&&staged.Apply(stagedBank,3),"prepared settings transfer to selected slot");auto exported=Workflow::Export(staged.prepared);Presets::Entry roundtrip;Check(Workflow::Import(exported,roundtrip)&&roundtrip.target==staged.draft.target&&roundtrip.animation==staged.draft.animation&&roundtrip.grip.values[0]==2.5f,"single calibration JSON roundtrips both roles animation and parameters");staged.Invalidate();Check(!staged.Apply(stagedBank,4),"modified calibration must be prepared again");auto invalidSetting=exported;invalidSetting["setting"]["controlled"]="chr_other";Check(!Workflow::Import(invalidSetting,roundtrip),"invalid controlled identity rejected on single-setting import");
 Check(ReorderAnimations(Presets::Json::array({"arm_raise_diagnostic","arm_rotation_test","missing_bone"}))&&animationOrder.front()=="arm_raise_diagnostic","animation order supports arbitrary valid permutation");auto savedOrder=animationOrder;Check(!ReorderAnimations(Presets::Json::array({"arm_rotation_test","arm_rotation_test","missing_bone"}))&&animationOrder==savedOrder,"duplicate reorder rejected atomically");
 auto baselineHand=hand.rotation,baselineOther=otherHand.rotation;auto baselinePosition=hand.position;gripTarget=Grip::Settings{};presetBank.slots[0].grip=gripTarget;presetBank.slots[0].animation="clip:arm_raise_diagnostic";Check(PreparePreset(0)&&BeginPose(Mode::Custom),"custom animation binds before hand calibration test");gripTarget.values[0]=3;gripTarget.values[3]=20;gripTarget.values[6]+=15;for(int i=0;i<150&&pose.pins;++i)ApplyPose();Check(pose.pins&&!PoseMath::SameRotation(hand.rotation,baselineHand)&&!PoseMath::SamePosition(hand.position,baselinePosition),"custom animation applies extra wrist rotation and palm position");auto oncePosition=hand.position;for(int i=0;i<20&&pose.pins;++i)ApplyPose();Check(PoseMath::SamePosition(hand.position,oncePosition),"custom palm offset does not accumulate each frame");StopPose("custom calibrated restore",true);Check(pins==0&&owners.empty()&&PoseMath::SameRotation(hand.rotation,baselineHand)&&PoseMath::SameRotation(otherHand.rotation,baselineOther)&&PoseMath::SamePosition(hand.position,baselinePosition),"custom calibration restores wrist and palm position");Check(DeleteAnimation("arm_raise_diagnostic")&&!animationLibrary.contains("arm_raise_diagnostic")&&presetBank.slots[0].animation=="clip:arm_raise_diagnostic","animation deletion retains preset reference for missing-animation display");Check(!BeginPose(Mode::Custom),"deleted animation cannot start new pose");
 workflow.ready=true;workflow.prepared=roundtrip;active=true;PanelExecute({PA::Grip,3,10});Check(!workflow.ready,"native slider invalidates prepared snapshot");PanelExecute({PA::Reset,-2});Check(gripTarget.Encode()==Grip::Settings{}.Encode(),"reset all restores bone defaults");active=false;

 boneTarget=Bones::Settings{};workflow.draft.target="chr_0004_pelica";ScanBoneCatalog();Check(boneCatalog.size()>10,"paired catalog finds live roots body arms and finger hierarchy");{Pins referencePins;std::vector<Pose::FullBone> referenceBones;Check(WalkBones(&root,0,referencePins,referenceBones)&&WalkBones(&targetRoot,1,referencePins,referenceBones),"reference enumerates both skeletons");auto beforeWrites=writes;auto reference=CaptureSkeletonReference(referenceBones);Check(reference["pose_kind"]=="current_gameplay_pose_not_bind_pose"&&reference["bones"].size()==referenceBones.size()&&writes==beforeWrites,"reference captures both actors rotations positions without writing transforms");Check(BeginPose(),"reference guard test starts pose");bool rejected=false;try{CaptureSkeletonReference(referenceBones);}catch(...){rejected=true;}Check(rejected,"reference refuses active overridden pose");StopPose("reference guard test",true);}std::string headKey="0|Bip001_Neck[0]/Bip001_Head[0]";auto foundHead=std::find_if(boneCatalog.begin(),boneCatalog.end(),[&](auto& b){return b.key==headKey;});Check(foundHead!=boneCatalog.end(),"full hierarchy uses stable relative name paths rather than memory addresses");Bones::Settings fullSettings;auto rootOffset=Bones::Defaults();rootOffset[0]=10;rootOffset[8]=1.25f;auto headOffset=Bones::Defaults();headOffset[5]=15;Check(fullSettings.Set("0|@root",rootOffset)&&fullSettings.Set(headKey,headOffset),"full bone settings accept position rotation scale");auto snapshot=fullSettings.Encode();auto badBones=snapshot;badBones[headKey][6]=0;Check(!fullSettings.Read(badBones)&&fullSettings.Encode()==snapshot,"invalid zero scale rejected atomically");auto beforeHead=head.rotation;auto beforeRootPosition=root.position,beforeScale=root.scale;boneTarget=fullSettings;Check(BeginPose(),"full bone offsets bind before leases and head preview");for(int i=0;i<180&&pose.pins;++i){RemoveBoneLayer(true);ApplyPose();ApplyBoneLayer();}Check(pose.pins&&std::abs(root.position.x-beforeRootPosition.x-.1f)<.00001f&&std::abs(root.scale.z-beforeScale.z*1.25f)<.00001f,"root offset and scale do not accumulate over 180 frames");auto expectedHead=PoseMath::Multiply(PoseMath::Multiply(beforeHead,PoseMath::Yaw20()),Handshake::XYZ(0,0,15));Check(PoseMath::SameRotation(head.rotation,expectedHead),"full bone layer composes with existing animation without contaminating its baseline");StopPose("all bone restore",true);Check(pins==0&&owners.empty()&&PoseMath::SamePosition(root.position,beforeRootPosition)&&PoseMath::SamePosition(root.scale,beforeScale)&&PoseMath::SameRotation(head.rotation,beforeHead),"stop restores full bone layer and existing animation layers");
 Workflow::State allBoneState;allBoneState.draft.bones=fullSettings;Check(allBoneState.Prepare(),"full skeleton offsets prepare for export");Presets::Entry importedBoneEntry;Check(Workflow::Import(Workflow::Export(allBoneState.prepared),importedBoneEntry)&&importedBoneEntry.bones.Encode()==snapshot,"single calibration JSON preserves all bone axes");Presets::Bank fullBank;Check(allBoneState.Apply(fullBank,8),"all bone calibration can fill numpad nine");Presets::Bank fullRoundtrip;Check(fullRoundtrip.Read(fullBank.Encode())&&fullRoundtrip.slots[8].bones.Encode()==snapshot,"numpad bank roundtrip preserves full skeleton");

 auto scaleMethod=methods[LocalScale].resolved.method_info;methods[LocalScale].resolved.method_info=nullptr;boneTarget=fullSettings;Check(!BeginPose()&&pins==0&&owners.empty(),"missing scale API rejects requested scale without changing pose");methods[LocalScale].resolved.method_info=scaleMethod;boneTarget=Bones::Settings{};auto partnerOffset=Bones::Defaults();partnerOffset[1]=5;partnerOffset[3]=20;partnerOffset[6]=.8f;Check(boneTarget.Set("1|@root",partnerOffset)&&BeginPose(Mode::Standing),"partner full root calibration binds both owned roots");auto partnerBaselineScale=targetRoot.scale;for(int i=0;i<90&&pose.pins;++i){RemoveBoneLayer(true);ApplyPose();ApplyBoneLayer();}Check(pose.pins&&std::abs(targetRoot.scale.x-partnerBaselineScale.x*.8f)<.00001f,"partner scale follows its own calibration");StopPose("partner root calibration restore",true);Check(pins==0&&owners.empty()&&PoseMath::SamePosition(targetRoot.scale,partnerBaselineScale),"partner root scale restores before releasing dual leases");
 boneTarget=Bones::Settings{};Check(boneTarget.Set("0|missing[0]",headOffset)&&!BeginPose()&&pins==0&&owners.empty(),"missing configured bone fails before acquiring resources");boneTarget=Bones::Settings{};Check(Message("bones-page","{\"command\":\"bones_get\",\"offset\":0}")==BE_Result_Ok&&Presets::Json::parse(replyBody).contains("bones"),"bone metadata pages are exposed to UI");auto boneMessage=Presets::Json{{"command","bone_set"},{"key",headKey},{"field",5},{"value",25},{"generation",boneGeneration}}.dump();Check(Message("bones-value",boneMessage.c_str())==BE_Result_Ok&&replyResult==BE_Result_Ok&&boneTarget.Get(headKey)[5]==25,"live UI bone update targets scanned key");auto stale=Presets::Json::parse(boneMessage);stale["generation"]=boneGeneration+1;Message("stale",stale.dump().c_str());Check(replyResult!=BE_Result_Ok&&boneTarget.Get(headKey)[5]==25,"stale skeleton page cannot update new actor mapping");boneTarget=Bones::Settings{};
 bool uiOpen=false,previousF8=false;Check(InteractionPanel::ToggleOpen(true,true,previousF8,uiOpen)&&uiOpen,"F8 edge opens UI");Check(!InteractionPanel::ToggleOpen(true,true,previousF8,uiOpen)&&uiOpen,"held F8 does not close UI");InteractionPanel::ToggleOpen(false,true,previousF8,uiOpen);Check(InteractionPanel::ToggleOpen(true,true,previousF8,uiOpen)&&!uiOpen,"second F8 edge closes UI");Check(!InteractionPanel::GameInputAllowed(true,true)&&InteractionPanel::GameInputAllowed(true,false),"editing UI excludes gameplay hotkeys and movement");animationLibrary.clear();presetBank=Presets::Bank{};
 host=nullptr;
 if(!failures)std::puts("PASS: simulated runtime binding, non-accumulation, restoration, actor rejection, lease conflict, ambiguous bones, write failure and cleanup");
 boneTarget=Bones::Settings{};selectedClip="absolute_test";
 auto absolute=Presets::Json{{"format","endfield-interaction-animation"},{"version",2},{"rotation_space","absolute_local"},{"target_character","chr_0004_pelica"},{"id","absolute_test"},{"name","absolute test"},{"duration",2},{"distance",1.2},{"actors",Presets::Json::array({{{"role","partner"},{"tracks",Presets::Json::array({{{"bone","Bip001_Head"},{"keys",Presets::Json::array({{{"time",0},{"rotation",{0,.173648f,0,.984808f}},{"position",{0,.3f,0}}},{{"time",2},{"rotation",{0,.173648f,0,.984808f}},{"position",{0,.3f,0}}}})}}})}}})}};
 ImportedAnimation::Clip absoluteClip;Check(absoluteClip.Read(absolute)&&absoluteClip.absolute&&absoluteClip.tracks.size()==1,"v2 parses one animated partner with absolute local rotation and position");auto invalidAbsolute=absolute;invalidAbsolute["actors"][0]["role"]="controlled";Check(!absoluteClip.Read(invalidAbsolute),"v2 target binding cannot be assigned to controlled actor");invalidAbsolute=absolute;invalidAbsolute["actors"][0]["tracks"][0]["keys"][1].erase("position");Check(!absoluteClip.Read(invalidAbsolute),"mixed positional key presence rejected atomically");Check(ImportAnimation(absolute),"absolute FBX result imports");presetBank.slots[0].enabled=true;presetBank.slots[0].controlled="chr_0003_endminf";presetBank.slots[0].animation="clip:absolute_test";presetBank.slots[0].target="chr_0004_pelica";presetBank.slots[0].bones=Bones::Settings{};Check(PreparePreset(0),"absolute preview selects target");auto oldTargetRotation=targetHead.rotation,oldMainRotation=head.rotation,oldMainHand=hand.rotation;auto oldTargetPosition=targetHead.position;targetHead.rotation=Handshake::XYZ(0,40,0);auto targetStart=targetHead.rotation;
 {
  auto& track=animationLibrary.at("absolute_test")->tracks.front();
  const auto previousBone=track.bone;
  track.bone=otherFore.name;
  Object duplicateFore{otherFore.name,&targetRoot};
  targetRoot.children.push_back(&duplicateFore);
  Check(!BeginPose(Mode::Custom)&&panelStatus.find(otherFore.name)!=std::string::npos,
        "ambiguous legacy track identifies the unresolved bone");
  {
   Pins pathPins;
   std::vector<Pose::FullBone> catalog;
   Check(WalkBones(&targetRoot,1,pathPins,catalog,true),"build catalog for path binding");
   for(const auto& bone:catalog)if(bone.bone==&otherFore)track.bonePath=bone.info.key;
  }
  Check(!track.bonePath.empty()&&BeginPose(Mode::Custom)&&
        std::any_of(pose.customBones.begin(),pose.customBones.end(),[&](const auto& bone){return bone.bone==&otherFore;}),
        "same-character track path selects the intended node despite duplicate name");
  StopPose("path binding restore",true);
  track.bonePath.clear();
  track.bone=previousBone;
  targetRoot.children.pop_back();
 }
 {
  Object actorRoot{"character"}, bodyRoot{"Root",&actorRoot}, rig{"Bip001",&bodyRoot};
  Object bodyNeck{"Bip001_Neck",&rig}, bodyHead{"Bip001_Head",&bodyNeck};
  Object attachment{"Soldier_Root",&bodyRoot}, copy{"Bip001",&attachment};
  Object copyNeck{"Bip001_Neck",&copy}, copyHead{"Bip001_Head",&copyNeck};
  actorRoot.children={&bodyRoot}; bodyRoot.children={&attachment,&rig};
  rig.children={&bodyNeck}; bodyNeck.children={&bodyHead}; attachment.children={&copy};
  copy.children={&copyNeck}; copyNeck.children={&copyHead};
  Pins bodyPins;
  Check(FindBodyHead(&actorRoot,bodyPins)==&bodyHead,"actor head takes precedence over attached duplicate rig");
 }
 auto nearbyPartnerPosition=targetRoot.position;
 targetRoot.position={1000,50,-1000};
 Check(BeginPose(Mode::Custom),"distant party partner starts imported animation despite distance and height");
 ApplyPose(0);
 auto distantScene=SceneLayout::Build(pose.placement.anchor,pose.placement.anchorRotation,pose.partnerPlacement.anchor,pose.partnerPlacement.anchorRotation,boneTarget.Get("0|@root"),boneTarget.Get("1|@root"));Check(pose.pins&&PoseMath::SamePosition(WorldPosition(&targetRoot),distantScene.partnerPosition),"distant partner teleports to calibrated controlled placement on first frame");
 StopPose("distant partner restore",true);
 Check(PoseMath::SamePosition(targetRoot.position,{1000,50,-1000})&&pins==0&&owners.empty(),"distant partner original location is restored without leaking leases");
 targetRoot.position=nearbyPartnerPosition;
 Check(BeginPose(Mode::Custom)&&std::all_of(pose.customBones.begin(),pose.customBones.end(),[](auto& bone){return bone.actor==1&&bone.field==-1;}),"absolute FBX avoids procedural calibration bindings on controlled actor");ApplyPose(0);auto initialScene=SceneLayout::Build(pose.placement.anchor,pose.placement.anchorRotation,pose.partnerPlacement.anchor,pose.partnerPlacement.anchorRotation,boneTarget.Get("0|@root"),boneTarget.Get("1|@root"));Check(PoseMath::SamePosition(WorldPosition(&targetRoot),initialScene.partnerPosition)&&PoseMath::SameRotation(targetHead.rotation,PoseMath::Yaw20())&&std::abs(targetHead.position.y-.3f)<.00001f,"first custom frame teleports to calibrated scene and applies clip pose without sliding or idle blend");ApplyPose(.01f);Check(std::abs(pose.clipTime-.01f)<.00001f,"custom timeline advances immediately without placement delay");for(int i=0;i<65&&pose.pins;++i)ApplyPose();Check(pose.pins&&PoseMath::SameRotation(targetHead.rotation,PoseMath::Yaw20())&&std::abs(targetHead.position.y-.3f)<.00001f,"absolute pose replaces idle rotation and applies local position without accumulation");Check(PoseMath::SameRotation(head.rotation,oldMainRotation)&&PoseMath::SameRotation(hand.rotation,oldMainHand),"partner-only clip leaves controlled bones alone");StopPose("absolute test restore",true);Check(PoseMath::SameRotation(targetHead.rotation,targetStart)&&PoseMath::SamePosition(targetHead.position,oldTargetPosition)&&owners.empty()&&pins==0,"absolute rotation and translation restore on stop");targetHead.rotation=oldTargetRotation;
 Handshake::BodyFrame contactFrame{};Check(Handshake::ContactFrame({0,.2f,.98f},{1,.3f,0},{0,0,1},contactFrame),"tilted body frame builds");Check(std::abs(Handshake::Dot(contactFrame.up,contactFrame.right))<.00001f&&std::abs(Handshake::Dot(contactFrame.up,contactFrame.forward))<.00001f,"contact axes remain orthogonal despite root and spine disagreement");
 auto wristRoll=Handshake::WristLimit({},Handshake::Axis('x',100),{1,0,0});Check(PoseMath::SameRotation(wristRoll,Handshake::Axis('x',100)),"palm roll is not clamped as wrist bending");
 ImportedAnimation::Clip sliceSource;Check(sliceSource.Read(absolute),"slice source parses");auto sliceJson=ImportedAnimation::Slice(sliceSource,.25f,.75f,"test_slice","測試片段");ImportedAnimation::Clip sliced;Check(sliced.Read(sliceJson)&&std::abs(sliced.duration-.5f)<.00001f&&sliced.targetCharacter==sliceSource.targetCharacter,"slice preserves target and rebases duration");Check(PoseMath::SameRotation(sliced.tracks[0].Sample(0),sliceSource.tracks[0].Sample(.25f))&&PoseMath::SamePosition(sliced.tracks[0].SamplePosition(.5f),sliceSource.tracks[0].SamplePosition(.75f)),"fractional slice endpoints interpolate rotation and position");bool rejectedSlice=false;try{ImportedAnimation::Slice(sliceSource,.1f,.15f,"bad","bad");}catch(...){rejectedSlice=true;}Check(rejectedSlice,"invalid tiny slice refused");
 auto longJson=absolute;longJson["duration"]=7200.f;auto& longKeys=longJson["actors"][0]["tracks"][0]["keys"];auto firstLong=longKeys[0];longKeys=Presets::Json::array();for(int i=0;i<=22000;++i){auto k=firstLong;k["time"]=7200.f*i/22000.f;longKeys.push_back(k);}Check(longJson.dump().size()>1048576,"large animation regression exceeds old byte limit");ImportedAnimation::Clip longClip;Check(longClip.Read(longJson)&&longClip.duration==7200.f&&longClip.tracks[0].keys.size()==22001,"large long clip no longer rejected by duration or key ceilings");
 auto stickyModeBefore=calibrationMode;calibrationMode=false;calibrationLoop=false;Check(PreparePreset(0)&&BeginPose(Mode::Custom),"latched FBX preset starts");activePreset=0;pose.placementTime=1;pose.clipTime=pose.clip->duration+.1f;PumpPose();Check(pose.pins&&pose.loopCount>=1&&activePreset==0,"latched FBX loops past end without calibration loop");TriggerPreset(0);Check(!pose.pins&&activePreset==-1&&owners.empty(),"original preset key restores latched FBX");calibrationMode=stickyModeBefore;
 auto previousCalibrationMode=calibrationMode;auto previousSelected=selectedClip;animationLibrary["long_test"]=std::make_shared<ImportedAnimation::Clip>(longClip);selectedClip="long_test";calibrationMode=true;Check(BeginPose(Mode::Custom),"long custom animation starts");pose.started=GetTickCount64()-200000;PumpPose();Check(pose.pins&&pose.clip->duration==7200.f,"long playback not stopped by calibration wall timeout");StopPose("long test restore",true);calibrationMode=previousCalibrationMode;animationLibrary.erase("long_test");selectedClip=previousSelected;
 auto invalidManager=absolute;invalidManager["manager_action"]="unknown";Check(!absoluteClip.Read(invalidManager),"unknown manager action rejected");
 animationLibrary["absolute_test"]->managerAction="standing";Check(BeginPose(Mode::Custom),"standing layer binds without partner arm changes");head.rotation=Handshake::XYZ(0,40,0);for(int i=0;i<65&&pose.pins;++i)ApplyPose();Check(pose.pins&&PoseMath::SameRotation(head.rotation,oldMainRotation),"standing layer holds manager while partner animation plays");StopPose("standing layer restore",true);Check(PoseMath::SameRotation(head.rotation,Handshake::XYZ(0,40,0))&&pins==0&&owners.empty(),"standing layer restores fresh animator pose");head.rotation=oldMainRotation;
 animationLibrary["absolute_test"]->managerAction="waist_hold";Check(!BeginPose(Mode::Custom)&&pins==0&&owners.empty(),"missing waist refuses before acquiring any ownership");
 Object waistBone{"Bip001_Pelvis"};waistBone.parent=&targetRoot;waistBone.position={.28f,1.1f,.1f};targetRoot.children.push_back(&waistBone);Object spineBone{"Bip001_Spine"};spineBone.parent=&targetRoot;spineBone.position={.28f,1.35f,.1f};targetRoot.children.push_back(&spineBone);
 auto originalUpper=upper.rotation;Check(BeginPose(Mode::Custom)&&pose.arms.size()==3&&pose.clip->managerAction=="waist_hold","waist layer binds one manager arm");Check(Handshake::Length(Handshake::Sub(pose.partnerPlacement.anchor,pose.placement.anchor))<.5f&&PoseMath::SameRotation(pose.partnerPlacement.anchorRotation,pose.placement.anchorRotation),"waist layer uses close same-facing placement");
 for(int i=0;i<65&&pose.pins;++i)ApplyPose();auto firstUpper=upper.rotation;pose.clipPaused=true;auto frozenWaistTime=pose.clipTime;waistBone.position.x+=.04f;for(int i=0;i<20&&pose.pins;++i)ApplyPose();Check(pose.pins&&!PoseMath::SameRotation(firstUpper,upper.rotation)&&PoseMath::SameRotation(targetHead.rotation,PoseMath::Yaw20()),"waist follows moving partner without suppressing FBX tracks");Check(pose.clipTime==frozenWaistTime,"paused FBX keeps IK active without advancing source animation");auto wristDelta=PoseMath::Multiply(PoseMath::Inverse(pose.arms[2].restLocal),hand.rotation);wristDelta=PoseMath::Multiply(wristDelta,PoseMath::Inverse(Handshake::TwistFraction(wristDelta,pose.arms[2].axis,1.f)));Check(2*std::acos(std::clamp(std::abs(wristDelta.w),0.f,1.f))*57.29577951f<=60.01f,"waist wrist bend stays within configured limit");
 Check(pose.waistSpine==&spineBone,"waist contact uses actual spine rather than model root axes");auto previousHand=hand.rotation;spineBone.position={.28f,1.14f,.28f};for(int i=0;i<30&&pose.pins;++i){ApplyPose();auto step=PoseMath::Multiply(PoseMath::Inverse(previousHand),hand.rotation);Check(2*std::acos(std::clamp(std::abs(step.w),0.f,1.f))*57.29577951f<=4.1f,"tilted partner waist does not abruptly flip manager wrist");previousHand=hand.rotation;}Check(bool(pose.pins),"tilted spine remains compatible with waist tracking");
 StopPose("waist restore",true);Check(PoseMath::SameRotation(upper.rotation,originalUpper)&&pins==0&&owners.empty(),"waist stop restores manager arm and releases both actors");
 Check(BeginPose(Mode::Custom),"waist failure fixture starts");failedArm=&fore;for(int i=0;i<65&&pose.pins;++i)ApplyPose();failedArm=nullptr;Check(!pose.pins&&pins==0&&owners.empty()&&PoseMath::SameRotation(upper.rotation,originalUpper),"waist setter failure rolls back manager and partner");
 Object leftUpper{"Bip001_L_UpperArm",&root},leftFore{"Bip001_L_Forearm",&leftUpper},leftHand{"Bip001_L_Hand",&leftFore},leftFinger{"Bip001_L_Finger2",&leftHand};
 leftUpper.position={-.18f,1.3f,0};leftFore.position={-.18f,0,0};leftHand.position={-.16f,0,0};leftFinger.position={-.08f,0,0};leftUpper.children={&leftFore};leftFore.children={&leftHand};leftHand.children={&leftFinger};root.children.push_back(&leftUpper);
 for(const auto* action:{"front_waist","back_waist","head_pat"}){
  auto candidateJson=absolute;candidateJson["manager_action"]=action;Check(absoluteClip.Read(candidateJson),"new manager action schema accepted");animationLibrary["absolute_test"]->managerAction=action;
  Check(BeginPose(Mode::Custom)&&pose.arms.size()==6,"dual manager arms bind");
  auto facing=PoseMath::Multiply(PoseMath::Inverse(pose.placement.anchorRotation),pose.partnerPlacement.anchorRotation);Check(PoseMath::SameRotation(facing,PoseMath::YawPitch(std::string(action)=="back_waist"?0.f:180.f,0)),"front and back scene orientations are distinct");
  for(int i=0;i<65&&pose.pins;++i)ApplyPose();Check(pose.pins&&pose.arms[2].wrote&&pose.arms[5].wrote,"both hands receive independent updates");
  Check(pose.waist==(std::string(action)=="head_pat"?&targetHead:&waistBone),"contact targets head or pelvis by action");StopPose("dual action restore",true);Check(pins==0&&owners.empty()&&PoseMath::SameRotation(leftUpper.rotation,{}),"dual action restores and releases ownership");
 }
 root.children.pop_back();
 targetRoot.children.pop_back();targetRoot.children.pop_back();animationLibrary["absolute_test"]->managerAction="none";
 PoseMath::Vector3 previousPlane{};for(int i=-60;i<=60;++i){PoseMath::Vector3 plane{},aim{.001f,1.f,i*.001f};Check(Handshake::StablePlane(aim,{0,1,0},previousPlane,plane),"elbow plane remains valid near preferred-axis singularity");if(i>-60)Check(Handshake::Dot(plane,previousPlane)>=0,"elbow plane retains sign instead of flipping 180 degrees");previousPlane=plane;}
 InteractionPanel::SliderDrag drag;drag.active=true;drag.command={InteractionPanel::Action::BoneValue,1,0,"1|@root"};drag.initial=83;drag.low=-100;drag.high=100;drag.step=.1f;drag.pixels=200;drag.startX=300;Check(std::abs(drag.Value(306)-89)<.00001f&&drag.command.index==1&&drag.command.text=="1|@root","drag freezes original bone field and maps 83 to 89 linearly despite row rebuilds");
 auto savedMainPosition=root.position,savedPartnerPosition=targetRoot.position;auto savedMainFacing=root.rotation,savedPartnerFacing=targetRoot.rotation;
 auto rootValues=Bones::Defaults();rootValues[0]=20;rootValues[1]=5;rootValues[2]=-30;rootValues[4]=45;Check(boneTarget.Set("1|@root",rootValues),"partner root scene calibration accepted");
 root.position={10,0,20};root.rotation={};targetRoot.position={11,0,20};targetRoot.rotation={};Check(BeginPose(Mode::Custom),"scene starts from manager translated location");for(int i=0;i<65&&pose.pins;++i)ApplyPose();ApplyBoneLayer();Check(pose.pins&&PoseMath::SamePosition(targetRoot.position,{10.2f,.05f,20.9f}),"partner root XYZ uses manager frame exactly once");Check(PoseMath::SameRotation(targetRoot.rotation,PoseMath::YawPitch(225,0)),"partner root rotation composes with shared anchor");StopPose("scene A restore",true);Check(PoseMath::SamePosition(root.position,{10,0,20})&&PoseMath::SamePosition(targetRoot.position,{11,0,20}),"calibrated scene restores original placement");
 calibrationMode=true;workflow.draft.animation="clip:absolute_test";timelineDraft={};root.position={-8,0,5};root.rotation=PoseMath::YawPitch(90,0);targetRoot.position={-8,0,3};targetRoot.rotation={};Check(BeginPose(Mode::Custom),"scene restarts after manager moves and turns with partner on opposite side");for(int i=0;i<65&&pose.pins;++i){ApplyPose();ApplyBoneLayer();}auto relative=PoseMath::Rotate(PoseMath::Inverse(root.rotation),Handshake::Sub(targetRoot.position,root.position));Check(pose.pins&&PoseMath::SamePosition(relative,{.2f,.05f,.9f}),"same calibrated partner layout survives translation rotation and initial squad placement");
 auto mainValues=Bones::Defaults();mainValues[0]=10;mainValues[4]=20;boneTarget.Set("0|@root",mainValues);for(int i=0;i<10&&pose.pins;++i){ApplyPose();ApplyBoneLayer();}relative=PoseMath::Rotate(PoseMath::Inverse(root.rotation),Handshake::Sub(targetRoot.position,root.position));Check(pose.pins&&PoseMath::SamePosition(relative,{.2f,.05f,.9f}),"live manager root offset carries partner scene without accumulation"); pose.clipPaused=true;auto frozenTime=pose.clipTime;rootValues[1]=83;boneTarget.Set("1|@root",rootValues);for(int i=0;i<10;++i){ApplyPose();ApplyBoneLayer();}auto position83=targetRoot.position;rootValues[1]=89;boneTarget.Set("1|@root",rootValues);for(int i=0;i<80;++i){ApplyPose();ApplyBoneLayer();}auto deltaY=PoseMath::Rotate(PoseMath::Inverse(root.rotation),Handshake::Sub(targetRoot.position,position83));Check(pose.pins&&pose.clipTime==frozenTime&&PoseMath::SamePosition(deltaY,{0,.06f,0}),"paused root Y 83 to 89 gives exactly six centimeters without accumulation");
 Bones::Settings wideSettings;auto wide=Bones::Defaults();wide[0]=-200;wide[2]=200;Check(wideSettings.Set("1|@root",wide),"root X Z accepts doubled range");Bones::Settings wideRead;Check(wideRead.Read(wideSettings.Encode()),"expanded root range survives export import");wide[1]=101;Check(!wideSettings.Set("1|@root",wide),"root Y retains old range");wide[1]=0;wide[0]=-201;Check(!wideSettings.Set("1|@root",wide),"root X still validates expanded boundary");auto savedMainValues=mainValues;mainValues[1]=58;boneTarget.Set("0|@root",mainValues);ApplyPose();ApplyBoneLayer();auto mainAt58=root.position,partnerAt58=targetRoot.position;mainValues[1]=60;boneTarget.Set("0|@root",mainValues);for(int i=0;i<80;++i){ApplyPose();ApplyBoneLayer();}Check(std::abs(root.position.y-mainAt58.y-.02f)<.00002f&&std::abs(targetRoot.position.y-partnerAt58.y-.02f)<.00002f,"manager Y 58 to 60 carries both actors two centimeters");boneTarget.Set("0|@root",savedMainValues);ApplyPose();ApplyBoneLayer();host=&transport;for(int step=830;step<=890;++step){auto command=Presets::Json{{"command","bone_set"},{"key","1|@root"},{"field",1},{"value",step*.1f},{"generation",boneGeneration}}.dump();Check(Message("drag",command.c_str())==BE_Result_Ok&&replyResult==BE_Result_Ok,"drag update accepted through real native transport");PumpPose();auto expected=SceneLayout::Build(pose.placement.anchor,pose.placement.anchorRotation,pose.partnerPlacement.anchor,pose.partnerPlacement.anchorRotation,boneTarget.Get("0|@root"),boneTarget.Get("1|@root"));Check(pose.pins&&PoseMath::SamePosition(targetRoot.position,expected.partnerPosition),"drag transport and full pump retain linear root position");}host=nullptr;
 host=&transport;Check(Message("pause","{\"command\":\"animation_pause\",\"paused\":false}")==BE_Result_Ok&&!pose.clipPaused&&replyBody.find("time")!=std::string::npos,"pause transport resumes source clock and returns frozen time");host=nullptr;
StopPose("scene B restore",true);Check(pins==0&&owners.empty()&&PoseMath::SamePosition(root.position,{-8,0,5})&&PoseMath::SamePosition(targetRoot.position,{-8,0,3})&&PoseMath::SameRotation(root.rotation,PoseMath::YawPitch(90,0)),"shared scene offset restores both roots and leases");
 boneTarget=Bones::Settings{};root.position=savedMainPosition;targetRoot.position=savedPartnerPosition;root.rotation=savedMainFacing;targetRoot.rotation=savedPartnerFacing;
 host=&transport;active=true;workflow.draft.animation="handshake";PanelExecute({InteractionPanel::Action::DraftMotion,0,0,"clip:absolute_test"});Check(workflow.draft.animation=="clip:absolute_test","native animation menu selects explicit animation rather than cycling");PanelExecute({InteractionPanel::Action::DraftMotion,0,0,"clip:missing"});Check(workflow.draft.animation=="clip:absolute_test","native menu rejects missing animation without altering selection");
 Check(Message("loop","{\"command\":\"calibration_loop\",\"enabled\":true}")==BE_Result_Ok&&calibrationLoop,"loop selection transport accepted");calibrationMode=true;Check(BeginPose(Mode::Custom),"loop preview starts");pose.started=GetTickCount64()-200000;for(int i=0;i<220&&pose.pins;++i)PumpPose();Check(pose.pins&&pose.loopCount>=1&&owners.size()==2,"loop keeps actors and calibration alive past clip end and ordinary timeout");pose.clipPaused=true;auto loopPauseTime=pose.clipTime;for(int i=0;i<10;++i)PumpPose();Check(pose.pins&&pose.clipTime==loopPauseTime,"loop pause preserves frame");pose.clipPaused=false;pose.started=GetTickCount64();Message("loop","{\"command\":\"calibration_loop\",\"enabled\":false}");for(int i=0;i<150&&pose.pins;++i)PumpPose();Check(!pose.pins&&pins==0&&owners.empty(),"disabling loop ends current cycle and restores both actors");host=nullptr;
 host=&transport;calibrationMode=true;Check(BeginPose(Mode::Custom),"timeline fixture starts");PanelExecute({InteractionPanel::Action::Seek,0,.75f});PumpPose();Check(pose.pins&&pose.clipPaused&&pose.scrubbing&&std::abs(pose.clipTime-.75f)<.00001f,"seek queues to gameplay and freezes frame");PanelExecute({InteractionPanel::Action::Step,-1});PumpPose();Check(std::abs(pose.clipTime-(.75f-1.f/30))<.00001f,"step moves one timeline frame");PanelExecute({InteractionPanel::Action::MarkOut});PanelExecute({InteractionPanel::Action::Seek,0,.25f});PumpPose();PanelExecute({InteractionPanel::Action::MarkIn});PanelExecute({InteractionPanel::Action::RangeLoop});for(int i=0;i<100&&pose.pins;++i)PumpPose();Check(pose.pins&&pose.rangeLoop&&pose.clipTime>=pose.rangeStart&&pose.clipTime<pose.rangeEnd,"range loop remains within marked interval");PanelExecute({InteractionPanel::Action::Seek,0,100.f});PumpPose();Check(pose.pins&&pose.clipPaused&&pose.clipTime==pose.clip->duration,"scrub exact last frame without ending preview");auto countBeforeSave=animationLibrary.size();PanelExecute({InteractionPanel::Action::SliceSave,0,0,"named saved slice"});Check(animationLibrary.size()==countBeforeSave+1,"saving named slice adds one library item without external file path");auto savedSlice=animationOrder.back();Check(animationLibrary.at(savedSlice)->name=="named saved slice","saving preserves user entered clip name");auto oldDraft=workflow.draft.animation;workflow.draft.animation=oldDraft;auto exportedPath=std::filesystem::absolute("runtime-animation-export-test.json");PanelExecute({InteractionPanel::Action::ExportAnimation,0,0,exportedPath.string()});std::ifstream exportedFile(exportedPath);ImportedAnimation::Clip exportedClip;Check(exportedFile.good()&&exportedClip.Read(Presets::Json::parse(exportedFile))&&exportedClip.name==pose.clip->name+" · 片段"&&std::abs(exportedClip.duration-(pose.rangeEnd-pose.rangeStart))<.0001f&&animationLibrary.size()==countBeforeSave+1,"export selected saved slice roundtrips without duplicating library");exportedFile.close();std::filesystem::remove(exportedPath);workflow.draft.animation=oldDraft;StopPose("timeline restore",true);calibrationMode=false;host=nullptr;
 Object armTwist{"Bip001_RUpArmTwist",&otherUpper},armTwist1{"Bip001_RUpArmTwist1",&armTwist};armTwist.children={&armTwist1};otherUpper.children.push_back(&armTwist);otherUpper.rotation={};Check(BeginPose(Mode::Custom)&&pose.twists.size()==2,"FBX binds verified skinning twist branches without swapping arms");otherUpper.rotation=Handshake::Axis('x',120);for(int i=0;i<65&&pose.pins;++i)ApplyPose();Check(pose.pins&&PoseMath::SameRotation(PoseMath::Multiply(PoseMath::Inverse(targetRoot.rotation),World(&armTwist)),Handshake::Axis('x',120))&&PoseMath::SameRotation(PoseMath::Multiply(PoseMath::Inverse(targetRoot.rotation),World(&armTwist1)),Handshake::Axis('x',120)),"helpers inherit upper arm without guessed counter twist");StopPose("twist restore",true);Check(PoseMath::SameRotation(armTwist.rotation,{})&&PoseMath::SameRotation(armTwist1.rotation,{})&&pins==0&&owners.empty(),"twist helpers restore their own writes");
 otherUpper.rotation={};Check(BeginPose(Mode::Custom),"twist failure fixture starts");otherUpper.rotation=Handshake::Axis('x',120);failedArm=&armTwist1;for(int i=0;i<65&&pose.pins;++i)ApplyPose();failedArm=nullptr;Check(!pose.pins&&pins==0&&owners.empty()&&PoseMath::SameRotation(armTwist.rotation,{}),"twist setter failure rolls back preceding helper and both actor leases");otherUpper.children.pop_back();otherUpper.rotation={};
 Object mainSkeletonRoot{"Bip001",&root};mainSkeletonRoot.position={0,.95f,0};root.children.push_back(&mainSkeletonRoot);auto heldMainPosition=mainSkeletonRoot.position;Object skeletonRoot{"Bip001",&targetRoot};skeletonRoot.position={0,.93f,0};skeletonRoot.rotation=Handshake::XYZ(0,5,0);targetRoot.children.push_back(&skeletonRoot);auto heldRootPosition=skeletonRoot.position;auto heldRootRotation=skeletonRoot.rotation;Check(BeginPose(Mode::Custom),"untracked FBX skeleton root binds stabilization");pose.clipPaused=true;pose.scrubbing=true;for(int i=0;i<80;++i){mainSkeletonRoot.position={0,i%2?.55f:1.5f,0};mainSkeletonRoot.rotation=Handshake::XYZ(35,0,0);skeletonRoot.position={0,i%2?.75f:1.2f,0};skeletonRoot.rotation=Handshake::XYZ(i%2?40.f:-30.f,0,0);ApplyPose();Check(PoseMath::SamePosition(mainSkeletonRoot.position,heldMainPosition)&&PoseMath::SameRotation(mainSkeletonRoot.rotation,{})&&PoseMath::SamePosition(skeletonRoot.position,heldRootPosition)&&PoseMath::SameRotation(skeletonRoot.rotation,heldRootRotation),"paused FBX ignores game root height and tilt overwrite");}StopPose("skeleton hold restore",true);Check(std::abs(skeletonRoot.position.y-.75f)<.00001f&&PoseMath::SameRotation(skeletonRoot.rotation,Handshake::XYZ(40,0,0))&&pins==0&&owners.empty(),"skeleton hold restores latest game pose and releases leases");skeletonRoot.position={.1f,1.35f,.2f};mainSkeletonRoot.position={.2f,1.4f,.3f};Check(BeginPose(Mode::Custom),"restart after game idle pose changes");pose.clipPaused=true;pose.scrubbing=true;ApplyPose();Check(PoseMath::SamePosition(skeletonRoot.position,heldRootPosition)&&PoseMath::SamePosition(mainSkeletonRoot.position,heldMainPosition),"restart reuses same skeleton reference instead of new idle pose");StopPose("cached reference restore",true);auto references=EncodeSkeletonReferences();skeletonReferences.clear();ReadSkeletonReferences(references);Check(skeletonReferences.contains("chr_0004_pelica"),"skeleton reference cache serializes and loads");mainSkeletonRoot.position={0,.55f,0};mainSkeletonRoot.rotation=Handshake::XYZ(35,0,0);root.children.pop_back();Check(std::abs(mainSkeletonRoot.position.y-.55f)<.00001f&&PoseMath::SameRotation(mainSkeletonRoot.rotation,Handshake::XYZ(35,0,0)),"manager skeleton root restores latest game pose");targetRoot.children.pop_back();
 // Idle translation on a rotation-only child and an untracked parent must not
 // change a replay. A separate authored position channel must remain active.
 Object idleParent{"Bip001_IdleParent",&targetRoot},rotationChild{"Bip001_RotationOnly",&idleParent};
 idleParent.position={.2f,.4f,.1f};idleParent.rotation=Handshake::XYZ(0,12,0);rotationChild.position={.1f,.25f,0};idleParent.children={&rotationChild};targetRoot.children.push_back(&idleParent);
 auto chainJson=absolute;chainJson["id"]="idle_chain_test";chainJson["actors"][0]["tracks"].push_back({{"bone","Bip001_RotationOnly"},{"keys",Presets::Json::array({{{"time",0},{"rotation",{0,0,0,1}}},{{"time",2},{"rotation",{0,0,0,1}}}})}});
 Check(ImportAnimation(chainJson),"idle-chain fixture imports");selectedClip="idle_chain_test";
 auto parentPosition=idleParent.position,childPosition=rotationChild.position;auto parentRotation=idleParent.rotation;
 Check(BeginPose(Mode::Custom),"idle-chain first playback");pose.clipPaused=true;pose.scrubbing=true;ApplyPose();StopPose("idle chain first",true);
 idleParent.position={3,4,5};idleParent.rotation=Handshake::XYZ(35,60,10);rotationChild.position={6,7,8};targetHead.position={2,3,4};
 Check(BeginPose(Mode::Custom),"idle-chain restart with different idle pose");pose.clipPaused=true;pose.scrubbing=true;ApplyPose();
 Check(PoseMath::SamePosition(idleParent.position,parentPosition)&&PoseMath::SameRotation(idleParent.rotation,parentRotation)&&PoseMath::SamePosition(rotationChild.position,childPosition),"replay stabilizes rotation-only translation and untracked ancestor pose");
 Check(PoseMath::SamePosition(targetHead.position,{0,.3f,0}),"authored FBX position channel survives idle stabilization");
 StopPose("idle chain restore",true);Check(PoseMath::SamePosition(idleParent.position,{3,4,5})&&PoseMath::SamePosition(rotationChild.position,{6,7,8})&&pins==0&&owners.empty(),"idle-chain stop restores game positions and releases ownership");
 targetRoot.children.pop_back();selectedClip="absolute_test";
 auto calibrationBonesBefore=boneTarget;auto calibrationGripBefore=gripTarget;auto calibrationCurrentBefore=gripCurrent;auto calibrationSlotBefore=selectedSlot;auto calibrationModelBefore=selectedModel;auto calibrationIdentityBefore=selectedIdentity;auto calibrationClipBefore=selectedClip;auto calibrationArmedBefore=armed;auto calibrationKeyBefore=keyDown;auto calibrationModeBefore=armedMode;auto calibrationDraftBefore=workflow.draft;partnerAnimationReuse=false;auto calibrationEntry=workflow.draft;calibrationEntry.enabled=true;calibrationEntry.controlled="chr_0003_endminf";calibrationEntry.animation="clip:absolute_test";calibrationEntry.target="chr_0005_chen";workflow.draft=calibrationEntry;auto sourceTargetName=targetGo.name;targetGo.name="chr_0005_chen_postmodel(Clone)#test";Check(PrepareCalibration(calibrationEntry)&&workflow.draft.target=="chr_0005_chen"&&selectedIdentity=="chr_0005_chen","experimental calibration keeps selected character instead of source binding");Check(BeginPose(Mode::Custom),"source-bound animation plays on another compatible partner");StopPose("cross-character calibration restore",true);Check(!PreparePreset(0),"disabled reuse requires saved partner to be present");targetGo.name=sourceTargetName;Check(PreparePreset(0)&&selectedIdentity=="chr_0004_pelica"&&BeginPose(Mode::Custom),"disabled reuse plays saved partner even when draft selects another character");StopPose("saved partner restore",true);targetGo.name="chr_0005_chen_postmodel(Clone)#test";partnerAnimationReuse=true;Check(PreparePreset(0)&&selectedIdentity=="chr_0005_chen"&&BeginPose(Mode::Custom),"experimental preset uses current selected partner without modifying stored slot");StopPose("cross-character preset restore",true);partnerAnimationReuse=false;Check(!PreparePreset(0),"turning reuse off requires saved partner instead of selected partner");auto storedPresetTarget=presetBank.slots[0].target;presetBank.slots[0].target="chr_0005_chen";Check(PreparePreset(0)&&BeginPose(Mode::Custom),"a preset calibrated on the selected character plays with reuse disabled even if its source binding differs");StopPose("same calibrated partner restore",true);presetBank.slots[0].target=storedPresetTarget;Check(AnimationBindingMismatch("clip:absolute_test","chr_0005_chen"),"calibration reports original binding mismatch");Check(!AnimationBindingMismatch("clip:absolute_test","chr_0004_pelica")&&!AnimationBindingMismatch("handshake","chr_0005_chen"),"matching and built-in animations do not show binding warning");Check(presetBank.slots[0].target=="chr_0004_pelica"&&animationLibrary.at("absolute_test")->targetCharacter=="chr_0004_pelica","experiment preserves saved preset and source binding for rollback");
 targetPresent=false;workflow.draft.target="chr_0005_chen";Check(!PrepareCalibration(calibrationEntry)&&workflow.draft.target=="chr_0005_chen"&&panelStatus=="角色生成接口不可用，請查看日誌","missing partner attempts generation and reports unavailable interface without changing selection");targetPresent=true;targetGo.name=sourceTargetName;armedMode=calibrationModeBefore;workflow.draft=calibrationDraftBefore;boneTarget=calibrationBonesBefore;gripTarget=calibrationGripBefore;gripCurrent=calibrationCurrentBefore;selectedSlot=calibrationSlotBefore;selectedModel=calibrationModelBefore;selectedIdentity=calibrationIdentityBefore;selectedClip=calibrationClipBefore;armed=calibrationArmedBefore;keyDown=calibrationKeyBefore;
 animationLibrary["absolute_test"]->targetCharacter="chr_other";Check(BeginPose(Mode::Custom),"experimental partner playback ignores source character binding");StopPose("experimental partner cleanup",true);
 ReferenceMatrix referenceMatrix{};referenceMatrix.m[12]=2;referenceMatrix.m[13]=3;auto matrixData=MatrixJson(referenceMatrix);Check(matrixData[0][3]==2&&matrixData[1][3]==3,"Unity column-major matrix exports explicit JSON rows");Check(QuoteArgument(L"a b\\")==L"\"a b\\\\\"","Blender argument quoting preserves spaces and trailing backslash");
 auto femaleName=go.name;lastControlled="chr_0003_endminf";workflow.draft.controlled="chr_0003_endminf";auto sexOffset=Bones::Defaults();sexOffset[1]=30;boneTarget.Set("0|@root",sexOffset);workflow.ready=true;go.name="chr_0002_endminm_postmodel(Clone)#test";DetectAdministrator();Check(lastControlled=="chr_0002_endminm"&&workflow.draft.controlled==lastControlled&&!workflow.ready&&boneTarget.Get("0|@root")==Bones::Defaults(),"male detection updates draft clears controlled calibration and invalidates prepared state");Check(BeginPose(),"male administrator can bind runtime pose");StopPose("male restore",true);workflow.draft.animation="head";workflow.draft.target="chr_0004_pelica";Check(workflow.Prepare(),"male calibration prepares");Presets::Entry maleEntry;Check(Workflow::Import(Workflow::Export(workflow.prepared),maleEntry)&&maleEntry.controlled=="chr_0002_endminm","male calibration JSON roundtrip keeps identity");Presets::Bank maleBank;Check(workflow.Apply(maleBank,2),"male prepared calibration saves to preset");Presets::Bank maleRead;Check(maleRead.Read(maleBank.Encode())&&maleRead.slots[2].controlled=="chr_0002_endminm","male preset bank roundtrip");auto femaleEntry=maleEntry;femaleEntry.controlled="chr_0003_endminf";Check(!PrepareEntry(femaleEntry)&&PrepareEntry(maleEntry),"wrong sex preset rejected and matching male accepted");go.name=femaleName;DetectAdministrator();Check(workflow.draft.controlled=="chr_0003_endminf"&&!workflow.ready&&maleRead.slots[2].controlled=="chr_0002_endminm","return to female updates draft without rewriting saved male presets");
 ExternalModels::Part hornProfile;hornProfile.id="test-horn";hornProfile.name="角";hornProfile.backend="unity_transform";hornProfile.character="chr_0003_endminf";hornProfile.bone="CustomHorn";externalParts={hornProfile};lastControlled="chr_0003_endminf";
 Object customHorn{"CustomHorn",&root};root.children.push_back(&customHorn);{Pins scanPins;std::vector<Pose::FullBone> scanned;Check(WalkBones(&root,0,scanPins,scanned),"external skeleton scan succeeds");auto horn=std::find_if(scanned.begin(),scanned.end(),[](auto& b){return b.info.name=="CustomHorn";});Check(horn!=scanned.end()&&horn->info.group=="模型骨架","registered external transform outside Bip001 is scanned as model skeleton");}
 root.children.pop_back();externalParts.clear();Check(pins==0&&owners.empty(),"external scan releases pins");
 Check(ConnectionFailure(BE_Result_Conflict,"CameraManager.TailLateTick").find("重啟遊戲")!=std::string::npos,"exclusive camera conflict explains restart recovery");
 Check(ConnectionFailure(BE_Result_NotReady,"runtime").find("尚未就緒")!=std::string::npos,"runtime not ready is distinct from hook conflict");
 auto resetFile=std::filesystem::temp_directory_path()/("bem-mod-reset-"+std::to_string(GetTickCount64())+".ini");{std::ofstream out(resetFile);out<<"[Constants]\nglobal persist $shape = 0.25\n";}auto originalScan=efmiScan;efmiScan.mods={EfmiBridge::Parse(resetFile,EfmiBridge::ReadFile(resetFile),resetFile.parent_path())};efmiScan.mods[0].controls[0].value=.75f;Check(ResetExternalMod(EfmiBridge::Utf8(resetFile))&&efmiScan.mods[0].controls[0].value==.25f&&efmiScan.mods[0].controls[0].dirty,"mod-wide reset restores original INI declared defaults and marks write pending");Check(!ResetExternalMod("missing-file"),"mod-wide reset rejects unknown mod");efmiScan=originalScan;std::filesystem::remove(resetFile);

 // Support settings survive export/import and old settings remain unlocked.
 for(auto mode:Support::Modes){Presets::Entry e;e.enabled=true;e.support=mode;Presets::Entry read;Check(Workflow::Import(Workflow::Export(e),read)&&read.support==mode,"support calibration JSON roundtrip");Workflow::State state;state.draft=e;Presets::Bank slots,loaded;Check(state.Prepare()&&state.Apply(slots,4)&&loaded.Read(slots.Encode())&&loaded.slots[4].support==mode,"support preset save and reload");}
 {Presets::Entry read;auto old=Workflow::Export(Presets::Entry{});old["setting"].erase("support_mode");Check(Workflow::Import(old,read)&&read.support=="none","legacy calibration defaults to no support");old["setting"]["support_mode"]="both_feet";Check(Workflow::Import(old,read)&&read.support=="none","retired both feet setting migrates to no support");old["setting"]["support_mode"]="bad";Check(!Workflow::Import(old,read),"invalid support mode rejected");}
 animationLibrary["absolute_test"]->targetCharacter="chr_0004_pelica";animationLibrary["absolute_test"]->managerAction="none";selectedClip="absolute_test";boneTarget=Bones::Settings{};calibrationMode=true;restoreRequested=false;armed=false;
 Object legsPelvis{"Bip001_Pelvis",&targetRoot,{}, {},{0,1,0}};
 Object leftThigh{"Bip001_L_Thigh",&legsPelvis,{}, {},{-.12f,0,0}},leftCalf{"Bip001_L_Calf",&leftThigh,{}, {},{0,-.45f,.04f}},leftFoot{"Bip001_L_Foot",&leftCalf,{}, {},{0,-.45f,-.04f}};
 Object rightThigh{"Bip001_R_Thigh",&legsPelvis,{}, {},{.12f,0,0}},rightCalf{"Bip001_R_Calf",&rightThigh,{}, {},{0,-.45f,.04f}},rightFoot{"Bip001_R_Foot",&rightCalf,{}, {},{0,-.45f,-.04f}};
 for(auto o:{&legsPelvis,&leftThigh,&leftCalf,&leftFoot,&rightThigh,&rightCalf,&rightFoot})o->hierarchical=true;
 legsPelvis.children={&leftThigh,&rightThigh};leftThigh.children={&leftCalf};leftCalf.children={&leftFoot};rightThigh.children={&rightCalf};rightCalf.children={&rightFoot};targetRoot.children.push_back(&legsPelvis);
 {
  Object toe{"Bip001_L_Toe0",&leftFoot};
  toe.rotation=Handshake::XYZ(0,0,-85);
  leftFoot.children.push_back(&toe);
  auto clip=absolute;
  auto& tracks=clip["actors"][0]["tracks"];
  tracks=Presets::Json::array();
  auto add=[&](const char* name,float start,float end){
   auto key=[](float time,float degrees){
    auto q=Handshake::XYZ(0,0,degrees);
    return Presets::Json{{"time",time},{"rotation",{q.x,q.y,q.z,q.w}}};
   };
   tracks.push_back({{"bone",name},{"keys",Presets::Json::array({key(0,start),key(2,end)})}});
  };
  add("Bip001_L_Foot",-40,-50);
  add("Bip001_L_Toe0",-35,-35);
  auto initial=toe.rotation;
  for(bool animated:{false,true}){
   clip["id"]=animated?"eai_vmd_animated_foot":"eai_vmd_legacy_foot";
   if(animated){
    const auto neutral=Handshake::XYZ(0,0,-35),bent=Handshake::XYZ(0,0,-25);
    tracks[1]["toe_neutral"]={neutral.x,neutral.y,neutral.z,neutral.w};
    tracks[1]["keys"][1]["rotation"]={bent.x,bent.y,bent.z,bent.w};
   }
   Check(ImportAnimation(clip),"VMD shoe test imports");
   selectedClip=clip["id"].get<std::string>();
   Check(BeginPose(Mode::Custom),"VMD shoe test binds");
   pose.clipPaused=true;pose.scrubbing=true;pose.clipTime=1;
   ApplyPose(0);
   Check(PoseMath::SameRotation(leftFoot.rotation,Handshake::XYZ(0,0,-45)),"ankle follows the unmodified clip");
   Check(PoseMath::SameRotation(toe.rotation,Handshake::XYZ(0,0,animated?-80:-85)),"toe preserves the shoe shape plus authored flexion");
   StopPose("shoe test restore",true);
   Check(PoseMath::SameRotation(toe.rotation,initial)&&PoseMath::SameRotation(leftFoot.rotation,{}),"shoe restores after stop");
  }
  leftFoot.children.clear();
 }
 auto supportRootBefore=targetRoot.position;auto supportClip=absolute;supportClip["id"]="support_test";supportClip["actors"][0]["tracks"]=Presets::Json::array();
 for(auto name:{"Bip001_L_Thigh","Bip001_L_Calf","Bip001_R_Thigh","Bip001_R_Calf"}){auto q=Handshake::XYZ(std::string(name).ends_with("Calf")?-45.f:std::string(name).find("_L_")!=std::string::npos?30.f:20.f,0,0);supportClip["actors"][0]["tracks"].push_back({{"bone",name},{"keys",Presets::Json::array({{{"time",0},{"rotation",{q.x,q.y,q.z,q.w}}},{{"time",2},{"rotation",{q.x,q.y,q.z,q.w}}}})}});}
 Check(ImportAnimation(supportClip),"support clip imports");selectedClip="support_test";
 for(auto mode:Support::Modes){supportTarget=mode;leftThigh.rotation=leftCalf.rotation=rightThigh.rotation=rightCalf.rotation={};Check(BeginPose(Mode::Custom),"support mode binds named partner bones");pose.clipPaused=true;pose.scrubbing=true;ApplyPose(0);ApplyBoneLayer();Check(ApplySupport(),"support mode first solve");auto supportFirst=targetRoot.position;
  auto scene=SceneLayout::Build(pose.placement.anchor,pose.placement.anchorRotation,pose.partnerPlacement.anchor,pose.partnerPlacement.anchorRotation,boneTarget.Get("0|@root"),boneTarget.Get("1|@root"));
  for(int tick=0;tick<120&&pose.pins;++tick){Check(RemoveBoneLayer(true),"support layer reverses previous IK before clip evaluation");ApplyPose(0);ApplyBoneLayer();Check(ApplySupport(),"support repeats without accumulation");}
  Check(PoseMath::SamePosition(targetRoot.position,supportFirst),"support root compensation does not accumulate");
  for(int i=0;i<pose.support.count;++i){auto expected=Handshake::Add(scene.partnerPosition,PoseMath::Rotate(scene.partnerRotation,pose.support.legs[i].anchor));Check(Handshake::Length(Handshake::Sub(WorldPosition(static_cast<Object*>(pose.support.legs[i].point)),expected))<.001f,"selected support contact stays fixed within one millimeter");}
  if(std::string(mode)!="none"){auto values=Bones::Defaults();values[3]=15;boneTarget.Set("1|@root",values);Check(RemoveBoneLayer(true),"support restores before root rotation calibration");ApplyPose(0);ApplyBoneLayer();Check(ApplySupport(),"single support handles pivot rotation");auto expected=Handshake::Add(scene.partnerPosition,PoseMath::Rotate(scene.partnerRotation,pose.support.legs[0].anchor));Check(Handshake::Length(Handshake::Sub(WorldPosition(static_cast<Object*>(pose.support.legs[0].point)),expected))<.001f,"root rotation pivots around stationary support point");boneTarget=Bones::Settings{};}
  StopPose("support restore test",true);Check(PoseMath::SamePosition(targetRoot.position,supportRootBefore)&&PoseMath::SameRotation(leftThigh.rotation,{})&&PoseMath::SameRotation(rightCalf.rotation,{})&&pins==0&&owners.empty(),"support stop restores root and pre-animation legs and releases leases");
 }
 calibrationMode=true;supportTarget="left_foot";Check(BeginPose(Mode::Custom),"support starts for timeline and live mode switching");pose.clipPaused=true;pose.scrubbing=true;PumpPose(0);Check(pose.pins&&pose.support.mode=="left_foot","gameplay pipeline applies support after bone offsets");auto lockedFoot=WorldPosition(&leftFoot);pendingSeek=.8f;PumpPose(0);Check(pose.pins&&pose.clipPaused&&std::abs(pose.clipTime-.8f)<.00001f&&Handshake::Length(Handshake::Sub(WorldPosition(&leftFoot),lockedFoot))<.001f,"timeline seek preserves support contact");supportTarget="none";PumpPose(0);Check(pose.pins&&pose.support.mode=="none"&&pose.support.count==0,"switching support off removes prior IK writes");StopPose("support seek restore",true);Check(pins==0&&owners.empty()&&PoseMath::SamePosition(targetRoot.position,supportRootBefore),"support timeline stop restores scene");
 supportTarget="left_foot";leftCalf.children.clear();Check(!BeginPose(Mode::Custom)&&pins==0&&owners.empty(),"missing support bone refuses playback before leases");leftCalf.children={&leftFoot};
 supportTarget="left_foot";Check(BeginPose(Mode::Custom),"support starts for setter failure");pose.clipPaused=true;pose.scrubbing=true;ApplyPose(0);failTargetPlacement=true;Check(!ApplySupport(),"support root setter failure reported");failTargetPlacement=false;StopPose("support partial failure",true);Check(pins==0&&owners.empty()&&PoseMath::SameRotation(leftThigh.rotation,{}),"partial support writes restore and release leases");
 supportTarget="none";targetRoot.children.pop_back();DeleteAnimation("support_test");selectedClip="absolute_test";
 std::erase_if(animationOrder,[](auto& key){return !animationLibrary.contains(key);});
 {BE_ThirdPartyHostV1 supportHost{};supportHost.reply=Reply;host=&supportHost;active=true;workflow.draft.support="none";workflow.ready=true;PanelExecute({InteractionPanel::Action::SupportMode,0,0,"left_knee"});Check(supportTarget=="left_knee"&&workflow.draft.support=="left_knee"&&!workflow.ready&&PanelRead().supportMode=="left_knee","native support selection invalidates prepared settings and updates snapshot");Message("support-web","{\"command\":\"support_set\",\"mode\":\"right_foot\"}");Check(replyResult==BE_Result_Ok&&supportTarget=="right_foot","web support selection updates runtime setting");Message("support-invalid","{\"command\":\"support_set\",\"mode\":\"wrong\"}");Check(replyResult==BE_Result_InvalidArgument&&supportTarget=="right_foot","invalid live support selection does not replace setting");host=nullptr;active=false;supportTarget="none";}

 pendingSelectionStop=false;pendingPreview=false;pendingTimeline=false;pendingSeek.reset();supportTarget="none";boneTarget=Bones::Settings{};workflow.draft.animation="clip:absolute_test";SelectCalibrationAnimation();auto info=TimelineJson();Check(info["duration"]==animationLibrary.at("absolute_test")->duration&&info["paused"]==true&&info["active"]==false&&info["time"]==0,"selection exposes correct paused metadata before playback");Check(TimelineAction(InteractionPanel::Action::Seek,0,.4f)&&std::abs(timelineDraft.time-.4f)<.00001f&&calibrationMode,"timeline action automatically enters calibration and stores seek before live preview");pendingSelectionStop=false;pendingPreview=false;pendingTimeline=false;

 auto previousHook=hook;hook=1;workflow.draft.controlled="chr_0003_endminf";workflow.draft.target="chr_0004_pelica";workflow.draft.enabled=true;workflow.draft.support="none";SelectCalibrationAnimation();PumpCalibrationPreview();Check(SelectedTimelineActive()&&pose.clipPaused&&pose.scrubbing&&pose.clipTime==0,"selection creates live first-frame paused preview on gameplay callback");if(pose.pins){TimelineAction(InteractionPanel::Action::Seek,0,.4f);PumpPose(0);Check(std::abs(pose.clipTime-.4f)<.00001f,"selected preview seeks immediately while paused");SelectCalibrationAnimation();PumpCalibrationPreview();Check(SelectedTimelineActive()&&pose.clipPaused&&pose.clipTime==0,"reselect resets old preview clock to zero");StopPose("selection test restore",true);}hook=previousHook;pendingPreview=false;pendingSelectionStop=false;pendingTimeline=false;
 auto folder=std::filesystem::temp_directory_path()/"interaction-blender-path-test";std::filesystem::create_directories(folder/"Blender 4.5");{std::ofstream exe(folder/"Blender 4.5"/"blender.exe");exe<<"test";}Check(BlenderInFolder(folder)==folder/"Blender 4.5"/"blender.exe","folder picker resolves Blender installation child folder");auto savedBlenderChoice=blenderFolder;blenderFolder=folder.string();Check(BlenderDisplayFolder()==(folder/"Blender 4.5").string(),"panel displays resolved Blender child directory");blenderFolder=savedBlenderChoice;Check(BlenderInFolder(folder/"missing").empty(),"invalid Blender folder is rejected");std::filesystem::remove_all(folder);
 auto importFolder=std::filesystem::temp_directory_path()/"eai-vmd-queue-test";std::filesystem::create_directories(importFolder);
 for(auto name:{"motion.VMD","motion.fbx"}){std::ofstream file(importFolder/name);file<<"queue fixture";}
 auto importHook=hook;hook=1;
 Check(QueueFbxImport((importFolder/"motion.VMD").string())&&fbxJob.mmd,"VMD queues directly with built-in skeleton and case-insensitive format detection");
 Check(!QueueFbxImport((importFolder/"motion.fbx").string())&&fbxJob.mmd,"concurrent import cannot change queued source format");CancelFbxImport();
 Check(QueueFbxImport((importFolder/"motion.fbx").string())&&!fbxJob.mmd,"FBX retains its original converter after VMD cancellation");CancelFbxImport();lastControlled="chr_0003_endminf";Check(QueueFbxImport((importFolder/"motion.VMD").string(),true)&&fbxJob.actor==0&&fbxJob.target==lastControlled&&fbxJob.managerAction=="none","controlled import captures actor and current Endministrator binding");CancelFbxImport();hook=importHook;std::filesystem::remove_all(importFolder);

 // Controlled clips are separate assets; clocks, ranges and restoration must
 // remain independent while both roots share the calibrated scene.
 auto mainJson=absolute;mainJson["id"]="controlled_test";mainJson["name"]="controlled test";mainJson["target_character"]="chr_0003_endminf";mainJson["actors"][0]["role"]="controlled";mainJson["actors"][0]["tracks"][0]["keys"][0]["rotation"]={0,0,0,1};mainJson["actors"][0]["tracks"][0]["keys"][1]["rotation"]={0,.5f,0,.8660254f};
 ImportedAnimation::Clip mainParsed;Check(mainParsed.Read(mainJson)&&mainParsed.targetActor==0,"controlled v2 clip accepts administrator binding");auto badMain=mainJson;badMain["manager_action"]="standing";Check(!mainParsed.Read(badMain),"controlled source rejects overlapping procedural manager layer");
 Check(ImportAnimation(mainJson),"controlled clip imports into library");
 {auto beforeDraft=Workflow::EntryJson(workflow.draft);auto beforePreview=pendingPreview;auto beforePins=pose.pins.get();auto partnerImport=absolute;partnerImport["id"]="library_only_partner";auto mainImport=mainJson;mainImport["id"]="library_only_main";
 Check(ImportAnimation(partnerImport)&&ImportAnimation(mainImport)&&animationLibrary.contains("library_only_partner")&&animationLibrary.contains("library_only_main"),"consecutive partner/main imports add both library entries");
 Check(Workflow::EntryJson(workflow.draft)==beforeDraft&&pendingPreview==beforePreview&&pose.pins.get()==beforePins,"library imports preserve selection and do not queue preview or acquire skeleton control");}
 workflow.draft=Presets::Entry{};workflow.draft.enabled=true;workflow.draft.animation="clip:absolute_test";workflow.draft.controlledAnimation="clip:controlled_test";workflow.draft.controlledPose="imported";workflow.draft.controlledSupport="none";controlledSupport="none";supportTarget="none";boneTarget=Bones::Settings{};gripTarget=Grip::Settings{};calibrationLoop=controlledLoop=false;timelineDraft={};mainTimelineDraft={};pendingSelectionStop=false;pendingPreview=false;pendingMainSeek.reset();pendingSeek.reset();hook=1;restoreRequested=false;
 auto mainBefore=head.rotation,partnerBefore=targetHead.rotation;
 SelectCalibrationAnimation(true);PumpCalibrationPreview();Check(pose.pins&&pose.controlledClip&&pose.mainPaused&&pose.clipPaused&&SelectedTimelineActive(true)&&SelectedTimelineActive(),"main selection binds both clips with independent paused clocks");
 TimelineAction(InteractionPanel::Action::Seek,0,.8f,true);PumpPose(0);Check(pose.pins&&std::abs(pose.mainTime-.8f)<.00001f&&pose.clipTime==0,"main seek changes only main clock");
 TimelineAction(InteractionPanel::Action::Seek,0,.3f);PumpPose(0);Check(pose.pins&&std::abs(pose.clipTime-.3f)<.00001f&&std::abs(pose.mainTime-.8f)<.00001f,"partner seek leaves main clock untouched");
 TimelineAction(InteractionPanel::Action::Pause,0,0,true);PumpPose(.03f);Check(pose.pins&&pose.mainTime>.8f&&std::abs(pose.clipTime-.3f)<.00001f,"main resume advances while partner stays paused");
 auto pausedMain=pose.mainTime;TimelineAction(InteractionPanel::Action::Pause,0,0,true);TimelineAction(InteractionPanel::Action::Pause);PumpPose(.03f);Check(pose.pins&&pose.mainTime==pausedMain&&pose.clipTime>.3f,"partner resume advances while main stays paused");
 TimelineAction(InteractionPanel::Action::Seek,0,.2f,true);PumpPose(0);TimelineAction(InteractionPanel::Action::MarkIn,0,0,true);TimelineAction(InteractionPanel::Action::Seek,0,.6f,true);PumpPose(0);TimelineAction(InteractionPanel::Action::MarkOut,0,0,true);TimelineAction(InteractionPanel::Action::RangeLoop,0,0,true);TimelineAction(InteractionPanel::Action::TimelinePlay,0,0,true);for(int i=0;i<40&&pose.pins;++i)PumpPose(.03f);Check(pose.pins&&pose.mainTime>=.2f&&pose.mainTime<.6f&&pose.rangeStart==0&&pose.rangeEnd==2,"main range loop does not modify partner range");
 {BE_ThirdPartyHostV1 mainHost{};mainHost.reply=Reply;host=&mainHost;active=true;auto beforePartnerClock=pose.clipTime;Message("main-timeline","{\"command\":\"timeline_action\",\"actor\":\"controlled\",\"action\":\"seek\",\"time\":0.4}");auto reply=Presets::Json::parse(replyBody);Check(replyResult==BE_Result_Ok&&reply["timeline"]["id"]=="absolute_test"&&reply["controlled_timeline"]["id"]=="controlled_test","main web timeline reply preserves partner/main channel identity");PumpPose(0);Check(std::abs(pose.mainTime-.4f)<.00001f&&pose.clipTime==beforePartnerClock,"main web seek targets main only");PanelExecute({InteractionPanel::Action::MainStep,1});PumpPose(0);Check(std::abs(pose.mainTime-(.4f+1.f/30))<.00001f&&pose.clipTime==beforePartnerClock,"native main frame action routes to main clock");host=nullptr;active=false;}
 auto mainSlice=ImportedAnimation::Slice(*pose.controlledClip,.2f,.6f,"controlled_slice","main slice");ImportedAnimation::Clip mainSliceParsed;Check(mainSliceParsed.Read(mainSlice)&&mainSliceParsed.targetActor==0&&mainSliceParsed.targetCharacter=="chr_0003_endminf","main slice preserves role and target binding");
 auto partnerClock=pose.clipTime;StopAnimationActor(0);PumpPose(.03f);Check(pose.pins&&pose.mainStopped&&!pose.partnerStopped&&pose.clipTime>partnerClock&&PoseMath::SameRotation(head.rotation,mainBefore),"stopping main restores only its overrides while partner continues");
 auto partnerRestartClock=pose.clipTime;QueueCalibrationPreview(false,true);PumpCalibrationPreview();Check(pose.pins&&!pose.mainStopped&&std::abs(pose.clipTime-partnerRestartClock)<.00001f&&!pose.mainPaused,"restarting main preserves partner timeline");
 StopAnimationActor(1);PumpPose(.03f);Check(pose.pins&&pose.partnerStopped&&!pose.mainStopped&&PoseMath::SameRotation(targetHead.rotation,partnerBefore),"stopping partner restores only partner while main continues");StopAnimationActor(0);Check(!pose.pins&&pins==0&&owners.empty(),"stopping both restores scene and releases all resources");
 Check(PrepareCalibration(workflow.draft)&&BeginPose(armedMode),"sync regression begins a fresh dual preview");
 pose.mainStart=pose.rangeStart=0;pose.mainEnd=pose.rangeEnd=2;pose.mainRangeLoop=pose.rangeLoop=false;
 syncAnimations=true;
 TimelineAction(InteractionPanel::Action::Seek,0,.4f,true);PumpPose(0);Check(std::abs(pose.mainTime-.4f)<1e-5f&&std::abs(pose.clipTime-.4f)<1e-5f&&pose.mainPaused&&pose.clipPaused,"synchronized seek targets both clocks and pauses both");
 TimelineAction(InteractionPanel::Action::Step,1,0,false);PumpPose(0);Check(std::abs(pose.mainTime-pose.clipTime)<1e-5f,"partner synchronized step updates main clock");
 TimelineAction(InteractionPanel::Action::MarkIn,0,0,true);Check(std::abs(pose.mainStart-pose.rangeStart)<1e-5f,"synchronized mark-in updates both ranges");
 TimelineAction(InteractionPanel::Action::Seek,0,.8f,false);PumpPose(0);TimelineAction(InteractionPanel::Action::MarkOut,0,0,false);Check(std::abs(pose.mainEnd-pose.rangeEnd)<1e-5f,"synchronized mark-out updates both ranges");
 TimelineAction(InteractionPanel::Action::TimelinePlay,0,0,true);PumpPose(.03f);Check(!pose.mainPaused&&!pose.clipPaused&&std::abs(pose.mainTime-pose.clipTime)<1e-5f,"synchronized play remains running for both actors after deferred seek is applied");
 TimelineAction(InteractionPanel::Action::Pause,0,0,false);PumpPose(0);Check(pose.mainPaused&&pose.clipPaused,"synchronized pause pauses both actors");TimelineAction(InteractionPanel::Action::Pause,0,0,false);PumpPose(.03f);Check(!pose.mainPaused&&!pose.clipPaused&&std::abs(pose.mainTime-pose.clipTime)<1e-5f,"partner toggle resumes both actors after gameplay tick");TimelineAction(InteractionPanel::Action::Pause,0,0,true);PumpPose(0);Check(pose.mainPaused&&pose.clipPaused,"main toggle pauses both actors after gameplay tick");TimelineAction(InteractionPanel::Action::Pause,0,0,true);PumpPose(.03f);Check(!pose.mainPaused&&!pose.clipPaused&&std::abs(pose.mainTime-pose.clipTime)<1e-5f,"main toggle resumes both actors after gameplay tick");
 QueueCalibrationStop(true);Check(pendingMainStop&&pendingPartnerStop,"synchronized stop queues both actors");PumpPose(0);Check(!pose.pins,"synchronized stop restores both actors and releases scene");
 {BE_ThirdPartyHostV1 syncHost{};host=&syncHost;active=true;PanelExecute({InteractionPanel::Action::SyncAnimations});active=false;host=nullptr;}Check(!syncAnimations,"shared sync control toggles off");

 auto wrongMainEntry=workflow.draft;auto mainTargetBefore=selectedControlledClip;wrongMainEntry.controlledAnimation="clip:missing";Check(!PrepareEntry(wrongMainEntry)&&selectedControlledClip==mainTargetBefore,"missing main source does not mutate active selection");animationLibrary.at("controlled_test")->targetCharacter="chr_0002_endminm";Check(!PrepareEntry(workflow.draft),"female controller rejects male-bound animation");animationLibrary.at("controlled_test")->targetCharacter="chr_0003_endminf";
 workflow.draft.controlledSupport="left_knee";workflow.draft.support="right_foot";Check(workflow.Prepare(),"dual actor configuration prepares");Presets::Entry dualRoundtrip;Check(Workflow::Import(Workflow::Export(workflow.prepared),dualRoundtrip)&&dualRoundtrip.controlledAnimation=="clip:controlled_test"&&dualRoundtrip.controlledPose=="imported"&&dualRoundtrip.controlledSupport=="left_knee"&&dualRoundtrip.support=="right_foot","dual role animation and supports survive parameter JSON roundtrip");Presets::Bank dualBank;Check(workflow.Apply(dualBank,4),"dual actor configuration saves to shortcut");Presets::Bank dualRead;Check(dualRead.Read(dualBank.Encode())&&dualRead.slots[4].controlledAnimation=="clip:controlled_test","shortcut bank preserves main animation");auto oldBank=dualBank.Encode();for(auto& slot:oldBank["slots"]){slot.erase("controlled_animation");slot.erase("controlled_pose");slot.erase("controlled_support");}Check(dualRead.Read(oldBank)&&dualRead.slots[4].controlledPose=="inherit","previous versions retain imported clip manager presets by default");
 // Main support must use the main lease and actual main skeleton.
 {Object mainFoot{"Bip001_L_Foot"};mainFoot.parent=&root;mainFoot.hierarchical=true;mainFoot.position={.1f,0,0};root.children.push_back(&mainFoot);workflow.draft.support="none";workflow.draft.controlledSupport="left_foot";Check(PrepareCalibration(workflow.draft)&&BeginPose(armedMode)&&pose.mainSupport.mode=="left_foot"&&ApplySupport(0),"controlled support binds actor zero bones and uses its own lease");StopPose("main support restore",true);root.children.pop_back();}
 workflow.draft.controlledSupport="none";workflow.draft.animation="standing";Check(PrepareCalibration(workflow.draft)&&BeginPose(armedMode)&&pose.controlledClip,"controlled-only custom motion starts without a partner imported asset");StopAnimationActor(0);Check(!pose.pins&&pins==0&&owners.empty(),"stopping the sole controlled motion restores the complete preview");
 hook=importHook;selectedControlledClip.clear();controlledPose="inherit";controlledSupport="none";pendingPreview=false;pendingSelectionStop=false;
 // Exercise input gates and camera lifecycle through the real module logic.
 cameraInputHooks[0].next=reinterpret_cast<void*>(&InputBool);FreeCameraInput::blocked=false;inputCalls=0;
 Check(CameraGate<0>::BoolInstance(nullptr,87,nullptr)&&inputCalls==1,"game key reads forward before camera mode");
 FreeCameraInput::toggleRequests=1;Check(!CameraGate<0>::BoolInstance(nullptr,87,nullptr)&&inputCalls==1,"toggle key is quarantined before the camera-tail activation callback");FreeCameraInput::toggleRequests=0;
 FreeCameraInput::blocked=true;Check(!CameraGate<0>::BoolInstance(nullptr,87,nullptr)&&inputCalls==1,"camera mode suppresses game key reads without forwarding");
 cameraInputHooks[0].next=reinterpret_cast<void*>(&InputAxis);Check(CameraGate<0>::AxisInstance(nullptr,0,nullptr)==0&&inputCalls==1,"camera mode zeroes game movement axes");
 cameraInputHooks[0].next=reinterpret_cast<void*>(&InputCheck);CameraGate<0>::Check(nullptr,nullptr);Check(inputCalls==1,"camera mode blocks game action dispatch");
 FreeCameraInput::blocked=false;CameraGate<0>::Check(nullptr,nullptr);Check(inputCalls==2,"game action dispatch resumes on release");
 FreeCameraInput::Clear();FreeCameraInput::keys['W']=true;FreeCameraInput::blocked=true;PumpFreeCamera(0);Check(FreeCameraInput::blocked,"held camera keys keep game input quarantined after exit");
 FreeCameraInput::keys['W']=false;PumpFreeCamera(0);Check(!FreeCameraInput::blocked,"all released keys restore game input");
 auto cameraHook=hook;hook=1;FreeCameraInput::ready=false;Check(!BeginFreeCamera()&&!freeCamera.enabled&&!FreeCameraInput::blocked,"camera activation fails closed when input interception is unavailable");
 cameraInputManager=&manager;cameraInputReady=true;cameraPushReady=true;FreeCameraInput::ready=true;camera.position={3,4,5};camera.rotation=PoseMath::YawPitch(20,10);
 Check(BeginFreeCamera()&&freeCamera.enabled&&FreeCameraInput::blocked,"camera activation captures camera and suppresses input together");
 uiCanvas.type_object=&canvasArray;freeCamera.hideUi=true;PumpCameraUi();Check(!canvasAEnabled&&!canvasBEnabled,"camera hides enabled canvas and retains originally hidden UI");
 Check(!gameInputEnabled,"free camera disables the actual game input group");auto cameraPosition=camera.position;auto cameraRotation=camera.rotation;camera.position={99,99,99};camera.rotation={};Check(ResetFreeCamera()&&PoseMath::Finite(freeCamera.view.position),"reset computes view near controlled actor");
 freeCamera.wrote=true;freeCamera.writtenPosition=camera.position;freeCamera.writtenRotation=camera.rotation;Check(ObserveGameCamera()&&PoseMath::SamePosition(freeCamera.savedPosition,cameraPosition)&&PoseMath::SameRotation(freeCamera.savedRotation,cameraRotation),"our own camera output never replaces game restoration baseline");
 StopFreeCamera();Check(canvasAEnabled&&!canvasBEnabled,"camera restores original canvas visibility");freeCamera.hideUi=false;Check(gameInputEnabled,"exit restores game input group");Check(!freeCamera.enabled&&PoseMath::SamePosition(camera.position,cameraPosition)&&PoseMath::SameRotation(camera.rotation,cameraRotation),"camera exit restores captured game view");
 gameInputEnabled=false;Check(BeginFreeCamera(),"camera enables when game input was already disabled");
 auto wasActive=active.load();auto oldUnityThread=unityThread;active=true;unityThread=GetCurrentThreadId();
 freeCamera.view.position={20,30,40};cameraPushNext=[](void*,void*,void*){camera.position={7,8,9};camera.rotation={};};
 CameraPushDetour(nullptr,nullptr,nullptr);Check(PoseMath::SamePosition(camera.position,{20,30,40}),"final camera callback reapplies free view after game's camera overwrite");
 StopFreeCamera();Check(!gameInputEnabled&&PoseMath::SamePosition(camera.position,{7,8,9}),"exit retains original disabled input and latest game camera view");
 active=wasActive;unityThread=oldUnityThread;cameraPushNext=nullptr;gameInputEnabled=true;
 Check(BeginFreeCamera(),"camera can enable again after restore");auto angleBeforeUnfocus=freeCamera.view.Rotation();auto posBeforeUnfocus=freeCamera.view.position;FreeCameraInput::focusLost=true;PumpFreeCamera(0);Check(freeCamera.enabled&&PoseMath::SamePosition(freeCamera.view.position,posBeforeUnfocus)&&PoseMath::SameRotation(freeCamera.view.Rotation(),angleBeforeUnfocus),"unfocus keeps free camera enabled at the exact original angle and position");StopFreeCamera();
 FreeCameraInput::Clear();PumpFreeCamera(0);Check(!FreeCameraInput::blocked&&pins==0,"camera exit releases input and managed references");
 cameraInputReady=false;cameraPushReady=false;FreeCameraInput::ready=false;hook=cameraHook;cameraInputHooks[0]={};
 Object shoulderLeft{"Bip001_L_Clavicle",&targetNeck},shoulderRight{"Bip001_R_Clavicle",&targetNeck};shoulderLeft.position={-.2f,.1f,0};shoulderRight.position={.2f,.1f,0};shoulderLeft.hierarchical=shoulderRight.hierarchical=true;targetNeck.hierarchical=targetHead.hierarchical=true;targetNeck.position={0,1,0};targetHead.position={0,.5f,0};
 Object breastR{"breast_R_01_jnt"},breastL{"breast_L_01_jnt"};breastR.hierarchical=breastL.hierarchical=true;breastR.position={.1f,0,.08f};breastL.position={-.1f,0,.08f};breastR.parent=breastL.parent=&targetNeck;auto children=targetNeck.children;targetNeck.children.push_back(&shoulderLeft);targetNeck.children.push_back(&shoulderRight);targetNeck.children.push_back(&breastR);targetNeck.children.push_back(&breastL);targetPresent=true;
 breastHooks.ready=true;breast.enabled=true;breast.automatic=true;breast.reset=true;workflow.draft.target="chr_0004_pelica";
 PumpBreast(1.f/60);Check(breast.root==&targetRoot&&breast.owned,"physics selects only the matching partner and acquires ownership");
 auto physicsBase=breastR.rotation;for(int i=0;i<30;++i){targetNeck.position.y=1+.03f*std::sin(i/60.f*6.2831853f);RemoveBreastLayer();PumpBreast(1.f/60);}Check(!PoseMath::SameRotation(breastR.rotation,physicsBase),"partner chest motion produces a breast offset after trajectory warmup");
 auto cachedRight=breast.writtenR;breastR.rotation=physicsBase;breastL.rotation=physicsBase;ReplayBreastTarget();Check(PoseMath::SameRotation(breastR.rotation,cachedRight),"animation overwrite is corrected by cached replay");auto angleBefore=breast.spring.angle;ReplayBreastTarget();Check(PoseMath::SameRotation(breastR.rotation,cachedRight)&&PoseMath::SamePosition(breast.spring.angle,angleBefore),"multiple callbacks replay absolute output without accumulating or integrating");
 RemoveBreastLayer();Check(PoseMath::SameRotation(breastR.rotation,physicsBase),"previous physics offset is removed before animation sampling");
 auto replayWrites=writes;auto cachedAt=breast.cachedAt;breast.cachedAt=GetTickCount64()-151;ReplayBreastTarget();Check(writes==replayWrites,"stale cached pose is never replayed");breast.cachedAt=cachedAt;
 breast.reset=true;ReplayBreastTarget();Check(writes==replayWrites,"pending role or option reset blocks replay immediately");breast.reset=false;
 targetNeck.position.y=1;for(int i=0;i<420;++i){RemoveBreastLayer();PumpBreast(1.f/60);}float headOnlyPeak=0;
 for(int i=0;i<180;++i){targetHead.position.x=.15f*std::sin(i/60.f*6.2831853f);RemoveBreastLayer();PumpBreast(1.f/60);headOnlyPeak=std::max(headOnlyPeak,std::abs(breast.outputDegrees));}Check(headOnlyPeak<.01f,"independent head motion cannot inject artificial chest acceleration");targetHead.position.x=0;
 ClearBreast();Check(pins==0&&owners.empty(),"physics reset releases handles and ownership");
 breast.scanned=0;workflow.draft.target="chr_0003_endminf";PumpBreast(1.f/60);Check(!breast.root&&pins==0,"physics never writes the controlled character");
 breast.scanned=0;breast.automatic=false;breast.manual="chr_0004_pelica";PumpBreast(1.f/60);Check(breast.root==&targetRoot,"manual selection overrides partner choice");
 ClearBreast();pose.pins=std::make_unique<Pins>();pose.reverse.root=&targetRoot;pose.reverse.lease=leases->acquire(&targetRoot,id);auto borrowedLease=pose.reverse.lease;breast.scanned=0;PumpBreast(1.f/60);
 Check(breast.root==&targetRoot&&!breast.owned&&leases->owns(&targetRoot,id,borrowedLease),"physics borrows animation ownership without a second acquisition");
 pose.mode=Mode::Custom;pose.clip=std::make_shared<ImportedAnimation::Clip>();pose.clip->targetActor=1;pose.clipPaused=false;float animationMaximum=0;
 for(int i=0;i<240;++i){RemoveBreastLayer();pose.clipTime=i/60.f;targetNeck.position.y=.02f*std::sin(pose.clipTime*6.2831853f);PumpBreast(1.f/60);animationMaximum=std::max(animationMaximum,std::abs(breast.outputDegrees));}
 Check(animationMaximum>.5f,"real partner animation path produces visible preset-driven motion while borrowing the pose lease");
 pose.clipPaused=true;for(int i=0;i<420;++i){RemoveBreastLayer();PumpBreast(1.f/60);}Check(std::abs(breast.outputDegrees)<.01f,"real animation pause settles physics");
 pose.partnerStopped=true;pose.clipPaused=true;float walkingMaximum=0;for(int i=0;i<240;++i){RemoveBreastLayer();targetNeck.position.y=.03f*std::sin(i/60.f*6.2831853f);PumpBreast(1.f/60);walkingMaximum=std::max(walkingMaximum,std::abs(breast.outputDegrees));}Check(walkingMaximum>.5f&&!BreastContext().animated,"stopped partner resumes walking physics while the main pose remains active");
 auto beforeReplay=writes;ReplayBreastTarget();Check(writes>beforeReplay,"stopped animation does not block native walking replay");
 ClearBreast();Check(leases->owns(&targetRoot,id,borrowedLease),"physics reset never releases the animation's borrowed lease");StopPose("physics full-stop regression",true);Check(!pose.pins&&owners.empty(),"full animation stop releases both actor leases");breast.scanned=0;walkingMaximum=0;
 for(int i=0;i<240;++i){RemoveBreastLayer();targetNeck.position.y=.03f*std::sin(i/60.f*6.2831853f);PumpBreast(1.f/60);walkingMaximum=std::max(walkingMaximum,std::abs(breast.outputDegrees));}Check(walkingMaximum>.5f&&breast.owned,"walking physics resumes after full animation stop without a retained pose");ClearBreast();
 breast.enabled=false;PumpBreast(1.f/60);Check(!breast.root&&pins==0&&owners.empty(),"master disable restores and releases physics");
 BE_ThirdPartyHostV1 physicsHost{};host=&physicsHost;active=true;
 PanelExecute({InteractionPanel::Action::BreastAutomatic});Check(!breast.automatic,"disabled master blocks automatic subcontrol");
 PanelExecute({InteractionPanel::Action::BreastCharacter,0,0,"chr_0014_aurora"});Check(breast.manual=="chr_0004_pelica","disabled master blocks character subcontrol");
 Object mainLeft{"Bip001_L_Clavicle",&neck},mainRight{"Bip001_R_Clavicle",&neck},mainBreastR{"breast_R_01_jnt",&neck},mainBreastL{"breast_L_01_jnt",&neck};auto mainChildren=neck.children;mainLeft.position={-.2f,.1f,0};mainRight.position={.2f,.1f,0};mainBreastR.position={.1f,0,.08f};mainBreastL.position={-.1f,0,.08f};mainLeft.hierarchical=mainRight.hierarchical=mainBreastR.hierarchical=mainBreastL.hierarchical=neck.hierarchical=head.hierarchical=true;neck.position={0,1,0};head.position={0,.5f,0};neck.children.insert(neck.children.end(),{&mainLeft,&mainRight,&mainBreastR,&mainBreastL});
 go.name="chr_0003_endminf_postmodel(Clone)#test";breast.enabled=true;breast.automatic=true;PanelExecute({InteractionPanel::Action::BreastAutomaticMain});Check(breast.automaticMain&&!breast.automatic,"main automatic checkbox disables partner automatic");PumpBreast(1.f/60);Check(breast.entity==&entity&&breast.root==&root,"main automatic selection binds actual controlled character");
 pose.pins=std::make_unique<Pins>();ClearBreast();pose.root=&root;pose.lease=leases->acquire(&root,id);pose.mode=Mode::Custom;pose.controlledClip=std::make_shared<ImportedAnimation::Clip>();pose.mainPaused=false;breast.scanned=0;PumpBreast(1.f/60);Check(BreastContext().animated&&BreastContext().main&&!breast.owned,"main animation borrows the main lease and uses main timeline");ClearBreast();leases->release(&root,id,pose.lease);pose=Pose{};
 PanelExecute({InteractionPanel::Action::BreastAutomatic});Check(breast.automatic&&!breast.automaticMain,"partner automatic checkbox disables main automatic");PanelExecute({InteractionPanel::Action::BreastCharacter,0,0,"chr_0004_pelica"});Check(!breast.automatic&&!breast.automaticMain,"manual selection disables both automatic modes");
 breast.enabled=false;PumpBreast(1.f/60);Check(pins==0&&owners.empty(),"main selection restores and releases all managed handles");neck.children=mainChildren;
 targetNeck.children=children;breast.enabled=false;breastHooks.ready=false;host=nullptr;active=false;
 spawnedCharacter.request=2;PumpSpawnCharacter();Check(!spawnedCharacter.object&&!spawnedCharacter.pins&&spawnedCharacter.request==0,"remove without generated model is idempotent");auto savedSpawnRuntime=runtime;runtime=nullptr;spawnContracts.resolved=false;spawnedCharacter.request=1;PumpSpawnCharacter();Check(!spawnedCharacter.object&&spawnedCharacter.status=="角色生成接口不可用，請查看日誌","missing spawn contracts reject creation without modifying the squad");runtime=savedSpawnRuntime;
 Check(SpawnableCharacter("chr_0036_jsspsi")&&SpawnableCharacter("chr_0016_laevat")&&!SpawnableCharacter("../bad")&&!SpawnableCharacter("chr_9000_endmin"),"spawn catalog validates known operators and rejects arbitrary resource paths");
 auto originalTargetPresence=targetPresent;targetPresent=false;spawnedCharacter.object=&targetGo;spawnedCharacter.identity="chr_0004_pelica";spawnedCharacter.main=&entity;spawnedCharacter.mainModel=&go;selectedIdentity=spawnedCharacter.identity;selectedSlot=-1;boneTarget=Bones::Settings{};controlledSupport=supportTarget="none";selectedControlledClip.clear();controlledPose="none";
 auto generatedEntry=presetBank.slots[0];generatedEntry.enabled=true;generatedEntry.controlled="chr_0003_endminf";generatedEntry.target="chr_0004_pelica";generatedEntry.animation="standing";generatedEntry.controlledPose="inherit";generatedEntry.bones=Bones::Settings{};
 Check(PrepareEntry(generatedEntry)&&BeginPose(Mode::Standing)&&pose.targetEntity==nullptr&&TargetValid(),"generated partner binds and validates without a squad entity");ApplyPose();Check(bool(pose.pins),"generated partner survives pose update without squad membership");StopPose("generated partner test",true);
 generatedEntry.animation="clip:absolute_test";generatedEntry.controlledPose="inherit";Check(PrepareCalibration(generatedEntry)&&BeginPose(Mode::Custom)&&pose.targetEntity==nullptr,"calibration binds imported animation to generated partner without entity");pose.clipPaused=true;pose.scrubbing=true;ApplyPose();Check(bool(pose.pins)&&TargetValid(),"imported animation continues on generated partner");StopPose("generated custom restore",true);auto savedGeneratedSlot=presetBank.slots[0];presetBank.slots[0]=generatedEntry;TriggerPreset(0);Check(activePreset==0&&pose.pins&&pose.targetEntity==nullptr,"hotkey preset plays imported animation on generated partner");StopPose("generated hotkey restore",true);presetBank.slots[0]=savedGeneratedSlot;
 targetPresent=true;{Pins p;int matches=0;EachPartner(p,[&](void* e,void* model,int){if(Presets::Identity(ObjectName(model))=="chr_0004_pelica"){++matches;Check(e==nullptr,"generated model takes precedence over same-name squad member");}});Check(matches==1,"same-name generated and squad models are not ambiguous");}
 targetPresent=false;spawnContracts.setActive.method_info=reinterpret_cast<void*>(9998);spawnContracts.destroy.method_info=reinterpret_cast<void*>(9999);Check(BeginPose(Mode::Standing),"generated partner rebinds before removal");Check(RemoveSpawnedCharacter()&&!pose.pins&&!spawnedCharacter.object&&owners.empty()&&pins==0,"removing generated partner stops playback and releases ownership before destruction");targetPresent=originalTargetPresence;
 {
  PairedAnimations::Library library;
  Presets::Entry base;
  base.enabled=true;
  base.animation="clip:absolute_test";
  base.controlledPose="none";
  base.target="chr_0004_pelica";
  auto pairId=library.Create(base,"Attachment variants");
  auto second=base;
  second.target="chr_0005_chen";
  second.attachment.emplace();
  second.attachment->target=MouthContact::Attachment::LeftHand;
  second.attachment->offsets[2]={1,2,-3};
  second.attachment->volume=37;
  second.ryuAttachment=second.attachment;
  second.ryuAttachment->target=MouthContact::Attachment::Mouth;
  second.ryuAttachment->offsets[0]={3,1,-2};
  second.ryuAttachment->volume=55;
  Check(library.Add(pairId,second),"store independent partner attachment");
  auto first=base;
  first.attachment.emplace();
  first.attachment->target=MouthContact::Attachment::RightHand;
  first.attachment->offsets[3]={-1,-2,3};
  first.attachment->volume=62;
  Check(library.Update(pairId,first),"update original partner attachment");
  auto other=base;
  other.animation="clip:other";
  auto otherId=library.Create(other,"Other animation");
  auto data=library.Encode();
  data["items"][1]["base"].erase("attachment");
  data["items"][1]["variants"][other.target].erase("attachment");
  PairedAnimations::Library restored;
  Presets::Entry resolved;
  Check(restored.Read(data),"read current attachment variants and legacy pair");
  Check(restored.Resolve(pairId,first.target,false,resolved)&&resolved.attachment&&
        resolved.attachment->Encode()==first.attachment->Encode(),"restore original attachment mode, XYZ and volume");
  Check(restored.Resolve(pairId,second.target,false,resolved)&&resolved.attachment&&
        resolved.attachment->Encode()==second.attachment->Encode(),"restore second partner attachment independently");
  Check(resolved.ryuAttachment&&resolved.ryuAttachment->Encode()==second.ryuAttachment->Encode(),
        "restore the Ryu settings independently of the legacy mesh settings");
  attachmentUsesRyu=true;
  Check(AttachmentSettings(resolved).offsets[0][0]==3&&AttachmentSettings(first).target==MouthContact::Attachment::Off,
        "Ryu gets its own offsets and starts disabled when only legacy settings exist");
  attachmentUsesRyu=false;
  Check(AttachmentSettings(resolved).offsets[2][0]==1,"legacy selection retains existing settings");
  const auto previousDraft=workflow.draft;
  const auto previousSlot=presetBank.slots[0];
  const auto previousActive=activePreset;
  const auto previousPartner=selectedIdentity;
  const auto previousFolder=efmiScan.folder;
  const auto previousOffsets=mouthContact.attachmentOffsets;
  efmiScan.folder=L"fixture";
  activePreset=0;
  selectedIdentity=resolved.target;
  presetBank.slots[0]=resolved;
  workflow.draft=resolved;
  attachmentUsesRyu=true;
  Check(SetAttachmentOffset(1,0,2)&&mouthContact.attachmentOffsets[1][0]==2&&
        attachmentMarker.target==MouthContact::Attachment::Pelvis&&attachmentMarker.expires>GetTickCount64(),
        "editing the active shortcut updates its position and requests the preview marker");
  selectedIdentity=first.target;
  Check(SetAttachmentOffset(1,0,4)&&mouthContact.attachmentOffsets[1][0]==2&&
        workflow.draft.ryuAttachment->offsets[1][0]==4,
        "editing another partner preserves the playing shortcut and updates the draft");
  attachmentUsesRyu=false;
  attachmentMarker={};
  workflow.draft=previousDraft;
  presetBank.slots[0]=previousSlot;
  activePreset=previousActive;
  selectedIdentity=previousPartner;
  efmiScan.folder=previousFolder;
  mouthContact.attachmentOffsets=previousOffsets;
  static int meshResets=0;
  auto beforePlayback=std::move(mouthContact);
  bool previousContracts=poseContracts;
  poseContracts=false;
  mouthContact=MouthRuntime{};
  mouthContact.submit=+[](const wchar_t* file,const void* bytes,UINT size)->BOOL{
   if(!file&&!bytes&&!size)++meshResets;
   return TRUE;
  };
  mouthContact.submitted=true;
  mouthContact.following=true;
  mouthContact.followRotation=Handshake::XYZ(0,12,0);
  Check(!BeginPose()&&meshResets==1&&!mouthContact.submitted&&!mouthContact.following&&
        PoseMath::SameRotation(mouthContact.followRotation,PoseMath::Quaternion{}),
        "attempting a new playback resets the previous mesh before binding");
  mouthContact=std::move(beforePlayback);
  poseContracts=previousContracts;
  EfmiBridge::Scan appearances;
  appearances.mods.emplace_back();
  appearances.mods.back().meshes.push_back({"Component 10 Ryu Mat06_07"});
  const auto merged=FindAttachmentMesh(appearances);
  Check(merged.ryu&&merged.merged&&!merged.ambiguous,"recognize merged Ryu Mat06 and Mat07");
  bool refused=false;
  try{AttachmentDrawIndices(merged,23962);}catch(const std::runtime_error&){refused=true;}
  Check(refused,"unknown combined draw layout is rejected before reading it");
  auto& meshes=appearances.mods.back().meshes;
  meshes.front()={"Component 10 Ryu Mat06","","","Resource_Component10_VB0",
                 "Resource_Component10_IB",RyuMat06Count,RyuMat06Start,0};
  Check(FindAttachmentMesh(appearances).ryu&&!FindAttachmentMesh(appearances).root,"recognize standalone Ryu Mat06");
  meshes.push_back({"Component 10 Ryu Mat07","","","Resource_Component10_VB0",
                   "Resource_Component10_IB",RyuMat07Count,RyuMat06Start+RyuMat06Count,0});
  Check(FindAttachmentMesh(appearances).root==&meshes[1],"pair the split Ryu draw with its base");
  meshes[1].start+=3;
  Check(!FindAttachmentMesh(appearances).root,"do not attach a different Mat07 draw layout");
  meshes.push_back({"Component 9 / dih"});
  Check(FindAttachmentMesh(appearances).ambiguous,"multiple supported appearances still require choosing one");
  Check(restored.Resolve(otherId,base.target,false,resolved)&&!resolved.attachment&&!resolved.ryuAttachment,
        "same partner in a different legacy animation does not inherit saved attachment");
 }
 {PairedAnimations::Library library;Presets::Entry base;base.enabled=true;base.animation="clip:absolute_test";base.controlledPose="none";base.target="chr_0004_pelica";base.grip.values[0]=1;auto pairId=library.Create(base,"Test pair");auto second=base;second.target="chr_0005_chen";second.grip.values[0]=2;second.grip.values[21]=3;Check(library.Add(pairId,second),"pair adds separate main and partner parameters for a supported role");Presets::Entry resolved;Check(library.Resolve(pairId,second.target,false,resolved)&&resolved.target==second.target&&resolved.grip.values[0]==2&&resolved.grip.values[21]==3,"supported role parameters take precedence with reuse disabled");Check(library.Resolve(pairId,second.target,true,resolved)&&resolved.grip.values[0]==2,"supported role parameters take precedence with reuse enabled");Check(library.Resolve(pairId,"chr_0025_ardelia",false,resolved)&&resolved.target==base.target&&resolved.grip.values[0]==1,"unsupported role falls back to original partner when reuse is disabled");Check(library.Resolve(pairId,"chr_0025_ardelia",true,resolved)&&resolved.target=="chr_0025_ardelia"&&resolved.grip.values[0]==1,"unsupported role uses original parameters on selected partner when reuse enabled");Check(!library.Add(pairId,second),"duplicate role support does not overwrite stored calibration");auto updated=second;updated.grip.values[0]=3;updated.grip.values[21]=4;Check(library.Update(pairId,updated)&&library.Resolve(pairId,second.target,false,resolved)&&resolved.grip.values[0]==3&&resolved.grip.values[21]==4,"update saves both actors for supported partner");Check(library.Find(pairId)->base.grip.values[0]==1,"updating variant preserves original fallback");Check(library.Update(pairId,base),"original role can be updated");auto revisedBase=base;revisedBase.grip.values[0]=4;Check(library.Update(pairId,revisedBase)&&library.Find(pairId)->base.grip.values[0]==4&&library.Find(pairId)->variants.at(second.target).grip.values[0]==3,"original update refreshes fallback without changing other partners");PairedAnimations::Library roundtrip;Check(roundtrip.Read(library.Encode()),"updated pair remains valid after serialization");Check(library.Update(pairId,second)&&library.Update(pairId,base),"restore fixture after update regression");auto different=second;different.animation="clip:other";Check(!library.Add(pairId,different),"different animation sources cannot be added as a role variant");PairedAnimations::Library restoredPairs;Check(restoredPairs.Read(library.Encode())&&restoredPairs.Resolve(pairId,second.target,false,resolved)&&resolved.grip.values[21]==3,"paired role calibrations roundtrip through persistent JSON");auto corrupt=library.Encode();corrupt["items"][0]["variants"][second.target]["animation"]="clip:other";Check(!restoredPairs.Read(corrupt)&&restoredPairs.Has(pairId,second.target),"invalid pair storage is rejected without changing existing library");Presets::Bank legacy;legacy.slots[0]=base;legacy.slots[1]=second;PairedAnimations::Library migrated;Check(migrated.Migrate(legacy)&&migrated.pairs.size()==1&&legacy.slots[0].pairId==legacy.slots[1].pairId&&migrated.Has(legacy.slots[0].pairId,second.target),"legacy slots merge role variants and retain hotkey assignments");Check(!migrated.Migrate(legacy),"legacy migration is idempotent");auto bankJson=legacy.Encode();Presets::Bank readBank;Check(readBank.Read(bankJson)&&readBank.slots[0].pairId==legacy.slots[0].pairId,"paired hotkey references persist in bank JSON");legacy.slots[2]=base;legacy.slots[2].grip.values[0]=4;Check(migrated.Migrate(legacy)&&migrated.pairs.size()==2&&legacy.slots[2].pairId!=legacy.slots[0].pairId,"legacy conflicting calibrations remain separate instead of losing parameters");auto priorPair=legacy.slots[1].pairId;legacy.slots[1].animation="clip:changed_source";Check(migrated.Migrate(legacy)&&legacy.slots[1].pairId!=priorPair&&migrated.Find(priorPair),"changing a legacy slot source creates a new pair without reusing a stale reference");OperatorRoster::Whitelist whitelist;Check(whitelist.Allows(base.target)&&whitelist.Allows(second.target),"operator whitelist defaults to all enabled");whitelist.Toggle(second.target);Check(!whitelist.Allows(second.target)&&whitelist.Allows(base.target),"unchecked operator is excluded without affecting other roles");OperatorRoster::Whitelist readWhitelist;Check(readWhitelist.Read(whitelist.Encode())&&!readWhitelist.Allows(second.target),"operator whitelist persists");Check(!readWhitelist.Read(Presets::Json::array({"../invalid"}))&&!readWhitelist.Allows(second.target),"malformed whitelist does not replace valid configuration");}
 {auto savedPairs=pairedAnimations;auto savedBank=presetBank;auto savedDraft=workflow.draft;auto savedBones=boneTarget;auto savedGrip=gripTarget;auto savedCurrent=gripCurrent;auto savedReuse=partnerAnimationReuse;auto savedName=targetGo.name;auto savedIdentity=selectedIdentity;pairedAnimations={};Presets::Entry base;base.enabled=true;base.target="chr_0004_pelica";base.animation="standing";base.controlledPose="inherit";base.grip.values[0]=1;auto id=pairedAnimations.Create(base,"Runtime pair");auto variant=base;variant.target="chr_0005_chen";variant.grip.values[0]=2;variant.grip.values[21]=3;pairedAnimations.Add(id,variant);workflow.draft=variant;gripTarget=base.grip;ApplyKnownPairOnSourceSelection();Check(workflow.draft.pairId==id&&gripTarget.values[0]==2&&gripTarget.values[21]==3,"manual source selection recognizes existing pair and loads both role parameters");presetBank.slots[0]=base;presetBank.slots[0].pairId=id;workflow.draft.target=variant.target;targetGo.name="chr_0005_chen_postmodel(Clone)#test";partnerAnimationReuse=false;Check(PreparePreset(0)&&selectedIdentity==variant.target&&gripTarget.values[0]==2&&gripTarget.values[21]==3&&BeginPose(armedMode),"actual preset pipeline uses role-specific parameters with reuse disabled");StopPose("paired variant restore",true);partnerAnimationReuse=true;Check(PreparePreset(0)&&selectedIdentity==variant.target&&gripTarget.values[0]==2,"actual preset pipeline keeps role-specific parameters with reuse enabled");workflow.draft.target="chr_0025_ardelia";targetGo.name=savedName;partnerAnimationReuse=false;Check(PreparePreset(0)&&selectedIdentity==base.target&&gripTarget.values[0]==1,"actual preset pipeline falls back to saved original when selected role is unsupported");pairedAnimations=savedPairs;presetBank=savedBank;workflow.draft=savedDraft;boneTarget=savedBones;gripTarget=savedGrip;gripCurrent=savedCurrent;partnerAnimationReuse=savedReuse;targetGo.name=savedName;selectedIdentity=savedIdentity;}
 {Check(FirstFiveCharacters("一二三四五六")=="一二三四五"&&FirstFiveCharacters("abcdef")=="abcde"&&FirstFiveCharacters("🙂甲乙丙丁戊")=="🙂甲乙丙丁","pair naming counts Unicode characters without splitting UTF-8");auto oldLibrary=animationLibrary;auto oldPairs=pairedAnimations;auto mainName=std::make_shared<ImportedAnimation::Clip>();mainName->name="主控動畫名稱測試";auto partnerName=std::make_shared<ImportedAnimation::Clip>();partnerName->name="互動動畫名稱測試";animationLibrary["naming_main"]=mainName;animationLibrary["naming_partner"]=partnerName;Presets::Entry entry;entry.controlledPose="imported";entry.controlledAnimation="clip:naming_main";entry.animation="clip:naming_partner";entry.target="chr_0005_chen";auto expected="主控動畫名x互動動畫名x陳千語";Check(PairName(entry)==expected,"default pair name uses five characters of both display names and readable operator name");pairedAnimations={};auto key=pairedAnimations.Create(entry,entry.animation);auto p=pairedAnimations.Find(key);p->legacyName=true;Check(RepairPairedNames()&&p->name==expected&&p->base.animation==entry.animation,"legacy internal ID names are repaired without changing motion bindings");Check(RenamePaired(key," 自訂配對名稱 ")&&p->name=="自訂配對名稱"&&p->customName,"rename stores trimmed custom display name");Check(!RepairPairedNames()&&p->name=="自訂配對名稱","automatic name repair preserves explicit renames");Check(!pairedAnimations.Rename(key,"   ")&&!pairedAnimations.Rename("unknown","name"),"invalid rename leaves existing pair unchanged");PairedAnimations::Library restored;Check(restored.Read(pairedAnimations.Encode())&&restored.Find(key)->customName&&restored.Find(key)->name=="自訂配對名稱"&&restored.Find(key)->variants.size()==1,"renamed pair persists without changing its ID or variants");auto humanKey=pairedAnimations.Create(entry,"原本的自訂槽位名稱");pairedAnimations.Find(humanKey)->legacyName=true;Check(RepairPairedNames()&&pairedAnimations.Find(humanKey)->name=="原本的自訂槽位名稱","legacy human-readable slot names are preserved");pairedAnimations=oldPairs;animationLibrary=oldLibrary;}
 {auto oldPairs=pairedAnimations;auto oldDraft=workflow.draft;auto oldPendingRole=pendingRoleSelection;auto oldBones=boneTarget;auto oldGrip=gripTarget;auto oldCurrent=gripCurrent;auto oldReuse=partnerAnimationReuse;auto oldMode=controlledPose;auto oldAction=fbxManagerAction;pairedAnimations={};Presets::Entry original;original.enabled=true;original.animation="clip:absolute_test";original.controlledPose="none";original.target="chr_0004_pelica";original.grip.values[0]=1;auto id=pairedAnimations.Create(original,"Keep selected partner");auto supported=original;supported.target="chr_0005_chen";supported.grip.values[0]=2;pairedAnimations.Add(id,supported);workflow.draft.target="chr_0025_ardelia";pendingRoleSelection.clear();partnerAnimationReuse=false;Check(LoadPairedDraft(id)&&workflow.draft.target=="chr_0025_ardelia"&&gripTarget.values[0]==1&&PairedState()["can_add"].get<bool>(),"calibration pair selection retains unsupported partner and loads base parameters with reuse disabled");workflow.draft.target=supported.target;Check(LoadPairedDraft(id)&&workflow.draft.target==supported.target&&gripTarget.values[0]==2,"calibration pair selection retains supported partner and loads dedicated parameters");workflow.draft.target=original.target;pendingRoleSelection="chr_0025_ardelia";Check(LoadPairedDraft(id)&&workflow.draft.target=="chr_0025_ardelia"&&pendingRoleSelection.empty(),"pair selection honors queued role switch without reverting or cancelling preview");workflow.draft.target="chr_0025_ardelia";partnerAnimationReuse=true;Check(LoadPairedDraft(id)&&workflow.draft.target=="chr_0025_ardelia","calibration pair selection retains partner with reuse enabled");pairedAnimations=oldPairs;workflow.draft=oldDraft;pendingRoleSelection=oldPendingRole;boneTarget=oldBones;gripTarget=oldGrip;gripCurrent=oldCurrent;partnerAnimationReuse=oldReuse;controlledPose=oldMode;fbxManagerAction=oldAction;pendingPreview=pendingTimeline=pendingSelectionStop=false;}
 {
  // Spawned character with intermediate face_Head container (e.g. chr_0031_mifu) binds, animates expressions without drift, and restores cleanly.
  auto savedDraft=workflow.draft;auto savedSelected=selectedIdentity;auto savedSpawn=std::move(spawnedCharacter);
  Object spGo{"chr_0031_mifu_postmodel(Clone)#spawn"},spRoot{"root"},spNeck{"Bip001_Neck"},spHead{"Bip001_Head"},spNub{"Bip001_HeadNub"},spFaceHead{"face_Head"};
  Object spEyeL{"eyeLfJoint"},spEyeR{"eyeRtJoint"},spLipUp{"lipMupJoint"},spJaw{"jawJoint"};
  spGo.children={&spRoot};spRoot.children={&spNeck};spNeck.parent=&spRoot;spNeck.children={&spHead};spHead.parent=&spNeck;
  spHead.children={&spNub,&spFaceHead};spNub.parent=&spHead;spNub.position={-0.193f,0.f,0.f};spFaceHead.parent=&spHead;
  spFaceHead.children={&spEyeL,&spEyeR,&spLipUp,&spJaw};
  spEyeL.parent=&spFaceHead;spEyeL.position={-0.046f,0.012f,0.021f};
  spEyeR.parent=&spFaceHead;spEyeR.position={-0.046f,0.012f,-0.021f};
  spLipUp.parent=&spFaceHead;spLipUp.position={0.014f,0.078f,0.f};
  spJaw.parent=&spFaceHead;spJaw.position={-0.009f,0.021f,0.f};
  spawnedCharacter=SpawnCharacterState{};
  spawnedCharacter.object=&spGo;
  spawnedCharacter.identity="chr_0031_mifu";
  selectedIdentity="chr_0031_mifu";
  workflow.draft.target="chr_0031_mifu";
  ahegao=AhegaoRuntime{};
  ahegao.settings.gazeMode=2; // CrossEye
  ahegao.settings.mouthMode=2; // Climax open
  for(int i=0;i<90;++i){RemoveAhegaoLayer();PumpAhegao(1.f/60.f);}
  Check(ahegao.pins!=nullptr&&ahegao.identity=="chr_0031_mifu"&&ahegao.eyes.size()==2&&Living(ahegao.fallbackJaw.bone),
        "directly spawned face_Head character binds eyes and jaw");
  Check(!PoseMath::SameRotation(spEyeL.rotation,{})&&!PoseMath::SameRotation(spEyeR.rotation,{})&&!PoseMath::SameRotation(spJaw.rotation,{}),
        "spawned face_Head character rotates eyes and jaw during expression playback");
  const auto steadyEyeL=spEyeL.rotation;
  // Static spawned character without animator overwriting bones does not accumulate rotation over 120 more frames.
  ahegao.settings.mouthMode=0; // turn off breathing wave to check pure steady-state eye rotation
  for(int i=0;i<120;++i){RemoveAhegaoLayer();PumpAhegao(1.f/60.f);}
  Check(PoseMath::SameRotation(spEyeL.rotation,steadyEyeL),"static spawned character does not accumulate eye rotation across frames");
  ResetExpressionSettings();
  for(int i=0;i<240;++i){RemoveAhegaoLayer();PumpAhegao(1.f/30.f);}
  RemoveAhegaoLayer();
  Check(!ahegao.pins&&PoseMath::SameRotation(spEyeL.rotation,{})&&PoseMath::SameRotation(spEyeR.rotation,{})&&PoseMath::SameRotation(spJaw.rotation,{}),
        "disabling expressions restores spawned character bones and releases handles");
  spawnedCharacter=std::move(savedSpawn);selectedIdentity=savedSelected;workflow.draft=savedDraft;
 }
 {
  // 8-segment lip rig (chr_0040_sweetpie) binds lip*5..8Joint, teeth, chin, and all root TongueMd01..04Joint smoothly without spikes or rotation twist.
  auto savedDraft=workflow.draft;auto savedSelected=selectedIdentity;auto savedSpawn=std::move(spawnedCharacter);
  Object swGo{"chr_0040_sweetpie_postmodel(Clone)#spawn"},swRoot{"root"},swNeck{"Bip001_Neck"},swHead{"Bip001_Head"},swNub{"Bip001_HeadNub"},swFace{"face_Head"};
  Object swEyeL{"eyeLfJoint"},swEyeR{"eyeRtJoint"},swL1{"lipL1Joint"},swR1{"lipR1Joint"},swDn5{"lipLdn5Joint"},swDn8{"lipLdn8Joint"},swMdn{"lipMdnJoint"};
  Object swUp5{"lipLup5Joint"},swMup{"lipMupJoint"},swToothDn{"faceMdToothDnJoint"},swChin{"faceMdJawDnJoint"},swLine{"lineJoint"};
  Object swLid3{"eyeLf03Joint"},swLash3{"eyeLf03EyelashJoint"},swIrisSd{"eyeLf03IrisSdJoint"},swRtLid3{"eyeRt03Joint"},swRtChildLash{"eyeRt03EyelashJoint"};
  Object swTg1{"TongueMd01Joint"},swTg4{"TongueMd04Joint"},swTgChain{"TongueMd05Joint"};
  swGo.children={&swRoot};swRoot.children={&swNeck};swNeck.parent=&swRoot;swNeck.children={&swHead};swHead.parent=&swNeck;
  swHead.children={&swNub,&swFace};swNub.parent=&swHead;swNub.position={-0.193f,0.f,0.f};swFace.parent=&swHead;
  swFace.children={&swEyeL,&swEyeR,&swLid3,&swLash3,&swIrisSd,&swRtLid3,&swL1,&swR1,&swDn5,&swDn8,&swMdn,&swUp5,&swMup,&swToothDn,&swChin,&swLine,&swTg1,&swTg4};
  for(Object* c:swFace.children)c->parent=&swFace;
  swRtLid3.children={&swRtChildLash};swRtChildLash.parent=&swRtLid3;swRtChildLash.position={-0.001f,0.002f,0.f};
  swLid3.position={-0.052f,0.030f,0.025f};swLash3.position={-0.053f,0.032f,0.026f};swIrisSd.position={-0.046f,0.029f,0.025f};swRtLid3.position={-0.052f,0.030f,-0.025f};
  const auto restLid3=swLid3.position,restLash3=swLash3.position,restIrisSd=swIrisSd.position,restRtChildLash=swRtChildLash.position;
  swTg4.children={&swTgChain};swTgChain.parent=&swTg4;swTgChain.position={-0.005f,0.f,0.f};
  swEyeL.position={-0.044f,0.015f,0.0243f};swEyeR.position={-0.044f,0.015f,-0.0243f};
  swL1.position={0.01302f,0.07085f,0.01509f};swR1.position={0.01302f,0.07085f,-0.01509f};
  swDn5.position={0.01432f,0.07360f,0.00957f};swDn8.position={0.01520f,0.07630f,0.00222f};swMdn.position={0.01543f,0.07652f,0.f};
  swUp5.position={0.01215f,0.07632f,0.00875f};swMup.position={0.01220f,0.08079f,0.f};
  swToothDn.position={0.01512f,0.05983f,0.f};swChin.position={0.04317f,0.06352f,0.f};swLine.position={0.01324f,0.07702f,0.f};
  swTg1.position={0.00986f,0.03594f,0.f};swTg4.position={0.01214f,0.06409f,0.f};
  const auto restMdn=swMdn.position,restDn8=swDn8.position,restDn5=swDn5.position,restL1=swL1.position,restMup=swMup.position;
  const auto restTooth=swToothDn.position,restLine=swLine.position,restTg1=swTg1.position,restTg4=swTg4.position,restTgChain=swTgChain.position;
  spawnedCharacter=SpawnCharacterState{};spawnedCharacter.object=&swGo;spawnedCharacter.identity="chr_0040_sweetpie";
  selectedIdentity="chr_0040_sweetpie";workflow.draft.target="chr_0040_sweetpie";
  ahegao=AhegaoRuntime{};
  ahegao.settings.mouthMode=2; // Climax open, tongue off first
  ahegao.settings.tongueMode=0;
  for(int i=0;i<90;++i){RemoveAhegaoLayer();PumpAhegao(1.f/60.f);}
  Check(ahegao.calibratedMouth.size()==9&&ahegao.tongues.size()==2,
        "Sweetpie 8-segment mouth binds all lip/tooth/chin bones and deduplicates chained tongue children");
  const float dropL1=swL1.position.x-restL1.x,dropDn5=swDn5.position.x-restDn5.x;
  const float dropDn8=swDn8.position.x-restDn8.x,dropMdn=swMdn.position.x-restMdn.x;
  Check(dropL1>0.0008f&&dropDn5>dropL1&&dropDn8>dropDn5&&dropMdn>=dropDn8,
        "Sweetpie lower lip segments 1..5..8..Mdn form a smooth monotonic downward arch without pinned spikes");
  Check(swMup.position.x<restMup.x&&swToothDn.position.x>restTooth.x+0.003f&&PoseMath::SamePosition(swLine.position,restLine),
        "upper lip center lifts slightly, lower teeth drop cleanly, and lineJoint stays untouched");
  Check(swTg4.position.x>restTg4.x+0.002f&&swTg4.position.y<restTg4.y&&PoseMath::SamePosition(swTgChain.position,restTgChain),
        "with tongue toggle off, oral-cavity tongue drops naturally inside mouth without double-moving child segments");
  ahegao.settings.tongueMode=2; // Turn on subtle inner-lip tongue
  for(int i=0;i<90;++i){RemoveAhegaoLayer();PumpAhegao(1.f/60.f);}
  const float tgFwd=swTg4.position.y-restTg4.y;
  Check(tgFwd>0.0020f&&tgFwd<0.0050f&&PoseMath::SamePosition(swTg4.position,AhegaoExpression::Add(restTg4,AhegaoExpression::Subtract(swTg1.position,restTg1)))&&
        PoseMath::SameRotation(swTg4.rotation,{}),
        "with tongue toggle on, all root tongue segments glide ~3.5mm to inner lower lip with zero rotation twist");
  // Verify ClimaxPreset 3 (迷離沉淪 Stage 3 -> Img 9) drives upper-eyelid half-close (半目) + iris shadow + upward gaze + V-mouth.
  ahegao.settings={};ahegao.settings.climaxPreset=3;ahegao.settings.presetStage=3;
  for(int i=0;i<90;++i){RemoveAhegaoLayer();PumpAhegao(1.f/60.f);}
  Check(swLid3.position.x>restLid3.x+0.0007f&&swLid3.position.y>restLid3.y&&
        swLash3.position.x>restLash3.x+0.0007f&&swIrisSd.position.x>restIrisSd.x+0.0003f&&
        PoseMath::SamePosition(swRtChildLash.position,restRtChildLash),
        "ClimaxPreset 3 Stage 3 lowers upper eyelid and iris shadow cleanly without double-moving child EyelashJoints");
  ResetExpressionSettings();
  for(int i=0;i<240;++i){RemoveAhegaoLayer();PumpAhegao(1.f/30.f);}
  RemoveAhegaoLayer();
  Check(!ahegao.pins&&PoseMath::SamePosition(swMdn.position,restMdn)&&PoseMath::SamePosition(swDn5.position,restDn5)&&
        PoseMath::SamePosition(swToothDn.position,restTooth)&&PoseMath::SamePosition(swTg4.position,restTg4)&&
        PoseMath::SamePosition(swLid3.position,restLid3)&&PoseMath::SamePosition(swIrisSd.position,restIrisSd),
        "resetting expressions restores all Sweetpie 8-segment lip, tooth, upper-lid, and tongue bones cleanly");
  spawnedCharacter=std::move(savedSpawn);selectedIdentity=savedSelected;workflow.draft=savedDraft;
 }
 {
  // Breast physics binds chr_0017_yvonne, falls back from despawned manual target to active partner, and follows pose.targetModel on hotkeys.
  auto savedBreast=std::move(breast);auto savedHooks=breastHooks;auto savedDraft=workflow.draft;auto savedSelected=selectedIdentity;auto savedSpawn=std::move(spawnedCharacter);
  Object yvGo{"chr_0017_yvonne_postmodel(Clone)#spawn"},yvRoot{"root"},yvSpine{"Bip001_Spine2"},yvHead{"Bip001_Head"},yvClavL{"Bip001_L_Clavicle"},yvClavR{"Bip001_R_Clavicle"},yvBrL{"breast_L_01_jnt"},yvBrR{"breast_R_01_jnt"};
  yvGo.children={&yvRoot};yvRoot.children={&yvSpine};yvSpine.parent=&yvRoot;yvSpine.position={0.f,1.1f,0.f};
  yvSpine.children={&yvHead,&yvClavL,&yvClavR,&yvBrL,&yvBrR};
  for(Object* c:yvSpine.children)c->parent=&yvSpine;
  yvHead.position={0.f,1.4f,0.f};yvClavL.position={-0.12f,1.3f,0.f};yvClavR.position={0.12f,1.3f,0.f};
  yvBrL.position={-0.07f,1.15f,0.09f};yvBrR.position={0.07f,1.15f,0.09f};
  spawnedCharacter=SpawnCharacterState{};spawnedCharacter.object=&yvGo;spawnedCharacter.identity="chr_0017_yvonne";
  workflow.draft.target="chr_0017_yvonne";
  selectedIdentity="chr_0017_yvonne";
  breast=BreastRuntime{};breastHooks.ready=true;
  breast.enabled=true;breast.automatic=false;breast.manual="chr_0039_mimino"; // Despawned manual character falls back to active partner
  for(int i=0;i<60;++i){
   RemoveBreastLayer();
   yvSpine.position={0.f,1.1f+0.03f*std::sin(float(i)*0.22f),0.f};
   PumpBreast(1.f/60.f);
  }
  Check(breast.identity=="chr_0017_yvonne"&&breast.outputDegrees>0.2f&&!PoseMath::SameRotation(yvBrR.rotation,{}),
        "Yvonne binds and jiggles even when manual selection was left on a despawned character");
  RemoveBreastLayer();
  // Local joint positions from Yvonne's bind reference, in the upright torso basis.
  yvHead.position={0,.2778f,-.0316f};yvClavL.position={-.0144f,.1726f,-.0263f};yvClavR.position={.0144f,.1726f,-.0263f};
  yvBrL.position={-.0412f,.057f,.0174f};yvBrR.position={.0412f,.057f,.0174f};
  for(auto* joint:yvSpine.children)joint->hierarchical=true;
  breast.chestReferenceReady=false;yvSpine.rotation={};PumpBreast(1.f/60);RemoveBreastLayer();
  for(float side:{-1.f,1.f}){
   yvSpine.rotation=BreastPhysics::RotationVector({0,0,side*1.5707963f});
   const auto right=WorldPosition(&yvBrR),left=WorldPosition(&yvBrL);
   PumpBreast(1.f/60);
   auto moved=WorldPosition(&yvBrR);
   Check(std::abs(right.y-moved.y-.03f)<.001f&&std::abs(left.y-WorldPosition(&yvBrL).y-.03f)<.001f,"Yvonne: both breast pivots drop three world cm on either side");
   ReplayBreastTarget();ReplayBreastTarget();
   Check(PoseMath::SamePosition(moved,WorldPosition(&yvBrR)),"callbacks do not accumulate side drop");
   RemoveBreastLayer();Check(PoseMath::SamePosition(right,WorldPosition(&yvBrR))&&PoseMath::SamePosition(left,WorldPosition(&yvBrL)),"removing side drop restores both animated pivots");
  }
  yvSpine.rotation={};const auto standing=WorldPosition(&yvBrR);PumpBreast(1.f/60);
  Check(PoseMath::SamePosition(standing,WorldPosition(&yvBrR)),"upright chest restores authored pivot height");
  // Also verify automatic mode follows active pose.targetModel even when workflow.draft.target is on another character (hotkey preset).
  ClearBreast();
  Check(breast.scanned==0,"clearing an active breast binding resets scan timer so next BeginPose rebinds on frame 1");
  breast.automatic=true;breast.manual.clear();workflow.draft.target="chr_0025_ardelia";
  auto savedTargetModel=pose.targetModel;auto savedRevRoot=pose.reverse.root;auto savedRevLease=pose.reverse.lease;auto savedPosePins=std::move(pose.pins);
  pose.pins=std::make_unique<Pins>();pose.targetModel=&yvGo;pose.reverse.root=&yvRoot;pose.reverse.lease=leases->acquire(&yvRoot,id);
  PumpBreast(1.f/60.f);
  Check(breast.identity=="chr_0017_yvonne"&&breast.root==&yvRoot,"automatic breast physics follows active hotkey pose.targetModel when draft.target differs");
  const auto previousMode=pose.mode;const auto previousClip=pose.clip;const bool previousPaused=pose.clipPaused;
  pose.mode=Mode::Custom;pose.clip=std::make_shared<ImportedAnimation::Clip>();pose.clip->targetActor=1;pose.clipPaused=true;
  RemoveBreastLayer();yvSpine.rotation=BreastPhysics::RotationVector({0,0,1.5707963f});
  const auto pausedBase=WorldPosition(&yvBrR);
  for(int i=0;i<120;++i){RemoveBreastLayer();PumpBreast(1.f/60);}
  Check(BreastContext().paused&&std::abs(pausedBase.y-WorldPosition(&yvBrR).y-.03f)<.001f,"paused Yvonne keeps the measured world-space drop");
  pose.mode=previousMode;pose.clip=previousClip;pose.clipPaused=previousPaused;
  ClearBreast();leases->release(&yvRoot,id,pose.reverse.lease);
  pose.pins=std::move(savedPosePins);pose.targetModel=savedTargetModel;pose.reverse.root=savedRevRoot;pose.reverse.lease=savedRevLease;
  breast=std::move(savedBreast);breastHooks=savedHooks;spawnedCharacter=std::move(savedSpawn);selectedIdentity=savedSelected;workflow.draft=savedDraft;
 }
 {
  auto saved=spawnContracts;spawnContracts.resolved=true;helpers.string_new=GroupString;
  uintptr_t method=16001;
  for(auto* m:{&spawnContracts.ready,&spawnContracts.hash,&spawnContracts.load,&spawnContracts.get,&spawnContracts.clone,&spawnContracts.destroy,&spawnContracts.setActive})m->method_info=reinterpret_cast<void*>(method++);
  auto beforePins=pins;auto beforeOwners=owners;auto beforeRoot=root.position;
  presetBank.slots[0]=Presets::Entry{};presetBank.slots[0].enabled=true;
  auto groupClip=std::make_shared<ImportedAnimation::Clip>();groupClip->id="group_heads";groupClip->duration=.25f;
  for(int actor:{0,1})groupClip->tracks.push_back({actor,"Bip001_Head",{{0,{},{}},{.25f,PoseMath::Yaw20(),{}}},{}});
  animationLibrary[groupClip->id]=groupClip;presetBank.slots[0].animation="clip:"+groupClip->id;
  presetBank.slots[1]=presetBank.slots[0];workflow.draft.target="chr_0004_pelica";groupEnabled=true;
  TriggerPreset(0);Check(groupCount==1,"first hotkey creates a separate pair");
  workflow.draft.target="chr_0017_yvonne";root.position.x+=3;TriggerPreset(1);
  Check(groupCount==2&&visuals.size()==4,"second hotkey appends two new models");
  if(groupCount==2){
   Check(groupPairs[0]->entry.target!=groupPairs[1]->entry.target,"each pair keeps its selected partner");
   Check(groupPairs[0]->playback.root!=groupPairs[1]->playback.root,"independent roots");
   PumpGroupPairs(.02f);
   Check(groupCount==2&&groupPairs[0]->playback.placementTime>0&&groupPairs[1]->playback.placementTime>0,"both pair clocks advance");
   for(int i=0;i<20;++i)PumpGroupPairs(.02f);
   Check(groupCount==2&&groupPairs[0]->playback.loopCount&&groupPairs[1]->playback.loopCount,"both imported animations keep looping");
   if(groupCount==2){
    const auto initial=visuals[2]->root.rotation;
    PumpGroupPairs(.02f);
    Check(PoseMath::SameRotation(visuals[2]->root.rotation,initial),"generated main stays oriented during playback");
   }
   RemoveLastGroup();PumpGroupPairs(.02f);
   Check(groupCount==1&&!visuals[0]->destroyed&&visuals[2]->destroyed&&visuals[3]->destroyed,"remove latest leaves the first pair running");
  }
  SetGroupEnabled(false);PumpGroupPairs(.02f);
  Check(!groupCount&&pins==beforePins&&owners==beforeOwners,"group cleanup releases pins and leases");
  root.position=beforeRoot;spawnContracts=saved;visuals.clear();
 }
 {
  auto temp=std::filesystem::temp_directory_path()/("eai-pair-test-"+std::to_string(GetCurrentProcessId())+"-"+std::to_string(GetTickCount64()));
  auto previousAppData=_wgetenv(L"LOCALAPPDATA");std::wstring environment=previousAppData?previousAppData:L"";
  std::filesystem::create_directories(temp);SetEnvironmentVariableW(L"LOCALAPPDATA",temp.c_str());
  try{
   auto dir=PanelSettingsPath().parent_path()/"Animations";std::filesystem::create_directories(dir);
   std::ifstream fixture(INTERACTION_EXAMPLE_PATH);auto data=Presets::Json::parse(fixture);
   std::string key=data.at("id");auto source=dir/(key+".json");
   animationOrder.clear();animationLibrary.clear();pairedAnimations={};
   Check(ImportAnimation(data),"archive source clip imported");{std::ofstream file(source);file<<data.dump();}
   Presets::Entry entry;entry.enabled=true;entry.animation="clip:"+key;
   auto first=pairedAnimations.Create(entry,"original");entry.target="chr_0017_yvonne";
   Check(pairedAnimations.Add(first,entry),"archive test includes partner variant");
   auto original=pairedAnimations.Encode();auto bank=presetBank.Encode();
   auto archive=temp/L"分享.zip";ExportPairArchive(archive);
   data["name"]="local name";{std::ofstream file(source);file<<data.dump();}ImportAnimation(data);
   ImportPairArchive(archive);
   Check(pairedAnimations.pairs.size()==2&&pairedAnimations.Encode()["items"][0]==original["items"][0]&&presetBank.Encode()==bank,"archive append preserves original pair and hotkeys");
   const auto& added=pairedAnimations.pairs.back();
   Check(added.id!=first&&added.base.animation!=entry.animation&&added.variants.size()==2&&added.variants.at(entry.target).animation==added.base.animation,"conflicting clip and pair IDs remapped in all variants");
   Check(animationLibrary.at(key)->name=="local name"&&animationLibrary.contains(added.base.animation.substr(5)),"existing source survives name collision");
   animationLibrary.clear();animationOrder.clear();pairedAnimations={};std::filesystem::remove_all(dir);
   ImportPairArchive(archive);
   Check(pairedAnimations.pairs.size()==1&&animationLibrary.contains(key)&&std::filesystem::exists(source),"fresh machine needs no original source files");
   auto count=animationLibrary.size();auto snapshot=pairedAnimations.Encode();
   PairZip::Package bad;bad.Add(L"/pairs.json",snapshot.dump());bad.Save(temp/"bad.zip");
   bool rejected=false;try{ImportPairArchive(temp/"bad.zip");}catch(...){rejected=true;}
   Check(rejected&&pairedAnimations.Encode()==snapshot&&animationLibrary.size()==count,"missing ZIP dependency leaves libraries unchanged");
  }catch(const std::exception& e){std::fprintf(stderr,"ZIP test: %s\\n",e.what());Check(false,"portable pair archive round trip");}
  SetEnvironmentVariableW(L"LOCALAPPDATA",environment.empty()?nullptr:environment.c_str());std::filesystem::remove_all(temp);
 }
 {
  auto temp=std::filesystem::temp_directory_path()/("eai-migrate-test-"+std::to_string(GetCurrentProcessId())+"-"+std::to_string(GetTickCount64()));
  auto previousAppData=_wgetenv(L"LOCALAPPDATA");std::wstring environment=previousAppData?previousAppData:L"";
  std::filesystem::create_directories(temp);SetEnvironmentVariableW(L"LOCALAPPDATA",temp.c_str());
  try{
   Check(PanelSettingsPath()==EaiPaths::AppDataDir(temp)/L"overlay-settings.json","PanelSettingsPath uses AnimationImporter/Endfield");
   const auto legacy=EaiPaths::LegacyAppDataDir(temp),target=EaiPaths::AppDataDir(temp),sibling=temp/L"BetterEndfield"/L"Other";
   Check(!EaiPaths::HasLegacyAppData(temp),"missing legacy dir is ignored");
   std::filesystem::create_directories(legacy);
   Check(!EaiPaths::HasLegacyAppData(temp),"empty legacy dir does not trigger migration");
   std::filesystem::create_directories(legacy/L"Animations");
   std::filesystem::create_directories(sibling);
   {std::ofstream(sibling/L"keep.txt")<<"keep";}
   {std::ofstream(legacy/L"overlay-settings.json")<<"{\"v\":1}";}
   {std::ofstream(legacy/L"Animations"/L"a.json")<<"{\"id\":\"a\"}";}
   Check(EaiPaths::HasLegacyAppData(temp),"non-empty legacy dir detected");
   std::string err;
   Check(EaiPaths::MigrateLegacyAppData(temp,err)&&err.empty(),"atomic legacy migration succeeds");
   Check(!EaiPaths::HasLegacyAppData(temp)&&!std::filesystem::exists(legacy),"legacy Interaction folder removed after migration");
   Check(std::filesystem::exists(target/L"overlay-settings.json")&&std::filesystem::exists(target/L"Animations"/L"a.json"),"files moved to AnimationImporter/Endfield");
   Check(std::filesystem::exists(sibling/L"keep.txt"),"sibling folders under BetterEndfield preserved");
   std::filesystem::create_directories(legacy/L"Animations");
   {std::ofstream(legacy/L"overlay-settings.json")<<"{\"v\":2}";}
   {std::ofstream(legacy/L"Animations"/L"b.json")<<"{\"id\":\"b\"}";}
   Check(EaiPaths::MigrateLegacyAppData(temp,err)&&err.empty(),"merge migration when target exists succeeds");
   Check(!std::filesystem::exists(legacy),"legacy folder cleaned after merge migration");
   Check(std::filesystem::exists(target/L"Animations"/L"b.json")&&std::filesystem::exists(target/L"_MigrationBackup"),"merge migration moves new clips and backs up colliding files");
   std::string content;
   {std::ifstream in(target/L"overlay-settings.json");std::getline(in,content);}
   Check(content=="{\"v\":2}","migrated settings take precedence cleanly");
  }catch(const std::exception& e){std::fprintf(stderr,"Migrate test: %s\n",e.what());Check(false,"legacy data migration round trip");}
  SetEnvironmentVariableW(L"LOCALAPPDATA",environment.empty()?nullptr:environment.c_str());std::filesystem::remove_all(temp);
 }
 MoanContactGrace grace;
 Check(!grace.Active(true,false,100)&&grace.Active(true,true,101),"moan starts only after contact");
 Check(grace.Active(true,false,600)&&!grace.Active(true,false,601),"moan stops at 500 ms of separation");
 Check(grace.Active(true,true,700)&&grace.Active(true,true,1150)&&grace.Active(true,false,1649),"renewed contact extends moan without a gap");
 Check(!grace.Active(false,true,1650)&&!grace.Active(true,false,1651),"pause or climax cancels the grace period");
 return failures?1:0;
}



