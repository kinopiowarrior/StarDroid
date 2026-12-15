#include "../native/runtime.cpp"
#include "save_contexts116.h"
static std::vector<uint64_t> trace116(const std::filesystem::path& path,unsigned first,unsigned count){
 std::ifstream input(path);require116(bool(input),"Missing genuine115 frame trace");
 std::vector<uint64_t> values;unsigned frame;uint64_t value;
 while(input>>frame>>value){require116(frame==first+values.size(),"Invalid genuine115 frame sequence");values.push_back(value);}
 require116(values.size()==count,"Incorrect genuine115 frame count");return values;
}
int main(int argc,char** argv){try{
 require116(argc==7,"Usage: compatibility116 CORE MELEE UMS EXPORT_DIR EXPECTED_ENGINE accept|reject");
 const unsigned expected=unsigned(std::stoul(argv[5]));const std::string policy=argv[6];
 require116(native_replay::ENGINE==expected,"Unexpected candidate replay engine");
 require116(policy=="accept"||policy=="reject","Explicit replay policy required");
 const bool accept=policy=="accept";require116(accept==(expected==115),"Replay policy contradicts engine version");
 core116(argv[1]);std::filesystem::path dir=argv[4];std::ifstream manifest(dir/"manifest.tsv");require116(bool(manifest),"Missing genuine115 manifest");
 unsigned count=0,context,frame;uint64_t initial;
 while(manifest>>context>>frame>>initial){
  require116(context==count&&context<6,"Unexpected baseline context inventory");
  setup116(context,argv[2],argv[3]);std::string label=label116(context);
  auto saved=read116(dir/(label+".sav"));require116(saved.size()>16&&saved[8]==22,"Not a schema22 baseline snapshot");
  restore_game(saved);require116(g_ui->st.current_frame==int(frame)&&hash116()==initial,"Genuine115 saved world did not restore exactly");
  require116(g_ui->game_st.match_options113==options116(context),"Restored Match Options changed");
  require116(g_ui->game_st.team_game==(context==4),"Restored team mode changed");
  require116(g_campaign&&g_campaign->melee_ai==(context!=5),"Restored CPU/scenario policy changed");
  auto old_future=trace116(dir/(label+".future"),frame+1,240);
  std::vector<uint64_t> continuation;
  for(unsigned n=0;n<240;n++){native_step();continuation.push_back(hash116());if(accept)require116(continuation.back()==old_future[n],"Unchanged-engine saved continuation differs from real115");}
  require116(g_ui->st.current_frame==int(frame+240),"Loaded save stopped early");
  auto resumed=save_game();auto after=hash116();require116(resumed[8]==22,"Candidate save schema changed");
  restore_game(resumed);require116(hash116()==after,"116 re-save roundtrip changed world");
  restore_game(saved);for(unsigned n=0;n<240;n++){native_step();require116(hash116()==continuation[n],"116 continuation of genuine115 save is nondeterministic");}
  auto replay=read116(dir/(label+".rep"));
  if(accept){
   auto recorded=trace116(dir/(label+".trace"),0,frame+1);
   native_replay::open(replay.data(),replay.size());require116(native_replay::is_active()&&hash116()==recorded[0],"Accepted old replay changed initial world");
   for(unsigned n=1;n<=frame;n++){native_step();require116(g_ui->st.current_frame==int(n)&&hash116()==recorded[n],"Genuine115 replay diverged under116");}
   for(unsigned target:{frame/2,frame}){
    native_replay::seek(int(target));unsigned pumps=0;while(native_replay::seeking){native_replay::pump_seek();require116(++pumps<1000,"Old replay seek did not converge");}
    require116(g_ui->st.current_frame==int(target)&&hash116()==recorded[target],"Genuine115 replay seek diverged under116");
   }
  }else{
   auto before=hash116();int active_frame=g_ui->st.current_frame;bool rejected=false;
   try{native_replay::open(replay.data(),replay.size());}catch(const std::exception& e){rejected=std::string(e.what()).find("different version")!=std::string::npos;}
   require116(rejected,"Old115-engine replay was not clearly rejected");
   require116(!native_replay::is_active()&&g_ui->st.current_frame==active_frame&&hash116()==before,"Rejected replay replaced the running game");
  }
  std::cout<<"PASS "<<label<<" exact restore,240-frame continuation,re-save and genuine115 replay "<<policy<<'\n';++count;
 }
 require116(count==6,"Missing baseline contexts");close_game();
 std::cout<<"RESULT {\"passed\":true,\"build\":116,\"genuineSourceBuild\":115,\"schema\":22,\"contexts\":6,\"replayPolicy\":\""<<policy<<"\",\"engine\":"<<expected<<",\"checks\":"<<compat_checks116<<"}\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
