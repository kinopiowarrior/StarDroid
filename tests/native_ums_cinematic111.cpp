#define main retained_ums89_main
#include "native_ums_integration89.cpp"
#undef main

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

int main(int argc,char** argv){try{
 std::cout.setf(std::ios::unitbuf);need89(argc==3,"Usage: native-ums-cinematic111 DATA FIXTURES");core89(argv[1]);std::string dir=argv[2];
 guards111(dir);
 recorded_case111(dir+"/ums-cinematic111-skip.scx",true,true,false);
 recorded_case111(dir+"/ums-cinematic111-skip.scx",false,true,false);
 recorded_case111(dir+"/ums-cinematic111-locked.scx",true,false,false);
 recorded_case111(dir+"/ums-cinematic111-unlock.scx",true,true,false);
 recorded_case111(dir+"/ums-cinematic111-shared.scx",true,true,true);
 close_game();std::cout<<"RESULT {\"engineVersion\":"<<native_replay::ENGINE<<",\"passed\":true,\"checks\":"<<checks89<<",\"recordedFrames\":"<<recorded111<<",\"replayFrames\":"<<replayed111<<",\"saveContinuationFrames\":"<<continued111<<",\"actualEscapeHandler\":true,\"omittedInputControl\":true,\"lockedAndUnlocked\":true,\"multiplayerRejected\":true,\"sharedWaitIsolation\":true}\n";return 0;
 }catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
