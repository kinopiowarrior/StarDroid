#define main client105_retained_main
#include "native_ums_integration89.cpp"
#undef main
static_assert(native_replay::ENGINE==105,"Client-context evidence requires105");
static unsigned checks105=0,saveFrames105=0,replayFrames105=0;
static void need105(bool b,const char* why){++checks105;need89(b,why);}
template<class F>static void bad105(F f,const char* why){bool bad=false;try{f();}catch(const std::exception&){bad=true;}need105(bad,why);}
static void load105(const std::string& map,unsigned human=0,bool network=false,bool second=false,unsigned timing=1){
 close_game();open_archive(3,map);int races[8]={1,1,1,1,1,1,1,2},controllers[8]{};controllers[human]=1;controllers[7]=2;if(second)controllers[1-human]=1;
 configured_init(640,480,human,races,controllers,0,true,false,network,nullptr,false,false,true,nullptr,nullptr,human,timing,24);
 need105(g_campaign&&g_ui->game_st.eud_enabled95,"Missing EUD client fixture");
}
static std::vector<uint8_t> input105(bool down){a_vector<uint8_t> bytes;bw_cmd cmd(bytes);cmd.eud_key95('D',down);cmd.eud_pointer105(down?3:4,{111,222});return {bytes.begin(),bytes.end()};}
static void apply105(unsigned owner,const std::vector<uint8_t>& bytes){if(!bytes.empty())g_ui->apply_commands(owner,bytes.data(),bytes.size());}
static std::vector<uint8_t> save105(){native_save::HostState host;return native_save::save(*g_ui,g_campaign,host);}
static void restore105(std::vector<uint8_t>& bytes){native_save::restore(*g_ui,g_campaign,bytes);if(net_active)net_remaining=(4-g_ui->st.current_frame%4)%4;}
static void fields105(const std::string& map,unsigned human,bool network=false){
 load105(map,human,network);auto& c=*g_campaign;c.eud95_initialize();auto& st=g_ui->st;auto* u=find89(human?UnitTypes::Terran_SCV:UnitTypes::Terran_Ghost,human);need105(u,"Missing sole-human unit");
 c.action_select(human,u);apply105(human,input105(true));const unsigned chatMode=network?2:1;c.st.eud_chat_mode101[human]=chatMode;st.eud95.owner=7;st.eud95.cp=0x12345678;
 for(auto address:{0x512684u,0x512688u,0x57f1b0u})need105(c.eud95_read(address)==human,"Computer trigger read wrong local identity");
 need105(c.eud95_read(0x596a5c)==1&&c.eud95_read(0x6cddc4)==111&&c.eud95_read(0x6cddc8)==222,"Computer trigger missed actual human input");
 need105(c.eud95_read(0x68c144)==chatMode,"Chat mode disagrees with sole client");
 need105(c.eud95_read(0x6284b8)==c.eud95_unit_pointer(u)&&c.eud95_read(0x597208)==c.eud95_unit_pointer(u),"Local selection disagrees with client");
 need105(c.eud95_read(0x6284e8+7*48)==0,"Explicit global selection row was remapped");
 need105(c.eud95_sprite_selection_index95(u->sprite)==0,"Sprite selected-index uses trigger owner");
 need105(c.eud95_read(0x68c14c)==unsigned(u->unit_type->id),"Selected buttonset uses trigger owner");
 need105(((c.eud95_read(0x57f1e0)>>16)&255)==1,"Console race uses computer or live race");
 need105((c.eud95_read(0x57f1e0)>>24)==unsigned(!network),"Client identity changed actual session mode");
 const auto untouched=st.eud_cameras95[7];c.eud95_write(0x62848c,88);c.eud95_write(0x6284a8,96);
 need105(c.eud95_read(0x62848c)==88&&c.eud95_read(0x6284a8)==96,"Current camera read context differs");c.eud95_finish_camera95(human);
 need105(st.eud_cameras95[human]==xy(88,96)&&st.eud_cameras95[7]==untouched,"Raw camera committed to wrong player");
 need105(c.eud95_read(0x628448)==88&&c.eud95_read(0x628470)==96&&c.eud95_read(0x57f1d0)==(2u|(3u<<16)),"Camera/tile views disagree");
 c.eud95_write(0x640b60,0x6f6c6f73);c.eud95_write(0x640b58,3);need105(c.eud95_read(0x640b60)==0x6f6c6f73&&st.eud95.text_index96[human]==3&&st.eud95.text_index96[7]==0,"Raw text context differs");
 c.eud95_write(0x654880,9,0xffff);c.eud95_write(0x654aa0,2);need105(st.eud_command_buffers105[human].used==2&&!st.eud_command_buffers105[7].used,"Computer code published commands as computer");
 c.eud105_dispatch_command_buffers105();need105(g_ui->current_action_state.selection[human].empty(),"Derived empty select did not address client");
 need105(st.eud95.owner==7&&st.eud95.cp==0x12345678,"Local context changed trigger owner or CP");
 // Targeted camera commands retain their recipient and reset only that transaction.
 c.eud105_begin_camera105(human);c.eud95_write(0x62848c,104);c.eud105_set_camera105(7,{320,320});need105(c.eud95_read(0x62848c)==104,"Computer camera target reset human raw origin");
 c.eud105_set_camera105(human,{128,160});need105(c.eud95_read(0x62848c)==128,"Human camera command did not reset pending origin");c.eud95_finish_camera95(human);
 const auto originalController=st.players[human].controller;st.players[human].controller=player_t::controller_user_left;st.players[human].race=race_t::protoss;
 g_ui->my_player=7;c.scenario_view_player=7;c.eud105_reset_client_context105();need105(c.eud95_read(0x57f1b0)==human&&((c.eud95_read(0x57f1e0)>>16)&255)==1,"Live departure/race or observer changed initial client");
 need105(!c.eud105_write_command_buffer105(0x654aa0,2,~0u),"Departed client published commands");st.players[human].controller=originalController;
 g_ui->my_player=human;c.scenario_view_player=-1;auto saved=save105();const auto world=world_bytes89();c.eud105_single_client105=7;restore105(saved);
 need105(c.eud105_single_client105==-2&&c.eud95_read(0x57f1b0)==human,"Restore retained stale client cache");
 // The observer read increments VM counters, so compare the restored world first on another restore.
 restore105(saved);compare_world89(world,"Client context save changed canonical state");
 const auto other=1-human;const auto old=c.rep.players[other].controller;c.rep.players[other].controller=player_t::controller_occupied;c.eud105_reset_client_context105();if(network)need105(c.eud95_read(0x57f1b0)==7,"Multiple initial humans collapsed to one client");else bad105([&]{c.eud95_read(0x57f1b0);},"Ambiguous solo roster silently chose a client");c.rep.players[other].controller=old;
 const auto initial=c.rep.players[human].controller;c.rep.players[human].controller=player_t::controller_inactive;c.eud105_reset_client_context105();if(network)need105(c.eud95_read(0x57f1b0)==7,"No-human network legacy projection changed");else bad105([&]{c.eud95_read(0x57f1b0);},"Missing solo client silently fell back");c.rep.players[human].controller=initial;c.eud105_reset_client_context105();
 std::cout<<"PASS coherent solo raw input/UI/queue context, explicit targets, stable initial slot and restore client="<<human<<" network="<<network<<"\n";
}
static void network105(const std::string& map){
 load105(map,0,true,true);auto& c=*g_campaign;c.eud95_initialize();apply105(0,input105(true));c.st.eud95.owner=7;c.st.eud95.cp=0;
 auto projected=[&]{need105(c.eud95_read(0x57f1b0)==7&&c.eud95_read(0x596a5c)==0&&c.eud95_read(0x6cddc4)==0,"Multiple-client network changed owner projection");need105(!c.eud105_write_command_buffer105(0x654aa0,2,~0u),"Multiple-client computer published human commands");};
 projected();a_vector<uint8_t> bytes;bw_cmd cmd(bytes);cmd.player_leave(1);apply105(1,{bytes.begin(),bytes.end()});
 need105(c.rep.players[1].controller==player_t::controller_occupied&&c.st.players[1].controller!=player_t::controller_occupied,"Leave changed initial roster or failed actual controller transition");
 c.eud105_reset_client_context105();projected();c.st.eud95.owner=0;need105(c.eud95_read(0x596a5c)==1,"Remaining network human owner input changed");
 auto saved=save105();c.eud105_single_client105=0;restore105(saved);c.st.eud95.owner=7;projected();
 std::cout<<"PASS initial multiple-client network projection survives actual departure and restore\n";
}
static void authored105(const std::string& map,unsigned timing,bool network){
 load105(map,0,network,false,timing);std::vector<uint64_t> hashes;std::vector<uint8_t> saved;auto* u=find89(UnitTypes::Terran_Ghost,0);need105(u,"Missing authored Ghost");const auto id=g_ui->get_unit_id(u);const auto start=u->position;constexpr int frames=96;
 auto advance=[&](int frame){std::vector<uint8_t> bytes;if(frame==4)bytes=input105(true);if(frame==20)bytes=input105(false);if(network){if(frame%4==0){std::array<std::vector<uint8_t>,8> commands;commands[0]=bytes;net_apply_all(commands);}net_step();}else{apply105(0,bytes);openbw_step();}};
 for(int f=0;f<frames;++f){advance(f);hashes.push_back(sync89());
  if(f==4){auto marker=g_ui->st.eud95.scratch.find(0x58f524);need105(marker!=g_ui->st.eud95.scratch.end()&&marker->second==105,"Computer-owned authored local branch did not run");need105(g_ui->st.eud95.owner==7&&g_ui->st.eud95.cp==7&&g_ui->st.eud_command_buffers105[0].used==15,"Authored CP or queue owner differs");need105(g_ui->st.eud_cameras95[0]==xy(88,96)&&g_ui->st.eud_cameras95[7]!=xy(88,96),"Computer pass did not finish human camera transaction");saved=save105();}
  if(network&&f>=5&&f<8)need105(g_ui->st.eud_command_buffers105[0].used==15,"Network queue executed before next provider turn");
  if(f==(network?8:5))need105(u->order_type->id==Orders::Move&&u->order_target.pos==xy(768,768),"Computer-owned local queue did not reach real Move");
 }
 need105(u->position!=start,"Authored local controls caused no displacement");const auto final=world_bytes89(),recording=native_replay::save();restore105(saved);
 for(int f=5;f<frames;++f){advance(f);++saveFrames105;}compare_world89(final,"Solo local-context saved continuation differs");
 native_replay::open(recording.data(),recording.size());native_replay::set_view(7);
 for(auto expected:hashes){native_step();++replayFrames105;if(sync89()!=expected)std::cerr<<"DIFFER frame="<<g_ui->st.current_frame<<" actual="<<sync89()<<" expected="<<expected<<" owner="<<g_ui->st.eud95.owner<<" cp="<<g_ui->st.eud95.cp<<" local="<<g_campaign->eud105_local_owner105()<<" reads="<<g_ui->st.eud95.reads<<" writes="<<g_ui->st.eud95.writes<<"\n";need105(sync89()==expected,"Solo local-context replay differs with computer viewpoint");}compare_world89(final,"Solo local-context replay final world differs");
 native_replay::seek(4);while(native_replay::seeking)native_replay::pump_seek();need105(g_ui->st.current_frame==4&&g_campaign->eud105_local_owner105()==0,"Replay seek changed canonical client");
 for(int f=4;f<frames;++f){native_step();++replayFrames105;need105(sync89()==hashes[f],"Solo context checkpoint replay differs");}
 std::cout<<"PASS P8-authored EPD/key/localID/queue/camera/text, native movement, save and observer replay timing="<<timing<<" network="<<network<<"\n";
}
int main(int argc,char**argv){try{std::cout<<std::unitbuf;need105(argc==3,"Usage client105 DATA FIXTURES");core89(argv[1]);const std::string dir=argv[2];for(bool network:{false,true})for(unsigned human:{0u,1u})fields105(dir+"/eud105-client-inert.scx",human,network);network105(dir+"/eud105-client-inert.scx");for(unsigned timing:{1u,2u})for(bool network:{false,true})authored105(dir+"/eud105-client-authored.scx",timing,network);std::cout<<"RESULT {\"engineVersion\":"<<native_replay::ENGINE<<",\"passed\":true,\"checks\":"<<checks105<<",\"savedFrames\":"<<saveFrames105<<",\"replayFrames\":"<<replayFrames105<<"}\n";return 0;}catch(const std::exception&e){std::cerr<<"FAIL "<<e.what()<<"\n";return 1;}}
