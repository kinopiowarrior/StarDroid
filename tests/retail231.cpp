// Combat, campaign orders and slot lifetime in Dropships, Shuttles, Overlords and Bunkers.
#define main other_trigger_fixture_main
#include "native_ums_triggers89.cpp"
#undef main

using O=Orders;
static void victims231(bool dump) {
    setup();auto& g=*g_campaign;auto& rules=const_cast<game_state&>(g.game_st);
    int differences=0;
    unit_t source{},victim{};sprite_t s{},v{};
        source.status_flags=victim.status_flags=0;
    source.unit_type=g.get_unit_type(U(0));source.sprite=&s;s.position={900,900};
    victim.sprite=&v;
    for(int id=0;id<228;++id){
        victim.unit_type=g.get_unit_type(U(id));
        auto d=victim.unit_type->dimensions;
        if(dump)std::cout<<"T "<<id<<" "<<victim.unit_type->flags<<" "<<d.from.x<<" "<<d.from.y<<" "<<d.to.x<<" "<<d.to.y<<"\n";
        for(int flags=0;flags<8;flags++){
            g.u_set_status_flag(&source,unit_t::status_flag_loaded,flags&1);
            g.u_set_status_flag(&victim,unit_t::status_flag_loaded,flags&2);
            g.u_set_status_flag(&victim,unit_t::status_flag_burrowed,flags&4);
            int edge=32+d.from.x+source.unit_type->dimensions.to.x+1;
            for(xy delta:{xy(0,0),xy(250,0),xy(edge-1,0),xy(edge,0),xy(edge+1,0),xy(44,37),xy(-42,-40)}) {
                v.position=s.position+delta;
                rules.retail_parity231=false;bool old=g.irradiate_affects231(&source,&victim);
                rules.retail_parity231=true;bool now=g.irradiate_affects231(&source,&victim);
                differences+=old!=now;
                if(dump)std::cout<<"V "<<flags<<" "<<delta.x<<" "<<delta.y<<" "<<old<<" "<<now<<"\n";
                if((flags&1)==((flags&2)>>1))check(now==old,"ordinary Irradiate range changed");
                if(flags&4)check(!now,"burrowed neighbour");
            }
        }
    }
    check(differences>0,"isolated source/target status discrepancy");
    if(!dump)std::cout<<"Irradiate eligibility changes "<<differences<<"\n";
}

static void slots231(bool dump) {
    setup();auto& g=*g_campaign;
    auto* carrier=make(U::Terran_Dropship,0,{960,960});
    auto* cargo=make(U::Terran_Marine,0,{690,800});
    auto* spec=const_cast<unit_type_t*>(carrier->unit_type);
    auto old=spec->space_provided;auto id=g.get_unit_id(cargo);auto order=cargo->order_type;
    auto state=cargo->order_state;auto sprite=cargo->sprite;
    for(int limit=0;limit<=8;++limit)for(int slot=0;slot<8;++slot)for(int life=0;life<6;++life){
        spec->space_provided=limit;carrier->loaded_units={};
        cargo->order_type=life==2||life==3?g.get_order_type(O::Die):order;
        cargo->order_state=life==3?1:0;cargo->sprite=life==4?nullptr:sprite;
        if(life!=5)carrier->loaded_units[slot]=life==1?unit_id(id.index(),(id.generation()+1)%32):id;
        const bool live=(life==0||life==2)&&slot<limit;
        const bool first=g.unit_first_loaded_unit(carrier)==cargo;
        auto left=g.unit_space_left(carrier);
        check(first==live && left==size_t(limit-live),"capacity, stale slot or passenger death state");
        if(dump)std::cout<<"S "<<limit<<" "<<slot<<" "<<life<<" "<<first<<" "<<left<<"\n";
    }
    cargo->order_type=order;cargo->order_state=state;cargo->sprite=sprite;
    carrier->loaded_units={};spec->space_provided=old;
    auto* second=make(U::Terran_Marine,0,{726,810});
    check(g.unit_load_target(carrier,cargo)&&g.unit_load_target(carrier,second),"initial boarding");
    spec->space_provided=1;
    auto hp=cargo->hp;
    cargo->irradiate_owner=2;
    g.deal_irradiate_damage(cargo);
    check(cargo->hp<hp&&second->hp==hp,"Irradiate outside current passenger range");
    check(g.trigger_give_unit_to(carrier,1),"Give Units");
    check(carrier->owner==1&&cargo->owner==1&&second->owner==0,"Give Units outside capacity");
    g.unit_unload_impl(second,false);
    check(!g.u_loaded(second)&&!second->connected_unit&&!carrier->loaded_units[1].raw_value,"stale physical slot cleanup");
    spec->space_provided=old;
}

