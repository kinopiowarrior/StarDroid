// Included inside campaign_ai. The scenario's control lock, player scripts
// and already launched waves take precedence over routine town maintenance.
bool campaign_ready256(int owner) const {
    return campaign_normal256() && campaign_owner254(owner) &&
        !campaign_control_lock && !scenario_units_paused();
}

#include "campaign_heap256.h"

// Track a paid order by its producer and its actual slot. Two identical
// units on the same training line must never take each other's posts.
struct reinforcement256 { unit_id producer;int slot,type,region; };
std::array<a_vector<reinforcement256>,8> reinforcements256;
void campaign_queue_removed256(unit_t* u,size_t slot,bool completed) override {
    const int owner=u->owner;
    if(owner>=8 || !ut_building(u))return;
    const auto id=get_unit_id(u);
    for(auto& guard:resource_guards97[owner])if(guard.producer==id) {
        if(guard.slot256>int(slot)){--guard.slot256;continue;}
        if(guard.slot256!=int(slot))continue;
        guard.producer={};guard.slot256=0;
        auto* child=u->current_build_unit;
        if(completed && child && child->owner==owner && ai_type(child,guard.type)) {
            guard.unit=get_unit_id(child);
            child->military_home_region223=-1;
        } else guard.unit={};
    }
    auto& pending=reinforcements256[owner];
    pending.erase(std::remove_if(pending.begin(),pending.end(),[&](reinforcement256& r){
        if(!(r.producer==id))return false;
        if(r.slot>int(slot)){--r.slot;return false;}
        if(r.slot!=int(slot))return false;
        auto* child=u->current_build_unit;
        if(completed && child && child->owner==owner && ai_type(child,r.type) &&
           !unit_dying(child) && u_completed(child) && !u_loaded(child)) {
            child->military_home_region223=r.region;
            if(int(get_region_at(child->position)->index)!=r.region && child->order_queue.empty())
                ai_order_assault158(child,get_order_type(Orders::AtkMoveEP),ai_region_center112(r.region));
        }
        return true;
    }),pending.end());
}

#include "campaign_defence258.h"

// PC 43ebb0 runs once at the end of this owner's town visit. A garrison
// request is a move to the bunker's region. It can reassign a soldier
// between successive regions in a single visit. EnterTransport is separate.
void campaign_bunkers256(int owner) {
    if(!has_computer_town222(owner))return;
    const bool regional=campaign_normal258();
    const auto& use=defence_lists96[owner][4];
    const bool marines=std::find(use.begin(),use.end(),1)!=use.end();
    const auto& completed=st.completed_unit_counts[owner];
    const bool firebats=std::find(use.begin(),use.end(),33)!=use.end() &&
        completed[UnitTypes::Terran_Firebat]<completed[UnitTypes::Terran_Bunker];
    if(!marines&&!firebats)return;
    for(auto* bunker:ptr(st.player_units[owner])) {
        if(!unit_is(bunker,UnitTypes::Terran_Bunker)||!u_completed(bunker)||
            unit_dying(bunker)||!unit_space_left(bunker)||!bunker->sprite)continue;
        bool fire=firebats;
        for(auto* u:loaded_units(bunker))if(unit_is(u,UnitTypes::Terran_Firebat))fire=false;
        if(!fire&&!marines)break;
        const auto type=fire?UnitTypes::Terran_Firebat:UnitTypes::Terran_Marine;
        const int region=int(get_region_at(bunker->position)->index);
        const xy center=ai_region_center112(region);
        const bool partial=unit_space_left(bunker)<bunker->unit_type->space_provided;
        const int priority=partial?20:100;
        bool have_spare=false;
        unit_t* best=nullptr;
        int distance=std::numeric_limits<int>::max();
        for(auto* u:ptr(st.player_units[owner])) {
            if(!unit_is(u,type)||unit_dying(u)||!u_completed(u)||!u->sprite)continue;
            // PC 43b6d0 exempts Firebats from the Marine entry-order check.
            // At priority 20 a military unit already inside stays put.
            bool transfer=regional && u_in_bunker(u) && (u->military_home_region223<0 || !partial);
            if((!transfer && (u_loaded(u)||us_hidden(u)))||u_hallucination(u)||
                unit_is_disabled(u)||u_iscript_nobrk(u)||!u->order_queue.empty()||
                (u->order_type->id==Orders::EnterTransport && (!regional||!fire))||
                u->military_home_region223==region||
                ai_attacking_any115(owner,u)||ai_assault_member158(owner,u)||ai_lifting(owner,u))continue;
            if(regional && campaign_spare258(owner,u)) {
                const int d=xy_length(u->position-center);
                if(!have_spare||d<distance){distance=d;best=u;have_spare=true;}
                continue;
            }
            if(have_spare)continue;
            if(regional && u->military_home_region223>=0 &&
               campaign_priority258(owner,u->military_home_region223)>=priority)continue;
            if(u->military_home_region223>=0 && ai_clock>=160) {
                // Do not take a garrison from an attack or higher-priority
                // defended area. Empty bunkers outrank routine duties.
                int state=ai_drop_region_state223(owner,u->military_home_region223);
                if(state>=6)continue;
                if(partial && state!=0 && !ai_idle(u))continue;
            }
            if(u->military_home_region223<0 && !campaign_post254(owner,u))continue;
            const int d=xy_length(u->position-center);
            if(d<distance){distance=d;best=u;}
        }
        if(!best) {
            const bool empty=unit_space_left(bunker)==bunker->unit_type->space_provided;
            if(!game_st.unit_type_allowed[owner][type]||ai_limit_reached112(owner,int(type)))continue;
            for(auto* u:ptr(st.player_units[owner]))if(!unit_dying(u)&&unit_can_build(u,get_unit_type(type))) {
                campaign_push256(jobs256[owner],{int(type),empty?100:20,ai_unit_town(owner,u),-1,1,1,region});
                break;
            }
            if(empty)break;
            continue;
        }
        if(regional && u_in_bunker(best) && !unit_unload(best))continue;
        campaign_release254(owner,best,region);
        ai_order_assault158(best,get_order_type(Orders::AtkMoveEP),center);
    }
}


