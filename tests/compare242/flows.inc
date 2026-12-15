// These controls use real entities, in addition to the exhaustive permission tables.
static int flows242(char** argv) {
#include "compare236/init.inc"
    g.set_volume(0);
    action_functions af(g.st,g.current_action_state);
    auto allowed=[&](unit_t* u, Orders o){return g.unit_can_receive_order(u,g.get_order_type(o),0);};
    for (int type:{11,42,57,69,125}) {
        auto* ship=make(U(type),0,{920,840});
        auto* passenger=make(U::Terran_Marine,0,{940,920});
        g.st.upgrade_levels[0][UpgradeTypes::Ventral_Sacs]=0;
        check(allowed(ship,Orders::PickupIdle)==(type==42),"PickupIdle before upgrade");
        if(type==42) {
            check(!g.unit_provides_space(ship) && !allowed(ship,Orders::Unload),"Early Overlord space");
            g.st.upgrade_levels[0][UpgradeTypes::Ventral_Sacs]=1;
        }
        check(allowed(ship,Orders::PickupTransport) && allowed(ship,Orders::Unload),"Ordinary cargo orders");
        check(g.unit_can_load_target(ship,passenger) && g.unit_load_target(ship,passenger),"Boarding");
        check(g.us_hidden(passenger),"Passenger not hidden");
        ship->main_order_timer=0;
        check(g.unit_unload(passenger) && !g.us_hidden(passenger),"Disembarking");
    }
    for(int type:{131,132,133}) {
        auto* base=make(U(type),0,{544+384*(type-131),1440});
        // An editor-placed building may have no surrounding creep on its first
        // frame. Seed the footprint before forcing the secondary timer to run.
        for (int y=-4;y<=4;++y) for (int x=-4;x<=4;++x) {
            auto pos=base->position+xy(32*x,32*y);
            if(g.is_in_map_bounds(pos))g.st.tiles[g.tile_index(pos)].flags|=tile_t::flag_has_creep;
        }
        check(g.get_spawn_larva_position(base)!=xy(-1,-1),"No valid spawn tile");
        check(allowed(base,Orders::SpawningLarva),"Hatchery family order");
        auto larvae=[&](){
            int n=0;
            for(auto* child:ptr(g.st.player_units[0]))
                if(g.unit_is(child,U::Zerg_Larva) && child->connected_unit==base && !g.us_hidden(child))++n;
            return n;
        };
        for(int step=0;step<6 && larvae()<3;++step) {
            base->order_process_timer=0;
            base->building.larva_timer=0;
            g.secondary_order_SpawningLarva(base);
        }
        check(larvae()==3,"Larvae failed to spawn");
        base->building.larva_timer=0;
        g.secondary_order_SpawningLarva(base);
        check(larvae()==3,"Larva cap");
    }
    auto* trap=make(U::Special_Floor_Missile_Trap,0,{896,1136});
    g.u_unset_status_flag(trap,unit_t::status_flag_disabled);
    check(allowed(trap,Orders::HideTrap) && allowed(trap,Orders::RevealTrap),"Trap visibility");
    check(!allowed(trap,Orders::TowerAttack) && !allowed(trap,Orders::HiddenGun),"Trap order filter");
    auto* cc=make(U::Terran_Command_Center,1,{1472,544});
    cc->hp=fp8::integer(500);
    for(int id:{45,49}) {
        auto* queen=make(U(id),0,{1216,640});
        check(af.action_select(0,queen),"Queen selection");
        cc->stasis_timer=10;
        check(af.action_default_order(0,cc->position,cc,nullptr,false),"Right click in stasis");
        check(queen->order_type->id==Orders::Follow,"Stasis click did not follow");
        cc->stasis_timer=0;
        check(af.action_default_order(0,cc->position,cc,nullptr,false),"Right click after stasis");
        check(queen->order_type->id==Orders::CastInfestation,"Infestation after stasis");
    }
    auto* host=make(U::Terran_Factory,0,{576,896});
    auto* shop=make(U::Terran_Machine_Shop,0,{736,896});
    auto* tank=g.get_unit_type(U::Terran_Siege_Tank_Tank_Mode);
    g.st.game->unit_type_allowed[0][tank->id]=true;
    check(!g.unit_can_build(host,tank),"Missing Machine Shop");
    g.connect_addon(host,shop);
    check(g.unit_can_build(host,tank),"Attached Machine Shop");
    g.kill_unit(shop);
    check(g.unit_can_build(host,tank),"Pending add-on order");
    for(int n=0;n<4;++n)native_step();
    check(!host->building.addon && !g.unit_can_build(host,tank),"Destroyed add-on still grants production");
    std::cout<<"PASS five load/unload cycles, three larva caps, trap visibility, both Queen command paths and Machine Shop cleanup\n";
    return 0;
}
