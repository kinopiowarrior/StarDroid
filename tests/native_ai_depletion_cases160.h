// Controlled boundary cases for the real ai_mine dispatcher. Included after
// native_ums_integration89.cpp; the long depletion test uses unmodified stock
// scripts and naturally mined fields. These small cases deliberately construct
// unit/order states to isolate eligibility and policy boundaries.
static unit_t* depletion_add160(UnitTypes type,int owner,xy pos,bool complete=true) {
    auto& a=*g_campaign;
    auto* u=complete?a.create_completed_unit(a.get_unit_type(type),pos,owner):a.create_unit(type,pos,owner);
    need89(u!=nullptr,"Cannot create depletion boundary fixture unit");
    if(a.ut_building(u))a.u_set_status_flag(u,unit_t::status_flag_grounded_building);
    a.u_unset_status_flag(u,unit_t::status_flag_disabled);
    if(a.ut_worker(u)) {
        a.u_unset_status_flag(u,unit_t::status_flag_order_not_interruptible);
        a.u_unset_status_flag(u,unit_t::status_flag_iscript_nobrk);
        a.set_unit_order(u,a.get_order_type(Orders::Stop));
        if(owner==1)a.towns[1].workers.push_back(a.get_unit_id(u));
    }
    if(a.unit_is_mineral_field(u)||a.unit_is_refinery(u))u->building.resource.resource_count=1500;
    return u;
}
static void depletion_reset160(int race=1) {
    close_game();open_archive(3,"app/src/main/assets/native/weave.scx");
    int races[8]={1,race},slots[8]={1,2};configured_init(640,480,0,races,slots,3,true,false,false);
    auto& a=*g_campaign;a.competitive=false;a.threads.clear();a.spawned.clear();
    for(int owner=0;owner<12;++owner) {
        a_vector<unit_t*> remove;
        for(auto* u:ptr(a.st.player_units[owner]))if(!a.ut_turret(u))remove.push_back(u);
        for(auto* u:remove)if(!a.unit_dying(u))a.kill_unit(u);
    }
    for(int i=0;i<96;++i)a.state_functions::next_frame();
    a.towns={};for(auto& towns:a.extra_towns)towns.clear();
    a.ai_clock=100;a.outcome=0;a.melee_ai=true;a.melee_ai_level=3;
    a.st.players[1].controller=player_t::controller_computer_game;
    a.st.current_minerals[1]=a.st.current_gas[1]=0;
    for(auto& tile:a.st.tiles)tile.visible=tile.explored=0;
    a.towns[1].active=true;a.towns[1].center={512,512};
    campaign_ai::town remote;remote.active=true;remote.center={2048,512};a.extra_towns[1].push_back(remote);
    depletion_add160(race==0?UnitTypes::Zerg_Hatchery:race==1?UnitTypes::Terran_Command_Center:UnitTypes::Protoss_Nexus,1,{512,512});
}
static void depletion_membership160() {
    for(int race=0;race<3;++race) {
        depletion_reset160(race);auto& a=*g_campaign;
        const auto workerType=race==0?UnitTypes::Zerg_Drone:race==1?UnitTypes::Terran_SCV:UnitTypes::Protoss_Probe;
        const auto depotType=race==0?UnitTypes::Zerg_Hatchery:race==1?UnitTypes::Terran_Command_Center:UnitTypes::Protoss_Nexus;
        depletion_add160(depotType,1,{2048,512});
        auto* field=depletion_add160(UnitTypes::Resource_Mineral_Field,11,{2240,512});
        auto* worker=depletion_add160(workerType,1,{720,512});
        const auto id=a.get_unit_id(worker);const int count=a.ai_build_count(1,int(workerType));
        const auto homeWorkers=a.towns[1].workers;const auto remoteWorkers=a.extra_towns[1][0].workers;
        need89(a.ai_unit_town(1,worker)==0&&count==1,"Depletion fixture worker is not owned by home town");
        a.ai_mine(1);
        need89(worker->order_type->id==Orders::MoveToMinerals&&worker->order_target.unit==field,
            "Idle home worker did not receive a real gather order at its completed expansion");
        need89(a.ai_unit_town(1,worker)==0&&a.ai_build_count(1,int(workerType))==count
            &&a.towns[1].workers==homeWorkers&&a.extra_towns[1][0].workers==remoteWorkers,
            "Depletion mining changed logical town ownership or created a worker deficit");
        need89(a.get_unit(id)==worker&&a.st.current_minerals[1]==0,
            "Depletion assignment replaced its worker or granted resources");
    }
}
static void depletion_cargo160() {
    depletion_reset160();auto& a=*g_campaign;
    depletion_add160(UnitTypes::Terran_Command_Center,1,{2048,512});
    depletion_add160(UnitTypes::Resource_Mineral_Field,11,{2240,512});
    auto* worker=depletion_add160(UnitTypes::Terran_SCV,1,{720,512});
    worker->carrying_flags=2;worker->worker.resources_carried=8;
    a.ai_mine(1);
    need89(worker->order_type->id==Orders::ReturnMinerals&&worker->worker.resources_carried==8
        &&a.st.current_minerals[1]==0,"Depletion fallback discarded or instantly credited carried minerals");
    for(int i=0;i<600&&worker->worker.resources_carried;++i)a.state_functions::next_frame();
    need89(worker->worker.resources_carried==0&&a.st.current_minerals[1]==8,
        "Worker failed to deliver its last mineral cargo through the native return order");
}
static void depletion_busy160() {
    depletion_reset160();auto& a=*g_campaign;
    depletion_add160(UnitTypes::Terran_Command_Center,1,{2048,512});
    auto* field=depletion_add160(UnitTypes::Resource_Mineral_Field,11,{2240,512});
    auto* eligible=depletion_add160(UnitTypes::Terran_SCV,1,{720,512});
    auto* builder=depletion_add160(UnitTypes::Terran_SCV,1,{720,704});
    auto* shell=depletion_add160(UnitTypes::Terran_Supply_Depot,1,{960,704},false);
    a.set_unit_order(builder,a.get_order_type(Orders::ConstructingBuilding),shell);shell->connected_unit=builder;
    auto* repair=depletion_add160(UnitTypes::Terran_SCV,1,{720,896});
    auto* damaged=depletion_add160(UnitTypes::Terran_Supply_Depot,1,{960,896});damaged->hp-=fp8::integer(50);
    a.set_unit_order(repair,a.get_order_type(Orders::Repair),damaged);
    auto* scout=depletion_add160(UnitTypes::Terran_SCV,1,{720,1088});
    a.set_unit_order(scout,a.get_order_type(Orders::Move),xy(1600,1600));
    auto* loaded=depletion_add160(UnitTypes::Terran_SCV,1,{720,1280});
    auto* ship=depletion_add160(UnitTypes::Terran_Dropship,1,{720,1408});a.unit_load_target(ship,loaded);
    need89(a.u_loaded(loaded),"Transport fixture did not load its worker");
    auto* reserved=depletion_add160(UnitTypes::Terran_SCV,1,{720,1536});
    campaign_ai::airlift lift;lift.transport=a.get_unit_id(ship);lift.passengers.push_back(a.get_unit_id(reserved));
    a.towns[1].lifts.push_back(lift);
    struct held {unit_t* unit;Orders order;unit_t* target;xy pos;};
    a_vector<held> heldOrders;
    for(auto* u:{builder,repair,scout,loaded,reserved})heldOrders.push_back({u,u->order_type->id,u->order_target.unit,u->order_target.pos});
    a.ai_mine(1);
    need89(eligible->order_target.unit==field,"Busy-worker case never exercised a valid depletion assignment");
    for(const auto& h:heldOrders)need89(h.unit->order_type->id==h.order&&h.unit->order_target.unit==h.target&&h.unit->order_target.pos==h.pos,
        "Depletion fallback stole a construction, repair, scout or transport worker");
    need89(a.u_loaded(loaded)&&a.ai_lifting(1,reserved),"Depletion fallback lost a transport reservation");
}
static void depletion_invalid_depots160() {
    for(int kind=0;kind<4;++kind) {
        depletion_reset160();auto& a=*g_campaign;
        auto* base=depletion_add160(UnitTypes::Terran_Command_Center,kind==0?0:1,{2048,512},kind!=1);
        if(kind==2){a.u_unset_status_flag(base,unit_t::status_flag_grounded_building);a.u_set_status_flag(base,unit_t::status_flag_flying);}
        auto* field=depletion_add160(UnitTypes::Resource_Mineral_Field,11,{2240,512});
        auto* worker=depletion_add160(UnitTypes::Terran_SCV,1,{720,512});
        auto* region=const_cast<regions_t::region*>(a.get_region_at(field->position));const auto group=region->group_index;
        if(kind==3) {
            // Deliberately synthetic disconnected path group, never advanced
            // while changed: isolate the native reachability decision.
            need89(region!=a.get_region_at(worker->position),"Depletion path fixture needs separate native regions");
            region->group_index=group+100;worker->pathing_flags|=1;
            need89(!a.is_reachable(worker,field->position),"Depletion path fixture remained reachable");
        }
        const auto order=worker->order_type;const auto target=worker->order_target;
        a.ai_mine(1);
        const bool preserved=worker->order_type==order&&worker->order_target.unit==target.unit&&worker->order_target.pos==target.pos;
        region->group_index=group;
        need89(preserved,"Depletion worker targeted a foreign, incomplete, lifted or unreachable depot");
    }
}
static void depletion_policy160() {
    // Existing healthy Original town gas quota and local mineral choice stay
    // authoritative even when a remote base has fresh resources.
    depletion_reset160();auto& healthy=*g_campaign;
    depletion_add160(UnitTypes::Terran_Command_Center,1,{2048,512});
    depletion_add160(UnitTypes::Resource_Mineral_Field,11,{2240,512});
    auto* local=depletion_add160(UnitTypes::Resource_Mineral_Field,11,{320,512});
    auto* gas=depletion_add160(UnitTypes::Terran_Refinery,1,{512,800});
    a_vector<unit_t*> workers;
    for(int i=0;i<3;++i)workers.push_back(depletion_add160(UnitTypes::Terran_SCV,1,{720,512+i*128}));
    healthy.ai_mine(1);int gasOrders=0,localOrders=0;
    for(auto* u:workers){gasOrders+=u->order_target.unit==gas;localOrders+=u->order_target.unit==local;}
    need89(gasOrders==2&&localOrders==1,"Depletion recovery changed healthy Original gas quota or local mining");
    // These controlled policy boundaries invoke the same production ai_mine
    // path; full campaign/UMS scenario validation is retained separately.
    for(bool ums:{false,true}) {
        depletion_reset160();auto& a=*g_campaign;a.melee_ai=false;a.use_map_settings=ums;a.towns[1].campaign=!ums;
        depletion_add160(UnitTypes::Terran_Command_Center,1,{2048,512});
        depletion_add160(UnitTypes::Resource_Mineral_Field,11,{2240,512});
        auto* worker=depletion_add160(UnitTypes::Terran_SCV,1,{720,512});
        const auto order=worker->order_type;const auto target=worker->order_target;
        a.ai_mine(1);
        need89(worker->order_type==order&&worker->order_target.unit==target.unit&&worker->order_target.pos==target.pos
            &&a.st.current_minerals[1]==0,"Skirmish depletion fallback changed campaign/UMS mining");
    }
}
static UnitTypes depletion_worker_type160(int race) {
    return race==0?UnitTypes::Zerg_Drone:race==1?UnitTypes::Terran_SCV:UnitTypes::Protoss_Probe;
}
static UnitTypes depletion_depot_type160(int race) {
    return race==0?UnitTypes::Zerg_Hatchery:race==1?UnitTypes::Terran_Command_Center:UnitTypes::Protoss_Nexus;
}
static UnitTypes depletion_gas_type160(int race) {
    return race==0?UnitTypes::Zerg_Extractor:race==1?UnitTypes::Terran_Refinery:UnitTypes::Protoss_Assimilator;
}
static unit_t* depletion_spent_gas160(int race=1) {
    auto* gas=depletion_add160(depletion_gas_type160(race),1,{512,800});
    gas->building.resource.resource_count=0;return gas;
}
static unit_t* depletion_geyser160(xy pos={2240,768}) {
    auto* gas=depletion_add160(UnitTypes::Resource_Vespene_Geyser,11,pos);
    gas->building.resource.resource_count=5000;return gas;
}
static int depletion_queued_gas160(UnitTypes type) {
    auto& a=*g_campaign;int count=0;
    for(auto* worker:ptr(a.st.player_units[1]))if(a.ut_worker(worker)&&!a.unit_dying(worker))
        for(auto* queued:worker->build_queue)if(queued->id==type)++count;
    return count;
}
// Inspect the actual newly dispatched command, independently of the AI's
// historical resource-target resolver. Harvest cleanup may queue that command.
static bool depletion_commanded_gas160(unit_t* worker,unit_t* gas) {
    if(worker->order_type->id==Orders::MoveToGas&&worker->order_target.unit==gas)return true;
    for(auto& queued:worker->order_queue)
        if(queued.order_type->id==Orders::MoveToGas&&queued.target.unit==gas)return true;
    return false;
}
static int depletion_gas_commands160(unit_t* gas) {
    auto& a=*g_campaign;int count=0;
    for(auto* worker:ptr(a.st.player_units[1]))if(a.ut_worker(worker)&&!a.unit_dying(worker)
        &&depletion_commanded_gas160(worker,gas))++count;
    return count;
}
static int depletion_town_count160(int index,UnitTypes type,bool complete=false) {
    auto& a=*g_campaign;campaign_ai::town_scope scope(a,1,index);
    return a.ai_build_count(1,int(type),complete);
}
static void depletion_remote_worker160(unit_t* worker,int index=1) {
    auto& a=*g_campaign;const auto id=a.get_unit_id(worker);
    auto& home=a.towns[1].workers;home.erase(std::remove(home.begin(),home.end(),id),home.end());
    a.ai_town(1,index).workers.push_back(id);
}
static void depletion_gas_paid160() {
    for(int race=0;race<3;++race) {
        std::cout<<"CASE depletion160 paid-gas race="<<race<<"\n";
        depletion_reset160(race);auto& a=*g_campaign;
        a.towns[1].supply=a.extra_towns[1][0].supply=false;
        depletion_spent_gas160(race);depletion_add160(depletion_depot_type160(race),1,{2048,512});
        auto* geyser=depletion_geyser160();const auto gasId=a.get_unit_id(geyser);const xy pos=geyser->position;
        depletion_add160(depletion_worker_type160(race),1,{2048,800});
        depletion_add160(depletion_worker_type160(race),1,{2048,960});
        const auto kind=depletion_gas_type160(race);const auto* type=a.get_unit_type(kind);
        a.st.current_minerals[1]=type->mineral_cost;a.st.current_gas[1]=type->gas_cost;
        a.ai_recover_gas160(1);a.ai_recover_gas160(1);
        need89(depletion_queued_gas160(kind)==1,"Gas recovery did not queue exactly one legal replacement refinery");
        // Construction, resource payment and worker movement are native orders,
        // not a test-created replacement building. No minerals exist to refill
        // the exact-cost bank while the order travels to the chosen geyser.
        bool started=false;
        for(int frame=0;frame<1800;++frame) {
            a.state_functions::next_frame();
            auto* gas=a.get_unit(gasId);
            if(gas&&gas->owner==1&&a.unit_is(gas,kind)){started=true;break;}
        }
        auto* built=a.get_unit(gasId);
        need89(started&&built&&built->position==pos&&!a.u_completed(built),
            "Gas recovery did not start the requested race's refinery on the exact existing geyser");
        need89(a.st.current_minerals[1]==0&&a.st.current_gas[1]==0,
            "Replacement refinery did not pay its real native mineral/gas cost");
        const int builtCount=count89(kind,1);a.ai_recover_gas160(1);
        need89(builtCount==2&&count89(kind,1)==2,"Gas recovery created an extra or free refinery");
        // Save during real construction; compare each subsequent native frame,
        // including AI maintenance and fresh-gas staffing after completion.
        auto saved=save_game();std::vector<uint64_t> hashes;
        for(int frame=0;frame<1200;++frame){native_step();hashes.push_back(sync89());}
        const auto expected=world_bytes89();
        auto* finished=g_campaign->get_unit(gasId);
        need89(finished&&g_campaign->unit_is(finished,kind)&&g_campaign->u_completed(finished),
            "Paid replacement refinery never completed through native construction");
        restore_game(saved);
        for(int frame=0;frame<1200;++frame){native_step();need89(sync89()==hashes[frame],"Refinery construction save continuation diverged");}
        compare_world89(expected,"Refinery construction restored a different final world");
    }
}
static void depletion_gas_rejections160() {
    // Each case has a worker, an exhausted owned refinery and sufficient legal
    // geometry except the one explicitly rejected condition.
    for(int kind=0;kind<10;++kind) {
        depletion_reset160();auto& a=*g_campaign;auto* spent=depletion_spent_gas160();
        auto* base=depletion_add160(UnitTypes::Terran_Command_Center,kind==3?0:1,{2048,512},kind!=4);
        if(kind==5){a.u_unset_status_flag(base,unit_t::status_flag_grounded_building);a.u_set_status_flag(base,unit_t::status_flag_flying);}
        auto* geyser=depletion_geyser160(kind==6?xy(3200,3200):xy(2240,768));
        auto* worker=depletion_add160(UnitTypes::Terran_SCV,1,{2048,800});
        const auto type=UnitTypes::Terran_Refinery;const int cost=a.get_unit_type(type)->mineral_cost;
        a.st.current_minerals[1]=kind==0?cost-1:cost;
        if(kind==1)const_cast<game_state&>(a.game_st).unit_type_allowed[1][type]=false;
        if(kind==2)a.towns[1].limits[int(type)]=255;
        if(kind==7)geyser->building.resource.resource_count=0;
        if(kind==8) {
            spent->building.resource.resource_count=1;
            depletion_add160(UnitTypes::Resource_Mineral_Field,11,{320,512});
            depletion_add160(UnitTypes::Resource_Mineral_Field,11,{2240,512});
        }
        auto* region=const_cast<regions_t::region*>(a.get_region_at(geyser->position));const auto group=region->group_index;
        if(kind==9) {
            // Put the worker at home so its path group is distinct from the
            // replacement geyser, then reject the native reachability check.
            a.kill_unit(worker);worker=depletion_add160(UnitTypes::Terran_SCV,1,{720,512});
            need89(region!=a.get_region_at(worker->position),"Gas rejection fixture needs separate native regions");
            region->group_index=group+100;worker->pathing_flags|=1;
        }
        const int minerals=a.st.current_minerals[1];const auto order=worker->order_type;const auto target=worker->order_target;
        a.ai_recover_gas160(1);region->group_index=group;
        need89(depletion_queued_gas160(type)==0&&count89(type,1)==1&&geyser->owner==11,
            "Unaffordable, forbidden, capped, unowned, unfinished, lifted, remote, dry, healthy-gas or unreachable recovery queued a refinery");
        need89(a.st.current_minerals[1]==minerals&&a.st.current_gas[1]==0
            &&worker->order_type==order&&worker->order_target.unit==target.unit&&worker->order_target.pos==target.pos,
            "Rejected gas recovery spent resources or stole a worker order");
    }
    for(bool ums:{false,true}) {
        depletion_reset160();auto& a=*g_campaign;a.melee_ai=false;a.use_map_settings=ums;a.towns[1].campaign=!ums;
        depletion_spent_gas160();depletion_add160(UnitTypes::Terran_Command_Center,1,{2048,512});
        auto* geyser=depletion_geyser160();depletion_add160(UnitTypes::Terran_SCV,1,{2048,800});
        a.st.current_minerals[1]=100;a.ai_recover_gas160(1);
        need89(depletion_queued_gas160(UnitTypes::Terran_Refinery)==0&&geyser->owner==11&&a.st.current_minerals[1]==100,
            "Skirmish gas recovery changed authored campaign/UMS construction");
    }
}
static void depletion_gas_dispatch160() {
    for(int race=0;race<3;++race) {
        std::cout<<"CASE depletion160 fresh-gas race="<<race<<"\n";
        depletion_reset160(race);auto& a=*g_campaign;a.towns[1].supply=a.extra_towns[1][0].supply=false;
        auto* spent=depletion_spent_gas160(race);depletion_add160(depletion_depot_type160(race),1,{2048,512});
        auto* fresh=depletion_add160(depletion_gas_type160(race),1,{2240,768});fresh->building.resource.resource_count=5000;
        const auto freshId=a.get_unit_id(fresh);auto* field=depletion_add160(UnitTypes::Resource_Mineral_Field,11,{2240,512});
        a_vector<unit_id> incoming;
        for(int i=0;i<2;++i) {
            auto* worker=depletion_add160(depletion_worker_type160(race),1,{720,512+i*128});
            worker->worker.target_resource_unit=spent;a.set_unit_order(worker,a.get_order_type(Orders::MoveToGas),spent);
            incoming.push_back(a.get_unit_id(worker));
        }
        a.ai_recover_gas160(1);
        need89(depletion_gas_commands160(fresh)==2,"Spent gas workers did not receive two real fresh-gas commands");
        for(auto id:incoming) {
            auto* worker=a.get_unit(id);
            need89(worker&&a.ai_unit_town(1,worker)==0&&a.ai_resource_target160(worker)==fresh,
                "Fresh-gas dispatch lost source membership or resolved a stale old refinery target");
        }
        a_vector<unit_t*> local;
        for(int i=0;i<2;++i) {
            auto* worker=depletion_add160(depletion_worker_type160(race),1,{2048,960+i*128});
            depletion_remote_worker160(worker);local.push_back(worker);
        }
        // No simulation frame between remote dispatch and this destination-town
        // pass: historical target_resource_unit may still name the spent site.
        {campaign_ai::town_scope scope(a,1,1);a.ai_mine(1);}
        need89(depletion_gas_commands160(fresh)==2,"Destination town double-staffed gas before incoming workers updated their historical resource target");
        for(auto* worker:local)need89(worker->order_type->id==Orders::MoveToMinerals&&worker->order_target.unit==field,
            "Destination idle miners were diverted into an already reserved gas quota");
        auto saved=save_game();std::vector<uint64_t> hashes;const int gasBefore=a.st.total_gas_gathered[1];
        for(int frame=0;frame<1800;++frame){native_step();hashes.push_back(sync89());}
        need89(g_campaign->st.total_gas_gathered[1]>gasBefore,"Dispatched fresh-gas workers never returned real gas cargo");
        const auto expected=world_bytes89();restore_game(saved);
        for(int frame=0;frame<1800;++frame){native_step();need89(sync89()==hashes[frame],"Fresh-gas dispatch save continuation diverged");}
        compare_world89(expected,"Fresh-gas dispatch restored a different final world");
        need89(g_campaign->get_unit(freshId)!=nullptr,"Fresh refinery disappeared during dispatch continuation");
    }
}
static void depletion_gas_busy160() {
    depletion_reset160();auto& a=*g_campaign;depletion_spent_gas160();
    auto* depot=depletion_add160(UnitTypes::Terran_Command_Center,1,{2048,512});
    auto* fresh=depletion_add160(UnitTypes::Terran_Refinery,1,{2240,768});
    depletion_geyser160({1792,768});a.st.current_minerals[1]=100;
    a_vector<unit_t*> held;
    for(int i=0;i<2;++i) {
        auto* worker=depletion_add160(UnitTypes::Terran_SCV,1,{2048,960+i*128});
        worker->worker.target_resource_unit=fresh;worker->carrying_flags=1;worker->worker.resources_carried=8;
        a.set_unit_order(worker,a.get_order_type(Orders::ReturnGas),depot);held.push_back(worker);
    }
    auto* cargo=depletion_add160(UnitTypes::Terran_SCV,1,{720,512});cargo->carrying_flags=2;cargo->worker.resources_carried=8;held.push_back(cargo);
    auto* builder=depletion_add160(UnitTypes::Terran_SCV,1,{720,704});
    auto* shell=depletion_add160(UnitTypes::Terran_Supply_Depot,1,{960,704},false);
    a.set_unit_order(builder,a.get_order_type(Orders::ConstructingBuilding),shell);shell->connected_unit=builder;held.push_back(builder);
    auto* repair=depletion_add160(UnitTypes::Terran_SCV,1,{720,896});
    auto* damaged=depletion_add160(UnitTypes::Terran_Supply_Depot,1,{960,896});damaged->hp-=fp8::integer(50);
    a.set_unit_order(repair,a.get_order_type(Orders::Repair),damaged);held.push_back(repair);
    auto* scout=depletion_add160(UnitTypes::Terran_SCV,1,{720,1088});a.set_unit_order(scout,a.get_order_type(Orders::Move),xy(1600,1600));held.push_back(scout);
    auto* loaded=depletion_add160(UnitTypes::Terran_SCV,1,{720,1280});
    auto* ship=depletion_add160(UnitTypes::Terran_Dropship,1,{720,1408});a.unit_load_target(ship,loaded);held.push_back(loaded);
    struct held_order {unit_t* unit;Orders order;unit_t* target;xy pos;int cargo,flags;};a_vector<held_order> before;
    for(auto* u:held)before.push_back({u,u->order_type->id,u->order_target.unit,u->order_target.pos,u->worker.resources_carried,u->carrying_flags});
    a.ai_recover_gas160(1);
    need89(depletion_queued_gas160(UnitTypes::Terran_Refinery)==0&&count89(UnitTypes::Terran_Refinery,1)==2&&a.st.current_minerals[1]==100,
        "Already served fresh gas with carrying/busy workers spuriously queued another refinery");
    for(const auto& h:before)need89(h.unit->order_type->id==h.order&&h.unit->order_target.unit==h.target&&h.unit->order_target.pos==h.pos
        &&h.unit->worker.resources_carried==h.cargo&&h.unit->carrying_flags==h.flags,
        "Fresh-gas recovery discarded cargo or stole a busy worker order");
}
static void depletion_borrowed_quota160() {
    depletion_reset160();auto& a=*g_campaign;
    auto* first=depletion_add160(UnitTypes::Terran_Command_Center,1,{2048,512});
    auto* field=depletion_add160(UnitTypes::Resource_Mineral_Field,11,{2240,512});
    auto* worker=depletion_add160(UnitTypes::Terran_SCV,1,{720,512});const auto id=a.get_unit_id(worker);
    a.ai_mine(1);
    need89(depletion_town_count160(0,UnitTypes::Terran_SCV)==1&&depletion_town_count160(1,UnitTypes::Terran_SCV)==1
        &&a.ai_unit_town(1,worker)==0&&a.towns[1].workers.front()==id&&a.extra_towns[1][0].workers.empty(),
        "Incoming mineral worker did not satisfy destination quota while preserving its producing town's script count");
    campaign_ai::town neighbor;neighbor.active=true;neighbor.center={2432,512};a.extra_towns[1].push_back(neighbor);
    auto* second=depletion_add160(UnitTypes::Terran_Command_Center,1,{2432,512});
    const int expected=first->index<second->index?1:2;
    need89(a.ai_miner_destination160(1,worker)==expected&&depletion_town_count160(expected,UnitTypes::Terran_SCV)==1
        &&depletion_town_count160(3-expected,UnitTypes::Terran_SCV)==0,
        "Equidistant neighboring depots double-counted a borrowed miner or ignored the stable unit-index tie break");
    auto* loaded=depletion_add160(UnitTypes::Terran_SCV,1,{720,896});auto* ship=depletion_add160(UnitTypes::Terran_Dropship,1,{720,1024});
    a.unit_load_target(ship,loaded);need89(a.u_loaded(loaded),"Borrowed quota fixture did not load its worker");
    auto* dead=depletion_add160(UnitTypes::Terran_SCV,1,{720,1216});a.kill_unit(dead);
    need89(depletion_town_count160(1,UnitTypes::Terran_SCV)+depletion_town_count160(2,UnitTypes::Terran_SCV)==1,
        "Dead or loaded workers counted toward incoming mineral capacity");
    // The physical target must remain reachable. Change only a path group for
    // this immediate decision and restore it before advancing any game state.
    auto* region=const_cast<regions_t::region*>(a.get_region_at(field->position));const auto group=region->group_index;
    need89(region!=a.get_region_at(worker->position),"Borrowed quota path fixture needs separate native regions");
    region->group_index=group+100;worker->pathing_flags|=1;
    const int unreachable=a.ai_miner_destination160(1,worker);
    const int unreachableCount=depletion_town_count160(1,UnitTypes::Terran_SCV)+depletion_town_count160(2,UnitTypes::Terran_SCV);
    region->group_index=group;
    need89(unreachable==0&&unreachableCount==0,"Unreachable mineral worker credited a receiving town instead of retaining its reachable home labour pool");
    // A paid source-town replacement already in a native production queue is
    // one incoming reservation, so the expansion must not recruit its duplicate.
    depletion_reset160();auto& q=*g_campaign;depletion_add160(UnitTypes::Terran_Command_Center,1,{2048,512});
    depletion_add160(UnitTypes::Resource_Mineral_Field,11,{2240,512});
    unit_t* home=nullptr;for(auto* base:q.ai_depots(1))if(q.ai_unit_town(1,base)==0)home=base;
    need89(home!=nullptr,"Borrowed replacement fixture has no source depot");
    q.st.current_minerals[1]=q.get_unit_type(UnitTypes::Terran_SCV)->mineral_cost;
    action_functions commands(q.st,q.ai_actions);commands.action_select(1,home);
    need89(commands.action_train(1,q.get_unit_type(UnitTypes::Terran_SCV))&&q.st.current_minerals[1]==0,
        "Borrowed quota fixture could not pay for a native source-town worker replacement");
    need89(depletion_town_count160(0,UnitTypes::Terran_SCV)==1&&depletion_town_count160(1,UnitTypes::Terran_SCV)==1
        &&depletion_town_count160(1,UnitTypes::Terran_SCV,true)==0,
        "Queued source worker replacement was omitted from the destination quota or counted as completed");
    q.st.current_minerals[1]=q.get_unit_type(UnitTypes::Terran_SCV)->mineral_cost;
    need89(commands.action_train(1,q.get_unit_type(UnitTypes::Terran_SCV))&&q.st.current_minerals[1]==0,
        "Borrowed quota fixture could not pay for its second queued worker replacement");
    need89(depletion_town_count160(0,UnitTypes::Terran_SCV)==2&&depletion_town_count160(1,UnitTypes::Terran_SCV)==2,
        "A second paid source-town worker replacement was lost from the destination reservation count");
    for(int frame=0;frame<8;++frame)q.state_functions::next_frame();
    need89(home->current_build_unit&&!q.u_completed(home->current_build_unit),
        "Source-town worker queue never created its real incomplete child");
    need89(depletion_town_count160(0,UnitTypes::Terran_SCV)==2&&depletion_town_count160(1,UnitTypes::Terran_SCV)==2
        &&depletion_town_count160(1,UnitTypes::Terran_SCV,true)==0,
        "In-progress child and parent queue double-counted a source worker replacement");
    depletion_reset160();auto& empty=*g_campaign;depletion_add160(UnitTypes::Terran_Command_Center,1,{2048,512});
    auto* last=depletion_add160(UnitTypes::Resource_Mineral_Field,11,{2240,512});
    auto* arrived=depletion_add160(UnitTypes::Terran_SCV,1,{1888,512});
    empty.ai_mine(1);need89(depletion_town_count160(1,UnitTypes::Terran_SCV)==1,"Last-field fixture never credited its arrived worker");
    empty.kill_unit(last);empty.set_unit_order(arrived,empty.get_order_type(Orders::Stop));
    need89(empty.ai_unit_town(1,arrived)==0&&empty.ai_miner_destination160(1,arrived)==1
        &&depletion_town_count160(0,UnitTypes::Terran_SCV)==1&&depletion_town_count160(1,UnitTypes::Terran_SCV)==1,
        "Removing the last field erased arrived labour and reopened both towns' worker deficits");
}
static int depletion_worker_queues160() {
    auto& a=*g_campaign;int count=0;
    for(auto* producer:ptr(a.st.player_units[1]))if(!a.unit_dying(producer))
        for(auto* type:producer->build_queue)if(a.ut_worker(type))++count;
    return count;
}
static void depletion_wait_real_count160(int town,int goal,UnitTypes type=UnitTypes::Terran_SCV) {
    auto& a=*g_campaign;const auto saved=a.scripts[0];
    // Real wait_build followed by stop. Suppressing production must never make
    // the interpreter believe that unbuilt workers have completed their goal.
    a.scripts[0]={9,0,0,0,9,uint8_t(goal),uint8_t(type),uint8_t(unsigned(type)>>8),36};
    campaign_ai::thread t;t.owner=1;t.town_index=town;t.pc=4;t.pos=a.ai_town(1,town).center;
    a.ai_run(t);a.scripts[0]=saved;
    need89(!t.done&&t.pc==4&&t.wake==a.ai_clock+8,
        "Spent-town production suppression forged a completed worker count for wait_build");
}
static void depletion_worker_production160() {
    for(bool queued:{false,true}) {
        depletion_reset160();auto& a=*g_campaign;
        a.towns[1].supply=a.extra_towns[1][0].supply=false;
        a.request_policies112[1].default_build=false;
        depletion_add160(UnitTypes::Terran_Command_Center,1,{2048,512});
        auto* barracks=depletion_add160(UnitTypes::Terran_Barracks,1,{768,800});
        if(queued) {
            unit_t* home=nullptr;for(auto* depot:a.ai_depots(1))if(a.ai_unit_town(1,depot)==0)home=depot;
            need89(home!=nullptr,"Spent production fixture has no home producer");
            a.st.current_minerals[1]=a.get_unit_type(UnitTypes::Terran_SCV)->mineral_cost;
            action_functions commands(a.st,a.ai_actions);commands.action_select(1,home);
            need89(commands.action_train(1,a.get_unit_type(UnitTypes::Terran_SCV))&&a.st.current_minerals[1]==0,
                "Spent production fixture did not pay for its pending worker");
        } else depletion_add160(UnitTypes::Terran_SCV,1,{720,512});
        for(int town=0;town<2;++town) {
            campaign_ai::town_scope scope(a,1,town);
            need89(!a.ai_worker_production_needed160(1)&&!a.ai_produce(1,int(UnitTypes::Terran_SCV)),
                "A spent town recruited workers despite an existing owner-wide worker or paid replacement");
        }
        need89(depletion_town_count160(0,UnitTypes::Terran_SCV)==1&&depletion_town_count160(1,UnitTypes::Terran_SCV)==0,
            "Spent production gate changed actual logical worker/queue counts");
        depletion_wait_real_count160(0,3);depletion_wait_real_count160(1,3);
        // High worker goals remain unsatisfied. They must release their budget
        // so a lower-priority legal combat unit can spend the exact same bank.
        a.extra_towns[1][0].builds={{int(UnitTypes::Terran_SCV),3,240}};
        a.st.current_minerals[1]=a.get_unit_type(UnitTypes::Terran_Marine)->mineral_cost;
        a.ai_spend_requests112(1,{{int(UnitTypes::Terran_SCV),3,250},{int(UnitTypes::Terran_Marine),1,50}});
        need89(barracks->build_queue.size()==1&&barracks->build_queue.front()->id==UnitTypes::Terran_Marine
            &&a.st.current_minerals[1]==0&&depletion_worker_queues160()==(queued?1:0),
            "Suppressed spent-town worker goals reserved the bank or starved paid combat production");
    }
    depletion_reset160();auto& empty=*g_campaign;
    empty.towns[1].supply=empty.extra_towns[1][0].supply=false;empty.request_policies112[1].default_build=false;
    depletion_add160(UnitTypes::Terran_Command_Center,1,{2048,512});
    const int cost=empty.get_unit_type(UnitTypes::Terran_SCV)->mineral_cost;
    empty.st.current_minerals[1]=2*cost;
    empty.towns[1].builds={{int(UnitTypes::Terran_SCV),3,250}};
    empty.extra_towns[1][0].builds={{int(UnitTypes::Terran_SCV),3,240}};
    need89(empty.ai_worker_production_needed160(1),"Owner without any workers lost its recovery production path");
    empty.ai_spend_requests112(1,empty.towns[1].builds);
    empty.ai_spend_requests112(1,empty.towns[1].builds);
    need89(depletion_worker_queues160()==1&&empty.st.current_minerals[1]==cost&&count89(UnitTypes::Terran_SCV,1)==0,
        "Two spent towns failed to queue exactly one paid recovery worker with an otherwise empty owner labour pool");
    depletion_wait_real_count160(0,3);depletion_wait_real_count160(1,3);
    const int startFrame=empty.st.current_frame;
    for(int frame=0;frame<720;++frame)native_step();
    need89(g_campaign->st.current_frame==startFrame+720&&count89(UnitTypes::Terran_SCV,1)==1
        &&depletion_worker_queues160()==0&&g_campaign->st.current_minerals[1]==cost,
        "Native recovery construction stalled or repeatedly refilled towns after its sole worker completed");
    need89(g_campaign->u_completed(find89(UnitTypes::Terran_SCV,1)),"The paid recovery worker never completed");
    depletion_reset160();auto& live=*g_campaign;
    live.towns[1].supply=live.extra_towns[1][0].supply=false;live.request_policies112[1].default_build=false;
    auto* remote=depletion_add160(UnitTypes::Terran_Command_Center,1,{2048,512});
    depletion_add160(UnitTypes::Resource_Mineral_Field,11,{2240,512});
    depletion_add160(UnitTypes::Terran_SCV,1,{720,512});live.ai_mine(1);
    live.extra_towns[1][0].builds={{int(UnitTypes::Terran_SCV),2,100}};
    live.st.current_minerals[1]=cost;
    {campaign_ai::town_scope scope(live,1,1);need89(live.ai_worker_production_needed160(1),"Live destination mining line lost normal replacement production");}
    live.ai_spend_requests112(1,{});
    need89(remote->build_queue.size()==1&&remote->build_queue.front()->id==UnitTypes::Terran_SCV
        &&live.st.current_minerals[1]==0&&depletion_town_count160(1,UnitTypes::Terran_SCV)==2
        &&depletion_town_count160(1,UnitTypes::Terran_SCV,true)==1,
        "Live-field expansion failed to buy its ordinary worker deficit or forged completed queue counts");
}
static void depletion_remaining_gas160() {
    for(int race=0;race<3;++race)for(int variant=0;variant<2;++variant) {
        std::cout<<"CASE depletion160 remaining-gas race="<<race<<" variant="<<variant<<"\n";
        depletion_reset160(race);auto& a=*g_campaign;a.towns[1].supply=a.extra_towns[1][0].supply=false;
        auto* gas=depletion_add160(depletion_gas_type160(race),1,{512,800});gas->building.resource.resource_count=200;
        const auto gasId=a.get_unit_id(gas);depletion_add160(depletion_depot_type160(race),1,{2048,512});
        auto* field=depletion_add160(UnitTypes::Resource_Mineral_Field,11,{2240,512});
        auto* geyser=depletion_geyser160();const auto geyserId=a.get_unit_id(geyser);
        auto* first=depletion_add160(depletion_worker_type160(race),1,{2048,960});depletion_remote_worker160(first);
        auto* second=depletion_add160(depletion_worker_type160(race),1,{2048,1088});
        if(!variant)depletion_remote_worker160(second);
        else a.set_unit_order(second,a.get_order_type(Orders::MoveToMinerals),field);
        need89(a.ai_minerals_depleted160(1)&&!a.ai_gas_depleted160(1),"Remaining-gas fixture lacks mineral depletion with live gas");
        if(!variant)need89(a.towns[1].workers.empty(),"Abandoned gas town unexpectedly retained a local worker");
        const auto memberships=a.towns[1].workers;const auto remoteMemberships=a.extra_towns[1][0].workers;
        a.st.current_minerals[1]=a.get_unit_type(depletion_gas_type160(race))->mineral_cost;
        const int bank=a.st.current_minerals[1];a.ai_recover_gas160(1);
        need89(depletion_gas_commands160(gas)==2&&a.towns[1].workers==memberships&&a.extra_towns[1][0].workers==remoteMemberships,
            "Mineral depletion did not staff existing nonempty gas from other-town idle/displaced workers without reassigning their town IDs");
        a.ai_mine(1);{campaign_ai::town_scope scope(a,1,1);a.ai_mine(1);}
        need89(depletion_gas_commands160(gas)==2&&depletion_queued_gas160(depletion_gas_type160(race))==0
            &&a.st.current_minerals[1]==bank,"Remaining gas was double-staffed or caused premature paid refinery construction");
        const int before=a.st.total_gas_gathered[1],frame=a.st.current_frame;
        for(int i=0;i<1200;++i)native_step();
        auto& after=*g_campaign;auto* remaining=after.get_unit(gasId);auto* raw=after.get_unit(geyserId);
        need89(after.st.current_frame==frame+1200&&after.st.total_gas_gathered[1]>before
            &&remaining&&remaining->building.resource.resource_count>0,
            "Other-town workers failed to deliver gas from the abandoned but nonempty local refinery");
        need89(raw&&raw->owner==11&&count89(depletion_gas_type160(race),1)==1&&after.st.current_minerals[1]==bank,
            "Existing gas staffing bought an unnecessary refinery or changed the mineral bank");
    }
    depletion_reset160();auto& healthy=*g_campaign;
    depletion_add160(UnitTypes::Terran_Command_Center,1,{2048,512});
    depletion_add160(UnitTypes::Resource_Mineral_Field,11,{320,512});
    depletion_add160(UnitTypes::Resource_Mineral_Field,11,{2240,512});
    auto* gas=depletion_add160(UnitTypes::Terran_Refinery,1,{512,800});gas->building.resource.resource_count=200;
    auto* worker=depletion_add160(UnitTypes::Terran_SCV,1,{2048,960});depletion_remote_worker160(worker);
    const auto order=worker->order_type;const auto target=worker->order_target;
    need89(!healthy.ai_minerals_depleted160(1)&&!healthy.ai_gas_depleted160(1),"Healthy gas control unexpectedly meets a depletion gate");
    healthy.ai_recover_gas160(1);
    need89(worker->order_type==order&&worker->order_target.unit==target.unit&&worker->order_target.pos==target.pos,
        "Pre-depletion gas recovery changed healthy Original town behavior");
    // Mineral depletion alone may refill an existing gas quota, but must not
    // invent a first refinery request where stock scripts never requested one.
    depletion_reset160();auto& noGas=*g_campaign;depletion_add160(UnitTypes::Terran_Command_Center,1,{2048,512});
    auto* raw=depletion_geyser160();depletion_add160(UnitTypes::Terran_SCV,1,{2048,960});noGas.st.current_minerals[1]=100;
    noGas.ai_recover_gas160(1);
    need89(raw->owner==11&&depletion_queued_gas160(UnitTypes::Terran_Refinery)==0&&noGas.st.current_minerals[1]==100,
        "Mineral-only depletion invented a paid refinery request before any gas source exhausted");
    // A previous gather target is historical data, not permission to steal a
    // current explicit move. Exercise both recovery and ordinary town mining.
    depletion_reset160();auto& scout=*g_campaign;depletion_add160(UnitTypes::Terran_Command_Center,1,{2048,512});
    auto* field=depletion_add160(UnitTypes::Resource_Mineral_Field,11,{2240,512});
    auto* fresh=depletion_add160(UnitTypes::Terran_Refinery,1,{512,800});fresh->building.resource.resource_count=200;
    auto* moving=depletion_add160(UnitTypes::Terran_SCV,1,{720,512});moving->worker.gather_target=field;
    moving->worker.target_resource_unit=field;scout.set_unit_order(moving,scout.get_order_type(Orders::Move),xy(1600,1600));
    const auto move=moving->order_target;scout.ai_recover_gas160(1);scout.ai_mine(1);
    need89(moving->order_type->id==Orders::Move&&moving->order_target.unit==move.unit&&moving->order_target.pos==move.pos
        &&depletion_gas_commands160(fresh)==0,"Fresh-gas staffing stole a scout move because of a stale former mineral target");
}
static void depletion_placement_boundaries160() {
    for(int kind=0;kind<8;++kind) {
        depletion_reset160(2);auto& a=*g_campaign;
        if(kind==5)depletion_add160(UnitTypes::Resource_Mineral_Field,11,{320,512});
        if(kind>=6){a.melee_ai=false;a.use_map_settings=kind==6;a.towns[1].campaign=kind==7;}
        const bool invalid=kind!=2&&kind!=3;const bool far=kind==3||kind==4;
        const xy pos(1024,512);auto* probe=depletion_add160(UnitTypes::Protoss_Probe,1,far?xy(720,1024):xy(950,512));
        auto* type=a.get_unit_type(UnitTypes::Protoss_Pylon);a.st.current_minerals[1]=type->mineral_cost;
        need89(a.can_place_building(probe,1,type,pos,false,false),"Placement boundary fixture did not begin on a legal site");
        action_functions command(a.st,a.ai_actions);command.action_select(1,probe);
        const xy tile=(pos-type->placement_size/2)/32;
        need89(command.action_build(1,a.get_order_type(Orders::PlaceProtossBuilding),type,{size_t(tile.x),size_t(tile.y)})
            &&probe->build_queue.size()==1,"Placement boundary fixture failed to queue an ordinary unpaid Protoss building");
        probe->order_state=kind==1?2:1;
        if(invalid)depletion_add160(UnitTypes::Terran_Supply_Depot,0,pos);
        need89(a.can_place_building(probe,1,type,pos,false,false)!=invalid,"Placement boundary blocker did not produce its intended legality");
        const auto order=probe->order_type;const auto target=probe->order_target;const int state=probe->order_state;
        a.ai_recover_placement160(1);
        if(kind<=1)need89(probe->build_queue.empty()&&a.ai_idle(probe),
            "Nearby invalid unstarted Protoss placement did not release its unpaid reservation at the 74-pixel boundary");
        else need89(probe->build_queue.size()==1&&probe->order_type==order&&probe->order_state==state
            &&probe->order_target.unit==target.unit&&probe->order_target.pos==target.pos,
            "Placement recovery interrupted a valid site, long trip, healthy opening, campaign or UMS order");
        need89(a.st.current_minerals[1]==type->mineral_cost&&a.st.current_gas[1]==0&&count89(UnitTypes::Protoss_Pylon,1)==0,
            "Unstarted placement recovery refunded unspent resources or created a free building");
    }
    // Once native warp-in has actually started, its resource payment and child
    // are final; recovery must not cancel it even after its footprint is occupied.
    depletion_reset160(2);auto& started=*g_campaign;auto* probe=depletion_add160(UnitTypes::Protoss_Probe,1,{950,512});
    auto* type=started.get_unit_type(UnitTypes::Protoss_Pylon);started.st.current_minerals[1]=type->mineral_cost;
    action_functions command(started.st,started.ai_actions);command.action_select(1,probe);
    const xy pos(1024,512),tile=(pos-type->placement_size/2)/32;
    need89(command.action_build(1,started.get_order_type(Orders::PlaceProtossBuilding),type,{size_t(tile.x),size_t(tile.y)}),
        "Started-warp fixture could not issue paid construction");
    unit_t* warp=nullptr;for(int frame=0;frame<600&&!warp;++frame){started.state_functions::next_frame();warp=find89(UnitTypes::Protoss_Pylon,1);}
    need89(warp&&!started.u_completed(warp)&&started.st.current_minerals[1]==0,"Started-warp fixture never reached real paid warp-in");
    const auto id=started.get_unit_id(warp);const int remaining=warp->remaining_build_time;
    const auto priorOrder=probe->order_type;const auto priorTarget=probe->order_target;const auto priorQueue=probe->build_queue;
    started.ai_recover_placement160(1);
    need89(started.get_unit(id)==warp&&!started.unit_dying(warp)&&warp->remaining_build_time==remaining
        &&started.st.current_minerals[1]==0&&probe->order_type==priorOrder&&probe->order_target.unit==priorTarget.unit
        &&probe->order_target.pos==priorTarget.pos&&probe->build_queue.size()==priorQueue.size()
        &&std::equal(probe->build_queue.begin(),probe->build_queue.end(),priorQueue.begin()),
        "Placement recovery canceled or refunded an already started Protoss warp-in");
}
static void depletion_archives_retry160() {
    std::cout<<"CASE depletion160 paid-Archives-retry\n";
    depletion_reset160(2);auto& a=*g_campaign;a.towns[1].supply=a.extra_towns[1][0].supply=false;
    a.request_policies112[1].default_build=false;
    depletion_add160(UnitTypes::Protoss_Pylon,1,{768,512});depletion_add160(UnitTypes::Protoss_Pylon,1,{768,768});
    depletion_add160(UnitTypes::Protoss_Citadel_of_Adun,1,{1024,1200});depletion_add160(UnitTypes::Protoss_Stargate,1,{1344,1200});
    for(int i=0;i<8;++i)a.state_functions::next_frame();
    auto* probe=depletion_add160(UnitTypes::Protoss_Probe,1,{672,512});const auto probeId=a.get_unit_id(probe);
    auto* archives=a.get_unit_type(UnitTypes::Protoss_Templar_Archives);auto* tribunal=a.get_unit_type(UnitTypes::Protoss_Arbiter_Tribunal);
    const int minerals=archives->mineral_cost+tribunal->mineral_cost,gas=archives->gas_cost+tribunal->gas_cost;
    a.st.current_minerals[1]=minerals;a.st.current_gas[1]=gas;
    need89(!a.unit_can_build(probe,tribunal),"Archives retry fixture already satisfied the Tribunal prerequisite");
    a.towns[1].builds={{int(UnitTypes::Protoss_Templar_Archives),1,100}};
    a.ai_spend_requests112(1,a.towns[1].builds);
    need89(probe->build_queue.size()==1&&probe->build_queue.front()==archives&&a.st.current_minerals[1]==minerals&&a.st.current_gas[1]==gas,
        "Ordinary Archives request did not begin as an unpaid legal placement");
    const xy blocked=probe->order_target.pos;
    auto* obstacle=depletion_add160(UnitTypes::Terran_Command_Center,0,blocked);
    a.state_functions::next_frame();
    for(int frame=0;frame<600&&a.xy_length(probe->position-blocked)>128;++frame)a.state_functions::next_frame();
    need89(probe->order_type->id==Orders::PlaceProtossBuilding&&probe->order_state>=1&&probe->order_state<=2
        &&a.xy_length(probe->position-blocked)<=128&&!a.can_place_building(probe,1,archives,blocked,false,false),
        "Queued Archives fixture never reached a nearby newly occupied placement");
    a.ai_recover_placement160(1);
    need89(probe->build_queue.empty()&&a.st.current_minerals[1]==minerals&&a.st.current_gas[1]==gas,
        "Blocked Archives recovery changed resources instead of only releasing its unpaid request");
    a.kill_unit(obstacle);for(int frame=0;frame<96;++frame)a.state_functions::next_frame();
    a.ai_spend_requests112(1,a.towns[1].builds);
    need89(probe->build_queue.size()==1&&probe->build_queue.front()==archives,"Ordinary Archives goal did not retry after the invalid reservation cleared");
    unit_t* completed=nullptr;
    for(int frame=0;frame<3000;++frame) {native_step();completed=find89(UnitTypes::Protoss_Templar_Archives,1);if(completed&&g_campaign->u_completed(completed))break;}
    auto& after=*g_campaign;auto* builder=after.get_unit(probeId);
    need89(completed&&after.u_completed(completed)&&builder&&after.unit_can_build(builder,tribunal)
        &&after.st.current_minerals[1]==tribunal->mineral_cost&&after.st.current_gas[1]==tribunal->gas_cost,
        "Retried Archives did not finish for its exact native cost and unlock the Tribunal prerequisite");
    after.towns[1].builds.push_back({int(UnitTypes::Protoss_Arbiter_Tribunal),1,90});after.ai_spend_requests112(1,after.towns[1].builds);
    unit_t* final=nullptr;
    for(int frame=0;frame<3000;++frame) {native_step();final=find89(UnitTypes::Protoss_Arbiter_Tribunal,1);if(final&&g_campaign->u_completed(final))break;}
    need89(final&&g_campaign->u_completed(final)&&g_campaign->st.current_minerals[1]==0&&g_campaign->st.current_gas[1]==0,
        "Ordinary paid Tribunal construction did not continue after repaired Archives placement");
}
static void depletion_local_builder160() {
    std::cout<<"CASE depletion160 one-paid-local-builder\n";
    depletion_reset160(2);auto& a=*g_campaign;
    a.towns[1].supply=a.extra_towns[1][0].supply=false;a.request_policies112[1].default_build=false;
    depletion_add160(UnitTypes::Protoss_Nexus,1,{2048,512});
    for(int i=0;i<2;++i)depletion_remote_worker160(depletion_add160(UnitTypes::Protoss_Probe,1,{2048,800+i*128}));
    const auto remoteIds=a.extra_towns[1][0].workers;
    depletion_add160(UnitTypes::Protoss_Pylon,1,{768,512});depletion_add160(UnitTypes::Protoss_Pylon,1,{768,768});
    depletion_add160(UnitTypes::Protoss_Stargate,1,{1024,1200});
    for(int i=0;i<8;++i)a.state_functions::next_frame();
    auto* workerType=a.get_unit_type(UnitTypes::Protoss_Probe);auto* buildingType=a.get_unit_type(UnitTypes::Protoss_Fleet_Beacon);
    // Fund the full old worker quota as well as the actual construction goal.
    // Finishing with spare funds and only one builder proves that lack of money
    // is not what prevented an accidental refill of the spent mineral line.
    const int bank=18*workerType->mineral_cost+buildingType->mineral_cost;
    a.st.current_minerals[1]=bank;a.st.current_gas[1]=buildingType->gas_cost;
    a.towns[1].builds={{int(UnitTypes::Protoss_Probe),18,250},{int(UnitTypes::Protoss_Fleet_Beacon),1,100}};
    need89(a.towns[1].workers.empty()&&depletion_town_count160(0,UnitTypes::Protoss_Probe)==0
        &&a.ai_worker_production_needed160(1),"Unstaffed spent town did not recognize its feasible authored construction goal");
    a.ai_spend_requests112(1,a.towns[1].builds);
    need89(depletion_worker_queues160()==1&&a.st.current_minerals[1]==bank-workerType->mineral_cost
        &&!a.ai_worker_production_needed160(1)&&a.extra_towns[1][0].workers==remoteIds,
        "Authored construction failed to buy one local Probe or reopened production before that paid Probe completed");
    depletion_wait_real_count160(0,18,UnitTypes::Protoss_Probe);
    unit_t* beacon=nullptr;const int initialFrame=a.st.current_frame;
    for(int frame=0;frame<3600;++frame) {
        native_step();beacon=find89(UnitTypes::Protoss_Fleet_Beacon,1);
        if(beacon&&g_campaign->u_completed(beacon))break;
    }
    need89(g_campaign->st.current_frame>initialFrame&&beacon&&g_campaign->u_completed(beacon),
        "Paid local Probe never completed the ordinary Fleet Beacon goal");
    for(int frame=0;frame<720;++frame)native_step();
    auto& after=*g_campaign;int local=0;
    for(auto* u:ptr(after.st.player_units[1]))if(after.unit_is(u,UnitTypes::Protoss_Probe)&&!after.unit_dying(u)&&after.ai_unit_town(1,u)==0)++local;
    need89(local==1&&count89(UnitTypes::Protoss_Probe,1)==3&&depletion_worker_queues160()==0
        &&depletion_town_count160(0,UnitTypes::Protoss_Probe,true)==1&&!after.ai_worker_production_needed160(1)
        &&after.st.current_minerals[1]==17*workerType->mineral_cost&&after.st.current_gas[1]==0,
        "Finished construction refilled the old 18-Probe quota or failed to pay exact native worker/building costs");
    need89(after.extra_towns[1][0].workers==remoteIds,"Local builder recovery rewrote remote worker membership");
    for(auto id:remoteIds)need89(after.get_unit(id)&&after.ai_unit_town(1,after.get_unit(id))==1,
        "Local builder recovery stole or replaced an existing expansion Probe");
    depletion_wait_real_count160(0,18,UnitTypes::Protoss_Probe);
    for(int kind=0;kind<6;++kind) {
        const int race=kind==3?0:kind==4?1:2;
        depletion_reset160(race);auto& reject=*g_campaign;
        reject.towns[1].supply=reject.extra_towns[1][0].supply=false;
        depletion_add160(depletion_depot_type160(race),1,{2048,512});
        auto* remote=depletion_add160(depletion_worker_type160(race),1,{2048,800});depletion_remote_worker160(remote);
        const auto remoteId=reject.get_unit_id(remote);UnitTypes goal=UnitTypes::Protoss_Fleet_Beacon;
        if(kind==3){goal=UnitTypes::Zerg_Lair;depletion_add160(UnitTypes::Zerg_Spawning_Pool,1,{1024,1200});}
        else if(kind==4){goal=UnitTypes::Terran_Comsat_Station;depletion_add160(UnitTypes::Terran_Academy,1,{1024,1200});}
        else if(kind!=0)depletion_add160(UnitTypes::Protoss_Stargate,1,{1024,1200});
        if(kind==1)const_cast<game_state&>(reject.game_st).unit_type_allowed[1][goal]=false;
        if(kind==2)reject.towns[1].limits[int(goal)]=255;
        if(kind==5)depletion_add160(goal,1,{768,768});
        reject.towns[1].builds={{int(depletion_worker_type160(race)),18,250},{int(goal),1,100}};
        reject.st.current_minerals[1]=1000;reject.st.current_gas[1]=1000;
        need89(!reject.ai_worker_production_needed160(1)&&!reject.ai_produce(1,int(depletion_worker_type160(race)))
            &&depletion_worker_queues160()==0&&reject.st.current_minerals[1]==1000&&reject.st.current_gas[1]==1000
            &&reject.ai_unit_town(1,remote)==1&&reject.get_unit(remoteId)==remote,
            "Missing-prerequisite, forbidden, capped, morph-only, add-on-only or satisfied building goal recruited an unnecessary local worker");
    }
}
static void depletion_cases160() {
    depletion_membership160();depletion_cargo160();depletion_busy160();depletion_invalid_depots160();depletion_policy160();
    depletion_gas_paid160();depletion_gas_rejections160();depletion_gas_dispatch160();depletion_gas_busy160();depletion_borrowed_quota160();
    depletion_worker_production160();
    depletion_remaining_gas160();depletion_placement_boundaries160();depletion_archives_retry160();
    depletion_local_builder160();
    std::cout<<"PASS depletion160 boundaries: three worker races, persistent and borrowed town quotas, real cargo, paid gas construction, resource/policy rejection, same-frame gas dispatch, busy-worker preservation and deterministic save continuation; checks="<<checks89<<"\n";
}