bool campaign_guard_job256(int owner,int index,int type) {
    auto* ut=get_unit_type(UnitTypes(type));
    if(type==63 || type==68 || unit_race(ut)==race_t::zerg)return false;
    if(!has_computer_town222(owner))return true;
    auto& guard=resource_guards97[owner][index];
    int base=-1,distance=std::numeric_limits<int>::max();
    for(size_t n=0;n<=extra_towns[owner].size();++n) {
        const auto& a=ai_town(owner,int(n));
        if(!a.active)continue;
        const int d=xy_length(a.center-guard.home);
        if(d<distance){distance=d;base=int(n);}
    }
    if(base<0)return true;
    // Look up this record again by its checked index on the order tick.
    // A town need not have an idle producer at the instant we visit it.
    for(auto* u:ptr(st.player_units[owner])) {
        if(!ut_building(u)||unit_dying(u))continue;
        // A tank replacement can be requested while the shop itself
        // is being built. Normal prerequisites still apply at dispatch.
        if(!unit_can_build(u,ut) && !(type==5 && unit_is(u,UnitTypes::Terran_Factory)
            && game_st.unit_type_allowed[owner][ut->id]))continue;
        campaign_push256(jobs256[owner],{type,50,base,index,1,2});
        // PC 4630c0 starts this cooldown at admission. The accepted
        // request remains live until consumed or the next town visit.
        guard.wake=(ai_clock/16+(guard.deaths?301:6+int(ut->build_time)/15))*16;
        break;
    }
    return true;
}

bool campaign_scheduled256(const town& a,int type) const {
    auto* ut=get_unit_type(UnitTypes(type));
    if(a.pending||!a.active||a.workers.empty())return false;
    if(!ut_building(ut) || unit_race(ut)!=race_t::terran) {
        if(type!=11 && type!=69 && type!=84)return false;
    }
    for(const auto& r:a.builds)if(r.type==type)return true;
    return false;
}

