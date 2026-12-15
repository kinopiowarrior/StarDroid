// Real native result settlement, raw flag2 and retained trigger scheduler.
#define main retained_triggers89_main111
#include "native_ums_triggers89.cpp"
#undef main
static_assert(native_replay::ENGINE==111,"Requires engine111");
static uint64_t hash111(){bool old=net_active;net_active=true;auto h=net_hash();net_active=old;return h;}
static void direct111(){
 for(int first:{1,2,56})for(int second:{1,2,56}){
  setup();state_functions::execute_trigger_struct ets{};running_trigger rt{};trigger t{};
  t.actions[0]=act(first);t.actions[1]=act(second);t.actions[2]=act(45,13,15,7);
  g_ui->execute_trigger(ets,0,rt,t);
  const bool blocked=first==1&&second!=1;
  const int expected=blocked?3:second==1?3:second==2?2:5;
  check(ets.victory_state[0]==expected,"Result action precedence differs from retail");
  check(g_campaign->deaths[0][15]==(blocked?0:7),"Blocked Defeat/Draw continued past its action");
  check(rt.current_action_index==(blocked?1:64),"Blocked result lost its action cursor");
 }
 for(int blocked:{2,56}){
  setup();add_trigger(0,{act(45,13,15,1,8),act(blocked),act(45,13,15,10,8)});
  g_ui->st.running_triggers[0][0].flags=2;g_ui->process_triggers();
  check(g_ui->st.players[0].victory_state==4&&!g_ui->outcome,"Flag2 ended its owner's game");
  check(g_ui->st.players[1].victory_state==2&&g_ui->st.players[2].victory_state==2,"Flag2 failed to settle opponents");
  check(g_campaign->deaths[0][15]==1&&g_ui->st.running_triggers[0][0].current_action_index==1,"Flag2 failed to block Defeat/Draw");
  g_ui->st.trigger_timer=0;g_ui->process_triggers();
  check(g_campaign->deaths[0][15]==1&&g_ui->st.running_triggers[0][0].current_action_index==1,"Resumed flag2 repeated preceding actions");
 }
 setup();add_trigger(0,{act(45,13,15,1,8),act(3)});g_ui->st.running_triggers[0][0].flags=2;
 g_ui->process_triggers();g_ui->st.trigger_timer=0;g_ui->process_triggers();
 check(g_campaign->deaths[0][15]==2&&!g_ui->outcome,"Preserved flag2 stopped after opponents lost");
 auto h=hash111();g_ui->st.players[1].initially_active=false;check(hash111()!=h,"Original participant mask is not synchronized");g_ui->st.players[1].initially_active=true;
 auto save=save_game();restore_game(save);check(hash111()==h,"Flag2 save changed continued state or original participants");
 g_ui->st.trigger_timer=0;g_ui->process_triggers();check(g_campaign->deaths[0][15]==3&&!g_ui->outcome,"Restored flag2 failed continuation");
 g_ui->player_left(0);check(g_ui->st.players[0].victory_state==2&&g_ui->st.players[0].controller==player_t::controller_user_left,"Continued player cannot leave");
 setup();for(int p=0;p<3;++p){add_trigger(p,{act(3)});g_ui->st.running_triggers[p][0].flags=2;}
 g_ui->process_triggers();for(int p=0;p<3;++p)check(g_ui->st.players[p].victory_state==5,"All initial flag2 participants did not draw");
 for(auto controller:{player_t::controller_rescue_passive,player_t::controller_neutral}){
  setup();g_ui->st.players[2].controller=controller;
  add_trigger(0,{act(1)});add_trigger(1,{act(1)});g_ui->process_triggers();
  check(g_ui->st.players[0].victory_state==3&&g_ui->st.players[2].victory_state==2,"Neutral/rescue original participant was omitted from result settlement");
  setup();g_ui->st.players[2].controller=controller;
  for(int p=0;p<3;++p){add_trigger(p,{act(3)});g_ui->st.running_triggers[p][0].flags=2;}
  g_ui->process_triggers();for(int p=0;p<3;++p)check(g_ui->st.players[p].victory_state==5,"Neutral/rescue continued participant failed all-winner draw");
 }
 setup();add_trigger(0,{act(1)});g_ui->st.running_triggers[0][0].flags=2;g_ui->process_triggers();
 check(g_ui->st.players[0].victory_state==3&&g_ui->outcome==1,"Explicit Victory failed to replace pending flag2");
 std::cout<<"PASS native result precedence, blocked cursor, flag2 continuation, original participant draw, save/hash/leave\n";
}
template<class F>static void reject111(F fn,const char* why){bool failed=false;try{fn();}catch(const std::exception&){failed=true;}check(failed,why);}
static void load111(const char* path,unsigned timing,bool network=false,unsigned options=0){
 close_game();open_archive(3,path);int races[8]={1,1},controllers[8]={1,2};
 configured_init(640,480,0,races,controllers,2,true,false,network,nullptr,false,false,true,nullptr,nullptr,0,timing,24,options);
}
static std::vector<uint8_t> state_save111(){native_save::HostState host;return native_save::save(*g_ui,g_campaign,host);}
static void state_restore111(const std::vector<uint8_t>& saved){auto copy=saved;native_save::restore(*g_ui,g_campaign,copy);}
static void continued_inputs111(const char* path,bool network){
 load111(path,2,network);g_ui->st.trigger_timer=0;g_ui->process_triggers();
 check(g_ui->st.players[0].victory_state==4&&!g_ui->outcome,"Input fixture did not reach authored continued result");
 a_vector<uint8_t> bytes;bw_cmd cmd(bytes);cmd.eud_pointer105(3,{111,222});cmd.eud_chat_mode101(network?2:1);if(network)cmd.eud_chat_recipients105(4,5);
 net_validate(bytes.data(),bytes.size());g_ui->apply_commands(0,bytes.data(),bytes.size());
 check(g_ui->st.eud_pointer105[0].flags==8&&g_ui->st.eud_pointer105[0].x==111&&g_ui->st.eud_pointer105[0].y==222,"Continued owner lost ordered pointer input");
 check(g_ui->st.eud_chat_mode101[0]==(network?4:1)&&g_ui->st.eud_chat_recipients105[0]==(network?5:255),"Continued owner lost ordered chat input");
 g_ui->outgoing.clear();g_ui->cmd_eud_chat_mode101(network?2:1);if(network)g_ui->cmd_eud_chat_recipients105(4,5);check(!g_ui->outgoing.empty(),"Continued owner cannot queue editor input");g_ui->outgoing.clear();
 auto* u=&*g_ui->st.player_units[0].begin();check(g_ui->action_select(0,u),"Cannot select continued owner's fixture unit");
 g_campaign->st.eud95.owner=0;check(g_campaign->eud105_write_command_buffer105(0x654880,9,0xffff),"Continued queue storage write refused");check(g_campaign->eud105_write_command_buffer105(0x654aa0,2,~0u),"Continued queue publication refused");
 const auto expected=hash111();const auto saved=state_save111();state_restore111(saved);check(hash111()==expected,"Continued pointer/chat/pending command changed on restore");
 check(g_ui->st.eud_command_buffers105[0].used==2&&g_ui->st.eud_chat_mode101[0]==(network?4:1),"Save lost continued input staging");
 g_campaign->eud105_dispatch_command_buffers105();check(!g_ui->st.eud_command_buffers105[0].used&&g_ui->current_action_state.selection[0].empty(),"Continued authored command did not execute real deselection");
 for(int result:{1,2,3,5}){
  state_restore111(saved);g_ui->st.players[0].victory_state=result;g_ui->st.eud_pointer105[0]={};g_ui->st.eud_chat_mode101[0]=0;g_ui->st.eud_chat_recipients105[0]=255;g_ui->st.eud_command_buffers105[0].used=0;
  g_ui->apply_commands(0,bytes.data(),bytes.size());check(eud_mouse105::empty(g_ui->st.eud_pointer105[0])&&!g_ui->st.eud_chat_mode101[0]&&g_ui->st.eud_chat_recipients105[0]==255,"Settled non4 result admitted pointer/chat input");
  g_ui->outgoing.clear();g_ui->cmd_eud_chat_mode101(network?2:1);if(network)g_ui->cmd_eud_chat_recipients105(4,5);check(g_ui->outgoing.empty(),"Settled non4 result queued editor input");
  check(!g_campaign->eud105_write_command_buffer105(0x654aa0,2,~0u)&&!g_ui->st.eud_command_buffers105[0].used,"Settled non4 result published commands");
  g_ui->st.eud_command_buffers105[0].used=2;reject111([]{g_campaign->eud105_dispatch_command_buffers105();},"Settled non4 result consumed staged commands");reject111([]{state_save111();},"Settled non4 result saved pending commands");g_ui->st.eud_command_buffers105[0].used=0;
  g_ui->st.eud_chat_mode101[0]=network?4:1;reject111([]{state_save111();},"Settled non4 result saved open editor");
 }
 state_restore111(saved);g_ui->player_dropped(0);check(g_ui->st.players[0].victory_state==1&&g_ui->st.players[0].controller==player_t::controller_user_left,"Continued player cannot drop");
 check(!g_ui->st.eud_chat_mode101[0]&&!g_ui->st.eud_pointer105[0].flags&&!g_ui->st.eud_command_buffers105[0].used,"Drop retained continued input state");
 std::cout<<"PASS continued pointer/chat/recipient/queue/save/drop and settled-result rejection network="<<network<<"\n";
}
static void current_player_result111(const std::string& dir,unsigned timing){
 load111((dir+"/triggerflow111-eud-cp1.scx").c_str(),timing);g_ui->st.trigger_timer=0;g_ui->process_triggers();
 check(g_ui->st.players[0].victory_state==2&&g_ui->st.players[1].victory_state==4,"EUD continued result ignored CurrentPlayer left by preceding node");
 check(g_campaign->deaths[0][15]==1,"CurrentPlayer result interrupted explicit-owner gameplay action");
 auto expected=hash111();auto saved=state_save111();state_restore111(saved);check(hash111()==expected,"Redirected continued result did not survive save");
 load111((dir+"/triggerflow111-eud-cp8.scx").c_str(),timing);g_ui->st.trigger_timer=0;
 reject111([]{g_ui->process_triggers();},"Out-of-range continued result overwrote another global or silently changed list owner");
 check(!g_ui->st.players[0].victory_state&&!g_ui->st.players[1].victory_state,"Unsupported CurrentPlayer committed a result");
 load111((dir+"/triggerflow111-eud-cp8.scx").c_str(),timing,false,1);g_ui->st.trigger_timer=0;g_ui->process_triggers();
 check(g_ui->st.eud95.recovered109==1&&!g_ui->st.players[0].victory_state&&!g_ui->st.players[1].victory_state,"Recovery did not narrowly skip unsupported continued result context");
 check(g_campaign->deaths[0][15]==1,"Recovery skipped subsequent supported explicit-player action");
 std::cout<<"PASS live CurrentPlayer continued result, saved state, bounded rejection/recovery timing="<<timing<<"\n";
}
static void blocked_eud111(const char* path,int blocked,unsigned timing){
 load111(path,timing);check(g_ui->game_st.eud_enabled95,"Blocked fixture bypassed EUD interpreter");
 std::vector<uint64_t> hashes;std::vector<uint8_t> saved;uint32_t node=0;
 for(int f=0;f<80;++f){native_step();hashes.push_back(hash111());if(f==4)node=g_campaign->eud95_read_bytes(g_ui->st.eud95.heads[0]+4,4);if(f>=4){
  check(g_ui->st.players[0].victory_state==4&&!g_ui->outcome,"EUD blocked result ended continued game");check(g_campaign->deaths[0][15]==1,"EUD yielded result repeated preceding action or ran following action");
  check(g_campaign->eud95_read_bytes(node+2407,1)==1&&(g_campaign->eud95_read_bytes(node+2376,4)&3)==3,"EUD yielded result lost resumed action cursor");
 }if(f==39)saved=save_game();}
 const auto expected=hash111();auto replay=native_replay::save();restore_game(saved);while(g_ui->st.current_frame<80)native_step();check(hash111()==expected&&g_campaign->deaths[0][15]==1,"EUD yielded result save continuation diverged");
 native_replay::open(replay.data(),replay.size());for(auto h:hashes){native_step();check(hash111()==h,"EUD yielded result exact replay diverged");}
 std::cout<<"PASS EUD blocked result="<<blocked<<" timing="<<timing<<" cursor/save/replay\n";
}
static void original111(const char* path,bool eud,unsigned timing){
 close_game();open_archive(3,path);int races[8]={1,1},controllers[8]={1,2};
 configured_init(640,480,0,races,controllers,2,true,false,false,nullptr,false,false,true,nullptr,nullptr,0,timing,24,0);
 check(g_ui->game_st.eud_enabled95==eud,"Fixture EUD detection differs");
 std::vector<uint64_t> hashes;std::vector<uint8_t> saved;
 for(int f=0;f<200;++f){native_step();hashes.push_back(hash111());if(f==39)saved=save_game();}
 check(g_ui->st.players[0].victory_state==4&&g_ui->st.players[1].victory_state==2&&!g_ui->outcome,"Original trigger failed continued-game settlement");
 check(g_campaign->deaths[0][15]>2&&g_campaign->deaths[1][15]==1,"Preserved original trigger did not continue alone");
 const auto expected=hash111();auto replay=native_replay::save();check(!replay.empty(),"Flag2 recording missing");
 restore_game(saved);while(g_ui->st.current_frame<200)native_step();check(hash111()==expected,"Original flag2 save continuation diverged");
 native_replay::open(replay.data(),replay.size());for(auto h:hashes){native_step();check(hash111()==h,"Original flag2 exact-frame replay diverged");}
 check(hash111()==expected,"Flag2 replay final state differs");
 std::cout<<"PASS original "<<(eud?"EUD":"ordinary")<<" flag2 timing="<<timing<<" frames=200 save+replay\n";
}
int main(int argc,char**argv){try{
 std::cout<<std::unitbuf;check(argc==3,"CORE FIXTURE_DIR required");std::string core=argv[1],dir=argv[2];
 open_archive(0,core+"/StarDat.mpq");open_archive(1,core+"/BrooDat.mpq");open_archive(2,core+"/patch_rt.mpq");
 direct111();counters();extremes();counts_and_hangars();properties();death_accounting();scheduling();
 for(bool eud:{false,true})for(unsigned timing:{1u,2u})original111((dir+"/triggerflow111-"+(eud?"eud":"ordinary")+".scx").c_str(),eud,timing);
 for(unsigned timing:{1u,2u})current_player_result111(dir,timing);
 for(bool network:{false,true})continued_inputs111((dir+"/triggerflow111-eud.scx").c_str(),network);
 for(int blocked:{2,56})for(unsigned timing:{1u,2u})blocked_eud111((dir+"/triggerflow111-eud-blocked"+std::to_string(blocked)+".scx").c_str(),blocked,timing);
 close_game();std::cout<<"RESULT {\"engineVersion\":111,\"passed\":true,\"checks\":"<<checks<<",\"exactReplayFrames\":1120,\"saveContinuationFrames\":800}\n";return 0;
}catch(const std::exception&e){std::cerr<<"FAIL "<<e.what()<<"\n";return 1;}}
