// Exercise the computer player's real skirmish orders and engine transitions.
#define main retained_ums89
#include "native_ums_integration89.cpp"
#undef main


using U = UnitTypes;
using T = TechTypes;
using O = Orders;
static std::string flat_map217;
static void reset217(int level=2) {
    close_game();
    open_archive(3,flat_map217);
    int races[8] = {2,1}, controllers[8] = {1,2};
    configured_init(640,480,0,races,controllers,2,true,false,false);
    auto& ai=*g_campaign;
    ai.melee_ai=true;
    ai.melee_ai_level=level;
    ai.threads.clear();
    ai.spawned.clear();
    ai.towns={};
    ai.st.alliances[1][6]=0;
    ai.st.alliances[6][1]=0;
    ai.st.tech_researched[1][T::Tank_Siege_Mode]=true;
    ai.st.tech_researched[1][T::Spider_Mines]=true;
    // The generated duel map has normal technology and empty, walkable ground.
    ai.st.players[6].controller=player_t::controller_occupied;
}
static unit_t* place217(U id,int owner,xy at) {
    auto& ai=*g_campaign;
    auto* u=ai.create_initial_unit(ai.get_unit_type(id),at,owner);
    if(!u || ai.xy_length(u->position-at)>=16)
        std::cerr<<"Fixture placement "<<int(id)<<" at "<<at.x<<","<<at.y<<" -> "<<(u?u->position.x:-1)<<","<<(u?u->position.y:-1)<<"\n";
    need89(u && ai.xy_length(u->position-at)<16,"Invalid open test position");
    ai.issue_order(u,false,ai.get_order_type(O::PlayerGuard),{});
    u->sprite->visibility_flags=255;
    return u;
}
static void steps217(unsigned n) {
    for(unsigned i=0;i<n;++i)g_campaign->state_functions::next_frame();
}
static int count217(int owner,U type) {return g_campaign->st.unit_counts[owner][type];}

static void mine217() {
    reset217();
    auto& ai=*g_campaign;
    auto* v=place217(U::Terran_Vulture,1,{640,640});
    auto* wing=place217(U::Terran_Vulture,1,{640,686});
    auto* foe=place217(U::Protoss_Zealot,6,{834,646});
    const auto original_charges=v->vulture.spider_mine_count+wing->vulture.spider_mine_count;
    for(auto level:{0,1,2}){
        ai.melee_ai_level=level;
        ai.st.tech_researched[1][T::Spider_Mines]=false;
        ai.ai_combat_abilities(1);
        need89(v->order_type->id!=O::PlaceMine&&wing->order_type->id!=O::PlaceMine,"Unresearched mine order");
    }
    ai.st.tech_researched[1][T::Spider_Mines]=true;
    ai.melee_ai_level=3;ai.ai_combat_abilities(1);
    need89(v->order_type->id!=O::PlaceMine&&wing->order_type->id!=O::PlaceMine,"Original AI changed");
    ai.melee_ai_level=2;ai.st.combat_ai217=false;ai.ai_combat_abilities(1);
    need89(v->order_type->id!=O::PlaceMine&&wing->order_type->id!=O::PlaceMine,"Legacy replay planted mines");
    ai.st.combat_ai217=true;
    foe->sprite->visibility_flags=0;
    ai.ai_combat_abilities(1);
    need89(v->order_type->id!=O::PlaceMine&&wing->order_type->id!=O::PlaceMine,"Vulture used fogged enemy");
    foe->sprite->visibility_flags=255;
    const xy wave(1100,650);
    for(auto* rider:{v,wing})ai.issue_order(rider,false,ai.get_order_type(O::AttackMove),{wave,nullptr});
    ai.ai_combat_abilities(1);
    need89((v->order_type->id==O::PlaceMine)+(wing->order_type->id==O::PlaceMine)==1,"Vultures failed to reserve exactly one mine site");
    auto* layer=v->order_type->id==O::PlaceMine?v:wing;
    need89(!layer->order_queue.empty()&&layer->order_queue.back().order_type->id==O::AttackMove
        &&layer->order_queue.back().target.position==wave,"Mine layer lost its wave destination");
    for(int i=0;i<100&&!count217(1,U::Terran_Vulture_Spider_Mine);++i)steps217(1);
    need89(count217(1,U::Terran_Vulture_Spider_Mine)==1,"No real mine was placed");
    need89(v->vulture.spider_mine_count+wing->vulture.spider_mine_count==original_charges-1,"Mine did not consume one real charge");
    std::cout<<"PASS visible enemies, research, legacy and Original exclusions, group spacing, real Spider Mine, preserved wave\n";
}
static void mine_filters217() {
    reset217(0);
    auto& ai=*g_campaign;
    auto* v=place217(U::Terran_Vulture,1,{800,1000});
    place217(U::Terran_Battlecruiser,6,{855,1020});
    place217(U::Terran_Vulture,6,{920,1000});
    place217(U::Terran_Supply_Depot,6,{860,1140});
    ai.ai_combat_abilities(1);
    need89(v->order_type->id!=O::PlaceMine,"Vulture planted for an air, hovering or stationary target");
    place217(U::Terran_Marine,6,{1000,1070});
    v->vulture.spider_mine_count=0;ai.ai_combat_abilities(1);
    need89(v->order_type->id!=O::PlaceMine,"Vulture without charges tried to plant");
    v->vulture.spider_mine_count=2;
    ai.melee_ai=false;ai.ai_combat_abilities(1);
    need89(v->order_type->id!=O::PlaceMine,"Mine micro overrode a scripted campaign");
    ai.melee_ai=true;
    ai.ai_combat_abilities(1);
    need89(v->order_type->id==O::PlaceMine,"Eligible Easy Vulture failed to plant");
}

