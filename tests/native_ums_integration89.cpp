// End-to-end UMS regressions using caller-owned game archives and original fixtures.
#include "../native/runtime.cpp"
#include <fstream>
#include <iostream>
#include <sstream>
#include <set>
#include <cstdlib>
using namespace bwgame;

static int checks89=0;
static void need89(bool okay,const char* why){++checks89;if(!okay)throw std::runtime_error(why);}
static std::string json89(const std::string& s){std::string r="\"";for(unsigned char c:s){if(c=='"'||c=='\\'){r+='\\';r+=c;}else if(c=='\n')r+="\\n";else if(c=='\r')r+="\\r";else if(c=='\t')r+="\\t";else if(c>=32)r+=c;}return r+'"';}
static int count89(UnitTypes type,int owner){int n=0;for(auto* u:ptr(g_ui->st.player_units[owner]))if(!g_ui->unit_dying(u)&&g_ui->unit_is(u,type))++n;return n;}
static int all89(){int n=0;for(int p=0;p<12;p++)for(auto* u:ptr(g_ui->st.player_units[p]))if(!g_ui->unit_dying(u)&&!g_ui->ut_turret(u))++n;return n;}
static unit_t* find89(UnitTypes type,int owner){for(auto* u:ptr(g_ui->st.player_units[owner]))if(!g_ui->unit_dying(u)&&g_ui->unit_is(u,type))return u;return nullptr;}
static std::vector<uint8_t> world_bytes89(){
 std::vector<uint8_t> b;native_save::Codec c(false,b,g_ui->st);c.world();
 c.fields(g_ui->current_action_state.selection,g_ui->current_action_state.control_groups);
 if(g_campaign){auto& a=*g_campaign;c.fields(a.units_paused,a.countdown_ms,a.timer_paused,a.deaths,a.scores,a.counted_deaths,a.switches,a.kills,a.towns,a.threads,a.spawned,a.ai_actions,a.ai_error,a.ai_trace,a.ai_clock,a.ai_random,a.defence_alerts,a.defence_lists96,a.defence_scripted97,a.defence_regions97,a.panic_blocks97,a.resource_guards97,a.timer_visible,a.scenario_boards,a.scenario_objectives,a.scenario_speech_muted,a.scenario_paused_frames,a.use_map_settings,a.network_scenario);}
 return b;
}
static uint64_t world89(){return native_save::hash(world_bytes89());}
static void compare_world89(const std::vector<uint8_t>& expected,const char* why){auto actual=world_bytes89();if(actual!=expected){size_t first=0;while(first<std::min(actual.size(),expected.size())&&actual[first]==expected[first])++first;std::cerr<<"World mismatch frame="<<g_ui->st.current_frame<<" offset="<<first<<" expectedBytes="<<expected.size()<<" actualBytes="<<actual.size()<<"\n";}need89(actual==expected,why);}
static uint64_t sync89(){bool old=net_active;net_active=true;auto h=net_hash();net_active=old;return h;}
static void render89(){auto before=world89();openbw_render(g_ui->st.current_frame*42.0);need89(before==world89(),"UMS rendering changed simulation");need89(openbw_framebuffer()!=nullptr,"UMS renderer has no framebuffer");}
static void capture89(){if(const char* path=std::getenv("UMS89_CAPTURE")){render89();int width=openbw_framebuffer_width(),height=openbw_framebuffer_height();auto* rgba=openbw_framebuffer();std::ofstream out(path,std::ios::binary);need89(out.good(),"Cannot open requested UMS framebuffer capture");out<<"P6\n"<<width<<" "<<height<<"\n255\n";for(int i=0;i<width*height;i++)out.write(reinterpret_cast<const char*>(rgba+4*i),3);need89(out.good(),"Cannot write UMS framebuffer capture");std::cout<<"CAPTURE frame="<<g_ui->st.current_frame<<" path="<<path<<"\n";}}
static void save_roundtrip89(){auto before=world89();auto bytes=save_game();restore_game(bytes);need89(world89()==before,"UMS save/restore changed the running scenario");}
static void core89(const std::string& path){open_archive(0,path+"/StarDat.mpq");open_archive(1,path+"/BrooDat.mpq");open_archive(2,path+"/patch_rt.mpq");}
static void map89(const std::string& path,int local=0,bool network=false,bool second=false){
 close_game();open_archive(3,path);
 // Deliberately contradictory race/team/AI choices: UMS owns those rules.
 int races[]={2,0,1,1,1,1,2,1};int controllers[]={1,second?1:0,0,0,0,0,2,0};int teams[]={1,2,3,4,5,6,7,8};
 configured_init(640,480,local,races,controllers,0,true,false,network,teams,false,false,true);
 need89(g_campaign!=nullptr,"UMS lacks scenario/AI runtime");
 need89(!g_campaign->melee_ai,"UMS launched melee AI instead of map scripts");
 need89(g_ui->rep.game_type==10,"UMS recording is labelled as melee");
}
static void settings89(const std::string& map){
 map89(map);
 need89(g_ui->st.players[0].race==race_t::terran&&g_ui->st.players[6].race==race_t::zerg,"UMS overwrote fixed CHK races");
 need89(g_ui->st.players[0].force==1&&g_ui->st.players[6].force==2,"UMS lost map forces");
 need89(g_ui->st.players[7].controller==player_t::controller_rescue_passive,"UMS changed rescue ownership");
 need89(count89(UnitTypes::Terran_Marine,0)==1&&count89(UnitTypes::Protoss_Probe,0)==1,"UMS lost placed human units");
 need89(count89(UnitTypes::Protoss_Zealot,1)==0,"Closed UMS human kept placed units");
 need89(count89(UnitTypes::Protoss_Zealot,7)==1,"UMS removed rescue units");
 need89(count89(UnitTypes::Terran_SCV,0)==0&&count89(UnitTypes::Terran_Command_Center,0)==0,"UMS injected melee starting units");
 need89(g_ui->st.current_minerals[0]==0&&g_ui->st.current_gas[0]==0,"UMS injected melee starting resources");
 auto* marine=find89(UnitTypes::Terran_Marine,0);need89(marine&&marine->hp.integer_part()==200,"Placed custom Marine HP was not loaded");
 auto* type=g_ui->get_unit_type(UnitTypes::Terran_Marine);
 need89(type->hitpoints.integer_part()==250&&type->armor==3&&type->mineral_cost==17&&type->gas_cost==9,"UMS custom unit statistics were discarded");
 need89(!g_ui->game_st.unit_type_allowed[0][UnitTypes::Terran_Marine],"UMS ignored PUNI restrictions");
 need89(g_ui->st.upgrade_levels[0][UpgradeTypes::Terran_Infantry_Weapons]==2,"UMS ignored starting upgrades");
 need89(g_ui->st.tech_researched[0][TechTypes::Stim_Packs]&&!g_ui->game_st.tech_available[0][TechTypes::Stim_Packs],"UMS ignored separate available/researched technology flags");
 for(int f=0;f<240;f++)native_step();
 need89(!g_ui->outcome&&g_ui->st.current_frame==240,"UMS applied melee elimination to a scenario");
 need89(g_ui->st.current_minerals[0]==1234&&g_ui->st.current_gas[0]==321,"UMS resource triggers did not execute");
 need89(g_campaign->objectives==7,"UMS mission objectives were not retained");
 need89(g_campaign->deaths[0][227]==10,"Force-owned Current Player trigger did not execute");
 need89(g_campaign->deaths[0][226]>1&&g_campaign->deaths[0][225]>0,"Preserved UMS Wait trigger failed to resume/repeat");
 auto* spawned=find89(UnitTypes::Terran_Wraith,0);need89(spawned&&spawned->hp.integer_part()==60,"Delayed Create With Properties ignored UPRP hit points");
 need89(g_campaign->threads.empty(),"UMS auto-started an unrequested skirmish AI script");
 render89();auto saved=save_game();for(int i=0;i<360;i++)native_step();auto expected=world89();restore_game(saved);for(int i=0;i<360;i++)native_step();need89(world89()==expected,"UMS Wait continuation changed across save/restore");
 std::cout<<"PASS UMS map settings: no start locations; placed units, closed humans, rescue owner, fixed races/forces, custom stats, restrictions, resources, waits and exact save continuation\n";
}
static void defense89(const std::string& map){
 map89(map);need89(count89(UnitTypes::Protoss_Photon_Cannon,0)==4,"Defense towers were not placed");
 std::vector<uint64_t> hashes;std::vector<uint8_t> saved;int peak=0;
 for(int i=0;i<3000&&!g_ui->outcome;i++){
  native_step();hashes.push_back(sync89());peak=std::max(peak,count89(UnitTypes::Zerg_Zergling,6));
  if(g_ui->st.current_frame==300)saved=save_game();if(i%240==0)render89();
 }
 if(g_campaign->deaths[6][int(UnitTypes::Zerg_Zergling)]<40)std::cerr<<"Defense progress: frame="<<g_ui->st.current_frame<<" outcome="<<g_ui->outcome<<" kills="<<g_campaign->deaths[6][int(UnitTypes::Zerg_Zergling)]<<" live="<<count89(UnitTypes::Zerg_Zergling,6)<<" towers="<<count89(UnitTypes::Protoss_Photon_Cannon,0)<<" peak="<<peak<<"\n";
 need89(peak>=8,"Defense fixture never spawned a wave");
 need89(g_campaign->deaths[6][int(UnitTypes::Zerg_Zergling)]>=40,"Defense towers did not kill all five scripted waves");
 need89(g_ui->outcome==1,"Countdown and kill objective did not produce UMS victory");
 int frames=g_ui->st.current_frame;need89(frames>=90*16&&frames<90*16+240,"UMS countdown did not use classic sixteen-frame game seconds");
 auto expected=world89();auto replay=native_replay::save();need89(!replay.empty(),"UMS game did not export a replay");
 auto parsed=native_replay::parse(replay.data(),replay.size());need89(parsed.frames==frames,"UMS replay duration changed");
 native_replay::open(replay.data(),replay.size());need89(g_campaign!=nullptr,"UMS replay omitted the scenario runtime");
 for(int i=0;i<frames;i++){native_step();need89(sync89()==hashes[i],"UMS replay diverged from recorded trigger/combat state");}
 need89(world89()==expected,"UMS replay final full world differs");
 map89(map);restore_game(saved);while(!g_ui->outcome&&g_ui->st.current_frame<3000)native_step();need89(world89()==expected,"Defense save continuation did not reach the same victory world");
 std::cout<<"PASS UMS defense: five waves, forty actual combat deaths, countdown victory, "<<frames<<" frames of exact replay parity and save continuation; peakEnemies="<<peak<<"\n";
 map89(map);auto* probe=find89(UnitTypes::Protoss_Probe,0);need89(probe!=nullptr,"Missing defeat-route Probe");
 uint32_t id=g_ui->get_unit_id(probe).raw_value;g_ui->cmds.select(&id,1);g_ui->cmds.order(Orders::Move,xy(1728,1408),0,false);
 for(int i=0;i<1000&&!g_ui->outcome;i++)native_step();need89(g_ui->outcome==2,"Ordinary move into loss beacon did not trigger defeat");
 std::cout<<"PASS UMS defeat reached with an ordinary player move command\n";
}
static std::vector<uint64_t> network89(const std::string& map,int local){
 map89(map,local,true,true);need89(g_ui->st.alliances[0][1]&&g_ui->st.alliances[1][0],"UMS map force alliance lost");
 need89((g_ui->st.shared_vision[0]&2)&&(g_ui->st.shared_vision[1]&1),"UMS shared force vision lost");
 std::vector<uint64_t> hashes;
 for(int frame=0;frame<2400;frame+=4){std::array<std::vector<uint8_t>,8> batch;
  if(frame==0)for(int p=0;p<2;p++){
   auto* u=find89(p?UnitTypes::Protoss_Zealot:UnitTypes::Terran_Marine,p);need89(u!=nullptr,"Missing co-op placed unit");
   a_vector<uint8_t> out;bw_cmd cmd(out);uint32_t id=g_ui->get_unit_id(u).raw_value;cmd.select(&id,1);cmd.order(Orders::Move,u->position+xy(64,64),0,false);batch[p].assign(out.begin(),out.end());
  }
  net_apply_all(batch);for(int i=0;i<4;i++){net_step();hashes.push_back(sync89());}
  if(frame==400){auto before=world89();auto save=net_save();net_restore(save);need89(before==world89(),"UMS network checkpoint changed simulation");}
 }
 need89(g_campaign->deaths[0][225]>0&&g_campaign->deaths[1][225]>0,"Per-owner UMS trigger waits did not run for both humans");
 return hashes;
}
static void cooperative89(const std::string& map){auto first=network89(map,0);auto second=network89(map,1);need89(first==second,"UMS lockstep hashes differ by local player viewpoint");std::cout<<"PASS two-player UMS: force alliances/vision, both command streams, network save/restore and 2400-frame viewpoint-independent lockstep\n";}
static void reuse89(const std::string& map){
 for(auto type:{UnitTypes::Terran_Marine,UnitTypes::Terran_Wraith}){
  map89(map);for(int i=0;i<240;i++)native_step();
  auto* original=g_ui->create_initial_unit(g_ui->get_unit_type(UnitTypes::Terran_Wraith),xy(448,1600),6);
  need89(original&&(original->repulse_flags&0xf0),"Flying unit did not initialize flight-repulsion state");
  g_ui->kill_unit(original);bool recycled=false;
  for(int frame=0;frame<120&&!recycled;frame++){native_step();for(auto& u:g_ui->st.units_container.free_list)if(&u==original)recycled=true;}
  need89(recycled,"Dead Wraith did not recycle into the free unit pool");
  // The allocator appends reclaimed slots. Put this naturally recycled slot
  // next so the regression does not need to exhaust all1700 unit slots first.
  g_ui->st.units_container.free_list.remove(*original);g_ui->st.units_container.free_list.push_front(*original);
  need89(g_ui->st.units_container.top()==original,"Cannot schedule recycled slot for the next spawn");
  auto saved=save_game();
  auto spawn=[&]{auto* u=g_ui->create_initial_unit(g_ui->get_unit_type(type),xy(448,1600),6);need89(u!=nullptr,"Cannot reuse a free unit slot");if(type==UnitTypes::Terran_Marine)need89(u->repulse_flags==0&&u->repulse_direction==0_dir&&u->repulse_index==0,"Ground unit inherited stale flight-repulsion state");for(int i=0;i<120;i++)native_step();};
  spawn();auto expected=world_bytes89();restore_game(saved);spawn();compare_world89(expected,"Recycled unit creation or RNG diverged after save/restore");
 }
 std::cout<<"PASS recycled flight slots: ground/flying creation and RNG identical across save/restore\n";
}
static std::array<int,12> owner_bytes89(const a_vector<uint8_t>& chk,const char* name){std::array<int,12> out{};for(size_t at=0;at+8<=chk.size();){size_t n=native_replay::u32(chk.data()+at+4);if(n>chk.size()-at-8)break;if(n>=12&&!memcmp(chk.data()+at,name,4))for(int i=0;i<12;i++)out[i]=chk[at+8+i];at+=8+n;}return out;}
struct CorpusInput89 {
 bool eclectic=false;int commands=0;bool difficulty=false,faction=false;int peakMarines=0;
 void step(int frame,int local){
  if(!eclectic)return;
  peakMarines=std::max(peakMarines,count89(UnitTypes::Terran_Marine,local));
  if(frame%48)return;
  auto* chooser=find89(UnitTypes::Terran_Civilian,local);
  auto select=[&](unit_t* u){uint32_t id=g_ui->get_unit_id(u).raw_value;g_ui->cmds.select(&id,1);};
  if(chooser){
   auto pos=chooser->position;
   if(pos.x<480&&pos.y>1152&&pos.y<1536){select(chooser);g_ui->cmds.order(Orders::Move,xy(336,1216),0,false);++commands;}
   else if(pos.x<480&&pos.y>320&&pos.y<864){difficulty=true;select(chooser);g_ui->cmds.order(Orders::Move,xy(368,544),0,false);++commands;}
  }
  if(auto* barracks=find89(UnitTypes::Terran_Barracks,local)){
   difficulty=faction=true;
   if(barracks->build_queue.size()<2){select(barracks);g_ui->cmds.type(31,UnitTypes::Terran_Marine);++commands;}
  }
 }
};
static void corpus89(const std::string& map,int requested){
 close_game();open_archive(3,map);auto chk=read_asset(3,"staredit/scenario.chk");auto owners=owner_bytes89(chk,"OWNR"),side=owner_bytes89(chk,"SIDE");
 int local=-1,races[8]{},controllers[8]{};for(int i=0;i<8;i++){races[i]=side[i]<3?side[i]:1;if(owners[i]==6||owners[i]==2){if(local<0){local=i;controllers[i]=1;}}else if(owners[i]==5||owners[i]==1)controllers[i]=2;}
 need89(local>=0,"Corpus map has no playable human slot");
 // This competitive scenario legitimately wins immediately when its opposing
 // force has no human. Retain an idle opponent to exercise its actual runtime.
 bool idleOpponent=map.find("Temple Siege v1.4.scx")!=std::string::npos;
 if(idleOpponent){auto forces=owner_bytes89(chk,"FORC");bool added=false;for(int i=0;i<8;i++)if((owners[i]==6||owners[i]==2)&&forces[i]!=forces[local]){controllers[i]=1;added=true;break;}need89(added,"Temple Siege corpus setup lacks an opposing human force");}
 // Optional corpus setup for multiplayer-only scenarios. Keep real map human
 // slots occupied with idle peers rather than declaring an instant no-opponent
 // victory/draw. This is bounded simulation, not automated human gameplay.
 bool keepHumans=std::getenv("UMS90_KEEP_HUMANS")&&std::string(std::getenv("UMS90_KEEP_HUMANS"))=="1";
 int idleHumanPeers=0;
 if(keepHumans){for(int i=0;i<8;i++)if(owners[i]==6||owners[i]==2){controllers[i]=1;if(i!=local)++idleHumanPeers;}if(idleHumanPeers)idleOpponent=true;}
 configured_init(640,480,local,races,controllers,2,true,false,idleOpponent,nullptr,false,false,true);
 need89(g_campaign&&!g_campaign->melee_ai,"Corpus map was not launched as UMS");
 const int initial=all89();int peak=initial,advances=0;uint64_t initialHash=world89();std::vector<uint8_t> saved,savedWorld,expected;int saveFrame=-1,finishFrame=-1;bool roundtrip=false;
 CorpusInput89 inputs;inputs.eclectic=map.find("EclecticDefense_v1.scx")!=std::string::npos;
 CorpusInput89 savedInputs;
 auto advance=[&]{if(idleOpponent){if(g_ui->st.current_frame%4==0){std::array<std::vector<uint8_t>,8> batch;net_apply_all(batch);}net_step();}else native_step();};
 for(int i=0;i<requested&&!g_ui->outcome;i++){
  int before=g_ui->st.current_frame;inputs.step(before,local);advance();if(g_ui->st.current_frame>before)advances++;
  peak=std::max(peak,all89());if(i%240==0)render89();
  if(g_ui->st.current_frame==240&&!roundtrip){saved=idleOpponent?net_save():save_game();savedWorld=world_bytes89();savedInputs=inputs;saveFrame=240;roundtrip=true;}
  if(g_ui->st.current_frame==720&&finishFrame<0){expected=world_bytes89();finishFrame=720;}
 }
 int frames=g_ui->st.current_frame,outcome=g_ui->outcome,finalUnits=all89(),threads=g_campaign->threads.size(),triggerCount=g_ui->game_st.triggers.size();
 std::string aiError=g_campaign->ai_error;bool changed=world89()!=initialHash;
 capture89();
 need89(advances==requested||outcome,"Real UMS map stopped advancing without an outcome");
 if(saved.size()&&finishFrame==720){if(idleOpponent)net_restore(saved);else restore_game(saved);compare_world89(savedWorld,"Real UMS map snapshot differs immediately after restore");auto continuation=savedInputs;for(int guard=0;guard<720&&g_ui->st.current_frame<720&&!g_ui->outcome;guard++){continuation.step(g_ui->st.current_frame,local);advance();}compare_world89(expected,"Real UMS map save continuation diverged");}
 need89(aiError.empty(),"Real UMS map AI script reported an error");
 if(inputs.eclectic&&frames>=4800){need89(inputs.difficulty&&inputs.faction,"Eclectic Defense ordinary selection commands failed to enter gameplay");need89(inputs.peakMarines>0,"Eclectic Defense Marine production did not run");}
 std::cout<<"RESULT {\"map\":"<<json89(map)<<",\"frames\":"<<frames<<",\"requestedFrames\":"<<requested<<",\"localPlayer\":"<<local<<",\"idleOpposingHuman\":"<<(idleOpponent?"true":"false")<<",\"keepHumanSlots\":"<<(keepHumans?"true":"false")<<",\"idleHumanPeers\":"<<idleHumanPeers<<",\"initialUnits\":"<<initial<<",\"peakUnits\":"<<peak<<",\"finalUnits\":"<<finalUnits<<",\"triggers\":"<<triggerCount<<",\"aiThreads\":"<<threads<<",\"aiError\":"<<json89(aiError)<<",\"outcome\":"<<outcome<<",\"worldAdvanced\":"<<(changed?"true":"false")<<",\"saveContinuationVerified\":"<<(saved.size()&&finishFrame==720?"true":"false")<<",\"scriptedPlayerCommands\":"<<inputs.commands<<",\"difficultySelected\":"<<(inputs.difficulty?"true":"false")<<",\"factionSelected\":"<<(inputs.faction?"true":"false")<<",\"peakProducedMarines\":"<<inputs.peakMarines<<",\"fullPlaythrough\":false}\n";
}
int main(int argc,char** argv){try{
 std::cout.setf(std::ios::unitbuf);need89(argc>=4,"Usage: native-ums_integration89 CORE_DIR fixtures FIXTURE_DIR | corpus MAP [FRAMES]");core89(argv[1]);
 if(std::string(argv[2])=="fixtures"){std::string dir=argv[3];settings89(dir+"/ums89-settings.scx");defense89(dir+"/ums89-defense.scx");cooperative89(dir+"/ums89-settings.scx");reuse89(dir+"/ums89-settings.scx");}
 else if(std::string(argv[2])=="reuse")reuse89(argv[3]);
 else if(std::string(argv[2])=="defense")defense89(argv[3]);
 else if(std::string(argv[2])=="corpus")corpus89(argv[3],argc>4?std::stoi(argv[4]):6000);
 else throw std::runtime_error("Unknown test mode");close_game();std::cout<<"PASS "<<checks89<<" UMS integration checks\n";return 0;
 }catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<"\n";return 1;}}
