// Included inside campaign_ai after the training-slot bookkeeping.
bool campaign_normal258() const {
    return game_st.retail_parity258 && campaign_normal256();
}

// The same group of town buildings establishes opening defense demand
// and the priority of the soldiers assigned to meet it.
bool campaign_defended_site258(const unit_t* u,int owner) const {
    return u && u->owner==owner && !unit_dying(u) && u_grounded_building(u) && u_completed(u) &&
        !unit_is(u,UnitTypes::Terran_Bunker) && !unit_is(u,UnitTypes::Terran_Missile_Turret) &&
        !unit_is(u,UnitTypes::Protoss_Photon_Cannon) && !unit_is(u,UnitTypes::Zerg_Creep_Colony) &&
        !unit_is(u,UnitTypes::Zerg_Sunken_Colony) && !unit_is(u,UnitTypes::Zerg_Spore_Colony);
}

// Map the port's saved territory and military home to the campaign
// priorities used by the PC region manager (4390a0, 43bac0).
int campaign_priority258(int owner,int region) {
    int state=ai_drop_region_state223(owner,region);
    if(state>=7)return 110;
    if(state==6)return 100;
    int rank=(state==1||state==2)?70:10;
    if(ai_clock>=160)for(auto id:towns[owner].structures223) {
        auto* site=get_unit(id);
        if(!campaign_defended_site258(site,owner)||!site->sprite||
           int(get_region_at(site->position)->index)!=region)continue;
        if(ut_resource_depot(site))return 100;
        rank=std::max(rank,50);
    }
    return rank;
}

// The fallback search can pull a soldier from a less urgent assignment.
// Consider it alongside the nearest eligible guard. Keep a tied guard.
unit_t* campaign_recruit258(int owner,int region,int priority,int type,xy center,
                            unit_t* best,int distance) {
    for(auto* u:ptr(st.player_units[owner])) {
        int source=u->military_home_region223;
        if(source<0||source==region||!u->sprite||!ai_type(u,type)||unit_dying(u)||
           !u_completed(u)||u_hallucination(u)||unit_is_disabled(u)||u_iscript_nobrk(u)||ut_hero(u)||
           (!u_in_bunker(u)&&(u_loaded(u)||us_hidden(u)))||ai_lifting(owner,u)||
           ai_assault_member158(owner,u)||ai_attacking_any115(owner,u))continue;
        if(type==0 && u->order_type->id==Orders::EnterTransport)continue;
        if(type!=0 && type!=32 && type!=37 && type!=38 && type!=65 && type!=66 &&
           visible_hp_plus_shields(u)<max_visible_hp_plus_shields(u)/2)continue;
        int d=xy_length(u->position-center);
        if(d>=distance||!is_reachable(u,center)||campaign_priority258(owner,source)>=priority)continue;
        distance=d;
        best=u;
    }
    return best;
}

// On a town visit PC 4326a0 walks slots 1 through 4 in increasing order.
// Each removal compacts the queue. A unit shifted into the slot just
// visited survives this pass. Slot zero is the active order.
// Only release tracked AI reservations. Leave scenario orders alone.
void campaign_replan258(int owner) {
    for(size_t i=0;i<=extra_towns[owner].size();++i) {
        const auto& a=ai_town(owner,int(i));
        if(!a.active)continue;
        for(auto id:a.structures223) {
            auto* producer=get_unit(id);
            if(!producer||producer->owner!=owner||unit_dying(producer)||!ut_building(producer))continue;
            for(size_t slot=1;slot<producer->build_queue.size();++slot) {
                const int type=int(producer->build_queue[slot]->id);
                auto owns=[&](const auto& job,int index) {
                    return job.producer==id && index==int(slot) && job.type==type;
                };
                bool assigned=false;
                for(const auto& guard:resource_guards97[owner])
                    if(owns(guard,guard.slot256)){assigned=true;break;}
                if(!assigned)for(const auto& job:reinforcements256[owner])
                    if(owns(job,job.slot)){assigned=true;break;}
                // This also moves the surviving reservations with their units.
                if(assigned)cancel_build_queue(producer,slot);
            }
        }
    }
}

