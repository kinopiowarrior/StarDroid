// Indexed campaign areas, rescues and transport order handoff.
#define main other_trigger_fixture_main
#include "native_ums_triggers89.cpp"
#undef main

using O=Orders;
static void area230(bool dump) {
    setup();auto& g=*g_campaign;auto& st=g.st;
    auto& rules=const_cast<game_state&>(g.game_st);
    auto xs=std::move(st.unit_finder_x);auto ys=std::move(st.unit_finder_y);
    st.unit_finder_x.clear();st.unit_finder_y.clear();
    unit_t target{},other{};sprite_t sprite{},outside{};
    target.sprite=&sprite;sprite.position={1024,1024};
    other.sprite=&outside;outside.position={1700,1024};other.unit_type=g.get_unit_type(U(0));
    int changed=0,script_changed=0;
    for(int i=0;i<228;++i) {
        target.unit_type=g.get_unit_type(U(i));
        auto d=target.unit_type->dimensions;
        int a=d.from.x,b=d.from.y,c=d.to.x,e=d.to.y;
        g.unit_finder_insert(&target,g.unit_sprite_inner_bounding_box(&target));
        for(int second=0;second<2;++second) {
            if(second)g.unit_finder_insert(&other,g.unit_sprite_inner_bounding_box(&other));
            if(dump)std::cout<<"B "<<i<<" "<<rules.max_unit_width<<" "<<rules.max_unit_height<<" "<<second<<" "<<a<<" "<<b<<" "<<c<<" "<<e<<"\n";
            for(int r:{1,8,16,24,32,48,64,80,96,128,160,192}) {
                xy samples[]={{0,0},{-a,0},{-a,-b},{0,-b},{0,e-r+1},{r-a,0},{-a-r,0},{c+r,0},{0,e+r},{0,-b-r},{-a+r-1,-b+r-1}};
                for(xy shift:samples) {
                    rect area=g.square_at(sprite.position+shift,r);
                    auto picked=[&](auto&& search) {
                        for(auto* u:search) if(u==&target)return true;
                        return false;
                    };
                    rules.retail_parity230=false;
                    bool before=picked(g.find_indexed_area230(area));
                    bool expanded=picked(g.find_units(area));
                    check(expanded==picked(g.ai_script_units230(area)),"prior script footprint");
                    rules.retail_parity230=true;
                    bool now=picked(g.find_indexed_area230(area));
                    bool normal=picked(g.find_units(area));
                    changed+=before!=now;
                    script_changed+=expanded!=now;
                    check(normal==expanded,"expanded search changed");
                    check(now==picked(g.ai_script_units230(area)),"scenario footprint");
                    if(dump)std::cout<<"A "<<area.from.x<<" "<<area.from.y<<" "<<area.to.x<<" "<<area.to.y<<" "
                        <<before<<" "<<expanded<<" "<<now<<" "<<normal<<"\n";
                }
            }
            if(second)g.unit_finder_remove(&other);
        }
        g.unit_finder_remove(&target);
    }
    check(changed && script_changed,"spatial comparison missing");
    st.unit_finder_x=std::move(xs);st.unit_finder_y=std::move(ys);
    std::cout<<"Changed "<<changed<<" indexed results and "<<script_changed<<" scenario results\n";
}
static void script230(uint8_t op,rect area) {
    auto& g=*g_campaign;
    campaign_ai::thread t;t.owner=2;t.pc=4;t.has_town197=true;t.script_area197=area;t.pos=(area.from+area.to)/2;
    g.scripts[0]={6,0,0,0,op,36};g.ai_run(t);
    check(t.done && g.ai_error.empty(),"campaign script did not finish");
}
static void orders230(){
    setup();auto& g=*g_campaign;
    g.st.players[2].controller=player_t::controller_computer_game;
    auto* unit=make(U(0),2,{1024,1024});
    auto* ship=make(U(11),2,{1440,1024});
    auto* bunker=make(U(125),2,{880,880});
    g.move_unit(unit,{1024,1024});
    auto pos=unit->sprite->position;
    rect inside=g.square_at(pos,3),wide=g.square_at(pos,30);
    for(int op:{41,81,85,101}){
        g.set_unit_order(unit,g.get_order_type(O::Guard));
        script230(op,inside);check(unit->order_type->id==O::Guard,"inside footprint leaked");
        script230(op,{{1056,1124},{998,1016}});check(unit->order_type->id==O::Guard,"inverted location leaked");
        script230(op,wide);
        O expected=op==81?O::AIPatrol:op==101?O::JunkYardDog:O::EnterTransport;
        check(unit->order_type->id==expected,"full location missed candidate");
        if(op==41)check(unit->order_target.unit==bunker,"wrong Bunker");
    }
    script230(80,{{803,914},{406,301}});
    script230(81,wide);
    check(unit->order_target.pos==xy{605,608},"inverted generic patrol center");
    auto* other=make(U(0),1,{600,624});pos=other->sprite->position;
    for(int op:{32,33}){
        g.st.alliances[2][1]=1;script230(op,g.square_at(pos,2));
        check(g.st.alliances[2][1]==1,"inside footprint changed alliance");
        script230(op,g.square_at(pos,20));
        check(g.st.alliances[2][1]==(op==32?0:2),"wide location missed alliance");
    }
    g.st.upgrade_levels[2][UpgradeTypes::Ventral_Sacs]=1;
    for(int kind:{11,42,69,125}){
        auto* carrier=kind==11?ship:kind==125?bunker:make(U(kind),2,{1392,1440});
        pos=carrier->sprite->position;
        g.set_unit_order(carrier,g.get_order_type(O::Guard));
        script230(86,g.square_at(pos,2));check(carrier->order_type->id==O::Guard,"tiny area unloaded ship");
        script230(86,g.square_at(pos,90));
        check(carrier->order_type->id==O::MoveUnload && carrier->order_target.unit==carrier,"exit lost self target");
        if(kind!=125){
            g.move_unit(carrier,pos+xy(80,32));
            g.order_MoveUnload(carrier);
            check(carrier->order_type->id==O::Unload,"stale scripted unload destination");
        }
    }
}
static void rescue230() {
    setup();auto& g=*g_campaign;
    g.st.players[3].controller=player_t::controller_rescue_passive;
    g.st.players[1].controller=player_t::controller_computer_game;
    g.st.players[2].controller=player_t::controller_computer_game;
    auto* visitor=make(U(0),0,{840,930});
    int n=0;
    for(int axis=0;axis<2;++axis)for(int sign:{-1,1})for(int offset:{-1,0,1,2}) {
        auto* subject=make(U(0),3,{500+(n%4)*310,480+(n/4)*320});++n;
        auto box=visitor->unit_type->dimensions;
        xy edge=sign>0?box.from:box.to;
        int step=sign*(64+(axis?edge.y:edge.x)+offset);
        auto p=subject->sprite->position;
        g.move_unit(visitor,p+(axis?xy(0,step):xy(step,0)));
        subject->main_order_timer=0;
        g.order_RescuePassive(subject);
        bool saved=offset<0||(sign<0 && !offset);
        check(subject->owner==(saved?0:3),"rescue edge or first eligible visitor");
        g.st.players[3].controller=player_t::controller_rescue_passive;
    }
}
int main(int argc,char** argv)try{
    std::string p=argv[1];
    open_archive(0,p+"/StarDat.mpq");open_archive(1,p+"/BrooDat.mpq");open_archive(2,p+"/patch_rt.mpq");
    area230(argc>2);
    if(argc==2){orders230();rescue230();std::cout<<"PASS "<<checks<<" area, order and rescue checks\n";}
    return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<"\n";return 1;}
