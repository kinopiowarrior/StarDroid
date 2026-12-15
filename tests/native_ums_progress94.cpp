// Command-driven progress in unchanged caller/community scenarios.
#ifndef STARDROID_PROGRESS_RUNTIME
#define STARDROID_PROGRESS_RUNTIME "../native/runtime.cpp"
#endif
#include STARDROID_PROGRESS_RUNTIME
#include <iostream>
#include <sstream>
#include <set>
#include <map>
#include <fstream>
#include <csignal>
#include <unistd.h>
#include <execinfo.h>
using namespace bwgame;
static int checks94=0;
static volatile sig_atomic_t watchFrame93=0;
static void stalled93(int){char b[96];int n=snprintf(b,sizeof(b),"STALL at frame=%d\n",int(watchFrame93));auto written=write(2,b,n);(void)written;void* stack[40];int count=backtrace(stack,40);backtrace_symbols_fd(stack,count,2);_exit(3);}
static void need93(bool ok,const char* why){++checks94;if(!ok)throw std::runtime_error(why);}
static std::string json93(const std::string& s){std::string r="\"";for(unsigned char c:s){if(c=='"'||c=='\\'){r+='\\';r+=c;}else if(c=='\n')r+="\\n";else if(c=='\r')r+="\\r";else if(c=='\t')r+="\\t";else if(c>=32)r+=c;}return r+'"';}
static std::string clean93(const a_string& s){std::string r;for(unsigned char c:s)if(c>=32)r+=c;return r;}
static std::array<int,12> slots93(const a_vector<uint8_t>& chk,const char* tag){std::array<int,12> r{};for(size_t p=0;p+8<=chk.size();){uint32_t n=native_replay::u32(chk.data()+p+4);if(n>chk.size()-p-8)break;if(n>=12&&!memcmp(chk.data()+p,tag,4))for(int i=0;i<12;i++)r[i]=chk[p+8+i];p+=8+n;}return r;}
static unit_t* first93(UnitTypes type,int owner){for(auto* u:ptr(g_ui->st.player_units[owner]))if(!g_ui->unit_dying(u)&&g_ui->unit_is(u,type))return u;return nullptr;}
static int count93(UnitTypes type,int owner){int n=0;for(auto* u:ptr(g_ui->st.player_units[owner]))if(!g_ui->unit_dying(u)&&g_ui->unit_is(u,type))++n;return n;}
static int population93(){int n=0;for(int p=0;p<12;p++)for(auto* u:ptr(g_ui->st.player_units[p]))if(!g_ui->unit_dying(u)&&!g_ui->ut_turret(u))n++;return n;}
static void select93(unit_t* u){auto id=g_ui->get_unit_id(u).raw_value;g_ui->cmds.select(&id,1);}
static void move93(unit_t* u,xy pos){select93(u);g_ui->cmds.order(Orders::Move,pos,0,false);}
static uint64_t sync93(){bool active=net_active;net_active=true;auto h=net_hash();net_active=active;return h;}
// Compare authoritative world/trigger state; presentation and replay-recorder cursors
// intentionally differ after restoring a save or reopening a recorded match.
static std::vector<uint8_t> world93(){std::vector<uint8_t> b;native_save::Codec c(false,b,g_ui->st);c.world();c.fields(g_ui->current_action_state.selection,g_ui->current_action_state.control_groups);if(g_campaign){auto& a=*g_campaign;c.fields(a.units_paused,a.countdown_ms,a.timer_paused,a.deaths,a.scores,a.counted_deaths,a.switches,a.kills,a.towns,a.extra_towns,a.wide_placement,a.threads,a.spawned,a.ai_actions,a.ai_error,a.ai_trace,a.ai_clock,a.ai_random,a.defence_alerts,a.use_map_settings,a.network_scenario,a.scenario_paused_frames,a.timer_visible,a.scenario_boards,a.scenario_objectives,a.scenario_speech_muted);}return b;}
static int load93(const std::string& path){close_game();open_archive(3,path);auto chk=read_asset(3,"staredit/scenario.chk");auto owners=slots93(chk,"OWNR"),sides=slots93(chk,"SIDE");int races[8]{},controllers[8]{},local=-1;for(int p=0;p<8;p++){races[p]=sides[p]<3?sides[p]:1;if(owners[p]==6||owners[p]==2){if(local<0){local=p;controllers[p]=1;}}else if(owners[p]==5||owners[p]==1)controllers[p]=2;}need93(local>=0,"Scenario has no human slot");configured_init(640,480,local,races,controllers,2,true,false,false,nullptr,false,false,true);need93(g_campaign&&g_campaign->use_map_settings&&!g_campaign->melee_ai,"Scenario did not use its authored rules");return local;}
struct Driver93 {
 std::string mode;int local=0,commands=0;bool difficulty=false,faction=false;int peakMarines=0,peakKills=0;std::set<std::string> notices;std::set<int> textIds;std::set<unsigned> enemies;int peakEnemy=0;int initial=0;int nextWaveCommands=0;int peakPopulation=0,peakPylons=0,peakCannons=0,peakLurkers=0,peakBurrowedLurkers=0,peakWaveCounter=0,harvestReturns=0;std::map<unsigned,int> lastCargo;unsigned largestCommandIndex=0;bool chooserSeen=false;std::set<unsigned> crossedEntrance;
 void input(){int f=g_ui->st.current_frame;if(f%48)return;
  // Coordinates below are the unchanged maps' authored choice/build/defense areas.
  if(mode=="eclectic"){
   peakMarines=std::max(peakMarines,count93(UnitTypes::Terran_Marine,local));
   if(auto* u=first93(UnitTypes::Terran_Civilian,local)){
    auto p=u->position;if(p.x<480&&p.y>1152&&p.y<1536){move93(u,xy(336,1216));commands++;}
    else if(p.x<480&&p.y>320&&p.y<864){difficulty=true;move93(u,xy(368,544));commands++;}
   }
   if(auto* b=first93(UnitTypes::Terran_Barracks,local)){difficulty=faction=true;if(b->build_queue.size()<2&&g_ui->st.current_minerals[local]>=g_ui->get_unit_type(UnitTypes::Terran_Marine)->mineral_cost){select93(b);g_ui->cmds.type(31,UnitTypes::Terran_Marine);commands++;}}
   if(f%240==0)for(auto* u:ptr(g_ui->st.player_units[local]))if(!g_ui->unit_dying(u)&&g_ui->unit_is(u,UnitTypes::Terran_Marine)){select93(u);g_ui->cmds.order(Orders::AttackMove,xy(1100,272),0,false);commands++;}
  }else if(mode=="maze"){
   if(f%240==0)if(auto* u=first93(UnitTypes::Protoss_Probe,local)){
    UnitTypes id=count93(UnitTypes::Protoss_Pylon,local)?UnitTypes::Protoss_Photon_Cannon:UnitTypes::Protoss_Pylon;auto* type=g_ui->get_unit_type(id);
    if(g_ui->st.current_minerals[local]>=type->mineral_cost&&g_ui->st.current_gas[local]>=type->gas_cost){
     bool placed=false;for(int r=0;r<14&&!placed;r++)for(int dy=-r;dy<=r&&!placed;dy++)for(int dx=-r;dx<=r&&!placed;dx++){
      if(abs(dx)!=r&&abs(dy)!=r)continue;xy tile(10+dx,13+dy),pos=tile*32+type->placement_size/2;if(tile.x<0||tile.y<0)continue;
      if(g_ui->can_place_building(u,local,type,pos,false,false)){select93(u);g_ui->cmds.build(Orders::PlaceProtossBuilding,id,tile.x,tile.y);commands++;placed=true;}
     }
    }
   }
  }else if(mode=="lurker"){
   // The chooser lies beyond the classic unit pool. Use its full native reference.
   for(auto* u:ptr(g_ui->st.player_units[local]))if(!g_ui->unit_dying(u)&&int(u->unit_type->id)==81&&u->position.x>=3100&&u->position.x<=3300&&u->position.y>=5400&&u->position.y<=5650){largestCommandIndex=std::max(largestCommandIndex,unsigned(g_ui->get_unit_id(u).index()));chooserSeen=true;move93(u,xy(3216,5456));commands++;break;}
   // Move onto the Civilian button; only the map itself increments/spawns waves.
   if(f>=960&&f%1440==0)if(auto* u=first93(UnitTypes::Terran_Civilian,local)){move93(u,xy(1820,1488));commands++;nextWaveCommands++;}
   if(f%240==0){
    for(auto* u:ptr(g_ui->st.player_units[local]))if(!g_ui->unit_dying(u)){
     if(g_ui->unit_is(u,UnitTypes::Zerg_Lurker)&&!g_ui->u_burrowed(u)){select93(u);if(abs(u->position.x-912)+abs(u->position.y-1296)>120)g_ui->cmds.order(Orders::Move,xy(912,1296),0,false);else g_ui->cmds.burrow(false);commands++;}
     else if(g_ui->unit_is(u,UnitTypes::Zerg_Hydralisk)){select93(u);if(g_ui->st.current_minerals[local]>=1&&g_ui->st.current_gas[local]>=2)g_ui->cmds.type(35,UnitTypes::Zerg_Lurker);else g_ui->cmds.order(Orders::AttackMove,xy(912,1296),0,false);commands++;}
    }
    if(auto* larva=first93(UnitTypes::Zerg_Larva,local))if(g_ui->st.current_minerals[local]>=2){select93(larva);g_ui->cmds.type(35,UnitTypes::Zerg_Hydralisk);commands++;}
    for(auto* worker:ptr(g_ui->st.player_units[local]))if(!g_ui->unit_dying(worker)&&g_ui->unit_is(worker,UnitTypes::Terran_SCV)&&int(worker->order_type->id)==3){
     unit_t* nearest=nullptr;int distance=1000000;for(int p=0;p<12;p++)for(auto* u:ptr(g_ui->st.player_units[p]))if(!g_ui->unit_dying(u)&&int(u->unit_type->id)>=176&&int(u->unit_type->id)<=178){int d=abs(u->position.x-worker->position.x)+abs(u->position.y-worker->position.y);if(d<distance){nearest=u;distance=d;}}
     if(nearest){select93(worker);g_ui->cmds.default_order(nearest->position,g_ui->get_unit_id(nearest).raw_value,false);commands++;}
    }
   }
  }
 }
 void observe(){if(mode=="lurker")for(auto* u:ptr(g_ui->st.player_units[6]))if(!g_ui->unit_dying(u)&&g_ui->unit_is(u,UnitTypes::Zerg_Defiler)&&u->position.x>=512&&u->position.x<1100&&u->position.y>=1024&&u->position.y<=1120)crossedEntrance.insert(g_ui->get_unit_id(u).raw_value);peakPopulation=std::max(peakPopulation,population93());peakPylons=std::max(peakPylons,count93(UnitTypes::Protoss_Pylon,local));peakCannons=std::max(peakCannons,count93(UnitTypes::Protoss_Photon_Cannon,local));peakLurkers=std::max(peakLurkers,count93(UnitTypes::Zerg_Lurker,local));if(mode=="lurker"){difficulty=g_campaign->deaths[7][218]>0||difficulty;peakWaveCounter=std::max(peakWaveCounter,int(g_campaign->deaths[local][27]));}int kills=0,en=0,burrowed=0;for(auto* u:ptr(g_ui->st.player_units[local]))if(!g_ui->unit_dying(u)){kills+=u->kill_count;if(g_ui->unit_is(u,UnitTypes::Zerg_Lurker)&&g_ui->u_burrowed(u))burrowed++;if(g_ui->unit_is(u,UnitTypes::Terran_SCV)){auto id=g_ui->get_unit_id(u).raw_value;int cargo=u->worker.resources_carried;if(lastCargo[id]>0&&cargo==0)harvestReturns++;lastCargo[id]=cargo;}}peakBurrowedLurkers=std::max(peakBurrowedLurkers,burrowed);peakKills=std::max(peakKills,kills);for(int p=0;p<12;p++)if(!g_ui->st.alliances[local][p])for(auto* u:ptr(g_ui->st.player_units[p]))if(!g_ui->unit_dying(u)&&!g_ui->ut_turret(u)){en++;enemies.insert(g_ui->get_unit_id(u).raw_value);}peakEnemy=std::max(peakEnemy,en);
  std::istringstream stream(g_campaign->events.c_str());std::string line;while(std::getline(stream,line)){std::istringstream row(line);int type=0,index=0;row>>type>>index;if(type!=9||index<=0||size_t(index)>g_ui->game_st.map_strings.size())continue;textIds.insert(index);auto text=clean93(g_ui->game_st.map_strings[index-1]);if(text.find("Level")!=std::string::npos||text.find("Round")!=std::string::npos||text.find("LEVEL")!=std::string::npos||text.find("WON")!=std::string::npos||text.find("Lives")!=std::string::npos||text.find("Difficulty")!=std::string::npos){if(notices.insert(text).second)std::cout<<"NOTICE frame="<<g_ui->st.current_frame<<" id="<<index<<" text="<<text<<"\n";}}g_campaign->events.clear();
 }
 void status(){std::cout<<"STATE frame="<<g_ui->st.current_frame<<" pop="<<population93()<<" minerals="<<g_ui->st.current_minerals[local]<<" gas="<<g_ui->st.current_gas[local]<<" commands="<<commands<<" wave="<<peakWaveCounter<<" marines="<<count93(UnitTypes::Terran_Marine,local)<<" kills="<<peakKills<<" enemy="<<peakEnemy<<" outcome="<<g_ui->outcome<<"\n";if(std::getenv("UMS93_VERBOSE_UNITS")&&(g_ui->st.current_frame==240||g_ui->st.current_frame==1920)){for(auto* u:ptr(g_ui->st.player_units[local]))if(!g_ui->unit_dying(u))std::cout<<"UNIT type="<<int(u->unit_type->id)<<" pos="<<u->position.x<<","<<u->position.y<<" order="<<int(u->order_type->id)<<" burrowed="<<g_ui->u_burrowed(u)<<" burrowAllowed="<<g_ui->unit_can_use_tech(u,g_ui->get_tech_type(TechTypes::Burrowing))<<"\n";}}
};
int main(int argc,char**argv){try{std::cout.setf(std::ios::unitbuf);signal(SIGALRM,stalled93);need93(argc>=5,"Usage: native-ums-progress93 CORE_DIR MAP eclectic|lurker|maze FRAMES [verify]");std::string core=argv[1],map=argv[2],mode=argv[3];int limit=std::stoi(argv[4]);bool verify=argc>5;
 open_archive(0,core+"/StarDat.mpq");open_archive(1,core+"/BrooDat.mpq");open_archive(2,core+"/patch_rt.mpq");int local=load93(map);if(mode=="lurker"){
 need93(g_ui->game_st.terrain_compat94_used,"Expected legacy-data ramp recipe");auto current=save_game();auto before=world93();auto old=current;for(int i=0;i<8;i++)old[8+i]=i?0:6;auto checksum=native_save::hash_bytes(old.data(),old.size()-8);for(int i=0;i<8;i++)old[old.size()-8+i]=uint8_t(checksum>>(i*8));bool rejected=false;try{restore_game(old);}catch(const std::exception& e){rejected=std::string(e.what()).find("terrain fix")!=std::string::npos;}need93(rejected,"Pre-fix save header accepted");need93(world93()==before,"Rejected old save changed running game");restore_game(current);need93(world93()==before,"Fresh terrain save changed world");local=load93(map);
 }Driver93 driver;driver.mode=mode;driver.local=local;driver.initial=population93();driver.peakPopulation=driver.initial;std::vector<uint64_t> hashes;hashes.push_back(sync93());std::vector<uint8_t> checkpoint,checkpointWorld,expectedWorld;Driver93 checkpointDriver;int checkpointFrame=-1,endFrame=-1;
 for(int n=0;n<limit&&!g_ui->outcome;n++){watchFrame93=g_ui->st.current_frame;alarm(15);driver.input();native_step();alarm(0);driver.observe();int frame=g_ui->st.current_frame;hashes.push_back(sync93());if(frame%960==0||frame==240)driver.status();if(frame%240==0)openbw_render(frame*1000.0/24);if(mode=="lurker"&&frame==2400)if(const char* path=std::getenv("TERRAIN94_CAPTURE")){g_ui->center_on(xy(640,1072));openbw_render(frame*1000.0/24);std::ofstream image(path,std::ios::binary);int width=openbw_framebuffer_width(),height=openbw_framebuffer_height();auto* rgba=openbw_framebuffer();image<<"P6\n"<<width<<" "<<height<<"\n255\n";for(int i=0;i<width*height;i++)image.write(reinterpret_cast<const char*>(rgba+4*i),3);}
 if(frame==2400){checkpoint=save_game();checkpointWorld=world93();checkpointDriver=driver;checkpointFrame=frame;}if(frame==3600){expectedWorld=world93();endFrame=frame;}}
 int finalFrame=g_ui->st.current_frame,outcome=g_ui->outcome;std::cout<<"END frame="<<finalFrame<<" outcome="<<outcome<<"\n";auto finalHash=sync93();auto replay=native_replay::save();auto aiError=std::string(g_campaign->ai_error.c_str());bool continued=false,replayed=false;
 if(verify&&checkpointFrame>=0&&endFrame>checkpointFrame){restore_game(checkpoint);need93(world93()==checkpointWorld,"Progression checkpoint changed world state");auto repeat=checkpointDriver;while(g_ui->st.current_frame<endFrame&&!g_ui->outcome){repeat.input();native_step();repeat.observe();}need93(world93()==expectedWorld,"Progression save continuation differs");continued=true;}
 if(verify){native_replay::open(replay.data(),replay.size());need93(sync93()==hashes[0],"Progression replay initial state differs");for(int frame=1;frame<=finalFrame;frame++){native_step();if(sync93()!=hashes[frame])throw std::runtime_error("Progression replay simulation differs at frame "+std::to_string(frame));++checks94;}need93(sync93()==finalHash,"Progression replay final state differs");replayed=true;}
 if(verify){
  need93(continued&&replayed,"Progression lacks save/replay continuation coverage");
  if(mode=="eclectic"){need93(driver.difficulty&&driver.faction&&driver.peakMarines>=40,"Eclectic choices/production failed");need93(driver.peakKills>=100&&driver.notices.size()>=5,"Eclectic waves/combat did not progress");need93(outcome==2,"Eclectic natural defeat was not reached");}
  if(mode=="maze"){need93(driver.commands>=5&&driver.peakCannons>=5&&driver.peakKills>=10,"Maze normal tower construction/combat failed");need93(outcome==2,"Maze natural defeat was not reached");}
  if(mode=="lurker"){need93(driver.initial>1700&&driver.peakPopulation>1700,"Lurker extended population was truncated");need93(driver.chooserSeen&&driver.largestCommandIndex>1700&&driver.difficulty,"Lurker extended chooser did not select Easy");need93(driver.peakLurkers>=3&&driver.peakBurrowedLurkers>=3&&driver.harvestReturns>0,"Lurker normal production/burrow/harvest failed");need93(driver.nextWaveCommands>=3&&driver.peakWaveCounter>=3,"Lurker original wave button did not progress");need93(!driver.crossedEntrance.empty()&&driver.peakKills>0,"Lurker enemies did not cross the repaired entrance and take combat deaths");}
 }
 std::cout<<"RESULT {\"map\":"<<json93(map)<<",\"mode\":"<<json93(mode)<<",\"frames\":"<<finalFrame<<",\"outcome\":"<<outcome<<",\"commands\":"<<driver.commands<<",\"difficultyChosen\":"<<driver.difficulty<<",\"factionChosen\":"<<driver.faction<<",\"peakMarines\":"<<driver.peakMarines<<",\"initialPopulation\":"<<driver.initial<<",\"peakPopulation\":"<<driver.peakPopulation<<",\"peakPylons\":"<<driver.peakPylons<<",\"peakCannons\":"<<driver.peakCannons<<",\"peakLurkers\":"<<driver.peakLurkers<<",\"peakBurrowedLurkers\":"<<driver.peakBurrowedLurkers<<",\"harvestReturns\":"<<driver.harvestReturns<<",\"peakWaveCounter\":"<<driver.peakWaveCounter<<",\"nextWaveCommands\":"<<driver.nextWaveCommands<<",\"chooserSeen\":"<<driver.chooserSeen<<",\"largestChooserIndex\":"<<driver.largestCommandIndex<<",\"peakCombatKills\":"<<driver.peakKills<<",\"peakEnemies\":"<<driver.peakEnemy<<",\"distinctEnemyIds\":"<<driver.enemies.size()<<",\"distinctProgressNotices\":"<<driver.notices.size()<<",\"saveContinuation\":"<<continued<<",\"replayParity\":"<<replayed<<",\"aiError\":"<<json93(aiError)<<",\"entranceCrossers\":"<<driver.crossedEntrance.size()<<",\"checks\":"<<checks94<<"}\n";
 need93(aiError.empty(),"Progression encountered an AI failure");close_game();return 0;
 }catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<"\n";return 1;}}
