// Uses the released trigger interpreter and the caller's StarCraft archives.
#include <sstream>
#define main retained_trigger_tests89
#include "native_ums_triggers89.cpp"
#undef main

static void transmissions222(bool ums) {
    setup();
    auto& ui = *g_campaign;
    ui.use_map_settings = ums;
    auto* marine = make(U::Terran_Marine, 1, home()+xy(256,96));
    ui.st.locations[0].area = ui.square_at(marine->position, 40);
    const auto speech = act(7,13,int(U::Terran_Marine));
    const auto count = act(45,13,int(U::Terran_Civilian),1,8);
    add_trigger(0, {speech, count});
    ui.events.clear();
    ui.alerts.clear();
    ui.st.trigger_waiting[0] = true;
    ui.st.trigger_wait_timers[0] = 84;
    ui.process_triggers();
    check(ui.events.empty() && ui.alerts.empty() && !ui.deaths[0][int(U::Terran_Civilian)],
          "Zero-length transmission bypassed an existing wait");
    for (int i=0; i<8 && ui.events.empty(); ++i) ui.process_triggers();
    check(!ui.events.empty() && ui.st.trigger_waiting[0] && !ui.st.trigger_wait_timers[0]
          && !ui.deaths[0][int(U::Terran_Civilian)], "Not waiting on the zero-length transmission");
    check(ui.alerts.size()==1 && ui.alerts.front().pos==marine->position
          && ui.selection_flash_unit(marine->sprite)==marine, "Missing speaker ping or highlight");
    ui.st.current_frame+=45;
    check(!ui.selection_flash_unit(marine->sprite), "Speaker flash exceeded 45 frames");
    for(int i=0;i<8&&!ui.deaths[0][int(U::Terran_Civilian)];++i) ui.process_triggers();
    check(ui.deaths[0][int(U::Terran_Civilian)]==1 && ui.alerts.size()==1,
          "A resumed transmission repeated presentation or lost the next action");

    state_functions::execute_trigger_struct ets{};running_trigger rt{};
    auto empty = speech;empty.extra_n=int(U::Terran_Ghost);
    ui.st.trigger_waiting[0]=false;
    check(!ui.execute_trigger_action(ets,0,rt,rt.actions[0],empty) && ui.alerts.size()==1,
          "Missing speaker must still allow the transmission without a map ping");
    auto invalid=speech;invalid.location=0;ui.events.clear();
    for(int kind:{0,1}) {
        const int player=kind==0?0:1;
        ui.st.trigger_waiting[player]=true;
        ui.st.trigger_wait_timers[player]=450;
        ui.st.players[1].controller=player_t::controller_computer_game;
        check(ui.execute_trigger_action(ets,player,rt,rt.actions[1],kind==0?invalid:speech)
              && ui.st.trigger_wait_timers[player]==450 && ui.events.empty(),
              "Invalid transmission acquired a wait slot or created presentation");
    }
}
static void countdown222() {
    setup();auto& ui=*g_campaign;
    auto clock=[&](int modifier,uint32_t seconds) {
        auto a=act(14);a.num_n=modifier;a.time_n=bits(seconds); execute(a);
    };
    ui.st.trigger_timer=25;
    clock(7,3600);check(std::string(text_query(7))=="1:00:00","Hour boundary formatted incorrectly");
    clock(9,1);check(std::string(text_query(7))=="59:59","Subhour clock formatted incorrectly");
    clock(7,0x80000000u);check(!ui.countdown_ms&&ui.st.trigger_timer==25,"High bit set or forced zero");
    clock(7,10);clock(9,0xffffffffu);check(ui.countdown_ms==11000,"Subtract failed to wrap");
    clock(8,0xfffffff4u);check(!ui.countdown_ms,"Negative wrapped addition was not clamped");
    clock(7,0x7fffffffu);check(std::string(text_query(7))=="99:59:59","Positive maximum was not clamped");
    clock(7,1);ui.st.current_frame=15;ui.campaign_tick();
    check(!ui.countdown_ms&&ui.st.trigger_timer==1,"Natural expiration failed to wake other triggers");
}
static void skip222() {
    setup();auto& ui=*g_campaign;auto wait=act(4);wait.time_n=3000;
    add_trigger(0,{act(5),wait,act(8),act(9),act(28),act(29),act(45,13,int(U::Terran_Civilian),1,8)});
    ui.process_triggers();
    check(ui.units_paused && ui.action_cinematic_skip111(0),"Real cinematic skip command failed");
    ui.events.clear();ui.alerts.clear();
    for(int i=0;i<5&&!ui.deaths[0][int(U::Terran_Civilian)];++i)ui.process_triggers();
    check(ui.deaths[0][int(U::Terran_Civilian)]==1 && ui.alerts.empty(),"Skip failed to run gameplay or emitted a minimap ping");
    std::istringstream stream(ui.events.c_str());std::string line;
    while(std::getline(stream,line)) {
        int type=std::stoi(line);
        check(type!=8&&type!=9&&type!=28&&type!=29,"A skipped presentation action was delivered");
    }
}
int main(int argc,char** argv) {
    try {
        check(argc==2,"Usage: retail_triggers222 CORE_MPQS");
        const std::string dir=argv[1];
        open_archive(0,dir+"/StarDat.mpq");open_archive(1,dir+"/BrooDat.mpq");open_archive(2,dir+"/patch_rt.mpq");
        transmissions222(false);transmissions222(true);countdown222();skip222();close_game();
        std::cout<<"PASS "<<checks<<" checks, campaign/UMS speaker, zero wait, skipped actions and countdown\n";
    } catch(const std::exception& error){std::cerr<<"FAIL "<<error.what()<<"\n";return 1;}
}
