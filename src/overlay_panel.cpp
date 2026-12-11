#include "support_settings.h"
#include "language_catalog.h"
#include <fstream>
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <Windows.h>
#include <windowsx.h>
#include <commdlg.h>
#include <shlobj.h>
#include "overlay_panel.h"
#include "free_camera_math.h"
#include "character_names.h"
#include "ui_language_preference.h"
#include "app_data_paths.h"
#include <atomic>
#include <map>
#include <mutex>
#include <sstream>
#include <filesystem>
namespace InteractionPanel {namespace {
HANDLE threadHandle=nullptr;DWORD threadId=0;std::atomic<HWND> panel{nullptr};std::atomic_bool visible{true},closing{false},mouseCaptured{false},editing{false},vrPanelOpen{false};Read readSnapshot=nullptr;Execute execute=nullptr;
std::mutex vrFrameMutex;std::vector<uint8_t> vrFrameBgra;int vrFrameW=0,vrFrameH=0;std::atomic_bool vrPrevTrigger{false};bool popupMenuOpen=false;
constexpr int vrSidebarWidth=96;
int vrSidebarHover=-1,vrSidebarPressed=-1;
struct VrPointerPacket{int x=0,y=0,wheel=0;bool down=false;bool prevDown=false;};
std::mutex vrPtrMutex;VrPointerPacket vrPtrPending{};std::atomic_bool vrPtrDirty{false};
UINT SafePopupMenu(HMENU menu,UINT flags,int x,int y,HWND window,LPTPMPARAMS params=nullptr){
 popupMenuOpen=true;
 auto res=::TrackPopupMenuEx(menu,flags,x,y,window,params);
 popupMenuOpen=false;
 return res;
}
#define TrackPopupMenuEx SafePopupMenu
HWND owner=nullptr;HINSTANCE instance=nullptr;HFONT font=nullptr,titleFont=nullptr,noteFont=nullptr;bool expanded=false;int page=1,animationDrag=-1,dropAnimation=-1;int selected=0,scroll=0,height=48,width=430,dragField=-1;int hover=-1,hoverX=-1,hoverY=-1;bool dragging=false;POINT dragFrom{};bool headerMoved=false;int pressed=-1;int offsetX=18,offsetY=70;
HWND attachmentMarkerWindow=nullptr,expressionGaugeWindow=nullptr,liquidOverlayWindow=nullptr;
std::mutex liquidOverlayMutex;
std::vector<EjaculationLiquid::ProjectedStrand> liquidStrandsPending;
std::vector<EjaculationLiquid::ProjectedDrop> liquidDropsPending;
std::atomic_bool liquidOverlayDirty{false};
std::atomic_bool liquidOverlayHasData{false};
HDC liquidMemDc=nullptr;HBITMAP liquidDib=nullptr;uint32_t* liquidPixels=nullptr;
int liquidDibW=0,liquidDibH=0;
bool liquidTimerOn=false;
constexpr wchar_t liquidClass[]=L"Endfield.Interaction.LiquidOverlay";
bool ownerWasEnabled=false,previousNum0=true,fileDialogOpen=false;RECT savedClip{};int cursorIncrements=0;std::wstring modalError;
SliderDrag sliderDrag;Snapshot snapshot;std::map<std::string,bool> groups{{"actor0",true},{"sectionActors",true},{"sectionCalibration",true},{"sectionBones",true},{"sectionPresets",true},{"sectionImport",true},{"sectionLibrary",true},{"partnerCalibration",true},{"mainCalibration",true},{"breastPhysics",true},{"exprStudio",false},{"exprStudioRole",true},{"exprStudioEyes",true},{"exprStudioVowels",true},{"exprStudioMouth",true},{"exprStudioBlushTongue",true},{"exprEyesBrows",true},{"exprMouthTongue",true},{"exprBlush",true},{"exprAutoReset",true},{"climaxSoundLink",true},{"climaxLiquidSection",true},{"externalControls",true},{"vrSection",true}};
struct Row {std::wstring label;Action action=Action::Stop;int index=0;float value=0;std::string group,boneKey;bool leftDisabled=false,rightDisabled=false,disabled=false,slider=false,notice=false,title=false,noteStyle=false,warning=false,paired=false;Action rightAction=Action::Stop;int rightIndex=0;std::wstring rightLabel;float low=0,high=1,step=.01f;int meshField=0;int y=0,depth=0,rowHeight=34;};std::vector<Row> rows;
std::wstring Wide(const std::string& text){if(text.empty())return {};int size=MultiByteToWideChar(CP_UTF8,0,text.c_str(),int(text.size()),nullptr,0);std::wstring result(size,L' ');MultiByteToWideChar(CP_UTF8,0,text.c_str(),int(text.size()),result.data(),size);return result;}
std::filesystem::path LanguagePath(){wchar_t path[MAX_PATH]{};if(FAILED(SHGetFolderPathW(nullptr,CSIDL_LOCAL_APPDATA,nullptr,SHGFP_TYPE_CURRENT,path)))return {};return EaiPaths::AppDataDir(std::filesystem::path(path))/L"ui-language.txt";}
void LoadLanguage(){if(auto saved=UiLanguagePreference::Load(LanguagePath()))EaiLanguage::language=*saved;}
void ChooseLanguage(HWND window){
 HMENU menu=CreatePopupMenu();if(!menu)return;
 const wchar_t* labels[]{L"中文（繁體）",L"English",L"日本語"};
 for(int i=0;i<3;++i)AppendMenuW(menu,MF_STRING|(int(EaiLanguage::language)==i?MF_CHECKED:0),i+1,labels[i]);
 POINT point{8,44};ClientToScreen(window,&point);
 auto choice=TrackPopupMenuEx(menu,TPM_RETURNCMD|TPM_NONOTIFY,point.x,point.y,window,nullptr);
 DestroyMenu(menu);
 if(choice){
  auto locale=static_cast<EaiLanguage::Language>(choice-1);
  if(UiLanguagePreference::Save(LanguagePath(),locale))EaiLanguage::language=locale;
  else modalError=L"Language preference could not be saved";
  InvalidateRect(window,nullptr,FALSE);
 }
}
const wchar_t* T(const wchar_t* text){
 if(EaiLanguage::language==EaiLanguage::Language::Chinese)return text;
 static std::map<std::wstring,std::wstring> translations[2];
 auto& cache=translations[EaiLanguage::language==EaiLanguage::Language::Japanese];
 auto [it,added]=cache.try_emplace(text);
 if(added)it->second=EaiLanguage::Translate(text);
 return it->second.c_str();
}
void SetExpanded(HWND window,bool open){if(open==expanded&&editing==open)return;
 if(open){if(!owner||!IsWindow(owner))return;GetClipCursor(&savedClip);ownerWasEnabled=IsWindowEnabled(owner)!=FALSE;SetWindowLongPtrW(window,GWL_EXSTYLE,GetWindowLongPtrW(window,GWL_EXSTYLE)&~LONG_PTR(WS_EX_NOACTIVATE));if(ownerWasEnabled)EnableWindow(owner,FALSE);ShowWindow(window,SW_SHOW);if(!SetForegroundWindow(window)){if(ownerWasEnabled)EnableWindow(owner,TRUE);SetWindowLongPtrW(window,GWL_EXSTYLE,GetWindowLongPtrW(window,GWL_EXSTYLE)|WS_EX_NOACTIVATE);expanded=false;editing=false;modalError=T(L"無法取得 UI 焦點，請按 Num0 重試");return;}SetFocus(window);ClipCursor(nullptr);cursorIncrements=0;while(cursorIncrements<16){++cursorIncrements;if(ShowCursor(TRUE)>=0)break;}SetCursor(LoadCursorW(nullptr,MAKEINTRESOURCEW(32512)));editing=true;expanded=true;modalError.clear();}
 else {DWORD pid=0;GetWindowThreadProcessId(GetForegroundWindow(),&pid);bool ourForeground=pid==GetCurrentProcessId();editing=false;expanded=false;ReleaseCapture();mouseCaptured=false;dragField=-1;dragging=false;while(cursorIncrements>0){ShowCursor(FALSE);--cursorIncrements;}if(ownerWasEnabled&&IsWindow(owner))EnableWindow(owner,TRUE);ownerWasEnabled=false;SetWindowLongPtrW(window,GWL_EXSTYLE,GetWindowLongPtrW(window,GWL_EXSTYLE)|WS_EX_NOACTIVATE);if(ourForeground&&IsWindow(owner)){SetForegroundWindow(owner);ClipCursor(&savedClip);}}
 scroll=0;if(execute)execute({Action::UiMode,0,open?1.f:0.f});
}
bool namingPair=false;
INT_PTR CALLBACK NameProc(HWND dialog,UINT msg,WPARAM w,LPARAM l){
 if(msg==WM_INITDIALOG){SetWindowLongPtrW(dialog,DWLP_USER,l);SetWindowTextW(dialog,namingPair?T(L"重新命名"):T(L"保存動畫片段"));CreateWindowW(L"STATIC",namingPair?T(L"配對動畫名稱："):T(L"動畫片段名稱："),WS_CHILD|WS_VISIBLE,12,12,240,20,dialog,nullptr,instance,nullptr);auto edit=CreateWindowExW(WS_EX_CLIENTEDGE,L"EDIT",namingPair?reinterpret_cast<std::wstring*>(l)->c_str():T(L"新動畫片段"),WS_CHILD|WS_VISIBLE|WS_TABSTOP|ES_AUTOHSCROLL,12,36,260,26,dialog,(HMENU)100,instance,nullptr);SendMessageW(edit,EM_SETLIMITTEXT,80,0);CreateWindowW(L"BUTTON",T(L"保存"),WS_CHILD|WS_VISIBLE|WS_TABSTOP|BS_DEFPUSHBUTTON,100,78,80,28,dialog,(HMENU)IDOK,instance,nullptr);CreateWindowW(L"BUTTON",T(L"取消"),WS_CHILD|WS_VISIBLE|WS_TABSTOP,192,78,80,28,dialog,(HMENU)IDCANCEL,instance,nullptr);SetFocus(edit);SendMessageW(edit,EM_SETSEL,0,-1);return FALSE;}
 if(msg==WM_COMMAND){if(LOWORD(w)==IDOK){wchar_t text[81]{};GetDlgItemTextW(dialog,100,text,81);if(!text[0])return TRUE;*reinterpret_cast<std::wstring*>(GetWindowLongPtrW(dialog,DWLP_USER))=text;EndDialog(dialog,IDOK);return TRUE;}if(LOWORD(w)==IDCANCEL){EndDialog(dialog,IDCANCEL);return TRUE;}}if(msg==WM_CLOSE){EndDialog(dialog,IDCANCEL);return TRUE;}return FALSE;
}
void SaveSlice(HWND window,Action action=Action::SliceSave){struct Template{DLGTEMPLATE dialog;WORD menu,klass,title;} layout{};layout.dialog.style=WS_POPUP|WS_CAPTION|WS_SYSMENU|DS_MODALFRAME;layout.dialog.cx=190;layout.dialog.cy=80;std::wstring name;fileDialogOpen=true;auto result=DialogBoxIndirectParamW(instance,&layout.dialog,window,NameProc,reinterpret_cast<LPARAM>(&name));fileDialogOpen=false;if(result==IDOK){int bytes=WideCharToMultiByte(CP_UTF8,0,name.data(),int(name.size()),nullptr,0,nullptr,nullptr);std::string text(bytes,' ');WideCharToMultiByte(CP_UTF8,0,name.data(),int(name.size()),text.data(),bytes,nullptr,nullptr);if(execute)execute({action,0,0,text});}}
void RenamePair(HWND window,const std::string& id,std::wstring name){struct Template{DLGTEMPLATE dialog;WORD menu,klass,title;} layout{};layout.dialog.style=WS_POPUP|WS_CAPTION|WS_SYSMENU|DS_MODALFRAME;layout.dialog.cx=190;layout.dialog.cy=80;namingPair=true;fileDialogOpen=true;auto result=DialogBoxIndirectParamW(instance,&layout.dialog,window,NameProc,reinterpret_cast<LPARAM>(&name));fileDialogOpen=false;namingPair=false;if(result==IDOK){int count=WideCharToMultiByte(CP_UTF8,0,name.data(),int(name.size()),nullptr,0,nullptr,nullptr);std::string text(count,' ');WideCharToMultiByte(CP_UTF8,0,name.data(),int(name.size()),text.data(),count,nullptr,nullptr);if(execute)execute({Action::PairRename,0,0,id,0,text});}}
void FileDialog(HWND window,Action action,int index=0){fileDialogOpen=true;wchar_t path[32768]{},module[32768]{};GetModuleFileNameW(instance,module,32768);const auto modRoot=std::filesystem::path(module).parent_path().parent_path().parent_path();std::wstring initial=(action==Action::ExpressionStudioExport?modRoot:modRoot/L"examples").wstring();if(action==Action::ImportFbx||action==Action::ImportControlledFbx){auto current=readSnapshot?readSnapshot():snapshot;auto remembered=current.animationImportFolders[action==Action::ImportControlledFbx?0:1];if(!remembered.empty()){auto folder=std::filesystem::path(std::u8string(remembered.begin(),remembered.end()));std::error_code error;if(std::filesystem::is_directory(folder,error))initial=folder.wstring();}}OPENFILENAMEW dialog{sizeof(dialog)};dialog.hwndOwner=window;dialog.lpstrFilter=(EaiLanguage::language==EaiLanguage::Language::Japanese?L"インタラクションアニメーション JSON\0*.json\0\0":EaiLanguage::language==EaiLanguage::Language::English?L"Interaction Animation JSON\0*.json\0\0":L"互動動畫 JSON\0*.json\0\0");dialog.lpstrInitialDir=initial.c_str();dialog.lpstrFile=path;dialog.nMaxFile=32768;dialog.Flags=OFN_FILEMUSTEXIST|OFN_PATHMUSTEXIST|OFN_NOCHANGEDIR;dialog.lpstrFilter=action==Action::Import?(EaiLanguage::language==EaiLanguage::Language::Japanese?L"インタラクションアニメーション JSON\0*.json\0\0":EaiLanguage::language==EaiLanguage::Language::English?L"Interaction Animation JSON\0*.json\0\0":L"互動動畫 JSON\0*.json\0\0"):action==Action::ExpressionStudioExport?(EaiLanguage::language==EaiLanguage::Language::Japanese?L"表情スタジオ JSON\0*.json\0\0":EaiLanguage::language==EaiLanguage::Language::English?L"Expression Studio JSON\0*.json\0\0":L"表情工作台 JSON\0*.json\0\0"):(EaiLanguage::language==EaiLanguage::Language::Japanese?L"調整設定 JSON\0*.json\0\0":EaiLanguage::language==EaiLanguage::Language::English?L"Calibration Settings JSON\0*.json\0\0":L"校準設定 JSON\0*.json\0\0");if((action==Action::ExportAnimation||action==Action::MainExportAnimation))dialog.lpstrFilter=(EaiLanguage::language==EaiLanguage::Language::Japanese?L"インタラクションアニメーション JSON\0*.json\0\0":EaiLanguage::language==EaiLanguage::Language::English?L"Interaction Animation JSON\0*.json\0\0":L"互動動畫 JSON\0*.json\0\0");if((action==Action::ImportFbx||action==Action::ImportControlledFbx))dialog.lpstrFilter=(EaiLanguage::language==EaiLanguage::Language::Japanese?L"FBX / VMD スケルトンアニメーション\0*.fbx;*.vmd\0\0":EaiLanguage::language==EaiLanguage::Language::English?L"FBX / VMD Skeletal Animation\0*.fbx;*.vmd\0\0":L"FBX / VMD 骨架動畫\0*.fbx;*.vmd\0\0");dialog.lpstrDefExt=(action==Action::ImportFbx||action==Action::ImportControlledFbx)?L"fbx":L"json";if(action==Action::Export)wcscpy_s(path,L"interaction-calibration.json");if(action==Action::ExpressionStudioExport){wcscpy_s(path,L"expression_studio.json");dialog.lpstrTitle=EaiLanguage::language==EaiLanguage::Language::English?L"Save Expression Studio JSON":T(L"另存表情工作台 JSON");}if((action==Action::ExportAnimation||action==Action::MainExportAnimation)){wcscpy_s(path,T(L"動畫.json"));dialog.lpstrTitle=EaiLanguage::language==EaiLanguage::Language::English?L"Save Clip As":T(L"另存動畫片段");}if(action==Action::PairImport||action==Action::PairExport){
 dialog.lpstrFilter=L"EAI ZIP\0*.zip\0\0";dialog.lpstrDefExt=L"zip";dialog.lpstrInitialDir=nullptr;
 dialog.lpstrTitle=action==Action::PairExport?T(L"匯出全部配對動畫"):T(L"匯入已配對動畫");
 if(action==Action::PairExport)wcscpy_s(path,L"EAI-pairs.zip");
}const bool isSave=(action==Action::PairExport||action==Action::Export||action==Action::ExpressionStudioExport||action==Action::ExportAnimation||action==Action::MainExportAnimation);if(isSave)dialog.Flags=OFN_OVERWRITEPROMPT|OFN_PATHMUSTEXIST|OFN_NOCHANGEDIR;
 if(isSave?GetSaveFileNameW(&dialog):GetOpenFileNameW(&dialog)){int bytes=WideCharToMultiByte(CP_UTF8,0,path,-1,nullptr,0,nullptr,nullptr);std::string text(bytes,'\0');WideCharToMultiByte(CP_UTF8,0,path,-1,text.data(),bytes,nullptr,nullptr);text.resize(bytes-1);if(execute)execute({action,index,0,text});}fileDialogOpen=false;}
void BlenderFolderDialog(HWND window){fileDialogOpen=true;auto init=CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED);BROWSEINFOW info{};info.hwndOwner=window;auto title=EaiLanguage::Translate(T(L"選擇 Blender 安裝資料夾（包含 blender.exe）"));info.lpszTitle=title.c_str();info.ulFlags=BIF_RETURNONLYFSDIRS|(SUCCEEDED(init)?BIF_NEWDIALOGSTYLE:0);auto item=SHBrowseForFolderW(&info);if(item){wchar_t path[MAX_PATH]{};if(SHGetPathFromIDListW(item,path)){auto bytes=std::filesystem::path(path).u8string();if(execute)execute({Action::BlenderFolder,0,0,std::string(bytes.begin(),bytes.end())});}CoTaskMemFree(item);}if(SUCCEEDED(init))CoUninitialize();fileDialogOpen=false;}
void Add(std::wstring label,Action action,int index=0,float value=0){Row row;row.label=std::move(label);row.action=action;row.index=index;row.value=value;rows.push_back(row);}
bool Group(std::string key,std::wstring label,std::wstring contents=L"",int depth=0){Row row;row.label=(groups[key]?T(L"－ 收起 "):T(L"＋ 展開 "))+label;if(!contents.empty())row.label+=L" · "+contents;row.group=key;row.depth=depth;rows.push_back(row);return groups[key];}
void Notice(std::wstring label,int depth=0){Row row;row.depth=depth;row.label=label;row.notice=true;row.noteStyle=true;row.rowHeight=24;rows.push_back(row);}
std::vector<std::pair<std::string,std::wstring>> MotionChoices(bool main=false){std::vector<std::pair<std::string,std::wstring>> choices{{"handshake",T(L"內建握手")},{"standing",T(L"雙角色站位")},{"mutual",T(L"雙向對視")},{"lookat",T(L"管理員看向對方")},{"head",T(L"頭部測試")}};if(main)choices={{"none",T(L"無")}};for(size_t i=0;i<snapshot.animations.size();++i)if(i<snapshot.animationActors.size()&&snapshot.animationActors[i]==(main?0:1))choices.push_back({snapshot.animations[i],i<snapshot.animationNames.size()?Wide(snapshot.animationNames[i]):Wide(snapshot.animations[i])});return choices;}
void ChooseSupport(HWND window,int y,bool main=false){HMENU menu=CreatePopupMenu();if(!menu)return;for(size_t i=0;i<Support::Modes.size();++i)AppendMenuW(menu,MF_STRING|((main?snapshot.mainSupport:snapshot.supportMode)==Support::Modes[i]?MF_CHECKED:0),UINT_PTR(i+1),EaiLanguage::Translate(Wide(Support::Label(Support::Modes[i]))).c_str());POINT point{16,y+32};ClientToScreen(window,&point);auto chosen=TrackPopupMenuEx(menu,TPM_RETURNCMD|TPM_NONOTIFY|TPM_LEFTALIGN,point.x,point.y,window,nullptr);DestroyMenu(menu);if(chosen>0&&chosen<=Support::Modes.size()&&execute)execute({ActorAction(Action::SupportMode,main),0,0,Support::Modes[chosen-1]});}
std::wstring MotionLabel(){for(auto& choice:MotionChoices())if(choice.first==snapshot.draftAnimation)return choice.second;return Wide(snapshot.draftAnimation);}
void ChooseMotion(HWND window,int y,bool main=false){auto choices=MotionChoices(main);HMENU menu=CreatePopupMenu();if(!menu)return;for(size_t i=0;i<choices.size();++i)AppendMenuW(menu,MF_STRING|(choices[i].first==(main?snapshot.mainAnimation:snapshot.draftAnimation)?MF_CHECKED:0),UINT_PTR(i+1),EaiLanguage::Translate(choices[i].second).c_str());POINT point{16,y+32};ClientToScreen(window,&point);UINT chosen=TrackPopupMenuEx(menu,TPM_RETURNCMD|TPM_NONOTIFY|TPM_LEFTALIGN,point.x,point.y,window,nullptr);DestroyMenu(menu);if(chosen>0&&chosen<=choices.size()&&execute)execute({main?Action::ControlledMotion:Action::DraftMotion,0,0,choices[chosen-1].first});}
bool Section(const std::string& key,const std::wstring& label){bool open=Group(key,label);rows.back().title=true;rows.back().rowHeight=42;rows.back().label=(open?L"▼ ":L"▶ ")+label;return open;}
void Pair(std::wstring left,Action action,std::wstring right,Action other,int index=0,int otherIndex=0){Add(left,action,index);rows.back().paired=true;rows.back().rightLabel=right;rows.back().rightAction=other;rows.back().rightIndex=otherIndex;}
void Warning(std::wstring text){Notice(text);rows.back().warning=true;}
void Info(std::wstring text){Notice(text);rows.back().noteStyle=false;rows.back().rowHeight=34;}
std::wstring Seconds(float value){wchar_t text[40]{};swprintf_s(text,L"%.1f",value);return text;}
std::wstring AnimationName(const std::string& key){for(size_t i=0;i<snapshot.animations.size();++i)if(snapshot.animations[i]==key)return Wide(snapshot.animationNames[i]);if(key=="none")return T(L"無");if(key=="handshake")return T(L"內建握手");if(key=="standing")return T(L"站立");if(key=="lookat")return T(L"對視");if(key.starts_with("clip:"))return T(L"動畫缺失");return T(L"未選擇動畫");}
void ChooseManagerPreset(HWND window,int y){const std::vector<std::pair<std::string,std::wstring>> choices{{"none",T(L"無")},{"standing",T(L"站立")},{"front_waist",T(L"正面摟腰")},{"back_waist",T(L"背面摟腰")},{"head_pat",T(L"雙手摸頭")}};auto menu=CreatePopupMenu();if(!menu)return;for(size_t i=0;i<choices.size();++i)AppendMenuW(menu,MF_STRING|(choices[i].first==snapshot.fbxAction?MF_CHECKED:0),i+1,choices[i].second.c_str());POINT point{16,y+32};ClientToScreen(window,&point);auto chosen=TrackPopupMenuEx(menu,TPM_RETURNCMD|TPM_NONOTIFY,point.x,point.y,window,nullptr);DestroyMenu(menu);if(chosen&&chosen<=choices.size()&&execute)execute({Action::FbxAction,0,0,choices[chosen-1].first});}
void ChooseExpressionOption(HWND window,int y,Action action,int current,const std::vector<const wchar_t*>& options){
 if(vrPanelOpen.load()&&!options.empty()){if(execute)execute({action,(current+1)%int(options.size())});return;}
 auto menu=CreatePopupMenu();if(!menu)return;for(size_t i=0;i<options.size();++i)AppendMenuW(menu,MF_STRING|(int(i)==current?MF_CHECKED:0),i+1,T(options[i]));POINT point{16,y+32};ClientToScreen(window,&point);auto chosen=TrackPopupMenuEx(menu,TPM_RETURNCMD|TPM_NONOTIFY,point.x,point.y,window,nullptr);DestroyMenu(menu);if(chosen&&chosen<=options.size()&&execute)execute({action,int(chosen-1)});
}
void BuildCalibration(bool main){
 auto action=[&](Action a){return ActorAction(a,main);};
 float duration=main?snapshot.mainDuration:snapshot.timelineDuration,time=main?snapshot.mainTime:snapshot.timelineTime,start=main?snapshot.mainStart:snapshot.rangeStart,end=main?snapshot.mainEnd:snapshot.rangeEnd;
 bool paused=main?snapshot.mainPaused:snapshot.clipPaused,rangeLoop=main?snapshot.mainRangeLoop:snapshot.rangeLoop,playing=main?snapshot.mainActive:snapshot.timelineActive;
 auto first=rows.size();Add(T(L"選擇動畫：")+(main?AnimationName(snapshot.mainAnimation):MotionLabel())+L" ▼",main?Action::ControlledMotion:Action::DraftMotion);
 if(main?snapshot.mainBindingMismatch:snapshot.partnerBindingMismatch)Warning(T(L"（與初始綁定角色不同，可能導致動骨錯誤綁定。若有異常，選定想要的角色重新匯入動畫即可解決）"));
 Add(T(L"支撐模式：")+EaiLanguage::Translate(Wide(Support::Label(main?snapshot.mainSupport:snapshot.supportMode)))+L" ▼",action(Action::SupportMode));
 Pair((main?snapshot.mainLoop:snapshot.loopEnabled)?T(L"☑ 循環校準動畫"):T(L"☐ 循環校準動畫"),action(Action::Loop),snapshot.syncAnimations?T(L"☑ 同步主控/配角動畫"):T(L"☐ 同步主控/配角動畫"),Action::SyncAnimations);
 Pair(T(L"播放動畫"),action(Action::Preview),T(L"停止動畫"),action(Action::Stop));
 if(duration>0){Add(T(L"繼續／暫停播放時間軸"),action(paused?Action::TimelinePlay:Action::Pause));Row timeline;timeline.label=L"";timeline.action=action(Action::Seek);timeline.slider=true;timeline.value=time;rows.push_back(timeline);
 Pair(T(L"前一格"),action(Action::Step),T(L"後一格"),action(Action::Step),-1,1);
 if(Group(main?"mainTrim":"partnerTrim",T(L"動畫裁剪"))){Pair(T(L"標記起點：")+Seconds(start),action(Action::MarkIn),T(L"標記終點：")+Seconds(end),action(Action::MarkOut));
 Info(T(L"區間長度：")+Seconds(end-start)+T(L" 秒"));Pair(rangeLoop?T(L"☑ 區間循環"):T(L"☐ 區間循環"),action(Action::RangeLoop),T(L"重設區間"),action(Action::RangeReset));
 if(playing)Pair(T(L"保存動畫"),action(Action::SliceSave),T(L"另存動畫片段"),action(Action::ExportAnimation));}}
 for(size_t i=first;i<rows.size();++i)rows[i].depth=1;
}
void BuildAttachments(){
 if(!Group("attachmentSettings",T(L"吸附設定")))return;
 constexpr std::array labels{L"嘴部吸附",L"小穴吸附",L"左手吸附",L"右手吸附"};
 constexpr std::array axisLabels{L"偏移 X（cm）",L"偏移 Y（cm）",L"偏移 Z（cm）"};
 for(size_t i=0;i<labels.size();++i){
  const auto target=static_cast<int>(i+1);
  Add((snapshot.attachmentTarget==target?L"☑ ":L"☐ ")+std::wstring(T(labels[i])),Action::AttachmentToggle,target);
  for(int axis=0;axis<3;++axis){
   Row offset;
   offset.label=T(axisLabels[axis]);
   offset.action=Action::AttachmentTuning;
   offset.index=int(i)*3+axis;
   offset.slider=true;
   offset.depth=1;
   offset.value=snapshot.attachmentOffsets[i][axis];
   offset.high=MouthContact::AttachmentOffsetLimits[axis];
   offset.low=-offset.high;
   offset.step=.1f;
   rows.push_back(offset);
  }
 }
 Add(T(L"還原吸附預設"),Action::AttachmentReset);rows.back().depth=1;
 if(!snapshot.mouthContactStatus.empty())Notice(EaiLanguage::Translate(Wide(snapshot.mouthContactStatus)));
 Notice(T(L"調整後請保存當前角色的配對參數。"));
}
void Build(){rows.clear();if(!expanded)return;Add(L"",Action::ActorBar);Add(T(L"頁面"),Action::Page);rows.back().rowHeight=68;
 if(page==0){if(Section("sectionImport",T(L"導入動畫"))){Notice(T(L"匯入處理器"));Pair(snapshot.nativeAnimationImport?L"✓ EAI":L"EAI",Action::UseNativeImport,snapshot.nativeAnimationImport?L"Blender":L"✓ Blender",Action::UseBlenderImport);if(!snapshot.nativeAnimationImport){Add(T(L"選擇 Blender 資料夾"),Action::BlenderFolder);Notice(snapshot.blenderFolder.empty()?T(L"未找到 Blender，請選擇資料夾"):T(L"當前路徑：")+Wide(snapshot.blenderFolder));}Pair(T(L"導入主控 FBX / VMD"),Action::ImportControlledFbx,T(L"主控預設姿勢：")+(snapshot.fbxAction=="imported"?std::wstring(T(L"無")):snapshot.fbxAction=="head_pat"?std::wstring(T(L"雙手摸頭")):snapshot.fbxAction=="back_waist"?std::wstring(T(L"背面摟腰")):snapshot.fbxAction=="front_waist"?std::wstring(T(L"正面摟腰")):snapshot.fbxAction=="standing"?std::wstring(T(L"站立")):std::wstring(T(L"無")))+L" ▼",Action::FbxAction);Pair(T(L"導入配角 FBX / VMD"),Action::ImportFbx,T(L"導入配角 JSON"),Action::Import);Notice(T(L"VMD 使用內建骨架，只匯入動作。"));}for(int actor=0;actor<2;++actor){if(Section(actor==0?"mainLibrary":"partnerLibrary",actor==0?T(L"主控動畫列表"):T(L"互動動畫列表"))){int number=0;for(int i=0;i<int(snapshot.animations.size());++i)if((i<int(snapshot.animationActors.size())?snapshot.animationActors[i]:1)==actor)Add(std::to_wstring(++number)+L". "+Wide(snapshot.animationNames[i]),Action::ReorderAnimation,i);if(!number)Info(T(L"尚未導入動畫"));Notice(T(L"拖曳項目排序，右側按鈕刪除動畫。"));}}}
 else if(page==1){
 if(Section("sectionCalibration",T(L"校準模式"))){
 if(Group("pairedAnimations",T(L"已配對動畫"))){Pair(T(L"匯出全部配對動畫"),Action::PairExport,T(L"匯入已配對動畫"),Action::PairImport);for(size_t i=0;i<snapshot.pairedIds.size();++i){Add(Wide(snapshot.pairedNames[i]),Action::PairSelect,int(i));rows.back().boneKey=snapshot.pairedIds[i];}if(snapshot.pairedIds.empty())Info(T(L"尚未建立配對動畫"));}
 if(Group("partnerCalibration",T(L"配角動畫校準")))BuildCalibration(false);
 if(Group("mainCalibration",T(L"主控動畫校準")))BuildCalibration(true);
 Pair(T(L"匯出成配對動畫"),Action::Prepare,T(snapshot.pairRoleSupported?L"更新當前角色參數":L"新增支援當前角色"),Action::PairAddSupport);rows.back().leftDisabled=!snapshot.canCreatePair;rows.back().rightDisabled=!snapshot.canAddPair;
 Info(snapshot.selectedPair.empty()?T(L"尚未選擇配對動畫"):T(L"已選擇配對動畫"));
 Notice(T(L"播放：骨架設定即時套用；停止：還原角色並保留參數。"));Notice(T(L"支撐各自作用於主控或配角；跳躍請選不固定。"));Notice(T(L"時間軸：拖曳後暫停；每格 1/30 秒。"));Notice(T(L"每位支援幹員各自保存主控與互動角色的參數。"));
 if(!snapshot.exportPath.empty()){Notice(T(L"設定匯出路徑："));auto path=Wide(snapshot.exportPath);for(size_t offset=0;offset<path.size();offset+=60)Notice(path.substr(offset,60));}
 }
 if(Section("sectionBones",T(L"骨架設定"))){
Add(T(L"更新全部骨架（實際節點）"),Action::BoneScan);if(Group("fullSkeleton",T(L"全部骨架參數"),T(L"位移 XYZ、旋轉 XYZ、縮放 XYZ"))){if(snapshot.bones.empty())Notice(T(L"請先更新全部骨架，再回遊戲等待"));for(int actor:{1,0}){if(!Group("fullActor"+std::to_string(actor),actor==0?T(L"主控骨架"):T(L"互動角色"),T(L"所有實際骨架"),1))continue;Add(T(L"還原骨架預設"),Action::Reset,actor);rows.back().depth=2;std::vector<std::string> categories;for(auto& bone:snapshot.bones)if(bone.actor==actor&&std::find(categories.begin(),categories.end(),bone.group)==categories.end())categories.push_back(bone.group);for(auto& category:categories){if(!Group("fullCategory"+std::to_string(actor)+category,EaiLanguage::Translate(Wide(category)),T(L"展開查看骨架"),2))continue;for(auto& bone:snapshot.bones){if(bone.actor!=actor||bone.group!=category)continue;if(!Group("fullNode"+bone.key,bone.name=="@root"?T(L"整個人物（模型根節點）"):Wide(bone.name),T(L"9 個參數"),3))continue;for(int field=0;field<9;++field){if(field>=6&&!snapshot.scaleAvailable){if(field==6)Notice(T(L"縮放 API 不可用"),4);continue;}Row row;row.slider=true;row.action=Action::BoneValue;row.index=field;row.value=bone.values[field];row.boneKey=bone.key;row.depth=4;row.label=std::wstring(field<3?T(L"位移 "):field<6?T(L"旋轉 "):T(L"縮放 "))+L"XYZ"[field%3];rows.push_back(row);}}}}Add(T(L"全部還原預設"),Action::Reset,-2);rows.back().depth=1;}
 }
 BuildAttachments();
 if(Section("sectionPresets",T(L"互動預設"))){Add(snapshot.partnerAnimationReuse?T(L"☑ 啟用角色動畫互用"):T(L"☐ 啟用角色動畫互用"),Action::PartnerAnimationReuse);if(snapshot.partnerAnimationReuse)Warning(T(L"（與初始校準角色不同，因身高不同，一定會導致位置偏移，適合懶人）"));
 Add(T(L"選擇插槽：小鍵盤 ")+std::to_wstring(selected+1)+T(L"（點擊切換）"),Action::Save,-1);const auto& slot=snapshot.slots[selected];bool missing=slot.animation.starts_with("clip:")&&std::find(snapshot.animations.begin(),snapshot.animations.end(),slot.animation)==snapshot.animations.end()||slot.importedControlled&&std::find(snapshot.animations.begin(),snapshot.animations.end(),slot.controlledAnimation)==snapshot.animations.end();auto pairIt=std::find(snapshot.pairedIds.begin(),snapshot.pairedIds.end(),slot.pairId);auto pairLabel=pairIt==snapshot.pairedIds.end()?std::wstring(T(L"未設定")):Wide(snapshot.pairedNames[pairIt-snapshot.pairedIds.begin()]);Add(T(L"已配對動畫：")+pairLabel+L" ▼",Action::PairAssign,selected);Add(T(L"開始／停止互動"),Action::Start,selected);Add(T(L"保存設定"),Action::Save);
 if(Group("presets",T(L"九組預設列表"),T(L"開始／停止")))for(int i=0;i<9;++i)Add(T(L"小鍵盤 ")+std::to_wstring(i+1)+L" "+AnimationName(snapshot.slots[i].animation)+(snapshot.slots[i].enabled?T(L" [開始／停止]"):T(L" [空白]")),Action::Start,i);
 Notice(T(L"小鍵盤 1～9 觸發已設定插槽，需開啟 Num Lock。"));}
 Pair(std::wstring(snapshot.groupEnabled?L"☑ ":L"☐ ")+T(L"群P模式"),Action::GroupToggle,std::wstring(T(L"刪除最後一組"))+L" ("+std::to_wstring(snapshot.groupCount)+L")",Action::GroupRemove);
 rows.back().rightDisabled=snapshot.groupCount==0;
 }
 if(page==2){
  if(Section("vrSection",T(L"VR 串流（OpenXR）"))){
   constexpr std::array renderNames{L"同步成對立體（交替眼）",L"快速交替眼（高幀率）",L"單眼 6DoF 頭追（零閃爍）",L"真同幀雙眼立體（推薦預設）"};
   constexpr std::array anchorNames{L"跟隨相機（第三人稱）",L"第一人稱（角色頭部）",L"自由觀賞（自由相機預設）"};
   constexpr std::array uiNames{L"原畫面直通",L"隱藏遊戲 UI（純淨觀賞）"};
   constexpr std::array sqNames{L"維持原視窗",L"1440×1440 方形高畫質",L"1800×1800 方形高清晰",L"2160×2160 方形極致"};
   Pair(snapshot.vrEnabled?T(L"關閉 VR 串流 (F8)"):T(L"啟動 VR 串流 (F8)"),Action::VrToggle,T(L"視角置中 (F7)"),Action::VrRecenter);
   rows.back().leftDisabled=!snapshot.vrLaunchMode;
   rows.back().rightDisabled=!snapshot.vrEnabled;
   Add(std::wstring(T(L"立體渲染模式："))+T(renderNames[std::clamp(snapshot.vrRenderMode,0,3)])+L" ▼",Action::VrRenderMode);
   Add(std::wstring(T(L"VR 視角模式："))+T(anchorNames[std::clamp(snapshot.vrAnchorMode,0,2)])+L" ▼",Action::VrAnchorMode);
   Add(std::wstring(T(L"VR 介面模式："))+T(uiNames[std::clamp(snapshot.vrUiMode,0,1)])+L" ▼",Action::VrUiMode);
   Add(std::wstring(T(L"VR 方形解析度："))+T(sqNames[std::clamp(snapshot.vrSquareRes,0,3)])+L" ▼",Action::VrSquareRes);
   Pair(snapshot.vrSnapTurn?T(L"☑ 右搖桿 30° 段落轉向"):T(L"☐ 右搖桿平滑轉向"),Action::VrSnapTurn,snapshot.vrWorldGrip?T(L"☑ 右握鍵抓世界微調"):T(L"☐ 右握鍵抓世界微調"),Action::VrWorldGrip);
   Pair(snapshot.vrDualEyeFlipY?T(L"☑ 雙眼上下翻轉 (D3D11 RT)"):T(L"☐ 雙眼上下翻轉 (D3D11 RT)"),Action::VrDualEyeFlipY,snapshot.vrFollowPitch?T(L"☑ 跟隨相機俯仰角"):T(L"☐ 跟隨相機俯仰角"),Action::VrFollowPitch);
   {Row r;r.label=T(L"VR 渲染倍率");r.action=Action::VrRenderScale;r.slider=true;r.value=snapshot.vrRenderScale;r.low=0.50f;r.high=1.20f;r.step=0.05f;rows.push_back(r);}
   {Row r;r.label=T(L"移動速度");r.action=Action::VrMoveSpeed;r.slider=true;r.value=snapshot.vrMoveSpeed;r.low=0.2f;r.high=8.0f;r.step=0.1f;rows.push_back(r);}
   {Row r;r.label=T(L"世界縮放");r.action=Action::VrWorldScale;r.slider=true;r.value=snapshot.vrWorldScale;r.low=0.25f;r.high=3.0f;r.step=0.05f;rows.push_back(r);}
   {Row r;r.label=T(L"瞳距倍率 (IPD)");r.action=Action::VrIpdScale;r.slider=true;r.value=snapshot.vrIpdScale;r.low=0.0f;r.high=2.5f;r.step=0.05f;rows.push_back(r);}
   {Row r;r.label=T(L"RCAS 銳化強度");r.action=Action::VrSharpen;r.slider=true;r.value=snapshot.vrSharpen;r.low=0.0f;r.high=1.0f;r.step=0.05f;rows.push_back(r);}
   Notice(EaiLanguage::Translate(Wide(snapshot.vrStatus)));
   if(!snapshot.vrError.empty())Warning(Wide(snapshot.vrError));
   if(!snapshot.vrLaunchMode)Notice(T(L"請先在 EAI 啟動器勾選「VR 模式（OpenXR）」再啟動遊戲。"));
   else Notice(T(L"手把：右手A鍵開關浮空面板｜左右板機點擊｜左搖桿移動｜右搖桿轉向｜右握鍵抓世界｜左搖桿下壓置中。"));
  }
  if(Section("freeCamera",T(L"自由相機"))){Add(T(L"啟用／關閉快捷鍵：")+(snapshot.freeCameraHotkey>=VK_F1&&snapshot.freeCameraHotkey<=VK_F12?L"F"+std::to_wstring(snapshot.freeCameraHotkey-VK_F1+1):std::wstring(1,wchar_t(snapshot.freeCameraHotkey)))+L" ▼",Action::FreeCameraHotkey);Add(snapshot.freeCameraHideUi?T(L"☑ 啟動相機時隱藏遊戲UI"):T(L"☐ 啟動相機時隱藏遊戲UI"),Action::FreeCameraHideUi);Add(snapshot.freeCameraEnabled?T(L"關閉自由相機"):T(L"啟用自由相機"),Action::FreeCameraToggle);Add(T(L"重設相機位置"),Action::FreeCameraReset);Notice(EaiLanguage::Translate(Wide(snapshot.freeCameraStatus)));Notice(T(L"WASD 移動；E 上升／Q 下降；按住滑鼠右鍵調整方向。"));Notice(T(L"啟用時攔截遊戲操作；開啟面板時暫停相機操作。"));Notice(T(L"關閉自由相機返回遊戲視角；失去焦點時自動關閉。"));}
 }
 if(page==5){if(Section("spawnWhitelist",T(L"生成角色白名單"))){Pair(T(L"女性"),Action::WhitelistToggle,T(L"男性"),Action::WhitelistToggle,-1,-1);std::vector<int> women,men;for(int i=0;i<int(snapshot.operatorRoster.size());++i)(snapshot.operatorRoster[i].male?men:women).push_back(i);for(size_t row=0;row<std::max(women.size(),men.size());++row){auto label=[&](int i){auto& role=snapshot.operatorRoster[i];return std::wstring(role.enabled?L"☑ ":L"☐ ")+EaiLanguage::Translate(Wide(CharacterNames::Name(role.id)));};int left=row<women.size()?women[row]:-1,right=row<men.size()?men[row]:-1;Pair(left>=0?label(left):L"",Action::WhitelistToggle,right>=0?label(right):L"",Action::WhitelistToggle,left,right);}Add(T(L"儲存白名單設定"),Action::WhitelistSave);}if(Section("spawnCharacter",T(L"生成角色"))){Pair(T(L"選擇幹員：")+EaiLanguage::Translate(Wide(CharacterNames::Name(snapshot.spawnCharacterSelection)))+L" ▼",Action::SpawnCharacterSelect,T(L"生成"),Action::SpawnCharacter);Add(T(L"移除角色"),Action::RemoveSpawnedCharacter);Notice(EaiLanguage::Translate(Wide(snapshot.spawnCharacterStatus)));Notice(T(L"生成後自動選為互動角色；同名角色優先使用生成模型。"));}}
 if(page==4){if(Section("breastPhysics",T(L"胸部晃動"))){Add(snapshot.breastEnabled?T(L"☑ 啟用互動角色胸部物理"):T(L"☐ 啟用互動角色胸部物理"),Action::BreastEnabled);Pair(snapshot.breastAutomatic?T(L"☑ 自動套用到互動角色"):T(L"☐ 自動套用到互動角色"),Action::BreastAutomatic,snapshot.breastAutomaticMain?T(L"☑ 自動套用到主控角色"):T(L"☐ 自動套用到主控角色"),Action::BreastAutomaticMain);rows.back().disabled=!snapshot.breastEnabled;Add(T(L"手動選擇套用角色：")+Wide(CharacterNames::Name(snapshot.breastManual))+L" ▼",Action::BreastCharacter);rows.back().disabled=!snapshot.breastEnabled;Notice(EaiLanguage::Translate(Wide(snapshot.breastStatus)));Notice(EaiLanguage::Translate(Wide(snapshot.breastDiagnostic)));Notice(T(L"兩種自動套用互斥；手動選擇會關閉自動套用。"));}}
 if(page==6){
  constexpr std::array gazeNames{L"正常",L"翻白眼",L"鬥雞眼",L"阿黑顏（翻白＋鬥雞）",L"迷離（微垂眼）"};
  constexpr std::array tremorNames{L"關閉",L"自動（高潮時）",L"常開"};
  constexpr std::array browsNames{L"關閉",L"自動（隨眼神）",L"常開"};
  constexpr std::array mouthNames{L"關閉",L"微張呼吸",L"高潮張嘴"};
  constexpr std::array tongueNames{L"關閉",L"自動（高潮張嘴時）",L"常開"};
  constexpr std::array blushNames{L"關閉",L"微紅",L"潮紅"};
  constexpr std::array blushChannelNames{L"臉紅",L"噁心",L"害羞"};
  constexpr std::array studioSlotNames{
   L"1-1 羞憤忍耐 · 階段 1",L"1-2 羞憤忍耐 · 階段 2",L"1-3 羞憤忍耐 · 階段 3",
   L"2-1 嬌羞愉悅 · 階段 1",L"2-2 嬌羞愉悅 · 階段 2",L"2-3 嬌羞愉悅 · 階段 3",
   L"3-1 迷離沉淪 · 階段 1",L"3-2 迷離沉淪 · 階段 2",L"3-3 迷離沉淪 · 階段 3"
  };
  const auto& ex=snapshot.expression;
  const auto& st=snapshot.expressionStudio;
  if(Section("exprSimple",T(L"簡易表情"))){
   if(Group("exprEyesBrows",T(L"眼神與眉毛"),L"",1)){
    Add(std::wstring(T(L"眼神姿態："))+T(gazeNames[std::clamp(ex.gazeMode,0,4)])+L" ▼",Action::ExpressionGaze);
    rows.back().depth=2;
    Pair(ex.pupilShrink?T(L"☑ 瞳孔失神縮小"):T(L"☐ 瞳孔失神縮小"),Action::ExpressionPupilShrink,ex.gazeHold?T(L"☑ 視線鎖定 HOLD"):T(L"☐ 視線鎖定 HOLD"),Action::ExpressionHold);
    rows.back().depth=2;
    Add(std::wstring(T(L"眼球微顫："))+T(tremorNames[std::clamp(ex.tremorMode,0,2)])+L" ▼",Action::ExpressionTremor);
    rows.back().depth=2;
    Add(std::wstring(T(L"困擾眉／下眼瞼："))+T(browsNames[std::clamp(ex.browsMode,0,2)])+L" ▼",Action::ExpressionBrows);
    rows.back().depth=2;
   }
   if(Group("exprMouthTongue",T(L"嘴部與舌頭"),L"",1)){
    Add(std::wstring(T(L"喘息張嘴："))+T(mouthNames[std::clamp(ex.mouthMode,0,2)])+L" ▼",Action::ExpressionMouth);
    rows.back().depth=2;
    Add(std::wstring(T(L"伸出舌頭："))+T(tongueNames[std::clamp(ex.tongueMode,0,2)])+L" ▼",Action::ExpressionTongue);
    rows.back().depth=2;
   }
   if(Group("exprBlush",T(L"原生臉紅測試"),L"",1)){
    const int effBlushIdx=AhegaoExpression::EffectiveBlushChannel(ex,&st);
    const int blushChChoice=effBlushIdx==1?1:(effBlushIdx==3?2:0);
    Add(std::wstring(T(L"臉紅／潮紅："))+T(blushNames[std::clamp(ex.blushMode,0,2)])+L" ▼",Action::ExpressionBlush);
    rows.back().depth=2;
    Add(std::wstring(T(L"臉紅通道："))+T(blushChannelNames[blushChChoice])+L" ▼",Action::ExpressionBlushIndex);
    rows.back().depth=2;
    Notice(std::wstring(T(L"偵測到原生情緒材質數："))+std::to_wstring(snapshot.expressionBlushMaterials));
    rows.back().depth=2;
   }
  }
  if(Section("exprStudio",T(L"表情微調工作台"))){
   const int slotIdx=std::clamp(st.activeSlot,0,AhegaoExpression::StudioSlotCount-1);
   const auto& curSlot=st.slots[static_cast<size_t>(slotIdx)];
   Pair(st.previewEnabled?T(L"☑ 啟用工作台即時預覽"):T(L"☐ 啟用工作台即時預覽"),Action::ExpressionStudioTogglePreview,T(L"儲存工作台 JSON"),Action::ExpressionStudioSave);
   Pair(T(L"另存工作台 JSON"),Action::ExpressionStudioExport,T(L"重新載入 JSON"),Action::ExpressionStudioReload);
   Add(std::wstring(T(L"編輯槽位："))+T(studioSlotNames[static_cast<size_t>(slotIdx)])+(curSlot.modified?L" *":L"")+L" ▼",Action::ExpressionStudioSlot);
   Pair(T(L"複製當前槽位"),Action::ExpressionStudioCopySlot,T(L"貼上至此槽位"),Action::ExpressionStudioPasteSlot);
   rows.back().rightDisabled=!st.hasClipboard;
   Add(T(L"還原此槽預設值"),Action::ExpressionStudioResetSlot);

   const std::wstring roleLabel=snapshot.expressionRoleId.empty()?std::wstring(T(L"未選取")):EaiLanguage::Translate(Wide(CharacterNames::Name(snapshot.expressionRoleId)));
   Notice(std::wstring(T(L"當前角色："))+roleLabel+L" · "+(snapshot.expressionSmcReady?T(L"SMC 原生＋微雕"):T(L"骨骼空間驅動")));
   if(!st.savedPath.empty()){
    Notice(std::wstring(T(L"JSON 路徑："))+Wide(st.savedPath));
   }
   Notice(T(L"提示：拖曳滑桿可即時預覽，點擊右側數字可鍵盤直輸精確值。"));

   auto addStudioSlider=[&](const wchar_t* label,AhegaoExpression::StudioField field,float val,float lo,float hi,float step,int depth=1){
    Row row;
    row.slider=true;
    row.action=Action::ExpressionStudioTune;
    row.index=static_cast<int>(field);
    row.value=val;
    row.low=lo;
    row.high=hi;
    row.step=step;
    row.depth=depth;
    row.label=T(label);
    rows.push_back(row);
   };

   using SF=AhegaoExpression::StudioField;
   namespace ML=AhegaoExpression::MouthLimits;
   if(Group("exprStudioRole",T(L"全域與角色專屬上限"),roleLabel)){
    addStudioSlider(L"全域翻白眼上限 (°)",SF::GlobalRollUpDeg,st.globalMaxRollUpDeg,0.f,20.f,0.1f,1);
    addStudioSlider(L"全域鬥雞眼上限 (°)",SF::GlobalCrossDeg,st.globalMaxCrossDeg,0.f,15.f,0.1f,1);
    addStudioSlider(L"全域迷離下看 (°)",SF::GlobalDownDeg,st.globalMaxDownDeg,0.f,15.f,0.1f,1);
    const auto* roleOv=st.FindRoleOverride(snapshot.expressionRoleId);
    const bool roleOn=roleOv&&roleOv->enabled;
    Pair(roleOn?T(L"☑ 啟用當前角色專屬修正"):T(L"☐ 啟用當前角色專屬修正"),Action::ExpressionStudioRoleToggle,T(L"還原此角色自動值"),Action::ExpressionStudioRoleReset);
    rows.back().depth=1;
    rows.back().leftDisabled=snapshot.expressionRoleId.empty();
    rows.back().rightDisabled=!roleOv;
    const float rRoll=roleOv?roleOv->maxRollUpDeg:snapshot.expressionAutoRollDeg;
    const float rCross=roleOv?roleOv->crossScale:snapshot.expressionAutoCrossScale;
    const float rLid=roleOv?roleOv->lidCloseScale:snapshot.expressionAutoLidScale;
    const float rMouth=roleOv?roleOv->mouthScale:1.f;
    addStudioSlider(L"角色翻白眼上限 (°)",SF::RoleRollUpDeg,rRoll,0.5f,20.f,0.1f,1);
    addStudioSlider(L"角色鬥雞眼倍率",SF::RoleCrossScale,rCross,0.20f,2.00f,0.02f,1);
    addStudioSlider(L"角色上眼瞼下壓倍率",SF::RoleLidCloseScale,rLid,0.10f,2.00f,0.02f,1);
    addStudioSlider(L"角色嘴型幅度倍率",SF::RoleMouthScale,rMouth,0.40f,2.00f,0.02f,1);
   }

   if(Group("exprStudioEyes",T(L"眼神、眼瞼與眉毛"),T(L"當前槽位"))){
    addStudioSlider(L"眼球上翻 (翻白眼)",SF::GazeUp,curSlot.gazeUp,0.f,1.50f,0.01f,1);
    addStudioSlider(L"眼球內聚 (鬥雞眼)",SF::GazeCross,curSlot.gazeCross,-0.50f,1.50f,0.01f,1);
    addStudioSlider(L"眼球下垂 (迷離)",SF::GazeDown,curSlot.gazeDown,0.f,1.50f,0.01f,1);
    addStudioSlider(L"瞳孔與高光縮小",SF::PupilShrink,curSlot.shrink,0.f,1.20f,0.01f,1);
    addStudioSlider(L"眼球微顫強度",SF::Tremor,curSlot.tremor,0.f,1.50f,0.01f,1);
    addStudioSlider(L"上眼瞼半閉 (半目)",SF::EyeClose,curSlot.eyeClose,0.f,1.00f,0.01f,1);
    addStudioSlider(L"笑眼／下眼瞼上提",SF::EyeSmile,curSlot.eyeSmile,0.f,1.00f,0.01f,1);
    addStudioSlider(L"銳利瞇眼 (瞪視)",SF::EyeAttack,curSlot.eyeAttack,0.f,1.00f,0.01f,1);
    addStudioSlider(L"八字困擾眉",SF::BrowSad,curSlot.browSad,0.f,1.20f,0.01f,1);
    addStudioSlider(L"生氣皺眉",SF::BrowAngry,curSlot.browAngry,0.f,1.20f,0.01f,1);
    addStudioSlider(L"眉毛整體高低",SF::BrowOffset,curSlot.browOffset,-1.00f,1.00f,0.01f,1);
   }

   if(Group("exprStudioVowels",T(L"母音口型 A/I/U/E/O"),T(L"當前槽位"))){
    addStudioSlider(L"母音 A（張嘴喘息）",SF::VowelA,curSlot.mouthA,0.f,1.20f,0.01f,1);
    addStudioSlider(L"母音 I（咬牙露齒）",SF::VowelI,curSlot.mouthI,0.f,1.20f,0.01f,1);
    addStudioSlider(L"母音 U（嘟嘴小口）",SF::VowelU,curSlot.mouthU,0.f,1.20f,0.01f,1);
    addStudioSlider(L"母音 E（咧嘴露虎牙）",SF::VowelE,curSlot.mouthE,0.f,1.20f,0.01f,1);
    addStudioSlider(L"母音 O（圓口嬌啼）",SF::VowelO,curSlot.mouthO,0.f,1.20f,0.01f,1);
   }

   if(Group("exprStudioMouth",T(L"嘴角與唇齒微雕 (mm)"),T(L"當前槽位"))){
    addStudioSlider(L"下唇中段上下 (mm)",SF::LowerCenterUpMm,curSlot.lowerCenterUpMm,-ML::LowerLip,ML::LowerLip,0.1f,1);
    addStudioSlider(L"上唇中段上下 (mm)",SF::UpperCenterUpMm,curSlot.upperCenterUpMm,-ML::UpperLip,ML::UpperLip,0.1f,1);
    addStudioSlider(L"嘴角上揚／下撇 (mm)",SF::CornerUpMm,curSlot.cornerUpMm,-ML::Corner,ML::Corner,0.1f,1);
    addStudioSlider(L"嘴角寬窄收放 (mm)",SF::CornerWideMm,curSlot.cornerWideMm,-ML::Corner,ML::Corner,0.1f,1);
    addStudioSlider(L"唇弓圓窄收束",SF::ArchNarrow,curSlot.archNarrow,-ML::Arch,ML::Arch,0.02f,1);
    addStudioSlider(L"下唇 V 字收尖 (mm)",SF::LowerMidPinchMm,curSlot.lowerMidPinchMm,-ML::Pinch,ML::Pinch,0.1f,1);
    addStudioSlider(L"唇部前後推拉 (mm)",SF::LipsFwdMm,curSlot.lipsFwdMm,-ML::Protrusion,ML::Protrusion,0.1f,1);
    addStudioSlider(L"下排牙齒上下 (mm)",SF::TeethUpMm,curSlot.teethUpMm,-ML::Teeth,ML::Teeth,0.1f,1);
    addStudioSlider(L"下顎張開角度 (°)",SF::JawDeg,curSlot.jawDeg,-ML::Jaw,ML::Jaw,0.1f,1);
    addStudioSlider(L"喘息呼吸起伏",SF::BreathAmp,curSlot.breathAmp,0.f,0.50f,0.01f,1);
   }

   if(Group("exprStudioBlushTongue",T(L"舌頭與臉紅設定"),T(L"當前槽位"))){
    addStudioSlider(L"貼唇微吐舌強度",SF::TongueWeight,curSlot.tongue,0.f,1.50f,0.01f,1);
    addStudioSlider(L"舌頭前後微調 (mm)",SF::TongueFwdMm,curSlot.tongueFwdMm,-4.0f,6.0f,0.1f,1);
    addStudioSlider(L"舌頭高低微調 (mm)",SF::TongueUpMm,curSlot.tongueUpMm,-5.0f,4.0f,0.1f,1);
    const int slotChChoice=curSlot.blushChannel==1?1:(curSlot.blushChannel==3?2:0);
    Add(std::wstring(T(L"此槽臉紅通道："))+T(blushChannelNames[slotChChoice])+L" ▼",Action::ExpressionStudioSlotBlushChannel);
    rows.back().depth=1;
    addStudioSlider(L"此槽臉紅濃度",SF::BlushWeight,curSlot.blush,0.f,1.00f,0.01f,1);
    addStudioSlider(L"此槽臉紅上限",SF::BlushCap,curSlot.blushCap,0.10f,1.00f,0.01f,1);
   }
  }
 }
 if(page==7){
  constexpr std::array climaxPresetNames{L"無（預設高潮）",L"羞憤忍耐",L"嬌羞愉悅",L"迷離沉淪"};
  constexpr std::array presetStageNames{L"階段 1（前段）",L"階段 2（中段）",L"階段 3（高潮）"};
  const auto& ex=snapshot.expression;
  Add(std::wstring(snapshot.autoClimaxNoInsert?L"☑ ":L"☐ ")+T(L"免插入自動累積高潮"),Action::AutoClimaxNoInsert);
  if(Section("exprAutoReset",T(L"高潮表情連動"))){
   Pair(ex.autoLink?T(L"☑ 表情高潮連動"):T(L"☐ 表情高潮連動"),Action::ExpressionAutoLink,T(L"重置全部表情"),Action::ExpressionReset);
   Add(std::wstring(T(L"預設高潮表情："))+T(climaxPresetNames[std::clamp(ex.climaxPreset,0,3)])+L" ▼",Action::ExpressionClimaxPreset);
   if(ex.climaxPreset>=1&&ex.climaxPreset<=3&&!ex.autoLink){
    Add(std::wstring(T(L"預覽階段："))+T(presetStageNames[std::clamp(ex.presetStage,1,3)-1])+L" ▼",Action::ExpressionPresetStage);
   }
   Row threshold;
   threshold.label=T(L"高潮門檻（倍）");threshold.action=Action::ClimaxThreshold;threshold.slider=true;
   threshold.low=.5f;threshold.high=2.f;threshold.step=.1f;threshold.value=snapshot.threshold;
   rows.push_back(threshold);
   if(ex.autoLink){
    std::wstring stageSuffix;
    if(ex.climaxPreset!=0&&snapshot.expressionActiveStage>0)stageSuffix=L" · "+std::wstring(T(L"階段 "))+std::to_wstring(snapshot.expressionActiveStage)+L"／3";
    Notice(std::wstring(T(L"連動進度：快感 "))+std::to_wstring(int(std::lround(snapshot.expressionPleasure*100.f)))+L"% · "+(snapshot.expressionClimax>0.01f?T(L"高潮爆發中"):(snapshot.expressionInserted?T(L"累積中"):T(L"等待進入")))+stageSuffix);
   }
   Notice(EaiLanguage::Translate(Wide(snapshot.ahegaoStatus)));
  }
  if(Section("climaxSoundLink",T(L"互動聲音連動"))){
   Add(std::wstring(snapshot.soundLink?L"☑ ":L"☐ ")+T(L"聲音連動開關"),Action::SoundLink);
   const wchar_t* voices[]{T(L"關閉"),T(L"少女"),T(L"御姐")};
   Add(std::wstring(T(L"人聲"))+L" · "+voices[snapshot.voice]+L" ▼",Action::VoiceSelect);
   struct SoundSliderSpec{const wchar_t* label;int index;int value;};
   const SoundSliderSpec sliders[]{
    {T(L"人聲音量（%）"),3,snapshot.voiceVolume},
    {T(L"啪啪聲音量（%）"),0,snapshot.impact},
    {T(L"口交水聲音量（%）"),1,snapshot.wet},
    {T(L"射精音效音量（%）"),2,snapshot.climax},
   };
   for(const auto& item:sliders){
    Row volume;volume.label=item.label;
    volume.action=Action::SoundVolume;volume.index=item.index;volume.slider=true;
    volume.low=0;volume.high=100;volume.step=1;volume.value=float(item.value);
    rows.push_back(volume);
   }
  }
  if(Section("climaxLiquidSection",T(L"高潮射精連動"))){
   Add(std::wstring(snapshot.climaxLiquidLink?L"☑ ":L"☐ ")+T(L"高潮射精連動"),Action::ClimaxLiquidLink);
   Add(T(L"測試射精效果（黏稠拉絲）"),Action::LiquidTest);
  }
 }
 if(page==3){
 Notice(T(L"已載入的原生 INI 參數可即時預覽。按「保存設定」保留調整，未生效時可重載 EFMI。"));Notice(T(L"請停用其他第一人稱／相機模組並重啟遊戲。"));
 if(Section("externalControls",T(L"外部模型調整"))){
  constexpr std::array controlledVisNames{L"主控全部顯示",L"主控頭部隱藏",L"主控僅陰莖顯示",L"主控不顯示"};
  Add(T(L"重新掃描"),Action::ExternalScan);
  Add(std::wstring(T(L"主控顯示模式："))+T(controlledVisNames[std::clamp(snapshot.controlledVisibility,0,3)])+L" ▼",Action::ControlledVisibility);
  Add(std::wstring(snapshot.appearanceKeysBlocked?L"☑ ":L"☐ ")+T(L"禁用外型模組快捷鍵"),Action::ExternalKeys);Add(T(L"保存設定"),Action::ExternalApply);Notice(T(L"清單來自 INI；不代表部件正在顯示。"));Notice(T(L"EFMI 重載按鍵：")+Wide(snapshot.externalReloadKey.empty()?"尚未找到重載按鍵":snapshot.externalReloadKey));Notice(T(L"原模組檔案保留。"));if(snapshot.externalMods.empty())Info(T(L"mod 資料夾內沒有可調整的外型"));
 for(auto& mod:snapshot.externalMods){if(!Group("efmiMod"+mod.file,Wide(mod.name),T(L"參數／部件清單")))continue;Add(T(L"全部還原預設值"),Action::ExternalModReset);rows.back().boneKey=mod.file;rows.back().depth=1;if(Group("efmiControls"+mod.file,T(L"服裝設定"),T(L"即時預覽"),1)){for(auto& control:mod.controls){Row row;row.slider=true;row.action=Action::ExternalValue;row.index=control.index;row.boneKey=control.key;row.value=control.value;row.low=control.low;row.high=control.high;row.step=control.integer?1.f:.01f;row.label=Wide(control.name)+(control.dirty?L" *":L"");row.depth=2;rows.push_back(row);}if(mod.controls.empty())Notice(T(L"沒有可辨識的持久參數"),2);}
 if(Group("efmiTransform"+mod.file,T(L"網格變形"),T(L"大小、角度、位移、支點"),1)){for(auto& mesh:snapshot.externalMeshes){if(mesh.mod!=mod.file)continue;if(!Group("efmiMesh"+mesh.key,Wide(mesh.name),mesh.supported?T(L"12 個參數"):T(L"格式尚未支援"),2))continue;if(!mesh.supported){Notice(EaiLanguage::Translate(Wide(mesh.reason)),3);continue;}Add(T(L"還原此網格（含同名 LOD）"),Action::ExternalMeshReset,mesh.index);rows.back().boneKey=mesh.key;rows.back().depth=3;for(int field=0;field<12;++field){Row row;row.slider=true;row.action=Action::ExternalMeshValue;row.index=mesh.index;row.meshField=field;row.boneKey=mesh.key;row.value=mesh.values[field];row.low=field<3?-200:field<6?-180:field<9?.1f:-10000;row.high=field<3?200:field<6?180:field<9?3.f:10000;row.step=field<3?.1f:field<6?1.f:field<9?.01f:.1f;row.label=std::wstring(field<3?T(L"位移 "):field<6?T(L"角度 "):field<9?T(L"大小 "):T(L"支點 "))+L"XYZ"[field%3];row.depth=3;rows.push_back(row);}}}
 }
 for(auto& error:snapshot.externalErrors)Notice(Wide(error));}}
 HDC measure=CreateCompatibleDC(nullptr);auto previous=SelectObject(measure,noteFont);for(auto& row:rows)if(row.warning){RECT text{0,0,std::max(1,width-28-row.depth*12),0};DrawTextW(measure,row.label.c_str(),int(row.label.size()),&text,DT_LEFT|DT_WORDBREAK|DT_CALCRECT);row.rowHeight=std::max(24,int(text.bottom)+8);}SelectObject(measure,previous);DeleteDC(measure);
 const int view=std::max(1,height-114);
 int total=0;for(auto& row:rows)total+=row.rowHeight;
 scroll=std::clamp(scroll,0,std::max(0,total-view));
 int top=48;
 for(size_t i=0;i<rows.size();++i){if(i==2)top-=scroll;rows[i].y=top;top+=rows[i].rowHeight;}
}
void Fill(HDC dc,RECT rect,COLORREF color){HBRUSH b=CreateSolidBrush(color);FillRect(dc,&rect,b);DeleteObject(b);}
void Text(HDC dc,std::wstring text,RECT rect,COLORREF color=RGB(235,240,250)){SetTextColor(dc,color);DrawTextW(dc,text.c_str(),int(text.size()),&rect,DT_LEFT|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS);}
constexpr int FixedRowsEnd=48+34+68;
struct TabCell{int id;const wchar_t* label;int left,right,top,bottom;};
std::array<TabCell,8> PageTabs(int rowY){
 const int area=std::max(1,width-16);
 const wchar_t* topLabels[]{T(L"動畫匯入"),EaiLanguage::language==EaiLanguage::Language::English?L"Settings":T(L"模組設定"),EaiLanguage::language==EaiLanguage::Language::English?L"External Models":T(L"外部模型調整"),T(L"互動與高潮設定")};
 constexpr int topIds[]{0,1,3,7};
 const wchar_t* botLabels[]{T(L"表情進階設置"),T(L"自由相機"),T(L"胸部晃動"),EaiLanguage::language==EaiLanguage::Language::English?L"Spawn":T(L"生成角色")};
 constexpr int botIds[]{6,2,4,5};
 std::array<TabCell,8> out{};
 for(int i=0;i<4;++i)out[i]={topIds[i],topLabels[i],8+i*area/4,8+(i+1)*area/4-3,rowY,rowY+31};
 for(int i=0;i<4;++i)out[4+i]={botIds[i],botLabels[i],8+i*area/4,8+(i+1)*area/4-3,rowY+34,rowY+65};
 return out;
}
int ActorColumn(int x){return std::clamp((x-8)*3/std::max(1,width-16),0,2);}
void PaintActorBar(HDC dc,int y,int hoverColumn){
 const std::wstring labels[]{
  snapshot.connected?T(L"更新隊伍角色"):T(L"連接遊戲入口"),
  snapshot.controlled=="chr_0002_endminm"?T(L"主控：男性管理員"):
   snapshot.controlled=="chr_0003_endminf"?T(L"主控：女性管理員"):T(L"主控：請控制管理員"),
  T(L"互動角色：")+EaiLanguage::Translate(Wide(CharacterNames::Name(snapshot.draftTarget)))+L" ▼"
 };
 for(int column=0;column<3;++column){
  const int left=8+column*(width-16)/3,right=8+(column+1)*(width-16)/3;
  if(column>0)Fill(dc,{left-2,y,left+1,y+31},RGB(44,109,103));
  Fill(dc,{left+(column>0),y,right-(column<2?2:0),y+31},hoverColumn==column&&column!=1?RGB(35,86,87):RGB(22,57,60));
  Text(dc,labels[column],{left+6,y,right-3,y+31},RGB(230,248,244));
 }
}
std::array<int,4> PairListBounds(){
 const int area=width-16;
 return {8,8+area/2,8+area*3/4,width-8};
}
int PairListColumn(int x){
 const auto bounds=PairListBounds();
 return x<bounds[1]?0:x<bounds[2]?1:2;
}
void PaintPairListRow(HDC dc,const Row& row,int hovered){
 const auto bounds=PairListBounds();
 const std::array<std::wstring,3> labels{row.label,T(L"重新命名"),T(L"刪除")};
 for(int column=0;column<3;++column){
  const int left=bounds[column],right=bounds[column+1],bottom=row.y+row.rowHeight-3;
  if(column>0)Fill(dc,{left,row.y,left+2,bottom},RGB(22,28,39));
  Fill(dc,{left+(column>0?2:0),row.y,right,bottom},hovered==column?RGB(60,77,102):RGB(33,42,58));
  Text(dc,labels[column],{left+6,row.y,right-5,bottom},column==2?RGB(245,150,150):RGB(235,240,250));
 }
}
int SliderStart(bool timeline,int depth){return timeline?8+depth*12+10:std::min(224,width/2);}
int SliderEnd(bool timeline){return width-(timeline?113:78);}
bool HasFineSteps(const Row& row){
 return row.slider&&(row.action==Action::BoneValue||row.action==Action::Grip||
  row.action==Action::ExternalValue||row.action==Action::ExternalMeshValue||row.action==Action::AttachmentTuning);
}
constexpr int stepButtonRoom=30;
int StepButtonAt(const Row& row,int x){
 if(!HasFineSteps(row))return 0;
 const int left=SliderStart(false,row.depth),right=SliderEnd(false);
 if(x>=left&&x<left+22)return -1;
 if(x>right-22&&x<=right)return 1;
 return 0;
}
void PaintStepButtons(HDC dc,const Row& row,int left,int right){
 for(int side:{-1,1}){
  int x=side<0?left:right-22;
  RECT box{x,row.y+3,x+22,row.y+row.rowHeight-6};
  Fill(dc,box,RGB(54,74,97));SetTextColor(dc,RGB(235,240,250));
  DrawTextW(dc,side<0?L"−":L"+",1,&box,DT_CENTER|DT_VCENTER|DT_SINGLELINE);
 }
}
void PaintVrSidebar(HDC dc,int totalHeight){
 Fill(dc,{0,0,vrSidebarWidth,totalHeight},RGB(16,22,31));
 Fill(dc,{vrSidebarWidth-2,0,vrSidebarWidth,totalHeight},RGB(54,96,143));
 const int pad=6,avail=std::max(180,totalHeight-pad*2),slotH=avail/9;
 for(int i=0;i<9;++i){
  const int top=pad+i*slotH+2,bot=pad+(i+1)*slotH-3;
  const bool activeSlot=(snapshot.active==i);
  const bool enabledSlot=snapshot.slots[i].enabled;
  const bool isHover=(vrSidebarHover==i);
  COLORREF bg=activeSlot?RGB(215,130,55):isHover?RGB(68,94,128):enabledSlot?RGB(36,54,78):RGB(24,31,42);
  Fill(dc,{pad,top,vrSidebarWidth-pad-2,bot},bg);
  SelectObject(dc,titleFont);
  SetTextColor(dc,activeSlot?RGB(15,21,29):enabledSlot?RGB(240,245,252):RGB(110,122,138));
  std::wstring num=std::to_wstring(i+1);
  RECT numRect{pad,top+4,vrSidebarWidth-pad-2,top+32};
  DrawTextW(dc,num.c_str(),int(num.size()),&numRect,DT_CENTER|DT_VCENTER|DT_SINGLELINE);
  SelectObject(dc,noteFont);
  std::wstring sub=L"---";
  if(enabledSlot){
   if(!snapshot.slots[i].name.empty())sub=Wide(snapshot.slots[i].name);
   else sub=AnimationName(snapshot.slots[i].animation);
  }
  RECT subRect{pad+3,top+32,vrSidebarWidth-pad-5,bot-3};
  DrawTextW(dc,sub.c_str(),int(sub.size()),&subRect,DT_CENTER|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS);
 }
}
void Paint(HWND window){PAINTSTRUCT ps{};const bool vrMode=vrPanelOpen.load();const int sideW=vrMode?vrSidebarWidth:0;const int totalW=width+sideW;HDC dest=BeginPaint(window,&ps),dc=CreateCompatibleDC(dest);HBITMAP bitmap=CreateCompatibleBitmap(dest,totalW,height);auto old=SelectObject(dc,bitmap);SelectObject(dc,font);SetBkMode(dc,TRANSPARENT);if(sideW>0){PaintVrSidebar(dc,height);SetViewportOrgEx(dc,sideW,0,nullptr);}Fill(dc,{0,0,width,height},RGB(22,28,39));Fill(dc,{0,0,width,44},RGB(45,63,86));Fill(dc,{6,6,96,38},RGB(54,96,143));Text(dc,EaiLanguage::language==EaiLanguage::Language::Japanese?L"日本語 ▾":EaiLanguage::language==EaiLanguage::Language::English?L"English ▾":L"中文 ▾",{12,0,96,44});Text(dc,T(L"EAI面板(Num0)"),{106,0,width-8,44});if(expanded){int clip=SaveDC(dc);IntersectClipRect(dc,0,48,width,height-66);for(int i=0;i<int(rows.size());++i){auto& r=rows[i];if(i==2)IntersectClipRect(dc,0,FixedRowsEnd,width,height-66);if(r.y+r.rowHeight<48||r.y>height-66)continue;Fill(dc,{8+r.depth*12,r.y,width-8,r.y+r.rowHeight-3},!r.group.empty()?RGB(45,62,83):i==hover&&!r.paired&&r.action!=Action::Page&&r.action!=Action::Prepare?RGB(60,77,102):RGB(33,42,58));SelectObject(dc,r.title?titleFont:r.noteStyle?noteFont:font);if(r.action==Action::ActorBar){PaintActorBar(dc,r.y,i==hover?ActorColumn(hoverX):-1);}else if(r.action==Action::PairSelect){PaintPairListRow(dc,r,i==hover?PairListColumn(hoverX):-1);}else if(r.title){Text(dc,r.label,{14,r.y,width-14,r.y+r.rowHeight-3},RGB(255,255,255));}else if(r.warning){SetTextColor(dc,RGB(245,120,120));RECT rect{14+r.depth*12,r.y,width-14,r.y+r.rowHeight-3};DrawTextW(dc,r.label.c_str(),int(r.label.size()),&rect,DT_LEFT|DT_WORDBREAK); }else if(r.paired){if(i==hover)Fill(dc,hoverX<width/2?RECT{8+r.depth*12,r.y,width/2,r.y+r.rowHeight-3}:RECT{width/2+3,r.y,width-8,r.y+r.rowHeight-3},RGB(60,77,102));Fill(dc,{width/2,r.y,width/2+3,r.y+r.rowHeight-3},RGB(22,28,39));Text(dc,r.label,{14+r.depth*12,r.y,width/2-8,r.y+r.rowHeight-3},(r.disabled||r.leftDisabled)?RGB(100,108,120):RGB(235,240,250));Text(dc,r.rightLabel,{width/2+14,r.y,width-14,r.y+r.rowHeight-3},(r.disabled||r.rightDisabled)?RGB(100,108,120):RGB(235,240,250));}else if(r.slider){bool external=r.action==Action::ExternalValue||r.action==Action::ExternalMeshValue||r.action==Action::AttachmentTuning||r.action==Action::PelvicTuning||r.action==Action::SoundVolume||r.action==Action::ClimaxThreshold||r.action==Action::ExpressionStudioTune||r.action==Action::VrWorldScale||r.action==Action::VrIpdScale||r.action==Action::VrMoveSpeed||r.action==Action::VrRenderScale||r.action==Action::VrSharpen;bool integerFmt=r.action==Action::PelvicTuning||r.action==Action::SoundVolume;bool twoDecFmt=(r.action==Action::BoneValue&&r.index>=6)||(external&&(r.action!=Action::ExpressionStudioTune||r.step<0.09f));bool timeline=r.action==Action::Seek||r.action==Action::MainSeek;bool full=r.action==Action::BoneValue;float value=external?r.value:timeline?r.value:full?r.value:snapshot.grip[r.index];int field=full?r.index:r.index%21;float lo=full?(field<3?((r.boneKey=="0|@root"||r.boneKey=="1|@root")&&field!=1?-200.f:-100.f):field<6?-180.f:.1f):(field<3?-8.f:field<6?-60.f:-20.f),hi=full?(field<3?((r.boneKey=="0|@root"||r.boneKey=="1|@root")&&field!=1?200.f:100.f):field<6?180.f:3.f):(field<3?-8.f+16.f:field<6?60.f:100.f);if(external){lo=r.low;hi=r.high;}if(timeline){lo=0;hi=std::max(.2f,r.action==Action::MainSeek?snapshot.mainDuration:snapshot.timelineDuration);}int trackStart=SliderStart(timeline,r.depth),trackEnd=SliderEnd(timeline);if(!timeline)Text(dc,r.label,{14+r.depth*12,r.y,trackStart-6,r.y+r.rowHeight-3});if(HasFineSteps(r)){PaintStepButtons(dc,r,trackStart,trackEnd);trackStart+=stepButtonRoom;trackEnd-=stepButtonRoom;}Fill(dc,{trackStart,r.y+14,trackEnd,r.y+18},RGB(100,118,143));int x=trackStart+int((trackEnd-trackStart)*std::clamp((value-lo)/(hi-lo),0.f,1.f));Fill(dc,{x-4,r.y+7,x+4,r.y+25},RGB(109,187,242));wchar_t text[32]{};swprintf_s(text,integerFmt?L"%.0f":twoDecFmt?L"%.2f":L"%.1f",value);Text(dc,timeline?Seconds(value)+L" / "+Seconds(r.action==Action::MainSeek?snapshot.mainDuration:snapshot.timelineDuration):std::wstring(text),{SliderEnd(timeline)+8,r.y,width-12,r.y+r.rowHeight-3});}else if(r.action==Action::Page){Fill(dc,{8,r.y,width-8,r.y+r.rowHeight-3},RGB(22,28,39));for(const auto& tab:PageTabs(r.y)){const bool tabHover=i==hover&&hoverX>=tab.left&&hoverX<=tab.right&&hoverY>=tab.top&&hoverY<=tab.bottom;Fill(dc,{tab.left,tab.top,tab.right,tab.bottom},tabHover?RGB(60,77,102):page==tab.id?RGB(54,96,143):RGB(33,42,58));Text(dc,tab.label,{tab.left+6,tab.top,tab.right-2,tab.bottom});}}else if(r.action==Action::ReorderAnimation){Text(dc,r.label,{14,r.y,width-90,r.y+r.rowHeight-3});Text(dc,T(L"刪除"),{width-80,r.y,width-12,r.y+r.rowHeight-3},RGB(245,150,150));}else Text(dc,r.label,{14+r.depth*12,r.y,width-14,r.y+r.rowHeight-3},r.disabled?RGB(100,108,120):r.notice?RGB(190,202,217):RGB(235,240,250));}RestoreDC(dc,clip);SelectObject(dc,font);Fill(dc,{0,height-64,width,height},RGB(22,28,39));Text(dc,modalError.empty()?EaiLanguage::Translate(Wide(snapshot.status)):modalError,{12,height-62,width-12,height-32});Text(dc,T(L"Num0／Esc 返回遊戲 · 滾輪捲動 · ")+std::to_wstring(scroll/34+1)+L"／"+std::to_wstring(rows.size())+T(L" 項"),{12,height-32,width-12,height-2},RGB(160,178,201));}if(sideW>0)SetViewportOrgEx(dc,0,0,nullptr);BitBlt(dest,0,0,totalW,height,dc,0,0,SRCCOPY);
 if(vrMode&&totalW>0&&height>0){
  BITMAPINFO bi{};bi.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);bi.bmiHeader.biWidth=totalW;bi.bmiHeader.biHeight=-height;bi.bmiHeader.biPlanes=1;bi.bmiHeader.biBitCount=32;bi.bmiHeader.biCompression=BI_RGB;
  std::vector<uint8_t> tmp(size_t(totalW)*size_t(height)*4);
  if(GetDIBits(dc,bitmap,0,UINT(height),tmp.data(),&bi,DIB_RGB_COLORS)){
   for(size_t p=3;p<tmp.size();p+=4)tmp[p]=255;
   std::lock_guard lock(vrFrameMutex);
   vrFrameBgra.swap(tmp);vrFrameW=totalW;vrFrameH=height;
  }
 }
 SelectObject(dc,old);DeleteObject(bitmap);DeleteDC(dc);EndPaint(window,&ps);}
