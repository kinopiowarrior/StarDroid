// Included inside campaign_ai. Official campaigns have one shared attack party per player.
// The region referenced by attack_do is the gathering area. Its goal is a different region.
bool campaign_attacks253() const {
    return game_st.retail_parity253 && retail_ai224() && !melee_ai && ai_campaign_session137();
}

struct campaign_route253 {
    int stage=-1, goal=-1;
    unit_t* enemy=nullptr;
};

template<class F>
void campaign_neighbors253(int index,bool air,F fn) const {
    const auto& r=game_st.regions.regions[index];
    for(const auto* n:r.walkable_neighbors)if(n->index)fn(int(n->index));
    if(air)for(const auto* n:r.non_walkable_neighbors)if(n->index)fn(int(n->index));
}

// PC 1.16.1 starts at friendly buildings, or at surviving units without a base.
// Flood through open terrain. A hostile frontier and its immediate hinterland
// stop further expansion. Only the exposed enemy regions can become goals.
campaign_route253 campaign_route_for253(int owner,xy origin) {
    const auto& map=game_st.regions.regions;
    enum territory : uint8_t { unknown, hostile, contact, goal, covered, home, open };
    a_vector<uint8_t> mark(map.size(),unknown);
    a_vector<unit_t*> targets(map.size(),nullptr);
    bool found=false;
    for(bool buildings:{true,false}) {
        for(auto* u:ptr(st.player_units[owner])) {
            if(!u->sprite || unit_dying(u) || ut_turret(u) || (buildings&&!ut_building(u)))continue;
            mark[get_region_at(u->sprite->position)->index]=home;
            found=true;
        }
        if(found)break;
    }
    if(!found)return {};
    for(auto* u:ptr(st.visible_units)) {
        if(!u->sprite || unit_dying(u) || (!ut_building(u)&&!unit_can_attack(u)) || unit_is_undetected(u,owner))continue;
        const auto other=u->owner==11?u->sprite->owner:u->owner;
        if(other>=12 || st.alliances[owner][other])continue;
        const auto ix=get_region_at(u->sprite->position)->index;
        mark[ix]=hostile;
        if(!targets[ix] || (ut_building(u)&&!ut_building(targets[ix])))targets[ix]=u;
    }
    a_vector<int> frontier,next,contacts;
    for(size_t i=0;i<map.size();++i)if(mark[i]==home)frontier.push_back(int(i));
    while(!frontier.empty()) {
        next.clear();contacts.clear();
        for(int i:frontier)campaign_neighbors253(i,true,[&](int j) {
            if(mark[j]==hostile){mark[j]=contact;contacts.push_back(j);}
            else if(mark[j]==unknown){mark[j]=open;next.push_back(j);}
        });
        for(int j:contacts) {
            mark[j]=goal;
            campaign_neighbors253(j,true,[&](int k){if(mark[k]==unknown)mark[k]=covered;});
        }
        frontier.swap(next);
    }

    bool air=false;
    for(int type=0;type<228;++type)if(towns[owner].wave[type]>0) {
        if(!ut_flyer(get_unit_type(UnitTypes(type)))){air=false;break;}
        air=true;
    }
    const bool campaign=ai_campaign_flag223(owner);
    a_vector<campaign_route253> choices;
    a_vector<uint8_t> depth(map.size());
    a_vector<int> reached;
    // The first pass prefers some separation. Retry with close formations
    // only when none of the potential goals has a suitable gathering area.
    for(bool close:{false,true}) {
        for(int dest=1;dest<int(map.size());++dest)if(mark[dest]==goal) {
            reached.clear();
            reached.push_back(dest);depth[dest]=1;
            for(size_t k=0;k<reached.size();++k) {
                const int i=reached[k];
                if(depth[i]>=6)continue;
                campaign_neighbors253(i,air,[&](int j) {
                    if(depth[j]||mark[j]!=open)return;
                    int state=ai_drop_region_state223(owner,j);
                    if(state!=0&&state!=4&&state!=5)return;
                    depth[j]=depth[i]+1;reached.push_back(j);
                });
            }
            std::sort(reached.begin(),reached.end());
            int stage=-1,fallback=-1;
            size_t largest=0;
            for(int d:{4,3,5,6,2}) {
                if(!close && d<4)continue;
                int best=std::numeric_limits<int>::max();
                for(int j:reached)if(depth[j]==d) {
                    const auto& list=regions112[owner];
                    auto it=std::lower_bound(list.begin(),list.end(),j,[](const auto& r,int n){return r.region<n;});
                    if(it!=list.end() && it->region==j && (it->flags&32))continue;
                    if(map[j].tile_count>largest){largest=map[j].tile_count;fallback=j;}
                    if(map[j].tile_count<60)continue;
                    int distance=xy_length(ai_region_center112(j)-origin);
                    if(distance<best){stage=j;best=distance;}
                }
                if(stage>=0)break;
            }
            for(int i:reached)depth[i]=0;
            if(stage<0 && campaign)stage=fallback;
            if(stage>=0)choices.push_back({stage,dest,targets[dest]});
        }
        if(!choices.empty())break;
    }
    if(choices.empty())return {};
    if(choices.size()==1 || !campaign)return choices.front();
    return choices[lcg_rand(40)%choices.size()];
}

