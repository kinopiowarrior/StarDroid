#define main center111_retained_main89
#include "native_ums_integration89.cpp"
#undef main

static unsigned frames111=0,replay_frames111=0,continuation111=0;
static void open_center111(const std::string& path,bool network=false) {
 close_game();open_archive(3,path);int races[8]={1,1,1,1,1,1,1,1},controllers[8]={1,network?1:0,0,0,0,0,2,0};
 configured_init(640,480,0,races,controllers,0,true,false,network,nullptr,false,false,true);
 need89(!g_ui->game_st.eud_enabled95,"Center fixture unexpectedly uses EUD");
 // A stable canonical starting camera, with the corresponding local projection.
 // This changes presentation only; canonical initial state is already zero.
 g_campaign->eud95_project_camera95(0);
}
static void tick_center111() {
 if(native_replay::is_active()||!net_active)native_step();
 else {if(g_ui->st.current_frame%native_network_turn_frames97==0){std::array<std::vector<uint8_t>,8> input;input[0].assign(g_ui->outgoing.begin(),g_ui->outgoing.end());g_ui->outgoing.clear();net_apply_all(input);}net_step();}
}
static std::vector<uint8_t> center_world111() {
 auto out=world_bytes89();native_save::Codec c(false,out,g_ui->st);auto& a=*g_campaign;
 c.fields(a.scenario_center_active111,a.scenario_center_pending111,a.scenario_center_owner111,a.scenario_center_target111,a.scenario_center_accel111,a.scenario_center_phase111);return out;
}
static void malformed_center111(const std::vector<uint8_t>& saved) {
 const auto before=center_world111();
 const bool waiting=g_ui->st.trigger_waiting[0];g_ui->st.trigger_waiting[0]=false;
 need89(!g_campaign->scenario_center_valid111(),"Orphan pending scroll passed save validation");g_ui->st.trigger_waiting[0]=waiting;
 auto& active=g_ui->st.running_triggers[0][0];const int flags=active.flags;active.flags|=8;
 need89(!g_campaign->scenario_center_valid111(),"Retired action passed save validation");active.flags=flags;
 // The schema20 camera block is the final seven64-bit scalars before checksum.
 for(const auto& item:std::array<std::pair<size_t,uint64_t>,4>{{{0,0},{2,8},{5,7},{6,10}}}){
  auto bad=saved;const size_t at=bad.size()-8-56+item.first*8;
  for(unsigned n=0;n<8;++n)bad[at+n]=uint8_t(item.second>>(n*8));
  const uint64_t checksum=native_save::hash_bytes(bad.data(),bad.size()-8);
  for(unsigned n=0;n<8;++n)bad[bad.size()-8+n]=uint8_t(checksum>>(n*8));
  bool rejected=false;try{restore_game(bad);}catch(const std::exception&){rejected=true;}
  need89(rejected&&center_world111()==before,"Malformed camera state replaced the live world");
 }
}
static void authored_center111(const std::string& path,bool render_variants) {
 open_center111(path);if(render_variants)g_ui->center_on({900,700});std::vector<uint64_t> hashes;std::vector<xy> positions;
 std::vector<uint8_t> saved,saved_world,final_world,replay;
 const xy first=g_campaign->scenario_center_destination111({1900,1900}),last=g_campaign->scenario_center_destination111({400,400});
 need89(first==xy(1400,1640)&&last==xy(80,200),"Classic camera target bounds/alignment changed");
 int first_done=-1;bool observed_progress=false;
 for(int frame=0;frame<48;++frame){
  if(render_variants&&frame==4){openbw_resize(960,600);g_campaign->eud95_note_camera95();}
  if(render_variants){const auto before=sync89();for(int n=0;n<3;++n)openbw_render(frame*42+n*3);need89(sync89()==before,"Render cadence changed camera completion state");}
  tick_center111();++frames111;hashes.push_back(sync89());positions.push_back(g_ui->st.eud_cameras95[0]);
  if(frame==1)need89(g_campaign->scenario_center_active111&&g_ui->st.trigger_waiting[0]&&g_ui->st.trigger_wait_timers[0]==-1&&g_campaign->deaths[0][222]==0,"CenterView did not own an indefinite Wait");
  if(frame>1&&g_campaign->deaths[0][222]==0){need89(g_campaign->scenario_center_active111,"Camera lock ended before its action resumed");if(positions.back()!=xy()&&positions.back()!=first)observed_progress=true;}
  if(g_campaign->deaths[0][222]&&first_done<0)first_done=frame;
  if(frame==2&&!render_variants)need89(positions.back()==xy(104,104),"First four retail curve steps differ");
  if(frame==2){saved=save_game();saved_world=center_world111();malformed_center111(saved);}
 }
 need89(observed_progress&&first_done>2&&first_done<40,"Authored scroll never progressed/completed");
 need89(g_campaign->deaths[0][222]==1&&g_campaign->deaths[0][223]==1&&!g_campaign->scenario_center_active111&&positions.back()==last,"Sequential CenterView actions lost completion/target");
 need89(g_ui->st.trigger_waiting[6]&&g_campaign->deaths[6][225]==0,"CenterView altered another owner's Wait");
 final_world=center_world111();replay=native_replay::save();if(render_variants){auto parsed=native_replay::parse(replay.data(),replay.size());need89(parsed.actions.size()>=11&&parsed.actions[6]==207,"Initial manual camera pan missing from recorded replay");}restore_game(saved);need89(center_world111()==saved_world,"Active scroll save state did not restore");
 while(g_ui->st.current_frame<48){int frame=g_ui->st.current_frame;tick_center111();++continuation111;need89(sync89()==hashes[frame]&&g_ui->st.eud_cameras95[0]==positions[frame],"Active scroll save continuation diverged");}
 need89(center_world111()==final_world,"Final scroll world differs after continuation");
 open_center111(path);native_replay::open(replay.data(),replay.size());openbw_resize(800,640);
 for(int frame=0;frame<48;++frame){tick_center111();++replay_frames111;need89(sync89()==hashes[frame]&&g_ui->st.eud_cameras95[0]==positions[frame],"Recorded scroll replay diverged with another viewport");}
 need89(center_world111()==final_world,"Final replay camera world differs");
}
static void center_guards111(const std::string& folder) {
 open_center111(folder+"/ums-center111-paused.scx");tick_center111();tick_center111();need89(g_campaign->deaths[0][222]==1&&!g_campaign->scenario_center_active111,"Paused CenterView did not remain a no-op");
 open_center111(folder+"/ums-center111-main.scx",true);tick_center111();tick_center111();need89(g_campaign->deaths[0][222]==1&&g_campaign->deaths[0][223]==1&&!g_campaign->scenario_center_active111,"Multiplayer CenterView unexpectedly blocked");
 open_center111(folder+"/ums-center111-shared.scx");tick_center111();tick_center111();need89(!g_campaign->scenario_center_active111&&g_ui->st.trigger_wait_timers[0]==126,"CenterView stole a prior shared Wait");
 for(int n=0;n<48;++n)tick_center111();need89(g_campaign->deaths[0][224]==1&&g_campaign->deaths[0][222]==1,"Shared Wait failed to release CenterView");
 open_center111(folder+"/ums-center111-main.scx");state_functions::execute_trigger_struct ets{};running_trigger rt{};trigger::action a{};a.type=10;a.location=0x10002;
 need89(!g_ui->execute_trigger_action(ets,0,rt,rt.actions[0],a)&&g_campaign->scenario_center_target111==g_campaign->scenario_center_destination111({1900,1900}),"Classic low-byte location operand lost CenterView");
 g_campaign->scenario_stop_center_view111(0);g_ui->st.trigger_waiting[0]=false;g_ui->st.trigger_wait_timers[0]=0;rt={};a.location=0x100;
 need89(g_ui->execute_trigger_action(ets,0,rt,rt.actions[0],a)&&!g_campaign->scenario_center_active111,"Zero low-byte location started scrolling");
 a.location=2;need89(g_ui->execute_trigger_action(ets,6,rt,rt.actions[0],a)&&!g_campaign->scenario_center_active111,"Computer trigger started a local scroll");
 // Escape clears an active scroll if another trigger pauses during it.
 open_center111(folder+"/ums-center111-main.scx");tick_center111();tick_center111();g_campaign->units_paused=true;
 need89(g_ui->action_cinematic_skip111(0)&&!g_campaign->scenario_center_active111&&!g_ui->st.trigger_waiting[0],"Cinematic skip retained active camera lock");
 // Retiring an owner/action must not leave an input lock or indefinite Wait.
 open_center111(folder+"/ums-center111-main.scx");tick_center111();tick_center111();
 g_ui->clear_player_triggers(0);need89(!g_campaign->scenario_center_active111&&!g_ui->st.trigger_waiting[0],"Retired player kept camera lock");
 open_center111(folder+"/ums-center111-main.scx");tick_center111();tick_center111();
 g_ui->st.players[0].controller=player_t::controller_computer_game;g_campaign->scenario_tick_center_view111();
 need89(!g_campaign->scenario_center_active111&&!g_ui->st.trigger_waiting[0],"Changed owner retained camera lock");
 open_center111(folder+"/ums-center111-main.scx");tick_center111();tick_center111();
 g_campaign->units_paused=true;g_ui->st.trigger_timer=0;tick_center111();
 need89(!g_campaign->scenario_center_active111&&!g_ui->st.trigger_waiting[0]&&g_campaign->deaths[0][223]==1,"Paused resumed action retained camera lock");
 g_campaign->units_paused=false;tick_center111();need89(!g_campaign->scenario_center_active111,"Unpause revived retired scroll");
 // Manual camera input must be recorded for ordinary solo UMS; a resized
 // presentation baseline alone must not generate a gameplay camera packet.
 open_center111(folder+"/ums-center111-main.scx");g_ui->center_on({900,700});collect_eud_camera95();
 need89(!g_ui->outgoing.empty(),"Ordinary solo camera pan was not recorded");
 const auto commands=g_ui->outgoing;g_ui->outgoing.clear();g_ui->apply_commands(0,commands.data(),commands.size());
 need89(g_ui->st.eud_cameras95[0]!=xy(),"Ordinary camera207 input remained inert");
 openbw_resize(960,600);g_campaign->eud95_note_camera95();collect_eud_camera95();need89(g_ui->outgoing.empty(),"Resizing generated a canonical camera pan");
}
int main(int argc,char**argv){try{
 std::cout<<std::unitbuf;need89(argc==3,"Usage: native-ums-center111 DATA FIXTURES");core89(argv[1]);const std::string folder=argv[2];
 center_guards111(folder);authored_center111(folder+"/ums-center111-main.scx",false);authored_center111(folder+"/ums-center111-main.scx",true);
 close_game();std::cout<<"RESULT {\"engineVersion\":"<<native_replay::ENGINE<<",\"passed\":true,\"checks\":"<<checks89<<",\"recordedFrames\":"<<frames111<<",\"replayFrames\":"<<replay_frames111<<",\"saveContinuationFrames\":"<<continuation111<<",\"renderIndependent\":true,\"multiplayerInstant\":true,\"pausedNoOp\":true,\"sharedWaitIsolation\":true}\n";return 0;
 }catch(const std::exception&e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