bool campaign_researcher256(unit_t* u,int owner,const job256& job,bool planning=false) const {
    return u->owner==owner && !unit_dying(u) && ut_building(u) &&
        (job.kind==5 ? upgrade_slot256(u,get_upgrade_type(UpgradeTypes(job.type)),planning) :
                       research_slot256(u,get_tech_type(TechTypes(job.type)),planning));
}
bool campaign_research_needed256(int owner,const job256& job) const {
    if(job.kind==5) {
        const auto type=UpgradeTypes(job.type);
        return player_upgrade_level(owner,type)<job.amount && !player_is_upgrading(owner,type) &&
               player_upgrade_level(owner,type)<game_st.max_upgrade_levels[owner][type];
    }
    const auto type=TechTypes(job.type);
    return game_st.tech_available[owner][type] && !player_has_researched(owner,type) &&
           !player_is_researching(owner,type);
}
void campaign_research256(int owner,int index,int& rank) {
    const auto& a=ai_town(owner);
    for(uint16_t entry:a.research_order223) {
        const int kind=entry>>8,slot=entry&255;
        const auto& goals=kind==1?a.upgrades:a.techs;
        if(size_t(slot)>=goals.size())continue;
        const auto& r=goals[slot];
        const int present=kind==1?player_upgrade_level(owner,UpgradeTypes(r.type))+
            int(player_is_upgrading(owner,UpgradeTypes(r.type))) :
            int(player_has_researched(owner,TechTypes(r.type))||player_is_researching(owner,TechTypes(r.type)));
        if(present>=r.amount)continue;
        job256 job{r.type,std::max(0,r.priority-rank),index,-1,r.amount,kind+4};
        for(int n=present;n<r.amount && rank<=r.priority;++n)++rank;
        if(!campaign_research_needed256(owner,job))continue;
        for(auto* u:ptr(st.player_units[owner]))if(campaign_researcher256(u,owner,job,true)){
            campaign_push256(jobs256[owner],job);
            break;
        }
    }
}

// Growth orders persist in the script. Recreate the short-lived list
// from that town's unmet, allowed goals on each owner visit.
void campaign_plan256(int owner) {
    auto& pending=reinforcements256[owner];
    pending.erase(std::remove_if(pending.begin(),pending.end(),[&](const reinforcement256& r){
        auto* parent=get_unit(r.producer);
        return !parent || parent->owner!=owner || unit_dying(parent) ||
               size_t(r.slot)>=parent->build_queue.size() ||
               int(parent->build_queue[r.slot]->id)!=r.type;
    }),pending.end());
    if(campaign_normal258())campaign_replan258(owner);
    auto& jobs=jobs256[owner];
    // PC 43fb0b runs after regional defense and ahead of town goals.
    // An Observer in production counts toward the two-unit limit.
    if(ai_clock>=160 && has_computer_town222(owner) && !transports_off95[owner] &&
       st.players[owner].race==race_t::protoss && !ai_limit_reached112(owner,84)) {
        const auto* observer=get_unit_type(UnitTypes::Protoss_Observer);
        for(auto* u:ptr(st.player_units[owner])) {
            if(unit_dying(u)||ai_town_detached224(u)||!unit_can_build(u,observer))continue;
            const int base=ai_unit_town(owner,u);
            for(int n=ai_build_count(owner,84);n<2;++n)
                campaign_push256(jobs,{84,80,base,-1,2,8});
            break;
        }
    }
    int rank=0;
    for(int i=int(extra_towns[owner].size());i>=0;--i) {
        town_scope scope(*this,owner,i);
        auto& a=ai_town(owner);
        if(!a.active||a.pending)continue;
        bool gas=false,requested=false;
        auto add=[&](int type,int priority,int amount) {
            auto* ut=get_unit_type(UnitTypes(type));
            if(!game_st.unit_type_allowed[owner][ut->id]||ai_limit_reached112(owner,type))return;
            for(auto* u:ptr(st.player_units[owner])) {
                if(unit_dying(u)||(ut_building(ut)&&!ai_local(owner,u))||!unit_can_build(u,ut))continue;
                if(!ut_building(ut)) {
                    if(transports_off95[owner])return;
                    for(int n=ai_build_count(owner,type);n<amount;++n)
                        campaign_push256(jobs,{type,priority,i,-1,amount,8});
                } else {
                    campaign_push256(jobs,{type,priority,i,-1,amount,ut_addon(ut)?7:3});
                    if(ut->gas_cost)gas=true;
                }
                break;
            }
        };
        if(!a.attacked223)for(auto r:a.builds) {
            if(!campaign_scheduled256(a,r.type)||ai_build_count(owner,r.type)>=r.amount)continue;
            add(r.type,r.priority,r.amount);
            if(r.type==110)requested=true;
        }
        campaign_research256(owner,i,rank);
        // PC 433660 checks the physical refinery. A dispatched SCV
        // reserves the site but does not count as the completed placement.
        if(gas && !requested && a.workers.size()>1) {
            bool refinery=false;
            for(auto* u:ptr(st.player_units[owner]))if(unit_is(u,UnitTypes::Terran_Refinery)
                &&!unit_dying(u)&&ai_local(owner,u)){refinery=true;break;}
            if(!refinery)for(auto* u:ptr(st.player_units[11])) {
                if(!unit_is(u,UnitTypes::Resource_Vespene_Geyser)||xy_length(u->position-a.center)>800)continue;
                add(110,90,1);break;
            }
        }
    }
}