int Hit(int y){for(int i=0;i<int(rows.size());++i)if(y>=(i<2?48:FixedRowsEnd)&&y<height-66&&y>=rows[i].y&&y<rows[i].y+rows[i].rowHeight-3)return i;return -1;}
void BeginTune(int index,int x){if(index<0||index>=int(rows.size())||!rows[index].slider)return;const auto row=rows[index];bool external=row.action==Action::ExternalValue||row.action==Action::ExternalMeshValue||row.action==Action::AttachmentTuning||row.action==Action::PelvicTuning||row.action==Action::SoundVolume||row.action==Action::ClimaxThreshold||row.action==Action::ExpressionStudioTune||row.action==Action::VrWorldScale||row.action==Action::VrIpdScale||row.action==Action::VrMoveSpeed||row.action==Action::VrRenderScale||row.action==Action::VrSharpen;bool full=row.action==Action::BoneValue;int field=full?row.index:row.index%21;sliderDrag=SliderDrag{};sliderDrag.command={external?row.action:(row.action==Action::Seek||row.action==Action::MainSeek)?row.action:full?Action::BoneValue:Action::Grip,row.index,0,row.boneKey};if(row.action==Action::ExternalMeshValue)sliderDrag.command.extraValue=float(row.meshField);sliderDrag.initial=external?row.value:(row.action==Action::Seek||row.action==Action::MainSeek)?row.value:full?row.value:snapshot.grip[row.index];sliderDrag.low=full?(field<3?((row.boneKey=="0|@root"||row.boneKey=="1|@root")&&field!=1?-200.f:-100.f):field<6?-180.f:.1f):(field<3?-8.f:field<6?-60.f:-20.f);sliderDrag.high=full?(field<3?((row.boneKey=="0|@root"||row.boneKey=="1|@root")&&field!=1?200.f:100.f):field<6?180.f:3.f):(field<3?8.f:field<6?60.f:100.f);sliderDrag.step=full?(field<3?.1f:field<6?1.f:.01f):(field<3?.1f:1.f);if(external){sliderDrag.low=row.low;sliderDrag.high=row.high;sliderDrag.step=row.step;}if(row.action==Action::Seek||row.action==Action::MainSeek){sliderDrag.low=0;sliderDrag.high=row.action==Action::MainSeek?snapshot.mainDuration:snapshot.timelineDuration;sliderDrag.step=1.f/30;}sliderDrag.startX=x;const bool isTimeline=row.action==Action::Seek||row.action==Action::MainSeek;sliderDrag.pixels=float(SliderEnd(isTimeline)-SliderStart(isTimeline,row.depth)-(HasFineSteps(row)?2*stepButtonRoom:0));sliderDrag.active=true;}
void FinishTune(){
 if(sliderDrag.active&&execute&&(sliderDrag.command.action==Action::SoundVolume||
    sliderDrag.command.action==Action::ClimaxThreshold))execute({Action::SaveSound});
 sliderDrag.active=false;
}
void ApplyTune(float value){if(!sliderDrag.active||!execute)return;auto command=sliderDrag.command;command.value=value;execute(command);for(auto& row:rows)if(row.slider&&row.action==command.action&&row.index==command.index&&row.boneKey==command.text&&(command.action!=Action::ExternalMeshValue||row.meshField==int(command.extraValue)))row.value=command.value;if(command.action==Action::Grip)snapshot.grip[command.index]=command.value;}