// A concave region's center can be in a neighboring region. Store an actual
// point within the region so the path, save validator and arrival test agree.
xy campaign_point253(int id,xy fallback) const {
    const xy center=ai_region_center112(id);
    auto inside=[&](xy v){return is_in_map_bounds(v)&&int(get_region_at(v)->index)==id;};
    if(inside(center))return center;
    if(inside(fallback))return fallback;
    const auto& r=game_st.regions.regions[id];
    int best=std::numeric_limits<int>::max();
    xy point=center;
    for(int y=int(r.tile_area.from.y);y<=int(r.tile_area.to.y);++y)
        for(int x=int(r.tile_area.from.x);x<=int(r.tile_area.to.x);++x) {
            xy v{x*32+16,y*32+16};
            int d=xy_length(center-v);
            if(d<best&&inside(v)){point=v;best=d;}
        }
    return point;
}

void campaign_order253(unit_t* u,xy pos) {
    if(u_loaded(u)||ai_lifting(u->owner,u)||unit_is_disabled(u)||(ai_casting(u)&&!u_burrowed(u)))return;
    const auto order=unit_is(u,UnitTypes::Terran_Medic)?Orders::HealMove:
        (campaign_orders254() && region_policy112s[u->owner].attack_phase==1 ? Orders::HarassMove : Orders::AttackMove);
    ai_order_assault158(u,get_order_type(order),pos);
}

