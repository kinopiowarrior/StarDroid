// Compiled exclusively against the immutable delivered test112 runtime.
#include STARDROID_BASELINE_RUNTIME
#include <fstream>
#include <iostream>
#include <filesystem>
int main(int argc,char** argv){try{
 if(argc!=7)throw std::runtime_error("Usage: export112 CORE ORDINARY EUD CENTER MELEE OUT");
 if(native_replay::ENGINE!=112)throw std::runtime_error("Requires genuine test112");
 std::string core=argv[1];open_archive(0,core+"/StarDat.mpq");open_archive(1,core+"/BrooDat.mpq");open_archive(2,core+"/patch_rt.mpq");
 std::filesystem::path out=argv[6];std::filesystem::create_directories(out);std::ofstream manifest(out/"manifest.tsv");
 auto sync=[](){bool old=net_active;net_active=true;auto h=net_hash();net_active=old;return h;};
 for(unsigned context=0;context<6;++context){
  bool melee=context>=4,center=context==3;unsigned profile=context==1?1:context==2?2:0,level=context==5?3:melee?2:0,frame=center?3:120;
  std::string map=argv[melee?5:center?4:profile?3:2],label=melee?(level==3?"melee_original":"melee_hard"):center?"center_ums":profile==0?"ordinary_ums":profile==1?"classic":"modern";
  close_game();open_archive(3,map);int races[]={2,0,1,1,1,1,2,1},controllers[]={1,0,0,0,0,0,2,0},teams[]={1,2,3,4,5,6,7,8};
  configured_init(640,480,0,races,controllers,level,true,false,false,teams,false,false,!melee,nullptr,nullptr,0,profile,24);
  std::vector<uint8_t> check;native_save::Codec codec(false,check,g_ui->st);if(codec.version!=21)throw std::runtime_error("Requires genuine schema21");
  for(unsigned i=0;i<frame;++i)native_step();if(g_ui->st.current_frame!=int(frame))throw std::runtime_error("Fixture failed to advance");
  auto saved=save_game();std::ofstream bytes(out/(label+".sav"),std::ios::binary);bytes.write(reinterpret_cast<const char*>(saved.data()),saved.size());if(!bytes)throw std::runtime_error("Save write failed");
  manifest<<label<<'\t'<<map<<'\t'<<label<<".sav\t"<<frame<<'\t'<<profile<<'\t'<<unsigned(melee)<<'\t'<<level<<'\t'<<sync();
  for(unsigned i=0;i<120;++i)native_step();manifest<<'\t'<<sync()<<'\n';
  std::cout<<"PASS genuine112 "<<label<<" schema21 bytes="<<saved.size()<<'\n';
 }
 if(!manifest)throw std::runtime_error("Manifest write failed");close_game();return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