static void research217() {
    reset217(2);
    auto& ai=*g_campaign;
    ai.towns[1].active=true;
    ai.towns[1].center={1000,1500};
    ai.st.tech_researched[1][T::Spider_Mines]=false;
    ai.st.tech_researched[1][T::Tank_Siege_Mode]=false;
    auto* factory=place217(U::Terran_Factory,1,{1024,1488});
    const auto* child=ai.get_unit_type(U::Terran_Machine_Shop);
    auto* shop=place217(U::Terran_Machine_Shop,1,factory->position-factory->unit_type->placement_size/2+child->addon_position+child->placement_size/2);
    factory->building.addon=shop;
    shop->connected_unit=factory;
    place217(U::Terran_Vulture,1,{1200,1400});
    place217(U::Terran_Siege_Tank_Tank_Mode,1,{1450,1060});
    ai.st.current_minerals[1]=1500;ai.st.current_gas[1]=1500;
    ai.ai_manage(1);
    auto requested=[&](T tech){
        for(const auto& r:ai.towns[1].techs)if(r.type==int(tech)&&r.amount>=1)return true;
        return false;
    };
    need89(requested(T::Spider_Mines)&&requested(T::Tank_Siege_Mode),"Machine Shop research goals omitted");
    need89(ai.st.tech_researching[1][T::Tank_Siege_Mode]||ai.st.tech_researching[1][T::Spider_Mines],
        "Funded Machine Shop did not start research");
    for(int f=0;f<3600&&!ai.player_has_researched(1,T::Spider_Mines);++f){
        steps217(1);
        if(f%24==0)ai.ai_manage(1);
    }
    need89(ai.player_has_researched(1,T::Spider_Mines),"Vulture research failed to finish");
    std::cout<<"PASS Machine Shop goals, real research and charge/target filters\n";
}

static void mobile217() {
    reset217();
    auto& ai=*g_campaign;
    auto* tank=place217(U::Terran_Siege_Tank_Tank_Mode,1,{980,1100});
    auto* enemy=place217(U::Protoss_Zealot,6,{1075,1100});
    const xy start=tank->position;
    const auto shields=enemy->shield_points;
    ai.issue_order(enemy,false,ai.get_order_type(O::HoldPosition),{});
    ai.issue_order(tank,false,ai.get_order_type(O::AttackUnit),enemy);
    bool fired=false, moved=false, moved_before_shot=false;
    for(int f=0;f<360;++f){
        if(f%12==0)ai.ai_tanks(1);
        if(tank->order_type->id==O::Move && !fired) moved_before_shot=true;
        steps217(1);
        fired |= tank->subunit->ground_weapon_cooldown!=0 || enemy->shield_points<shields;
        moved |= ai.xy_length(tank->position-start)>=64;
        if(fired&&moved)break;
    }
    if(!fired||!moved)std::cerr<<"mobile: fired="<<fired<<" moved="<<moved<<" order="<<int(tank->order_type->id)<<" distance="<<ai.units_distance(tank,enemy)<<" health="<<tank->hp.integer_part()<<"\n";
    need89(fired&&moved&&!moved_before_shot,"Mobile Tank failed to fire and retreat during cooldown");
    std::cout<<"PASS live mobile cannon shot followed by fallback\n";
}

static void tanks217() {
    reset217();
    auto& ai=*g_campaign;
    auto* tank=place217(U::Terran_Siege_Tank_Siege_Mode,1,{850,800});
    auto* enemy=place217(U::Protoss_Zealot,6,{915,800});
    const int starting=ai.units_distance(tank,enemy);
    ai.ai_tanks(1);
    need89(tank->order_type->id==O::Unsieging && !tank->order_queue.empty()
        && tank->order_queue.front().order_type->id==O::Move,"Deployed Tank stayed in its dead zone");
    const xy recovery=tank->order_queue.front().target.position, origin=tank->position;
    ai.issue_order(enemy,false,ai.get_order_type(O::HoldPosition),{});
    for(int i=0;i<240&&ai.xy_length(tank->position-origin)<64;++i)steps217(1);
    need89(ai.unit_is_unsieged_tank(tank)&&ai.xy_length(tank->position-origin)>=64
        &&ai.units_distance(tank,enemy)>starting,"Tank failed to unsiege and open distance");
    for(int i=0;i<200&&tank->order_type->id==O::Move;++i)steps217(1);
    ai.issue_order(tank,false,ai.get_order_type(O::PlayerGuard),{});
    ai.move_unit(enemy,tank->position+xy(264,0));enemy->sprite->visibility_flags=255;
    ai.ai_tanks(1);
    need89(tank->order_type->id==O::Sieging,"Tank failed to redeploy at artillery range");
    for(int i=0;i<220&&!ai.unit_is_sieged_tank(tank);++i)steps217(1);
    need89(ai.unit_is_sieged_tank(tank),"Tank did not finish redeploying");
    std::cout<<"PASS siege dead zone, reachable retreat and redeployment, destination "<<recovery.x<<","<<recovery.y<<"\n";
}
int main(int argc,char** argv) {
    try{
        need89(argc==3,"Pass original core directory and generated AI duel map");core89(argv[1]);flat_map217=argv[2];
        mine217();mine_filters217();tanks217();mobile217();research217();close_game();
        std::cout<<"PASS "<<checks89<<" Terran skirmish AI checks\n";
    }catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<"\n";return 1;}
}
