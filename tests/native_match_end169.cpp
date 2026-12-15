// Production multiplayer/end-state and local presentation regression tests.
// Original game data is supplied externally; generated maps contain no game assets.
#include "../native/runtime.cpp"
#include <iostream>
#include <sstream>
using namespace bwgame;
static int checks=0;static std::string maps;
static void need(bool b,const char* what){++checks;if(!b)throw std::runtime_error(what);}
static void init(int local=0,int count=3,bool team=false,bool network=true){
 close_game();open_archive(3,maps+"/observer159-8.scx");
 int races[8]={1,1,2,0,1,2,0,1},controls[8]{},teams[8]={1,2,3,4,5,6,7,8};
 for(int p=0;p<count;++p)controls[p]=network?(p<2?1:2):(p==local?1:2);
 configured_init(640,480,local,races,controls,3,true,!team,network,teams,team);
 g_ui->rep.player_names[1]="Guest";
 for(int f=0;f<64;++f){openbw_step();g_ui->poll_events();}
 need(!g_ui->outcome,"Fixture ended before combat");
}
static void kill(int p){a_vector<unit_t*> units;for(auto*u:ptr(g_ui->st.player_units[p]))units.push_back(u);for(auto*u:units)if(!g_ui->unit_dying(u))g_ui->kill_unit(u);g_ui->poll_events();}
static void frames(int n){for(int f=0;f<n;++f){openbw_step();g_ui->poll_events();}}
static unit_t* worker(int p){for(auto*u:ptr(g_ui->st.player_units[p]))if(!g_ui->unit_dying(u)&&g_ui->ut_worker(u))return u;return nullptr;}
static void survivor(){
 init();kill(1);frames(160);need(!g_ui->outcome,"Surviving human won while computer remained");
 need(g_ui->st.players[1].victory_state==2,"Elimination never committed");
 need(count_units(g_ui->st,2)>0&&net_opponents_remain169(),"Computer omitted from remaining sides");
 auto line=std::string(g_ui->game_messages());need(line=="Guest was eliminated.","Elimination name/text wrong or duplicated");
 g_ui->poll_eliminations();need(line==g_ui->game_messages(),"Elimination announced twice");
 need(!net_can_observe_defeat169(),"Living human became observer");
 kill(2);frames(65);need(g_ui->outcome==1&&!net_opponents_remain169(),"Surviving human did not win last elimination");
}
static void defeated(){
 init(1);kill(1);frames(65);need(g_ui->outcome==2&&net_can_observe_defeat169(),"Defeated guest cannot watch remaining players");
 auto hash=net_hash();command(51,0,0,0,0);need(hash==net_hash(),"Entering observation altered synchronized state");
 need(g_ui->defeated_observer169&&g_ui->spectator&&!g_ui->observer159&&g_ui->fog_player==-1,"Wrong defeated observer role/vision");
 need(value_query(70,0)==1&&value_query(71,0)==1,"Host query did not defer results");
 need(g_ui->observer_result_mask163()==0,"Live battle has winning side metadata");
 for(int op:{7,9,10,11,12,13,15,16,17,18,20,23,24,25,29,30,35,38,39,40,42,43,44,45,48,49}){
  command(op,1,1,1,1);need(hash==net_hash()&&g_ui->outgoing.empty(),"Defeated viewer emitted gameplay input");
 }
 auto* u=worker(0);need(u,"Missing surviving worker");auto id=g_ui->get_unit_id(u).raw_value;
 a_vector<uint8_t> stream;bw_cmd cmd(stream);cmd.select(&id,1);cmd.order(Orders::Move,u->position+xy(64,0),0,false);
 g_ui->apply_commands(0,stream.data(),stream.size());need(hash!=net_hash(),"Defeated observer dropped remote commands");
 g_ui->current_selection_add(u);need(g_ui->primary_selected()==u,"Defeated observer cannot inspect survivor");g_ui->refresh_card();need(g_ui->card.empty(),"Defeated observer exposes orders");
 auto frame=g_ui->st.current_frame;frames(64);need(g_ui->st.current_frame==frame+64&&net_opponents_remain169(),"Simulation stopped on defeated device");
 while(g_ui->st.current_frame % native_network_turn_frames97)frames(1);
 auto saved=net_save();net_restore(saved);need(!g_ui->defeated_observer169,"Restore retained unsaved local observer role");
 g_ui->poll_events();command(51,0,0,0,0);need(g_ui->defeated_observer169,"Restored defeated guest cannot re-enter view");
 need(std::string(g_ui->game_messages())=="Guest was eliminated.","Restore repeated elimination notice");
 kill(0);frames(65);need(!net_opponents_remain169()&&!net_can_observe_defeat169(),"Observer still waiting after final elimination");
 need(g_ui->observer_result_mask163()==4,"Final winner is not surviving Protoss computer");
 auto scores=std::string(g_ui->stats_text());need(scores.rfind("4\t",0)==0,"Defeated observer final header is not Results");
 std::istringstream rows(scores);std::string row;std::getline(rows,row);while(std::getline(rows,row))need(row.rfind("0\t",0)==0,"Observer score row marked local participant");
}
static void modes(){
 init(1,2);kill(1);frames(65);need(!net_can_observe_defeat169(),"1v1 defeat unnecessarily waits");
 init(1,4);kill(1);frames(65);
 g_ui->st.alliances[0][2]=g_ui->st.alliances[2][0]=2;g_ui->st.alliances[0][3]=g_ui->st.alliances[3][0]=2;
 need(net_opponents_remain169(),"Non-transitive allied sides wrongly ended");
 g_ui->st.alliances[2][3]=g_ui->st.alliances[3][2]=1;
 need(!net_opponents_remain169(),"Allied remaining computers not a winning side");
 g_ui->st.alliances[0][2]=1;need(net_opponents_remain169(),"One-way shared victory ended battle");
 init(1,4,true);kill(1);frames(65);g_ui->st.alliances[0][2]=g_ui->st.alliances[2][0]=1;
 need(net_opponents_remain169(),"Live enemy team ignored");kill(3);frames(65);need(!net_opponents_remain169(),"Last allied team not settled");
 init(1);g_campaign->melee_ai=false;kill(1);g_ui->outcome=2;need(!net_regular_match169()&&!net_can_observe_defeat169(),"UMS/campaign changed to elimination observer");
 need(std::string(g_ui->game_messages()).empty(),"Campaign gained melee elimination announcement");
 init(1,3,false,false);kill(1);frames(65);need(!net_can_observe_defeat169(),"Local skirmish unexpectedly auto-observes");
 init(0);g_ui->player_left(1);frames(65);need(!g_ui->outcome&&net_opponents_remain169(),"Quit guest ended remaining computer match");
 init(0);g_ui->player_dropped(1);frames(65);need(!g_ui->outcome&&net_opponents_remain169(),"Dropped guest ended remaining computer match");
}
static void replay_notices(){
 init();a_vector<uint8_t> stream;bw_cmd cmd(stream);cmd.player_leave(1);
 g_ui->apply_commands(1,stream.data(),stream.size());frames(80);
 auto bytes=native_replay::save();need(!bytes.empty(),"Replay fixture not recorded");
 native_replay::open(bytes.data(),bytes.size());
 for(int i=0;i<120;++i){native_step();g_ui->poll_events();}
 need(!net_can_observe_defeat169()&&!g_ui->defeated_observer169,"Replay became network defeat viewer");
 need(std::string(g_ui->game_messages())=="Guest was eliminated.","Replay elimination notice missing or duplicated");
 native_replay::seek(32);while(native_replay::seeking)native_replay::pump_seek();g_ui->poll_events();
 need(std::string(g_ui->game_messages()).empty(),"Rewind retained future elimination notice");
 while(g_ui->st.current_frame<120){native_step();g_ui->poll_events();}
 need(std::string(g_ui->game_messages())=="Guest was eliminated.","Replaying elimination duplicated or lost notice");
 native_replay::seek(128);while(native_replay::seeking)native_replay::pump_seek();g_ui->poll_events();
 auto text=std::string(g_ui->game_messages());g_ui->poll_events();
 need(text==g_ui->game_messages(),"Post-seek elimination notice repeated");
}
int main(int argc,char**argv){try{
 need(argc==3,"Need external data and generated map folder");maps=argv[2];
 for(int i=0;i<3;++i)open_archive(i,std::string(argv[1])+"/"+(i==0?"StarDat.mpq":i==1?"BrooDat.mpq":"patch_rt.mpq"));
 survivor();defeated();modes();replay_notices();close_game();
 std::cout<<"RESULT {\"passed\":true,\"checks\":"<<checks<<",\"physicalAndroidTested\":false,\"remoteInputsPreserved\":true,\"saveRestore\":true,\"campaignUnchanged\":true}\n";return 0;
}catch(std::exception&e){std::cerr<<"FAIL "<<e.what()<<"\n";return 1;}}
