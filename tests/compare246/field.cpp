// Real terrain and independent cohorts for continuous unit and bullet comparison.
#define main unused89
#include "native_ums_triggers89.cpp"
#undef main
#include <cstdio>
#include <fstream>
#include <unistd.h>
#include <sys/wait.h>
#include <sstream>
#include "../compare245/dump.h"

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
              (abs(u->position.x-at.x)<46&&abs(u->position.y-at.y)<46))free=false;
            if(!free)continue;
            auto*u=g.create_initial_unit(ut,at,owner);if(!u)continue;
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
    if(kind<10){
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
    g.st.order_timer_counter=10;g.st.secondary_order_timer_counter=150;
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
            ++g.st.current_frame;g.advance_spell_turn240();g.advance_chase_clear223();
            g.update_units();g.update_bullets();
        }
        for(auto id:ids){
            auto*p=g.st.units_container.try_get(id.index()-1);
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