void Tune(int,int x){ApplyTune(sliderDrag.Value(x));}
void StepTune(int index,int direction){
 const auto& row=rows[index];
 BeginTune(index,0);
 float increment=row.action==Action::ExternalValue&&row.step==1.f?1.f:.1f;
 ApplyTune(std::clamp(sliderDrag.initial+direction*increment,sliderDrag.low,sliderDrag.high));
 FinishTune();
}
constexpr wchar_t markerClass[]=L"Endfield.Interaction.AttachmentMarker";
constexpr COLORREF markerBackground=RGB(1,0,1);
LRESULT CALLBACK AttachmentMarkerProc(HWND window,UINT msg,WPARAM w,LPARAM l){
 if(msg==WM_NCHITTEST)return HTTRANSPARENT;
 if(msg==WM_MOUSEACTIVATE)return MA_NOACTIVATE;
 if(msg==WM_PAINT){
  PAINTSTRUCT ps{};auto dc=BeginPaint(window,&ps);
  RECT rect{};GetClientRect(window,&rect);
  Fill(dc,rect,markerBackground);
  auto halo=CreateSolidBrush(RGB(15,44,27));
  auto green=CreateSolidBrush(RGB(62,255,110));
  const auto oldBrush=SelectObject(dc,halo),oldPen=SelectObject(dc,GetStockObject(NULL_PEN));
  Ellipse(dc,0,0,rect.right,rect.bottom);
  SelectObject(dc,green);Ellipse(dc,2,2,rect.right-2,rect.bottom-2);
  SelectObject(dc,oldBrush);SelectObject(dc,oldPen);DeleteObject(halo);DeleteObject(green);
  EndPaint(window,&ps);
  return 0;
 }
 return DefWindowProcW(window,msg,w,l);
}
LRESULT CALLBACK ExpressionGaugeProc(HWND window,UINT msg,WPARAM w,LPARAM l){
 if(msg==WM_NCHITTEST)return HTTRANSPARENT;
 if(msg==WM_MOUSEACTIVATE)return MA_NOACTIVATE;
 if(msg!=WM_PAINT)return DefWindowProcW(window,msg,w,l);
 PAINTSTRUCT ps{};auto dc=BeginPaint(window,&ps);
 RECT rect{};GetClientRect(window,&rect);
 Fill(dc,rect,markerBackground);
 const auto saved=SaveDC(dc);
 SelectObject(dc,GetStockObject(DC_BRUSH));SelectObject(dc,GetStockObject(NULL_PEN));
 SetDCBrushColor(dc,RGB(52,26,45));RoundRect(dc,0,0,rect.right,rect.bottom,rect.bottom,rect.bottom);
 const int left=10,right=rect.right-100,mid=rect.bottom/2;
 SetDCBrushColor(dc,RGB(102,52,77));RoundRect(dc,left,mid-5,right,mid+5,10,10);
 const float progress=std::clamp(snapshot.expressionPleasure,0.f,1.f);
 const int end=left+int(std::lround((right-left)*progress));
 if(end>left){
  HRGN shape=CreateRoundRectRgn(left,mid-5,end+1,mid+6,10,10);
  if(shape){
   const int clipped=SaveDC(dc);ExtSelectClipRgn(dc,shape,RGN_AND);DeleteObject(shape);
   SelectObject(dc,GetStockObject(DC_PEN));
   for(int x=left;x<end;++x){
    const float t=float(x-left)/std::max(1,end-left-1);
    SetDCPenColor(dc,RGB(190+int(65*t),43+int(102*t),102+int(84*t)));
    MoveToEx(dc,x,mid-5,nullptr);LineTo(dc,x,mid+6);
   }
   Fill(dc,{left+3,mid-3,end-2,mid-2},RGB(255,190,211));
   RestoreDC(dc,clipped);
  }
 }
 SelectObject(dc,font);SetBkMode(dc,TRANSPARENT);SetTextColor(dc,RGB(255,223,235));
 wchar_t speed[16]{};swprintf_s(speed,L"  %.1f×",snapshot.animationSpeed);
 const auto label=std::to_wstring(int(std::lround(progress*100)))+L"%"+speed;
 RECT caption{right,0,rect.right-9,rect.bottom};
 DrawTextW(dc,label.c_str(),-1,&caption,DT_RIGHT|DT_VCENTER|DT_SINGLELINE);
 RestoreDC(dc,saved);
 EndPaint(window,&ps);return 0;
}
void UpdateExpressionGauge(DWORD foregroundPid){
 RECT client{};POINT origin{};
 if(!snapshot.showExpressionGauge||!owner||foregroundPid!=GetCurrentProcessId()||IsIconic(owner)||
    !GetClientRect(owner,&client)||!ClientToScreen(owner,&origin)||client.right<200||client.bottom<64){
  if(expressionGaugeWindow)ShowWindow(expressionGaugeWindow,SW_HIDE);
  return;
 }
 if(!IsWindow(expressionGaugeWindow)){
  WNDCLASSW cls{};cls.lpfnWndProc=ExpressionGaugeProc;cls.hInstance=instance;cls.lpszClassName=L"Endfield.Interaction.ExpressionGauge";
  RegisterClassW(&cls);
  expressionGaugeWindow=CreateWindowExW(WS_EX_TOOLWINDOW|WS_EX_NOACTIVATE|WS_EX_TRANSPARENT|WS_EX_LAYERED,
   cls.lpszClassName,L"",WS_POPUP,0,0,250,28,owner,nullptr,instance,nullptr);
  if(!expressionGaugeWindow)return;
  SetLayeredWindowAttributes(expressionGaugeWindow,markerBackground,240,LWA_COLORKEY|LWA_ALPHA);
 }
 SetWindowPos(expressionGaugeWindow,HWND_TOPMOST,origin.x+(client.right-250)/2,origin.y+client.bottom-58,250,28,SWP_NOACTIVATE|SWP_SHOWWINDOW);
 InvalidateRect(expressionGaugeWindow,nullptr,FALSE);
}
void UpdateAttachmentMarkerWindow(DWORD foregroundPid){
 const auto point=snapshot.attachmentMarker;
 RECT rect{};POINT origin{};
 if(!point||!owner||foregroundPid!=GetCurrentProcessId()||IsIconic(owner)||
    !GetClientRect(owner,&rect)||!ClientToScreen(owner,&origin)||rect.right<=0||rect.bottom<=0){
  if(attachmentMarkerWindow)ShowWindow(attachmentMarkerWindow,SW_HIDE);
  return;
 }
 constexpr int diameter=12;
 if(!attachmentMarkerWindow){
  WNDCLASSW cls{};cls.lpfnWndProc=AttachmentMarkerProc;cls.hInstance=instance;cls.lpszClassName=markerClass;
  RegisterClassW(&cls);
  attachmentMarkerWindow=CreateWindowExW(WS_EX_TOOLWINDOW|WS_EX_NOACTIVATE|WS_EX_TRANSPARENT|WS_EX_LAYERED,
    markerClass,L"",WS_POPUP,0,0,diameter,diameter,owner,nullptr,instance,nullptr);
  if(!attachmentMarkerWindow)return;
  SetLayeredWindowAttributes(attachmentMarkerWindow,markerBackground,0,LWA_COLORKEY);
 }
 SetWindowLongPtrW(attachmentMarkerWindow,GWLP_HWNDPARENT,reinterpret_cast<LONG_PTR>(owner));
 const auto x=origin.x+int(std::lround(point->x*float(rect.right-1)))-diameter/2;
 const auto y=origin.y+int(std::lround((1-point->y)*float(rect.bottom-1)))-diameter/2;
 SetWindowPos(attachmentMarkerWindow,HWND_TOPMOST,x,y,diameter,diameter,SWP_NOACTIVATE|SWP_SHOWWINDOW);
}
void FreeLiquidOverlaySurface(){
 if(liquidDib){DeleteObject(liquidDib);liquidDib=nullptr;}
 if(liquidMemDc){DeleteDC(liquidMemDc);liquidMemDc=nullptr;}
 liquidPixels=nullptr;liquidDibW=liquidDibH=0;
}
void RenderLiquidOverlayWindow(HWND panelWnd){
 if(!liquidOverlayHasData.load()){
  if(liquidOverlayWindow)ShowWindow(liquidOverlayWindow,SW_HIDE);
  if(liquidTimerOn&&panelWnd){KillTimer(panelWnd,2);liquidTimerOn=false;}
  return;
 }
 if(!liquidTimerOn&&panelWnd){SetTimer(panelWnd,2,16,nullptr);liquidTimerOn=true;}
 if(!liquidOverlayDirty.exchange(false))return;
 HWND fg=GetForegroundWindow();DWORD fgPid=0;GetWindowThreadProcessId(fg,&fgPid);
 RECT rect{};POINT origin{};
 if(!owner||fgPid!=GetCurrentProcessId()||IsIconic(owner)||
    !GetClientRect(owner,&rect)||!ClientToScreen(owner,&origin)||rect.right<=16||rect.bottom<=16){
  if(liquidOverlayWindow)ShowWindow(liquidOverlayWindow,SW_HIDE);
  return;
 }
 const int w=rect.right,h=rect.bottom;
 if(!liquidOverlayWindow){
  WNDCLASSW cls{};cls.lpfnWndProc=DefWindowProcW;cls.hInstance=instance;cls.lpszClassName=liquidClass;
  RegisterClassW(&cls);
  liquidOverlayWindow=CreateWindowExW(
   WS_EX_TOOLWINDOW|WS_EX_NOACTIVATE|WS_EX_TRANSPARENT|WS_EX_LAYERED|WS_EX_TOPMOST,
   liquidClass,L"",WS_POPUP,origin.x,origin.y,w,h,owner,nullptr,instance,nullptr);
  if(!liquidOverlayWindow)return;
 }
 if(!liquidMemDc||!liquidDib||liquidDibW!=w||liquidDibH!=h){
  FreeLiquidOverlaySurface();
  HDC screen=GetDC(nullptr);
  liquidMemDc=CreateCompatibleDC(screen);
  BITMAPINFO bi{};
  bi.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);
  bi.bmiHeader.biWidth=w;
  bi.bmiHeader.biHeight=-h;
  bi.bmiHeader.biPlanes=1;
  bi.bmiHeader.biBitCount=32;
  bi.bmiHeader.biCompression=BI_RGB;
  void* bits=nullptr;
  liquidDib=CreateDIBSection(screen,&bi,DIB_RGB_COLORS,&bits,nullptr,0);
  ReleaseDC(nullptr,screen);
  if(!liquidMemDc||!liquidDib||!bits){FreeLiquidOverlaySurface();return;}
  SelectObject(liquidMemDc,liquidDib);
  liquidPixels=static_cast<uint32_t*>(bits);
  liquidDibW=w;liquidDibH=h;
 }
 std::memset(liquidPixels,0,size_t(w)*size_t(h)*4);

 std::vector<EjaculationLiquid::ProjectedStrand> strands;
 std::vector<EjaculationLiquid::ProjectedDrop> drops;
 {
  std::lock_guard lock(liquidOverlayMutex);
  strands=liquidStrandsPending;
  drops=liquidDropsPending;
 }
 auto blendPixel=[&](int px,int py,float r,float g,float b,float a){
  if(px<0||py<0||px>=w||py>=h||a<=0.002f)return;
  a=std::clamp(a,0.f,0.96f);
  uint32_t& dst=liquidPixels[size_t(py)*size_t(w)+size_t(px)];
  const float da=float((dst>>24)&0xFF)/255.f;
  const float dr=float((dst>>16)&0xFF)/255.f;
  const float dg=float((dst>>8)&0xFF)/255.f;
  const float db=float(dst&0xFF)/255.f;
  const float outA=a+da*(1.f-a);
  const float outR=r*a+dr*(1.f-a);
  const float outG=g*a+dg*(1.f-a);
  const float outB=b*a+db*(1.f-a);
  const uint32_t A=uint32_t(std::clamp(outA*255.f,0.f,255.f));
  const uint32_t R=uint32_t(std::clamp(outR*255.f,0.f,255.f));
  const uint32_t G=uint32_t(std::clamp(outG*255.f,0.f,255.f));
  const uint32_t B=uint32_t(std::clamp(outB*255.f,0.f,255.f));
  dst=(A<<24)|(R<<16)|(G<<8)|B;
 };
 auto drawCapsule=[&](float x0,float y0,float r0,float x1,float y1,float r1,float alpha){
  const float maxR=std::max(r0,r1)+2.0f;
  const int minX=std::max(0,int(std::floor(std::min(x0,x1)-maxR)));
  const int maxX=std::min(w-1,int(std::ceil(std::max(x0,x1)+maxR)));
  const int minY=std::max(0,int(std::floor(std::min(y0,y1)-maxR)));
  const int maxY=std::min(h-1,int(std::ceil(std::max(y0,y1)+maxR)));
  const float vx=x1-x0,vy=y1-y0;
  const float segLenSq=vx*vx+vy*vy;
  for(int py=minY;py<=maxY;++py){
   for(int px=minX;px<=maxX;++px){
    const float fx=float(px)+0.5f-x0,fy=float(py)+0.5f-y0;
    const float t=segLenSq>1e-4f?std::clamp((fx*vx+fy*vy)/segLenSq,0.f,1.f):0.f;
    const float cx=fx-vx*t,cy=fy-vy*t;
    const float rad=std::max(1.2f,r0+(r1-r0)*t);
    const float dist=std::sqrt(cx*cx+cy*cy);
    if(dist>=rad+1.2f)continue;
    const float edge=std::clamp((rad+1.0f-dist)/2.0f,0.f,1.f);
    const float u=std::clamp(dist/rad,0.f,1.f);
    const float rim=u*u;
    const float specDx=(cx+rad*0.30f)/rad,specDy=(cy+rad*0.32f)/rad;
    const float spec=std::exp(-(specDx*specDx+specDy*specDy)*6.5f);
    const float rr=std::min(1.f,0.96f-0.14f*rim+0.25f*spec);
    const float gg=std::min(1.f,0.97f-0.11f*rim+0.25f*spec);
    const float bb=std::min(1.f,0.99f-0.05f*rim+0.20f*spec);
    const float aa=alpha*edge*(0.78f-0.22f*rim+0.22f*spec);
    blendPixel(px,py,rr,gg,bb,aa);
   }
  }
 };

 const float fh=float(h),fw=float(w);
 for(const auto& s:strands){
  for(size_t i=0;i+1<s.nodes.size();++i){
   const auto& a=s.nodes[i];
   const auto& b=s.nodes[i+1];
   drawCapsule(a.x*fw,a.y*fh,std::max(1.6f,a.radiusPx*fh),
               b.x*fw,b.y*fh,std::max(1.6f,b.radiusPx*fh),
               (a.alpha+b.alpha)*0.5f);
  }
 }
 for(const auto& d:drops){
  const float r=std::max(2.2f,d.radiusPx*fh);
  drawCapsule(d.x*fw,d.y*fh,r,d.x*fw,d.y*fh+0.01f,r,d.alpha);
 }

 SetWindowLongPtrW(liquidOverlayWindow,GWLP_HWNDPARENT,reinterpret_cast<LONG_PTR>(owner));
 POINT ptSrc{0,0};
 POINT ptDst{origin.x,origin.y};
 SIZE sz{w,h};
 BLENDFUNCTION bf{AC_SRC_OVER,0,255,AC_SRC_ALPHA};
 UpdateLayeredWindow(liquidOverlayWindow,nullptr,&ptDst,&sz,liquidMemDc,&ptSrc,0,&bf,ULW_ALPHA);
 ShowWindow(liquidOverlayWindow,SW_SHOWNOACTIVATE);
}
void Tick(HWND window){if(closing||fileDialogOpen||popupMenuOpen){if(expressionGaugeWindow)ShowWindow(expressionGaugeWindow,SW_HIDE);if(attachmentMarkerWindow)ShowWindow(attachmentMarkerWindow,SW_HIDE);return;}if(readSnapshot)snapshot=readSnapshot();static ULONGLONG langCheck=0;const auto now=GetTickCount64();if(now>=langCheck){langCheck=now+1500;LoadLanguage();}HWND foreground=GetForegroundWindow();DWORD pid=0;GetWindowThreadProcessId(foreground,&pid);if(!editing&&pid==GetCurrentProcessId()&&foreground!=window&&GetAncestor(foreground,GA_ROOT)!=window){HWND root=GetAncestor(foreground,GA_ROOT);if(IsWindow(root)&&IsWindowVisible(root))owner=root;}
 bool down=(GetAsyncKeyState(VK_NUMPAD0)&0x8000)!=0;bool desired=expanded;if(ToggleOpen(down,pid==GetCurrentProcessId()&&owner,previousNum0,desired)){visible=true;SetExpanded(window,desired);}if(editing&&pid!=GetCurrentProcessId()&&!vrPanelOpen.load())SetExpanded(window,false);
 UpdateAttachmentMarkerWindow(pid);
 UpdateExpressionGauge(pid);
 RenderLiquidOverlayWindow(window);
 if(vrPanelOpen.load()){width=620;height=720;Build();InvalidateRect(window,nullptr,FALSE);return;}
 if(!visible||!owner||pid!=GetCurrentProcessId()||IsIconic(owner)){if(editing)SetExpanded(window,false);ShowWindow(window,SW_HIDE);return;}RECT client{};POINT origin{};if(!GetClientRect(owner,&client)||!ClientToScreen(owner,&origin))return;height=expanded?std::max(180,std::min(800,int(client.bottom)-24)):44;width=expanded?std::max(260,std::min(620,int(client.right)-24)):std::max(96,std::min(180,int(client.right)-24));SetWindowLongPtrW(window,GWLP_HWNDPARENT,reinterpret_cast<LONG_PTR>(owner));int x=origin.x+std::clamp(int(client.right)-width-offsetX,0,std::max(0,int(client.right)-width)),y=origin.y+std::clamp(offsetY,0,std::max(0,int(client.bottom)-height));SetWindowPos(window,HWND_TOP,x,y,width,height,SWP_NOACTIVATE|SWP_SHOWWINDOW);if(editing){ClipCursor(nullptr);SetCursor(LoadCursorW(nullptr,MAKEINTRESOURCEW(32512)));}Build();InvalidateRect(window,nullptr,FALSE);}
