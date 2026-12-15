#include "../native/runtime.cpp"
#include "save_contexts115.h"
int main(int argc,char** argv){try{
 require115(argc==5,"Usage: compatibility115 CORE MELEE UMS EXPORT_DIR");
 require115(native_replay::ENGINE==115,"Requires actual115 replay policy");
 core115(argv[1]);std::filesystem::path dir=argv[4];std::ifstream manifest(dir/"manifest.tsv");require115(bool(manifest),"Missing baseline manifest");
 unsigned count=0,context,frame;uint64_t initial;
 while(manifest>>context>>frame>>initial){
  require115(context==count&&context<6,"Unexpected baseline context inventory");
  setup115(context,argv[2],argv[3]);std::string label=label115(context);
  auto saved=read115(dir/(label+".sav"));require115(saved.size()>16&&saved[8]==22,"Not a schema22 baseline snapshot");
  restore_game(saved);require115(g_ui->st.current_frame==int(frame)&&hash115()==initial,"Genuine114 saved world did not restore exactly");
  require115(g_ui->game_st.match_options113==options115(context),"Restored Match Options changed");
  require115(g_ui->game_st.team_game==(context==4),"Restored team mode changed");
  require115(g_campaign&&g_campaign->melee_ai==(context!=5),"Restored CPU/scenario policy changed");
  auto replay=read115(dir/(label+".rep"));auto before=hash115();bool rejected=false;
  try{native_replay::open(replay.data(),replay.size());}catch(const std::exception& e){rejected=std::string(e.what()).find("different version")!=std::string::npos;}
  require115(rejected,"Old113-engine replay was not clearly rejected");
  require115(!native_replay::is_active()&&g_ui->st.current_frame==int(frame)&&hash115()==before,"Rejected replay replaced the running game");
  std::vector<uint64_t> continuation;
  for(unsigned n=0;n<240;n++){native_step();continuation.push_back(hash115());}
  require115(g_ui->st.current_frame==int(frame+240),"Loaded save did not continue in115");
  auto resumed=save_game();auto after=hash115();require115(resumed[8]==22,"Candidate save schema unexpectedly changed");
  restore_game(resumed);require115(hash115()==after,"115 re-save roundtrip changed world");
  restore_game(saved);
  for(unsigned n=0;n<240;n++){native_step();require115(hash115()==continuation[n],"115 continuation of baseline save is nondeterministic");}
  std::cout<<"PASS "<<label<<" exact restore, 240-frame deterministic115 continuation and old replay rejection\n";
  ++count;
 }
 require115(count==6,"Missing baseline contexts");close_game();
 std::cout<<"RESULT {\"passed\":true,\"build\":115,\"genuineSourceBuild\":114,\"schema\":22,\"contexts\":6,\"oldReplaysRejected\":6,\"checks\":"<<compat_checks115<<"}\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
