#pragma once
#include <filesystem>
#include <fstream>
#include <optional>
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

namespace UiLanguagePreference {
enum class Language { Chinese, English, Japanese };
inline const char* Code(Language language){
 switch(language){
 case Language::English:return "en";
 case Language::Japanese:return "ja";
 default:return "zh-TW";
 }
}
inline std::optional<Language> Parse(const std::string& value){
 for(auto language:{Language::Chinese,Language::English,Language::Japanese})
  if(value==Code(language))return language;
 return {};
}
inline std::optional<Language> Load(const std::filesystem::path& path){
 try{
  std::ifstream in(path);
  std::string value;
  if(in>>value)return Parse(value);
 }catch(const std::exception&){}
 return {};
}
inline bool Save(const std::filesystem::path& path,Language language){
 try{
  if(path.empty())return false;
  std::filesystem::create_directories(path.parent_path());
  auto pending=path;
  pending+=L"."+std::to_wstring(GetCurrentProcessId())+L"."+std::to_wstring(GetCurrentThreadId())+L".tmp";
  {
   std::ofstream out(pending,std::ios::binary|std::ios::trunc);
   out<<Code(language);
   out.close();
   if(!out)return false;
  }
  if(MoveFileExW(pending.c_str(),path.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH))return true;
  std::filesystem::remove(pending);
 }catch(const std::exception&){}
 return false;
}
}
