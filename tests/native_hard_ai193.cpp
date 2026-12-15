// Usage: native_hard_ai193 GAME_FILES flat.scx (from tests/create_gameplay113.py).
#include "../native/runtime.cpp"
#include <iostream>

using namespace bwgame;
using U = UnitTypes;
using O = Orders;
static void require(bool ok, const char* message) {
    if (!ok) throw std::runtime_error(message);
}
static void setup(const std::string& map, int race) {
    close_game();
    open_archive(3, map);
    int races[8] = {1,race}, controllers[8] = {1,2};
    configured_init(640,480,0,races,controllers,2,true,false,false);
    g_ui->competitive=false;
    g_campaign->threads.clear();
    g_campaign->spawned.clear();
    for (int p=0;p<12;++p) {
        a_vector<unit_t*> remove;
        for(auto* unit:ptr(g_ui->st.player_units[p])) if(!g_ui->ut_turret(unit)) remove.push_back(unit);
        for(auto* unit:remove) if(!g_ui->unit_dying(unit)) g_ui->kill_unit(unit);
    }
    for(int i=0;i<96;++i) g_ui->state_functions::next_frame();
    g_campaign->towns={};
    for(auto& towns:g_campaign->extra_towns) towns.clear();
    g_campaign->melee_ai=true;
    g_campaign->melee_ai_level=2;
    g_campaign->towns[1].active=true;
    g_campaign->towns[1].center={256,256};
    g_ui->st.players[1].controller=player_t::controller_computer_game;
    g_ui->st.alliances[1][0]=0;
}
static unit_t* add(U type, int owner, xy pos) {
    auto* u=g_ui->create_completed_unit(g_ui->get_unit_type(type),pos,owner);
    require(u,"Fixture unit placement failed");
    u->sprite->visibility_flags=255;
    if(g_ui->ut_building(u)) g_ui->u_set_status_flag(u,unit_t::status_flag_grounded_building);
    g_ui->u_unset_status_flag(u,unit_t::status_flag_disabled);
    return u;
}
static void fleet(const std::string& map) {
    setup(map,1);
    add(U::Terran_Starport,1,{256,256});
    add(U::Terran_Physics_Lab,1,{448,256});
    add(U::Terran_Command_Center,0,{1120,928});
    auto* ship=add(U::Terran_Battlecruiser,1,{256,480});
    g_campaign->ai_attack(1,true);
    require(!g_campaign->ai_attacking_any115(1,ship),"Hard AI sent a lone new Battlecruiser");
    auto* second=add(U::Terran_Battlecruiser,1,{352,480});
    auto* third=add(U::Terran_Battlecruiser,1,{448,480});
    g_campaign->ai_attack(1,true);
    for(auto* u:{ship,second,third})
        require(g_campaign->ai_attacking_any115(1,u)&&u->order_type->id==O::AttackMove
            &&u->order_target.pos==ship->order_target.pos,"Battlecruiser squad did not launch together");
    // Losses at the unit cap must not strand the last ship waiting for replacements.
    g_campaign->towns[1].attackers.clear();
    g_ui->kill_unit(second);
    g_ui->kill_unit(third);
    g_ui->set_unit_order(ship,g_ui->get_order_type(O::Guard));
    g_ui->st.supply_used[1][size_t(race_t::terran)]=fp1::integer(200);
    g_campaign->ai_attack(1,true);
    require(g_campaign->ai_attacking_any115(1,ship),"Supply cap stranded the last available Battlecruiser");
    std::cout<<"PASS Hard Battlecruiser squad waits, launches three to one objective, and releases the last ship at the supply cap\n";
}
static void nuke(const std::string& map) {
    setup(map,1);
    auto* ghost=add(U::Terran_Ghost,1,{384,640});
    auto* target=add(U::Zerg_Hatchery,0,{704,640});
    auto* silo=add(U::Terran_Nuclear_Silo,1,{256,320});
    require(!g_campaign->ai_hard_nuclear_strike(ghost),"Nuclear order without a missile");
    auto* missile=add(U::Terran_Nuclear_Missile,1,{256,320});
    g_ui->hide_unit(missile);
    missile->connected_unit=silo;
    silo->building.silo.nuke=missile;
    silo->building.silo.ready=true;
    target->sprite->visibility_flags=0;
    require(!g_campaign->ai_hard_nuclear_strike(ghost),"Ghost targeted a depot in fog");
    target->sprite->visibility_flags=255;
    auto* ally=add(U::Terran_Marine,1,{736,704});
    require(!g_campaign->ai_hard_nuclear_strike(ghost),"Ghost targeted a friendly in the blast");
    g_ui->kill_unit(ally);
    g_campaign->ai_combat_abilities(1);
    require(ghost->order_type->id==O::NukePaint,"Hard Ghost did not paint the exposed enemy depot");
    auto* another=add(U::Terran_Ghost,1,{416,704});
    require(!g_campaign->ai_hard_nuclear_strike(another),"Duplicate nuclear targeting");
    for(int i=0;i<360&&silo->building.silo.ready;++i) g_ui->state_functions::next_frame();
    require(!silo->building.silo.ready&&ghost->order_type->id==O::NukeTrack,"Silo failed to launch missile");
    std::cout<<"PASS Hard Ghost uses ready missile on a visible enemy depot, protects friendlies, avoids duplicate launches\n";
}
static void counter(const std::string& map) {
    setup(map,2);
    auto* templar=add(U::Protoss_High_Templar,1,{352,640});
    templar->energy=fp8::integer(200);
    game_load_functions rules(g_ui->player.st());
    rules.game_st.tech_available[1][TechTypes::Psionic_Storm]=true;
    g_ui->st.tech_researched[1][TechTypes::Psionic_Storm]=true;
    auto* lurker=add(U::Zerg_Lurker,0,{544,640});
    g_ui->u_set_status_flag(lurker,unit_t::status_flag_burrowed);
    g_ui->u_set_status_flag(lurker,unit_t::status_flag_requires_detector);
    lurker->detected_flags=0;
    require(!g_campaign->ai_area_spell(templar,O::CastPsionicStorm),"Storm targeted an undetected Lurker");
    lurker->detected_flags=2;
    require(g_campaign->ai_area_spell(templar,O::CastPsionicStorm),"Hard templar ignored a detected Lurker");
    require(templar->order_target.pos==lurker->position,"Storm aimed at wrong unit");
    std::cout<<"PASS Hard Storm on one burrowed Lurker only after detection\n";
}
static void detection(const std::string& map, int race, U responder) {
    setup(map,race);
    auto* escort=add(responder,1,{128,128});
    auto* victim=add(U::Terran_Marine,1,{1640,1550});
    auto* lurker=add(U::Zerg_Lurker,0,{1720,1600});
    g_ui->u_set_status_flag(lurker,unit_t::status_flag_burrowed);
    g_ui->u_set_status_flag(lurker,unit_t::status_flag_requires_detector);
    lurker->detected_flags=0;
    g_ui->set_unit_order(escort,g_ui->get_order_type(O::Guard));
    if(responder==U::Terran_Comsat_Station) {
        auto* parent=add(U::Terran_Command_Center,1,{288,192});
        g_ui->connect_addon(parent,escort);
        escort->energy=fp8::integer(100);
        game_load_functions rules(g_ui->player.st());
        rules.game_st.tech_available[1][TechTypes::Scanner_Sweep]=true;
    }
    g_campaign->on_scenario_attack(victim,lurker);
    O expected=responder==U::Terran_Comsat_Station?O::CastScannerSweep:O::Move;
    require(escort->order_type->id==expected&&escort->order_target.pos==lurker->position,
        "An unseen Lurker attack did not recruit the available detector or scan");
    std::cout<<"PASS hidden attack triggers detector or Comsat order for race "<<race<<'\n';
}
int main(int argc,char** argv) {
    try {
        require(argc==3,"Expected game files directory and flat map path");
        const std::string core=argv[1],map=argv[2];
        open_archive(0,core+"/StarDat.mpq");
        open_archive(1,core+"/BrooDat.mpq");
        open_archive(2,core+"/patch_rt.mpq");
        fleet(map); nuke(map); counter(map);
        detection(map,0,U::Zerg_Overlord);
        detection(map,2,U::Protoss_Observer);
        detection(map,1,U::Terran_Comsat_Station);
        close_game();
        return 0;
    } catch (const std::exception& e) {std::cerr<<e.what()<<'\n';return 1;}
}
