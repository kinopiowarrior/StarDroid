// Runtime comparisons against original 1.16.1 trigger, score, and portrait handlers.
#define main legacy_trigger_suite
#include "native_ums_triggers89.cpp"
#undef main

static void counters223() {
    setup();
    auto& c=*g_campaign;
    auto& game=*c.st.game;
    game.retail_parity223=true;
    c.rep.slot_count=0;
    c.st.lcg_rand_state=2;
    execute(act(13,0,0,0,11));
    check(c.switches[0] && c.st.lcg_rand_state==45390955,"Randomize Switch did not use synchronized bit 7");
    execute(act(45,3,int(U::Terran_Civilian),7));
    check(test(cond(15,int(U::Terran_Civilian),7,10,3)),"Explicit inactive death variable lost");
    check(!test(cond(15,int(U::Terran_Civilian),7,10,17)),"Inactive death slot contributed to All Players");
    execute(act(27,8,7,99));check(c.scores[8][7]==0,"Player 9 received a scenario score");
    c.st.unit_score[0]=10;c.st.building_score[0]=20;c.score_kills[0]=30;c.score_razings[0]=40;c.scores[0][7]=50;
    check(test(cond(21,0,150,10,0,0)),"Total Score missing Custom");
    execute(act(27,0,0,0xffffffffu));check(c.scenario_score(0,1)==0 && c.scenario_score(0,0)==50,"Composite score rounding overflow");
    auto board=[&](int type,int unit,int goal){auto a=act(type,0,unit,goal);a.string_index=13;execute(a);return c.scenario_board_value(c.scenario_boards[0],0);};
    c.st.current_minerals[0]=30;c.st.current_gas[0]=50;
    check(board(35,2,100)==120,"Combined resource goal must reach each separate resource");
    c.st.unit_score[0]=10;c.st.building_score[0]=20;c.score_kills[0]=30;c.score_razings[0]=40;
    c.scores[0]={};c.scores[0][7]=50;
    check(board(37,0,100)==350 && board(37,3,100)==170 && board(37,6,100)==130,"Score goals did not subtract components separately");
    auto greed=act(40,0,2,100);greed.string_index=77;execute(greed);
    check(c.scenario_boards[0].text==13 && c.scenario_board_value(c.scenario_boards[0],0)==120,"Greed board relabeled or failed to count down");
    c.st.current_minerals[0]=bits(0xfffffff0u);c.st.current_gas[0]=33;
    check(board(19,2,0)==17,"Combined resource board overflow");
    auto invalid=act(18);invalid.location=0;execute(invalid);
    check(c.scenario_boards[0].type==19,"No-location board replaced an active board");
    for(int p=0;p<8;++p){c.st.players[p].controller=player_t::controller_occupied;c.st.players[p].initially_active=true;c.st.players[p].victory_state=0;c.st.current_minerals[p]=30;}
    board(19,0,0);auto tied=c.scenario_leaderboard_text(0);check(tied.find("\n1\t")<tied.find("\n0\t") && tied.rfind("\n0\t")>tied.rfind("\n7\t"),"Retail eight-slot tie order");
    c.st.players[3].controller=player_t::controller_rescue_passive;c.st.players[4].controller=player_t::controller_neutral;c.st.players[1].victory_state=2;
    execute(act(32,0,0,0,4));auto filtered=c.scenario_leaderboard_text(0);
    check(filtered.find("\n3\t")!=a_string::npos && filtered.find("\n4\t")!=a_string::npos && filtered.find("\n1\t")==a_string::npos,"Current, rescue and neutral standings");
    execute(act(32,0,0,0,5));check(c.scenario_leaderboard_text(0).find("\n3\t")==a_string::npos,"Computer visibility switch");
    auto high=act(19);high.string_index=bits(0x80000001u);execute(high);
    check(c.scenario_leaderboard_text(0).find("2147483649")!=a_string::npos,"Lost unsigned leaderboard title");
    // Saved recordings keep their old counter semantics.
    game.retail_parity223=false; c.st.current_minerals[0]=bits(0xfffffff0u); c.st.current_gas[0]=33;
    check(board(19,2,0)==4294967313ull && c.scenario_score(0,0)==100,"Old scoreboard semantics changed");
}

