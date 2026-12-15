#include "bwgame.h"
#include <iostream>
#include <stdexcept>

using namespace bwgame;
using U = UnitTypes;

struct order_fixture : state_functions {
    using state_functions::state_functions;
    std::map<const unit_t*, xy> homes;
    std::vector<int> messages;
    bool has_computer_town222(int owner) const override { return owner == 1 || owner == 3 || owner == 4; }
    bool scenario_ai_guard_home112(const unit_t* unit, xy& home) const override {
        auto it = homes.find(unit);
        if (it == homes.end()) return false;
        home = it->second;
        return true;
    }
    void on_worker_order_error223(const unit_t*, int message) override { messages.push_back(message); }

    unit_t* spawn(U type, int owner, xy pos) {
        auto* unit = create_completed_unit(get_unit_type(type), pos, owner);
        if (!unit) throw std::runtime_error("could not place unit");
        unit->sprite->visibility_flags = 255;
        u_unset_status_flag(unit, unit_t::status_flag_disabled);
        return unit;
    }
    void check(bool result, const char* name) {
        if (!result) throw std::runtime_error(name);
        std::cout << "PASS " << name << '\n';
    }
    void target_and_heal() {
        auto* arb = spawn(U::Protoss_Arbiter, 1, {1030,1010});
        auto* dan = spawn(U::Hero_Danimoth, 1, {1150,1040});
        auto* near = spawn(U::Terran_Marine, 0, {1080,1010});
        check(!unit_can_attack_target(arb,near) && unit_can_attack_target(dan,near), "26 AI Arbiter and Danimoth");
        st.players[1].controller = player_t::controller_occupied;
        check(unit_can_attack_target(arb,near), "26 human Arbiter");
        st.players[1].controller = player_t::controller_computer_game;
        auto* marine = spawn(U::Terran_Marine,1,{1000,1500});
        auto* ally = spawn(U::Terran_Science_Vessel,1,{1030,1500});
        auto* hostile = spawn(U::Terran_Marine,0,{1050,1500});
        auto* distant = spawn(U::Terran_Marine,0,{1220,1500});
        u_set_status_flag(distant,unit_t::status_flag_unreachable);
        u_set_status_flag(hostile,unit_t::status_flag_unreachable);
        check(cannot_chase223(marine,distant) && !cannot_chase223(marine,hostile), "27 weapon-range exception");
        u_set_status_flag(marine,unit_t::status_flag_ready_to_attack);
        marine->order_target = {ally->position,ally};
        attack_unit_reacquire_target(marine);
        check(marine->order_target.unit == ally, "28 explicit allied target");
        hostile->sprite->visibility_flags = 0;
        marine->order_target = {distant->position,distant};
        attack_unit_reacquire_target(marine);
        check(marine->order_target.unit != distant && find_acquire_target(marine) != distant,"27 retained/search target");
        u_unset_status_flag(distant, unit_t::status_flag_unreachable);
        set_unit_order(marine, get_order_type(Orders::AttackUnit), distant);
        marine->order_state = 1;
        marine->move_target.pos = marine->position;
        marine->move_target.unit = distant;
        u_set_status_flag(marine, unit_t::status_flag_immovable);
        attack_unit_move_in_range(marine);
        check(u_status_flag(distant,unit_t::status_flag_unreachable),"27 stopped hostile pursuit marks target");
        request_chase_clear223();
        const int reset = st.chase_clear_timer223;
        for (int tick=1; tick<reset; ++tick) advance_chase_clear223();
        check(u_status_flag(distant,unit_t::status_flag_unreachable),"27 waits for AI reset cadence");
        advance_chase_clear223();
        check(!u_status_flag(distant,unit_t::status_flag_unreachable) && st.chase_clear_timer223 == 301*7,"27 clears and rearms chase marker");
        auto* medic = spawn(U::Terran_Medic,1,{1000,1850});
        auto* hurt = spawn(U::Terran_Marine,1,{1430,1850});
        auto* allied = spawn(U::Terran_Marine,0,{1040,1850});
        hurt->hp = allied->hp = fp8::integer(10);
        st.alliances[1][0] = 1;
        check(find_medic_target(medic) == hurt, "29 AI Medic seeks distant owned patient");
        st.alliances[1][0] = 0;
        auto* mirage = spawn(U::Terran_Marine,1,{1010,1850});
        mirage->hp = fp8::integer(10);
        u_set_status_flag(mirage,unit_t::status_flag_hallucination);
        check(medic_can_heal_target(medic,mirage) && find_medic_target(medic) != mirage,"31 directed versus automatic heal");
        auto* first = spawn(U::Terran_Medic,1,{1100,1860});
        auto* patient = spawn(U::Terran_Marine,1,{1050,1850});
        first->hp = patient->hp = fp8::integer(10);
        set_unit_order(first,get_order_type(Orders::MedicHeal),patient);
        check(find_medic_target(medic) == first, "30 ongoing claim");
        set_unit_order(first,get_order_type(Orders::PlayerGuard));
        check(find_medic_target(medic) == patient, "30 released claim");
        queue_order_back(first,get_order_type(Orders::MedicHeal),{patient->position,patient});
        check(find_medic_target(medic) == first, "30 queued claim");
        for (auto* u : {first,patient,hurt}) u->hp = u->unit_type->hitpoints;
        homes[medic] = medic->position - xy{64,0};
        set_unit_order(medic,get_order_type(Orders::MedicIdle));
        order_MedicIdle(medic);
        check(medic->order_type->id == Orders::ComputerReturn && medic->order_target.pos == homes[medic], "37 guard Medic returns exactly home");
        homes[medic] = medic->position;
        order_ComputerReturn112(medic);
        check(medic->order_type->id == Orders::Guard,"37 arrival re-enters the guard controller");
        order_Guard(medic);
        medic->main_order_timer = 0;
        order_GuardPost112(medic);
        check(medic->order_type->id == Orders::ComputerAI,"37 guard at home returns to the AI controller");
        set_unit_order(medic,get_order_type(Orders::MedicIdle));
        order_MedicIdle(medic);
        check(medic->order_type->id == Orders::MedicIdle, "37 at-post control");
        homes.erase(medic);
        order_MedicIdle(medic);
        check(medic->order_type->id == Orders::ComputerAI, "37 unassigned army Medic");
    }
    void guard_and_respond() {
        auto* hostile = spawn(U::Terran_Marine,0,{1100,1400});
        auto* arb = spawn(U::Protoss_Arbiter,0,{1120,1430});
        auto* barracks = create_unit(get_unit_type(U::Terran_Barracks),{1000,1400},1);
        if (!barracks) throw std::runtime_error("Barracks placement");
        barracks->hp = fp8::integer(251);
        unit_deal_damage(barracks,fp8::integer(1),hostile,0);
        check(!unit_dying(barracks) && barracks->hp == fp8::integer(250),"32 quarter-HP boundary");
        u_set_status_flag(hostile,unit_t::status_flag_passively_cloaked);
        check(ai_defence_source223(barracks,hostile) == arb,"33 threat redirected to enemy regular Arbiter");
        u_set_status_flag(hostile,unit_t::status_flag_burrowed);
        check(ai_defence_source223(barracks,hostile) == hostile,"33 burrowed exception");
        u_unset_status_flag(hostile,unit_t::status_flag_burrowed);
        auto* worker = spawn(U::Terran_SCV,0,{1140,1430});
        unit_deal_damage(barracks,fp8::integer(1),worker,0);
        check(!unit_dying(barracks),"32 worker attack exception");
        unit_deal_damage(barracks,fp8::integer(1),hostile,0);
        check(unit_dying(barracks), "32 unfinished AI building cancelled");
        auto* guard = spawn(U::Terran_Firebat,1,{1750,1800});
        homes[guard] = guard->position - xy{80,0};
        order_Guard(guard);
        check(guard->order_type->id == Orders::GuardPost,"34 guard returns to guard AI");
        homes.erase(guard);
        order_Guard(guard);
        check(guard->order_type->id == Orders::ComputerAI,"34 army returns to military AI");
        auto* air = spawn(U::Terran_Wraith,0,{1780,1830});
        set_unit_order(guard,get_order_type(Orders::PlayerGuard));
        homes[guard] = guard->position - xy{80,0};
        on_hit_change_target(guard,air);
        check(guard->order_type->id == Orders::PlayerGuard,"36 displaced guard does not flee");
        homes[guard] = guard->position;
        on_hit_change_target(guard,air);
        check(guard->order_type->id == Orders::Move,"36 guard at home still flees");
        auto* dragoon = spawn(U::Protoss_Dragoon,1,{1800,1350});
        auto* battery = spawn(U::Protoss_Shield_Battery,1,{1850,1400});
        battery->energy = fp8::integer(150);
        dragoon->shield_points = fp8::integer(4);
        for (auto order : {Orders::RechargeShieldsUnit,Orders::Pickup4,Orders::PlayerGuard}) {
            set_unit_order(dragoon,get_order_type(order),battery);
            check(unit_can_use_shield_battery(dragoon,battery) == (order == Orders::PlayerGuard),"35 active battery/pickup exclusions");
        }
        queue_order_back(dragoon,get_order_type(Orders::RechargeShieldsUnit),{battery->position,battery});
        check(!unit_can_use_shield_battery(dragoon,battery),"35 queued recharge");
        auto* escort = spawn(U::Terran_Marine,1,{401,1200});
        auto* leader = spawn(U::Terran_Marine,1,{800,1200});
        set_unit_order(escort,get_order_type(Orders::Follow),leader);
        order_Follow(escort);
        check(escort->order_type->id==Orders::ComputerAI,"40 full-health AI stops following");
        escort->hp = fp8::integer(30);
        set_unit_order(escort,get_order_type(Orders::Follow),leader);
        order_Follow(escort);
        check(escort->order_type->id==Orders::Follow,"40 wounded AI continues");
        auto* chassis = spawn(U::Terran_Goliath,1,{700,1600});
        u_set_status_flag(hostile,unit_t::status_flag_invincible);
        set_unit_order(chassis,get_order_type(Orders::StayInRange),hostile);
        order_StayInRange(chassis);
        check(chassis->order_type->id==Orders::ComputerAI,"41 AI ends invalid StayInRange");
        st.players[1].controller = player_t::controller_occupied;
        set_unit_order(chassis,get_order_type(Orders::StayInRange),hostile);
        order_StayInRange(chassis);
        check(chassis->order_type->id==Orders::Move,"41 human still pursues");
        st.players[1].controller = player_t::controller_computer_game;
    }
    void transport() {
        auto* ship=spawn(U::Terran_Dropship,5,{640,760});
        auto* cargo=spawn(U::Terran_Marine,5,{645,760});
        set_unit_order(cargo,get_order_type(Orders::PlayerGuard));
        set_unit_order(ship,get_order_type(Orders::PickupTransport),cargo);
        order_PickupTransport(ship);
        check(cargo->order_type->id==Orders::PlayerGuard && ship->order_type->id==Orders::ComputerAI,"38 guarding passenger refuses pickup");
        set_unit_order(cargo,get_order_type(Orders::Pickup4),xy{800,620});
        set_unit_order(ship,get_order_type(Orders::PickupTransport),cargo);
        order_PickupTransport(ship);
        check(ship->order_type->id==Orders::PickupTransport,"38 requested pickup accepted");
        unit_load_target(ship,cargo);
        // Use the map terrain and passenger's real footprint to find a clear, level 256px run.
        xy dest;
        for(int y=160;y<1800&&!dest.x;y+=64) for(int x=128;x<1650;x+=64) {
            xy from{x,y}, to{x+256,y};
            if(!get_region_at(from)->walkable() || !unit_type_can_fit_at(cargo->unit_type,from)) continue;
            move_unit(ship,from);
            if(can_drop_early223(ship,to,256)) {dest=to;break;}
        }
        check(dest.x!=0,"39 flat landing with passenger clearance exists");
        set_unit_order(ship,get_order_type(Orders::MoveUnload),dest);
        order_MoveUnload(ship);
        check(ship->order_type->id==Orders::Unload,"39 military early drop");
        auto* worker=spawn(U::Terran_SCV,5,ship->position);
        unit_load_target(ship,worker);
        set_unit_order(ship,get_order_type(Orders::MoveUnload),dest);
        order_MoveUnload(ship);
        check(ship->order_type->id==Orders::MoveUnload,"39 worker passenger defers landing");
        u_set_status_flag(ship,unit_t::status_flag_disabled);
        set_unit_order(ship,get_order_type(Orders::Unload));
        ship->main_order_timer=0;
        order_Unload(ship);
        check(ship->order_type->id==Orders::MoveUnload && !loaded_units(ship).empty(),"42 blocked AI drop chooses a regional retry");
        st.players[5].controller=player_t::controller_occupied;
        set_unit_order(ship,get_order_type(Orders::Unload));
        order_Unload(ship);
        check(ship->order_type->id!=Orders::MoveUnload,"42 blocked human drop stops");
        auto* foot=spawn(U::Terran_Marine,6,{400,585});
        auto* ride=spawn(U::Terran_Dropship,6,{525,585});
        auto select=[&](Orders order,xy target,int hp) {
            set_unit_order(foot,get_order_type(Orders::Pickup4),xy{800,620});
            set_unit_order(ride,get_order_type(order),target);
            ride->hp=fp8::integer(hp);
            order_pickup_wait(foot);
        };
        select(Orders::PlayerGuard,{},80);
        check(!foot->order_target.unit && foot->order_type->id!=Orders::Pickup4,"43 rejects damaged Dropship");
        select(Orders::PlayerGuard,{},112);
        check(foot->order_target.unit==ride,"43 integer three-quarter threshold");
        select(Orders::MoveUnload,{800,620},150);
        check(foot->order_target.unit==ride,"44 same-region itinerary accepted");
        xy other;
        for (const auto& r:game_st.regions.regions) if(r.walkable() && &r!=get_region_at({800,620})) {other=to_xy(r.center);break;}
        select(Orders::MoveUnload,other,150);
        check(!foot->order_target.unit && foot->order_type->id==Orders::Pickup4,"44 different-region itinerary waits");
        select(Orders::Unload,{},150);
        check(!foot->order_target.unit && foot->order_type->id==Orders::Pickup4,"44 busy transport does not end pickup");
        auto* shuttle=spawn(U::Protoss_Shuttle,6,{620,640});
        shuttle->hp=fp8::integer(40);
        shuttle->shield_points=fp8::integer(59);
        select(Orders::PlayerGuard,{},80);
        check(!foot->order_target.unit,"43 low HP and incomplete shields");
        shuttle->shield_points=fp8::integer(60);
        select(Orders::PlayerGuard,{},80);
        check(foot->order_target.unit==shuttle,"43 full shields on injured Shuttle");
    }
    void workers() {
        auto* scv=spawn(U::Terran_SCV,4,{1020,920});
        auto* go=spawn(U::Terran_Goliath,4,{1100,920});
        go->hp=fp8::integer(80);
        set_unit_order(go,get_order_type(Orders::PlayerGuard));
        set_unit_order(scv,get_order_type(Orders::Repair),go);
        order_Repair(scv);
        check(scv->order_type->id!=Orders::Repair,"149 movable AI patient must cooperate");
        set_unit_order(go,get_order_type(Orders::Follow),scv);
        st.current_minerals[4]=st.current_gas[4]=100;
        set_unit_order(scv,get_order_type(Orders::Repair),go);
        order_Repair(scv);
        check(scv->order_type->id==Orders::Repair && messages.empty(),"149 reciprocal patient and funded repair");
        for (int resource=0;resource<2;++resource) {
            st.current_minerals[4]=resource?100:0;
            st.current_gas[4]=resource?0:100;
            set_unit_order(scv,get_order_type(Orders::Repair),go);
            order_Repair(scv);
            check(messages.size()==1 && messages.back()==0x352+resource,"186 initial repair advisor");
            messages.clear();
            scv->order_state=9;
            scv->worker.repair_timer=0;
            order_Repair(scv);
            check(messages.empty() && scv->order_type->id!=Orders::Repair,"186 ongoing repair stops silently");
        }
        auto* depot=spawn(U::Terran_Command_Center,4,{900,1500});
        for(int human=0;human<2;++human) for(int flag:{1,2}) {
            st.players[4].controller=human?player_t::controller_occupied:player_t::controller_computer_game;
            auto* worker=spawn(U::Terran_SCV,4,{1000+100*human,1320+50*flag});
            worker->carrying_flags=flag;
            worker->worker.resources_carried=8;
            set_unit_order(worker,get_order_type(flag==1?Orders::ReturnGas:Orders::ReturnMinerals),depot);
            worker->order_state=1;
            worker->move_target.pos=worker->position;
            u_unset_status_flag(worker,unit_t::status_flag_immovable);
            order_ReturnMinerals(worker);
            auto expected=human?(flag==1?Orders::MoveToGas:Orders::MoveToMinerals):Orders::ComputerAI;
            check(!worker->carrying_flags && worker->order_type->id==expected,"150 deposit with human and computer resource assignments");
            st.players[3].controller=st.players[4].controller;
            auto* lone=spawn(U::Terran_SCV,3,{1300+100*human,1200+flag*50});
            lone->carrying_flags=flag;
            lone->worker.resources_carried=8;
            auto order=flag==1?Orders::ReturnGas:Orders::ReturnMinerals;
            set_unit_order(lone,get_order_type(order));
            order_ReturnMinerals(lone);
            if (lone->order_type->id == Orders::ResetHarvestCollision) order_ResetHarvestCollision(lone);
            check(lone->carrying_flags==flag && lone->order_type->id==(human?order:Orders::ComputerAI) &&
                (!human || lone->order_process_timer==75),"151 missing depot with both cargo types");
        }
        auto* nydus=spawn(U::Zerg_Nydus_Canal,4,{1560,1630});
        set_unit_order(nydus,get_order_type(Orders::BuildNydusExit),depot->position);
        order_BuildNydusExit(nydus);
        check(messages.size()==1 && messages.back()==0x358 && !nydus->building.nydus.exit,"187 blocked Nydus exit execution");
        st.game->retail_parity223=false;
        check(!has_order_ai223(go),"legacy save disables new order behavior");
        messages.clear();
        set_unit_order(nydus,get_order_type(Orders::BuildNydusExit),depot->position);
        order_BuildNydusExit(nydus);
        check(messages.empty(),"legacy Nydus behavior");
    }
};

int main(int argc,char** argv) {
    if(argc!=3) return 2;
    data_loading::data_files_loader<> assets;
    for (auto name:{"patch_rt.mpq","BrooDat.mpq","StarDat.mpq"}) assets.add_mpq_file(a_string(argv[1])+"/"+name);
    game_player player(assets);
    player.load_map_file(argv[2]);
    order_fixture f(player.st());
    f.st.game->retail_parity222 = f.st.game->retail_parity223 = true;
    for(int owner:{1,3,4,5,6}) f.st.players[owner].controller=player_t::controller_computer_game;
    f.st.players[0].controller=player_t::controller_occupied;
    f.st.alliances[1][0]=f.st.alliances[0][1]=0;
    f.target_and_heal(); f.guard_and_respond(); f.transport(); f.workers();
}
