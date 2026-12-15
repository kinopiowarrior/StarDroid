// Real-engine local observer lifecycle and command isolation.
#define main integration89_main
#include "native_ums_integration89.cpp"
#undef main
#define OBSERVER159_RUNTIME_INCLUDED
#define main migration_main159
#include "native_observer_migration159.cpp"
#undef main
static std::string maps159;
static void observer_init159(int players=2,int mode=0,int difficulty=3) {
 close_game();open_archive(3,maps159+"/observer159-"+std::to_string(players)+".scx");
 int races[8],controllers[8]{},teams[8];for(int p=0;p<8;++p){races[p]=p%3;controllers[p]=p<players?2:0;teams[p]=p<players/2?1:2;}
 configured_init(640,480,0,races,controllers,difficulty,true,mode==1,false,teams,mode==2,false,false,nullptr,nullptr,0,0,24,0,0,true);
 need89(g_ui->observer159&&g_ui->spectator&&value_query(64,0)==1,"Observer role not active");
 need89(g_ui->observer_players159()==((1u<<players)-1u),"Observer consumed a combatant/start location");
 need89(g_ui->fog_player==-1&&g_ui->observer_view159==-1,"Observer did not start with full-map view");
 for(int p=0;p<8;++p){need89(g_ui->st.players[p].controller==(p<players?player_t::controller_computer_game:player_t::controller_inactive),"Observer created human actor");if(p<players)need89(count_units(g_ui->st,p)>=5,"Computer missing starting army");}
 for(int a=0;a<players;++a)for(int b=0;b<players;++b)
  need89(bool(g_ui->st.alliances[a][b])==(a==b||(mode==2&&teams[a]==teams[b])),"Observer computer alliances wrong");
}
static void inspection159() {
 std::vector<unit_t*> units;for(auto* u:ptr(g_ui->st.player_units[0]))if(!g_ui->unit_dying(u)&&g_ui->unit_can_be_selected(u))units.push_back(u);
 need89(units.size()>=3,"Missing units for group inspection");
 g_ui->current_selection_clear();g_ui->current_selection_add(units[0]);g_ui->current_selection_add(units[1]);
 need89(g_ui->current_selection.size()==2,"Group inspection setup failed");auto before=world_bytes89();
 auto id=g_ui->get_unit_id(units[1]);command(14,id.raw_value,0,0,0);
 need89(g_ui->current_selection.size()==1&&g_ui->current_selection.front()==id,"Read-only group wireframe tap did not inspect member");
 command(14,g_ui->get_unit_id(units[2]).raw_value,0,0,0);
 need89(g_ui->current_selection.size()==1&&g_ui->current_selection.front()==id,"Read-only wireframe selected arbitrary unit");
 need89(g_ui->outgoing.empty()&&world_bytes89()==before,"Read-only wireframe tap mutated simulation");
 g_ui->current_selection_clear();
}
static void input159() {
 observer_init159();for(int i=0;i<120;++i)native_step();g_ui->poll_events();
 inspection159();
 auto before=world_bytes89();auto* worker=find89(UnitTypes::Zerg_Drone,0);need89(worker,"Missing observer inspected worker");
 g_ui->current_selection_add(worker);g_ui->refresh_card();need89(g_ui->card.empty(),"Observer has gameplay command card");
 auto saved=save_game();auto id=g_ui->get_unit_id(worker).raw_value;
 for(int op:{7,9,10,11,12,13,14,15,16,17,18,20,23,24,25,29,30,35,38,39,40,42,43,44,45,48}){
  command(op,int(id),1,1,1);need89(world_bytes89()==before,"Observer host command changed simulation");need89(g_ui->outgoing.empty(),"Observer host command emitted input");
 }
 // Mouse/keyboard/gamepad ultimately use this event path; inspect is retained.
 native_window::event_t key{};key.type=native_window::event_t::type_key_down;key.scancode=22;key.sym='s';
 need89(g_ui->handle_game_input(key),"Observer keyboard command was not consumed");
 native_window::event_t right{};right.type=native_window::event_t::type_mouse_button_down;right.button=3;
 need89(g_ui->handle_game_input(right),"Observer right-click was not consumed");
 a_vector<uint8_t> tape;bw_cmd cmd(tape);cmd.select(&id,1);cmd.order(Orders::Move,worker->position+xy(96,0),0,false);cmd.player_leave(1);
 for(int owner=0;owner<8;++owner){g_ui->apply_commands(owner,tape.data(),tape.size());need89(world_bytes89()==before,"Observer accepted direct player command");}
 native_step();auto expected=sync89();restore_game(saved);g_ui->outgoing=tape;native_step();
 need89(sync89()==expected&&g_ui->outgoing.empty(),"Observer pending input altered next frame");
}
static void view_save159() {
 observer_init159(2);for(int i=0;i<240;++i)native_step();g_ui->poll_events();
 auto before=world_bytes89();need89(std::string(text_query(19)).find("0\t0\tComputer 1")!=std::string::npos,"Observer roster lacks computer0");
 command(49,1,0,0,0);need89(g_ui->fog_player==1&&value_query(65,0)==1,"Observer player view failed");
 need89(std::string(text_query(1)).find(std::to_string(g_ui->st.current_minerals[1])+"\t")==0,"Observer resource HUD uses wrong player");
 command(49,7,0,0,0);need89(g_ui->observer_view159==1,"Observer accepted empty viewpoint");
 auto stats=std::string(text_query(21));need89(!stats.empty(),"Observer stats absent");
 need89(world_bytes89()==before,"Observer view/stats changed simulation");
 auto saved=save_game();need89(saved[8]==24,"Observer save not schema24");
 std::vector<uint64_t> hashes;for(int i=0;i<180;++i){native_step();hashes.push_back(sync89());}
 command(49,-1,0,0,0);restore_game(saved);need89(g_ui->observer159&&g_ui->spectator&&g_ui->observer_view159==1&&g_ui->fog_player==1,"Observer save lost role/view");
 for(int i=0;i<180;++i){native_step();need89(sync89()==hashes[i],"Observer save continuation diverged");}
 auto baseline=sync89();auto oldView=g_ui->observer_view159;g_ui->observer159=false;g_ui->observer_view159=-1;
 auto wrongRole=save_game();g_ui->observer159=true;g_ui->observer_view159=oldView;
 bool rejected=false;try{restore_game(wrongRole);}catch(const std::exception&){rejected=true;}
 need89(rejected&&sync89()==baseline&&g_ui->observer159,"Wrong saved observer role was not atomically rejected");
}
static void fights159(){
 for(int mode=0;mode<3;++mode)for(int players:{2,8}){
  observer_init159(players,mode,mode==2?2:3);
  for(int frame=0;frame<960;++frame){native_step();if(frame%24==0)g_ui->poll_events();}
  need89(!g_ui->outcome&&g_ui->st.current_frame==960,"Observer lost or won before combat ended");
  need89(g_ui->st.total_minerals_gathered[0]>0&&g_ui->st.total_minerals_gathered[players-1]>0,"Observer player0 or last AI did not gather");
  need89(g_campaign->towns[0].opcodes>0&&g_campaign->towns[players-1].opcodes>0,"Observer omitted an AI script");
  // Keep one side; normal end checks must report a neutral viewer result.
  for(int p=mode==2?players/2:1;p<players;++p){a_vector<unit_t*> dying;for(auto* u:ptr(g_ui->st.player_units[p]))dying.push_back(u);for(auto* u:dying)if(!g_ui->unit_dying(u))g_ui->kill_unit(u);}
  g_ui->poll_events();need89(g_ui->outcome==4,"Observer match end was labelled victory/defeat or never ended");
  std::istringstream result(g_ui->stats_text());std::string row;std::getline(result,row);int rows=0;
  while(std::getline(result,row)){need89(row.rfind("0\t",0)==0,"Observer results labelled an AI as the local profile");++rows;}
  need89(rows==players,"Observer results omitted computer players");
 }
}
static void replay159(){
 for(int mode:{0,2}) {
  observer_init159(2,mode);std::vector<uint64_t> hashes{sync89()};
  for(int frame=0;frame<360;++frame){native_step();hashes.push_back(sync89());}
  auto bytes=native_replay::save();need89(!bytes.empty(),"Observer recording absent");
  auto parsed=native_replay::parse(bytes.data(),bytes.size());need89(parsed.rules.observer159&&parsed.rules.ai==3,"Observer recording lost role or AI0");
  native_replay::open(bytes.data(),bytes.size());need89(g_ui->observer159&&sync89()==hashes[0],"Observer replay initial state differs");
  inspection159();
  for(int frame=0;frame<360;++frame){native_replay::advance();need89(sync89()==hashes[frame+1],"Observer recorded playback diverged");if(frame==179)native_replay::remember_checkpoint();}
  need89(!native_replay::checkpoint_disabled,"Observer replay checkpoint rejected");
  native_replay::set_view(1);native_replay::seek(120);
  for(int i=0;i<10000&&native_replay::seeking;++i)native_replay::pump_seek();
  need89(!native_replay::seeking&&g_ui->st.current_frame==120&&sync89()==hashes[120],"Observer replay backward seek diverged");
  need89(g_ui->observer159&&g_ui->fog_player==1&&g_ui->observer_view159==1,"Observer replay seek lost view");
 }
}
static void closed_seat159(){
 close_game();open_archive(3,maps159+"/observer159-8.scx");
 int races[8]={0,1,2},controllers[8]={0,2,2},teams[8]={1,2,3,4,5,6,7,8};
 configured_init(640,480,0,races,controllers,2,true,false,false,teams,false,false,false,nullptr,nullptr,0,0,24,0,0,true);
 need89(g_ui->observer_players159()==6&&count_units(g_ui->st,0)==0,"Observer with closed slot0 gained a combat seat");
 need89(g_ui->observer_owner159()==1,"Full-map observer did not choose an active resource owner");
 command(49,0,0,0,0);need89(g_ui->observer_view159==-1,"Observer selected closed slot0");
 std::vector<uint64_t> hashes{sync89()};for(int frame=0;frame<180;++frame){native_step();hashes.push_back(sync89());}
 auto recording=native_replay::save();auto saved=save_game();native_step();restore_game(saved);
 need89(g_ui->observer159&&g_ui->observer_players159()==6&&sync89()==hashes.back(),"Closed-slot observer save diverged");
 native_replay::open(recording.data(),recording.size());
 need89(g_ui->observer159&&sync89()==hashes[0],"Closed-slot observer replay initialization diverged");
 need89(std::string(native_replay::resources()).find(std::to_string(g_ui->st.current_minerals[1])+"\t")==0,"Observer replay resource HUD uses closed slot0");
 native_replay::set_view(0);need89(g_ui->observer_view159==-1,"Observer replay selected inactive viewpoint");
 for(int frame=0;frame<180;++frame){native_replay::advance();need89(sync89()==hashes[frame+1],"Closed-slot observer replay diverged");}
 need89(!native_replay::checkpoint_disabled,"Closed-slot observer checkpoints disabled");
}
static void reject159(){
 int races[8]={0,1,2},controllers[8]={2,2},teams[8]={1,2,3,4,5,6,7,8};
 for(int kind=0;kind<5;++kind){observer_init159();auto before=sync89();bool rejected=false;
  auto c=std::array<int,8>{2,2};if(kind==2)c[0]=1;if(kind==3)c[1]=0;
  int t[8]={1,1,1,1,1,1,1,1};
  try{configured_init(640,480,0,races,c.data(),3,true,false,kind==0,kind==4?t:teams,kind==4,false,kind==1,nullptr,nullptr,0,0,24,0,0,true);}catch(const std::exception&){rejected=true;}
  need89(rejected&&sync89()==before,"Invalid observer setup not atomically rejected");
 }
}
int main(int argc,char** argv){try{
 std::cout.setf(std::ios::unitbuf);need89(argc==4,"CORE_DATA MAPS GENUINE158_SAVES required");core89(argv[1]);maps159=argv[2];
 input159();std::cout<<"PASS observer command isolation\n";
 view_save159();std::cout<<"PASS observer views, stats and schema24 continuation\n";
 fights159();std::cout<<"PASS observer2/8 AI, Melee/FFA/Teams, player0 AI and watcher results\n";
 replay159();std::cout<<"PASS observer recordings and seek parity\n";
 closed_seat159();std::cout<<"PASS independent observer with closed slot0, save and replay\n";
 reject159();std::cout<<"PASS observer rejects network/UMS/human/single-AI setups\n";
 need89(migration_main159(argc,argv)==0,"Genuine158 migration/regression failed");
 close_game();std::cout<<"RESULT {\"passed\":true,\"checks\":"<<checks89<<",\"build\":159,\"saveSchema\":24,\"physicalAndroidTested\":false}\n";return 0;
 }catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