static void units223() {
    setup();auto& c=*g_campaign;c.st.game->retail_parity223=true;
    auto* k=make(U::Hero_Sarah_Kerrigan,0,home()+xy(200,240)); c.st.locations[0].area=c.square_at(k->position,12);
    execute(act(50,0,int(U::Hero_Sarah_Kerrigan),1,1));check(k->energy.raw_value==2*256,"Energy at 1 percent");
    execute(act(50,0,int(U::Hero_Sarah_Kerrigan),125,1));check(k->energy.raw_value==56*256,"Energy high percentage");
    auto* brood=make(U::Zerg_Broodling,0,home()+xy(400,200));c.st.locations[0].area=c.square_at(brood->position,12);
    brood->remove_timer=0;execute(act(49,0,int(U::Zerg_Broodling),100,1));check(brood->remove_timer==1800,"Broodling HP action omitted timer");
    brood->remove_timer=1500;execute(act(49,0,int(U::Zerg_Broodling),100,1));check(brood->remove_timer==1500,"Short lifetime lengthened");
    auto* carrier=make(U::Protoss_Carrier,0,home()+xy(340,220));c.st.locations[0].area=c.square_at(carrier->position,20);
    c.st.game->unit_type_allowed[0][U::Protoss_Interceptor]=false;
    execute(act(53,0,int(U::Protoss_Carrier),1,1));check(c.unit_interceptor_count(carrier)==0,"Disabled interceptor supplied");
    c.st.game->unit_type_allowed[0][U::Protoss_Interceptor]=true;
    execute(act(53,0,int(U::Protoss_Carrier),0xffffffffu,1));check(c.unit_interceptor_count(carrier)==0,"Negative hangar addition");
    execute(act(53,0,int(U::Protoss_Carrier),1,1));check(c.unit_interceptor_count(carrier)==1,"Eligible interceptor denied");
    c.properties.assign(1280,0);c.properties[0]=8;c.properties[2]=32;c.properties[12]=2;c.properties[14]=8;
    auto* reaver=make(U::Protoss_Reaver,0,home()+xy(280,240));c.apply_scenario_unit_properties(reaver,1);
    check(c.u_hallucination(reaver) && c.unit_scarab_count(reaver)==2,"Hallucinated Reaver ammunition missing");
    auto* depot=c.create_unit(c.get_unit_type(U::Terran_Supply_Depot),home()+xy(220,320),0);
    check(depot && !c.u_completed(depot),"Unfinished Depot setup");c.st.locations[0].area=c.square_at(depot->position,24);
    auto loc=act(18,0,int(U::Terran_Supply_Depot));loc.location=257;execute(loc);
    check(c.scenario_boards[0].location==1 && c.scenario_board_value(c.scenario_boards[0],0)==0,"Location width or unfinished control board");
    c.finish_building_unit(depot);c.complete_unit(depot);
    check(c.scenario_board_value(c.scenario_boards[0],0)==1,"Completed Depot missing from board");
}

static void sequences223() {
    setup();auto& c=*g_campaign;c.st.game->retail_parity223=true;
    auto wait=act(4);wait.time_n=1000;add_trigger(0,{act(5),wait});add_trigger(0,{act(5)});
    c.process_triggers();check(c.units_paused && c.st.trigger_wait_timers[0]==1000,"Nested pause stole outer pause");
    running_trigger rt{};rt.flags=0x10;state_functions::execute_trigger_struct ets{};
    check(!c.execute_trigger_action(ets,0,rt,rt.actions[0],wait),"Skipped Wait bypassed outstanding wait");
    c.events.clear();auto next=act(41);next.string_index=9;execute(next,1);auto original=c.events;
    next.string_index=0;execute(next,0);check(!original.empty() && c.events==original,"Global/empty Set Next Scenario");
    auto speech=act(7,0,0,350,8);speech.time_n=3000;speech.sound_index=1;
    c.sound_file=[](int)->const a_vector<uint8_t>&{throw std::runtime_error("must use authored duration");};
    check(c.on_scenario_action(0,speech)==3350,"Transmission did not use the map WAV length");
    setup();auto& other=*g_campaign;other.st.game->retail_parity223=true;
    add_trigger(0,{act(45,0,int(U::Terran_Civilian),47)});auto& t=other.st.game->triggers.front();
    t.conditions[0].type=0;t.conditions[0].flags=2;t.conditions[1].type=23;other.process_triggers();
    check(!other.deaths[0][int(U::Terran_Civilian)],"Disabled None ignored following Never");
}