static void landing231(bool dump) {
    setup();auto& g=*g_campaign;auto& rules=const_cast<game_state&>(g.game_st);
    int changed=0;
    for(int kind:{11,69,42,125})for(int ai=0;ai<2;++ai)for(int type:{0,1,7,32,34,37,65,83,103}) {
        if(kind==125 && type>34)continue;
        if(kind==42)g.st.upgrade_levels[ai][UpgradeTypes::Ventral_Sacs]=1;
        auto* carrier=make(U(kind),ai,{1010,946});
        auto* rider=make(U(type),ai,{626,800});
        g.st.players[ai].controller=ai?player_t::controller_computer_game:player_t::controller_occupied;
        check(g.unit_load_target(carrier,rider),"boarding");
        carrier->main_order_timer=0;
        const bool attached=g.has_order_ai223(rider);
        const auto idle=rider->unit_type->return_to_idle->id;
        rider->spell_cooldown=0;rider->main_order_timer=0;
        check(g.unit_unload(rider),"drop placement");
        check(!g.u_loaded(rider)&&!g.us_hidden(rider)&&!rider->connected_unit,"unload visibility");
        check(rider->order_type->id==(attached?O::ComputerAI:idle),"unload order");
        check(carrier->main_order_timer==15,"transport cooldown");
        check(rider->spell_cooldown==(kind!=125&&type!=83?30:0),"post-drop spell lock");
        if(type==83)check(rider->main_order_timer==30,"Reaver readiness");
        changed+=idle!=rider->order_type->id;
        if(dump)std::cout<<"U "<<kind<<" "<<type<<" "<<attached<<" "<<int(idle)<<" "<<int(rider->order_type->id)
                       <<" "<<int(carrier->main_order_timer)<<" "<<int(rider->spell_cooldown)<<" "<<int(rider->main_order_timer)<<"\n";
        g.st.players[ai].controller=player_t::controller_occupied;
    }
    check(changed>0,"missing AI landing cases");
    if(!dump)std::cout<<"AI landing corrections "<<changed<<"\n";
    auto* ship=make(U(11),1,{980,906});auto* marine=make(U(0),1,{750,920});
    g.st.players[1].controller=player_t::controller_computer_game;
    rules.retail_parity231=false;
    check(g.unit_load_target(ship,marine)&&g.unit_unload(marine)&&marine->order_type==marine->unit_type->return_to_idle,"pre-231 landing");
    rules.retail_parity231=true;
}

