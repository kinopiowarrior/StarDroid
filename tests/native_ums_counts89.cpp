// Re-run the trigger baseline, then cover the original game's per-pass count
// snapshots and numeric modifier boundaries through the production runtime.
#define main native_ums_trigger_baseline_main
#include "native_ums_triggers89.cpp"
#undef main

static void when(const trigger::condition& c,std::initializer_list<trigger::action> actions) {
    add_trigger(0,actions);const_cast<game_state&>(g_ui->game_st).triggers.back().conditions[0]=c;
}
static trigger::action mark(int variable) {return act(45,13,variable,1);}
static int marker(int variable) {return g_campaign->deaths[0][variable];}
static void run_pass(){g_ui->st.trigger_timer=0;g_ui->process_triggers();check(!g_ui->trigger_counts,"Transient count cache survived its trigger pass");}
static trigger::action create_marine() {
    // Weave's geometric center is not a valid ground-unit spawn. Probe a clear
    // footprint using a different type so cleanup cannot affect Marine counts.
    auto* anchor=make(U::Terran_Firebat,0,home()+xy(400,300));xy where=anchor->position;
    g_ui->hide_unit(anchor);g_ui->kill_unit(anchor);
    g_ui->st.locations.push_back({{where-xy(16,16),where+xy(16,16)},0});
    auto a=act(44,0,int(U::Terran_Marine));a.num_n=1;a.location=int(g_ui->st.locations.size());return a;
}
static void snapshot_tests() {
    setup();
    when(cond(2,int(U::Terran_Marine),0),{create_marine()});
    when(cond(2,int(U::Terran_Marine),1),{mark(150)});
    when(cond(3,int(U::Terran_Marine),1),{mark(151)});
    when(cond(2,int(U::Terran_Marine),1),{mark(152)});
    run_pass();
    check(marker(150)==0,"Create Unit became visible to Command in the same pass");
    check(marker(151)==1&&marker(152)==1,"Bring did not recount created units/invalidate Command");
    run_pass();check(marker(150)==1,"Command did not refresh at the next pass");
    setup();g_ui->st.locations.push_back(g_ui->st.locations[0]);
    when(cond(3,int(U::Terran_Marine),0),{create_marine()});
    when(cond(3,int(U::Terran_Marine),1),{mark(150)});
    auto other=cond(3,int(U::Terran_Marine),1);other.location=2;when(other,{mark(151)});
    when(cond(3,int(U::Terran_Marine),1),{mark(152)});run_pass();
    check(marker(150)==0,"Bring did not retain its current-location snapshot");
    check(marker(151)==1&&marker(152)==1,"Changing Bring location did not refresh the snapshot");
    setup();auto* marine=make(U::Terran_Marine,0,home()+xy(128,128));
    auto give=act(48,0,int(U::Terran_Marine),1);give.num_n=1;
    when(cond(2,int(U::Terran_Marine),1),{give});
    when(cond(2,int(U::Terran_Marine),0),{mark(150)});
    when(cond(2,int(U::Terran_Marine),1,10,1),{mark(151)});
    when(cond(3,int(U::Terran_Marine),1,10,1),{mark(152)});
    when(cond(2,int(U::Terran_Marine),0),{mark(153)});run_pass();
    check(marine->owner==1&&marker(150)==0&&marker(151)==0,"Give Unit refreshed Command's owner counts too early");
    check(marker(152)==1&&marker(153)==1,"Bring did not observe Give/invalidate Command");
    for (int action : {22, 23, 24, 25}) {
        setup();
        make(U::Terran_Marine, 0, home() + xy(128, 128));
        auto remove = act(action, 0, int(U::Terran_Marine));
        remove.num_n = 0;
        // Prime Command with one Marine. Create leaves its cache intact, then
        // Kill/Remove invalidates it. Both Marines are now pending retirement.
        when(cond(2, int(U::Terran_Marine), 1), {create_marine(), remove});
        when(cond(2, int(U::Terran_Marine), 2), {mark(150)});
        when(cond(2, int(U::Terran_Marine), 0), {mark(151)});
        run_pass();
        check(marker(150) == 1 && marker(151) == 0,
              "Command did not recount both pending deaths in the action pass");
        native_step();
        run_pass();
        check(marker(151) == 1, "Command retained Marines after death processing");
    }
    for(int action:{38,39}) {
        setup();auto move=act(action,0,int(U::Terran_Marine),1);move.num_n=0;
        when(cond(2,int(U::Terran_Marine),0),{create_marine(),move});when(cond(2,int(U::Terran_Marine),1),{mark(150)});run_pass();
        check(marker(150)==1,"Move action did not invalidate Command counts");
    }
    setup();make(U::Terran_Marine,0,home()+xy(128,128));g_ui->st.locations[0].area={xy(1000,1000),xy(0,0)};
    check(test(cond(3,int(U::Terran_Marine),0)),"Inverted location counted units");
    check(g_ui->trigger_command_count(0,0,int(U::Terran_Marine),true)==1,"Command outside a trigger pass was not live");
    make(U::Terran_Marine,0,home()+xy(256,128));check(g_ui->trigger_command_count(0,0,int(U::Terran_Marine),true)==2,"Transient cache leaked into direct queries");
    auto saved=save_game();restore_game(saved);check(!g_ui->trigger_counts,"Save/restore retained a transient cache pointer");
    setup();auto* passenger=make(U::Terran_Marine,0,home()+xy(128,128));xy passenger_pos=passenger->position;
    auto* transport=make(U::Terran_Dropship,0,home()+xy(256,128));g_ui->unit_load_target(transport,passenger);
    check(g_ui->u_loaded(passenger)&&g_ui->trigger_command_count(0,0,int(U::Terran_Marine),true)==1,"Command snapshot omitted hidden transport cargo");
    auto* incomplete=g_ui->create_unit(U::Terran_Marine,passenger_pos,0);
    check(incomplete&&!g_ui->u_completed(incomplete),"Incomplete-unit fixture did not allocate");
    check(g_ui->trigger_command_count(0,0,int(U::Terran_Marine),false)==2&&g_ui->trigger_command_count(0,0,int(U::Terran_Marine),true)==1,"Command mixed living incomplete and completed counts");
    auto* hallucination=make(U::Terran_Marine,0,home()+xy(384,128));g_ui->make_unit_hallucination(hallucination);
    check(g_ui->trigger_command_count(0,0,int(U::Terran_Marine),false)==2,"Command snapshot included a hallucination");
    std::cout<<"PASS Command/Bring pass snapshots, Create/Give visibility, mutation invalidation, inverted locations and transient-cache scope\n";
}
static void modifier_tests() {
    setup();auto* marine=make(U::Terran_Marine,0,home()+xy(128,128));
    execute(act(49,0,int(U::Terran_Marine),0));check(marine->hp==fp8::from_raw(1),"Modify HP zero did not retain exactly1/256HP");
    auto* ghost=make(U::Terran_Ghost,0,home()+xy(256,128));g_ui->set_unit_energy(ghost,0_fp8);marine->energy=0_fp8;
    execute(act(50,0,230,100,0));check(ghost->energy==g_ui->unit_max_energy(ghost)&&marine->energy==0_fp8,"Modify Energy affected a noncaster");
    g_ui->set_unit_energy(ghost,0_fp8);auto energy=act(50,0,230,100);energy.num_n=1;execute(energy);
    check(ghost->energy==g_ui->unit_max_energy(ghost),"A noncaster consumed Modify Energy's unit-count limit");
    auto* carrier1=make(U::Protoss_Carrier,0,home()+xy(128,256));auto* carrier2=make(U::Protoss_Carrier,0,home()+xy(384,256));
    unit_t* first=nullptr;unit_t* second=nullptr;
    for(auto* u:g_ui->find_units(g_ui->st.locations[0].area))if(g_ui->unit_is_carrier(u)){if(!first)first=u;else second=u;}
    check(first&&second,"Missing carrier modifier fixtures");g_ui->trigger_add_unit_hangar(first,8);
    auto hangar=act(53,0,int(U::Protoss_Carrier),1);hangar.num_n=1;execute(hangar);
    check(second->carrier.inside_count==1,"Already-full carrier consumed Modify Hangar's unit-count limit");
    check(g_ui->trigger_command_count(0,0,int(U::Protoss_Interceptor),true)==5,"Command snapshot omitted hidden hangar ammunition");
    (void)carrier1;(void)carrier2;
    auto* mineral=make(U::Resource_Mineral_Field,11,home()+xy(384,384));
    execute(act(52,11,0,100000,0));check(mineral->building.resource.resource_count==34464,"Modify Resources did not narrow to classic16bits");
    execute(act(26,0,2,0xffffffff));check(uint32_t(g_ui->st.current_minerals[0])==0xffffffffu&&uint32_t(g_ui->st.current_gas[0])==0xffffffffu,"Set Resources lost unsigned bits");
    execute(act(26,0,2,1,8));check(g_ui->st.current_minerals[0]==0&&g_ui->st.current_gas[0]==0,"Resource addition did not wrap");
    execute(act(26,0,0,0x80000005));execute(act(26,0,0,4,9));check(uint32_t(g_ui->st.current_minerals[0])==0x80000001u,"Resource subtraction compared signed values");
    execute(act(26,0,0,0xffffffff,9));check(g_ui->st.current_minerals[0]==0,"Resource subtraction did not saturate");
    execute(act(27,0,0,101));
    for(int type:{1,2,4,5})check(g_campaign->scenario_score(0,type)==26,"Total score did not distribute rounded-up component shares");
    check(g_campaign->scenario_score(0,0)==104&&g_campaign->scenario_score(0,3)==52&&g_campaign->scenario_score(0,6)==52,"Composite score did not sum components");
    execute(act(27,0,3,1,8));check(g_campaign->scenario_score(0,1)==27&&g_campaign->scenario_score(0,2)==27&&g_campaign->scenario_score(0,0)==106,"Pair score addition did not update total");
    execute(act(27,0,6,1000,9));check(g_campaign->scenario_score(0,4)==0&&g_campaign->scenario_score(0,5)==0,"Pair score subtraction did not saturate components");
    execute(act(27,0,7,123));execute(act(27,0,0,0));check(g_campaign->scenario_score(0,7)==123&&g_campaign->scenario_score(0,0)==0,"Total score overwrote Custom");
    auto saved=save_game();restore_game(saved);check(g_campaign->scenario_score(0,7)==123&&g_campaign->scenario_score(0,0)==0,"Score components changed during save/restore");
    std::cout<<"PASS modifier count limits, fractional HP,16-bit sources,unsigned resources and aggregate-score components\n";
}
int main(int argc,char** argv){try {
    if(int result=native_ums_trigger_baseline_main(argc,argv))return result;
    snapshot_tests();modifier_tests();close_game();std::cout<<"PASS "<<checks<<" cumulative UMS count/action checks\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<"\n";return 1;}}
