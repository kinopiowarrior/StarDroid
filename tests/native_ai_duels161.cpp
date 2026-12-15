// Natural computer-versus-computer matches: no health/resources/orders injected.
#define main original_integration89_main
#include "native_ums_integration89.cpp"
#undef main
#ifndef AI161_BASELINE
#include "native_retained161.h"
#endif
#include <map>
#include <array>
#include <algorithm>

struct Sample161 {
 int workers=0,idleWorkers=0,buildings=0,army=0,idleArmy=0,attacks=0,trained=0,built=0,bases=0,deaths=0;
 int minerals=0,gas=0,income=0,gasIncome=0,homeMinerals=0,ownedMinerals=0,unclaimedMinerals=0,waitingBuilders=0;
};
static Sample161 sample161(int owner) {
 auto& a=*g_campaign; Sample161 m;
 m.minerals=a.st.current_minerals[owner];m.gas=a.st.current_gas[owner];
 m.income=a.st.total_minerals_gathered[owner];m.gasIncome=a.st.total_gas_gathered[owner];
 auto add=[&](const auto&t){m.attacks+=t.attacks;m.trained+=t.trained;m.built+=t.built;};
 add(a.towns[owner]);for(const auto&t:a.extra_towns[owner])add(t);
 auto bases=a.ai_depots(owner);m.bases=bases.size();xy home=a.game_st.start_locations[owner];
 for(int type=0;type<228;++type)m.deaths+=a.deaths[owner][type];
 for(auto* u:ptr(a.st.player_units[owner]))if(!a.unit_dying(u)&&!a.ut_turret(u)) {
  if(a.ut_worker(u)){++m.workers;m.idleWorkers+=a.ai_idle(u);m.waitingBuilders+=!u->build_queue.empty()&&!u->current_build_unit&&a.ut_building(u->build_queue.front());}
  else if(a.ut_building(u))++m.buildings;
  else if(a.u_completed(u)&&!a.unit_is_fighter(u)&&(u->unit_type->ground_weapon||u->unit_type->air_weapon||a.unit_is_carrier(u)||a.unit_is_reaver(u))){++m.army;m.idleArmy+=a.ai_idle(u);}
 }
 for(auto* field:ptr(a.st.player_units[11]))if(a.unit_is_mineral_field(field)&&!a.unit_dying(field)&&field->building.resource.resource_count>0) {
  int amount=field->building.resource.resource_count;
  if(a.xy_length(field->position-home)<640)m.homeMinerals+=amount;
  bool owned=false,claimed=false;
  for(auto* base:bases)if(a.xy_length(base->position-field->position)<640)owned=true;
  for(int p=0;p<2;p++)for(auto* base:ptr(a.st.player_units[p]))if(!a.unit_dying(base)&&a.ut_resource_depot(base)&&a.xy_length(base->position-field->position)<640)claimed=true;
  if(owned)m.ownedMinerals+=amount;if(!claimed)m.unclaimedMinerals+=amount;
 }
 return m;
}
static void emit161(const Sample161&m) {
 std::cout<<"{\"workers\":"<<m.workers<<",\"idleWorkers\":"<<m.idleWorkers<<",\"buildings\":"<<m.buildings<<",\"army\":"<<m.army<<",\"idleArmy\":"<<m.idleArmy
 <<",\"attacks\":"<<m.attacks<<",\"trained\":"<<m.trained<<",\"built\":"<<m.built<<",\"bases\":"<<m.bases<<",\"deaths\":"<<m.deaths
 <<",\"minerals\":"<<m.minerals<<",\"gas\":"<<m.gas<<",\"income\":"<<m.income<<",\"gasIncome\":"<<m.gasIncome
 <<",\"homeMinerals\":"<<m.homeMinerals<<",\"ownedMinerals\":"<<m.ownedMinerals<<",\"unclaimedMinerals\":"<<m.unclaimedMinerals<<",\"waitingBuilders\":"<<m.waitingBuilders<<"}";
}
static void setup161(const std::string&map,int first,int second,int expansion,int difficulty) {
 close_game();open_archive(3,map);int races[8]={first,second},controllers[8]={2,2};
 configured_init(640,480,0,races,controllers,difficulty,expansion,false,false,nullptr,false,false,false,nullptr,nullptr,0,0,24,0,0,true);
 need89(g_ui->observer159&&g_campaign&&g_campaign->melee_ai,"Duel was not a non-UMS observer skirmish");
 need89(g_campaign->melee_ai_level==difficulty,"Duel difficulty changed");
 for(int p=0;p<2;p++){need89(g_ui->st.current_minerals[p]==50&&g_ui->st.current_gas[p]==0,"Nonstandard starting resources");
  need89(!g_ui->st.alliances[p][1-p],"Bots are allied");}
}
static void dump161() {
 auto&a=*g_campaign;
 for(auto*u:ptr(a.st.player_units[11]))if(!a.unit_dying(u)&&!a.ut_resource(u))std::cout<<"NEUTRAL type="<<int(u->unit_type->id)<<" pos="<<u->position.x<<","<<u->position.y<<" hp="<<u->hp.integer_part()<<" building="<<a.ut_building(u)<<"\n";
 for(int p=0;p<2;p++) {
  for(auto&t:a.threads)if(t.owner==p&&!t.done){std::cout<<"THREAD owner="<<p<<" town="<<t.town_index<<" pc="<<t.pc<<" wake="<<t.wake<<" bytes=";for(int i=0;i<16&&size_t(t.pc+i)<a.scripts[t.file].size();i++)std::cout<<int(a.scripts[t.file][t.pc+i])<<",";std::cout<<"\n";}
  std::cout<<"TOWN owner="<<p<<" count="<<a.extra_towns[p].size()+1<<" phase="<<a.region_policy112s[p].attack_phase<<" wanted="<<a.request_policies112[p].wanted_unit<<"\n";
  for(size_t town=0;town<=a.extra_towns[p].size();town++){
   int workers=0;for(auto*u:ptr(a.st.player_units[p]))if(a.ut_worker(u)&&!a.unit_dying(u)&&a.ai_unit_town(p,u)==int(town))++workers;
   std::cout<<"GOALS owner="<<p<<" town="<<town<<" localWorkers="<<workers<<" builds=";
   for(auto&goal:a.ai_town(p,int(town)).builds)std::cout<<goal.type<<":"<<goal.amount<<",";std::cout<<"\n";
  }
  for(auto* u:ptr(a.st.player_units[p]))if(!a.unit_dying(u)&&a.ut_worker(u)) {
   auto* resource=u->worker.gather_target;
   std::cout<<"WORKER owner="<<p<<" id="<<a.get_unit_id(u).raw_value<<" town="<<a.ai_unit_town(p,u)<<" pos="<<u->position.x<<","<<u->position.y<<" order="<<int(u->order_type->id)<<" state="<<u->order_state<<" target="<<u->order_target.pos.x<<","<<u->order_target.pos.y<<" queued="<<(u->build_queue.empty()?-1:int(u->build_queue.front()->id))<<" current="<<(u->current_build_unit?int(u->current_build_unit->unit_type->id):-1)<<" moveState="<<u->movement_state<<" immovable="<<a.u_immovable(u)<<" moveTarget="<<u->move_target.pos.x<<","<<u->move_target.pos.y<<" cargo="<<u->worker.resources_carried<<" resource="<<(resource?int(resource->unit_type->id):-1)<<"\n";
  }
  for(auto*u:ptr(a.st.player_units[p]))if(!a.unit_dying(u)&&a.ut_building(u))std::cout<<"BUILDING owner="<<p<<" id="<<a.get_unit_id(u).raw_value<<" type="<<int(u->unit_type->id)<<" town="<<a.ai_unit_town(p,u)<<" complete="<<a.u_completed(u)<<" position="<<u->position.x<<","<<u->position.y<<" queue="<<(u->build_queue.empty()?-1:int(u->build_queue.front()->id))<<"\n";
 }
}
static void duel161(const std::string&map,int first,int second,int expansion,int difficulty,int limit,const std::string&savePath) {
 setup161(map,first,second,expansion,difficulty);auto&a=*g_campaign;
 std::array<int,2> lastIncome{},longestIncomeGap{},longestIdleMinerGap{},idleMinerGap{},maxBases{},depletionFrame{{-1,-1}},peakArmy{},peakWorkers{},lastDeaths{},longestCombatGap{};
 std::array<Sample161,2> prior{};
 std::vector<uint8_t> checkpoint;std::vector<uint64_t> continuation;
 std::array<uint64_t,4> milestones{};uint64_t openingCompatibilityHash=0;int checkpointFrame=-1,elapsed=0;
 for(int frame=1;frame<=limit&&!g_ui->outcome;frame++) {
  native_step();if(frame%24==0)g_ui->poll_events();elapsed=g_ui->st.current_frame;
  need89(elapsed==frame,"Natural duel stopped advancing without outcome");
  need89(a.ai_error.empty(),"Stock AI interpreter failed during natural combat");
  if(frame==2400){checkpoint=save_game();checkpointFrame=frame;}
  else if(frame>2400&&frame<=2640)continuation.push_back(sync89());
  if(frame==8000){milestones[0]=sync89();
#ifndef AI161_BASELINE
   bool noWatches=true;for(const auto&row:a.supply_watches161)noWatches=noWatches&&row.empty();
   if(noWatches){const bool policy=a.supply_recovery161;a.supply_recovery161=false;openingCompatibilityHash=sync89();a.supply_recovery161=policy;}
#else
   openingCompatibilityHash=milestones[0];
#endif
  }if(frame==24000)milestones[1]=sync89();if(frame==60000)milestones[2]=sync89();
  if(frame%240==0)for(int p=0;p<2;p++){
   auto m=sample161(p);maxBases[p]=std::max(maxBases[p],m.bases);peakArmy[p]=std::max(peakArmy[p],m.army);peakWorkers[p]=std::max(peakWorkers[p],m.workers);
   if(m.income!=prior[p].income)lastIncome[p]=frame;
   if(m.deaths!=prior[p].deaths)lastDeaths[p]=frame;
   if(m.workers&&m.bases&&(m.ownedMinerals||m.unclaimedMinerals))longestIncomeGap[p]=std::max(longestIncomeGap[p],frame-lastIncome[p]);
   if(m.workers>=3&&m.idleWorkers*2>=m.workers&&m.bases&&(m.ownedMinerals||m.unclaimedMinerals)&&m.income==prior[p].income)idleMinerGap[p]+=240;else idleMinerGap[p]=0;
   longestIdleMinerGap[p]=std::max(longestIdleMinerGap[p],idleMinerGap[p]);
   if(m.army>=6)longestCombatGap[p]=std::max(longestCombatGap[p],frame-lastDeaths[p]);
   if(m.homeMinerals==0&&depletionFrame[p]<0)depletionFrame[p]=frame;
   prior[p]=m;
   if(frame%2400==0){std::cout<<"SAMPLE {\"frame\":"<<frame<<",\"owner\":"<<p<<",\"state\":";emit161(m);std::cout<<"}\n";}
  }
 }
 auto endHash=sync89();int outcome=g_ui->outcome;std::array<Sample161,2> end{{sample161(0),sample161(1)}};
 if(!savePath.empty()){auto save=save_game();std::ofstream f(savePath,std::ios::binary);f.write(reinterpret_cast<const char*>(save.data()),save.size());need89(f.good(),"Cannot save duel diagnostic snapshot");}
 dump161();
 int checkedContinuation=0;
 if(!checkpoint.empty()&&!continuation.empty()) {
  setup161(map,first,second,expansion,difficulty);restore_game(checkpoint);
  for(size_t i=0;i<continuation.size();i++){native_step();if(g_ui->st.current_frame%24==0)g_ui->poll_events();need89(sync89()==continuation[i],"Natural combat checkpoint continuation diverged");++checkedContinuation;}
 }
 std::cout<<"RESULT {\"races\":["<<first<<","<<second<<"],\"expansion\":"<<expansion<<",\"difficulty\":"<<difficulty<<",\"requestedFrames\":"<<limit<<",\"frames\":"<<elapsed<<",\"outcome\":"<<outcome<<",\"completedNaturally\":"<<(outcome?"true":"false")<<",\"endHash\":\""<<endHash<<"\",\"checkpointFrame\":"<<checkpointFrame<<",\"continuationFrames\":"<<checkedContinuation<<",\"milestones\":[";
 for(int i=0;i<3;i++){if(i)std::cout<<",";std::cout<<"\""<<milestones[i]<<"\"";}std::cout<<"],\"openingCompatibilityHash\":\""<<openingCompatibilityHash<<"\",\"players\":[";
 for(int p=0;p<2;p++){if(p)std::cout<<",";std::cout<<"{\"owner\":"<<p<<",\"depletionFrame\":"<<depletionFrame[p]<<",\"maxBases\":"<<maxBases[p]<<",\"peakArmy\":"<<peakArmy[p]<<",\"peakWorkers\":"<<peakWorkers[p]<<",\"longestIncomeGap\":"<<longestIncomeGap[p]<<",\"longestIdleMinerGap\":"<<longestIdleMinerGap[p]<<",\"longestCombatGap\":"<<longestCombatGap[p]<<",\"end\":";emit161(end[p]);std::cout<<"}";}
 std::cout<<"],\"checks\":"<<checks89<<"}\n";
}
#ifndef AI161_BASELINE
#include "native_ai_supply161.h"
#endif
int main(int argc,char**argv){try{std::cout.setf(std::ios::unitbuf);need89(argc>=3,"CORE MAP RACE0 RACE1 EXPANSION DIFFICULTY FRAMES [SNAPSHOT]");core89(argv[1]);
#ifndef AI161_BASELINE
 if(std::string(argv[2])=="recovery"){need89(argc==5,"CORE recovery MAPS SNAPSHOTS");return supply_recovery_test161(argv[3],argv[4]);}
 if(std::string(argv[2])=="retained"){need89(argc==5,"CORE retained MAPS SAVES");return retained161(argv[1],argv[3],argv[4]);}
#endif
 need89(argc>=8,"Incomplete duel arguments");
 if(std::string(argv[2])=="inspect"){
  need89(argc>=9,"CORE inspect MAP RACE0 RACE1 EXPANSION DIFFICULTY SNAPSHOT [FRAMES]");setup161(argv[3],atoi(argv[4]),atoi(argv[5]),atoi(argv[6]),atoi(argv[7]));
  std::ifstream file(argv[8],std::ios::binary);std::vector<uint8_t>saved((std::istreambuf_iterator<char>(file)),std::istreambuf_iterator<char>());restore_game(saved);
  for(int n=0;n<(argc>9?atoi(argv[9]):0)&&!g_ui->outcome;n++){native_step();if(g_ui->st.current_frame%24==0)g_ui->poll_events();}
  for(int p=0;p<2;p++){std::cout<<"INSPECT owner="<<p<<" frame="<<g_ui->st.current_frame<<" ";emit161(sample161(p));std::cout<<"\n";}dump161();
  if(std::getenv("UMS89_CAPTURE")){openbw_resize(2048,2048);g_ui->screen_pos={0,0};observer_set_view159(-1);capture89();}
 }else duel161(argv[2],atoi(argv[3]),atoi(argv[4]),atoi(argv[5]),atoi(argv[6]),atoi(argv[7]),argc>8?argv[8]:"");close_game();return 0;}catch(const std::exception&e){std::cerr<<"FAIL "<<e.what()<<"\n";return 1;}}
