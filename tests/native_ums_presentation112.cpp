#define main center111_retained_main89
#include "native_ums_integration89.cpp"
#undef main

static unsigned frames111=0,replay_frames111=0,continuation111=0;
static void open_center111(const std::string& path,bool network=false) {
 close_game();open_archive(3,path);int races[8]={1,1,1,1,1,1,1,1},controllers[8]={1,network?1:0,0,0,0,0,2,0};
 configured_init(640,480,0,races,controllers,0,true,false,network,nullptr,false,false,true);
 need89(g_ui->game_st.eud_enabled95==(path.find("eud-presentation112")!=std::string::npos),"Center fixture EUD mode differs");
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
 c.fields(a.scenario_center_active111,a.scenario_center_pending111,a.scenario_center_owner111,a.scenario_center_target111,a.scenario_center_accel111,a.scenario_center_phase111,a.scenario_center_node112,a.scenario_center_list_owner112,a.scenario_center_action112);return out;
}
static void malformed_center111(const std::vector<uint8_t>& saved) {
 const auto before=center_world111();auto& c=*g_campaign;
 const bool waiting=g_ui->st.trigger_waiting[0];g_ui->st.trigger_waiting[0]=false;
 need89(!c.scenario_center_valid111(),"Orphan pending scroll passed save validation");g_ui->st.trigger_waiting[0]=waiting;
 std::vector<uint8_t> marker;native_save::Codec codec(false,marker,g_ui->st);
 codec.fields(c.scenario_center_active111,c.scenario_center_pending111,c.scenario_center_owner111,c.scenario_center_target111,c.scenario_center_accel111,c.scenario_center_phase111,c.scenario_center_node112,c.scenario_center_list_owner112,c.scenario_center_action112);
 auto found=std::search(saved.begin(),saved.end()-8,marker.begin(),marker.end());need89(found!=saved.end()-8,"Saved camera block missing");const size_t offset=found-saved.begin();
 const std::vector<std::pair<size_t,uint64_t>> mutations={{0,0},{2,8},{5,7},{6,10},{7,1},{8,8},{9,64}};
 for(const auto& item:mutations){
  auto bad=saved;const size_t at=offset+item.first*8;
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
static void eud_center_live112(const std::string& path) {
 for(int mutation=0;mutation<8;++mutation){
  open_center111(path);tick_center111();tick_center111();auto& c=*g_campaign;
  need89(c.scenario_center_active111&&c.scenario_center_node112,"EUD CenterView did not bind a live node");
  const uint32_t node=c.scenario_center_node112,at=node+328+32*c.scenario_center_action112;
  const int other=c.st.trigger_wait_timers[6];
  if(mutation==0)c.eud95_write(c.st.eud95.heads[0]+4,c.eud95_read_bytes(node+4,4));
  if(mutation==1)c.eud95_write_bytes(at+26,9,1);
  if(mutation==2)c.eud95_write_bytes(at,3,4);
  if(mutation==3)c.eud95_write(node+2376,8,8);
  if(mutation==4)c.eud95_write_bytes(node+2407,1,1);
  if(mutation==5)c.eud95_write_bytes(at+28,3,1);
  if(mutation>=6){
   // Rewrite the live preceding node, not an out-of-band CP variable that
   // resets at each owner pass. The same suspended action resumes as P7.
   c.eud95_write(c.st.eud95.heads[0]+328+20,6);
   if(mutation==7){
    // The predecessor replaces CenterView with a pending Wait in the SAME
    // pass that changes CP. Do not steal the replacement's live pending bit.
    const uint32_t write=c.st.eud95.heads[0]+328+32;
    c.eud95_write(write+16,(at+24-0x58a364u)/4);c.eud95_write(write+20,4u<<16);
    c.eud95_write(write+24,(45u<<16)|(7u<<24));c.eud95_write(write+28,0);
   }
   state_functions::execute_trigger_struct ets{};c.scenario_eud_triggers95(0,ets);
   if(mutation==7)need89((c.eud95_read_bytes(at+28,1)&1)!=0,"CP change cleared replacement Wait pending flag");
  }else c.scenario_tick_center_view111();
  need89(!c.scenario_center_active111&&!c.st.trigger_waiting[0]&&c.st.trigger_wait_timers[0]==0,"Live node mutation retained the old camera callback");
  need89(c.st.trigger_wait_timers[6]==other,"Live node cancellation changed another owner's Wait");
  need89(c.scenario_center_valid111(),"Canceled live binding is not canonical idle state");
 }
 // EUD current/previous origins remain distinct while an authored scroll is
 // suspended. Its next deterministic step begins from the committed origin.
 open_center111(path);tick_center111();tick_center111();
 {
  auto& c=*g_campaign;c.eud105_begin_camera105(0);
  c.eud95_write(0x62848c,320);c.eud95_write(0x6284a8,400);
  need89(c.eud95_read(0x628448)==0&&c.eud95_read(0x628470)==0
      &&c.eud95_read(0x62848c)==320&&c.eud95_read(0x6284a8)==400,"Active scroll aliased current/previous camera origins");
  c.eud95_finish_camera95(0);need89(c.st.eud_cameras95[0]==xy(320,400),"Active scroll lost a committed EUD camera write");
  c.scenario_tick_center_view111();need89(c.st.eud_cameras95[0]==xy(424,504),"Scroll did not continue from committed EUD origin");
  need89(c.eud95_read(0x628448)==424&&c.eud95_read(0x62848c)==424&&c.eud95_read(0x628470)==504&&c.eud95_read(0x6284a8)==504,"Scroll step failed to converge canonical camera ABI");
  c.eud105_begin_camera105(0);c.eud95_write(0x62848c,3003);c.eud95_write(0x6284a8,405);c.eud95_finish_camera95(0);
  need89(c.scenario_center_valid111(),"Legal unaligned out-of-map EUD origin rejected by active scroll");
  auto saved=save_game();const auto expected=center_world111();restore_game(saved);
  need89(center_world111()==expected,"Raw out-of-map active-scroll origin failed saved restore");
  g_campaign->scenario_tick_center_view111();
  need89(g_campaign->st.eud_cameras95[0]==xy(2755,653)&&g_campaign->scenario_center_valid111(),"Active scroll clamped or rejected the raw EUD origin");
 }
 // Relocate a live node into writable STR payload, leaving its old CHK copy
 // disabled. Completion and validation must use its actual linked address.
 open_center111(path);g_campaign->eud95_initialize();auto& c=*g_campaign;
 const uint32_t old=c.eud95_read_bytes(c.st.eud95.heads[0]+4,4),node=c.eud95_string_base+256;
 std::vector<uint8_t> bytes(2408);std::copy_n(c.eud95_blob(old,2408),2408,bytes.begin());
 c.st.eud95.strings.resize(256+2408);std::copy(bytes.begin(),bytes.end(),c.st.eud95.strings.begin()+256);
 c.st.eud95.memory_hash=eud95_blob_hash95(c.st.eud95.strings,c.eud95_string_base)^eud95_blob_hash95(c.st.eud95.triggers,c.eud95_trigger_base);
 c.eud95_write(c.st.eud95.heads[0]+4,node);c.eud95_write(old+2376,8,8);
 tick_center111();tick_center111();need89(c.scenario_center_node112==node&&c.scenario_center_valid111(),"Relocated STR camera node was not bound");
 auto saved=save_game();const auto expected=center_world111();restore_game(saved);need89(center_world111()==expected,"STR node binding failed to restore");
 for(int n=0;n<60;++n)tick_center111();need89(g_campaign->deaths[0][222]==1&&g_campaign->deaths[0][223]==1&&!g_campaign->scenario_center_active111,"Relocated STR camera node did not complete");
}
static void eud_cinematic112(const std::string& path,bool locked) {
 open_center111(path);for(int n=0;n<10;++n)tick_center111();
 {auto& c=*g_campaign;const auto node=c.eud95_read_bytes(c.st.eud95.heads[0]+4,4);
  c.eud95_write(node+4,node);const auto cyclic=center_world111();
  need89(!value_query(62,0)&&!c.action_cinematic_skip111(0)&&center_world111()==cyclic,"Cyclic live list was partially skipped");
  c.eud95_write(node+4,0x1234);const auto unreadable=center_world111();
  need89(!value_query(62,0)&&!c.action_cinematic_skip111(0)&&center_world111()==unreadable,"Unreadable live list changed simulation during eligibility");}
 open_center111(path);std::vector<uint64_t> hashes;std::vector<uint8_t> saved,saved_world,replay,final_world;
 for(int f=0;f<64;++f){
  if(f==10){auto& c=*g_campaign;const uint32_t node=c.eud95_read_bytes(c.st.eud95.heads[0]+4,4);
   const auto before=center_world111();need89(bool(value_query(62,0))==!locked,"Live EUD Escape availability differs");need89(center_world111()==before,"Escape availability mutated EUD world");
   c.presentation_mission=301;need89(!value_query(62,0),"EUD expansion campaign ignored retail skip restriction");c.presentation_mission=0;
   native_window::event_t e{};e.type=native_window::event_t::type_key_down;e.scancode=41;e.sym=27;g_ui->handle_game_input(e);
   need89((!g_ui->outgoing.empty())==!locked,"Actual EUD Escape handler did not respect live flags");
  }
  tick_center111();hashes.push_back(sync89());
  if(f==9){saved=save_game();saved_world=center_world111();}
 }
 need89((g_campaign->deaths[0][222]==1)==!locked,"EUD cinematic skip lost gameplay continuation");
 need89(g_campaign->units_paused==locked,"EUD cinematic skip retained/released wrong pause");
 need89(g_ui->st.trigger_waiting[6],"EUD Escape released independent owner wait");
 final_world=center_world111();replay=native_replay::save();restore_game(saved);need89(center_world111()==saved_world,"EUD cinematic save restore differs");
 while(g_ui->st.current_frame<64){const int f=g_ui->st.current_frame;
  if(f==10&&!locked){native_window::event_t e{};e.type=native_window::event_t::type_key_down;e.scancode=41;e.sym=27;g_ui->handle_game_input(e);}
  tick_center111();need89(sync89()==hashes[f],"EUD cinematic saved continuation differs");
 }
 need89(center_world111()==final_world,"EUD cinematic final save world differs");
 open_center111(path);native_replay::open(replay.data(),replay.size());for(int f=0;f<64;++f){tick_center111();need89(sync89()==hashes[f],"Recorded live EUD cinematic replay diverged");}
 need89(center_world111()==final_world,"EUD cinematic final replay world differs");
}
static unsigned recorded111=0,replayed111=0,continued111=0;
static void open111(const std::string& path,bool network=false){
 close_game();open_archive(3,path);int races[8]{0,0,0,0,0,0,0,0};int players[8]{1,network?1:0,0,0,0,0,2,0};
 configured_init(640,480,0,races,players,0,true,false,network,nullptr,false,false,true);
 need89(!g_ui->game_st.eud_enabled95,"Ordinary cinematic fixture unexpectedly enables EUD");
}
static void tick111(){
 if(native_replay::is_active()||!net_active)native_step();
 else {if(g_ui->st.current_frame%bwgame::native_network_turn_frames97==0){std::array<std::vector<uint8_t>,8> input;input[0].assign(g_ui->outgoing.begin(),g_ui->outgoing.end());g_ui->outgoing.clear();net_apply_all(input);}net_step();}
}
static void escape111(){native_window::event_t e{};e.type=native_window::event_t::type_key_down;e.scancode=41;e.sym=27;need89(g_ui->handle_game_input(e),"Actual Escape handler did not consume key");}
static bool queued216(){return g_ui->outgoing.size()==3&&g_ui->outgoing[0]==1&&g_ui->outgoing[1]==0&&g_ui->outgoing[2]==216;}

static void recorded_case111(const std::string& path,bool press,bool unlocked,bool shared){
 open111(path);std::vector<uint64_t> hashes;std::vector<uint8_t> saved,saved_world,final_world,replay;
 const int initial=count89(UnitTypes::Terran_Marine,0);bool saw_event=false;
 for(int frame=0;frame<120;++frame){
  if(frame==20){
   need89(g_campaign->units_paused&&g_ui->campaign_control_lock,"Authored Pause did not lock cinematic");
   need89(bool(value_query(62,0))==unlocked,"Back availability does not match authored skip lock");
   if(press){
    auto apm=g_ui->apm[0].current_apm;escape111();need89(queued216()==unlocked,"Escape did not emit expected bounded command216");
    need89(g_ui->apm[0].current_apm==apm,"Cinematic key changed APM");
   }
  }
  tick111();++recorded111;hashes.push_back(sync89());
  if(frame==20&&press&&unlocked){int actions=0;for(auto n:g_ui->apm[0].history)actions+=n;need89(actions==0,"Applied cinematic command was counted in APM");need89(g_ui->st.running_triggers[0][0].flags&0x10,"Skip bit was not retained for next trigger pass");}
  if(frame==21&&press&&unlocked){
   need89(g_campaign->deaths[0][222]==1,"Skip did not resume gameplay actions promptly");
   need89(count89(UnitTypes::Terran_Marine,0)==initial+1,"Skip lost authored Create Unit action");
   need89(!g_campaign->units_paused,"Completed skipped trigger did not release pause");
   need89(g_campaign->events.find("216\t")!=std::string::npos,"Native skip did not emit dialogue cancellation");
   need89(g_campaign->events.find("9\t8\t")==std::string::npos,"Skipped future DisplayText still ran");
   need89(!(g_ui->st.running_triggers[0][0].flags&0x51),"Preserved completion retained temporary skip flags");
   if(shared)need89((g_ui->st.running_triggers[0][1].flags&0x40)&&!(g_ui->st.running_triggers[0][1].flags&0x10),"Skip marked a locked sibling trigger");
   saw_event=true;
  }
  if(frame==20){saved=save_game();saved_world=world_bytes89();}
 }
 need89((g_campaign->deaths[0][222]==1)==(press&&unlocked),"Omitted/locked Escape changed cinematic completion");
 need89(g_campaign->deaths[6][225]==0&&g_ui->st.trigger_waiting[6],"Escape altered another player's wait");
 if(press&&unlocked&&!shared)need89(g_campaign->deaths[0][224]==1,"Idle trigger did not execute normally after skip");
 if(shared)need89(g_campaign->deaths[0][223]==0&&g_campaign->deaths[0][224]==0,"Locked/shared wait was bypassed");
 need89(saw_event==(press&&unlocked),"Cinematic cancellation event expectation differs");
 final_world=world_bytes89();replay=native_replay::save();
 if(press&&unlocked){
  auto parsed=native_replay::parse(replay.data(),replay.size());
  for(int mutation=0;mutation<3;++mutation){auto bad=parsed;if(mutation==0)bad.rules.network=true;else if(mutation==1)bad.controllers[0]=player_t::controller_computer_game;else bad.rules.present=false;
   bool rejected=false;try{native_replay::validate_actions(bad);}catch(const std::exception& e){rejected=std::string(e.what()).find(mutation==2?"footer":"Cinematic skip")!=std::string::npos;}need89(rejected,"Replay validation admitted invalid cinematic command context");
  }
 }
 restore_game(saved);compare_world89(saved_world,"Cinematic save restored different world");
 while(g_ui->st.current_frame<120){int f=g_ui->st.current_frame;tick111();++continued111;need89(sync89()==hashes[f],"Cinematic save continuation diverged");}
 compare_world89(final_world,"Cinematic final save continuation differs");
 open111(path);native_replay::open(replay.data(),replay.size());
 for(int f=0;f<120;++f){
  if(f==20){escape111();need89(g_ui->outgoing.empty()&&!value_query(62,0),"Replay viewer could emit cinematic skip");}
  tick111();++replayed111;need89(sync89()==hashes[f],"Recorded cinematic skip replay diverged");
 }
 compare_world89(final_world,"Cinematic replay final world differs");
}

static void guards111(const std::string& folder){
 const auto skip=folder+"/ums-cinematic111-skip.scx";
 open111(skip);for(int i=0;i<20;++i)tick111();
 escape111();auto queued=save_game();auto queued_world=world_bytes89();restore_game(queued);compare_world89(queued_world,"Pending Escape save changed world");need89(queued216(),"Pending recorded Escape was lost from save");tick111();tick111();need89(g_campaign->deaths[0][222]==1,"Restored queued Escape did not resume gameplay");
 open111(skip);for(int i=0;i<20;++i)tick111();
 g_campaign->presentation_mission=301;need89(!value_query(62,0)&&!g_ui->action_cinematic_skip111(0),"Built-in expansion campaign ignored retail skip guard");
 g_campaign->presentation_mission=210;need89(value_query(62,0),"Base campaign was excluded from skip");g_campaign->presentation_mission=0;
 const auto world=world_bytes89();const int other_wait=g_ui->st.trigger_wait_timers[6];
 for(int mode=0;mode<3;++mode){
  if(mode==0)g_ui->targeting=true;else if(mode==1)g_ui->menu=1;else g_ui->pending_build=g_ui->get_unit_type(UnitTypes::Terran_Supply_Depot);
  escape111();need89(!g_ui->pending_build&&!g_ui->targeting&&!g_ui->menu&&g_ui->outgoing.empty(),"Pending target/build/menu lost Escape precedence");
  compare_world89(world,"Local Escape cancellation mutated paused world");
 }
 g_ui->paused=true;escape111();need89(g_ui->outgoing.empty(),"Menu pause permitted skip input");g_ui->paused=false;
 need89(!g_ui->action_cinematic_skip111(-1)&&!g_ui->action_cinematic_skip111(6),"Inactive/computer owner accepted cinematic skip");
 need89(g_ui->st.trigger_wait_timers[6]==other_wait,"Invalid owner altered independent wait");
 const uint8_t illegal[]{1,0,216};bool rejected=false;try{net_validate(illegal,sizeof(illegal));}catch(const std::exception&){rejected=true;}need89(rejected,"Network command validation accepted local cinematic skip");
 open111(skip,true);for(int i=0;i<20;++i)tick111();escape111();need89(!g_campaign->units_paused&&g_ui->outgoing.empty()&&!value_query(62,0),"Multiplayer key skipped a trigger");
 open111(folder+"/ums-cinematic111-unpaused.scx");for(int i=0;i<20;++i)tick111();escape111();need89(g_ui->outgoing.empty()&&!value_query(62,0)&&g_campaign->deaths[0][222]==0,"Unpaused wait was accelerated by Escape");
 open111(folder+"/ums-cinematic111-locked.scx");for(int i=0;i<20;++i)tick111();auto unchanged=world_bytes89();need89(!g_ui->action_cinematic_skip111(0),"Disable Debug Mode allowed skip");compare_world89(unchanged,"Locked-only skip changed shared Wait");
 open111(skip);for(int i=0;i<20;++i)tick111();need89(value_query(62,0),"Unlocked ordinary control lacks skip");
 auto& game=const_cast<game_state&>(g_ui->game_st);game.eud_enabled95=true;need89(!value_query(62,0)&&!g_ui->action_cinematic_skip111(0),"EUD VM used unrelated classic trigger flags");game.eud_enabled95=false;
}

int main(int argc,char**argv){try{
 std::cout<<std::unitbuf;need89(argc==3,"Usage: native-ums-presentation112 DATA FIXTURES");core89(argv[1]);const std::string folder=argv[2];
 center_guards111(folder);authored_center111(folder+"/ums-center111-main.scx",false);authored_center111(folder+"/ums-center111-main.scx",true);
 guards111(folder);recorded_case111(folder+"/ums-cinematic111-skip.scx",true,true,false);recorded_case111(folder+"/ums-cinematic111-skip.scx",false,true,false);recorded_case111(folder+"/ums-cinematic111-locked.scx",true,false,false);recorded_case111(folder+"/ums-cinematic111-unlock.scx",true,true,false);recorded_case111(folder+"/ums-cinematic111-shared.scx",true,true,true);
 authored_center111(folder+"/eud-presentation112-center.scx",false);authored_center111(folder+"/eud-presentation112-center.scx",true);eud_center_live112(folder+"/eud-presentation112-center.scx");
 eud_cinematic112(folder+"/eud-presentation112-cinematic.scx",false);eud_cinematic112(folder+"/eud-presentation112-cinematic-locked.scx",true);
 close_game();std::cout<<"RESULT {\"engineVersion\":"<<native_replay::ENGINE<<",\"passed\":true,\"checks\":"<<checks89<<",\"recordedFrames\":"<<frames111+recorded111<<",\"replayFrames\":"<<replay_frames111+replayed111<<",\"saveContinuationFrames\":"<<continuation111+continued111<<",\"liveEudBindings\":true,\"mutationCancellation\":true,\"malformedSaveRejection\":true,\"actualEscapeHandler\":true}\n";return 0;
 }catch(const std::exception&e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