// Recruitment remains open for the lifetime of a gathering region. Count
// actual living members, including both modes of a requested siege tank.
bool campaign_gather253(int owner,bool recruit=true) {
    const auto& plan=region_policy112s[owner];
    auto& group=ai_town(owner,plan.attack_town).attackers;
    auto need=towns[owner].wave;
    need[5]+=need[30];need[30]=0;
    auto type_of=[](unit_t* u){const int id=int(u->unit_type->id);return id==30?5:id;};
    group.erase(std::remove_if(group.begin(),group.end(),[&](unit_id id){
        auto* u=get_unit(id);
        if(!u||unit_dying(u)||u->owner!=owner||ai_bunker_troop(u))return true;
        int type=type_of(u);if(type<228)--need[type];
        return false;
    }),group.end());
    auto shortfall=[&](){return std::any_of(need.begin(),need.end(),[](int n){return n>0;});};
    if(campaign_normal255() && campaign_owner254(owner)) {
        // The player manager counts units in training when allocating slots.
        // The region manager, independently, waits for real, completed members.
        // Only an existing unit or morph counts here, never a queued command.
        if(!recruit || !shortfall())return !shortfall();
        auto slots=need;
        struct candidate255 { unit_t* unit; bool post; int distance; };
        a_vector<candidate255> available;
        for(auto* u:ptr(st.player_units[owner])) {
            if(!u->sprite||unit_dying(u)||ut_turret(u))continue;
            int type=type_of(u);
            if(!u_completed(u)||u->order_type->id==Orders::CompletingArchonSummon||
               u->order_type->id==Orders::ResetCollision) {
                int amount=1;
                if(unit_is_egg(u)&&!u->build_queue.empty()){
                    const auto* result=u->build_queue.front();
                    type=int(result->id);
                    if(ut_two_units_in_one_egg(result))amount=2;
                }
                if(type<228 && !ai_attacking_any115(owner,u))slots[type]-=amount;
                continue;
            }
            if(type>=228||slots[type]<=0||ut_building(u)||ut_worker(u)||u_loaded(u)||
               us_hidden(u)||unit_is_fighter(u)||unit_is_disabled(u)||u_iscript_nobrk(u)||
               ai_attacking_any115(owner,u)||ai_assault_member158(owner,u)||ai_lifting(owner,u)||
               ai_bunker_troop(u)||(type==0&&u->order_type->id==Orders::EnterTransport)||
               (u_order_not_interruptible(u)&&!u_burrowed(u))||(ai_casting(u)&&!u_burrowed(u)))continue;
            // Infantry on the retail exemption list can be called up
            // even when badly wounded. Other units need half their
            // displayed health, including shields.
            if(type!=0 && type!=32 && type!=37 && type!=38 && type!=65 && type!=66 &&
                visible_hp_plus_shields(u)<max_visible_hp_plus_shields(u)/2)continue;
            const bool post=campaign_post254(owner,u);
            if(!post && ai_defence_reserved97(owner,u))continue;
            available.push_back({u,post,xy_length(u->position-plan.staging)});
        }
        // Prefer spare troops to assigned guards. Break equal distances in
        // the original player-list order to keep replays deterministic.
        std::stable_sort(available.begin(),available.end(),[](const auto& a,const auto& b) {
            return a.post!=b.post ? !a.post : a.distance<b.distance;
        });
        for(const auto& c:available) {
            auto* u=c.unit;
            const int type=type_of(u);
            if(slots[type]<=0)continue;
            if(c.post)campaign_release254(owner,u,plan.staging_region);
            group.push_back(get_unit_id(u));
            --slots[type];--need[type];
            campaign_order253(u,plan.staging);
        }
        return !shortfall();
    }
    for(int pass=0;pass<(campaign_orders254()?2:1) && shortfall();++pass)
    for(auto* u:ptr(st.player_units[owner])) {
        const int type=type_of(u);
        if(type>=228||need[type]<=0||!u->sprite||unit_dying(u)||!u_completed(u)||ut_building(u)||
           ut_turret(u)||u_loaded(u)||us_hidden(u)||unit_is_fighter(u)||unit_is_disabled(u)||
           ai_attacking_any115(owner,u)||ai_assault_member158(owner,u)||ai_lifting(owner,u)||
           (pass?!campaign_post254(owner,u):ai_defence_reserved97(owner,u))||ai_bunker_troop(u)||u_iscript_nobrk(u)||
           (u_order_not_interruptible(u)&&!u_burrowed(u))||(ai_casting(u)&&!u_burrowed(u)))continue;
        if(pass)campaign_release254(owner,u,plan.staging_region);
        group.push_back(get_unit_id(u));--need[type];
        campaign_order253(u,plan.staging);
    }
    return !shortfall();
}

