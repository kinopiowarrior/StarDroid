// Exercise production cards and touch orders against the original game data.
#include "../native/runtime.cpp"
#include <iostream>
using namespace bwgame;
using U = UnitTypes;
using C = play_ui;

static void check(bool condition, const char* why) {
    if (!condition) throw std::runtime_error(why);
}
static unit_t* spawn(U type, int x, int y) {
    auto* unit = g_ui->create_completed_unit(g_ui->get_unit_type(type), {x,y}, 0);
    check(unit != nullptr, "could not place test unit");
    unit->sprite->visibility_flags = 255;
    return unit;
}
static void select(std::initializer_list<unit_t*> units) {
    g_ui->current_selection_clear();
    for (auto* unit : units) g_ui->current_selection_add(unit);
    g_ui->on_selection(false);
    g_ui->refresh_card();
}
static bool has(C::cmd_act action) {
    g_ui->refresh_card();
    for (const auto& command : g_ui->card) if (command.act == action) return true;
    return false;
}
static void hangars(U type, U heroType, U childType) {
    auto* regular = spawn(type, 910, 1000);
    auto* hero = spawn(heroType, 1010, 1000);
    auto* child = g_ui->get_unit_type(childType);
    select({regular, hero});
    check(has(C::C_FIGHTER), "empty hangars lost ammo command");
    for (int i=0; i<5; ++i) hero->build_queue.push_back(child);
    select({hero});
    check(!has(C::C_FIGHTER), "full five-slot hero production queue exposes ammo action");
    select({hero, regular});
    check(has(C::C_FIGHTER), "primary full hides second producer's free slot");
    const int maxCount = g_ui->unit_is_carrier(regular) ? 4 : 5;
    for (int i=0; i<maxCount; ++i) regular->build_queue.push_back(child);
    check(!has(C::C_FIGHTER), "all full group exposes ammo action");
    regular->build_queue.clear();
    if (g_ui->unit_is_carrier(regular)) {
        regular->carrier.inside_count = 2;
        regular->carrier.outside_count = 2;
    } else regular->reaver.inside_count = maxCount;
    check(!has(C::C_FIGHTER), "all living ammo must count toward capacity");
    if (g_ui->unit_is_carrier(regular)) {
        regular->carrier.inside_count = regular->carrier.outside_count = 0;
    } else regular->reaver.inside_count = 0;
    hero->build_queue.clear();
    check(has(C::C_FIGHTER), "recovering a production slot should restore ammo action");
}
static void construction(U type, bool rally, int x, int y) {
    auto* b = spawn(type, x, y);
    g_ui->u_unset_status_flag(b, unit_t::status_flag_completed);
    select({b});
    check(has(C::C_CANCEL), "missing unfinished building cancel");
    check(has(C::C_RALLY)==rally, "unexpected unfinished building rally");
    for (auto& row : g_ui->card) check(row.act==C::C_CANCEL || row.act==C::C_RALLY,
                                       "unbuilt structure leaked an action");
    g_ui->u_set_status_flag(b, unit_t::status_flag_completed);
    check(!has(C::C_CANCEL), "completion did not change card");
    check(g_ui->card.size()>0, "complete structure has no actions");
}
static void recharge() {
    spawn(U::Protoss_Pylon, 702, 760);
    auto* battery = spawn(U::Protoss_Shield_Battery, 826, 765);
    auto* first = spawn(U::Protoss_Zealot, 965, 750);
    auto* second = spawn(U::Protoss_Probe, 955, 800);
    for (int i=0;i<24;++i) native_step();
    select({first, second});
    battery->energy = fp8::integer(200);
    auto startShield = fp8::integer(2);
    first->shield_points = second->shield_points = startShield;
    g_ui->center_on(battery->position);
    openbw_render(100);
    const xy pos = battery->position - g_ui->screen_pos;
    check(g_ui->select_get_unit_at(g_ui->screen_to_map(pos.x,pos.y))==battery, "battery touch fixture");
    check(openbw_touch_action(pos.x,pos.y)==1,"tap classified as selecting rather than recharge");
    command(4,pos.x,pos.y,0,0);
    openbw_render(g_ui->st.current_frame * 42.0);
    bool sawRecharge = false;
    for (int i=0;i<400;++i) {
        native_step();
        sawRecharge |= first->order_type->id==Orders::RechargeShieldsUnit;
        if(sawRecharge && battery->energy<fp8::integer(195)
            && first->shield_points>fp8::integer(10) && second->shield_points>fp8::integer(10)) break;
    }
    check(g_ui->current_selection.size()==2 && g_ui->primary_selected()!=battery,"tap replaced selected units");
    check(sawRecharge && first->shield_points>fp8::integer(10) && second->shield_points>fp8::integer(10)
        && battery->energy<fp8::integer(195),"units failed to move and recharge from battery energy");
    command(4,pos.x,pos.y,0,1);
    openbw_render(g_ui->st.current_frame * 42.0);
    check(g_ui->primary_selected()==battery,"explicit selection must still select the battery");
}
int main(int argc,char** argv) {
    try {
        check(argc==3, "expected Classic data directory and gameplay113-stopped.scx");
        std::string data=argv[1];
        open_archive(0,data+"/StarDat.mpq");open_archive(1,data+"/BrooDat.mpq");
        open_archive(2,data+"/patch_rt.mpq");open_archive(3,argv[2]);
        int races[8]={2,1},slots[8]={1,2};
        configured_init(640,480,0,races,slots,2,true,false,false,nullptr,false,false,true);
        g_ui->competitive=false;
        for(int i=0;i<16;++i)native_step();
        recharge();
        hangars(U::Protoss_Carrier,U::Hero_Gantrithor,U::Protoss_Interceptor);
        hangars(U::Protoss_Reaver,U::Hero_Warbringer,U::Protoss_Scarab);
        auto* interceptor=spawn(U::Protoss_Interceptor,1100,1040);
        select({interceptor});check(g_ui->card.empty(),"Interceptor has command buttons");
        construction(U::Terran_Barracks,true,1300,1200);
        construction(U::Terran_Engineering_Bay,false,1400,1400);
        construction(U::Zerg_Hatchery,true,700,1200);
        close_game();
        std::cout<<"PASS touch battery recharge, fighter command cards and construction cards\n";
    } catch(const std::exception& e) {std::cerr<<"FAIL "<<e.what()<<"\n";return 1;}
}
