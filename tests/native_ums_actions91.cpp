// Production-runtime regressions for classic global boards and alliance groups.
// References: docs.scmjs.dev/triggers/actions/ and players-and-groups/;
// pr0nogo.wikidot.com/rs-misc (DarkenedFantasies' 1.16.1 technical notes).
#define main native_ums_trigger_baseline_main
#include "native_ums_triggers89.cpp"
#undef main

static uint64_t sync_hash91() {bool active=net_active;net_active=true;auto hash=net_hash();net_active=active;return hash;}

static trigger::action board_action(int type,int label,int parameter=0,uint32_t goal=0) {
    auto a=act(type,13,parameter,goal);a.string_index=label;return a;
}
static void global_boards() {
    setup();auto& c=*g_campaign;g_ui->rep.slot_count=0;
    // Exercise the actual owner-ordered trigger pass, including an AI owner.
    g_ui->st.players[2].controller=player_t::controller_computer_game;
    add_trigger(0,{board_action(19,101,2)});
    add_trigger(1,{board_action(37,102,7,500)});
    add_trigger(2,{board_action(17,103,int(U::Zerg_Drone))});
    g_ui->process_triggers();
    for(int viewer=0;viewer<8;++viewer) {
        const auto& b=c.scenario_boards[viewer];
        check(b.type==17&&b.text==103&&b.unit==int(U::Zerg_Drone),"Computer's last leaderboard did not replace all viewers' boards");
        check(c.scenario_leaderboard_text(viewer)==c.scenario_leaderboard_text(0),"Leaderboard depends on local viewer");
    }
    auto visibility=act(32);visibility.num_n=5;execute(visibility,1);
    for(int viewer=0;viewer<8;++viewer)check(c.scenario_leaderboard_text(viewer).find("\n2\t")==a_string::npos,"Computer visibility is not global");
    execute(board_action(35,104,0,1000),2);
    check(!c.scenario_boards[0].computers&&c.scenario_boards[0].goal==1000,"Replacing board lost global computer visibility or goal");
    visibility.num_n=6;execute(visibility,0);
    for(int viewer=0;viewer<8;++viewer)check(c.scenario_leaderboard_text(viewer).find("\n2\t")!=a_string::npos,"Global computer toggle failed");
    execute(board_action(19,105,2),1);
    g_ui->st.current_minerals[0]=bits(0xffffffffu);g_ui->st.current_gas[0]=bits(0xffffffffu);
    check(c.scenario_board_value(c.scenario_boards[0],0)==8589934590ull,"Combined resources lost unsigned high bits");
    check(c.scenario_leaderboard_text(0).find("8589934590")!=a_string::npos,"Leaderboard wire truncated combined resource value");
    execute(board_action(40,0,0,3000),2);
    check(c.scenario_boards[0].type==40&&c.scenario_boards[0].goal==3000&&c.scenario_board_value(c.scenario_boards[0],0)==8589934590ull,"Greed did not share combined resources and goal");
    // Player-local presentation must remain separate despite the global board.
    execute(board_action(12,106),0);execute(board_action(12,107),1);execute(act(30),1);
    check(c.scenario_objectives[0]==106&&c.scenario_objectives[1]==107&&!c.scenario_speech_muted[0]&&c.scenario_speech_muted[1],"Global board change leaked objectives or mute state");
    auto before=sync_hash91();auto saved=save_game();c.scenario_boards={};restore_game(saved);
    check(sync_hash91()==before&&c.scenario_leaderboard_text(0)==c.scenario_leaderboard_text(1),"Save/restore lost global leaderboard");
    // Old schema5 retained separate owner boards without their last-update order.
    // Restore it exactly but present the deterministic slot0 fallback globally.
    c.scenario_boards[1].type=17;c.scenario_boards[1].text=999;c.scenario_boards[1].goal=0;
    auto legacy=save_game();restore_game(legacy);
    check(c.scenario_boards[1].text==999&&c.scenario_leaderboard_text(0)==c.scenario_leaderboard_text(1),"Divergent legacy save displayed different leaderboards");
    execute(board_action(37,108,7,900),1);
    check(c.scenario_boards[0].text==108&&c.scenario_boards[1].text==108,"New board action did not reconcile legacy state");
    std::cout<<"PASS global last-trigger-wins boards, computer-owned actions, visibility persistence, Greed, unsigned resource display and save/load\n";
}
static void alliances_and_groups() {
    setup();auto& st=g_ui->st;auto pos=home()+xy(220,220);
    auto* own=make(U::Terran_Marine,0,pos);auto* one=make(U::Terran_Marine,1,pos+xy(120,0));auto* two=make(U::Terran_Marine,2,pos+xy(240,0));
    for(auto& row:st.alliances)row.fill(0);
    for(int p=0;p<12;++p)st.alliances[p][p]=1;
    // Initialization may put several force members into AV; action57 must
    // normalize those pre-existing force alliances when switching to Ally.
    auto& game=const_cast<game_state&>(g_ui->game_st);game.forces[0].flags=2|4;
    g_ui->apply_force_settings();
    check(st.alliances[0][1]==2&&st.alliances[1][0]==2,"Force AV fixture was not initialized");
    check(test(cond(2,int(U::Terran_Marine),1,10,15)),"Allies does not count outgoing AV member");
    check(!g_ui->trigger_players_pred(0,15,0),"Allies includes the trigger owner");
    execute(act(57,2,1));
    check(st.alliances[0][1]==1&&st.alliances[0][2]==1,"Ally did not disable AV for existing force ally");
    check(st.alliances[1][0]==2&&st.alliances[2][0]==0,"Set Alliance changed another owner's perspective");
    check(test(cond(2,int(U::Terran_Marine),0,10,15))&&test(cond(2,int(U::Terran_Marine),2,10,16)),"Ordinary allies incorrectly belong to Allies instead of Neutral Players");
    execute(act(57,1,2));
    check(st.alliances[0][1]==2&&st.alliances[0][2]==2,"AV did not enable AV for every existing ally");
    check(test(cond(2,int(U::Terran_Marine),2,10,15))&&test(cond(2,int(U::Terran_Marine),0,10,16)),"Allies groups require reciprocal AV or include plain allies");
    check(!g_ui->trigger_players_pred(0,26,1)&&g_ui->trigger_players_pred(0,26,2),"NonAV does not require both directions of AV");
    // Group target sets must be resolved before normalizing the AV mode.
    execute(act(57,15,1));
    check(st.alliances[0][1]==1&&st.alliances[0][2]==1,"Allies target group changed while applying action");
    execute(act(57,16,2));
    check(st.alliances[0][1]==2&&st.alliances[0][2]==2,"Neutral target group changed while applying action");
    for(int invalid:{3,65535}) {
        execute(act(57,1,invalid));check(st.alliances[0][1]==0&&st.alliances[0][2]==2,"Invalid alliance status was not Enemy or changed other alliances");
        execute(act(57,1,2));
    }
    auto previous=st.alliances[0];execute(act(57,12,1));check(st.alliances[0]==previous,"None target changed existing alliances");
    // Existing attack targets must still be cleared when making their owner an ally.
    execute(act(57,1,0));g_ui->set_unit_order(own,g_ui->get_order_type(Orders::AttackUnit),one);
    check(own->order_target.unit==one,"Attack order fixture missing");execute(act(57,1,1));
    check(own->order_target.unit==nullptr,"Making an enemy an ally did not clear attack target");
    auto hash=sync_hash91();auto saved=save_game();st.alliances[0][2]=0;restore_game(saved);
    check(sync_hash91()==hash&&g_ui->st.alliances[0][2]==1,"Save/restore lost global AV mode");
    (void)two;
    std::cout<<"PASS force alliances, outgoing Allies/Neutral groups, mutual NonAV, owner-wide AV transitions, invalid states, attack cleanup and save/load\n";
}
static int live_count(int owner,U type) {
    int result=0;for(auto* u:ptr(g_ui->st.player_units[owner]))if(!g_ui->unit_dying(u)&&g_ui->unit_is(u,type))++result;return result;
}
static void creation_player_limits() {
    for(int action:{11,44}) {
        setup();auto pos=home()+xy(320,280);
        auto* probe=make(U::Terran_Marine,0,pos);pos=probe->position;g_ui->hide_unit(probe);g_ui->kill_unit(probe);
        g_ui->st.locations.push_back({{pos-xy(16,16),pos+xy(16,16)},0});
        g_campaign->properties.assign(1280,0);g_campaign->properties[2]=2;g_campaign->properties[5]=50;
        auto create=act(action,0,int(U::Protoss_Scout),1,1);create.location=2;
        for(int requested=8;requested<12;++requested) {
            create.group_n=requested;execute(create);check(live_count(requested,U::Protoss_Scout)==0,"Create made a unit for Player9-12");
        }
        create.group_n=12;execute(create);check(live_count(0,U::Protoss_Scout)==0,"Create for None created a unit");
        g_ui->st.players[3].controller=player_t::controller_rescue_passive;
        g_ui->st.players[4].controller=player_t::controller_neutral;
        create.group_n=17;execute(create);
        for(int p=0;p<12;++p)check(live_count(p,U::Protoss_Scout)==(p<5?1:0),"Create All Players missed active slot or created neutral resource owner units");
        for(auto* u:ptr(g_ui->st.player_units[0]))if(g_ui->unit_is(u,U::Protoss_Scout))check(u->hp==u->unit_type->hitpoints/2,"Player validation broke UPRP on Create");
        // Resource creation for a playable slot still redirects ownership to12.
        const U mineral=U::Resource_Mineral_Field;
        const auto* resource_type=g_ui->get_unit_type(mineral);bool found=false;
        for(int y=128;y<1900&&!found;y+=32)for(int x=128;x<1900&&!found;x+=32) {
            xy candidate=xy(x,y)+resource_type->placement_size/2;
            if(g_ui->can_place_building(nullptr,11,resource_type,candidate,true,false,true)) {
                pos=candidate;found=true;
            }
        }
        check(found,"No valid mineral creation location in fixture");
        g_ui->st.locations[1].area={pos-xy(16,16),pos+xy(16,16)};
        const int before=live_count(11,mineral);create.extra_n=int(mineral);create.group2_n=0;create.group_n=11;execute(create);
        check(live_count(11,mineral)==before,"Direct Player12 resource creation was not rejected");
        create.group_n=0;execute(create);check(live_count(11,mineral)==before+1,"Valid resource creation lost neutral ownership");
        create.extra_n=int(U::Protoss_Interceptor);create.group_n=0;execute(create);
        check(live_count(0,U::Protoss_Interceptor)==0,"Create bypassed StarEdit unit palette restriction");
    }
    std::cout<<"PASS both Create actions: requested-player limit, All Players, rescuable/neutral slots, UPRP, neutral resource redirection and palette restrictions\n";
}
static void one_doodad_target() {
    setup();auto p=home()+xy(300,300);
    auto* first=make(U::Special_Upper_Level_Door,11,p);
    auto* second=make(U::Special_Upper_Level_Door,11,p+xy(200,0));
    execute(act(42,17,int(U::Special_Upper_Level_Door),0,5));
    check(int(first->order_type->id==Orders::OpenDoor)+int(second->order_type->id==Orders::OpenDoor)==1,"Set Doodad State opened more than one door");
    setup();p=home()+xy(300,300);
    first=make(U::Special_Floor_Gun_Trap,0,p);second=make(U::Special_Floor_Gun_Trap,0,p+xy(160,0));
    auto toggle=act(42,13,int(U::Special_Floor_Gun_Trap),0,6);
    g_ui->st.locations[0].elevation_flags=63;execute(toggle);
    check(!g_ui->u_disabled(first)&&!g_ui->u_disabled(second),"Doodad action ignored location elevation exclusion");
    g_ui->st.locations[0].elevation_flags=0;execute(toggle);
    check(int(g_ui->u_disabled(first))+int(g_ui->u_disabled(second))==1,"Doodad toggle changed more than one trap");
    execute(toggle);check(!g_ui->u_disabled(first)&&!g_ui->u_disabled(second),"Doodad toggle skipped its already-disabled first match");
    std::cout<<"PASS one matching door/trap per Set Doodad State, location elevation, repeat toggle\n";
}
int main(int argc,char** argv){try{
    std::cout.setf(std::ios::unitbuf);check(argc==2,"Usage: native-ums-actions91 CORE_MPQ_DIRECTORY");std::string p=argv[1];
    open_archive(0,p+"/STARDAT.MPQ");open_archive(1,p+"/BROODAT.MPQ");open_archive(2,p+"/patch_rt.mpq");
    global_boards();alliances_and_groups();creation_player_limits();one_doodad_target();
    close_game();std::cout<<"PASS "<<checks<<" UMS action91 checks\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<"\n";return 1;}}