struct NumberEntry {SliderDrag drag;std::wstring label;float value;};
INT_PTR CALLBACK NumberProc(HWND dialog,UINT msg,WPARAM w,LPARAM l){
 if(msg==WM_INITDIALOG){auto* entry=reinterpret_cast<NumberEntry*>(l);SetWindowLongPtrW(dialog,DWLP_USER,l);SetWindowTextW(dialog,entry->label.c_str());CreateWindowW(L"STATIC",T(L"輸入數值（可含負號與小數）："),WS_CHILD|WS_VISIBLE,12,10,300,22,dialog,nullptr,instance,nullptr);auto value=std::to_wstring(entry->value);auto input=CreateWindowExW(WS_EX_CLIENTEDGE,L"EDIT",value.c_str(),WS_CHILD|WS_VISIBLE|WS_TABSTOP|ES_AUTOHSCROLL,12,36,280,26,dialog,(HMENU)100,instance,nullptr);SendMessageW(input,EM_SETLIMITTEXT,48,0);CreateWindowW(L"BUTTON",T(L"保存"),WS_CHILD|WS_VISIBLE|WS_TABSTOP|BS_DEFPUSHBUTTON,112,78,80,28,dialog,(HMENU)IDOK,instance,nullptr);CreateWindowW(L"BUTTON",T(L"取消"),WS_CHILD|WS_VISIBLE|WS_TABSTOP,212,78,80,28,dialog,(HMENU)IDCANCEL,instance,nullptr);SetFocus(input);SendMessageW(input,EM_SETSEL,0,-1);return FALSE;}
 if(msg==WM_COMMAND&&LOWORD(w)==IDOK){auto* entry=reinterpret_cast<NumberEntry*>(GetWindowLongPtrW(dialog,DWLP_USER));wchar_t text[49]{};GetDlgItemTextW(dialog,100,text,49);std::wistringstream input(text);float value;bool valid=bool(input>>value);input>>std::ws;if(!valid||!input.eof()||!std::isfinite(value)||value<entry->drag.low||value>entry->drag.high){auto range=std::to_wstring(entry->drag.low)+L" ~ "+std::to_wstring(entry->drag.high);MessageBoxW(dialog,range.c_str(),T(L"請輸入範圍內的數字"),MB_OK|MB_ICONWARNING);return TRUE;}entry->value=value;EndDialog(dialog,IDOK);return TRUE;}
 if((msg==WM_COMMAND&&LOWORD(w)==IDCANCEL)||msg==WM_CLOSE){EndDialog(dialog,IDCANCEL);return TRUE;}return FALSE;
}
void EnterNumber(HWND window,int index){BeginTune(index,0);NumberEntry entry{sliderDrag,rows[index].label,sliderDrag.initial};sliderDrag.active=false;struct Template{DLGTEMPLATE dialog;WORD menu,klass,title;} layout{};layout.dialog.style=WS_POPUP|WS_CAPTION|WS_SYSMENU|DS_MODALFRAME;layout.dialog.cx=210;layout.dialog.cy=80;fileDialogOpen=true;auto result=DialogBoxIndirectParamW(instance,&layout.dialog,window,NumberProc,reinterpret_cast<LPARAM>(&entry));fileDialogOpen=false;if(result==IDOK&&execute){auto command=entry.drag.command;command.value=entry.value;execute(command);}}
void ChooseCameraHotkey(HWND window,int y){auto menu=CreatePopupMenu();if(!menu)return;for(int key=VK_F1;key<=VK_F12;++key){auto label=L"F"+std::to_wstring(key-VK_F1+1);AppendMenuW(menu,MF_STRING|(snapshot.freeCameraHotkey==key?MF_CHECKED:0),key,label.c_str());}for(int key='0';key<='Z';++key)if(FreeCamera::ValidHotkey(key)){std::wstring label(1,wchar_t(key));AppendMenuW(menu,MF_STRING|(key=='0'||key=='B'?MF_MENUBARBREAK:0)|(snapshot.freeCameraHotkey==key?MF_CHECKED:0),key,label.c_str());}POINT at{12,y+34};ClientToScreen(window,&at);auto key=TrackPopupMenuEx(menu,TPM_RETURNCMD|TPM_NONOTIFY,at.x,at.y,window,nullptr);DestroyMenu(menu);if(key&&execute)execute({Action::FreeCameraHotkey,int(key)});}
LRESULT CALLBACK Proc(HWND window,UINT msg,WPARAM w,LPARAM l){int x=GET_X_LPARAM(l),y=GET_Y_LPARAM(l);switch(msg){case WM_APP+10:{const bool open=w!=0;vrPanelOpen=open;vrSidebarHover=vrSidebarPressed=-1;if(open){visible=true;expanded=true;editing=true;width=620;height=720;ShowWindow(window,SW_SHOWNOACTIVATE);SetWindowPos(window,HWND_TOP,offsetX,offsetY,width+vrSidebarWidth,height,SWP_NOACTIVATE|SWP_SHOWWINDOW);Build();InvalidateRect(window,nullptr,FALSE);}else{if(editing)SetExpanded(window,false);else expanded=false;Tick(window);}return 0;}case WM_APP+11:{if(!vrPanelOpen.load())return 0;VrPointerPacket pkt{};{std::lock_guard lock(vrPtrMutex);pkt=vrPtrPending;vrPtrPending.wheel=0;vrPtrDirty=false;}if(pkt.x<vrSidebarWidth){const int pad=6,avail=std::max(180,height-pad*2),slotH=std::max(1,avail/9);const int slot=std::clamp((pkt.y-pad)/slotH,0,8);vrSidebarHover=slot;hover=-1;if(pkt.down&&!pkt.prevDown){vrSidebarPressed=slot;}else if(!pkt.down&&pkt.prevDown){const int fire=(vrSidebarPressed>=0?vrSidebarPressed:slot);vrSidebarPressed=-1;if(fire>=0&&fire<9&&execute)execute({Action::Start,fire});}if(readSnapshot)snapshot=readSnapshot();Build();InvalidateRect(window,nullptr,FALSE);return 0;}vrSidebarHover=-1;pkt.x-=vrSidebarWidth;if(pkt.wheel!=0){scroll-=pkt.wheel/WHEEL_DELTA*68;Build();}hover=Hit(pkt.y);hoverX=pkt.x;hoverY=pkt.y;if(pkt.down&&!pkt.prevDown){if(pkt.y<44&&pkt.x<100){ChooseLanguage(window);}else if(pkt.y>=44){int i=Hit(pkt.y);pressed=i;if(i>=0&&rows[i].slider){const bool timeline=rows[i].action==Action::Seek||rows[i].action==Action::MainSeek;int side=StepButtonAt(rows[i],pkt.x);if(side&&!rows[i].disabled){StepTune(i,side);pressed=-1;}else{int inset=HasFineSteps(rows[i])?stepButtonRoom:0;if(pkt.x>=SliderStart(timeline,rows[i].depth)+inset-6&&pkt.x<=SliderEnd(timeline)-inset+6){dragField=i;BeginTune(i,pkt.x);Tune(i,pkt.x);}}}}}else if(pkt.down&&dragField>=0){Tune(dragField,pkt.x);}else if(!pkt.down&&pkt.prevDown){if(dragField>=0){dragField=-1;FinishTune();}else{int i=Hit(pkt.y);if(i<0)i=pressed;pressed=-1;if(i>=0&&i<int(rows.size())&&!rows[i].notice&&!rows[i].disabled&&!rows[i].slider){auto row=rows[i];if(row.action==Action::ActorBar){const int col=ActorColumn(pkt.x);if(col!=1)row.action=col==2?Action::DraftTarget:snapshot.connected?Action::Scan:Action::Connect;}if(row.paired&&pkt.x>=width/2){if(!row.rightDisabled){row.action=row.rightAction;row.index=row.rightIndex;}else row.disabled=true;}else if(row.paired&&row.leftDisabled){row.disabled=true;}if(!row.disabled){if(row.action==Action::Page){for(const auto& tab:PageTabs(row.y))if(pkt.x>=tab.left&&pkt.x<=tab.right&&pkt.y>=tab.top&&pkt.y<=tab.bottom){page=tab.id;if(page==3&&execute)execute({Action::ExternalGet});scroll=0;Build();break;}}else if(row.action==Action::VrRenderMode){ChooseExpressionOption(window,row.y,Action::VrRenderMode,snapshot.vrRenderMode,{L"同步成對立體（交替眼）",L"快速交替眼（高幀率）",L"單眼 6DoF 頭追（零閃爍）",L"真同幀雙眼立體（推薦預設）"});}else if(row.action==Action::VrAnchorMode){ChooseExpressionOption(window,row.y,Action::VrAnchorMode,snapshot.vrAnchorMode,{L"跟隨相機（第三人稱）",L"第一人稱（角色頭部）",L"自由觀賞（自由相機預設）"});}else if(row.action==Action::VrUiMode){ChooseExpressionOption(window,row.y,Action::VrUiMode,snapshot.vrUiMode,{L"原畫面直通",L"隱藏遊戲 UI（純淨觀賞）"});}else if(row.action==Action::VrSquareRes){ChooseExpressionOption(window,row.y,Action::VrSquareRes,snapshot.vrSquareRes,{L"維持原視窗",L"1440×1440 方形高畫質",L"1800×1800 方形高清晰",L"2160×2160 方形極致"});}else if(row.action==Action::VoiceSelect){ChooseExpressionOption(window,row.y,Action::VoiceSelect,snapshot.voice,{L"關閉",L"少女",L"御姐"});}else if(row.action==Action::ControlledVisibility){ChooseExpressionOption(window,row.y,Action::ControlledVisibility,snapshot.controlledVisibility,{L"主控全部顯示",L"主控頭部隱藏",L"主控僅陰莖顯示",L"主控不顯示"});}else if(!row.group.empty()){groups[row.group]=!groups[row.group];Build();}else if(execute){execute({row.action,row.index,row.value,row.boneKey});}}}}}if(readSnapshot)snapshot=readSnapshot();Build();InvalidateRect(window,nullptr,FALSE);return 0;}case WM_APP+14:if(!owner){modalError=T(L"請先回遊戲，再選擇 FBX");return 0;}SetExpanded(window,true);FileDialog(window,w?Action::ImportControlledFbx:Action::ImportFbx);SetExpanded(window,false);Tick(window);return 0;case WM_APP+16:SetExpanded(window,true);page=0;groups["sectionImport"]=true;BlenderFolderDialog(window);Tick(window);return 0;case WM_APP+18:SetExpanded(window,true);FileDialog(window,w?Action::PairExport:Action::PairImport);Tick(window);return 0;case WM_APP+17:SetExpanded(window,true);FileDialog(window,w?Action::MainExportAnimation:Action::ExportAnimation);Tick(window);return 0;case WM_MOUSELEAVE:hover=-1;hoverX=-1;hoverY=-1;InvalidateRect(window,nullptr,FALSE);return 0;case WM_MOUSEACTIVATE:return editing?MA_ACTIVATE:MA_NOACTIVATE;case WM_KEYDOWN:if(w==VK_ESCAPE&&editing){SetExpanded(window,false);Tick(window);}return 0;case WM_ERASEBKGND:return 1;case WM_PAINT:Paint(window);return 0;case WM_TIMER:if(w==2){RenderLiquidOverlayWindow(window);return 0;}Tick(window);return 0;case WM_MOUSEMOVE:if(animationDrag>=0){int i=Hit(y);dropAnimation=i>=0&&rows[i].action==Action::ReorderAnimation?rows[i].index:-1;modalError=dropAnimation>=0?T(L"放開拖至第 ")+std::to_wstring(dropAnimation+1)+T(L" 個位置"):T(L"拖曳動畫列表調整順序");}else if(dragField>=0){Tune(dragField,x);InvalidateRect(window,nullptr,FALSE);}else if(dragging){POINT at{};GetCursorPos(&at);if(std::abs(at.x-dragFrom.x)+std::abs(at.y-dragFrom.y)>2)headerMoved=true;offsetX-=at.x-dragFrom.x;offsetY+=at.y-dragFrom.y;dragFrom=at;Tick(window);}else{hover=Hit(y);hoverX=x;hoverY=y;TRACKMOUSEEVENT tracking{sizeof(tracking),TME_LEAVE,window,0};TrackMouseEvent(&tracking);InvalidateRect(window,nullptr,FALSE);}return 0;case WM_LBUTTONDOWN:mouseCaptured=true;if(y<44&&x<100){mouseCaptured=false;if(editing){ChooseLanguage(window);return 0;}SetExpanded(window,true);ChooseLanguage(window);return 0;}if(y<44){dragging=true;GetCursorPos(&dragFrom);headerMoved=false;}else{int i=Hit(y);pressed=i;if(i>=0&&rows[i].action==Action::ReorderAnimation&&x<width-90){animationDrag=rows[i].index;dropAnimation=animationDrag;}if(i>=0&&rows[i].slider){const bool timeline=rows[i].action==Action::Seek||rows[i].action==Action::MainSeek;int side=StepButtonAt(rows[i],x);
 if(side&&!rows[i].disabled){StepTune(i,side);pressed=-1;SetCapture(window);InvalidateRect(window,nullptr,FALSE);return 0;}
 int inset=HasFineSteps(rows[i])?stepButtonRoom:0;
 if(x>=SliderStart(timeline,rows[i].depth)+inset-6&&x<=SliderEnd(timeline)-inset+6){dragField=i;BeginTune(i,x);Tune(i,x);}}}SetCapture(window);return 0;case WM_LBUTTONUP:{int dragged=animationDrag,dropped=dropAnimation;animationDrag=dropAnimation=-1;mouseCaptured=false;bool wasDrag=dragging;dragging=false;dragField=-1;FinishTune();ReleaseCapture();if(dragged>=0){if(dropped>=0&&dragged!=dropped&&dragged<int(snapshot.animations.size()))execute({Action::ReorderAnimation,dropped,0,snapshot.animations[dragged].substr(5)});modalError.clear();Tick(window);return 0;}if(y<44){if(wasDrag&&!headerMoved){SetExpanded(window,!expanded);Tick(window);}return 0;}int i=Hit(y);if(i<0||i!=pressed||rows[i].notice||rows[i].disabled)return 0;if(rows[i].slider){if(x>=width-72&&(rows[i].action==Action::BoneValue||rows[i].action==Action::Grip||rows[i].action==Action::ExpressionStudioTune))EnterNumber(window,i);Tick(window);return 0;}auto row=rows[i];if(row.action==Action::PairSelect){const auto bounds=PairListBounds();if(x<bounds.front()||x>=bounds.back())return 0;const int column=PairListColumn(x);row.action=column==0?Action::PairSelect:column==1?Action::PairRename:Action::PairDelete;}if(row.action==Action::ActorBar){const int column=ActorColumn(x);if(column==1)return 0;row.action=column==2?Action::DraftTarget:snapshot.connected?Action::Scan:Action::Connect;}if(row.paired&&((x<width/2&&row.leftDisabled)||(x>=width/2&&row.rightDisabled)))return 0;if(row.paired&&x>=width/2){row.action=row.rightAction;row.index=row.rightIndex;}if(row.action==Action::Page){for(const auto& tab:PageTabs(row.y))if(x>=tab.left&&x<=tab.right&&y>=tab.top&&y<=tab.bottom){page=tab.id;if(page==3&&execute)execute({Action::ExternalGet});scroll=0;Build();break;}}else if(row.action==Action::VoiceSelect){ChooseExpressionOption(window,row.y,Action::VoiceSelect,snapshot.voice,{L"關閉",L"少女",L"御姐"});}else if(row.action==Action::ControlledVisibility){ChooseExpressionOption(window,row.y,Action::ControlledVisibility,snapshot.controlledVisibility,{L"主控全部顯示",L"主控頭部隱藏",L"主控僅陰莖顯示",L"主控不顯示"});}else if(row.action==Action::ExpressionGaze){ChooseExpressionOption(window,row.y,Action::ExpressionGaze,snapshot.expression.gazeMode,{L"正常",L"翻白眼",L"鬥雞眼",L"阿黑顏（翻白＋鬥雞）",L"迷離（微垂眼）"});}else if(row.action==Action::ExpressionTremor){ChooseExpressionOption(window,row.y,Action::ExpressionTremor,snapshot.expression.tremorMode,{L"關閉",L"自動（高潮時）",L"常開"});}else if(row.action==Action::ExpressionBrows){ChooseExpressionOption(window,row.y,Action::ExpressionBrows,snapshot.expression.browsMode,{L"關閉",L"自動（隨眼神）",L"常開"});}else if(row.action==Action::ExpressionMouth){ChooseExpressionOption(window,row.y,Action::ExpressionMouth,snapshot.expression.mouthMode,{L"關閉",L"微張呼吸",L"高潮張嘴"});}else if(row.action==Action::ExpressionTongue){ChooseExpressionOption(window,row.y,Action::ExpressionTongue,snapshot.expression.tongueMode,{L"關閉",L"自動（高潮張嘴時）",L"常開"});}else if(row.action==Action::ExpressionBlush){ChooseExpressionOption(window,row.y,Action::ExpressionBlush,snapshot.expression.blushMode,{L"關閉",L"微紅",L"潮紅"});}else if(row.action==Action::ExpressionBlushIndex){constexpr std::array<const wchar_t*,3> names{L"臉紅",L"噁心",L"害羞"};constexpr std::array<int,3> values{0,1,3};const int effIdx=AhegaoExpression::EffectiveBlushChannel(snapshot.expression);const int cur=effIdx==1?1:(effIdx==3?2:0);auto menu=CreatePopupMenu();if(menu){for(size_t k=0;k<names.size();++k)AppendMenuW(menu,MF_STRING|(int(k)==cur?MF_CHECKED:0),k+1,T(names[k]));POINT point{16,row.y+32};ClientToScreen(window,&point);auto chosen=TrackPopupMenuEx(menu,TPM_RETURNCMD|TPM_NONOTIFY,point.x,point.y,window,nullptr);DestroyMenu(menu);if(chosen&&chosen<=values.size()&&execute)execute({Action::ExpressionBlushIndex,values[chosen-1]});}}else if(row.action==Action::ExpressionClimaxPreset){ChooseExpressionOption(window,row.y,Action::ExpressionClimaxPreset,snapshot.expression.climaxPreset,{L"無（預設高潮）",L"羞憤忍耐",L"嬌羞愉悅",L"迷離沉淪"});}else if(row.action==Action::ExpressionStudioSlot){ChooseExpressionOption(window,row.y,Action::ExpressionStudioSlot,std::clamp(snapshot.expressionStudio.activeSlot,0,AhegaoExpression::StudioSlotCount-1),{L"1-1 羞憤忍耐 · 階段 1",L"1-2 羞憤忍耐 · 階段 2",L"1-3 羞憤忍耐 · 階段 3",L"2-1 嬌羞愉悅 · 階段 1",L"2-2 嬌羞愉悅 · 階段 2",L"2-3 嬌羞愉悅 · 階段 3",L"3-1 迷離沉淪 · 階段 1",L"3-2 迷離沉淪 · 階段 2",L"3-3 迷離沉淪 · 階段 3"});}else if(row.action==Action::ExpressionStudioSlotBlushChannel){constexpr std::array<const wchar_t*,3> names{L"臉紅",L"噁心",L"害羞"};constexpr std::array<int,3> values{0,1,3};const int sIdx=std::clamp(snapshot.expressionStudio.activeSlot,0,AhegaoExpression::StudioSlotCount-1);const int effIdx=AhegaoExpression::NormalizeBlushChannel(snapshot.expressionStudio.slots[static_cast<size_t>(sIdx)].blushChannel);const int cur=effIdx==1?1:(effIdx==3?2:0);auto menu=CreatePopupMenu();if(menu){for(size_t k=0;k<names.size();++k)AppendMenuW(menu,MF_STRING|(int(k)==cur?MF_CHECKED:0),k+1,T(names[k]));POINT point{16,row.y+32};ClientToScreen(window,&point);auto chosen=TrackPopupMenuEx(menu,TPM_RETURNCMD|TPM_NONOTIFY,point.x,point.y,window,nullptr);DestroyMenu(menu);if(chosen&&chosen<=values.size()&&execute)execute({Action::ExpressionStudioSlotBlushChannel,values[chosen-1]});}}else if(row.action==Action::ExpressionStudioExport){FileDialog(window,Action::ExpressionStudioExport);}else if(row.action==Action::ExpressionPresetStage){constexpr std::array<const wchar_t*,3> names{L"階段 1（前段）",L"階段 2（中段）",L"階段 3（高潮）"};const int cur=std::clamp(snapshot.expression.presetStage,1,3)-1;auto menu=CreatePopupMenu();if(menu){for(size_t k=0;k<names.size();++k)AppendMenuW(menu,MF_STRING|(int(k)==cur?MF_CHECKED:0),k+1,T(names[k]));POINT point{16,row.y+32};ClientToScreen(window,&point);auto chosen=TrackPopupMenuEx(menu,TPM_RETURNCMD|TPM_NONOTIFY,point.x,point.y,window,nullptr);DestroyMenu(menu);if(chosen&&chosen<=names.size()&&execute)execute({Action::ExpressionPresetStage,int(chosen)});}}else if(row.action==Action::PairRename){auto it=std::find(snapshot.pairedIds.begin(),snapshot.pairedIds.end(),row.boneKey);if(it!=snapshot.pairedIds.end())RenamePair(window,row.boneKey,Wide(snapshot.pairedNames[it-snapshot.pairedIds.begin()]));}else if(row.action==Action::PairDelete){if(execute&&MessageBoxW(window,T(L"刪除此配對動畫？對應的快捷鍵會清除。"),T(L"刪除配對動畫"),MB_YESNO|MB_ICONQUESTION|MB_DEFBUTTON2)==IDYES)execute({row.action,0,0,row.boneKey});}else if(row.action==Action::DraftTarget||row.action==Action::PairAssign){const auto& choices=row.action==Action::DraftTarget?snapshot.targets:snapshot.pairedIds;HMENU menu=CreatePopupMenu();for(size_t n=0;n<choices.size();++n){auto label=row.action==Action::DraftTarget?EaiLanguage::Translate(Wide(CharacterNames::Name(choices[n]))):Wide(snapshot.pairedNames[n]);AppendMenuW(menu,MF_STRING,n+1,label.c_str());}POINT at{row.action==Action::DraftTarget?8+2*(width-16)/3:12,row.y+34};ClientToScreen(window,&at);auto choice=TrackPopupMenuEx(menu,TPM_RETURNCMD|TPM_NONOTIFY,at.x,at.y,window,nullptr);DestroyMenu(menu);if(choice&&choice<=choices.size())execute({row.action,row.index,0,choices[choice-1]});}else if(row.action==Action::SpawnCharacterSelect){HMENU menu=CreatePopupMenu();for(int n=0;n<int(snapshot.spawnCharacters.size());++n){auto label=EaiLanguage::Translate(Wide(CharacterNames::Name(snapshot.spawnCharacters[n])));AppendMenuW(menu,MF_STRING,n+1,label.c_str());}POINT at{12,row.y+34};ClientToScreen(window,&at);auto choice=TrackPopupMenuEx(menu,TPM_RETURNCMD|TPM_NONOTIFY,at.x,at.y,window,nullptr);DestroyMenu(menu);if(choice&&choice<=snapshot.spawnCharacters.size())execute({Action::SpawnCharacterSelect,0,0,snapshot.spawnCharacters[choice-1]});}else if(row.action==Action::BreastCharacter){HMENU menu=CreatePopupMenu();for(int n=0;n<int(snapshot.breastCharacters.size());++n){auto label=EaiLanguage::Translate(Wide(CharacterNames::Name(snapshot.breastCharacters[n])));AppendMenuW(menu,MF_STRING,n+1,label.c_str());}POINT at{12,row.y+34};ClientToScreen(window,&at);auto choice=TrackPopupMenuEx(menu,TPM_RETURNCMD|TPM_NONOTIFY,at.x,at.y,window,nullptr);DestroyMenu(menu);if(choice&&choice<=snapshot.breastCharacters.size())execute({Action::BreastCharacter,0,0,snapshot.breastCharacters[choice-1]});}else if(row.action==Action::VrRenderMode){ChooseExpressionOption(window,row.y,Action::VrRenderMode,snapshot.vrRenderMode,{L"同步成對立體（交替眼）",L"快速交替眼（高幀率）",L"單眼 6DoF 頭追（零閃爍）",L"真同幀雙眼立體（推薦預設）"});}else if(row.action==Action::VrAnchorMode){ChooseExpressionOption(window,row.y,Action::VrAnchorMode,snapshot.vrAnchorMode,{L"跟隨相機（第三人稱）",L"第一人稱（角色頭部）",L"自由觀賞（自由相機預設）"});}else if(row.action==Action::VrUiMode){ChooseExpressionOption(window,row.y,Action::VrUiMode,snapshot.vrUiMode,{L"原畫面直通",L"隱藏遊戲 UI（純淨觀賞）"});}else if(row.action==Action::VrSquareRes){ChooseExpressionOption(window,row.y,Action::VrSquareRes,snapshot.vrSquareRes,{L"維持原視窗",L"1440×1440 方形高畫質",L"1800×1800 方形高清晰",L"2160×2160 方形極致"});}else if(row.action==Action::FreeCameraToggle){if(execute){if(snapshot.connected&&!snapshot.freeCameraEnabled)SetExpanded(window,false);execute({row.action});}}else if(row.action==Action::FreeCameraHotkey){ChooseCameraHotkey(window,row.y);}else if(row.action==Action::BlenderFolder){BlenderFolderDialog(window);}else if((row.action==Action::SliceSave||row.action==Action::MainSliceSave)){SaveSlice(window,row.action);}else if((row.action==Action::DraftMotion||row.action==Action::ControlledMotion)){ChooseMotion(window,row.y,row.action==Action::ControlledMotion);}else if((row.action==Action::SupportMode||row.action==Action::MainSupportMode)){ChooseSupport(window,row.y,row.action==Action::MainSupportMode);}else if(row.action==Action::FbxAction){ChooseManagerPreset(window,row.y);}else if(row.action==Action::Capture&&!snapshot.prepared){modalError=T(L"請先準備匯出");}else if(row.action==Action::ReorderAnimation){if(row.index>=0&&row.index<int(snapshot.animations.size())){if(MessageBoxW(window,T(L"刪除此動畫？引用它的插槽會保留並標示動畫缺失。"),T(L"刪除動畫"),MB_YESNO|MB_ICONQUESTION)==IDYES)execute({Action::DeleteAnimation,0,0,snapshot.animations[row.index].substr(5)});}}else if(!row.group.empty()){groups[row.group]=!groups[row.group];if(row.group=="attachmentSettings"&&groups[row.group]&&execute)execute({Action::AttachmentGet});Build();}else if(row.action==Action::Save&&row.index==-1){selected=(selected+1)%9;Build();}else if(row.action==Action::PairExport||row.action==Action::PairImport||row.action==Action::Import||row.action==Action::ImportSetting||(row.action==Action::ImportFbx||row.action==Action::ImportControlledFbx)||(row.action==Action::ExportAnimation||row.action==Action::MainExportAnimation))FileDialog(window,row.action,row.index);else if(execute){execute({row.action,row.index,row.value,row.boneKey});}Tick(window);return 0;}case WM_CAPTURECHANGED:animationDrag=dropAnimation=-1;mouseCaptured=false;dragField=-1;FinishTune();dragging=false;return 0;case WM_MOUSEWHEEL:scroll-=GET_WHEEL_DELTA_WPARAM(w)/WHEEL_DELTA*68;Build();InvalidateRect(window,nullptr,FALSE);return 0;case WM_CLOSE:if(editing)SetExpanded(window,false);DestroyWindow(window);return 0;case WM_DESTROY:panel=nullptr;PostQuitMessage(0);return 0;}return DefWindowProcW(window,msg,w,l);}
