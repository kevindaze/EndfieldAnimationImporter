// ZIP part names are generated locally. The manifest never supplies a filesystem path.
std::set<std::string> PairedClipIds(const PairedAnimations::Library& library){
 std::set<std::string> ids;
 for(const auto& pair:library.pairs){
  for(const auto* source:{&pair.base.animation,&pair.base.controlledAnimation}){
   if(source->starts_with("clip:"))ids.insert(source->substr(5));
  }
 }
 for(const auto& id:ids)if(id.empty()||id.size()>80||id.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_-")!=id.npos)
  throw std::runtime_error("配對動畫來源無效");
 return ids;
}
std::wstring ClipPart(const std::string& id){return L"/clips/"+std::wstring(id.begin(),id.end())+L".json";}
void ExportPairArchive(const std::filesystem::path& path){
 if(pairedAnimations.pairs.empty())throw std::runtime_error("尚未建立配對動畫");
 PairZip::Package package;
 package.Add(L"/pairs.json",pairedAnimations.Encode().dump());
 for(const auto& id:PairedClipIds(pairedAnimations)){
  auto source=PanelSettingsPath().parent_path()/"Animations"/(id+".json");
  if(!animationLibrary.contains(id)||!std::filesystem::is_regular_file(source))throw std::runtime_error("配對動畫缺少來源："+id);
  std::ifstream file(source,std::ios::binary);auto data=Presets::Json::parse(file);
  ImportedAnimation::Clip check;
  if(!check.Read(data)||check.id!=id)throw std::runtime_error("配對動畫來源無效："+id);
  package.Add(ClipPart(id),data.dump());
 }
 package.Save(path);
}
void ImportPairArchive(const std::filesystem::path& path){
 PairZip::Package package(path);PairedAnimations::Library incoming;
 if(!incoming.Read(Presets::Json::parse(package.Read(L"/pairs.json")))||incoming.pairs.empty())
  throw std::runtime_error("配對 ZIP 清單無效");
 if(incoming.pairs.size()+pairedAnimations.pairs.size()>1024)throw std::runtime_error("配對動畫數量已達上限");
 auto config=PanelSettingsPath();if(config.empty())throw std::runtime_error("無法讀取動畫資料夾");
 auto dir=config.parent_path()/"Animations";std::filesystem::create_directories(dir);
 auto nextLibrary=animationLibrary;auto nextOrder=animationOrder;auto nextPairs=pairedAnimations;
 std::map<std::string,std::string> remap;
 std::vector<std::filesystem::path> created;
 try{
  const auto dependencies=PairedClipIds(incoming);
  created.reserve(dependencies.size());
  for(const auto& source:dependencies){
   auto data=Presets::Json::parse(package.Read(ClipPart(source)));
   auto clip=std::make_shared<ImportedAnimation::Clip>();
   if(!clip->Read(data)||clip->id!=source)throw std::runtime_error("配對動畫來源無效："+source);
   // Windows treats device names as devices even with a .json extension.
   std::string upper=source;
   for(auto& c:upper)if(c>='a'&&c<='z')c=char(c-'a'+'A');
   const bool reserved=upper=="CON"||upper=="PRN"||upper=="AUX"||upper=="NUL"||
    (upper.size()==4&&(upper.starts_with("COM")||upper.starts_with("LPT"))&&upper.back()>='1'&&upper.back()<='9');
   const auto localId=reserved?"clip_"+source:source;
   auto existing=dir/(localId+".json");
   if(!reserved&&animationLibrary.contains(source)&&std::filesystem::is_regular_file(existing)){
    std::ifstream in(existing,std::ios::binary);
    if(Presets::Json::parse(in,nullptr,false)==data){remap[source]=source;continue;}
   }
   if(nextLibrary.size()>=128)throw std::runtime_error("動畫庫已達 128 個片段上限");
   std::string key=localId;
   for(unsigned suffix=1;nextLibrary.contains(key)||std::filesystem::exists(dir/(key+".json"));++suffix)
    key=localId.substr(0,60)+"_import_"+std::to_string(suffix);
   clip->id=key;data["id"]=key;
   auto target=dir/(key+".json");std::string bytes=data.dump();
   HANDLE file=CreateFileW(target.c_str(),GENERIC_WRITE,0,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr);
   if(file==INVALID_HANDLE_VALUE)throw std::runtime_error("無法保存動畫來源");
   created.push_back(target);DWORD written=0;
   bool ok=WriteFile(file,bytes.data(),static_cast<DWORD>(bytes.size()),&written,nullptr)&&written==bytes.size()&&FlushFileBuffers(file);
   CloseHandle(file);if(!ok)throw std::runtime_error("無法保存動畫來源");
   nextLibrary.emplace(key,clip);nextOrder.push_back(key);remap[source]=key;
  }
  for(auto& item:incoming.pairs){
   do{item.id="pair_"+std::to_string(nextPairs.next++);}while(nextPairs.Find(item.id));
   auto fix=[&](Presets::Entry& entry){
    entry.pairId=item.id;
    for(auto* source:{&entry.animation,&entry.controlledAnimation})if(source->starts_with("clip:"))*source="clip:"+remap.at(source->substr(5));
   };
   fix(item.base);for(auto& [role,entry]:item.variants)fix(entry);
   nextPairs.pairs.push_back(std::move(item));
  }
  std::swap(nextPairs,pairedAnimations);
  if(!SavePanelSettings()){std::swap(nextPairs,pairedAnimations);throw std::runtime_error("無法保存配對清單");}
 }catch(...){for(const auto& file:created)DeleteFileW(file.c_str());throw;}
 animationOrder.swap(nextOrder);animationLibrary.swap(nextLibrary);SaveAnimationOrder();pairedUiPending=true;
}

