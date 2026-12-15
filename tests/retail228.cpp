// Scripted boarding, initial cloak state, live Burrow and placement failures.
#define main other_trigger_fixture_main
#include "native_ums_triggers89.cpp"
#undef main

static campaign_ai::thread script228(int owner,std::initializer_list<uint8_t> code,xy pos={},bool town=true, int radius=1) {
    auto& g=*g_campaign;
    auto& file=g.scripts[0];file={uint8_t(code.size()+5),0,0,0};
    file.insert(file.end(),code.begin(),code.end());file.push_back(36);
    campaign_ai::thread t;t.owner=owner;t.pc=4;t.pos=pos;t.script_area197=g.square_at(pos,radius);t.has_town197=town;
    g.ai_run(t);check(g.ai_error.empty(),g.ai_error.c_str());
    return t;
}

using O=Orders;
using T=TechTypes;

static void init228() {
    setup();auto& g=*g_campaign;
    g.st.players[2].controller=player_t::controller_computer_game;
    for (int i=0;i<44;i++){
        g.st.tech_researched[2][T(i)]=true;
        g.st.game->tech_available[2][T(i)]=true;
    }
}
static void load228(bool bunker,int type,int alt){
    init228();auto& g=*g_campaign;
    auto& rules=const_cast<game_state&>(g.game_st);
    auto* a=make(U(0),2,{1024,1024});
    auto* first=make(U(type),2,{800,1024});
    auto* second=make(U(alt),2,{1250,1024});
    g.move_unit(a,{1024,1024});
    g.move_unit(first,{904,1130});
    g.move_unit(second,{1174,1024});
    auto get=[&](){
        g.set_unit_order(a,g.get_order_type(O::Stop));
        script228(2,{uint8_t(bunker?41:85)},a->position,true,22);
        return a->order_type->id==O::EnterTransport?a->order_target.unit:nullptr;
    };
    check(get()==second,"nearest by center");
    if(type==125&&alt==125){
        rules.retail_parity228=false;
        check(get()==first,"earlier boarding distance");rules.retail_parity228=true;
    }
    second->lockdown_timer=10;
    check(get()==(bunker?nullptr:first),"disabled building during search");
    second->lockdown_timer=0;
    g.u_set_status_flag(a,unit_t::status_flag_burrowed);
    check(get()==nullptr,"ineligible passenger");
}
static void initial228(){
    init228();auto& g=*g_campaign;
    auto& rules=const_cast<game_state&>(g.game_st);
    for(int id:{1,8,16,21,51,99,100,104}) {
        auto* u=make(U(id),2,{570,645});
        u->secondary_order_timer=7;
        g.apply_map_unit_flags(u,1,1);
        check(g.u_cloaked(u)&&g.u_requires_detector(u)&&u->secondary_order_type->id==O::Cloak,"initial cloak");
        check(u->secondary_order_timer==7 && u->detected_flags==0x80000000u,"premature detection");
        auto count=u->cloak_counter;
        u->detected_flags=4;
        g.apply_map_unit_flags(u,1,1);
        check(u->cloak_counter==count && u->detected_flags==4,"duplicate initial cloak");
    }
    auto* old=make(U(8),2,{1334,900});
    rules.retail_parity228=false;g.apply_map_unit_flags(old,1,1);
    check(old->secondary_order_timer==30&&old->detected_flags!=0x80000000u,"legacy map cloak");rules.retail_parity228=true;
    auto* test=make(U(8),2,{1480,1200});
    g.st.tech_researched[2][T::Cloaking_Field]=false;
    g.apply_map_unit_flags(test,1,1);
    check(!g.u_cloaked(test),"tech-disabled cloak");
    for(int id:{37,38,41,46,103}){
        auto* u=make(U(id),2,{1114,800});
        u->secondary_order_timer=6;
        g.apply_map_unit_flags(u,2,2);
        check(g.u_burrowed(u)&&g.u_cloaked(u)&&g.u_requires_detector(u)&&g.u_passively_cloaked(u),"initial burrow");
        check(u->detected_flags==0x80000000u && u->secondary_order_timer==6,"preplaced Burrow timer");
        check(u->order_type->id==O::Burrowed && u->secondary_order_type->id==O::Cloak,"settled Burrow orders");
    }
    auto* ling=make(U(37),2,{1540,1050});
    auto* im=ling->sprite->main_image;
    for(int m=0;m<19;++m){
        im->modifier=m;
        g.set_sprite_cloak_modifier(ling->sprite,true,true,true,0,0);
        check(im->modifier==((m==0||m==2||m==4)?3:m),"burrow effect routing");
    }
    im->modifier=0;
    g.set_unit_order(ling,g.get_order_type(O::Burrowing));
    ling->order_state=3;ling->order_signal|=4;
    g.order_Burrowing(ling);
    g.cloak_unit(ling);
    check(g.u_burrowed(ling)&&im->modifier==3&&ling->secondary_order_timer==30,"live burrow release");
    g.decloak_unit(ling);
    check(!g.u_cloaked(ling)&&im->modifier==0,"burrow graphics cleanup");
    auto* mine=make(U(13),2,{1580,1110});
    mine->order_state=2;mine->order_signal|=4;
    mine->sprite->main_image->modifier=0;
    g.order_SpiderMine(mine);
    check(g.u_burrowed(mine)&&g.u_cloaked(mine)&&mine->sprite->main_image->modifier==3&&
        mine->secondary_order_timer==0,"Spider Mine settled effect");
}
static void spawn228() {
    for(int id:{1,8,16,21,51,99,100,104}){
        init228();auto& g=*g_campaign;
        xy pos{};
        for(int y=300;y<1600&&!pos.x;y+=44)for(int x=300;x<1600;x+=48)
            if(g.unit_type_can_fit_at(g.get_unit_type(U(id)),{x,y})){pos={x,y};break;}
        check(pos.x>0,"spawn position");
        script228(2,{108,uint8_t(id),0,uint8_t(pos.x),uint8_t(pos.x>>8),uint8_t(pos.y),uint8_t(pos.y>>8)});
        unit_t* actor=nullptr;
        for(auto* u:ptr(g.st.player_units[2]))if(g.unit_is(u,U(id))&&!g.unit_dying(u))actor=u;
        check(actor&&g.u_requires_detector(actor)&&g.u_cloaked(actor)&&actor->detected_flags==0x80000000u,"AI spawn cloak");
    }
    init228();auto& g=*g_campaign;
    auto* type=g.get_unit_type(U(0));
    xy bad{};
    for(int y=320;y<1600&&!bad.x;y+=24)for(int x=320;x<1600;x+=24){
        if(!g.unit_type_can_fit_at(type,{x,y})){bad={x,y};break;}
    }
    check(bad.x!=0,"expected blocked terrain in map");
    g.events.clear();
    check(!g.trigger_create_unit(type,bad,2),"unplaceable infantry");
    check(g.events.find("223\t0\t0\t7000\t0")!=a_string::npos,"placement warning absent");
}
int main(int argc,char** argv)try{
    std::string p=argv[1];
    open_archive(0,p+"/StarDat.mpq");open_archive(1,p+"/BrooDat.mpq");open_archive(2,p+"/patch_rt.mpq");
    load228(true,125,125);load228(false,125,125);load228(false,11,69);
    initial228();spawn228();
    std::cout<<"PASS "<<checks<<" script, cloak, burrow and placement checks\n";
    return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<"\n";return 1;}
