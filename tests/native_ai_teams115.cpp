// Long native team skirmishes: real economy/scripts/production and no injected
// orders. The presentation's end-match stop is disabled for endurance sampling.
#define main integration89_main
#include "native_ums_integration89.cpp"
#undef main
#include <map>

struct Metrics115 {
 int frame=0,owner=0,army=0,idle=0,reserved=0,active=0,nearEnemy=0,bcs=0,bcAttacking=0;
 int attacks=0,trained=0,built=0,bases=0,enemy=0,dead=0;
 int idleOffensive=0,eligibleIdle=0,bcEligibleIdle=0;
};
static bool army115(unit_t* u){return !g_ui->unit_dying(u)&&g_ui->u_completed(u)
 &&!g_ui->ut_building(u)&&!g_ui->ut_worker(u)&&!g_ui->ut_turret(u)&&!g_ui->u_loaded(u)
 &&!g_ui->us_hidden(u)&&!g_ui->unit_is_fighter(u)
 &&(u->unit_type->ground_weapon||u->unit_type->air_weapon||g_ui->unit_is_carrier(u)||g_ui->unit_is_reaver(u));}
static bool attacking115(int owner,unit_t* u){
 if(g_campaign->ai_attacking(g_campaign->towns[owner],u))return true;
 for(const auto& town:g_campaign->extra_towns[owner])if(g_campaign->ai_attacking(town,u))return true;
 return false;
}
static Metrics115 metrics115(int owner){
 Metrics115 m;m.frame=g_ui->st.current_frame;m.owner=owner;
 std::array<int,228> idleByType{};
 auto& town=g_campaign->towns[owner];m.attacks=town.attacks;m.trained=town.trained;m.built=town.built;
 for(const auto& extra:g_campaign->extra_towns[owner]){m.attacks+=extra.attacks;m.trained+=extra.trained;m.built+=extra.built;}
 m.bases=g_campaign->ai_depots(owner).size();
 for(int p=0;p<8;p++){
  if(!g_ui->st.alliances[owner][p])for(auto* u:ptr(g_ui->st.player_units[p]))if(!g_ui->unit_dying(u)&&!g_ui->ut_turret(u))++m.enemy;
  if(p==owner)for(int t=0;t<228;t++)m.dead+=g_campaign->deaths[p][t];
 }
 for(auto* u:ptr(g_ui->st.player_units[owner]))if(army115(u)){
  ++m.army;bool reserved=attacking115(owner,u);bool idle=g_campaign->ai_idle(u);
  m.idle+=idle;m.reserved+=reserved;m.idleOffensive+=reserved&&idle;
  if(idle&&!reserved&&!g_campaign->ai_defence_reserved97(owner,u)&&!g_campaign->ai_bunker_troop(u)&&!g_campaign->ai_lifting(owner,u))++idleByType[int(u->unit_type->id)];
  bool active=!idle;m.active+=active;
  xy target=g_campaign->ai_target(owner,u->position);m.nearEnemy+=g_ui->xy_length(target-u->position)<640;
  if(g_ui->unit_is(u,UnitTypes::Terran_Battlecruiser)){++m.bcs;m.bcAttacking+=reserved||active;}
 }
 for(int t=0;t<228;t++)m.eligibleIdle+=std::max(0,idleByType[t]-town.defence[t]);
 m.bcEligibleIdle=std::max(0,idleByType[int(UnitTypes::Terran_Battlecruiser)]-town.defence[int(UnitTypes::Terran_Battlecruiser)]);
 return m;
}
static void emit115(const Metrics115& m){
 std::cout<<"SAMPLE {\"frame\":"<<m.frame<<",\"owner\":"<<m.owner<<",\"army\":"<<m.army
 <<",\"idle\":"<<m.idle<<",\"offensiveIdle\":"<<m.idleOffensive<<",\"reserved\":"<<m.reserved
 <<",\"active\":"<<m.active<<",\"nearEnemy\":"<<m.nearEnemy<<",\"bcs\":"<<m.bcs<<",\"bcAttacking\":"<<m.bcAttacking
 <<",\"eligibleIdle\":"<<m.eligibleIdle<<",\"bcEligibleIdle\":"<<m.bcEligibleIdle
 <<",\"attacks\":"<<m.attacks<<",\"trained\":"<<m.trained<<",\"built\":"<<m.built<<",\"bases\":"<<m.bases
 <<",\"enemies\":"<<m.enemy<<",\"dead\":"<<m.dead<<"}\n";
}
static void setup115(const std::string& map,int count,int difficulty,int local=0){
 close_game();open_archive(3,map);
 int races[8]={1,1,1,1,1,1,1,1},controllers[8]={1,2,2,2,2,2,0,0},teams[8]={1,1,1,2,2,2,7,8};
 for(int p=count;p<8;p++)controllers[p]=0;
 if(count==4){teams[0]=teams[1]=1;teams[2]=teams[3]=2;}
 configured_init(640,480,local,races,controllers,difficulty,true,false,false,teams,true);
 need89(g_campaign&&g_campaign->custom_melee_ai112(),"Team game lost enhanced native AI policy");
 // Keep the host's passive loss from stopping other teams' simulation. No unit
 // resources, health, map vision, AI queues, timers or orders are modified.
 g_ui->competitive=false;
 for(int p=0;p<count;p++)for(int q=0;q<count;q++)need89(bool(g_ui->st.alliances[p][q])==(teams[p]==teams[q]),"Team alliance differs");
}
static void run115(const std::string& map,int count,int difficulty,int frames){
 setup115(map,count,difficulty);
 int lateWaves=0,peakArmy=0,peakBC=0,armySamples=0,lateArmySamples=0,totalDeaths=0,activeSamples=0;
 std::array<int,8> at20{},longestIdle{},idleFrames{},bcIdle{},longestBCIdle{},spareIdle{},longestSpareIdle{},liveEnemyFrames{};
 std::vector<uint64_t> earlyHashes;earlyHashes.reserve(2400);
 for(int frame=1;frame<=frames;frame++){
  native_step();need89(g_ui->st.current_frame==frame,"Endurance simulation stopped advancing");
  if(frame<=2400)earlyHashes.push_back(sync89());
  if(frame%240==0){
   need89(g_campaign->ai_error.empty(),"Native AI interpreter failed");
   for(int p=1;p<count;p++){
    auto m=metrics115(p);emit115(m);peakArmy=std::max(peakArmy,m.army);peakBC=std::max(peakBC,m.bcs);
    if(frame==28800)at20[p]=m.attacks;
    if(m.army>=8&&m.enemy>0){++armySamples;activeSamples+=m.active>0;if(frame>28800)++lateArmySamples;}
    // Every offensive reserve being idle is a genuine missed-order stall;
    // untouched defensive reserves do not count against this metric.
    if(m.reserved>=4&&m.idleOffensive==m.reserved&&m.enemy>0)idleFrames[p]+=240;else idleFrames[p]=0;
    longestIdle[p]=std::max(longestIdle[p],idleFrames[p]);
    if(m.enemy>0)liveEnemyFrames[p]+=240;
    if(frame>=21600&&m.enemy>0&&m.bcEligibleIdle>0)bcIdle[p]+=240;else bcIdle[p]=0;
    if(frame>=21600&&m.enemy>0&&m.eligibleIdle>=4)spareIdle[p]+=240;else spareIdle[p]=0;
    longestBCIdle[p]=std::max(longestBCIdle[p],bcIdle[p]);longestSpareIdle[p]=std::max(longestSpareIdle[p],spareIdle[p]);
   }
  }
 }
 for(int p=1;p<count;p++){auto m=metrics115(p);lateWaves+=m.attacks-at20[p];totalDeaths+=m.dead;}
 need89(peakArmy>=8&&armySamples>0,"Team run never formed an actual army");
 need89(totalDeaths>0,"Team run never entered actual combat");
 need89(activeSamples>0,"Team run never issued active army orders");
 if(frames>28800&&lateArmySamples>0)need89(lateWaves>0,"No late wave while a living enemy and late army remain");
 for(int p=1;p<count;p++){
  std::cout<<"STALL {\"owner\":"<<p<<",\"allReservedIdleFrames\":"<<longestIdle[p]<<",\"eligibleBattlecruiserIdleFrames\":"<<longestBCIdle[p]<<",\"spareArmyIdleFrames\":"<<longestSpareIdle[p]<<",\"liveEnemyFrames\":"<<liveEnemyFrames[p]<<"}\n";
  need89(longestIdle[p]<2400,"Offensive reserves stayed completely idle for100seconds");
  need89(longestBCIdle[p]<3600,"Eligible Battlecruiser was never dispatched for150seconds");
  need89(longestSpareIdle[p]<3600,"Eligible spare army was never dispatched for150seconds");
 }
 // A late checkpoint must restore exact AI/simulation continuation, including
 // current old-wave reservations and combat targets.
 auto replay=native_replay::save();auto parsed=native_replay::parse(replay.data(),replay.size());
 need89(parsed.frames==frames,"Team replay frame count differs");
 auto saved=save_game();auto before=sync89();for(int n=0;n<240;n++)native_step();auto continuation=sync89();
 restore_game(saved);need89(sync89()==before,"Late team save restore differs");
 for(int n=0;n<240;n++)native_step();need89(sync89()==continuation,"Late team save continuation diverged");
 native_replay::open(replay.data(),replay.size());g_ui->competitive=false;
 for(int frame=0;frame<2400;frame++){native_step();need89(sync89()==earlyHashes[frame],"Team replay initial2400frames diverged");}
 std::cout<<"RESULT {\"passed\":true,\"checks\":"<<checks89<<",\"players\":"<<count<<",\"difficulty\":"<<difficulty
 <<",\"frames\":"<<frames<<",\"minutesAt24fps\":"<<frames/1440<<",\"peakArmy\":"<<peakArmy<<",\"peakBattlecruisers\":"<<peakBC
 <<",\"lateWaves\":"<<lateWaves<<",\"lateArmySamples\":"<<lateArmySamples<<",\"combatDeaths\":"<<totalDeaths
 <<",\"saveContinuationFrames\":240,\"replayParityFrames\":2400,\"engineVersion\":"<<native_replay::ENGINE<<"}\n";
}
int main(int argc,char** argv){try{
 std::cout.setf(std::ios::unitbuf);need89(argc==6,"CORE_DIR MAP PLAYERS DIFFICULTY FRAMES");core89(argv[1]);
 run115(argv[2],std::stoi(argv[3]),std::stoi(argv[4]),std::stoi(argv[5]));close_game();return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<"\n";if(g_campaign)std::cerr<<"AI "<<g_campaign->ai_trace<<"\n";return 1;}}
