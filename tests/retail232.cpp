// PC pickup requests, routing and shared movement order transitions.
// Stock MPQs are provided by the caller. Exercise production orders and callbacks.
#define main legacy_ums_fixture_main
#include "native_ums_triggers89.cpp"
#undef main

using O = Orders;
using T = TechTypes;
static auto& engine() { return *g_campaign; }
static unit_t* spawn(U type, xy p, int owner = 1) {
    auto& c = engine();
    auto* u = c.create_completed_unit(c.get_unit_type(type), p, owner);
    check(u != nullptr, "Fixture creation");
    return u;
}
static void rank232(bool dump) {
    setup();auto& g=engine();auto& rules=const_cast<game_state&>(g.game_st);
    auto* a=make(U(11),1,{1190,844});
    auto* b=make(U(11),1,{739,1013});
    auto* foot=make(U(0),1,{757,714});
    bool two=false;
    for(auto* u:ptr(g.st.player_units[1]))if(u==a||u==b){two=u==b;break;}
    if(two)std::swap(a,b);
    auto savea=a->sprite->position,saveb=b->sprite->position,savepos=foot->sprite->position;
    auto exact=foot->exact_position;
    int different=0;
    std::array<xy,9> points={xy(128,128),xy(140,139),xy(173,114),xy(950,470),xy(687,1287),
                              xy(300,811),xy(794,879),xy(1730,1669),xy(1900,1800)};
    auto choose=[&](bool retail) {
        rules.retail_parity232=retail;
        bool any=false;
        auto* who=g.find_pickup_transport223(foot,any);
        check(any,"eligible aircraft exists");
        return who==a?1:who==b?2:0;
    };
    for(auto p:points)for(auto pa:points)for(auto pb:points)for(int frac:{0,63,128,255})
    for(int state=0;state<8;++state){
        foot->sprite->position=p;
        foot->exact_position={fp8::from_raw(p.x*256+frac),fp8::from_raw(p.y*256+frac)};
        a->sprite->position=pa;b->sprite->position=pb;
        a->order_target.unit=state==2?foot:nullptr;
        b->order_target.unit=state==3?foot:nullptr;
        a->order_type=g.get_order_type(state==1||state==7?O::Unload:O::PlayerGuard);
        b->order_type=g.get_order_type(state==6||state==7?O::PickupTransport:O::PlayerGuard);
        a->hp=fp8::integer(state==4?111:state==5?112:150);
        int was=choose(false),now=choose(true);different+=was!=now;
        check((state==7)==(now==0),"busy transport wait");
        if(dump)std::cout<<"P "<<p.x<<" "<<p.y<<" "<<frac<<" "<<pa.x<<" "<<pa.y<<" "<<pb.x<<" "<<pb.y<<" "<<state<<" "<<was<<" "<<now<<"\n";
    }
    check(different>0,"transport ordering fixture");
    a->sprite->position=savea;b->sprite->position=saveb;foot->sprite->position=savepos;foot->exact_position=exact;
    if(!dump)std::cout<<"different transport choices "<<different<<"\n";
}

