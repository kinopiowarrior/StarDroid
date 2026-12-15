#define main triggers89_main
#include "native_ums_triggers89.cpp"
#undef main
static void tick_clock() { g_campaign->campaign_tick();g_ui->state_functions::next_frame(); }
static void paused_game_clock() {
    setup();g_campaign->use_map_settings=true;g_ui->st.current_frame=10;
    auto timer=act(14);timer.time_n=5;execute(timer);
    auto wait=act(4);wait.time_n=84;auto add=act(45,13,int(U::Terran_Civilian),1,8);
    add_trigger(1,{wait,add});g_ui->process_triggers();execute(act(5));
    check(g_campaign->units_paused,"Pause fixture did not pause");
    for(int i=0;i<10;++i){
        tick_clock();check(test(cond(12,0,0)),"Elapsed Time progressed during Pause Game");
        check(g_campaign->countdown_ms==5000,"Countdown progressed during Pause Game");
        check(g_campaign->scenario_paused_frames==i+1,"Paused frame accounting drifted");
    }
    check(g_campaign->deaths[1][int(U::Terran_Civilian)]==1,"Pause Game stopped trigger Wait progression");
    check(g_ui->st.current_frame==20,"Pause Game stopped action/replay frame clock");
    auto saved=save_game();execute(act(6));
    for(int i=1;i<=6;++i){
        tick_clock();check(test(cond(12,0,i<6?0:1)),"Resumed elapsed clock lost its partial second");
        check(g_campaign->countdown_ms==(i<6?5000:4000),"Resumed countdown lost its partial second");
    }
    g_campaign->scenario_paused_frames=0;restore_game(saved);
    check(g_campaign->scenario_paused_frames==10&&g_ui->st.current_frame==20&&g_campaign->units_paused,"Save/load lost paused clock state");
    check(test(cond(12,0,0))&&g_campaign->countdown_ms==5000,"Save/load changed elapsed/countdown timing");
    // Replay advances through the same clock hook while retaining its independent
    // command frame. This is also the path used by seeking/checkpoint catch-up.
    native_replay::active=true;native_replay::viewpoint=-1;native_replay::playing={};native_replay::playing.frames=100;
    for(int i=0;i<7;++i)native_replay::advance();
    check(g_ui->st.current_frame==27&&g_campaign->scenario_paused_frames==17,"Replay paused-frame accounting diverged");
    check(test(cond(12,0,0))&&g_campaign->countdown_ms==5000,"Replay advanced paused scenario clocks");
    execute(act(6));
    for(int i=0;i<6;++i)native_replay::advance();
    check(g_ui->st.current_frame==33&&test(cond(12,0,1))&&g_campaign->countdown_ms==4000,"Replay resume changed elapsed/countdown phase");
    native_replay::active=false;native_replay::playing={};
    execute(act(54));for(int i=0;i<16;++i)tick_clock();
    check(test(cond(12,0,2))&&g_campaign->countdown_ms==4000,"Pause Timer incorrectly paused elapsed time");
    execute(act(55));for(int i=0;i<16;++i)tick_clock();
    check(test(cond(12,0,3))&&g_campaign->countdown_ms==3000,"Unpause Timer did not restore normal phase");
    execute(act(5));auto clock_before=g_campaign->scenario_elapsed_seconds();auto countdown_before=g_campaign->countdown_ms;
    for(int i=0;i<33;++i)tick_clock();
    check(g_campaign->scenario_elapsed_seconds()==clock_before&&g_campaign->countdown_ms==countdown_before,"A second Pause Game lost accumulated offset");
    execute(act(6));for(int i=0;i<16;++i)tick_clock();
    check(g_campaign->scenario_elapsed_seconds()==clock_before+1&&g_campaign->countdown_ms==countdown_before-1000,"Multiple pauses changed clock rate");
    std::cout<<"PASS Pause Game elapsed/countdown phase, trigger Wait continuation, resume, repeated pauses, save/load and replay advancement\n";
}
int main(int argc,char** argv){try{
    std::cout.setf(std::ios::unitbuf);check(argc==2,"Usage: native-ums-clock89 CORE_MPQ_DIRECTORY");std::string p=argv[1];
    open_archive(0,p+"/STARDAT.MPQ");open_archive(1,p+"/BROODAT.MPQ");open_archive(2,p+"/patch_rt.mpq");
    counters();extremes();counts_and_hangars();properties();death_accounting();scheduling();paused_game_clock();close_game();
    std::cout<<"PASS "<<checks<<" UMS trigger/clock checks\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<"\n";return 1;}}
