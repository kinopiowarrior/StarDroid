// Included inside campaign_ai. Guard homes and military regions use the
// normal saved records. A map guard starts bound, with no pending wake time.
bool campaign_owner254(int owner) const {
    return owner>=0 && owner<8 && (owner!=my_player || observer159) &&
        st.players[owner].controller==player_t::controller_computer_game;
}
void campaign_posts254() {
    for(int owner=0;owner<8;++owner)if(campaign_owner254(owner)) {
        campaign_initial_patrol258(owner);
        auto& posts=resource_guards97[owner];
        for(auto* u:ptr(st.player_units[owner])) {
            if(posts.size()>=249)break;
            const int type=int(u->unit_type->id);
            if(!u->sprite||unit_dying(u)||!u_completed(u)||ut_worker(u)||!ai_guard_type97(type)||
               u_hallucination(u)||unit_is_fighter(u)||(u->unit_type->ai_internal&2)||
               u->military_home_region223>=0||!is_in_map_bounds(u->position)||
               ai_defence_reserved97(owner,u))continue;
            resource_guard97 guard;
            guard.type=type==30?5:type;
            guard.home=u->position;
            guard.unit=get_unit_id(u);
            posts.push_back(guard);
        }
    }
}
bool campaign_post254(int owner,const unit_t* u) const {
    if(!campaign_orders254())return false;
    const auto id=get_unit_id(u);
    for(const auto& post:resource_guards97[owner])
        if(post.unit==id && (campaign_normal255()||!post.wake) && !post.producer.raw_value)return true;
    return false;
}
void campaign_ammo254(unit_t* u) override {
    // Normal campaigns schedule replenishment on the unit's own order
    // cycle. The first turn can arrive before the old town-wide cutoff.
    if((!campaign_normal256()&&ai_clock<16)||campaign_control_lock||scenario_units_paused()||!campaign_owner254(u->owner)||
       unit_dying(u)||!u_completed(u)||u_hallucination(u)||unit_is_disabled(u)||(!campaign_normal255()&&!u->build_queue.empty()))return;
    action_functions af(st,ai_actions);
    af.action_select(u->owner,u);
    af.action_train_fighter(u->owner);
}
// A transferred guard leaves a paid vacancy. Do not let the old post
// immediately reclaim the unit it just sent to a military region.
void campaign_release254(int owner,unit_t* u,int region) {
    const auto id=get_unit_id(u);
    for(auto& post:resource_guards97[owner])if(post.unit==id) {
        post.unit={};post.wake=ai_clock;
        break;
    }
    campaign_debit258(owner,u);
    u->military_home_region223=region;
}
void campaign_reserves254() {
    // The initial distribution is a single pass over the region table.
    // Later alerts use ai_defend. Repeating this opening pass whenever a
    // guard left its home emptied the next outpost and drained the map.
    constexpr int slots=2499*8, batch=333, settle=10*16;
    const bool turn=campaign_normal256();
    if(ai_clock<settle || ai_clock>=settle+(turn?64:(slots+batch-1)/batch) ||
       (turn&&ai_clock<next_town_update223) ||
       campaign_control_lock || scenario_units_paused())return;
    const int cursor=int((int64_t(ai_clock)-1)*batch%slots);
    const int remaining=slots-(ai_clock-settle)*batch;
    const int visits=std::min(batch,remaining);
    for(int owner=0;owner<8;++owner) {
        if(!campaign_owner254(owner)||!ai_campaign_flag223(owner))continue;
        const auto& lists=defence_lists96[owner];
        if(!lists[4][0] && !lists[5][0])continue;
        if(turn) {
            if((town_update_owner223+1)%8!=owner)continue;
        } else if((cursor-owner*2499+slots)%slots>=2499 && (owner*2499-cursor+slots)%slots>=visits)continue;
        a_vector<std::pair<int,bool>> homes;
        // Passive strength requests belong to the main town. Static defenses
        // contribute strength without requesting defenders of their own.
        if(!towns[owner].active)continue;
        for(auto id:towns[owner].structures223) {
            auto* u=get_unit(id);
            if(!campaign_defended_site258(u,owner))continue;
            int index=int(get_region_at(u->position)->index);
            if(index>0 && (turn||(owner*2499+index-cursor+slots)%slots<visits))homes.emplace_back(index,ut_resource_depot(u));
        }
        if(homes.empty())continue;
        std::sort(homes.begin(),homes.end());
        // Read strength once for this sweep. Moving one guard must not
        // create a cascade of new deficits later in the same batch.
        a_vector<std::array<int,2>> strengths(homes.size());
        for(auto* u:ptr(st.player_units[owner])) {
            if(!u->sprite||unit_dying(u)||!u_completed(u)||ut_turret(u)||u_loaded(u)||us_hidden(u))continue;
            const int current=u->military_home_region223>=0 ? u->military_home_region223 :
                int(get_region_at(u->position)->index);
            auto it=std::upper_bound(homes.begin(),homes.end(),std::make_pair(current,true));
            if(it==homes.begin() || (--it)->first!=current)continue;
            auto& strength=strengths[it-homes.begin()];
            // A bunker contributes the strength of its current occupants.
            const bool bunker=unit_is(u,UnitTypes::Terran_Bunker);
            strength[0]+=bunker ? get_unit_strength(u,true) : u->ground_strength;
            strength[1]+=bunker ? get_unit_strength(u,false) : u->air_strength;
        }
        for(size_t i=0;i<homes.size();++i) {
            const int region=homes[i].first;
            if(i+1<homes.size() && homes[i+1].first==region)continue;
            const bool depot=homes[i].second;
            const int demand=depot?600:100-2*(1+(ai_clock-1)/60);
            if(demand<=0)continue;
            auto& strength=strengths[i];
            const xy center=campaign_point253(region,{-1,-1});
            for(int pass=0;pass<=(depot?1:0);++pass) {
                const int air=turn && depot ? 1-pass : pass;
                if(strength[air]>=demand)continue;
                // PC 43f990 and 43e760 repeat a complete authored list
                // while it adds strength. Air and ground have separate budgets.
                const bool regional=turn && campaign_normal258();
                while(strength[air]<demand) {
                    const int before=strength[air];
                    for(int entry:lists[4+air]) {
                        if(!entry)break;
                        unit_t* best=nullptr;int distance=std::numeric_limits<int>::max();
                        for(const auto& post:resource_guards97[owner]) {
                            if(!post.unit.raw_value || post.wake || post.producer.raw_value)continue;
                            auto* u=get_unit(post.unit);
                            if(!u||u->owner!=owner||!ai_type(u,entry-1)||
                               u->military_home_region223>=0||unit_dying(u)||!u_completed(u)||
                               u_iscript_nobrk(u)||unit_is_disabled(u)||ut_hero(u)||
                               (!u_in_bunker(u) && (u_loaded(u)||us_hidden(u)||
                                (!ai_idle(u)&&u->order_type->id!=Orders::Burrowed &&
                                 !(turn&&(u->order_type->id==Orders::Sieging||u->order_type->id==Orders::StayInRange)))))||
                               !u->order_queue.empty()||ai_lifting(owner,u)||ai_assault_member158(owner,u)||
                               ai_attacking_any115(owner,u))continue;
                            if(!is_reachable(u,center)) {
                                bool available=false;
                                if(turn)find_pickup_transport223(u,available);
                                if(!available)continue;
                            }
                            if(turn && entry!=1 && entry!=33 && entry!=38 && entry!=39 && entry!=66 && entry!=67 &&
                                visible_hp_plus_shields(u)<max_visible_hp_plus_shields(u)/2)continue;
                            int d=xy_length(u->position-center);
                            if(d<distance){best=u;distance=d;}
                        }
                        if(regional)best=campaign_recruit258(owner,region,depot?100:50,entry-1,center,best,distance);
                        if(!best || (u_in_bunker(best) && !unit_unload(best)))continue;
                        campaign_release254(owner,best,region);
                        // A unit engaging a target changes its assignment
                        // without abandoning the current combat order.
                        if(!turn || best->order_type->id!=Orders::StayInRange)
                            ai_order_assault158(best,get_order_type(Orders::AtkMoveEP),center);
                        if(regional) {
                            strength[air]+=ai_defence_type_strength97(entry-1,air);
                        } else {
                            strength[0]+=best->ground_strength;
                            strength[1]+=best->air_strength;
                        }
                    }
                    if(!regional || strength[air]<=before)break;
                }
            }
        }
    }
}
