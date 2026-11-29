#pragma once
#include "grip_settings.h"
#include "bone_settings.h"
#include "support_settings.h"
#include "mouth_contact.h"
#include <optional>
#include <nlohmann/json.hpp>
namespace Presets {
using Json=nlohmann::json;
inline bool Administrator(const std::string& id){return id=="chr_0003_endminf"||id=="chr_0002_endminm";}
struct Attachments {
 MouthContact::Attachment target=MouthContact::Attachment::Off;
 MouthContact::AttachmentOffsets offsets{};
 int volume=100;
 Json Encode()const{return {{"target",MouthContact::AttachmentKey(target)},{"offsets_cm",offsets},{"volume",volume}};}
 static std::optional<Attachments> Read(const Json& j){
  Attachments settings;
  const auto key=j.at("target").get<std::string>();
  const auto& keys=MouthContact::AttachmentKeys;
  auto selected=std::find(keys.begin(),keys.end(),key);
  if(selected==keys.end()||!j.at("volume").is_number_integer())return {};
  settings.target=static_cast<MouthContact::Attachment>(selected-keys.begin());
  settings.volume=j.at("volume").get<int>();
  if(settings.volume<0||settings.volume>100)return {};
  const auto& offsets=j.at("offsets_cm");
  if(!offsets.is_array()||offsets.size()!=settings.offsets.size())return {};
  for(size_t row=0;row<settings.offsets.size();++row){
   if(!offsets[row].is_array()||offsets[row].size()!=3)return {};
   for(size_t axis=0;axis<3;++axis){
    const auto value=offsets[row][axis].get<float>();
    if(!std::isfinite(value)||std::abs(value)>MouthContact::AttachmentOffsetLimits[axis])return {};
    settings.offsets[row][axis]=value;
   }
  }
  return settings;
 }
};
struct Entry {bool enabled=false;std::string pairId,name,controlled="chr_0003_endminf",target="chr_0004_pelica",animation="handshake",support="none",controlledAnimation="none",controlledPose="inherit",controlledSupport="none";Grip::Settings grip;Bones::Settings bones;std::optional<Attachments> attachment,ryuAttachment;
 Json AttachmentJson()const{return attachment?attachment->Encode():Json(nullptr);}
 Json RyuAttachmentJson()const{return ryuAttachment?ryuAttachment->Encode():Json(nullptr);}
};
struct Bank {bool enabled=true;std::array<Entry,9> slots;
 Json Encode()const{Json entries=Json::array();for(const auto& p:slots)entries.push_back({{"pair_id",p.pairId},{"enabled",p.enabled},{"name",p.name},{"controlled",p.controlled},{"target",p.target},{"animation",p.animation},{"controlled_animation",p.controlledAnimation},{"controlled_pose",p.controlledPose},{"controlled_support",p.controlledSupport},{"support_mode",p.support},{"grip_values",p.grip.Encode()},{"bone_offsets",p.bones.Encode()},{"attachment",p.AttachmentJson()},{"ryu_attachment",p.RyuAttachmentJson()}});return {{"schema",2},{"enabled",enabled},{"slots",entries}};}
 bool Read(const Json& source){try{Json j=source;if(j.is_object()&&j.value("schema",0)==1&&j.contains("slots")&&j["slots"].is_array()&&j["slots"].size()==8){j["schema"]=2;j["enabled"]=false;for(auto& slot:j["slots"]){auto original=slot.at("controlled").get<std::string>();if(original!="chr_0004_pelica")return false;Grip::Settings grip;Bones::Settings bones;if(!grip.Read(Json{{"grip_values",slot.at("grip_values")}}.dump()))return false;if(slot.at("target")=="chr_0003_endminf"){slot["target"]=original;for(int i=0;i<21;++i)std::swap(grip.values[i],grip.values[i+21]);}else{Grip::Settings defaults;std::copy_n(defaults.values.begin(),21,grip.values.begin());}slot["controlled"]="chr_0003_endminf";slot["grip_values"]=grip.Encode();}j["slots"].push_back(Bank{}.Encode()["slots"][8]);}if(!j.is_object()||j.at("schema")!=2||!j.at("enabled").is_boolean()||!j.at("slots").is_array()||j.at("slots").size()!=9)return false;Bank candidate;candidate.enabled=j.at("enabled").get<bool>();for(int i=0;i<9;++i){const auto& v=j.at("slots").at(i);auto& p=candidate.slots[i];if(!v.at("enabled").is_boolean())return false;p.enabled=v.at("enabled").get<bool>();p.name=v.at("name").get<std::string>();p.pairId=v.value("pair_id",std::string{});if(p.pairId.size()>80||p.pairId.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_-")!=std::string::npos)return false;p.controlled=v.at("controlled").get<std::string>();p.target=v.at("target").get<std::string>();p.animation=v.at("animation").get<std::string>();p.controlledAnimation=v.value("controlled_animation",std::string("none"));p.controlledPose=v.value("controlled_pose",std::string("inherit"));p.controlledSupport=Support::Normalize(v.value("controlled_support",std::string("none")));if(!Support::Valid(p.controlledSupport))return false;bool mainCustom=p.controlledAnimation.starts_with("clip:")&&p.controlledAnimation.size()>5&&p.controlledAnimation.size()<=85&&p.controlledAnimation.substr(5).find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_-")==std::string::npos;if(!mainCustom&&p.controlledAnimation!="none")return false;if(p.controlledPose!="inherit"&&p.controlledPose!="none"&&p.controlledPose!="imported"&&p.controlledPose!="standing"&&p.controlledPose!="waist_hold"&&p.controlledPose!="front_waist"&&p.controlledPose!="back_waist"&&p.controlledPose!="head_pat")return false;p.support=Support::Normalize(v.value("support_mode",std::string("none")));if(!Support::Valid(p.support))return false;if(p.name.size()>160||!Administrator(p.controlled)||p.target.size()>120||!p.target.starts_with("chr_")||p.target.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_")!=std::string::npos)return false;bool custom=p.animation.starts_with("clip:")&&p.animation.size()>5&&p.animation.size()<=85&&p.animation.substr(5).find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_-")==std::string::npos;if(!custom&&p.animation!="handshake"&&p.animation!="standing"&&p.animation!="mutual"&&p.animation!="lookat"&&p.animation!="head")return false;if(!p.grip.Read(Json{{"grip_values",v.at("grip_values")}}.dump()))return false;if(v.contains("bone_offsets")&&!p.bones.Read(v.at("bone_offsets")))return false;if(v.contains("attachment")&&!v.at("attachment").is_null()){p.attachment=Attachments::Read(v.at("attachment"));if(!p.attachment)return false;}if(v.contains("ryu_attachment")&&!v.at("ryu_attachment").is_null()){p.ryuAttachment=Attachments::Read(v.at("ryu_attachment"));if(!p.ryuAttachment)return false;}}*this=candidate;return true;}catch(...){return false;}}
};
inline std::string Identity(const std::string& name){auto at=name.find("_postmodel(");return at==std::string::npos?std::string{}:name.substr(0,at);}
inline bool Rising(bool down,bool& previous){bool edge=down&&!previous;previous=down;return edge;}
}
