// Production trigger execution, pause ownership and encoded cinematic flags.
#define main triggers89_main
#include "native_ums_triggers89.cpp"
#undef main
static uint64_t flow_hash92(){bool active=net_active;net_active=true;auto hash=net_hash();net_active=active;return hash;}
static void flow_tick92(){g_campaign->campaign_tick();g_ui->state_functions::next_frame();}
static void flow_setup92(bool network=false){setup();g_campaign->use_map_settings=true;g_campaign->network_scenario=network;}
static void pause_lifetime92(){
    flow_setup92();auto wait=act(4);wait.time_n=126;auto add=act(45,13,int(U::Terran_Civilian),1,8);
    add_trigger(0,{act(5),wait,add});add_trigger(1,{add});g_ui->process_triggers();
    check(g_campaign->units_paused&&g_ui->campaign_control_lock,"Pause did not freeze/lock the single-player game");
    check((g_ui->st.running_triggers[0][0].flags&0x20)!=0,"Pause ownership was not recorded on running trigger");
    check(g_campaign->deaths[1][int(U::Terran_Civilian)]==1,"Unrelated trigger did not complete during pause");
    check(g_campaign->deaths[0][int(U::Terran_Civilian)]==0,"Wait failed to hold paused trigger");
    auto saved=save_game();auto paused_hash=flow_hash92();
    for(int i=0;i<12;++i)flow_tick92();
    check(!g_campaign->units_paused&&!g_ui->campaign_control_lock,"Completed trigger left the game paused");
    check(!(g_ui->st.running_triggers[0][0].flags&0x20),"Completed trigger retained pause ownership");
    check(g_campaign->deaths[0][int(U::Terran_Civilian)]==1,"Paused trigger continuation did not execute");
    auto expected=flow_hash92();auto paused_frames=g_campaign->scenario_paused_frames;auto elapsed=g_campaign->scenario_elapsed_seconds();
    restore_game(saved);check(flow_hash92()==paused_hash,"Paused save/restore changed trigger state");
    for(int i=0;i<12;++i)flow_tick92();
    check(flow_hash92()==expected&&g_campaign->scenario_paused_frames==paused_frames&&g_campaign->scenario_elapsed_seconds()==elapsed,"Pause completion diverged after save/restore");
    restore_game(saved);native_replay::active=true;native_replay::viewpoint=-1;native_replay::playing={};native_replay::playing.frames=100;
    for(int i=0;i<12;++i)native_replay::advance();
    check(!g_campaign->units_paused&&g_campaign->deaths[0][int(U::Terran_Civilian)]==1,"Replay failed to finish paused trigger");
    check(g_campaign->scenario_paused_frames==paused_frames&&g_campaign->scenario_elapsed_seconds()==elapsed,"Replay pause clock differed from direct advancement");
    native_replay::active=false;native_replay::playing={};
    std::cout<<"PASS owning-trigger auto-unpause, unrelated trigger isolation, Wait, control lock, save continuation and replay clocks\n";
}
static void repeated_pause92(){
    flow_setup92();auto wait=act(4);wait.time_n=42;auto add=act(45,13,int(U::Terran_Civilian),1,8);
    add_trigger(0,{act(5),wait,act(6),act(5),wait,add,act(3)});
    for(int frame=0;frame<250;++frame){flow_tick92();auto& rt=g_ui->st.running_triggers[0][0];if(!(rt.flags&1))check(!g_campaign->units_paused&&!(rt.flags&0x20),"Preserved trigger retained a completed pause");}
    check(g_campaign->deaths[0][int(U::Terran_Civilian)]>=4,"Preserved paused trigger did not run repeatedly");
    // A trigger's second Pause must not reacquire a pause it already owns after
    // another trigger has explicitly unpaused the global game.
    flow_setup92();state_functions::execute_trigger_struct ets{};running_trigger one{},two{};
    check(g_ui->execute_trigger_action(ets,0,one,one.actions[0],act(5)),"Initial direct Pause failed");
    check(g_ui->execute_trigger_action(ets,0,two,two.actions[0],act(6)),"Independent Unpause failed");
    check((one.flags&0x20)&&!(two.flags&0x20)&&!g_campaign->units_paused,"Unpause cleared ownership on another trigger");
    check(g_ui->execute_trigger_action(ets,0,one,one.actions[1],act(5))&&!g_campaign->units_paused,"Repeated Pause was not ignored for its owning trigger");
    check(g_ui->execute_trigger_action(ets,0,one,one.actions[2],act(6)),"Owning Unpause failed");
    check(g_ui->execute_trigger_action(ets,0,one,one.actions[3],act(5))&&g_campaign->units_paused,"Explicit Unpause did not permit reacquisition");
    std::cout<<"PASS preserved pause loops, explicit unpause/re-pause and per-trigger ownership\n";
}
static void applicability92(){
    for(bool network:{false,true})for(int owner:{0,1,2}){
        flow_setup92(network);g_ui->st.players[1].controller=player_t::controller_computer_game;g_ui->st.players[2].controller=player_t::controller_neutral;
        g_campaign->my_player=2;g_campaign->scenario_view_player=2;
        auto wait=act(4);wait.time_n=126;add_trigger(owner,{act(5),wait});g_ui->process_triggers();
        bool allowed=!network&&owner==0;
        check(g_campaign->units_paused==allowed,"Pause applicability depends on viewer or wrong controller/network mode");
        check(bool(g_ui->st.running_triggers[owner][0].flags&0x20)==allowed,"Inapplicable Pause acquired trigger ownership");
        for(int i=0;i<10;++i)flow_tick92();check(!g_campaign->units_paused,"Inapplicable or completed trigger left a pause");
    }
    std::cout<<"PASS single-player human-only Pause independent of local viewer; multiplayer/computer/neutral no-op\n";
}
static void encoded_flags92(){
    flow_setup92();state_functions::execute_trigger_struct ets{};running_trigger rt{};rt.flags=0x10;
    g_campaign->events.clear();g_ui->st.trigger_waiting[0]=true;g_ui->st.trigger_wait_timers[0]=777;
    auto old_position=g_ui->screen_pos;auto old_alerts=g_ui->alerts.size();
    for(int kind:{4,5,7,8,9,10,28,29,30}){
        auto a=act(kind);a.time_n=500;a.string_index=1;a.sound_index=1;
        check(g_ui->execute_trigger_action(ets,0,rt,rt.actions[0],a),"Skipped presentation action waited");
        check(g_campaign->events.empty()&&!g_campaign->units_paused&&!g_campaign->scenario_speech_muted[0],"Skipped action still changed presentation");
        check(g_ui->st.trigger_waiting[0]&&g_ui->st.trigger_wait_timers[0]==777,"Skipped action altered unrelated Wait");
    }
    check(g_ui->screen_pos==old_position&&g_ui->alerts.size()==old_alerts,"Skipped Center View or Ping still ran");
    check(g_ui->execute_trigger_action(ets,0,rt,rt.actions[1],act(45,13,int(U::Terran_Civilian),7))&&g_campaign->deaths[0][int(U::Terran_Civilian)]==7,"Cinematic flag skipped gameplay action");
    check(g_ui->execute_trigger_action(ets,0,rt,rt.actions[2],act(58))&&(rt.flags&0x40),"Disable Debug Mode did not set wait-skip lock");
    check(g_ui->execute_trigger_action(ets,0,rt,rt.actions[3],act(59))&&!(rt.flags&0x40),"Enable Debug Mode did not clear wait-skip lock");
    g_ui->st.trigger_waiting[0]=false;g_ui->st.trigger_wait_timers[0]=0;
    trigger t{};t.actions[0]=act(58);t.actions[1]=act(3);rt={};rt.flags=0x10;g_ui->execute_trigger(ets,0,rt,t);
    check(rt.flags==4&&rt.current_action_index==0,"Preserved trigger failed to clear temporary skip/lock flags");
    // A saved map may contain a pause-ownership bit even without Pause action.
    t={};rt={};rt.flags=0x20;g_campaign->units_paused=true;g_ui->execute_trigger(ets,0,rt,t);
    check(!g_campaign->units_paused&&!(rt.flags&0x20),"Encoded pause flag did not unpause on completion");
    std::cout<<"PASS encoded0x10 presentation skipping, unaffected gameplay/shared Wait, actions58/59 and completion flag cleanup\n";
}
int main(int argc,char** argv){try{
    std::cout.setf(std::ios::unitbuf);check(argc==2,"Usage: native-ums-flow92 CORE_MPQ_DIRECTORY");std::string p=argv[1];
    open_archive(0,p+"/STARDAT.MPQ");open_archive(1,p+"/BROODAT.MPQ");open_archive(2,p+"/patch_rt.mpq");
    pause_lifetime92();repeated_pause92();applicability92();encoded_flags92();scheduling();close_game();
    std::cout<<"PASS "<<checks<<" UMS flow92 checks\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<"\n";return 1;}}
