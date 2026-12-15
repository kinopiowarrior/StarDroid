// E06/E07. Usage: native_construction_damage194 CORE_DIR gameplay113-stopped.scx
// SCR behavior references: UnitTerranConstructionTest, UnitAddonsTest,
// UnitDamageTest and UnitPhaseLurkerHitHistoryTest. sc4j: SplashDamageTest.
#include "../native/runtime.cpp"
#include <iostream>
using namespace bwgame;
using U=UnitTypes;
using O=Orders;
static void expect(bool ok, const char* why) {
    if(!ok) throw std::runtime_error(why);
}
static unit_t* add(U type,int owner,xy pos) {
    auto* unit=g_ui->create_completed_unit(g_ui->get_unit_type(type),pos,owner);
    expect(unit,"Could not place fixture unit");
    unit->sprite->visibility_flags=255;
    return unit;
}
static unit_t* find_live(int owner,U type) {
    for(auto* u:ptr(g_ui->st.player_units[owner]))
        if(g_ui->unit_is(u,type)&&!g_ui->unit_dying(u)) return u;
    return nullptr;
}
static void steps(int count) {
    for(int frame=0;frame<count;++frame) native_step();
}
static void reset(const std::string& map) {
    close_game();
    open_archive(3,map);
    int races[8]={1,1},slots[8]={1,2};
    configured_init(640,480,0,races,slots,2,true,false,false,nullptr,false,false,true);
    g_ui->competitive=false;
    steps(12);
}
static void construction(const std::string& map) {
    reset(map);
    a_vector<unit_t*> workers;
    for(auto* u:ptr(g_ui->st.player_units[0])) if(g_ui->unit_is(u,U::Terran_SCV)) workers.push_back(u);
    expect(workers.size()==2,"Wrong SCV fixture");
    if(workers[0]->position.y>workers[1]->position.y) std::swap(workers[0],workers[1]);
    auto* first=workers[0];
    auto* second=workers[1];
    action_state actions;
    action_functions input(g_ui->st,actions);
    const auto* type=g_ui->get_unit_type(U::Terran_Supply_Depot);
    int minerals=g_ui->st.current_minerals[0];
    input.action_select(0,first);
    expect(input.action_build(0,g_ui->get_order_type(O::PlaceBuilding),type,{24,16}),"SCV build order rejected");
    steps(208);
    auto* depot=find_live(0,U::Terran_Supply_Depot);
    expect(depot&&!g_ui->u_completed(depot)&&depot->connected_unit==first,"First SCV failed to build");
    expect(g_ui->st.current_minerals[0]==minerals-type->mineral_cost,"Building price not paid exactly once");
    auto default_order=[&](unit_t* scv){
        return g_ui->get_default_order(g_ui->default_action(scv),scv,depot->position,depot,nullptr);
    };
    expect(default_order(second)!=g_ui->get_order_type(O::ConstructingBuilding),"Second SCV could steal active construction");
    expect(input.action_stop(0,false),"SCV stop rejected");
    steps(100);
    auto* enemy=find_live(1,U::Terran_SCV);
    expect(enemy&&default_order(enemy)!=g_ui->get_order_type(O::ConstructingBuilding),"Enemy could resume construction");
    expect(default_order(second)==g_ui->get_order_type(O::ConstructingBuilding),"Idle construction cannot be resumed");
    auto remaining=depot->remaining_build_time;
    input.action_select(0,second);
    expect(input.action_default_order(0,depot->position,depot,nullptr,false),"Resume order refused");
    steps(200);
    expect(depot->connected_unit==second&&depot->remaining_build_time<remaining,"Replacement SCV failed to resume");
    expect(g_ui->st.current_minerals[0]==minerals-type->mineral_cost,"Resuming charged the build price again");
    input.action_select(0,depot);
    expect(input.action_cancel_building_unit(0)&&g_ui->unit_dying(depot),"Cancel failed");
    int after=minerals-type->mineral_cost+3*type->mineral_cost/4;
    expect(g_ui->st.current_minerals[0]==after,"Wrong construction refund");
    input.action_cancel_building_unit(0);
    expect(g_ui->st.current_minerals[0]==after,"Repeated cancel credited the refund twice");
    // A gas-cost structure checks both ledgers and the old owner's refund.
    const auto* factory_type=g_ui->get_unit_type(U::Terran_Factory);
    auto* factory=g_ui->create_unit(factory_type,{1152,448},0);
    expect(factory&&!g_ui->u_completed(factory)&&g_ui->u_grounded_building(factory),"Fixture did not create an unfinished factory");
    int gas=g_ui->st.current_gas[0];
    input.action_select(0,factory);
    expect(input.action_cancel_building_unit(0),"Factory cancel refused");
    expect(g_ui->st.current_minerals[0]==after+3*factory_type->mineral_cost/4
        &&g_ui->st.current_gas[0]==gas+3*factory_type->gas_cost/4,"Wrong mineral/gas refund on a Factory");
    std::cout<<"PASS paid construction, exclusive builder, stop and replacement, and single 75% mineral/gas refunds\n";
}
static void addons(const std::string& map) {
    reset(map);
    const auto* cc_type=g_ui->get_unit_type(U::Terran_Command_Center);
    const auto* silo_type=g_ui->get_unit_type(U::Terran_Nuclear_Silo);
    xy pos{1152,448};
    auto* cc=add(U::Terran_Command_Center,0,pos);
    xy addon_pos=cc->position-cc_type->placement_size/2+silo_type->addon_position+silo_type->placement_size/2;
    auto* silo=add(U::Terran_Nuclear_Silo,1,addon_pos);
    auto* missile=add(U::Terran_Nuclear_Missile,1,addon_pos);
    g_ui->hide_unit(missile);
    silo->building.silo.nuke=missile;
    silo->building.silo.ready=true;
    missile->connected_unit=silo;
    auto id=g_ui->get_unit_id(missile);
    g_ui->find_and_connect_addon(cc);
    expect(!cc->building.addon&&silo->owner==1&&missile->owner==1,"Landing captured an occupied enemy silo");
    g_ui->give_unit_to(silo,11);
    expect(missile->owner==11,"Abandoned silo lost its stored missile ownership");
    g_ui->find_and_connect_addon(cc);
    expect(cc->building.addon==silo&&silo->owner==0&&silo->sprite->owner==0,"Neutral silo reconnection failed");
    expect(g_ui->has_ready_nuke(0)&&g_ui->get_unit_id(silo->building.silo.nuke)==id&&missile->owner==0,"Stored missile identity/readiness/ownership changed on reconnection");
    g_ui->building_abandon_addon(cc);
    expect(!cc->building.addon&&silo->owner==11&&missile->owner==11,"Abandon did not release silo and missile");
    std::cout<<"PASS enemy silo untouched, neutral addon attaches and transfers its stored missile, detach releases both\n";
}
static void damage(const std::string& map) {
    reset(map);
    auto* source=add(U::Protoss_Probe,0,{340,1400});
    auto* probe=add(U::Protoss_Probe,1,{440,1400});
    auto& world=g_ui->st;
    world.upgrade_levels[1][UpgradeTypes::Protoss_Plasma_Shields]=1;
    world.upgrade_levels[1][UpgradeTypes::Protoss_Ground_Armor]=2;
    auto hit=[&](WeaponTypes weapon,int amount,int divisor=1){
        g_ui->weapon_deal_damage(g_ui->get_weapon_type(weapon),fp8::integer(amount),divisor,probe,0_dir,source,0);
    };
    probe->hp=fp8::integer(20);
    probe->shield_points=fp8::integer(20);
    hit(WeaponTypes::Particle_Beam,5);
    expect(probe->shield_points==fp8::integer(16)&&probe->hp==fp8::integer(20),"Shields did not absorb after plasma armor");
    probe->shield_points=fp8::integer(3);
    hit(WeaponTypes::Arclite_Cannon,16);
    expect(probe->shield_points==0_fp8&&probe->hp==fp8::integer(15),"Spillover missed armor before explosive size factor");
    probe->acid_spore_count=2;
    hit(WeaponTypes::Particle_Beam,10,2);
    expect(probe->hp==fp8::integer(10),"Acid spores or damage divisor applied out of order");
    probe->acid_spore_count=0;
    hit(WeaponTypes::Particle_Beam,0);
    expect(probe->hp==fp8::from_raw(10*256-128),"Fully armored hit did not deal half a point");
    probe->hp=fp8::integer(3);
    int kills=source->kill_count;
    hit(WeaponTypes::Particle_Beam,5);
    expect(probe->hp==0_fp8&&g_ui->unit_dying(probe)&&source->kill_count==kills+1,"Exact lethal hit failed");
    hit(WeaponTypes::Particle_Beam,5);
    expect(probe->hp==0_fp8&&source->kill_count==kills+1,"Dead target counted twice");
    std::cout<<"PASS shields, plasma armor, body armor, size multiplier, acid spores, divisor, minimum damage, lethal credit once\n";
}
static void spines(const std::string& map,bool modern) {
    reset(map);
    g_ui->st.game->updated_rules194=modern;
    auto* caster=add(U::Zerg_Lurker,0,{496,1400});
    auto* own=add(U::Zerg_Zergling,0,{560,1400});
    auto* bystander=add(U::Zerg_Zergling,0,{560,1412});
    auto* enemy=add(U::Zerg_Zergling,1,{572,1400});
    auto* ally=add(U::Zerg_Zergling,2,{560,1388});
    g_ui->st.alliances[0][2]=1;
    auto initial=own->hp;
    auto caster_hp=caster->hp;
    bullet_t b{};
    b.owner=0;
    b.bullet_owner_unit=caster;
    b.bullet_target=own;
    b.sprite=own->sprite;
    b.weapon_type=g_ui->get_weapon_type(WeaponTypes::Subterranean_Spines);
    g_ui->bullet_hit(&b);
    auto first=enemy->hp;
    expect(first<initial&&ally->hp==first,"Spines failed splash for other owners");
    expect(bystander->hp==initial&&caster->hp==caster_hp,"Spines damaged own bystander or source");
    expect(own->hp==(modern?first:initial),"Explicit same-owner target disagrees with rules revision");
    g_ui->bullet_hit(&b);
    expect(enemy->hp==first&&own->hp==(modern?first:initial),"Lurker hit history allowed a duplicate");
    auto& history=g_ui->st.recent_lurker_hits;
    for(auto& window:history) window.clear();
    auto& current=history[g_ui->st.recent_lurker_hit_current_index];
    for(unsigned i=0;i<16;++i) current.emplace_back(1000+i,900);
    b.bullet_target=enemy;
    enemy->hp=fp8::integer(100);
    g_ui->bullet_hit(&b);
    auto once=enemy->hp;
    g_ui->bullet_hit(&b);
    expect(once<fp8::integer(100)&&enemy->hp<once&&current.size()==16,"Full hit-history window discarded damage or exceeded capacity");
    std::cout<<"PASS Lurker explicit target, bystanders, allies, duplicates and saturated window with engine "<<(modern?194:193)<<"\n";
}
int main(int argc,char** argv) {
    try {
        expect(argc==3,"Expected CORE_DIR and gameplay113-stopped.scx");
        const std::string core=argv[1],map=argv[2];
        open_archive(0,core+"/StarDat.mpq");open_archive(1,core+"/BrooDat.mpq");open_archive(2,core+"/patch_rt.mpq");
        construction(map); addons(map); damage(map); spines(map,false); spines(map,true);
        close_game();return 0;
    } catch(const std::exception& e) {std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}
}
