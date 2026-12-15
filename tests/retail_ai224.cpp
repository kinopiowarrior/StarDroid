// Runs the campaign bytecode through the native interpreter with original game data.
#include "retail_ai_fixture.h"

static campaign_ai& reset224() {
    start222();
    auto& g=*g_campaign;
    g.towns={};g.extra_towns={};g.region_policy112s={};g.regions112={};g.spawned.clear();
    g.st.game->retail_parity224=true;
    g.st.players[2].controller=player_t::controller_computer_game;
    for(auto& v:g.st.alliances[2])v=1;
    return g;
}
static campaign_ai::thread script224(int owner,std::initializer_list<uint8_t> code,xy pos={},bool town=true, int radius=1) {
    auto& g=*g_campaign;
    auto& file=g.scripts[0];file={uint8_t(code.size()+5),0,0,0};
    file.insert(file.end(),code.begin(),code.end());file.push_back(36);
    campaign_ai::thread t;t.owner=owner;t.pc=4;t.pos=pos;t.script_area197=g.square_at(pos,radius);t.has_town197=town;
    g.ai_run(t);need89(g.ai_error.empty(),g.ai_error.c_str());
    return t;
}
static unit_t* at224(UnitTypes type,int owner,int fromx) {
    auto& g=*g_campaign;
    auto* data=g.get_unit_type(type);
    for(int y=128;y<int(g.game_st.map_height)-96;y+=64)
        for(int x=fromx;x<int(g.game_st.map_width)-96;x+=64){
            xy at{x,y};
            if(!g.unit_type_can_fit_at(data,at))continue;
            bool free=true;
            for(auto* other:g.find_units(g.square_at(at,80)))if(!g.unit_dying(other))free=false;
            if(free)if(auto* u=g.create_initial_unit(data,at,owner))return u;
        }
    throw std::runtime_error("Fixture unit did not fit");
}
static void scripts() {
    auto& g=reset224();const int p=2;
    auto& town=g.towns[p];auto& plan=g.region_policy112s[p];
    town.center={320,448};
    auto check=[&](std::initializer_list<uint8_t> bytes,bool advance) {
        g.st.current_minerals[p]=0;
        auto t=script224(p,bytes);
        need89(advance ? t.done && g.st.current_minerals[p]==2000 :
            !t.done && t.pc==4 && t.wake==g.ai_clock+31 && !g.st.current_minerals[p],"unexpected wait/advance");
    };
    check({14,82},false);
    plan.target_region=2;plan.attack_phase=1;plan.staging_region=1;
    g.ai_region112(p,2).state=8;check({14,82},false);
    g.readiness224[p]=g.accepted224;check({14,82},true);
    g.readiness224[p]=0;g.ai_region112(p,2).state=7;check({14,82},true);
    g.ai_region112(p,2).state=8;plan.started=400;town.wave[0]=2;
    script224(p,{11});need89(!plan.attack_phase && plan.target_region==-1 && !plan.started &&
        g.ai_region112(p,2).state==0 && !town.wave[0],"234 clear attack state");
    script224(p,{31,0},{1152,640});need89(town.center==xy(320,448),"235 strategic relocation");
    for(int diff:{0,1,2}){plan.difficulty=diff;script224(p,{56});need89(town.campaign && plan.difficulty==diff,"236 start campaign difficulty");}
    check({15,82},false);check({71,82},false);
    town.active=true;g.town_update_owner223=p-1;g.next_town_update223=g.ai_clock+1;g.ai_tick();
    check({15,82},true);check({71,82},true);
    // A new defence request changes readiness only on its owner's manager update.
    g.defence_regions97[p].emplace_back();
    g.defence_regions97[p].back().requests.push_back({0,0});
    check({15,82},true);
    g.ai_research_request223(town,2,{int(TechTypes::Stim_Packs),1,60});
    g.town_update_owner223=p-1;g.next_town_update223=g.ai_clock+1;g.ai_tick();
    check({71,82},false);check({15,82},false);
    g.st.current_minerals[p]=0;
    need89(script224(p,{91,82},{},false).done && g.st.current_minerals[p]==2000,"238 standalone implode");
    g.st.game->retail_parity224=false;
    plan.difficulty=2;script224(p,{56});need89(plan.difficulty==1,"legacy campaign difficulty");
    script224(p,{31,0},{1152,640});need89(town.center==xy(1152,640),"legacy strategic center");
    std::cout<<"PASS #233–238 interpreter and manager controls\n";
}
static void regions() {
    auto& g=reset224();const int p=2;
    auto* depot=place222(UnitTypes::Terran_Command_Center,p);
    auto* a=const_cast<regions_t::region*>(g.get_region_at(depot->position));need89(a->index>0,"invalid region fixture");
    auto* b=a->walkable_neighbors.front();
    a->walkable_neighbors={b};b->walkable_neighbors={a};
    a->tile_count=b->tile_count=10;
    need89(g.ai_region_size112(depot->position,32)==32,"239 revisiting connected regions");
    g.st.game->retail_parity224=false;
    need89(g.ai_region_size112(depot->position,32)==20,"legacy unique region count");
    g.st.game->retail_parity224=true;
    b->walkable_neighbors.clear();need89(g.ai_region_size112(depot->position,32)==20,"239 acyclic region count");
    b->walkable_neighbors={a};a->tile_count=b->tile_count=11;
    g.towns[p].campaign=true;
    auto& home=g.ai_region112(p,a->index);home.flags=64;home.state=5;
    g.ai_region112(p,b->index).state=0;
    script224(p,{16});need89(!(g.ai_region112(p,a->index).flags&65) &&
        (g.ai_region112(p,b->index).flags&65)==65,"244 capture adjacent neutral frontier");
    g.regions112[p].clear();script224(p,{17});
    need89((g.ai_region112(p,a->index).flags&3)==3 && (g.ai_region112(p,b->index).flags&3)==1,
        "245 empty adjacent region received a bunker request");
    std::cout<<"PASS #239, #244–245 isolated, connected, occupied and empty regions\n";
}
static void watches() {
    auto& g=reset224();
    auto& centers=g.st.game->resource_area_positions208;
    centers={{32,32},{64,64},{620,740}};
    g.st.alliances[2][3]=1;
    auto run=[&](int p){g.st.current_minerals[p]=0;auto t=script224(p,{111,3,10,0,36,36,82});
        need89(t.done && !g.st.current_minerals[p],"240 Allies Watch changed parent PC");};
    run(2);need89(g.spawned.size()==1 && g.spawned[0].pc==10 && g.spawned[0].pos==centers[2] &&
        g.watched_areas224[3],"240 custom area did not reserve and create a child");
    run(3);need89(g.spawned.size()==1,"240 another player reserved the same area");
    auto child=g.spawned[0];g.ai_clock=child.wake;g.ai_run(child);
    need89(child.done && g.st.current_minerals[2]==2000,"240 child did not execute its block");
    g.watched_areas224[3]=false;
    centers[2]=at224(UnitTypes::Protoss_Nexus,6,1200)->position;
    run(2);need89(g.spawned.size()==1 && !g.watched_areas224[3],"240 occupied resource area was dispatched");
    std::cout<<"PASS #240 separate child and global area reservation\n";
}
static void dispatch() {
    auto& g=reset224();const int p=2;
    g.st.alliances[p][4]=g.st.alliances[p][5]=0;
    auto* m=at224(UnitTypes::Terran_Marine,p,128);
    auto* near=at224(UnitTypes::Terran_Marine,4,224);
    auto* far=at224(UnitTypes::Terran_Marine,5,1500);
    g.set_unit_order(m,m->unit_type->attack_unit,far);
    for(uint32_t seed:{1,2,12345}) {
        g.st.lcg_rand_state=seed;
        const auto draws=g.st.random_counts[54];
        need89(g.ai_suicide_target224(m,true)->owner==5 && g.st.random_counts[54]==draws+1,
            "241 did not preserve current enemy list or synchronized RNG source");
    }
    g.set_unit_order(m,g.get_order_type(Orders::Guard));
    bool seen[2]{};
    for(uint32_t seed=1;seed<1000 && !(seen[0]&&seen[1]);++seed) {
        g.st.lcg_rand_state=seed;
        auto* target=g.ai_suicide_target224(m,true);need89(target && (target->owner==4||target->owner==5),"241 bad random player");
        seen[target->owner-4]=true;
    }
    need89(seen[0]&&seen[1],"241 random selection ignored one enemy");
    g.st.alliances[p][4]=1;
    std::vector<unit_t*> supports;
    for(auto type:{UnitTypes::Terran_Medic,UnitTypes::Protoss_Observer,UnitTypes::Zerg_Overlord})
        supports.push_back(at224(type,p,128));
    std::vector<unit_t*> workers;
    g.towns[p].active=true;g.towns[p].center=m->position;
    for(auto type:{UnitTypes::Terran_SCV,UnitTypes::Protoss_Probe,UnitTypes::Zerg_Drone}){
        auto* worker=at224(type,p,128);workers.push_back(worker);g.ai_attach_town_unit223(p,g.towns[p],worker);
    }
    auto* tank=at224(UnitTypes::Terran_Siege_Tank_Siege_Mode,p,128);
    script224(p,{31,1});
    for(auto* u:supports)need89(u->order_type->id==Orders::Move && u->order_target.pos==far->position,"242 unarmed unit did not move");
    for(auto* u:workers)need89(u->order_target.unit==far && g.ai_town_detached224(u),"246 worker did not leave economy");
    g.ai_assign_workers158(p);need89(g.towns[p].workers.empty(),"246 assignment manager recalled a dispatched worker");
    need89(tank->order_type->id==Orders::Unsieging && !tank->order_queue.empty() &&
        tank->order_queue.front().target.unit==far && tank->order_queue.front().order_type==g.get_unit_type(UnitTypes::Terran_Siege_Tank_Tank_Mode)->attack_unit,
        "247 deployed tank did not queue mobile attack after unsiege");
    auto* ship=at224(UnitTypes::Terran_Dropship,p,128);
    campaign_ai::airlift lift;lift.transport=g.get_unit_id(ship);lift.passengers.push_back(g.get_unit_id(workers.front()));
    g.towns[p].lifts.push_back(lift);script224(p,{43,44});
    need89(g.towns[p].lifts.size()==1 && g.towns[p].lifts[0].passengers.front()==lift.passengers.front() && !g.transports_off95[p],
        "248 temporary policy change erased pickup");
    std::cout<<"PASS #241–242, #246–248 hostile choice, three support and worker races, tank and pickup\n";
}
static void town_and_silo() {
    for(auto type:{UnitTypes::Terran_Command_Center,UnitTypes::Protoss_Nexus,UnitTypes::Zerg_Hatchery}){
        auto& g=reset224();
        auto* depot=at224(type,2,128);
        auto& home=g.towns[2];home.center=depot->position+xy{192,64};home.active=true;
        g.ai_attach_town_unit223(2,home,depot);
        xy center=depot->position+xy{16,0};
        script224(2,{4},center,true,48);
        need89(g.extra_towns[2].size()==1 && g.extra_towns[2][0].center==center &&
            g.extra_towns[2][0].structures223.empty(),"243 claimed depot anchored second town");
    }
    auto& g=reset224();const int p=2;
    auto* silo=at224(UnitTypes::Terran_Nuclear_Silo,p,128);
    auto* first=g.create_unit(g.get_unit_type(UnitTypes::Terran_Nuclear_Missile),silo->position,p);
    need89(first && !g.u_completed(first),"249 ordinary missile fixture");
    silo->current_build_unit=first;silo->order_state=0;g.order_NukeTrain(silo);
    need89(first==silo->building.silo.nuke && !silo->building.silo.ready,"249 ordinary missile was not linked");
    script224(p,{107});auto* ready=silo->building.silo.nuke;
    need89(ready && ready!=first && ready->connected_unit==silo && silo->building.silo.ready && g.u_completed(ready)
        && silo->current_build_unit==first && !g.u_completed(first),"249 script failed to install ready missile");
    script224(p,{107});need89(silo->building.silo.nuke==ready,"249 ready missile replaced twice");
    silo->build_queue.push_back(first->unit_type);
    g.cancel_build_queue(silo);g.order_Die(first);
    need89(silo->building.silo.ready && silo->building.silo.nuke==ready,"249 cancelling old missile erased scripted strike");
    auto& town=g.towns[p];town.active=true;
    auto* worker=at224(UnitTypes::Terran_SCV,p,128);
    auto* barracks=at224(UnitTypes::Terran_Barracks,p,128);g.add_completed_unit(barracks,-1,false);
    g.u_unset_status_flag(barracks,unit_t::status_flag_completed);
    g.ai_attach_town_unit223(p,town,worker);
    auto* ship=at224(UnitTypes::Terran_Dropship,p,600);
    auto* passenger=at224(UnitTypes::Terran_Marine,p,800);
    g.unit_load_target(ship,passenger);
    const auto pid=g.get_unit_id(passenger);
    need89(g.u_loaded(passenger) && g.us_hidden(passenger),"250 passenger fixture");
    script224(p,{37});need89(worker->order_type->id==Orders::RescuePassive && barracks->order_type->id==Orders::RescuePassive &&
        town.workers.empty() && !g.u_completed(barracks),"250 unfinished building / worker rescue");
    need89(passenger->order_type->id==Orders::RescuePassive,"250 loaded passenger missed rescue command");
    for(int i=0;i<24;++i)native_step();
    need89(g.get_unit(pid)==passenger && g.u_loaded(passenger) && passenger->owner==p,"250 hidden rescue lost passenger");
    auto* visitor=at224(UnitTypes::Terran_Marine,0,128);
    g.move_unit(visitor,passenger->position);
    for(int i=0;i<24 && passenger->owner==p;++i)native_step();
    need89(passenger->owner==0,"250 hidden passenger did not respond to a rescue visitor");
    std::cout<<"PASS #243, #249–250 three depot races, unready silo, rescue during construction and transport\n";
}
static void persistence() {
    auto& g=reset224();const int p=2;
    auto* worker=place222(UnitTypes::Terran_SCV,p);
    auto id=g.get_unit_id(worker);
    const int region=int(g.get_region_at(worker->position)->index);
    // Snapshot of the preceding simulation rules. No new state exists there.
    g.st.game->retail_parity224=false;
    auto old=save_game();
    g.st.game->retail_parity224=true;
    g.ai_detach_unit224(p,worker,true);
    g.readiness224[p]=g.secure224|g.upgrades224;
    g.watched_areas224[3]=true;
    auto& r=g.ai_region112(p,region);r.state=4;r.flags=1|g.valued_area222|g.captured224;
    auto current=save_game();
    restore_game(old);
    need89(!g_campaign->game_st.retail_parity224 && !g_campaign->readiness224[p] &&
        !g_campaign->watched_areas224[3] && g_campaign->detached_town_units224[p].empty(),"legacy snapshot retained 224 state");
    restore_game(current);
    auto& loaded=*g_campaign;
    need89(loaded.game_st.retail_parity224 && loaded.readiness224[p]==3 && loaded.watched_areas224[3] &&
        loaded.get_unit(id) && loaded.ai_town_detached224(loaded.get_unit(id)) &&
        (loaded.ai_region112(p,region).flags&loaded.captured224),"saved AI state did not survive ruleset change");
    std::cout<<"PASS 224 campaign readiness, watched area, detached worker and capture frontier save/restore\n";
}
static void desperate(const char* archive) {
    for(bool current:{false,true}) {
        close_game();open_archive(3,archive);openbw_init_campaign(640,480,3);
        g_ui->st.game->retail_parity224=current;
        while(g_ui->st.current_frame<500)native_step();
        auto& g=*g_campaign;
        int owner=-1;for(int p=0;p<8;++p)if(g.towns[p].active && g.towns[p].center==xy(1360,704))owner=p;
        need89(owner>=0,"235 original Desperate Alliance town missing");
        g.countdown_ms=119000;
        while(g_ui->st.current_frame<700)native_step();
        need89(g.towns[owner].center==(current?xy(1360,704):xy(0,0)),"235 Desperate Alliance endgame comparison");
    }
    std::cout<<"PASS #235 original Desperate Alliance endgame trigger, both rulesets, frames 500–700\n";
}
int main(int argc,char** argv) {
    try {
        need89(argc==2||argc==3,"usage: retail_ai224 CORE_MPQ_DIR [StarCraft.mpq]");
        core89(argv[1]);scripts();regions();watches();dispatch();town_and_silo();persistence();if(argc==3)desperate(argv[2]);close_game();
    }catch(const std::exception& e){std::cerr<<e.what()<<"\n";return 1;}
}
