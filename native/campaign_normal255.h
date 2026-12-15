// Called from ComputerAI on the individual worker's order tick. A worker
// without an active town still uses its DAT idle order.
bool campaign_worker255(unit_t* u) override {
    const int owner=u->owner;
    if(!has_computer_town222(owner) || ai_town_detached224(u))return false;
    const auto id=get_unit_id(u);
    for(size_t i=0;i<=extra_towns[owner].size();++i) {
        auto& a=ai_town(owner,int(i));
        if(!a.active||std::find(a.workers.begin(),a.workers.end(),id)==a.workers.end())continue;
        if(!u_completed(u)||u_loaded(u)||unit_dying(u)||unit_is_disabled(u)||
            u_iscript_nobrk(u)||u->current_build_unit)return true;
        // The engine keeps a collision-reset sentinel behind a harvest
        // order until mining stops. It is not a pending player command.
        for(const auto& pending:u->order_queue)
            if(pending.order_type->id!=Orders::ResetHarvestCollision)return true;
        if(!u->build_queue.empty()) {
            if(ut_building(u->build_queue.front()))cancel_build_queue(u);
            else return true;
        }
        if(u->carrying_flags&3) {
            set_unit_order(u,get_order_type((u->carrying_flags&2)?Orders::ReturnMinerals:Orders::ReturnGas));
            return true;
        }
        if(campaign_normal256() && campaign_construct256(u,int(i)))return true;
        unit_t* target=nullptr;
        if(ai_clock>=10*16) {
            int gas=0;
            for(auto wid:a.workers) {
                auto* w=get_unit(wid);
                if(!w||w==u||unit_dying(w)||!ut_worker(w))continue;
                auto* res=w->order_type->id==Orders::Harvest1?w->order_target.unit:ai_resource_target160(w);
                if(res&&unit_is_refinery(res))++gas;
            }
            if(gas<2)for(auto sid:a.structures223) {
                auto* ref=get_unit(sid);
                if(ref&&ref->owner==owner&&u_completed(ref)&&!unit_dying(ref)&&unit_is_refinery(ref)
                    &&ref->building.resource.resource_count&&is_reachable(u,ref->position)){
                    target=ref;break;
                }
            }
        }
        auto* old=u->worker.target_resource_unit;
        if(!target&&old&&unit_is_mineral_field(old)&&!unit_dying(old)&&old->building.resource.resource_count)
            target=old;
        if(!target) {
            const xy center=u->position;
            const int height=get_ground_height_at(center);
            const bool limited=a.workers.size()<=12;
            const bool retail=campaign_normal256();
            auto* designated=ai_designated_mineral225(a);
            if(retail && designated && !designated->building.resource.claimed256)target=designated;
            auto field=[&](int range,bool free){
                return find_nearest_unit(center,square_at(center,range),[&](const unit_t* m){
                    if(!unit_is_mineral_field(m)||m->owner!=11||unit_dying(m)||!u_completed(m)||
                       !m->building.resource.resource_count||(free&&m->building.resource.is_being_gathered))return false;
                    if(retail && limited && m->building.resource.claimed256)return false;
                    return unit_position_is_explored(u,m->position)&&get_ground_height_at(m->position)==height&&
                        any_neighbor_tile_unoccupied(m)&&is_reachable(u,m->position)&&
                        unit_long_path_distance(m,m->position,center)<=2*range;
                });
            };
            if(!target)target=field(limited?512:256,true);
            if(!target && !retail)target=field(384,false);
            if(!target)target=designated;
            // An outlying worker can start on gas even before the first
            // periodic gas staffing check. Prefer a non-depleted refinery.
            if(retail && !target) {
                for(auto sid:a.structures223) {
                    auto* ref=get_unit(sid);
                    if(!ref||ref->owner!=owner||unit_dying(ref)||!u_completed(ref)||
                       !unit_is_refinery(ref)||!is_reachable(u,ref->position))continue;
                    target=ref;
                    if(ref->building.resource.resource_count)break;
                }
            }
        }
        if(target) {
            if(campaign_normal256() && unit_is_mineral_field(target))target->building.resource.claimed256=true;
            set_unit_order(u,get_order_type(Orders::Harvest1),target);
            ++a.orders;
        }
        return true;
    }
    return false;
}

// A guard Vulture chooses one defended region, then two independent
// offsets. A rejected location consumes this attempt, without a reroll.
bool campaign_mine255(unit_t* u) override {
    if(!unit_can_use_tech(u,get_tech_type(TechTypes::Spider_Mines))||!u->order_queue.empty()||
        u_iscript_nobrk(u)||unit_is_disabled(u)||!u_completed(u))return false;
    const int owner=u->owner;
    // Do not create territory for a dormant player. Before the first
    // town starts, scenario units may still be under trigger control.
    if(!has_computer_town222(owner))return false;
    ai_refresh_regions112(owner);
    const auto& regions=regions112[owner];
    auto candidate=[&](const region_state112& r) {
        return r.region>0 && size_t(r.region)<game_st.regions.regions.size() &&
               (r.state==4 || r.state==5) && (r.flags&(1|valued_area222));
    };
    int count=0;
    for(const auto& r:regions)if(candidate(r))++count;
    if(!count)return false;
    int choice=lcg_rand(44)%count;
    for(const auto& r:regions)if(candidate(r)&&choice--==0) {
        const int dx=(lcg_rand(45)&511)-256;
        const int dy=(lcg_rand(46)&511)-256;
        const xy site=restrict_pos_to_map_bounds(ai_region_center112(r.region)+xy(dx,dy));
        if(!is_reachable(u,site)||get_region_at(site)->flags==0x1ffd)return false;
        for(auto* near:find_units(square_at(site,96)))if(near->owner==owner&&
            unit_is(near,UnitTypes::Terran_Vulture_Spider_Mine))return false;
        set_unit_order(u,get_order_type(Orders::PlaceMine),site);
        return true;
    }
    return false;
}

// Space out regional reinforcements. The perpendicular displacement is
// chosen first, then the distance is varied along the new heading. Keep
// the authored point if the group changes or the result leaves the map.
xy campaign_defence_point255(unit_t* u,xy goal) {
    if(!is_in_map_bounds(goal)||!is_in_map_bounds(u->position))return goal;
    const auto* from=get_region_at(u->position);
    const auto* dest=get_region_at(goal);
    if(from->group_index!=dest->group_index)return goal;
    const xy origin=to_xy(from->center);
    const auto side=xy_direction(goal-origin)+((lcg_rand(56)&8)?64_dir:-64_dir);
    const xy aim=goal+to_xy(direction_xy(side,lcg_rand(56)&127));
    const int length=std::max(0,xy_length(aim-origin)+(lcg_rand(56)&127)-64);
    const xy point=origin+to_xy(direction_xy(xy_direction(aim-origin),length));
    if(!is_in_map_bounds(point)||get_region_at(point)->group_index!=dest->group_index)return goal;
    return point;
}