static void placement223() {
    setup();auto& c=*g_campaign;c.st.game->retail_parity223=true;
    auto* mineral=make(U::Resource_Mineral_Field,11,home()+xy(700,200));
    const auto old=mineral->position;
    c.st.locations[0].area=c.square_at(old,12);
    c.st.locations.push_back({c.square_at(home()+xy(600,600),24),0});
    execute(act(39,11,int(mineral->unit_type->id),2,1));
    check(mineral->position==old,"Move Unit displaced a mineral patch");
    // The original checks both fixed resource IDs and the editable DAT flag.
    auto* mineralType=const_cast<unit_type_t*>(mineral->unit_type);
    auto flags=mineralType->flags;mineralType->flags=unit_type_t::flags_t(flags & ~unit_type_t::flag_resource);
    execute(act(39,11,int(mineralType->id),2,1));mineralType->flags=flags;
    check(mineral->position==old,"EUD DAT edits exposed a fixed mineral ID to Move Unit");
    auto* depot=make(U::Terran_Supply_Depot,0,home()+xy(640,540));
    c.st.locations[0].area=c.square_at(depot->position,4);c.events.clear();
    execute(act(44,0,int(U::Terran_Supply_Depot),0,1));
    check(c.events.find("223\t0\t0\t7000\t0\tt")!=a_string::npos &&
        c.events.find("54657272616e20537570706c79204465706f74")!=a_string::npos,"Blocked placement unit warning missing");
    const auto pos=home()+xy(630,440);c.st.locations[0].area=c.square_at(pos,32);
    auto build=act(44,0,int(U::Terran_Civilian),0,1);build.location=257;
    auto before=c.trigger_command_count(0,0,int(U::Terran_Civilian),true);
    c.ai_random=0x11112222;c.eud95_write(0x51ca10u,0x44440000u,0xffff0000u);
    const uint32_t live=c.st.lcg_rand_state;
    execute(build);
    check(c.eud95_read(0x51ca10u)==0x44442222 && c.st.lcg_rand_state!=live,"Setup seed/active RNG separation");
    check(c.trigger_command_count(0,0,int(U::Terran_Civilian),true)==before+1,"Create Unit location 257 did not narrow");
    auto bring=cond(3,int(U::Terran_Civilian),1,0,0);bring.location=257;
    check(test(bring),"Padded Bring location read full dword");
    auto* first=make(U::Terran_Firebat,0,home()+xy(350,350));
    auto* second=make(U::Terran_Firebat,1,first->position+xy(100,0));
    c.st.locations[0].area=c.square_at((first->position+second->position)/2,75);
    unit_t* leading=nullptr;
    for(auto* u:c.find_units(c.st.locations[0].area))if(c.unit_is(u,U::Terran_Firebat)){leading=u;break;}
    check(leading,"Give units fixture");int recipient=leading->owner;
    execute(act(48,17,int(U::Terran_Firebat),recipient,1));
    check(first->owner==recipient && second->owner==recipient,"Give used quota on same owner");
}
static void camera223() {
    setup();auto& c=*g_campaign;c.st.game->retail_parity223=true;c.use_map_settings=false;
    c.st.locations[0].area=c.square_at(xy(1472,1376),8);c.st.eud_cameras95[0]={};
    add_trigger(0,{act(10),act(45,0,int(U::Terran_Civilian),19)});
    c.process_triggers();
    check(c.scenario_center_valid111() && c.st.trigger_waiting[0] && !c.deaths[0][int(U::Terran_Civilian)],"Campaign camera did not hold subsequent action");
    c.scenario_tick_center_view111();auto pos=c.st.eud_cameras95[0];
    auto saved=save_game();restore_game(saved);
    auto& resumed=*g_campaign;
    check(resumed.st.eud_cameras95[0]==pos && resumed.scenario_center_valid111(),"Campaign camera save/restore");
    for(int i=0;i<200 && !resumed.deaths[0][int(U::Terran_Civilian)];++i){resumed.scenario_tick_center_view111();resumed.process_triggers();}
    check(resumed.deaths[0][int(U::Terran_Civilian)]==19 && !resumed.scenario_center_active111,"Camera never resumed trigger");
}
static void portraits223(const char* original,const char* expansion) {
    unsigned count=0;
    for(const auto& entry:web_campaigns){
        close_game();open_archive(3,entry.expansion?expansion:original);openbw_init_campaign(640,480,entry.code);
        for(int t=0;t<228;++t){
            int raw=g_ui->get_unit_type(U(t))->portrait;
            int expected=raw==38 && entry.expansion ? 35 : raw==60 && (entry.expansion || (entry.code>=207 && entry.code<=210)) ? 51 : raw;
            check(value_query(223,t)==expected,"Stock scripted portrait mismatch");
            check(value_query(11,t)==raw,"Renamed units must use the map DAT portrait");
        }
        ++count;
    }
    check(count==64,"Incomplete stock campaign portrait census");
}
int main(int argc,char** argv){
    if(argc!=2 && argc!=4)return 2;
    std::string dir=argv[1];open_archive(0,dir+"/StarDat.mpq");open_archive(1,dir+"/BrooDat.mpq");open_archive(2,dir+"/patch_rt.mpq");
    int failed=0;
    auto run=[&](const char* name,auto suite){try{suite();}catch(const std::exception& e){
        ++failed;std::cerr<<name<<": "<<e.what()<<"\n";
    }};
    run("counters",counters223);run("units",units223);run("sequences",sequences223);
    run("placement",placement223);run("camera",camera223);
    if(argc==4)run("portraits",[&]{portraits223(argv[2],argv[3]);});
    if(failed)return 1;
    std::cout<<"PASS "<<checks<<" trigger checks\n";
}