static void early231(bool dump) {
    setup();auto& g=*g_campaign;
    auto* ship=make(U(69),1,{630,910});
    auto* lead=make(U(65),1,{491,610});
    auto* reaver=make(U(83),1,{842,581});
    auto* worker=make(U(64),1,{505,821});
    g.st.players[1].controller=player_t::controller_computer_game;
    check(g.unit_load_target(ship,lead)&&g.unit_load_target(ship,reaver),"drop manifest");
    for(int workers=0;workers<2;++workers) {
        if(workers)check(g.unit_load_target(ship,worker),"worker seat");
        for(int distance:{17,18,64,511,512,513,551,640}) {
            xy point{},goal{};
            for(int y=180;y<1600&&!point.x;y+=32)for(int x=140;x<1220;x+=32) {
                xy pos{x,y},target{x+distance,y};
                if(!g.get_region_at(pos)->walkable()||!g.get_region_at(target)->walkable()||
                    !g.unit_can_move_from_to_region(1,g.get_region_at(pos),g.get_region_at(target))||
                    g.get_ground_height_at(pos)!=g.get_ground_height_at(target))continue;
                if(!g.unit_type_can_fit_at(reaver->unit_type,pos)||!g.find_unit_placement(reaver,pos,false,false).first)continue;
                point=pos;goal=target;break;
            }
            check(point.x!=0,"flat drop location");
            g.move_unit(ship,point);g.move_unit(lead,{720,910});g.move_unit(reaver,{721,911});
            g.set_unit_order(ship,g.get_order_type(O::MoveUnload),goal);g.order_MoveUnload(ship);
            bool drop=ship->order_type->id==O::Unload;
            bool staged=lead->position==point,staged2=reaver->position==point;
            check(drop==(!workers&&distance<=512)&&staged==!workers&&staged2==drop,"early drop sequence");
            if(dump)std::cout<<"X "<<workers<<" "<<distance<<" "<<drop<<" "<<staged<<" "<<staged2<<"\n";
        }
    }
}
static void limits231() {
    setup();auto& g=*g_campaign;
    auto* ship=make(U(11),0,{1050,946});
    auto* spec=const_cast<unit_type_t*>(ship->unit_type);
    size_t before=spec->space_provided;
    auto* rider=make(U(0),0,{879,841});
    auto* r=const_cast<unit_type_t*>(rider->unit_type);
    size_t seats=r->space_required;
    spec->space_provided=255;r->space_required=0;
    for(int i=0;i<8;++i)check(g.unit_load_target(ship,make(U(0),0,{830,860})),"zero-size passenger");
    check(!g.unit_can_load_target(ship,rider)&&!g.unit_load_target(ship,rider)&&!g.u_loaded(rider),"physical capacity");
    spec->space_provided=before;r->space_required=seats;
    auto* tank=make(U(5),0,{792,1031});
    auto* second=make(U(11),0,{842,860});check(g.unit_load_target(second,tank),"heavy passenger");
    spec->space_provided=1;
    check(g.unit_space_left(second)==0&&!g.unit_can_load_target(second,rider),"no capacity wraparound");
    spec->space_provided=before;
}
static void lethal231() {
    setup();auto& g=*g_campaign;
    auto* attacker=make(U(0),2,{740,815});
    auto* ship=make(U(11),0,{950,940});
    auto* patient=make(U(0),0,{700,780});
    auto* living=make(U(0),0,{690,830});
    check(g.unit_load_target(ship,patient)&&g.unit_load_target(ship,living),"combat loading");
    patient->irradiate_owner=2;patient->irradiated_by=attacker;patient->hp=1_fp8;
    auto full=living->hp;
    g.deal_irradiate_damage(patient);
    check(g.unit_dying(patient)&&!g.unit_dying(living)&&living->hp<full,"lethal and nonlethal shared tick");
    check(g.kills[2][0]==1&&g.deaths[0][0]==1,"Irradiate kill and hidden casualty");
    g.unit_deal_damage(ship,ship->hp,attacker,2,false,false);
    check(g.unit_dying(living)&&g.unit_dying(ship),"cargo destruction");
    check(g.kills[2][0]==2&&g.kills[2][11]==1&&g.kills[2][229]==3,"duplicate passenger score");
    check(g.score_killed[2]==3,"duplicate results kill");
    check(g.deaths[0][0]==2&&g.deaths[0][11]==1&&g.score_lost[0]==3,"direct death and surviving passenger count once each");
    auto* worker=make(U(7),1,{956,847});
    g.hide_unit(worker);g.unit_deal_damage(worker,worker->hp,nullptr,2,false,false);
    check(g.deaths[1][7]==1&&g.kills[2][7]==1,"hidden worker combat death");
    auto* removed=make(U(7),1,{780,910});g.hide_unit(removed);g.kill_unit(removed);
    check(g.deaths[1][7]==1,"hidden script removal is separate from combat");
}
int main(int argc,char** argv)try{
    std::string p=argv[1];
    open_archive(0,p+"/StarDat.mpq");open_archive(1,p+"/BrooDat.mpq");open_archive(2,p+"/patch_rt.mpq");
    victims231(argc>2);slots231(argc>2);landing231(argc>2);early231(argc>2);
    if(argc==2){lethal231();limits231();std::cout<<"PASS "<<checks<<" combat and cargo checks\n";}
    return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<"\n";return 1;}