// Both attack_prepare and attack_do reserve a region, even before any
// requested unit is available. Only attack_do sleeps and retries.
bool campaign_dispatch253(int owner,xy origin) {
    auto& p=region_policy112s[owner];
    if(readiness224[owner]&accepted224)return true;
    if(p.attack_phase==2)return true;
    if(p.attack_phase==1)return ai_drop_region_state223(owner,p.staging_region)!=8;
    if(p.target_region>=0)return ai_drop_region_state223(owner,p.target_region)!=8;
    const auto route=campaign_route_for253(owner,origin);
    if(!route.enemy)return true;
    const xy stage=campaign_point253(route.stage,{-1,-1});
    const xy goal=campaign_point253(route.goal,route.enemy->sprite->position);
    if(!is_in_map_bounds(stage)||int(get_region_at(stage)->index)!=route.stage)return true;
    if(p.target_expansion&&p.repeat_attacks){--p.repeat_attacks;p.target_expansion=false;}
    p.staging_region=route.stage;p.target_region=route.goal;p.staging=stage;p.target=goal;
    p.target_unit=get_unit_id(route.enemy);
    p.attack_phase=1;p.attack_town=active_town_owner==owner?active_town_index:0;
    p.started=p.last_progress=ai_clock;
    ai_region112(owner,p.staging_region).state=8;
    if(!campaign_normal255()||!campaign_owner254(owner))campaign_gather253(owner);
    return false;
}

// Each PC region sweep visits 333 slots. The initial cursor is zero, then
// regions 1..2499 repeat for each of eight owners. Derive the cursor from
// the saved script clock, independently of frame rate or paused dialogue.
bool campaign_region_due253(int owner,int stage) const {
    constexpr int slots=2499*8;
    const int cursor=int((int64_t(ai_clock)-1)*333%slots);
    return (owner*2499+stage-cursor+slots)%slots<333;
}

void campaign_attack_tick253(int owner) {
    auto& p=region_policy112s[owner];
    if(p.attack_phase!=1)return;
    const bool visit=campaign_region_due253(owner,p.staging_region);
    // The player rotation is already saved. Use its next slot, before
    // the end-of-tick update, for recruitment. Departure uses region visits.
    const bool managed=campaign_normal255() && campaign_owner254(owner);
    const bool recruit=managed ? ai_clock>=next_town_update223 && ai_clock/16>=10 &&
          (town_update_owner223+1)%8==owner : visit;
    if(!visit&&!recruit)return;
    auto& town=ai_town(owner,p.attack_town);
    const bool full=campaign_gather253(owner,recruit);
    if(!visit)return;
    const int limit=ai_campaign_flag223(owner)?180:120;
    // quick_attack can move the start before tick zero. Round down so
    // a fractional second there does not postpone the deadline by a second.
    const int start_seconds=p.started>=0?p.started/16:(p.started-15)/16;
    const bool expired=ai_clock/16-start_seconds>=limit;
    if(!expired) {
        if(!full)return;
        for(auto id:town.attackers) {
            auto* u=get_unit(id);
            if(u_loaded(u)||u->connected_unit||(u->order_target.unit&&unit_target_is_enemy(u,u->order_target.unit)))continue;
            if(int(get_region_at(u->position)->index)!=p.staging_region) {
                if(ai_melee_idle115(u))campaign_order253(u,p.staging);
                return;
            }
        }
    }
    // State 8 ends on departure, even for an empty party. The reservation
    // survives until attack_clear so the interpreter can observe completion.
    ai_region112(owner,p.staging_region).state=0;
    ai_region112(owner,p.target_region).state=1;
    p.attack_phase=2;p.last_progress=ai_clock;
    for(auto id:town.attackers)campaign_order253(get_unit(id),p.target);
    if(!town.attackers.empty())++town.attacks;
}

// A cleared script may assemble its next wave while the previous one fights.
// Keep the original orders and release idle survivors for later assignments.
void campaign_prune253(int owner) {
    for(auto& group:assaults158[owner]) {
        auto& units=group.units;
        units.erase(std::remove_if(units.begin(),units.end(),[&](unit_id id) {
            auto* u=get_unit(id);
            if(!u||u->owner!=owner||unit_dying(u))return true;
            return ai_clock-group.last_progress>=24 && !u_loaded(u)&&!ai_lifting(owner,u)
                   &&ai_melee_idle115(u)&&u->order_queue.empty();
        }),units.end());
    }
    ai_prune_assaults158(owner);
}
