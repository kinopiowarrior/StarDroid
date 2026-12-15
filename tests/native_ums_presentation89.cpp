// Exercise actual UMS presentation state, save continuation and local viewpoints.
#include "../native/runtime.cpp"
#include <iostream>
using namespace bwgame;
static int checks=0;
static void check(bool b,const char* message){++checks;if(!b)throw std::runtime_error(message);}
static trigger::action action(int type,int text=0,int unit=0,unsigned goal=0){trigger::action a{};a.type=type;a.string_index=text;a.extra_n=unit;a.group2_n=int(goal);a.location=1;return a;}
static void setup(const std::string& path,bool network){
 close_game();open_archive(3,path);int races[8]={1,1,1,1,1,1,0,1},controllers[8]={1,1,0,0,0,0,2,0};
 if(!network)controllers[1]=0;
 configured_init(640,480,0,races,controllers,2,true,false,network,nullptr,false,false,true);
}
static std::vector<uint8_t> old_save(){std::vector<uint8_t> b;native_save::Codec c(false,b,g_ui->st);c.version=4;
 native_save::header(c,*g_ui,g_campaign);native_save::HostState host;c.io(host);c.world();c.presentation(*g_ui,g_campaign);auto hash=native_save::hash(b);c.io(hash);return b;}
int main(int argc,char** argv){try{
 check(argc==3,"Usage: native-ums_presentation89 CORE_DIR SETTINGS_MAP");std::string core=argv[1];
 open_archive(0,core+"/StarDat.mpq");open_archive(1,core+"/BrooDat.mpq");open_archive(2,core+"/patch_rt.mpq");setup(argv[2],true);
 auto& c=*g_campaign;
 c.on_scenario_action(0,action(12,7));c.on_scenario_action(1,action(12,8));
 check(c.objectives==7&&c.scenario_objectives[1]==8,"Objectives leaked across participants");
 c.on_scenario_action(1,action(30));check(!c.campaign_speech_muted&&c.scenario_speech_muted[1],"Mute speech leaked across participants");
 c.on_scenario_action(0,action(19,9,2));
 g_ui->st.current_minerals[0]=2147483647;g_ui->st.current_gas[0]=2147483647;
 check(c.scenario_board_value(c.scenario_boards[0],0)==4294967294ull,"Leaderboard truncated combined resources");
 std::string board=text_query(15);std::cout<<"Leaderboard: "<<board<<"\n";check(board.find("19\t9\t0\n")==0&&board.find("4294967294")!=std::string::npos,"Leaderboard wire data incorrect");
 c.on_scenario_action(1,action(37,10,7,500));
 check(c.scenario_boards[0].type==37&&c.scenario_boards[0].goal==500&&c.scenario_leaderboard_text(0)==c.scenario_leaderboard_text(1),"Latest leaderboard did not reach all participants");
 auto toggle=action(32);toggle.num_n=5;c.on_scenario_action(0,toggle);
 check(c.scenario_leaderboard_text().find("\n6\t")==a_string::npos,"Hidden computer still appears on leaderboard");
 toggle.num_n=4;c.on_scenario_action(0,toggle);check(c.scenario_leaderboard_text().find("\n6\t")!=a_string::npos,"Computer leaderboard toggle failed");
 auto timer=action(14);timer.time_n=60;timer.num_n=7;c.on_scenario_action(0,timer);
 check(value_query(32,0)==1&&c.countdown_ms==60000,"Countdown visibility/value not exposed");
 auto transmission=action(7);transmission.time_n=1400;transmission.group2_n=600;transmission.num_n=8;
 check(c.on_scenario_action(0,transmission)==2000&&c.on_scenario_action(1,transmission)==2000,"Transmission wait depends on local viewpoint");
 transmission.location=0;check(c.on_scenario_action(0,transmission)==0,"Location-zero transmission started a wait");
 c.on_scenario_action(0,action(5));check(!c.units_paused,"Network Pause Game stopped simulation");
 c.on_scenario_action(0,action(6));
 auto saved=net_save();auto before=net_hash();c.scenario_boards={};c.scenario_objectives={};c.scenario_speech_muted={};c.timer_visible=false;
 check(net_hash()!=before,"Sync hash did not detect scenario presentation state mutation");
 net_restore(saved);check(net_hash()==before,"Network snapshot changed synchronized state");
 check(c.objectives==7&&c.timer_visible&&!c.campaign_speech_muted,"Local scenario presentation not restored");
 g_ui->my_player=1;net_restore(saved);check(g_ui->my_player==1&&c.objectives==8&&c.campaign_speech_muted,"Other participant inherited host objectives/speech");
 check(std::string(text_query(15)).find("37\t10\t500")==0,"Shared leaderboard changed with local viewer");
 auto hash=net_hash();c.deaths[11][227]++;check(net_hash()!=hash,"Sync hash omitted unused-player death variables");c.deaths[11][227]--;
 hash=net_hash();c.switches[255]=!c.switches[255];check(net_hash()!=hash,"Sync hash omitted scenario switches");c.switches[255]=!c.switches[255];
 auto old=old_save();native_save::restore(*g_ui,g_campaign,old);check(g_campaign->use_map_settings&&g_campaign->network_scenario,"Schema4 migration lost scenario mode");
 setup(argv[2],false);auto& single=*g_campaign;single.on_scenario_action(6,action(5));check(!single.units_paused,"Computer Pause Game stopped simulation");
 single.on_scenario_action(0,action(5));check(single.units_paused&&single.campaign_control_lock,"Single-player Pause Game was ignored");
 single.on_scenario_action(0,action(6));check(!single.units_paused&&!single.campaign_control_lock,"Single-player Unpause Game failed");
 single.on_victory_state(0,5);check(g_ui->outcome==3,"Draw became defeat");
 bool rejected=false;try{native_save::restore(*g_ui,g_campaign,saved);}catch(const std::exception&){rejected=true;}check(rejected,"Network save accepted as a single-player scenario");
 close_game();std::cout<<"PASS "<<checks<<" UMS native presentation/save/viewpoint checks\n";return 0;
 }catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<"\n";return 1;}}