bool campaign_job256(unit_t* u,int town_index) {
    const int owner=u->owner;
    auto& q=jobs256[owner];
    while(!q.empty()) {
        const auto job=q.front();
        if(job.base<0 || job.base>int(extra_towns[owner].size())) {campaign_pop256(q);continue;}
        town_scope scope(*this,owner,job.base);
        auto& a=ai_town(owner);
        if(!a.active || a.pending) {campaign_pop256(q);continue;}
        if(job.kind==5||job.kind==6) {
            if(!campaign_research_needed256(owner,job)){campaign_pop256(q);continue;}
            if(!campaign_researcher256(u,owner,job))return false;
            action_functions af(st,ai_actions);
            af.action_select(owner,u);
            bool ok=job.kind==5 ? af.action_upgrade(owner,get_upgrade_type(UpgradeTypes(job.type))) :
                af.action_research(owner,get_tech_type(TechTypes(job.type)));
            if(ok)campaign_pop256(q);
            return ok;
        }
        auto& posts=resource_guards97[owner];
        auto* guard=job.kind==2 && job.guard>=0 && size_t(job.guard)<posts.size()?&posts[job.guard]:nullptr;
        if((job.kind==2 && (!guard || guard->type!=job.type ||
            guard->unit.raw_value || guard->producer.raw_value)) || ai_limit_reached112(owner,job.type)) {
            campaign_pop256(q);continue;
        }
        if(job.kind==8 && transports_off95[owner]) {campaign_pop256(q);continue;}
        if(job.kind>=3 && ai_build_count(owner,job.type)>=job.amount) {
            if(job.type==110)return false;
            campaign_pop256(q);continue;
        }
        if((job.kind>=3 && job.kind!=8 && job.base!=town_index) || !unit_can_build(u,get_unit_type(UnitTypes(job.type))))return false;
        // Military training is player-wide. The closest active base was
        // only a fallback when constructing the request.
        town_scope producer_scope(*this,owner,town_index);
        unit_t* producer=nullptr;
        const int slot=int(u->build_queue.size());
        if(!ai_produce(owner,job.type,&producer,nullptr,false,u))return false;
        if(guard && producer) {
            guard->producer=get_unit_id(producer);
            guard->slot256=slot;
        }
        if(job.kind==1 && producer)
            reinforcements256[owner].push_back({get_unit_id(producer),slot,job.type,job.region});
        campaign_pop256(q);
        return true;
    }
    return false;
}
bool campaign_construct256(unit_t* u,int index) {
    return !jobs256[u->owner].empty() && campaign_ready256(u->owner) && campaign_job256(u,index);
}
int campaign_building256(unit_t* u) override {
    const int owner=u->owner;
    if(!has_computer_town222(owner)||!campaign_ready256(owner)||ai_town_detached224(u))return 15;
    if(!u_completed(u)||unit_is_disabled(u)||jobs256[owner].empty())return 45;
    if(campaign_job256(u,ai_unit_town(owner,u)))return 45;
    // Blocked military, guard and construction requests use the
    // short retry. Add-ons and research keep the longer order timer.
    const auto& q=jobs256[owner];
    return !q.empty() && q.front().kind<=3 ? 3 : 45;
}
