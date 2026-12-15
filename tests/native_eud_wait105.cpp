#define main ums_integration89_unused_main
#include "native_ums_integration89.cpp"
#undef main
static int checks105=0;
static void need105(bool v,const char* why){++checks105;need89(v,why);}
static void load105(const std::string& map,unsigned profile,bool network=false){
 close_game();open_archive(3,map);int races[8]={1,1,1,1,1,1,1,1},controllers[8]={1,network?1:0,0,0,0,0,0,0};
 configured_init(640,480,0,races,controllers,0,true,false,network,nullptr,false,false,true,nullptr,nullptr,0,profile,24);
 need105(g_campaign&&g_ui->game_st.eud_enabled95,"Wait fixture failed EUD admission");
}
static void tick105(){if(!net_active){native_step();return;}if(g_ui->st.current_frame%4==0){collect_eud_camera95();std::array<std::vector<uint8_t>,8>b;b[0].assign(g_ui->outgoing.begin(),g_ui->outgoing.end());g_ui->outgoing.clear();net_apply_all(b);}net_step();}
static void arithmetic105(const std::string& map){
 struct Witness{uint32_t step,before,after;bool waiting;};
 const Witness cases[]={{25,100,75,true},{25,25,0,false},{25,24,0,false},{0,100,100,true},{0,0,0,false},
  {0xffffffffu,0xfffffffeu,0,false},{0x80000000u,0xfffffffeu,0x7ffffffeu,true},{1,0xfffffffeu,0xfffffffdu,true},
  {25,0xffffffffu,0xffffffffu,true},{0xffffffffu,0xffffffffu,0xffffffffu,true}};
 for(unsigned profile:{0u,1u,2u}){
  load105(map,profile);g_campaign->eud95_initialize();
  for(const auto& w:cases){g_campaign->eud95_write(0x5124f0u,w.step);g_ui->st.trigger_timer=1000;g_ui->st.trigger_waiting={};g_ui->st.trigger_waiting[0]=true;memcpy(&g_ui->st.trigger_wait_timers[0],&w.before,4);g_ui->process_triggers();
   need105(uint32_t(g_ui->st.trigger_wait_timers[0])==w.after&&g_ui->st.trigger_waiting[0]==w.waiting,"Raw interval Wait witness differs");}
  g_campaign->eud95_write(0x5124f0u,42);for(unsigned i=0;i<6;++i)g_campaign->eud95_write(0x5124d8u+i*4,1);
  g_ui->st.trigger_timer=1000;g_ui->st.trigger_waiting[0]=true;g_ui->st.trigger_wait_timers[0]=100;g_ui->process_triggers();need105(g_ui->st.trigger_wait_timers[0]==58,"Nonselected interval changed canonical Fastest Wait");
  game_load_functions mutable_rules(g_ui->st);mutable_rules.game_st.eud_enabled95=false;g_ui->st.eud95.speed_intervals97[6]=25;
  g_ui->st.trigger_timer=1000;g_ui->st.trigger_waiting[0]=true;g_ui->st.trigger_wait_timers[0]=100;g_ui->process_triggers();need105(g_ui->st.trigger_wait_timers[0]==58,"Ordinary non-EUD Wait changed from42");
 }
 std::cout<<"PASS raw unsigned interval/zero/sentinel witnesses, all timing profiles, fixed canonical slot6 and ordinary42\n";
}
static void authored105(const std::string& map,unsigned profile,bool network){
 load105(map,profile,network);std::vector<uint64_t> hashes;std::vector<uint8_t> saved;std::vector<std::pair<int,int>> transitions;int before=0;
 auto* u=find89(UnitTypes::Terran_Marine,0);need105(u,"Missing authored moving unit");const auto from=u->position;uint32_t id=g_ui->get_unit_id(u).raw_value;g_ui->cmds.select(&id,1);g_ui->cmds.order(Orders::Move,from+xy(128,0),0,false);
 for(int f=0;f<600;++f){tick105();hashes.push_back(sync89());int value=g_campaign->deaths[0][170];if(value!=before){transitions.emplace_back(g_ui->st.current_frame,value);before=value;}if(g_ui->st.current_frame==4)saved=network?net_save():save_game();}
 const std::vector<std::pair<int,int>> expected{{2,1},{7,2},{11,3},{36,4}};
 if(transitions!=expected){for(auto v:transitions)std::cout<<"WAIT_PHASE "<<v.first<<' '<<v.second<<'\n';}
 need105(transitions==expected,"Authored Wait did not resume at the retail interval schedule");
 need105(g_ui->get_unit(unit_id(id))->position.x>from.x+64,"Authored interval changes prevented ordinary movement");
 const auto final=world_bytes89(),replay=native_replay::save();need105(!saved.empty()&&!replay.empty(),"Wait test lacks saved/replay state");
 if(network)net_restore(saved);else restore_game(saved);need105(g_ui->st.current_frame==4&&g_ui->st.trigger_waiting[0]&&g_ui->st.trigger_wait_timers[0]==50,"Pending Wait checkpoint lost exact interval progress");
 while(g_ui->st.current_frame<600)tick105();compare_world89(final,"Wait saved continuation diverged");
 for(int viewer:{-1,0,1}){native_replay::open(replay.data(),replay.size());native_replay::set_view(viewer);for(int f=0;f<600;++f){native_step();need105(sync89()==hashes[f],"Wait replay diverged by frame or viewpoint");}}
 std::cout<<"PASS authored Wait profile="<<profile<<" network="<<network<<" 596 saved frames and1800 exact replay frames\n";
}
static void pauses105(const std::string& speed,const std::string& paused){
 load105(paused,1);for(int i=0;i<4;++i)native_step();need105(g_campaign->units_paused&&g_ui->st.trigger_wait_timers[0]==50,"Scenario Pause Game stopped authored Wait decrement");auto saved=save_game();for(int i=0;i<3;++i)native_step();need105(!g_campaign->units_paused&&g_campaign->deaths[0][171]==1,"Scenario paused Wait did not resume/unpause atframe7");auto final=world_bytes89();restore_game(saved);for(int i=0;i<3;++i)native_step();compare_world89(final,"Scenario paused Wait save continuation changed");
 load105(speed,2,true);for(int i=0;i<4;++i)tick105();const int frame=g_ui->st.current_frame,timer=g_ui->st.trigger_wait_timers[0];
 auto turn=[](int op){std::array<std::vector<uint8_t>,8>b;if(op){a_vector<uint8_t> raw;bw_cmd cmd(raw);cmd.bare(op);b[0].assign(raw.begin(),raw.end());}net_apply_all(b);for(int i=0;i<4;++i)net_step();};
 turn(16);need105(g_ui->st.eud95.game_paused104&&g_ui->st.current_frame==frame&&g_ui->st.trigger_wait_timers[0]==timer,"Shared Pause advanced Wait or frame");saved=net_save();for(int i=0;i<5;++i)turn(0);need105(g_ui->st.current_frame==frame&&g_ui->st.trigger_wait_timers[0]==timer,"Paused transport consumed authored Wait");turn(17);final=world_bytes89();net_restore(saved);turn(17);compare_world89(final,"Shared paused Wait resume diverged after save");
 std::cout<<"PASS scenario Pause Game keeps Wait running; shared input Pause freezes frame/Wait; both saved resumes match\n";
}
int main(int argc,char**argv){try{std::cout<<std::unitbuf;need105(argc==3,"Usage native-eud-wait105 CORE FIXTURES");core89(argv[1]);std::string prefix=argv[2],speed=prefix+"/eud105-wait-speed.scx",paused=prefix+"/eud105-wait-pause.scx";arithmetic105(speed);for(unsigned profile:{1u,2u})for(bool network:{false,true})authored105(speed,profile,network);pauses105(speed,paused);close_game();std::cout<<"RESULT {\"testedBuild\":"<<native_replay::ENGINE<<",\"checks\":"<<checks105<<",\"exactReplayFrames\":7200,\"saveContinuationFrames\":2384,\"rawUnsignedWaitVerified\":true,\"retailExecution\":false}\nPASS "<<checks105<<" Wait interval checks\n";return 0;}catch(const std::exception&e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
