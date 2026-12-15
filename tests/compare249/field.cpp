// Real terrain and independent cohorts for continuous unit and bullet comparison.
#define main unused89
#include "native_ums_triggers89.cpp"
#undef main
#include <cstdio>
#include <fstream>
#include <unistd.h>
#include <sys/wait.h>
#include <sstream>
#include "dump249.h"
#ifdef SD_AUDIT250
#include "../compare250/path250.h"
#endif

#ifdef SD_AUDIT251
#include "../compare251/effects.h"
#endif
#include "terrain.h"
static void prepare(const std::string& source,const char* geom) {
    if(source=="weave")setup();
    else {
        std::ifstream in(source,std::ios::binary);std::vector<uint8_t> bytes{std::istreambuf_iterator<char>(in),{}};
        check(in.is_open(),"Replay missing");
        auto p=native_replay::parse(bytes.data(),bytes.size());
        check(!p.use_map_settings,"Expected a competitive replay");
        native_replay::open(bytes.data(),bytes.size());
    }
    auto& g=*g_ui;
    g.set_volume(0);
    check(!g.game_st.eud_enabled95,"Unexpected rules");
    if(g_campaign){g_campaign->melee_ai=false;g_campaign->threads.clear();g_campaign->towns={};}
    g.competitive=false;g.rep_on=false;g.fog_player=-1;
    for(int p=0;p<12;++p){
        g.st.players[p].controller=p<2?player_t::controller_occupied:player_t::controller_inactive;
        g.st.players[p].victory_state=0;
        g.st.players[p].initially_active=p<2;
        g.st.players[p].force=p==1?2:1;
        g.st.current_minerals[p]=g.st.current_gas[p]=0;
        for(int k=0;k<12;k++)g.st.alliances[p][k]=1;
    }
    g.st.alliances[0][1]=g.st.alliances[1][0]=0;
    std::vector<unit_t*> old;
    for(auto*u:ptr(g.st.visible_units))old.push_back(u);
    for(auto*u:old)if(!g.us_hidden(u))g.hide_unit(u);
    g.st.hidden_units.clear();
#ifdef SD_AUDIT251
    // Keep scenery from the original map out of the controlled roster.
    // It consumes random numbers if its scripts are updated in isolation.
    auto* cursor=&g.st.active_thingies.front();
    check(cursor->sprite && cursor->sprite->sprite_type->id==SpriteTypes::SPRITEID_Cursor_Marker,
        "Missing initial cursor");
    g.st.active_thingies.clear();
    g.st.active_thingies.push_front(*cursor);
    g.st.active_thingies_size=1;
    // Map startup sent units along paths before we hid the original
    // roster. Like the PC fixture, start the new cohort with fresh route
    // storage. Keep any live allocations owned by other actors intact.
    for (auto *r : ptr(g.st.free_paths)) {
#ifndef SD_PRE251
        r->retained_word251 = 0;
#endif
        r->long_path.clear();
        r->short_path.clear();
        r->last_collision_unit = {};
    }
#endif
    for(auto&t:g.st.tiles){t.visible=t.explored=0;t.flags&=~tile_t::flag_occupied;}
    std::fill(g.st.repulse_field.begin(),g.st.repulse_field.end(),0);
    write_terrain(g,geom);
}
static void cohort(const std::string& line){
    auto& g=*g_ui;
    std::istringstream src(line);
    int kind,frames,n,a,b,sx,sy,dx,dy,seed;
    src>>kind>>frames>>n>>a>>b>>sx>>sy>>dx>>dy>>seed;
    check(bool(src)&&n>=1&&n<=48,"Invalid cohort");
    std::vector<unit_t*> made;
    auto place=[&](int type,int owner,xy center)->unit_t*{
        auto*ut=g.get_unit_type(U(type));
        for(int rad=0;rad<=32;++rad)for(int y=-rad;y<=rad;y++)for(int x=-rad;x<=rad;x++){
            if(std::max(abs(x),abs(y))!=rad)continue;
            xy at=center+xy(8*x,8*y);
            if(at.x<80||at.y<80||at.x>int(g.game_st.map_width)-80||at.y>int(g.game_st.map_height)-100)continue;
            if(!g.unit_type_can_fit_at(ut,at))continue;
            bool free=true;
            for(auto*u:made)if(g.unit_is(u,U::Terran_Command_Center)||g.ut_building(u)||g.ut_building(ut)?
              (abs(u->position.x-at.x)<108&&abs(u->position.y-at.y)<80):
              (abs(u->position.x-at.x)<(kind==76||kind==77?30:46)&&abs(u->position.y-at.y)<(kind==76||kind==77?30:46)))free=false;
            if(!free)continue;
            auto*u=g.create_initial_unit(ut,at,owner);if(!u)continue; if(g.us_hidden(u))g.show_unit(u);
            g.set_unit_order(u,g.get_order_type(Orders::Nothing));
            made.push_back(u);return u;
        }
        throw std::runtime_error("No spawn position");
    };
    auto point=[&](unit_t*u,Orders o,xy p){g.set_unit_order(u,g.get_order_type(o),p);};
    auto unit=[&](unit_t*u,Orders o,unit_t*v){g.set_unit_order(u,g.get_order_type(o),v);};
    g.st.current_minerals[0]=g.st.current_gas[0]=1000;
    for(int p=0;p<2;p++)for(int k=0;k<44;k++){
        g.st.tech_researched[p][TechTypes(k)]=true;
        g.st.game->tech_available[p][TechTypes(k)]=true;
    }
    xy start{sx,sy},goal{dx,dy};
    int command_tick=1;
#ifdef SD_AUDIT250
    if(const char* value=std::getenv("SD_ORDER_TICK250"))command_tick=std::stoi(value);
#endif
    const int chain=kind>=900 && kind<980?(kind-900)/20:-1;
    const int mode=((kind-900)%20)/4;
    int original=kind;
    if(chain==0) kind=506;
    if(chain==1) kind=10;
    if(chain==2) kind=34;
    if(chain==3) kind=21;
#ifdef SD_AUDIT251
#ifdef SD_BOUNDARY252
#include "../compare252/boundary.inc"
#endif
#include "../compare251/boarding.inc"
#ifdef SD_AREA251
    if(kind>=1300 && kind<1370){
        const auto spell=(kind-1300)/10;
        const int pattern=kind%10;
        const Orders order[]={Orders::CastPlague,Orders::CastDarkSwarm,Orders::CastStasisField,Orders::CastMaelstrom,Orders::CastEMPShockwave,Orders::CastPsionicStorm,Orders::CastEnsnare};
        auto* target=place(b,1,goal);
        if(n>1)g.set_remove_timer(target,n);
        const xy go=goal+(pattern%3==0 ? xy(312,0) : pattern%3==1 ? xy(-240,44) : xy(28,-266));
        point(target,Orders::Move,go);
        auto* caster=place(a,0,start);
        caster->energy=fp8::integer(200);
        if(pattern<3)unit(caster,order[spell],target);
        else point(caster,order[spell],target->position);
        caster->order_process_timer=0;
        // Both sides of the nominal radius, with friendly and enemy witnesses.
        place(37,0,goal+xy(-78,-31));
        place(37,0,goal+xy(-76,29));
        place(0,1,goal+xy(74,-28));
        place(0,1,goal+xy(75,25));
        place(0,1,goal+xy(20,-70));
    }else
#endif
#ifdef SD_WEB251
    if(kind>=1160 && kind<1230 && (kind-1160)%10<6){
        int expiry=kind>=1170 ? (kind-1170)/10+6 : 0;
        int pattern=(kind-1160)%10;
        auto* target=place(b,1,goal);
        if(expiry)g.set_remove_timer(target,expiry);
        const xy go=goal+(pattern%3==1 ? xy(312,0) : pattern%3==2 ? xy(-240,44) : xy(28,-266));
        point(target,Orders::Move,go);
        for(int k=0;k<n;++k) {
            auto* caster=place(a,0,start+xy(0,56*k));
            caster->energy=fp8::integer(200);
            if(pattern<3)unit(caster,Orders::CastDisruptionWeb,target);
            else point(caster,Orders::CastDisruptionWeb,target->position);
            caster->order_process_timer=0;
        }
    }else
#endif
    if(kind==1150 || kind==1151) {
        auto* base=place(a,0,start);
        g.st.supply_used[0]={};
        g.st.supply_available[0].fill(fp1::integer(200));
        if(kind==1151)base->building.rally.pos=goal;
        for(int k=0;k<n;k++)base->build_queue.push_back(g.get_unit_type(U(b)));
        g.set_secondary_order(base,g.get_order_type(Orders::Train));
        base->secondary_order_state=0;
    }else
#endif
#ifdef SD_AUDIT250
#include "../compare250/status250.inc"
#endif
    if(kind>=1050 && kind<1070) {
        const int side=(kind%10<5?0:1), job=kind%5;
        std::vector<unit_t*> guard,walk;
        for(int j=0;j<n;++j) {
            guard.push_back(place(a,side,start+xy(0,48*j)));
            walk.push_back(place(b,1-side,goal+xy(0,48*j)));
        }
        for(int j=0;j<n;++j){
            auto* s=guard[j];auto* m=walk[j];
            if(job==1)g.set_unit_order(s,g.get_order_type(Orders::HoldPosition));
            if(job==2)g.set_unit_order(s,g.get_order_type(Orders::PlayerGuard));
            if(job==3)unit(s,Orders::AttackUnit,m);
            if(job==4)g.set_unit_order(s,g.get_order_type(Orders::Stop));
            if(kind<1060)point(m,Orders::AttackMove,start);
        }
    }else if(kind>=1040 && kind<=1045) {
        // Press Move, Attack Move or Patrol on the terrain at an occupied
        // point. The stationary unit never receives an impossible order.
        place(a,kind%2,start);
        for(int j=0;j<n;++j)place(b,0,goal+xy(0,48*j));
    }else if(kind>=1000 && kind<=1009){
        // Energy exhaustion and entering or leaving a detector's radius.
        const int owner=(kind-1000)%2, route=(kind-1000)/2;
        auto* actor=place(a,owner,start);
        if(!g.ut_initially_cloaked(actor)){
            actor->energy=fp8::integer(n);
            g.set_secondary_order(actor,g.get_order_type(Orders::Cloak));
        }
        auto* observer=place(b,1-owner,goal);
        if(route==1 || route==2)point(observer,Orders::Move,start+xy(route==1?-420:620,0));
        if(route==3)point(actor,Orders::Move,goal+xy(410,0));
        if(route==4)point(actor,Orders::Patrol,goal);
    }else if(kind==1010 || kind==1011) {
        auto* t=place(a,kind-1010,start);
        auto* detector=place(b,1011-kind,goal);
        g.set_unit_order(t,g.get_order_type(a==13?Orders::SpiderMine:Orders::Burrowing));
        point(detector,Orders::Move,start+xy(-540,0));
    }else if(kind==1020 || kind==1021) {
        auto* t=place(a,0,start);
        auto* target=place(b,1,goal);
        unit(t,Orders::AttackUnit,target);
        if(kind==1021)point(target,Orders::Move,goal+xy(450,102));
    }else if(kind>=500 && kind<900){
        for(int j=0;j<n;j++){
            auto*t=place(a,0,start+xy(72*(j/3),56*(j%3)));
            if(kind>=700)point(t,Orders::Move,start+xy(-96,80));
        }
    }else if(kind==90 || kind==91 || kind==92 || kind==93 || kind==94){
        unit_t *caster=nullptr,*carrier=nullptr;
        if(b==0){caster=place(63,0,start);carrier=place(a,1,goal);}
        else{carrier=place(a,1,goal);caster=place(63,0,start);}
        caster->energy=fp8::integer(200);
        if(kind==90 || kind==91){
           for(int j=0;j<n;j++)carrier->build_queue.push_back(g.get_unit_type(U(a==72?73:85)));
           g.set_secondary_order(carrier,g.get_order_type(Orders::TrainFighter));
           carrier->secondary_order_state=0;
        }
        if(kind==93 || kind==94) {
            g.set_secondary_order(carrier,g.get_order_type(Orders::TrainFighter));
            carrier->secondary_order_state=(a==72?3:4);
        }
        if(kind==90 || kind==92 || kind==93){
           unit(caster,Orders::CastMindControl,carrier);caster->order_process_timer=0;
        }
    }else if(kind==73 || kind==74 || kind==75 || kind==78) {
        auto* source=place(0,1,goal);
        auto* target=place(a,0,start);
        target->hp=fp8::integer(n);
        target->shield_points=fp8::integer(0);
        if(kind==73){
            target->fighter.is_outside=true;
            target->fighter.parent=nullptr;
            g.set_remove_timer(target,30);
            g.set_unit_order(target,g.get_order_type(Orders::InterceptorReturn));
            target->order_state=1;
            target->order_process_timer=0;
        }
        if(kind==75){
            g.set_unit_order(target,g.get_order_type(Orders::SelfDestructing));
            target->order_process_timer=0;
        }
        if(kind==78)target->remove_timer=1;
    }else if(kind==76 || kind==77){
        auto* target=place(a,0,start);
        auto* medic=place(34,0,goal);
        if(kind==76)g.kill_unit(target);
        target->hp=fp8::integer(b);
        medic->energy=fp8::integer(120);
        unit(medic,Orders::MedicHeal,target);
        medic->order_process_timer=0;medic->order_state=1;
    }else if(kind==79 || kind==80){
        auto* t=place(a,0,start);
        auto* u=place(46,0,goal);
        auto* foe=place(0,1,goal+xy(176,0));
        t->hp=fp8::integer(n);
        unit(u,Orders::CastConsume,t);
        u->order_process_timer=0;
        u->energy=fp8::integer(80);
        u->order_signal=1;
        u->order_state=1;
    }else if(kind==81 || kind==82){
        auto* u=place(a,0,start);auto* v=place(a,0,goal);auto* foe=place(0,1,goal+xy(176,0));
        u->shield_points=fp8::integer(0);v->shield_points=fp8::integer(0);
        auto o=a==67?Orders::ArchonWarp:Orders::DarkArchonMeld;
        unit(u,o,v);unit(v,o,u);
        u->order_process_timer=0;v->order_process_timer=0;
    }else if(kind==83 || kind==84){
        auto* t=place(a,0,start);
        auto* u=place(45,1,goal);
        auto* foe=place(0,1,goal+xy(176,0));
        t->hp=fp8::integer(n);
        unit(u,Orders::CastSpawnBroodlings,t);
        u->order_process_timer=0;u->energy=fp8::integer(200);
        u->order_signal=1;u->order_state=1;
    }else if(kind==85){
        auto* t=place(a,0,start);auto* u=place(b,1,goal);
        t->hp=fp8::integer(n);t->remove_timer=1;
    }else if(kind==86){
        auto* t=place(a,0,start);auto* u=place(172,0,goal);
        t->shield_points=fp8::integer(n);
        u->energy=fp8::integer(b);
        unit(t,Orders::RechargeShieldsUnit,u);t->order_process_timer=0;
    }else if(kind==87||kind==88||kind==89){
        auto* t=place(a,0,start);auto* m=place(34,0,goal);
        auto* foe=place(39,1,start-xy(64,0));
        t->hp=fp8::integer(n);m->energy=fp8::integer(150);
        unit(m,Orders::MedicHeal,t);m->order_state=1;m->order_process_timer=0;
        unit(foe,Orders::AttackUnit,t);foe->order_process_timer=0;
        if(kind==88 || kind==89)unit(t,Orders::AttackUnit,foe);
        if(kind==89)foe->hp=fp8::integer(b);
    }else if(kind==70){
        auto* caster=place(71,0,start);
        if(b)place(b,0,caster->position+xy(62,1));
        auto* first=place(a,0,goal);
        for(int k=1;k<n;++k)place(a,0,first->position+xy(48*(k%3-1),48*(k/3-1)));
        while(!caster->order_queue.empty())g.remove_queued_order(caster,&caster->order_queue.front());
        caster->order_type=g.get_order_type(Orders::CastRecall);caster->order_target.unit=nullptr;caster->order_target.pos=first->position;
        g.u_unset_status_flag(caster,unit_t::status_flag_iscript_nobrk);
        caster->order_state=1;caster->main_order_timer=1;caster->order_process_timer=0;
    }else if(kind==71){
        auto*u=place(a,0,start);
        g.set_unit_order(u,g.get_order_type(Orders::SelfDestructing));
        u->order_process_timer=b;
    }else if(kind==72){
        auto* caster=place(63,0,start);
        auto*target=place(a,1,goal);
        caster->energy=fp8::integer(200);unit(caster,Orders::CastMindControl,target);
        caster->order_process_timer=0;caster->order_signal=1;
    }else if(kind<10){
        for(int i=0;i<n;i++){
            auto*u=place(a,0,start+xy((i/3)*48,(i%3)*48));
            point(u,kind==1?Orders::Patrol:kind==2?Orders::AttackMove:Orders::Move,goal);
            if(kind==3)g.issue_order(u,true,g.get_order_type(Orders::Move),{start,nullptr});
            if(kind==4){auto*v=place(b,0,goal+xy((i/3)*48,(i%3)*48));point(v,Orders::Move,start);}
        }
    }else if(kind<20){
        bool gas=kind==13;
        auto*depot=place(a==7?106:a==41?131:154,0,start);
        auto*field=place(gas?(a==7?110:a==41?149:157):176,gas?0:11,goal);
        g.set_unit_resources(field,kind==11?8:kind==12?24:1500);
        unit_t *other=nullptr;
        if(kind==14){other=place(177,11,goal+xy(0,112));g.set_unit_resources(other,1500);}
        xy mid=(field->position+depot->position)/2;
        for(int i=0;i<n;i++){
            auto*u=place(a,0,mid+xy((i/3)*48,(i%3-1)*48));
            auto*t=other&&i%2?other:field;
            u->worker.target_resource_unit=t;u->worker.target_resource_position=t->position;
            unit(u,gas?Orders::MoveToGas:Orders::MoveToMinerals,t);
        }
    }else if(kind<30){
        std::vector<unit_t*> l,r;
        for(int i=0;i<n;i++){
            l.push_back(place(a,0,start+xy((i/3)*48,(i%3)*48)));
            r.push_back(place(b,1,goal+xy(-(i/3)*48,(i%3)*48)));
        }
        for(int i=0;i<n;i++){
            auto*u=l[i],*v=r[i];
            if(kind==21||kind==22)point(u,Orders::AttackMove,goal);
            else unit(u,Orders::AttackUnit,kind==23?r[0]:v);
            if(kind==21||kind==22)point(v,kind==22?Orders::Move:Orders::AttackMove,start);
            else unit(v,Orders::AttackUnit,kind==23?l[0]:u);
        }
    }else if(kind<40){
        auto*v=place(b,0,goal);
        if(kind==30||kind==31||kind==35)v->hp-=fp8::integer(23);
        if(kind==31)g.st.current_minerals[0]=g.st.current_gas[0]=1;
        for(int i=0;i<n;i++){
            auto*u=place(a,0,start+xy(0,i*48));
            unit(u,kind==32||kind==33?Orders::EnterTransport:kind==34?Orders::Follow:kind==35?Orders::MedicHeal:Orders::Repair,v);
        }
        if(kind==33||kind==34)point(v,Orders::Move,goal+xy(-128,-120));
    }else if(kind==57 || kind==58){
        // Start at receipt of Morph with enough free supply. Supply, tech
        // and speed flags are the same on both hosts at tick zero.
        g.st.supply_available[0][0]=fp1::integer(200);
        if(kind==58)g.st.upgrade_levels[0][UpgradeTypes::Muscular_Augments]=1;
        for(int i=0;i<n;i++){
            auto*u=place(a,0,start+xy((i/3)*64,(i%3)*64));
            if(a==38)check(g.u_speed_upgrade(u)==(kind==58),"Hydralisk speed");
            u->build_queue.push_back(g.get_unit_type(U(b)));
            g.set_unit_order(u,g.get_order_type(Orders::ZergUnitMorph));
            if(dx==1)u->hp-=fp8::from_raw(513);
            if(dx==2)u->order_process_timer=6;
            if(dx==3){u->ensnare_timer=17;g.update_unit_speed(u);}
        }
    }else if(kind>=50 && kind<=54){
#ifndef SD_PRE_246
        g.st.game->pc_commands246=true;
#endif
        for(int i=0;i<n;i++){
            auto*u=place(a,0,start+xy((i/3)*64,(i%3)*64));
            if(kind!=53)g.set_unit_order(u,g.get_order_type(Orders::Burrowing));
        }
    }else if((kind>=46 && kind<=49) || kind==56){
        // Include both the burrow-to-trigger sequence and an already tracking mine.
        auto*v=place(b,1,goal);
        if(kind==48 || kind==56)point(v,Orders::Move,start+xy(-180,0));
        for(int i=0;i<n;i++){
            auto* u=place(a,0,start+xy(0,48*i));
            g.set_unit_order(u,g.get_order_type(Orders::SpiderMine));
            if(kind==56)u->hp=fp8::integer(9);
            if(kind==47||kind==49){
                u->order_state=5;
                u->order_target.unit=v;
                u->order_process_timer=0;
            }
        }
        if(kind==49){
            auto* w=place(2,0,start+xy(-100,0));
            unit(w,Orders::AttackUnit,v);
        }
    }else if(kind==45){
        auto* u=place(a,11,start);
        g.set_unit_order(u,g.get_order_type(Orders::Critter));
    }else if(kind>=40 && kind<=44){
        auto* cloaked=place(a,0,start);
        if(kind==40||kind==41){
            cloaked->energy=fp8::integer(175);
            g.set_secondary_order(cloaked,g.get_order_type(Orders::Cloak));
        }
        if(kind==41||kind==43)place(9,1,goal+xy(0,-80));
        if(kind==44)place(71,0,start+xy(0,-80));
        for(int i=0;i<n;i++){
            auto*other=place(b,1,goal+xy(0,i*48));
            point(other,Orders::AttackMove,start);
        }
        point(cloaked,Orders::AttackMove,goal);
    }else{
        auto*u=place(a,0,start);
        u->energy=fp8::integer(200);
        for(int i=0;i<n;i++)place(b,1,goal+xy((i/3)*48,(i%3)*48));
        if(kind>=200)point(u,Orders(kind-200),made[1]->position);
        else unit(u,Orders(kind),made[1]);
    }
    kind=original;
    int initial=10;src>>initial;g.st.order_timer_counter=initial;g.st.secondary_order_timer_counter=150;
    g.st.lcg_rand_state=seed;g.st.current_frame=0;
    std::vector<unit_id_32> ids;
    for(auto*u:ptr(g.st.visible_units))ids.push_back(g.get_unit_id_32(u));
    check(ids.size()==made.size()&&ids.size()<=96,"Unsupported actor list");
    printf("! %zu %s\n",ids.size(),line.c_str());
    // Export both sorted lists, including tie order, and the seeded building
    // tiles. Do not infer any of them from actor iteration order.
    for(auto* vec:{&g.st.unit_finder_x,&g.st.unit_finder_y}){
        printf("X");
        for(auto& e:*vec)printf(" %u %d",unsigned(g.eud95_unit_pointer(e.u)),e.value);
        printf("\n");
    }
    printf("T");
    for(size_t i=0;i<g.st.tiles.size();++i)
        if(g.st.tiles[i].flags & tile_t::flag_occupied)printf(" %zu",i);
    printf("\n");
    // During setup only, subunits are interleaved with parents. On updates
    // dump them at the end, preserving the PC indexing and its death order.
    const size_t roots=ids.size();
    if(std::getenv("SD_LINKS249")){
        for(size_t k=0;k<roots;++k) {
            auto* base=g.st.units_container.try_get(ids[k].index()-1);
            if(auto* part=g.unit_turret(base))ids.push_back(g.get_unit_id_32(part));
        }
    }
    for(int i=0;i<=frames;i++){
        if(i){
            if(kind>=50 && kind<=54) {
                const int first=kind==52?4:100;
                if(i==first || (kind!=51 && i==first+2) || (kind==54 && i==first+5)){
                    for(auto* u:made){
#ifdef SD_PRE_246
                        g.unburrow_unit(u);
#else
                        g.unburrow_unit(u,true);
#endif
                    }
                }
            }
            if(i==command_tick && kind>=1060 && kind<1070){
                const int owner=kind%10<5?1:0;
                action_functions cmd(g.st,g.current_action_state);
                std::vector<unit_t*> actors;
                for(auto* u:made)if(u->owner==owner)actors.push_back(u);
                cmd.action_select(owner,actors);
                cmd.action_order(owner,g.get_order_type(Orders::AttackMove),start,nullptr,nullptr,false);
            }
            if(i==1 && kind>=1040 && kind<=1045){
                const int codes[]={6,14,152};
                action_functions cmd(g.st,g.current_action_state);
                std::vector<unit_t*> actors(made.begin()+1,made.end());
                cmd.action_select(0,actors);
                cmd.action_order(0,g.get_order_type(Orders(codes[(kind-1040)/2])),start,nullptr,nullptr,false);
            }
            if(i==1 && kind>=500 && kind<900){
                action_functions cmd(g.st,g.current_action_state);
                cmd.action_select(0,made);
                auto* lastKnown=b==228?nullptr:g.get_unit_type(U(b));
                int order=(kind-500)%200;
                cmd.action_order(0,g.get_order_type(Orders(order)),goal,nullptr,lastKnown,kind>=700);
            }
            if(chain>=0) {
                const int orderList[]={6,8,14,152};
                const int order=orderList[(kind-900)%4];
                action_functions cmd(g.st,g.current_action_state);
                if(i==1) {
                    std::vector<unit_t*> actors;
                    for(auto* u:made)if(u->owner==0 && u->unit_type->id==U(a))actors.push_back(u);
                    cmd.action_select(0,actors);
                }
                auto send=[&](int which,xy at,bool shift){
                    cmd.action_order(0,g.get_order_type(Orders(which)),at,nullptr,nullptr,shift);
                };
                if(i==1&&chain==0)send(6,goal,false);
                if(mode==0&&i==13)send(order,start+xy(-142,-54),false);
                if(mode==1&&i==18)send(order,start+xy(-142,-54),true);
                if(mode==2&&i==36) {
                    send(order,start+xy(84,-140),false);
                    send(6,goal,true);
                }
                if(mode==3&&i==8) {
                    for(int r=0;r<10;++r)send(order,start+xy((r%3-1)*94,-18*(r+1)),true);
                }
                if(mode==4&&(i==9||i==11||i==13||i==15))send(order,goal+xy(0,-8*i),i==15);
            }
            ++g.st.current_frame;g.advance_spell_turn240();g.advance_chase_clear223();
            g.update_units();g.update_bullets();
#ifdef SD_AUDIT251
            g.update_thingies();
            effects251(g);
#ifdef SD_FLIGHT251
            projectiles251(g);
#ifdef SD_WEB251
            printf("W");
            for(auto* field:ptr(g.st.visible_units)) {
#ifdef SD_AREA251
                if(field->unit_type->id==UnitTypes::Spell_Dark_Swarm)
                    printf(" D%d,%d",int(field->position.x),int(field->position.y));
                for (auto* im:ptr(field->sprite->images)) {
                    const int id=int(im->image_type->id);
                    if (id>=388 && id<=390)
                        printf(" P%d,%d",int(field->position.x),int(field->position.y));
                }
#else
                if(field->unit_type->id==UnitTypes::Spell_Disruption_Web)
                    printf(" %d,%d",int(field->position.x),int(field->position.y));
#endif
            }
            puts("");
#endif
#endif
#endif
            if(i==1 && (kind==73 || kind==74 || kind==75 || kind==78) && b){
                g.unit_deal_damage(made[1],fp8::integer(b),made[0],1);
            }
            if((kind==80 || kind==82 || kind==84) && b) {
                for(auto*v:made)if(v->owner==0 && v->unit_type->id==U(a) && g.unit_dying(v) && v->order_state==0 && v->hp.raw_value>0) {
                    g.unit_deal_damage(v,fp8::integer(b),made[2],1);
                }
            }
        }
        for(size_t slot=0;slot<(i?ids.size():roots);++slot){
            auto id=ids[slot];
            auto*p=g.st.units_container.try_get(id.index()-1);
#ifdef SD_AUDIT250
            if(i)export_path250(p && g.get_unit_id_32(p).generation()==id.generation() ? p : nullptr);
#endif
            if(!p||g.get_unit_id_32(p).generation()!=id.generation()||!p->sprite){
                printf("@ %d %u %d %d %0672d\n",i,unsigned(g.st.lcg_rand_state),g.st.order_timer_counter,g.st.secondary_order_timer_counter,0);
            }else {
                if(!i && g.unit_turret(p)){
                    printf("S\n");
                    dump(g,g.unit_turret(p),0);
                }
                dump(g,p,i);
            }
        }
    }
}
#ifndef SD_FIXTURE_ONLY
int main(int argc,char**argv){
 try{
    check(argc==4,"field core source geometry");
    std::string core=argv[1];
    open_archive(0,core+"/StarDat.mpq");open_archive(1,core+"/BrooDat.mpq");open_archive(2,core+"/patch_rt.mpq");
    prepare(argv[2],argv[3]);
    std::string line;
    while(std::getline(std::cin,line)){
        if(line.empty())continue;
        fflush(nullptr);auto child=fork();check(child>=0,"fork");
        if(child==0){
            try{cohort(line);fflush(nullptr);_exit(0);}
            catch(const std::exception& ex){fprintf(stderr,"%s %s\n",line.c_str(),ex.what());_exit(1);}
        }
        int status=0;check(waitpid(child,&status,0)==child&&WIFEXITED(status)&&WEXITSTATUS(status)==0,"cohort failed");
    }
 }catch(const std::exception& ex){std::cerr<<ex.what()<<"\n";return 1;}
}

#endif
