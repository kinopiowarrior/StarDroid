#include "../native/runtime.cpp"
#include "save_contexts117.h"
static std::vector<uint64_t> trace117(const std::filesystem::path& path,unsigned first,unsigned count){
 std::ifstream input(path);require117(bool(input),"Missing genuine116 frame trace");
 std::vector<uint64_t> values;unsigned frame;uint64_t value;
 while(input>>frame>>value){require117(frame==first+values.size(),"Invalid genuine116 frame sequence");values.push_back(value);}
 require117(values.size()==count,"Incorrect genuine116 frame count");return values;
}
int main(int argc,char** argv){try{
 require117(argc==7,"Usage: compatibility117 CORE MELEE UMS EXPORT_DIR EXPECTED_ENGINE accept|reject");
 const unsigned expected=unsigned(std::stoul(argv[5]));const std::string policy=argv[6];
 require117(native_replay::ENGINE==expected,"Unexpected candidate replay engine");
 require117(policy=="accept"||policy=="reject","Explicit replay policy required");
 const bool accept=policy=="accept";require117(accept==(expected==116),"Replay policy contradicts engine version");
 core117(argv[1]);std::filesystem::path dir=argv[4];std::ifstream manifest(dir/"manifest.tsv");require117(bool(manifest),"Missing genuine116 manifest");
 unsigned count=0,context,frame;uint64_t initial;
 while(manifest>>context>>frame>>initial){
  require117(context==count&&context<6,"Unexpected baseline context inventory");
  setup117(context,argv[2],argv[3]);std::string label=label117(context);
  auto saved=read117(dir/(label+".sav"));require117(saved.size()>16&&saved[8]==22,"Not a schema22 baseline snapshot");
  restore_game(saved);require117(g_ui->st.current_frame==int(frame)&&hash117()==initial,"Genuine116 saved world did not restore exactly");
  require117(g_ui->game_st.match_options113==options117(context),"Restored Match Options changed");
  require117(g_ui->game_st.team_game==(context==4),"Restored team mode changed");
  require117(g_campaign&&g_campaign->melee_ai==(context!=5),"Restored CPU/scenario policy changed");
  auto old_future=trace117(dir/(label+".future"),frame+1,240);
  std::vector<uint64_t> continuation;
  for(unsigned n=0;n<240;n++){native_step();continuation.push_back(hash117());if(accept)require117(continuation.back()==old_future[n],"Unchanged-engine saved continuation differs from real116");}
  require117(g_ui->st.current_frame==int(frame+240),"Loaded save stopped early");
  auto resumed=save_game();auto after=hash117();require117(resumed[8]==22,"Candidate save schema changed");
  restore_game(resumed);require117(hash117()==after,"117 re-save roundtrip changed world");
  restore_game(saved);for(unsigned n=0;n<240;n++){native_step();require117(hash117()==continuation[n],"117 continuation of genuine116 save is nondeterministic");}
  auto replay=read117(dir/(label+".rep"));
  if(accept){
   auto recorded=trace117(dir/(label+".trace"),0,frame+1);
   native_replay::open(replay.data(),replay.size());require117(native_replay::is_active()&&hash117()==recorded[0],"Accepted old replay changed initial world");
   for(unsigned n=1;n<=frame;n++){native_step();require117(g_ui->st.current_frame==int(n)&&hash117()==recorded[n],"Genuine116 replay diverged under117");}
   for(unsigned target:{frame/2,frame}){
    native_replay::seek(int(target));unsigned pumps=0;while(native_replay::seeking){native_replay::pump_seek();require117(++pumps<1000,"Old replay seek did not converge");}
    require117(g_ui->st.current_frame==int(target)&&hash117()==recorded[target],"Genuine116 replay seek diverged under117");
   }
  }else{
   auto before=hash117();int active_frame=g_ui->st.current_frame;bool rejected=false;
   try{native_replay::open(replay.data(),replay.size());}catch(const std::exception& e){rejected=std::string(e.what()).find("different version")!=std::string::npos;}
   require117(rejected,"Old116-engine replay was not clearly rejected");
   require117(!native_replay::is_active()&&g_ui->st.current_frame==active_frame&&hash117()==before,"Rejected replay replaced the running game");
  }
  std::cout<<"PASS "<<label<<" exact restore,240-frame continuation,re-save and genuine116 replay "<<policy<<'\n';++count;
 }
 require117(count==6,"Missing baseline contexts");close_game();
 std::cout<<"RESULT {\"passed\":true,\"build\":117,\"genuineSourceBuild\":116,\"schema\":22,\"contexts\":6,\"replayPolicy\":\""<<policy<<"\",\"engine\":"<<expected<<",\"checks\":"<<compat_checks117<<"}\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