// A town visit can move several soldiers out of the same region. Build
// the ledger once, charge each departure, and only credit reinforcements
// on the next visit. Count a soldier at its assigned home or its current
// position, never at both. This scratch data is empty between visits.
struct campaign_strength258 {int ground=0,air=0;};
a_vector<campaign_strength258> campaign_balance258;
int campaign_balance_owner258=-1;
void campaign_begin_visit258(int owner) {
    if(ai_clock<160 || !campaign_normal258() || !campaign_ready256(owner) ||
       !st.completed_unit_counts[owner][UnitTypes::Terran_Bunker])return;
    campaign_balance_owner258=owner;
    campaign_balance258.assign(game_st.regions.regions.size(),campaign_strength258{});
    for(auto* u:ptr(st.player_units[owner])) {
        if(!u->sprite||unit_dying(u)||!u_completed(u)||ut_turret(u)||u_loaded(u)||us_hidden(u))continue;
        const int home=u->military_home_region223;
        const int id=home>=0?home:int(get_region_at(u->position)->index);
        if(size_t(id)>=campaign_balance258.size())continue;
        auto& strength=campaign_balance258[id];
        strength.air+=u->air_strength;
        strength.ground+=u->ground_strength;
    }
}
void campaign_end_visit258() {
    campaign_balance_owner258=-1;
    campaign_balance258.clear();
}
void campaign_debit258(int owner,const unit_t* u) {
    int home=u->military_home_region223;
    if(owner!=campaign_balance_owner258||size_t(home)>=campaign_balance258.size())return;
    auto& strength=campaign_balance258[home];
    strength.air-=u->air_strength;
    strength.ground-=u->ground_strength;
}

// PC 43bc40 prefers nearby military personnel that can be spared.
// The air test accepts equality. The ground test is strict. A soldier
// with no strength in that category does not have to pass its test.
bool campaign_spare258(int owner,unit_t* u) {
    const int home=u->military_home_region223;
    if(owner!=campaign_balance_owner258||size_t(home)>=campaign_balance258.size()||
       u_loaded(u)||ai_drop_region_state223(owner,home)>=7)return false;
    const int priority=campaign_priority258(owner,home);
    const int air=priority>=100?600:0;
    const int ground=priority>=100?600:priority>=50?std::max(0,100-2*(1+(ai_clock-1)/60)):0;
    const auto& strength=campaign_balance258[home];
    return (!u->air_strength||strength.air-u->air_strength>=air) &&
           (!u->ground_strength||strength.ground-u->ground_strength>ground);
}

// PC 4a1d80 and 4384f0. The loader executes two updates before the
// campaign manager exists. A computer patrol can fall back to PlayerGuard
// there. Recover the idle order only after difficulty and replay rules
// are known. Leave scripted orders, cargo and explicit targets alone.
void campaign_initial_patrol258(int owner) {
    if(!campaign_normal258())return;
    for(auto* u:ptr(st.player_units[owner])) {
        if(!u->sprite||unit_dying(u)||!u_completed(u)||u_loaded(u)||us_hidden(u)||
           !u_can_move(u)||unit_is_disabled(u)||!u->order_queue.empty()||u->order_target.unit||
           u->order_type->id!=Orders::PlayerGuard||u->unit_type->computer_ai_idle->id!=Orders::AIPatrol)continue;
        u->order_type=get_order_type(Orders::AIPatrol);
        u->order_state=2;
        u->main_order_timer=14; // The second setup update already elapsed.
    }
}

// Idle detectors prefer unvisited friendly neighbors, then visited
// friendly neighbors, then the same two groups outside friendly territory.
// An occupied patrol can still be reassigned to a detector request.
void campaign_scout258(unit_t* u) {
    const int owner=u->owner;
    const auto* current=get_region_at(u->position);
    // The first territory pass adds records for previously unknown
    // neighbors. Classify those records before looking for patrol sites.
    ai_refresh_regions112(owner);
    int groups[4][16]={};
    int counts[4]={};
    auto consider=[&](const regions_t::region* next) {
        const auto& r=ai_region112(owner,int(next->index));
        if(r.state!=4 && r.state!=5)return;
        const int group=((r.flags&1)?0:2)+((r.flags&4)?1:0);
        if(counts[group]<16)groups[group][counts[group]++]=r.region;
    };
    for(auto* next:current->walkable_neighbors)consider(next);
    if(u_flying(u))for(auto* next:current->non_walkable_neighbors)if(next->index)consider(next);
    int target=int(current->index);
    for(int i=0;i<4;++i)if(counts[i]) {
        target=groups[i][lcg_rand(55)%counts[i]];
        break;
    }
    const int state=ai_drop_region_state223(owner,target);
    if(state!=4 && state!=5) {
        int distance=std::numeric_limits<int>::max();
        for(const auto& region:regions112[owner]) {
            if(region.region<=0||(region.state!=4 && region.state!=5))continue;
            const int d=xy_length(u->position-ai_region_center112(region.region));
            if(d<distance){distance=d;target=region.region;}
        }
    }
    auto& chosen=ai_region112(owner,target);
    chosen.flags|=4;
    chosen.last_scouted=ai_clock;
    set_unit_move_target(u,ai_region_center112(target));
}