static void islands232(const std::string& data,bool dump) {
    close_game();open_archive(3,data+"/BroodWar.mpq");openbw_init_campaign(640,480,305);
    auto& g=engine();int owner=7;
    auto& rules=const_cast<game_state&>(g.game_st);
    g.st.players[owner].controller=player_t::controller_computer_game;
    auto* passenger=spawn(U::Terran_Marine,{224,128},owner);g.move_unit(passenger,{224,128});
    xy origin=passenger->position, island{1040,64};
    check(!g.is_reachable(origin,island)&&g.get_region_at(island)->walkable(),"real Braxis crossing");
    auto* across=spawn(U::Terran_Marine,island,owner);g.move_unit(across,island);
    auto* ship=spawn(U::Terran_Dropship,{254,128},owner);
    auto* chassis=spawn(U::Terran_Goliath,{224,160},owner);
    auto* turret=g.unit_turret(chassis);
    auto run=[&](O order,bool target,bool queued,bool waiting,bool expected,unit_t* u){
        g.set_unit_order(ship,g.get_order_type(waiting?O::Unload:O::PlayerGuard));
        if(target)g.set_unit_order(u,g.get_order_type(order),across);
        else g.set_unit_order(u,g.get_order_type(order),island);
        if(queued)g.queue_order_back(u,g.get_order_type(O::Move),{origin,nullptr});
        u->move_target.pos=origin;u->move_target.unit=nullptr;u->move_target_timer=0;
        if(order==O::Move)g.order_Move(u);
        else if(order==O::AttackMove)g.order_AttackMove(u);
        else g.move_to_target_reset(u,across);
        check((u->order_type->id==O::Pickup4)==expected,"pickup activation");
        if(!expected)return;
        check(u->order_target.pos==island&&!u->order_target.unit,"pickup destination");
        auto it=u->order_queue.begin();
        check(it!=u->order_queue.end()&&it->order_type->id==order&&it->target.position==island
             &&it->target.unit==(target?across:nullptr),"resume interrupted order");
        ++it;
        check((it!=u->order_queue.end())==queued,"existing order count");
        if(queued)check(it->order_type->id==O::Move&&it->target.position==origin,"existing tail preserved");
        check(g.u_status_flag(u,unit_t::status_flag_ready_to_attack),"attack latch");
        if(u==chassis)check(turret&&turret->order_type->id==O::Nothing&&g.u_status_flag(turret,unit_t::status_flag_ready_to_attack),"stop subunit for crossing");
        if(waiting){g.order_pickup_wait(u);check(u->order_type->id==O::Pickup4&&!u->order_target.unit,"wait while busy");}
    };
    for(bool waiting:{false,true})for(bool queued:{false,true}) {
        run(O::Move,false,queued,waiting,true,passenger);
        run(O::AttackMove,false,queued,waiting,true,passenger);
        run(O::Move,true,queued,waiting,true,passenger);
        run(O::Follow,true,queued,waiting,true,passenger);
        run(O::AttackMove,false,queued,waiting,true,chassis);
    }
    g.st.players[owner].controller=player_t::controller_occupied;
    run(O::Move,false,false,false,false,passenger);
    g.st.players[owner].controller=player_t::controller_computer_game;
    rules.retail_parity232=false;
    run(O::Move,false,false,true,false,passenger);
    rules.retail_parity232=true;
    ship->hp=fp8::integer(20);
    run(O::Move,false,false,false,false,passenger);
    ship->hp=fp8::integer(150);
    rules.retail_parity232=true;
    auto* scv=spawn(U::Terran_SCV,{196,160},owner);
    g.set_unit_order(scv,g.get_order_type(O::Repair),ship);
    check(!g.pickup_needed232(scv,island),"repairing flying target");
    g.set_unit_order(scv,g.get_order_type(O::Repair),passenger);
    check(g.pickup_needed232(scv,island),"repairing ground target");
    check(!g.pickup_needed232(ship,island)&&!g.pickup_needed232(turret,island),"no aircraft or turret");
    const auto original=passenger->unit_type;
    for(int type:{0,5,7,37,65,81,83,103}){
        passenger->unit_type=g.get_unit_type(U(type));
        passenger->military_home_region223=1;
        passenger->order_type=g.get_order_type(O::Move);
        for(int state:{0,1,2,3,4,8}){
            g.ai_region112(owner,1).state=state;
            for(int x:{224,240,672,1040,1184,1360,1654})for(int y:{64,89,128,205,456,780,1165}) {
                xy dest{x,y};if(!g.is_in_map_bounds(dest))continue;
                auto* src=g.get_region_at(origin);auto* to=g.get_region_at(dest);
                bool needed=g.pickup_needed232(passenger,dest);
                bool travel=g.unit_can_move_from_to_region(owner,src,to);
                if(dump)std::cout<<"R "<<type<<" "<<state<<" "<<origin.x<<" "<<origin.y<<" "<<x<<" "<<y<<" "<<g.is_reachable(origin,dest)
                          <<" "<<to->walkable()<<" "<<travel<<" "<<needed<<"\n";
                if(!to->walkable()||dest==origin)check(!needed,"ineligible destination");
            }
        }
    }
    passenger->unit_type=original;
}
static void reavers232(){
    setup();auto& g=engine();int owner=1;
    auto* reaver=make(U(83),owner,{381,678});
    auto* shuttle=make(U(69),owner,{534,778});
    g.st.players[owner].controller=player_t::controller_computer_game;
    reaver->military_home_region223=1;g.ai_region112(owner,1).state=0;
    for(int distance:{959,960,961}){
        xy start{},finish{};
        for(int y=180;y<1740&&!start.x;y+=16)for(int x=100;x<914;x+=32){
            xy a{x,y},b{x+distance,y};
            auto* ra=g.get_region_at(a);auto* rb=g.get_region_at(b);
            if(!ra->walkable()||!rb->walkable()||!g.is_reachable(a,b)||!g.unit_can_move_from_to_region(owner,ra,rb))continue;
            if(!g.unit_type_can_fit_at(reaver->unit_type,a))continue;
            start=a;finish=b;break;
        }
        check(start.x!=0,"flat Reaver transfer");
        g.move_unit(reaver,start);
        for(int state:{0,1,2,3,8}){
            g.ai_region112(owner,1).state=state;
            g.set_unit_order(reaver,g.get_order_type(O::Move),finish);
            reaver->move_target.pos=start;g.order_Move(reaver);
            check((reaver->order_type->id==O::Pickup4)==(distance>=960&&state!=1&&state!=2),"Reaver threshold and region exceptions");
        }
    }
}
int main(int argc,char** argv)try{
    std::string p=argv[1];
    open_archive(0,p+"/StarDat.mpq");open_archive(1,p+"/BrooDat.mpq");open_archive(2,p+"/patch_rt.mpq");
    rank232(argc>2);islands232(p,argc>2);reavers232();
    if(argc==2)std::cout<<"PASS "<<checks<<" AI routing checks\n";
    return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<"\n";return 1;}
