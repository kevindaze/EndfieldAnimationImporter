// Unity Matrix4x4 stores columns consecutively. JSON uses explicit row arrays.
struct ReferenceMatrix {float m[16]{};};
float MatrixDet3x3(const ReferenceMatrix& matrix){
 const auto a=[&](int r,int c){return double(matrix.m[c*4+r]);};
 return float(a(0,0)*(a(1,1)*a(2,2)-a(1,2)*a(2,1))-a(0,1)*(a(1,0)*a(2,2)-a(1,2)*a(2,0))+a(0,2)*(a(1,0)*a(2,1)-a(1,1)*a(2,0)));
}
bool IsShadowProxyRendererName(std::string_view name){
 std::string lower;lower.reserve(name.size());
 for(unsigned char c:name)lower+=char(c>='A'&&c<='Z'?c-'A'+'a':c);
 return lower.find("shadowproxy")!=std::string::npos||lower.find("shadow_proxy")!=std::string::npos||
        lower.find("hairshadow")!=std::string::npos||lower.find("eyeshadow")!=std::string::npos;
}
Presets::Json MatrixJson(const ReferenceMatrix& matrix){
 auto result=Presets::Json::array();for(int row=0;row<4;++row){auto values=Presets::Json::array();for(int col=0;col<4;++col){float value=matrix.m[col*4+row];if(!std::isfinite(value))throw std::runtime_error("Non-finite bind matrix");values.push_back(value);}result.push_back(values);}return result;
}
// Unweighted humanoid drivers on verified prefabs reconstruct from serialized rest links
// independent of live gameplay animation offsets or world-coordinate float32 precision.
void AddVerifiedBindLinks(Presets::Json& data){
 struct BindLink {const char* character;const char* parent;const char* bone;std::array<float,3> position;std::array<float,4> rotation;};
 static const BindLink links[]{
  {"chr_0011_seraph","Bip001_Pelvis","Bip001_L_Thigh",{5.2154046e-08f,1.5127063e-07f,.07579997f},{.0010514258f,.99999774f,-.0018385173f,-1.5388357e-06f}},
  {"chr_0011_seraph","Bip001_Pelvis","Bip001_R_Thigh",{-5.2154057e-08f,-6.931424e-08f,-.07579997f},{.0010514258f,.99999774f,.0018385671f,2.2779566e-06f}},
  {"chr_0011_seraph","Bip001_Pelvis","Bip001_Spine",{-.08594471f,.026120916f,-3.5390258e-08f},{-1.404249e-06f,-2.814625e-07f,-.00039866276f,1.f}},
  {"chr_0036_jsspsi","Bip001_L_Thigh","Bip001_L_Thigh_bend_jnt",{0.f,0.f,0.f},{0.f,0.f,0.f,1.f}},
  {"chr_0036_jsspsi","Bip001_R_Thigh","Bip001_R_Thigh_bend_jnt",{0.f,0.f,0.f},{0.f,0.f,0.f,1.f}},
  {"chr_0036_jsspsi","Bip001_L_Calf","Bip001_L_Calf_bend_jnt",{0.f,0.f,0.f},{0.f,0.f,0.f,1.f}},
  {"chr_0036_jsspsi","Bip001_R_Calf","Bip001_R_Calf_bend_jnt",{0.f,0.f,0.f},{0.f,0.f,0.f,1.f}},
  {"chr_0039_mimino","Bip001_L_UpperArm","Bip001_L_UpperArm_SP_twist_0",{0.f,0.f,0.f},{0.f,0.f,0.f,1.f}},
  {"chr_0039_mimino","Bip001_R_UpperArm","Bip001_R_UpperArm_SP_twist_0",{0.f,0.f,0.f},{0.f,0.f,0.f,1.f}},
  {"chr_0040_sweetpie","Bip001_L_UpperArm","Bip001_L_UpperArm_SP_twist_0",{0.f,0.f,0.f},{0.f,0.f,0.f,1.f}},
  {"chr_0040_sweetpie","Bip001_R_UpperArm","Bip001_R_UpperArm_SP_twist_0",{0.f,0.f,0.f},{0.f,0.f,0.f,1.f}},
  {"chr_0040_sweetpie","Bip001_L_Thigh","Bip001_L_Thigh_SP_twist_0",{0.f,0.f,0.f},{0.f,0.f,0.f,1.f}},
  {"chr_0040_sweetpie","Bip001_R_Thigh","Bip001_R_Thigh_SP_twist_0",{0.f,0.f,0.f},{0.f,0.f,0.f,1.f}},
  {"chr_0040_sweetpie","Bip001_L_Calf","Bip001_L_Calf_SP_twist_0",{0.f,0.f,0.f},{0.f,0.f,0.f,1.f}},
  {"chr_0040_sweetpie","Bip001_R_Calf","Bip001_R_Calf_SP_twist_0",{0.f,0.f,0.f},{0.f,0.f,0.f,1.f}}
 };
 std::unordered_map<std::string,std::string> namesByKey;
 for(const auto& bone:data["bones"])namesByKey.emplace(bone.at("key").get<std::string>(),bone.at("name").get<std::string>());
 for(auto& bone:data["bones"]){
  const auto role=bone.at("actor")==0?"controlled":"partner";
  const auto character=data.value(role,std::string{});
  const auto parentKey=bone.value("parent_key",std::string{});
  const auto parentIt=namesByKey.find(parentKey);
  if(parentIt==namesByKey.end())continue;
  for(const auto& link:links)if(character==link.character&&parentIt->second==link.parent&&bone.at("name")==link.bone){
   bone["verified_local_bind"]={{"position",link.position},{"rotation_xyzw",link.rotation}};
   break;
  }
 }
}
void CaptureMeshBindposes(Presets::Json& data,const std::vector<Pose::FullBone>& bones,int requiredActor=-1){
 if(!skinnedRenderer.type_object)throw std::runtime_error("SkinnedMeshRenderer metadata unavailable");
 for(auto key:{SharedMesh,MeshBones,BindPoses,LocalToWorld,WorldToLocal})if(!methods[key].resolved.method_info)throw std::runtime_error("Bind pose contract unavailable");
 Pins pins;std::map<void*,std::string> keys;for(auto& b:bones)keys[b.bone]=b.info.key;
 AddVerifiedBindLinks(data);
 data["mesh_bindposes"]=Presets::Json::array();
 for(size_t i=0;i<bones.size();++i){ReferenceMatrix world{};if(!Value(LocalToWorld,bones[i].bone,world))throw std::runtime_error("Bone world matrix unavailable");data["bones"][i]["world_matrix"]=MatrixJson(world);}

 for(int actor=0;actor<2;++actor){
  auto root=std::find_if(bones.begin(),bones.end(),[&](auto& b){return b.info.actor==actor&&b.info.name=="@root";});
  if(root==bones.end()){if(requiredActor<0||requiredActor==actor)throw std::runtime_error("Reference root missing");continue;}
  ReferenceMatrix rootInverse{};if(!Value(WorldToLocal,root->bone,rootInverse))throw std::runtime_error("Root matrix unavailable");
  // Root must be the Animator model root, so querying its owning GameObject is unnecessary:
  // traverse the already verified model hierarchy through its model GameObject.
  auto entity=pins.Keep(Call(Main));auto model=entity?pins.Keep(Call(Model,entity)):nullptr;auto go=model?pins.Keep(Call(ModelGo,model)):nullptr;
  if(actor==1){go=nullptr;EachPartner(pins,[&](void*,void* g,int){if(Presets::Identity(ObjectName(g))==workflow.draft.target){if(go)throw std::runtime_error("Ambiguous partner model");go=g;}});}
  if(!Living(go)){if(requiredActor<0||requiredActor==actor)throw std::runtime_error("Reference model unavailable");continue;}
  bool inactive=true;void* args[]{skinnedRenderer.type_object,&inactive};auto renderers=pins.Keep(Call(Components,go,args));int dim=0,count=0;void* lengthArgs[]{&dim};if(!renderers||!Value(Length,renderers,count,lengthArgs)||count<1||count>256)throw std::runtime_error("Skinned renderers unavailable");
  std::vector<Presets::Json> primaryRecords,shadowRecords;
  for(int i=0;i<count;++i){void* indexArgs[]{&i};auto renderer=pins.Keep(Call(Item,renderers,indexArgs));auto mesh=renderer?pins.Keep(Call(SharedMesh,renderer)):nullptr;auto palette=renderer?pins.Keep(Call(MeshBones,renderer)):nullptr;auto bind=mesh?pins.Keep(Call(BindPoses,mesh)):nullptr;if(!palette||!bind)continue;
   int n=0,m=0;if(!Value(Length,palette,n,lengthArgs)||!Value(Length,bind,m,lengthArgs)||n!=m||n<1||n>1200)continue;
   auto transform=pins.Keep(Call(ComponentTransform,renderer));ReferenceMatrix rendererWorld{};if(!transform||!Value(LocalToWorld,transform,rendererWorld))continue;
   const float det=MatrixDet3x3(rendererWorld);if(!std::isfinite(det)||det<=1e-9f)continue;
   const auto rendererName=ObjectName(renderer);
   auto record=Presets::Json{{"actor",actor},{"renderer",rendererName},{"root_world_to_local",MatrixJson(rootInverse)},{"renderer_local_to_world",MatrixJson(rendererWorld)},{"bones",Presets::Json::array()}};
   for(int j=0;j<n;++j){void* a[]{&j};auto bone=pins.Keep(Call(Item,palette,a));auto found=keys.find(bone);if(found==keys.end())continue;ReferenceMatrix matrix{};if(!Value(Item,bind,matrix,a))throw std::runtime_error("Bind matrix unavailable");record["bones"].push_back({{"key",found->second},{"name",ObjectName(bone)},{"inverse_bind_matrix",MatrixJson(matrix)}});}
   if(!record["bones"].empty())(IsShadowProxyRendererName(rendererName)?shadowRecords:primaryRecords).push_back(std::move(record));
  }
  auto& chosen=primaryRecords.empty()?shadowRecords:primaryRecords;
  for(auto& record:chosen)data["mesh_bindposes"].push_back(std::move(record));
 }
 if(data["mesh_bindposes"].empty())throw std::runtime_error("No mesh bind pose palettes");
 data["bind_pose_source"]="Unity.Mesh.bindposes";
}
