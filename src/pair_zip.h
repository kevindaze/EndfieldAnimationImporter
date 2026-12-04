#pragma once
#include <msopc.h>
#include <wrl/client.h>
#include <filesystem>
#include <stdexcept>
#include <string>
#pragma comment(lib,"ole32.lib")
namespace PairZip {
using Microsoft::WRL::ComPtr;
inline void Check(HRESULT result){
 if(FAILED(result))throw std::runtime_error("無法讀寫配對 ZIP");
}
class Apartment {
 HRESULT result=CoInitializeEx(nullptr,COINIT_MULTITHREADED);
public:
 Apartment(){if(result!=RPC_E_CHANGED_MODE)Check(result);}
 ~Apartment(){if(SUCCEEDED(result))CoUninitialize();}
};
class Package {
 Apartment apartment;
 ComPtr<IOpcFactory> factory;
 ComPtr<IStream> input;
 ComPtr<IOpcPackage> package;
 ComPtr<IOpcPartSet> parts;
 size_t total=0;
 void Account(size_t size){
  if(size>128ull*1024*1024||size>1024ull*1024*1024-total)throw std::runtime_error("配對 ZIP 資料過大");
  total+=size;
 }
 ComPtr<IOpcPartUri> Uri(const std::wstring& name){
  ComPtr<IOpcPartUri> uri;Check(factory->CreatePartUri(name.c_str(),&uri));return uri;
 }
public:
 explicit Package(const std::filesystem::path& path={}){
  Check(CoCreateInstance(__uuidof(OpcFactory),nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&factory)));
  if(path.empty())Check(factory->CreatePackage(&package));
  else{
   Check(factory->CreateStreamOnFile(path.c_str(),OPC_STREAM_IO_READ,nullptr,FILE_ATTRIBUTE_NORMAL,&input));
   Check(factory->ReadPackageFromStream(input.Get(),OPC_READ_DEFAULT,&package));
  }
  Check(package->GetPartSet(&parts));
 }
 void Add(const std::wstring& name,const std::string& bytes){
  Account(bytes.size());ComPtr<IOpcPart> part;ComPtr<IStream> stream;
  Check(parts->CreatePart(Uri(name).Get(),L"application/json",OPC_COMPRESSION_NORMAL,&part));
  Check(part->GetContentStream(&stream));ULONG written=0;
  Check(stream->Write(bytes.data(),static_cast<ULONG>(bytes.size()),&written));
  if(written!=bytes.size())throw std::runtime_error("配對 ZIP 寫入不完整");
 }
 std::string Read(const std::wstring& name){
  ComPtr<IOpcPart> part;ComPtr<IStream> stream;Check(parts->GetPart(Uri(name).Get(),&part));
  Check(part->GetContentStream(&stream));STATSTG stat{};Check(stream->Stat(&stat,STATFLAG_NONAME));
  Account(stat.cbSize.QuadPart);std::string bytes(static_cast<size_t>(stat.cbSize.QuadPart),'\0');ULONG count=0;
  Check(stream->Read(bytes.data(),static_cast<ULONG>(bytes.size()),&count));
  if(count!=bytes.size())throw std::runtime_error("配對 ZIP 讀取不完整");
  return bytes;
 }
 void Save(const std::filesystem::path& path){
  wchar_t temp[MAX_PATH]{};
  if(!GetTempFileNameW(path.parent_path().c_str(),L"eai",0,temp))throw std::runtime_error("無法建立配對 ZIP");
  try{
   ComPtr<IStream> stream;Check(factory->CreateStreamOnFile(temp,OPC_STREAM_IO_WRITE,nullptr,FILE_ATTRIBUTE_NORMAL,&stream));
   Check(factory->WritePackageToStream(package.Get(),OPC_WRITE_DEFAULT,stream.Get()));stream.Reset();
   if(!MoveFileExW(temp,path.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH))throw std::runtime_error("無法保存配對 ZIP");
  }catch(...){DeleteFileW(temp);throw;}
 }
};
}
