// Standalone driver built in the temporary, instrumented host tree.
#define main batch_main
#include "play.cpp"
#undef main
#include "compare253/checkpoint.h"
using namespace bwgame;
static uint64_t ai(campaign_ui&g){
 uint64_t h=14695981039346656037ull;
 auto mix=[&](uint64_t x){h=(h^x)*1099511628211ull;};
 mix(g.st.current_frame);mix(g.st.lcg_rand_state);mix(g.ai_clock);mix(g.outcome);mix(g.hard_campaign_ai217);
 for(int p=0;p<8;p++){
  mix(g.st.current_minerals[p]);mix(g.st.current_gas[p]);auto&a=g.region_policy112s[p];
  mix(a.staging_region);mix(a.target_region);mix(a.attack_phase);mix(a.started);
  for(auto n:g.towns[p].wave)mix(n);
  for(auto id:g.towns[p].attackers)mix(id.raw_value);
  for(auto&r:g.regions112[p]){mix(r.state);mix(r.flags);}
 }
 for(auto&t:g.threads){mix(t.id);mix(t.owner);mix(t.pc);mix(t.wake);mix(t.done);}
 return h;
}
static void live(campaign_ui&g,int n){
 // Optional scalar seed control after map initialization. World initialization stays untouched.
 if(const char* seed=std::getenv("SD_TRACE_SEED"))g.st.lcg_rand_state=uint32_t(std::stoul(seed));
 std::ofstream counts;
 if(const auto* file=getenv("SD_COUNTS")) counts.open(file);
 std::ofstream types;
 if(const char* path=std::getenv("SD_TRACE_TYPES"))types.open(path);
 for(int j=0;j<=n;++j){
  if(j)native_step();
  if(!g.ai_error.empty())throw std::runtime_error(g.ai_error.c_str());
  auto& st=g.st;
  std::cout<<st.current_frame<<" "<<g.ai_clock/16<<" "<<st.lcg_rand_state;
  if(counts.is_open()){
   counts<<st.current_frame<<" "<<st.lcg_rand_state;
   for (int i=0;i<64;++i) counts<<" "<<st.random_counts[i];
   counts<<"\n";
  }
  if(types.is_open())types<<st.current_frame;
  for(int a=0;a<8;a++){
   uint32_t count=0,h=0;
   for(int t=0;t<228;t++){
    auto num=st.unit_counts[a][UnitTypes(t)];
    if(types.is_open()&&num)types<<" "<<a<<","<<t<<","<<num;
    count+=num;h=(h^uint32_t(num))*16777619u;
   }
   auto& p=g.region_policy112s[a];
   std::cout<<" "<<count<<" "<<h<<" "<<st.current_minerals[a]<<" "<<st.current_gas[a]<<" "<<(p.attack_phase?p.staging_region+1:0);
  }
  if(types.is_open())types<<"\n";
  bool thread=false;
  for(auto it=g.threads.rbegin();it!=g.threads.rend();++it)if(!it->done){
    std::cout<<" "<<it->owner<<" "<<it->pc<<" "<<std::max(0,it->wake-g.ai_clock-1);thread=true;break;
  }
  if(!thread)std::cout<<" 99 0 0";
  std::cout<<"\n";
  if(g.outcome)break;
 }
 std::cerr<<"end "<<g.st.current_frame<<" "<<g.ai_clock<<" "<<g.outcome<<"\n";
}
static void recheck(campaign_ui&g,int code,int style,int hard,int steps,int n){
 int idx=0;
 auto step=[&](int i){
  if(i>=120&&i%180==120&&!g.campaign_control_lock&&!g.scenario_units_paused())orders(g,style,idx++);
  native_step();if(!g.ai_error.empty())throw std::runtime_error(g.ai_error.c_str());
 };
 for(int i=0;i<steps&&!g.outcome;i++)step(i);
 check(!g.outcome,"checkpoint past mission end");
 auto point=stable_save253();
 auto savedIndex=idx;auto savedHome=home_point;bool savedHave=have_home;
 auto first=sim_hash(),firstAI=ai(g); int phases=0,gathers=0;
 for(int a=0;a<8;a++){auto&x=g.region_policy112s[a];phases+=x.attack_phase!=0;gathers+=x.attack_phase==1;}
 std::vector<std::pair<uint64_t,uint64_t>> v;
 for(int k=0;k<n&&!g.outcome;k++){step(steps+k);v.push_back({ai(g),sim_hash()});}
 auto input=point;restore_game(input);
 auto round=stable_save253();
 int da=-1,ds=-1;
 if(ai(g)!=firstAI)da=0;
 if(sim_hash()!=first)ds=0;
 idx=savedIndex;home_point=savedHome;have_home=savedHave;
 for(int k=0;k<int(v.size());k++){
  if(g.outcome){if(da<0)da=k+1;if(ds<0)ds=k+1;break;}
  step(steps+k);
  if(da<0&&v[k].first!=ai(g))da=k+1;
  if(ds<0&&v[k].second!=sim_hash())ds=k+1;
 }
 std::cout<<code<<" "<<style<<" "<<hard<<" "<<steps<<" "<<v.size()<<" "<<phases<<" "<<gathers<<" "<<(point==round)<<" "<<da<<" "<<ds<<"\n";
}
int main(int argc,char**argv)try{
 check(argc==8,"recheck DATA ARCHIVE CODE STYLE HARD CHECKPOINT LENGTH");
 std::string data=argv[1];int code=atoi(argv[3]),style=atoi(argv[4]),hard=atoi(argv[5]),steps=atoi(argv[6]),n=atoi(argv[7]);
 recording=false;
 open_archive(0,data+"/StarDat.mpq");open_archive(1,data+"/BrooDat.mpq");open_archive(2,data+"/patch_rt.mpq");open_archive(3,argv[2]);
 openbw_init_campaign(640,480,code);openbw_set_external_cursor(1);auto&g=*g_campaign;g.set_volume(0);
 if(hard)command(52,1,0,0,0);
 check(g.campaign_attacks253()&&g.hard_campaign_ai217==bool(hard),"wrong mode");
 if(style<0)live(g,n);else recheck(g,code,style,hard,steps,n);
 close_game();return 0;
}catch(const std::exception&e){std::cerr<<"ERROR "<<e.what()<<"\n";return 1;}