DWORD WINAPI Run(void*){LoadLanguage();MSG warm{};PeekMessageW(&warm,nullptr,0,0,PM_NOREMOVE);GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,reinterpret_cast<LPCWSTR>(&Run),reinterpret_cast<HMODULE*>(&instance));WNDCLASSEXW cls{sizeof(cls)};cls.hInstance=instance;cls.lpfnWndProc=Proc;cls.hCursor=LoadCursorW(nullptr,MAKEINTRESOURCEW(32512));cls.lpszClassName=L"Endfield.Interaction.Panel";RegisterClassExW(&cls);font=CreateFontW(-16,0,0,0,FW_NORMAL,FALSE,FALSE,FALSE,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,DEFAULT_QUALITY,DEFAULT_PITCH,L"Microsoft JhengHei UI");titleFont=CreateFontW(-23,0,0,0,FW_BOLD,FALSE,FALSE,FALSE,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,DEFAULT_QUALITY,DEFAULT_PITCH,L"Microsoft JhengHei UI");noteFont=CreateFontW(-13,0,0,0,FW_NORMAL,FALSE,FALSE,FALSE,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,DEFAULT_QUALITY,DEFAULT_PITCH,L"Microsoft JhengHei UI");HWND window=CreateWindowExW(WS_EX_TOOLWINDOW|WS_EX_NOACTIVATE,cls.lpszClassName,L"Endfield Interaction",WS_POPUP,0,0,width,44,nullptr,nullptr,instance,nullptr);panel=window;if(!window){DeleteObject(font);DeleteObject(titleFont);DeleteObject(noteFont);return 1;}SetTimer(window,1,100,nullptr);MSG msg{};while(!closing&&GetMessageW(&msg,nullptr,0,0)>0){TranslateMessage(&msg);DispatchMessageW(&msg);}if(editing)SetExpanded(window,false);if(IsWindow(window))DestroyWindow(window);if(font)DeleteObject(font);font=nullptr;if(titleFont)DeleteObject(titleFont);if(noteFont)DeleteObject(noteFont);titleFont=noteFont=nullptr;if(expressionGaugeWindow){DestroyWindow(expressionGaugeWindow);expressionGaugeWindow=nullptr;}if(attachmentMarkerWindow){DestroyWindow(attachmentMarkerWindow);attachmentMarkerWindow=nullptr;}if(liquidOverlayWindow){DestroyWindow(liquidOverlayWindow);liquidOverlayWindow=nullptr;}FreeLiquidOverlaySurface();UnregisterClassW(liquidClass,instance);UnregisterClassW(markerClass,instance);UnregisterClassW(cls.lpszClassName,instance);return 0;}
}
bool RequestPairPicker(bool save){auto window=panel.load();return window&&PostMessageW(window,WM_APP+18,save,0)!=FALSE;}
bool RequestBlenderPicker(){auto window=panel.load();return window&&PostMessageW(window,WM_APP+16,0,0)!=FALSE;}
bool RequestAnimationSavePicker(bool main){auto window=panel.load();return window&&PostMessageW(window,WM_APP+17,main?1:0,0)!=FALSE;}
bool RequestFbxPicker(bool main){auto window=panel.load();return window&&PostMessageW(window,WM_APP+14,main?1:0,0)!=FALSE;}
bool Start(Read read,Execute command){if(threadHandle)return true;readSnapshot=read;execute=command;closing=false;visible=true;threadHandle=CreateThread(nullptr,0,Run,nullptr,0,&threadId);return threadHandle!=nullptr;}
void Stop(){closing=true;mouseCaptured=false;if(threadHandle){auto window=panel.load();if(window){HWND popup=GetLastActivePopup(window);if(popup&&popup!=window)PostMessageW(popup,WM_CLOSE,0,0);PostMessageW(window,WM_CLOSE,0,0);}PostThreadMessageW(threadId,WM_QUIT,0,0);WaitForSingleObject(threadHandle,2000);CloseHandle(threadHandle);threadHandle=nullptr;}panel=nullptr;}
void Show(bool show){visible=show;}
bool Editing(){return editing.load();}
bool MouseOver(){if(mouseCaptured)return true;auto window=panel.load();if(!window||!IsWindowVisible(window))return false;POINT cursor{};RECT rect{};return GetCursorPos(&cursor)&&GetWindowRect(window,&rect)&&PtInRect(&rect,cursor);}
void SetVrPanelOpen(bool open){vrPanelOpen=open;if(!open)vrPrevTrigger=false;auto window=panel.load();if(window)PostMessageW(window,WM_APP+10,open?1:0,0);}
bool CopyVrPanelBgra(std::vector<uint8_t>& outPixels,int& outWidth,int& outHeight){
 std::lock_guard lock(vrFrameMutex);
 if(vrFrameBgra.empty()||vrFrameW<=0||vrFrameH<=0)return false;
 outPixels=vrFrameBgra;outWidth=vrFrameW;outHeight=vrFrameH;return true;
}
void InjectVrPointer(float u,float v,bool triggerDown,int wheelDelta){
 auto window=panel.load();
 if(!window||!vrPanelOpen.load())return;
 int w=0,h=0;
 {std::lock_guard lock(vrFrameMutex);w=vrFrameW;h=vrFrameH;}
 if(w<=0||h<=0){w=620+vrSidebarWidth;h=720;}
 const int px=std::clamp(int(std::lround(u*float(w-1))),0,w-1);
 const int py=std::clamp(int(std::lround(v*float(h-1))),0,h-1);
 const bool wasDown=vrPrevTrigger.exchange(triggerDown);
 {
  std::lock_guard lock(vrPtrMutex);
  vrPtrPending.x=px;
  vrPtrPending.y=py;
  vrPtrPending.down=triggerDown;
  vrPtrPending.prevDown=wasDown;
  vrPtrPending.wheel+=wheelDelta;
 }
 if(!vrPtrDirty.exchange(true)||triggerDown!=wasDown){
  PostMessageW(window,WM_APP+11,0,0);
 }
}
void UpdateLiquidOverlay(const std::vector<EjaculationLiquid::ProjectedStrand>& strands,
                         const std::vector<EjaculationLiquid::ProjectedDrop>& drops){
 {
  std::lock_guard lock(liquidOverlayMutex);
  liquidStrandsPending=strands;
  liquidDropsPending=drops;
 }
 const bool has=!strands.empty()||!drops.empty();
 liquidOverlayHasData=has;
 liquidOverlayDirty=true;
}
}


