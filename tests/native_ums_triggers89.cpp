// UMS regression coverage against the production engine. Core MPQs supplied by
// the caller; no Blizzard data is bundled with this test.
#include "../native/runtime.cpp"
#include <iostream>
#include <limits>
using namespace bwgame;
using U = UnitTypes;
static int checks = 0;
static void check(bool value, const char* text) { ++checks; if (!value) throw std::runtime_error(text); }
static int bits(uint32_t n) { int result; memcpy(&result, &n, 4); return result; }
static xy home() {
    for (auto* u : ptr(g_ui->st.player_units[0])) if (g_ui->unit_is(u,U::Zerg_Hatchery)) return u->position;
    throw std::runtime_error("Missing test base");
}
static unit_t* make(U type, int owner, xy at) {
    const auto* ut = g_ui->get_unit_type(type);
    for (int r=0;r<32;++r) for (int y=-r;y<=r;++y) for(int x=-r;x<=r;++x) {
        xy pos=at+xy(x*32,y*32); if(!g_ui->unit_type_can_fit_at(ut,pos))continue;
        bool free=true;for(auto* u:g_ui->find_units(g_ui->square_at(pos,40)))if(!g_ui->unit_dying(u))free=false;
        if(free)if(auto* u=g_ui->create_initial_unit(ut,pos,owner))return u;
    }
    throw std::runtime_error("No room for UMS fixture");
}
static void setup() {
    close_game();open_archive(3,"app/src/main/assets/native/weave.scx");
    g_skirmish_expansion=true;mp_slot slot{0,race_t::zerg};init_game(640,480,0,&slot,1,false,1);
    check(g_campaign!=nullptr,"Missing scenario UI");
    g_campaign->melee_ai=false;g_campaign->threads.clear();g_campaign->towns={};
    g_ui->competitive=false;g_ui->rep_on=false;g_ui->fog_player=-1;
    for (int p=0;p<12;++p) {
        if (p < int(g_ui->st.running_triggers.size())) g_ui->st.running_triggers[p].clear();
        g_ui->st.players[p].controller = p<3?player_t::controller_occupied:player_t::controller_inactive;
        g_ui->st.players[p].victory_state=0;g_ui->st.players[p].initially_active=p<3;
        g_ui->st.players[p].force=p<2?1:2;
        g_ui->st.current_minerals[p]=g_ui->st.current_gas[p]=0;
        for(int q=0;q<12;++q)g_ui->st.alliances[p][q]=1;
    }
    auto& game=const_cast<game_state&>(g_ui->game_st);game.triggers.clear();
    g_ui->st.locations.clear();g_ui->st.locations.push_back({g_ui->map_bounds(),0});
    g_ui->st.trigger_timer=0;g_ui->st.trigger_waiting={};g_ui->st.trigger_wait_timers={};
    g_campaign->deaths={};g_campaign->scores={};g_campaign->kills={};
}
static trigger::action act(int type,int owner=13,int extra=0,uint32_t amount=0,int modifier=7) {
    trigger::action a{};a.type=type;a.group_n=owner;a.extra_n=extra;a.group2_n=bits(amount);a.num_n=modifier;a.location=1;return a;
}
static void execute(const trigger::action& a,int owner=0) {
    state_functions::execute_trigger_struct ets{};running_trigger rt{};
    check(g_ui->execute_trigger_action(ets,owner,rt,rt.actions[0],a),"Action unexpectedly waited");
}
static trigger::condition cond(int type,int unit=0,uint32_t quantity=0,int comparison=10,int group=13,int extra=0) {
    trigger::condition c{};c.type=type;c.unit_id=unit;c.count_n=bits(quantity);c.num_n=comparison;c.group=group;c.extra_n=extra;c.location=1;return c;
}
static bool test(const trigger::condition& c,int owner=0){return g_ui->test_trigger_condition(c,owner);}
static void add_trigger(int owner,std::initializer_list<trigger::action> actions) {
    auto& game=const_cast<game_state&>(g_ui->game_st);trigger t{};t.conditions[0].type=22;
    std::copy(actions.begin(),actions.end(),t.actions.begin());game.triggers.push_back(std::move(t));
    // Fixtures add all records before executing, and refresh pointers after a
    // vector reallocation just as the map loader does after parsing.
    running_trigger rt{};g_ui->st.running_triggers[owner].push_back(rt);
    size_t index=0;for(auto& player_triggers:g_ui->st.running_triggers)for(auto& r:player_triggers)r.t=&game.triggers[index++];
}
static void counters() {
    setup();constexpr int variable=int(U::Terran_Civilian);
    execute(act(45,13,variable,0x7fffffff));execute(act(45,13,variable,1,8));
    check(test(cond(15,variable,0x80000000)),"Deaths lost unsigned high bit");
    check(test(cond(15,variable,0x7fffffff,0)),"Unsigned AtLeast comparator is signed");
    check(!test(cond(15,variable,0x7fffffff,1)),"Unsigned AtMost comparator is signed");
    execute(act(45,13,variable,0xffffffff));execute(act(45,13,variable,1,8));
    check(test(cond(15,variable,0)),"Death variable addition does not wrap at 32 bits");
    execute(act(45,13,variable,3));execute(act(45,13,variable,9,9));
    check(test(cond(15,variable,0)),"Death variable subtraction did not saturate");
    execute(act(45,7,variable,12));check(test(cond(15,variable,12,10,7)),"Unused player variable was ignored");
    execute(act(45,18,variable,6));check(test(cond(15,variable,12,10,18)),"Force variables did not sum");
    check(test(cond(15,variable,12,10,17)),"All Players counted a closed ordinary slot");
    execute(act(45,13,variable,17),2);check(test(cond(15,variable,17),2),"Current Player action resolved incorrectly");
    execute(act(45,17,variable,0));check(test(cond(15,variable,0,10,17)),"All Players setter did not clear counters");
    check(!test(cond(15,1000,0)),"Unsupported EUD unit index was accepted");
    check(!test(cond(255)),"Unknown condition was true");
    auto disabled=cond(255);disabled.flags=2;check(test(disabled),"Disabled condition was evaluated");
    // Set To must replace an existing earned score, not add to it.
    g_ui->st.unit_score[0]=100;execute(act(27,13,1,7));
    check(test(cond(21,0,7,10,13,1)),"Set Score added to earned score");
    execute(act(27,13,1,6,8));check(test(cond(21,0,13,10,13,1)),"Add Score wrong");
    execute(act(27,13,1,100,9));check(test(cond(21,0,0,10,13,1)),"Subtract Score did not saturate");
    execute(act(27,13,7,0xffffffff));execute(act(27,13,7,1,8));check(test(cond(21,0,0,10,13,7)),"Custom Score wrap incorrect");
    execute(act(45,7,variable,0xfedcba98));auto save=save_game();restore_game(save);
    check(g_campaign&&test(cond(15,variable,0xfedcba98,10,7)),"Save/load changed unsigned scenario counter");
    std::cout<<"PASS unsigned death variables, Current/Force/All/unused players, comparisons, Set/Add/Subtract Score and save/load\n";
}
static void extremes() {
    setup();auto pos=home();make(U::Terran_Marine,0,pos+xy(180,80));make(U::Terran_Marine,0,pos+xy(260,80));make(U::Terran_Marine,1,pos+xy(340,80));
    for(int type:{6,7}){check(test(cond(type,int(U::Terran_Marine))),"Command Most missing");check(!test(cond(type,int(U::Terran_Marine)),1),"Command Most accepted lower count");}
    for(int type:{16,17}){check(test(cond(type,int(U::Terran_Marine)),2),"Command Least missing");check(!test(cond(type,int(U::Terran_Marine))),"Command Least accepted higher count");}
    make(U::Terran_Marine,1,pos+xy(420,80));check(test(cond(6,int(U::Terran_Marine)),1),"Most tie rejected");
    g_campaign->kills[0][0]=10;g_campaign->kills[1][0]=10;g_campaign->kills[2][0]=3;
    check(test(cond(8))&&test(cond(8),1)&&!test(cond(8),2),"Most Kills wrong or ties excluded");
    check(test(cond(18),2)&&!test(cond(18)),"Least Kills missing");
    for(int p=0;p<3;++p){g_campaign->scores[p][7]=p==2?1:9;g_ui->st.current_minerals[p]=p==2?2:10;g_ui->st.current_gas[p]=p==2?1:5;}
    check(test(cond(9,0,0,0,0,7))&&test(cond(9,0,0,0,0,7),1)&&!test(cond(9,0,0,0,0,7),2),"Highest Score wrong");
    check(test(cond(19,0,0,0,0,7),2)&&!test(cond(19,0,0,0,0,7)),"Lowest Score wrong");
    for(int resource=0;resource<3;++resource){check(test(cond(10,0,0,0,0,resource)),"Most Resources missing");check(test(cond(20,0,0,0,0,resource),2),"Least Resources missing");}
    auto bad=cond(7);bad.location=10000;check(!test(bad),"Invalid location condition accepted");
    std::cout<<"PASS Most/Least Command, location, kills, scores, all resource types and tied leaders\n";
}
static void counts_and_hangars() {
    setup();auto pos=home();std::vector<unit_t*> marines;
    for(int n=0;n<3;++n)marines.push_back(make(U::Terran_Marine,0,pos+xy(180+n*80,80)));
    execute(act(25,13,int(U::Terran_Marine),0,1));int alive=0;for(auto* u:marines)if(!g_ui->unit_dying(u))++alive;
    check(alive==2,"Remove Unit At ignored count=1");
    execute(act(25,13,int(U::Terran_Marine),0,0));for(auto* u:marines)check(g_ui->unit_dying(u),"Remove All left a marine");
    std::vector<unit_t*> fields;for(auto* u:ptr(g_ui->st.player_units[11]))if(g_ui->unit_is_mineral_field(u)){fields.push_back(u);g_ui->set_unit_resources(u,333);}
    check(fields.size()>1,"Resource fixtures missing");execute(act(52,11,0,777,1));int changed=0;for(auto* u:fields)changed+=u->building.resource.resource_count==777;
    check(changed==1,"Modify Resource Amount ignored affected-count");
    auto* carrier=make(U::Protoss_Carrier,0,pos+xy(240,200));auto* reaver=make(U::Protoss_Reaver,0,pos+xy(360,200));
    execute(act(53,13,int(U::Protoss_Carrier),50,1));execute(act(53,13,int(U::Protoss_Reaver),50,1));
    check(g_ui->unit_interceptor_count(carrier)==4,"Carrier trigger hangar not limited to4");
    check(g_ui->unit_scarab_count(reaver)==5,"Reaver trigger hangar not limited to5");
    for(auto* u:ptr(carrier->carrier.inside_units)){check(u->fighter.parent==carrier&&!u->fighter.is_outside&&g_ui->u_completed(u)&&g_ui->us_hidden(u),"Invalid interceptor hangar links/state");}
    for(auto* u:ptr(reaver->reaver.inside_units)){check(u->fighter.parent==reaver&&!u->fighter.is_outside&&g_ui->u_completed(u)&&g_ui->us_hidden(u),"Invalid scarab hangar links/state");}
    check(test(cond(3,int(U::Protoss_Reaver),1)),"Bring incorrectly counted scarabs as Reavers");
    check(test(cond(3,int(U::Protoss_Scarab),5)),"Bring failed to count stored scarabs");
    g_ui->st.upgrade_levels[0][UpgradeTypes::Carrier_Capacity]=1;g_ui->st.upgrade_levels[0][UpgradeTypes::Reaver_Capacity]=1;
    execute(act(53,13,int(U::Protoss_Carrier),255,0));execute(act(53,13,int(U::Protoss_Reaver),255,0));
    check(g_ui->unit_interceptor_count(carrier)==8&&g_ui->unit_scarab_count(reaver)==10,"Hangar upgrades ignored");
    auto cid=g_ui->get_unit_id(carrier),rid=g_ui->get_unit_id(reaver);auto save=save_game();restore_game(save);
    carrier=g_ui->get_unit(cid);reaver=g_ui->get_unit(rid);
    check(carrier&&reaver&&g_ui->unit_interceptor_count(carrier)==8&&g_ui->unit_scarab_count(reaver)==10,"Hangar save/load lost children");
    for(int n=0;n<12;++n)native_step();check(g_ui->unit_interceptor_count(carrier)==8&&g_ui->unit_scarab_count(reaver)==10,"Hangar children vanished after simulation");
    auto* target=make(U::Terran_Command_Center,1,reaver->position+xy(150,100));
    g_ui->st.alliances[0][1]=g_ui->st.alliances[1][0]=0;
    g_ui->set_unit_order(carrier,g_ui->get_order_type(Orders::CarrierFight),target);g_ui->set_unit_order(reaver,g_ui->get_order_type(Orders::ReaverAttack),target);
    bool launched=false,fired=false;for(int n=0;n<240;++n){native_step();launched|=carrier->carrier.outside_count>0;fired|=g_ui->unit_scarab_count(reaver)<10;}
    check(launched,"Trigger-created interceptors cannot launch");check(fired,"Trigger-created scarabs cannot fire");
    std::cout<<"PASS RemoveAt/resource affected-counts, real Carrier/Reaver hangars, caps/upgrades, Bring, save/load and ammunition used in combat\n";
}
static void properties() {
    setup();auto pos=home();auto* location=make(U::Terran_Marine,0,pos+xy(400,300));xy where=location->position;g_ui->hide_unit(location);g_ui->kill_unit(location);
    g_ui->st.locations.push_back({{where-xy(16,16),where+xy(16,16)},0});
    g_campaign->properties.assign(1280,0);auto* b=g_campaign->properties.data();b[2]=2|32;b[5]=50;b[12]=2;b[13]=1;
    for(int type:{11,44}){
        auto a=act(type,0,int(U::Protoss_Carrier),1,1);a.location=2;a.flags=0;execute(a);
        int found=0;for(auto* u:ptr(g_ui->st.player_units[0]))if(g_ui->unit_is(u,U::Protoss_Carrier)&&!g_ui->unit_dying(u)){
            ++found;check(g_ui->unit_interceptor_count(u)==2,"UPRP hangar not narrowed to low byte");check(u->hp==u->unit_type->hitpoints/2,"Create properties not applied without editor flag");
            g_ui->hide_unit(u);g_ui->kill_unit(u);
        }check(found==1,"Create action failed");
    }
    b[2]=2;b[5]=0;auto a=act(11,0,int(U::Terran_Marine),1,1);a.location=2;execute(a);
    for(auto* u:ptr(g_ui->st.player_units[0]))if(g_ui->unit_is(u,U::Terran_Marine)&&!g_ui->unit_dying(u))check(u->hp.raw_value==1,"Zero-percent UPRP HP should retain1/256 point");
    std::cout<<"PASS both Create actions apply UPRP slot, low-byte hangar, percentages and minimum HP\n";
}
static void death_accounting() {
    setup();auto pos=home();auto* killer=make(U::Terran_Marine,1,pos+xy(240,240));
    for(int action:{22,23,24,25}){
        auto* victim=make(U::Terran_Ghost,0,pos+xy(300,240));auto id=g_ui->get_unit_id(victim);
        execute(act(action,13,int(U::Terran_Ghost),0,0));
        check(g_ui->unit_dying(g_ui->get_unit(id)),"Script kill/remove did not affect fixture");
        check(test(cond(15,int(U::Terran_Ghost),0)),"Script kill changed Deaths counter");
        check(g_campaign->score_lost[0]==0,"Script kill changed units-lost score");
    }
    auto* victim=make(U::Terran_Ghost,0,pos+xy(380,240));
    execute(act(45,13,int(U::Terran_Ghost),0x7fffffff));
    g_ui->unit_deal_damage(victim,fp8::integer(5000),killer,1);
    check(test(cond(15,int(U::Terran_Ghost),0x80000000)),"Combat death failed unsigned increment");
    check(test(cond(15,230,1))&&test(cond(15,229,1)),"Combat death missing class totals");
    execute(act(45,13,230,9));execute(act(45,13,231,5));
    check(test(cond(15,229,14)),"Any Unit did not sum Men and Buildings loss counters");
    execute(act(45,13,229,100));check(test(cond(15,229,14)),"Set Deaths incorrectly wrote Any Unit");
    auto* real=make(U::Protoss_Zealot,0,pos+xy(400,350));auto* fake=g_ui->create_hallucination(real,0);check(fake,"Hallucination fixture failed");
    check(test(cond(3,int(U::Protoss_Zealot),1)),"Bring counted a hallucination");
    std::cout<<"PASS trigger kills/removals leave death/score counters alone, natural unsigned death increments, unit classes and hallucination exclusion\n";
}
static void scheduling() {
    setup();auto add=act(45,13,int(U::Terran_Civilian),1,8),preserve=act(3),wait=act(4);wait.time_n=84;
    add_trigger(0,{add,wait,add,preserve});add_trigger(1,{add,preserve});
    g_ui->process_triggers();check(g_campaign->deaths[0][int(U::Terran_Civilian)]==1,"Wait failed to suspend action chain");
    check(g_campaign->deaths[1][int(U::Terran_Civilian)]==1,"Player wait blocked another player");
    auto save=save_game();restore_game(save);
    g_ui->process_triggers();g_ui->process_triggers();check(g_campaign->deaths[0][int(U::Terran_Civilian)]==1,"Wait resumed early after save/load");
    g_ui->process_triggers();check(g_campaign->deaths[0][int(U::Terran_Civilian)]==2,"Wait did not resume its next action");
    g_ui->st.trigger_timer=0;g_ui->process_triggers();check(g_campaign->deaths[0][int(U::Terran_Civilian)]==3,"Preserved trigger did not restart");
    for(auto timing:std::vector<std::pair<int,int>>{{0,2},{42,2},{1000,25}}){
        setup();wait.time_n=timing.first;add_trigger(0,{wait,add});g_ui->process_triggers();
        for(int i=1;i<=timing.second;++i){g_ui->process_triggers();check(g_campaign->deaths[0][int(U::Terran_Civilian)]==(i==timing.second?1:0),"Wait has wrong frame cadence");}
    }
    setup();wait.time_n=0;add_trigger(0,{add,preserve});add_trigger(1,{wait,preserve});add_trigger(1,{wait,preserve});
    auto& game=const_cast<game_state&>(g_ui->game_st);
    for(size_t t=1;t<3;++t){for(size_t a=0;a<63;++a)game.triggers[t].actions[a]=wait;game.triggers[t].actions[63]=preserve;}
    for(int frame=0;frame<=132;++frame){g_ui->process_triggers();check(g_campaign->deaths[0][int(U::Terran_Civilian)]==1+frame/2,"Stacked hyper triggers did not retain shared2-frame cadence");}
    setup();g_ui->st.current_frame=15;check(test(cond(12,0,0)),"Elapsed Time advanced before16frames");g_ui->st.current_frame=16;check(test(cond(12,0,1)),"Elapsed Time is not16frames per second");
    auto timer=act(14);timer.time_n=1;execute(timer);g_ui->st.current_frame=0;
    for(int i=0;i<16;++i){g_campaign->campaign_tick();++g_ui->st.current_frame;check(g_campaign->countdown_ms==(i<15?1000:0),"Countdown is not16frames per second");}
    timer.time_n=bits(0xffffffff);execute(timer);check(g_campaign->countdown_ms==359999000,"Countdown maximum incorrect");
    execute(act(54));auto before=g_campaign->countdown_ms;for(int i=0;i<16;++i){g_campaign->campaign_tick();++g_ui->st.current_frame;}check(g_campaign->countdown_ms==before,"Pause Timer ignored");
    execute(act(55));for(int i=0;i<16;++i){g_campaign->campaign_tick();++g_ui->st.current_frame;}check(g_campaign->countdown_ms==before-1000,"Unpause Timer ignored");
    setup();add_trigger(0,{act(56)});add_trigger(1,{add,preserve});g_ui->process_triggers();
    check(g_ui->st.players[0].victory_state==5,"Draw action not applied");check(g_ui->st.players[1].victory_state==2,"Draw did not settle remaining players' results");
    g_ui->st.trigger_timer=0;g_ui->process_triggers();check(g_ui->st.players[0].victory_state==5&&g_ui->st.players[1].victory_state==2,"Subsequent pass reset settled results");
    setup();add_trigger(0,{act(1),act(2)});add_trigger(1,{act(56)});add_trigger(2,{act(1)});g_ui->process_triggers();
    for(int p=0;p<3;++p)check(g_ui->st.players[p].victory_state==5,"All-winner pass did not draw, or later Defeat replaced Victory");
    std::cout<<"PASS per-player waits, classic2-frame hyper cadence, preserved resumption/save/load,16-frame clocks, countdown pause/clamp and result settlement\n";
}
int main(int argc,char** argv){try{
    std::cout.setf(std::ios::unitbuf);check(argc==2,"Usage: native-ums-triggers89 CORE_MPQ_DIRECTORY");std::string p=argv[1];
    open_archive(0,p+"/STARDAT.MPQ");open_archive(1,p+"/BROODAT.MPQ");open_archive(2,p+"/patch_rt.mpq");
    counters();extremes();counts_and_hangars();properties();death_accounting();scheduling();close_game();std::cout<<"PASS "<<checks<<" UMS trigger checks\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<"\n";return 1;}}
