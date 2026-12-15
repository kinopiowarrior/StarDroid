// Compile WRITER against the unmodified delivered1.8.16 archive, reader against159.
#ifndef OBSERVER159_RUNTIME_INCLUDED
#include "../native/runtime.cpp"
#endif
#include <fstream>
#include <iostream>
#include <sstream>
static int migration_checks159=0;
static void migration_need159(bool value,const char* why){++migration_checks159;if(!value)throw std::runtime_error(why);}
static uint64_t migration_hash159(){bool old=net_active;net_active=true;auto value=net_hash();net_active=old;return value;}
static void migration_init159(const std::string& maps,bool ums){
 close_game();open_archive(3,maps+(ums?"/ums89-settings.scx":"/observer159-2.scx"));
 int races[8]={1,2,1,1,1,1,2,1},controllers[8]={1,2},teams[8]={1,2,3,4,5,6,7,8};
 if(ums){controllers[1]=0;controllers[6]=2;}
 configured_init(640,480,0,races,controllers,2,true,false,false,teams,false,false,ums);
}
static uint64_t save_schema159(const std::vector<uint8_t>& bytes){uint64_t n=0;for(int i=0;i<8;++i)n|=uint64_t(bytes.at(8+i))<<(8*i);return n;}
int main(int argc,char** argv){try{
 migration_need159(argc==4,"CORE MAPS OUTPUT required");std::string data=argv[1],maps=argv[2],out=argv[3];
 for(int i=0;i<3;++i)open_archive(i,data+std::array<const char*,3>{"/StarDat.mpq","/BrooDat.mpq","/patch_rt.mpq"}[i]);
 for(bool ums:{false,true}){
  const std::string name=ums?"ums158":"custom158";migration_init159(maps,ums);
  for(int i=0;i<240;++i)native_step();
#ifdef OBSERVER159_LEGACY_WRITER
  auto saved=save_game();migration_need159(save_schema159(saved)==23,"Legacy source is not schema23");
  std::ofstream file(out+"/"+name+".sav",std::ios::binary);file.write((const char*)saved.data(),saved.size());file.close();
  std::ofstream hashes(out+"/"+name+".hashes");hashes<<migration_hash159()<<'\n';
  for(int i=0;i<180;++i){native_step();hashes<<migration_hash159()<<'\n';}
#else
  std::ifstream file(out+"/"+name+".sav",std::ios::binary);migration_need159(bool(file),"Missing genuine158 snapshot");
  std::vector<uint8_t> saved((std::istreambuf_iterator<char>(file)),{});migration_need159(save_schema159(saved)==23,"Migration input is not schema23");
  std::ifstream input(out+"/"+name+".hashes");uint64_t before=0;input>>before;std::vector<uint64_t> hashes;uint64_t h;while(input>>h)hashes.push_back(h);migration_need159(hashes.size()==180,"Missing genuine158 continuation witness");
  migration_need159(migration_hash159()==before,"Normal startup changed from158 before restore");
  restore_game(saved);migration_need159(!g_ui->observer159&&g_ui->observer_view159==-1&&!g_ui->spectator,"Old save became observer");
  migration_need159(migration_hash159()==before,"Old save changed canonical state");
  auto upgraded=save_game();migration_need159(save_schema159(upgraded)==24,"Old save did not upgrade to24");
  for(auto* bytes:{&saved,&upgraded}){
   restore_game(*bytes);for(size_t i=0;i<hashes.size();++i){native_step();migration_need159(migration_hash159()==hashes[i],"Schema23/24 continuation differs from genuine158");}
  }
#endif
  std::cout<<"PASS "<<name<<'\n';
 }
 close_game();std::cout<<"RESULT {\"passed\":true,\"checks\":"<<migration_checks159<<",\"sourceSchema\":23,\"targetSchema\":24,\"genuine158Saves\":2,\"continuationFrames\":720}\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
