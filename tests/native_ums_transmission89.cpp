#define main triggers89_main
#include "native_ums_triggers89.cpp"
#undef main
static void transmission_waits() {
    setup();g_campaign->use_map_settings=true;
    auto transmission=act(7,13,int(U::Terran_Marine),600,8);transmission.time_n=1400;
    state_functions::execute_trigger_struct ets{};running_trigger rt{};
    for(int controller:{player_t::controller_computer_game,player_t::controller_neutral,player_t::controller_inactive}) {
        g_ui->st.players[1].controller=controller;g_ui->st.trigger_waiting[1]=true;g_ui->st.trigger_wait_timers[1]=12345;
        check(g_ui->execute_trigger_action(ets,1,rt,rt.actions[0],transmission),"Ignored nonhuman transmission blocked behind existing Wait");
        check(g_ui->st.trigger_waiting[1]&&g_ui->st.trigger_wait_timers[1]==12345&&rt.actions[0].flags==0,"Ignored transmission altered another Wait");
    }
    g_ui->st.players[1].controller=player_t::controller_occupied;transmission.location=0;
    check(g_ui->execute_trigger_action(ets,1,rt,rt.actions[0],transmission),"Location-zero transmission blocked behind existing Wait");
    check(g_ui->st.trigger_wait_timers[1]==12345&&rt.actions[0].flags==0,"Location-zero transmission consumed another Wait");
    transmission.location=1;
    check(!g_ui->execute_trigger_action(ets,1,rt,rt.actions[0],transmission),"Applicable transmission bypassed existing Wait");
    g_ui->st.trigger_waiting[1]=false;g_ui->st.trigger_wait_timers[1]=0;
    check(!g_ui->execute_trigger_action(ets,1,rt,rt.actions[0],transmission),"Applicable transmission did not wait");
    check(g_ui->st.trigger_waiting[1]&&g_ui->st.trigger_wait_timers[1]==2000&&(rt.actions[0].flags&1),"Transmission wait lost editor WAV duration");
    g_campaign->use_map_settings=false;g_ui->st.players[1].controller=player_t::controller_computer_game;
    check(!g_campaign->scenario_transmission_applicable(1,transmission),"Campaign computer transmission was accepted");
    const_cast<game_state&>(g_ui->game_st).retail_parity222=false;
    check(g_campaign->scenario_transmission_applicable(1,transmission),"Legacy campaign replay changed");
    setup();g_campaign->use_map_settings=true;g_ui->st.players[1].controller=player_t::controller_computer_game;
    auto wait=act(4);wait.time_n=1000;auto add=act(45,13,int(U::Terran_Civilian),1,8);
    add_trigger(1,{wait});add_trigger(1,{transmission,add});g_ui->process_triggers();
    check(g_ui->st.trigger_waiting[1]&&g_ui->st.trigger_wait_timers[1]==1000,"Unrelated trigger Wait was changed");
    check(g_campaign->deaths[1][int(U::Terran_Civilian)]==1,"Ignored transmission stalled later trigger actions");
    std::cout<<"PASS ignored UMS transmissions bypass occupied Wait slots without mutating waits; valid and legacy transmissions retained\n";
}
int main(int argc,char** argv){try{
    std::cout.setf(std::ios::unitbuf);check(argc==2,"Usage: native-ums-transmission89 CORE_MPQ_DIRECTORY");std::string p=argv[1];
    open_archive(0,p+"/STARDAT.MPQ");open_archive(1,p+"/BROODAT.MPQ");open_archive(2,p+"/patch_rt.mpq");
    counters();extremes();counts_and_hangars();properties();death_accounting();scheduling();transmission_waits();close_game();
    std::cout<<"PASS "<<checks<<" UMS trigger/transmission checks\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<"\n";return 1;}}
