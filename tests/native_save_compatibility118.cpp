#include "../native/runtime.cpp"
#include "save_contexts118.h"
static std::vector<uint64_t> trace118(const std::filesystem::path& path,unsigned first,unsigned count){
 std::ifstream input(path);require118(bool(input),"Missing genuine117 frame trace");
 std::vector<uint64_t> values;unsigned frame;uint64_t value;
 while(input>>frame>>value){require118(frame==first+values.size(),"Invalid genuine117 frame sequence");values.push_back(value);}
 require118(values.size()==count,"Incorrect genuine117 frame count");return values;
}
int main(int argc,char** argv){try{
 require118(argc==7,"Usage: compatibility118 CORE MELEE UMS EXPORT_DIR EXPECTED_ENGINE accept|reject");
 const unsigned expected=unsigned(std::stoul(argv[5]));const std::string policy=argv[6];
 require118(native_replay::ENGINE==expected,"Unexpected candidate replay engine");
 require118(policy=="accept"||policy=="reject","Explicit replay policy required");
 const bool accept=policy=="accept";require118(accept==(expected==117),"Replay policy contradicts engine version");
 core118(argv[1]);std::filesystem::path dir=argv[4];std::ifstream manifest(dir/"manifest.tsv");require118(bool(manifest),"Missing genuine117 manifest");
 unsigned count=0,context,frame;uint64_t initial;
 while(manifest>>context>>frame>>initial){
  require118(context==count&&context<6,"Unexpected baseline context inventory");
  setup118(context,argv[2],argv[3]);std::string label=label118(context);
  auto saved=read118(dir/(label+".sav"));require118(saved.size()>16&&saved[8]==22,"Not a schema22 baseline snapshot");
  restore_game(saved);require118(g_ui->st.current_frame==int(frame)&&hash118()==initial,"Genuine117 saved world did not restore exactly");
  require118(g_ui->game_st.match_options113==options118(context),"Restored Match Options changed");
  require118(g_ui->game_st.team_game==(context==4),"Restored team mode changed");
  require118(g_campaign&&g_campaign->melee_ai==(context!=5),"Restored CPU/scenario policy changed");
  auto old_future=trace118(dir/(label+".future"),frame+1,240);
  std::vector<uint64_t> continuation;
  for(unsigned n=0;n<240;n++){native_step();continuation.push_back(hash118());if(accept)require118(continuation.back()==old_future[n],"Unchanged-engine saved continuation differs from real117");}
  require118(g_ui->st.current_frame==int(frame+240),"Loaded save stopped early");
  auto resumed=save_game();auto after=hash118();require118(resumed[8]==22,"Candidate save schema changed");
  restore_game(resumed);require118(hash118()==after,"118 re-save roundtrip changed world");
  restore_game(saved);for(unsigned n=0;n<240;n++){native_step();require118(hash118()==continuation[n],"118 continuation of genuine117 save is nondeterministic");}
  auto replay=read118(dir/(label+".rep"));
  if(accept){
   auto recorded=trace118(dir/(label+".trace"),0,frame+1);
   native_replay::open(replay.data(),replay.size());require118(native_replay::is_active()&&hash118()==recorded[0],"Accepted old replay changed initial world");
   for(unsigned n=1;n<=frame;n++){native_step();require118(g_ui->st.current_frame==int(n)&&hash118()==recorded[n],"Genuine117 replay diverged under118");}
   for(unsigned target:{frame/2,frame}){
    native_replay::seek(int(target));unsigned pumps=0;while(native_replay::seeking){native_replay::pump_seek();require118(++pumps<1000,"Old replay seek did not converge");}
    require118(g_ui->st.current_frame==int(target)&&hash118()==recorded[target],"Genuine117 replay seek diverged under118");
   }
  }else{
   auto before=hash118();int active_frame=g_ui->st.current_frame;bool rejected=false;
   try{native_replay::open(replay.data(),replay.size());}catch(const std::exception& e){rejected=std::string(e.what()).find("different version")!=std::string::npos;}
   require118(rejected,"Old117-engine replay was not clearly rejected");
   require118(!native_replay::is_active()&&g_ui->st.current_frame==active_frame&&hash118()==before,"Rejected replay replaced the running game");
  }
  std::cout<<"PASS "<<label<<" exact restore,240-frame continuation,re-save and genuine117 replay "<<policy<<'\n';++count;
 }
 require118(count==6,"Missing baseline contexts");close_game();
 std::cout<<"RESULT {\"passed\":true,\"build\":118,\"genuineSourceBuild\":117,\"schema\":22,\"contexts\":6,\"replayPolicy\":\""<<policy<<"\",\"engine\":"<<expected<<",\"checks\":"<<compat_checks118<<"}\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
