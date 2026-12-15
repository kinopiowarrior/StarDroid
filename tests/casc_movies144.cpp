// Authored CASC API adapter verifies production locale selection without game assets.
#include "../native/remastered/casc_import.h"
#include "CascLib.h"
#include <algorithm>
#include <cassert>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>
namespace fs=std::filesystem;
struct Asset {std::string name,bytes;bool available=true;};
static std::vector<Asset> assets;
static size_t cursor;
struct Open {Asset* asset;size_t offset=0;};
static void found(PCASC_FIND_DATA data) {std::memset(data,0,sizeof(*data));std::strcpy(data->szFileName,assets[cursor].name.c_str());data->NameType=CascNameFull;data->FileSize=assets[cursor].bytes.size();data->bFileAvailable=assets[cursor].available;}
extern "C" bool WINAPI CascOpenStorage(LPCTSTR,DWORD,HANDLE* storage){*storage=&assets;return true;}
extern "C" bool WINAPI CascCloseStorage(HANDLE){return true;}
extern "C" HANDLE WINAPI CascFindFirstFile(HANDLE,LPCSTR,PCASC_FIND_DATA data,LPCTSTR){cursor=0;found(data);return &cursor;}
extern "C" bool WINAPI CascFindNextFile(HANDLE,PCASC_FIND_DATA data){if(++cursor>=assets.size())return false;found(data);return true;}
extern "C" bool WINAPI CascFindClose(HANDLE){return true;}
extern "C" bool WINAPI CascOpenFile(HANDLE,const void* name,DWORD,DWORD flags,HANDLE* file){assert(flags&CASC_STRICT_DATA_CHECK);for(auto& asset:assets)if(asset.name==static_cast<const char*>(name)&&asset.available){*file=new Open{&asset};return true;}return false;}
extern "C" bool WINAPI CascCloseFile(HANDLE file){delete static_cast<Open*>(file);return true;}
extern "C" bool WINAPI CascGetFileSize64(HANDLE file,PULONGLONG size){*size=static_cast<Open*>(file)->asset->bytes.size();return true;}
extern "C" bool WINAPI CascReadFile(HANDLE file,void* data,DWORD requested,PDWORD size){auto& f=*static_cast<Open*>(file);*size=std::min<size_t>(requested,f.asset->bytes.size()-f.offset);std::memcpy(data,f.asset->bytes.data()+f.offset,*size);f.offset+=*size;return true;}
static std::string read(const fs::path& p){std::ifstream f(p,std::ios::binary);return {std::istreambuf_iterator<char>(f),std::istreambuf_iterator<char>()};}
int main(int argc,char** argv){assert(argc==2);fs::path work=argv[1];fs::create_directories(work);int checks=0;
 for(int scenario=0;scenario<6;scenario++){
  assets={{"images.rel","index"},{"hd2/anim/main_000.anim","sprite"},{"sd/smk/starintr.webm","shared-English"},{"locales/dede/assets/sd/smk/starintr.webm","German-soundtrack",scenario!=2},{"locales/frfr/assets/sd/smk/starintr.webm","French-soundtrack"},{"sd/smk/terran1.webm","shared-no-localized-version"},{"hd2/smk/starintr.webm","shared-HD-picture"},{"sd/smk/ignored.exe","bad"},{"locales/dede/assets/sd/smk/not-installed.webm","missing",false}};
  for(const char* tileset:{"badlands","platform","install","ashworld","jungle","desert","ice","twilight"})assets.push_back({std::string("hd2/tileset/")+tileset+".dds.vr4","terrain"});
  if(scenario==3)std::reverse(assets.begin(),assets.end());
  if(scenario==5)assets.push_back({"locales/dede/assets/sd/smk/starintr.webm","duplicate-localized"});
  fs::path input=work/("input-"+std::to_string(scenario)),output=work/("output-"+std::to_string(scenario));fs::create_directory(input);
  std::ofstream(input/".build.info")<<(scenario==0?"enUS text":scenario==4?"frFR text":"deDE text");
  auto result=stardroid::remastered::import_installation(input.string(),output.string(),{});
  if(scenario==5){assert(!result.success&&result.error.find("conflicting classic")!=std::string::npos);checks++;continue;}
  assert(result.success);checks++;
  assert(read(output/"classic-webm/smk/starintr.webm")==((scenario==0||scenario==2)?"shared-English":scenario==4?"French-soundtrack":"German-soundtrack"));checks++;
  assert(read(output/"classic-webm/smk/terran1.webm")=="shared-no-localized-version");checks++;
  assert(read(output/"hd2/smk/starintr.webm")=="shared-HD-picture");checks++;
  assert(!fs::exists(output/"classic-webm/smk/ignored.exe")&&!fs::exists(output/"classic-webm/smk/not-installed.webm"));checks++;
  assert(!fs::exists(output/"locales"));checks++;
 }
 std::cout<<"{\"passed\":true,\"checks\":"<<checks<<",\"scope\":\"production CASC locale priority, enumeration order, missing optional fallback, duplicate rejection, retained HD picture\"}\n";
}
