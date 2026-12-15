// Stock unit data and original mission CHKs are supplied by the caller.
#define main previous_ums_trigger_suite
#include "native_ums_triggers89.cpp"
#undef main

static void destination(xy pos) {
    g_ui->st.locations.resize(2);
    g_ui->st.locations[1] = {{pos,pos},0};
}
static void around(unit_t* u,int radius=7) {
    g_ui->st.locations[0] = {g_ui->square_at(u->position,radius),0};
}
static unit_t* spawn(U type,int player,xy pos) {
    auto* u=g_ui->create_initial_unit(g_ui->get_unit_type(type),pos,player);
    check(u!=nullptr,"Failed to create stock unit");
    return u;
}
static void moveTo(unit_t* u,xy point) {
    around(u); destination(point);
    execute(act(39,u->owner,int(u->unit_type->id),2,1));
}
static void doodads(){
    setup();
    auto* marine=make(U::Terran_Marine,0,home()+xy(192,64));
    marine->sprite->visibility_flags=255;
    for (U type:{U::Special_Floor_Gun_Trap,U::Special_Floor_Missile_Trap,
                  U::Special_Wall_Missile_Trap,U::Special_Wall_Flame_Trap,
                  U::Special_Right_Wall_Missile_Trap,U::Special_Right_Wall_Flame_Trap}) {
        auto* trap=spawn(type,1,marine->position+xy(45,0));around(trap);
        g_ui->st.alliances[1][0]=0;
        auto command=[&](int op){execute(act(42,1,int(type),0,op));};
        command(5);
        const bool floor=type==U::Special_Floor_Gun_Trap||type==U::Special_Floor_Missile_Trap;
        check(g_ui->u_disabled(trap),"#219 disable");
        check(trap->sprite->elevation_level==(floor?1:trap->unit_type->elevation_level),"#290 floor and wall depth");
        command(0);check(!g_ui->u_disabled(trap),"#219 zero toggle on");
        for(int op:{1,2,3,7}){command(op);check(!g_ui->u_disabled(trap),"#219 unsupported opcode changed state");}
        command(0);check(g_ui->u_disabled(trap),"#219 zero toggle off");
        command(6);check(!g_ui->u_disabled(trap),"#219 six toggle on");
        if(floor) {
            g_ui->u_unset_status_flag(trap,unit_t::status_flag_order_not_interruptible);
            g_ui->set_unit_order(trap,g_ui->get_order_type(Orders::HideTrap));
            check(g_ui->find_acquire_random_target(trap)==marine,"#216 stock Marine acquisition setup");
            g_ui->order_TrapAnimation(trap,false);
            check(trap->order_type==trap->unit_type->attack_unit && trap->order_target.unit==marine &&
                  !trap->order_queue.empty() && trap->order_queue.back().order_type->id==Orders::HideTrap,"#216 acquire before hiding");
            g_ui->st.alliances[1][0]=1;
            g_ui->u_unset_status_flag(trap,unit_t::status_flag_order_not_interruptible);
            g_ui->set_unit_order(trap,g_ui->get_order_type(Orders::HideTrap));
            g_ui->order_TrapAnimation(trap,false);check(trap->order_state==1,"#216 empty area hides");
        }
        g_ui->hide_unit(trap);
    }
    around(marine);g_ui->u_set_status_flag(marine,unit_t::status_flag_iscript_nobrk);
    execute(act(42,0,int(U::Terran_Marine),0,5));
    check(!g_ui->u_disabled(marine) && !g_ui->u_cloaked(marine),"#255 no-break protected");
    g_ui->u_unset_status_flag(marine,unit_t::status_flag_iscript_nobrk);
    g_ui->activate_next_order(marine);g_ui->set_doodad_state(marine,false);
    check(g_ui->u_disabled(marine),"#255 resumed");
}

static void triggerActions(){
    setup(); const auto origin=home();auto* m=make(U::Terran_Marine,0,origin+xy(256,0));
    auto* n=make(U::Terran_Marine,1,origin+xy(256,64));execute(act(25,18,int(U::Terran_Marine),0,1));
    check(g_ui->unit_dying(m)&&g_ui->unit_dying(n),"#220 per owner quota");
    auto* f=make(U::Terran_Firebat,1,origin+xy(320,0));auto first=f->position;
    campaign_ai::resource_guard97 guard;guard.home=first;guard.unit=g_ui->get_unit_id(f);
    g_campaign->resource_guards97[1].push_back(guard);
    around(f);
    for (int command:{1,0,2}) {
        auto target=first+xy(128,32+command*32);destination(target);
        execute(act(46,1,int(U::Terran_Firebat),2,command));
        check(g_campaign->resource_guards97[1].back().home==(command==1?first:target),"#221 guard post");
    }
    setup();
    auto* zealot=make(U::Protoss_Zealot,0,home()+xy(192,96));
    for(uint32_t pct:{99u,0x40000000u,0xffffffffu}){
        execute(act(49,0,int(U::Protoss_Zealot),pct,0));execute(act(51,0,int(U::Protoss_Zealot),pct,0));
        const auto hp=uint32_t(zealot->unit_type->hitpoints.raw_value),shields=uint32_t(zealot->unit_type->shield_points);
        check(zealot->hp.raw_value==int(std::min(hp,std::max(1u,hp*pct/100u))),"#227 hp operand");
        check(zealot->shield_points.raw_value==int(256*std::min(shields,shields*pct/100u)),"#227 shields operand");
    }
    auto* cargo=make(U::Terran_Marine,0,home()+xy(200,48));
    auto* ship=make(U::Terran_Dropship,0,home()+xy(310,48));around(ship);
    execute(act(42,0,int(U::Terran_Marine),0,5));check(!g_ui->u_disabled(ship),"#231 empty transport");
    g_ui->unit_load_target(ship,cargo);
    g_ui->set_unit_owner(ship,1,false);
    execute(act(42,0,int(U::Terran_Marine),0,5));check(!g_ui->u_disabled(ship),"#231 other owner's transport");
    g_ui->set_unit_owner(ship,0,false);
    execute(act(42,0,int(U::Terran_Marine),0,5));check(g_ui->u_disabled(ship),"#231 loaded transport");
    g_ui->u_set_status_flag(ship,unit_t::status_flag_hallucination);
    execute(act(43,0,229,0,4));
    check(g_ui->u_invincible(ship)&&!g_ui->u_invincible(cargo),"#230 hallucination/cargo");
    execute(act(43,0,229,0,5));check(!g_ui->u_invincible(ship),"#230 disable");
    execute(act(43,0,229,0,6));check(g_ui->u_invincible(ship),"#230 toggle");

    for(int type:{11,44}){
        setup();for(int owner=0;owner<3;++owner)g_ui->st.players[owner].force=1;
        auto* at=make(U::Terran_Marine,0,home()+xy(312,112));around(at,120);
        execute(act(type,18,int(U::Terran_Firebat),0,2));
        std::vector<unit_t*> all;
        for(int owner=0;owner<3;++owner)for(auto* u:ptr(g_ui->st.player_units[owner]))if(g_ui->unit_is(u,U::Terran_Firebat))all.push_back(u);
        check(all.size()==6,"#232 six units");
        std::sort(all.begin(),all.end(),[](auto* a,auto* b){return g_ui->st.units_container.offset_for(a->index)<g_ui->st.units_container.offset_for(b->index);});
        for(size_t i=0;i<all.size();++i)check(all[i]->owner==int(i%3),"#232 creation order");
    }
}

static xy buildingSite(unit_t* u) {
    const auto half=u->unit_type->placement_size/2;
    for(int y=4;y<int(g_ui->game_st.map_tile_height)-4;++y)
        for(int x=4;x<int(g_ui->game_st.map_tile_width)-4;++x) {
            xy pt=xy(x*32,y*32)+half;
            if(g_ui->xy_length(pt-u->position)>300 && g_ui->can_place_building(u,u->owner,u->unit_type,pt,true,true,true))return pt;
        }
    throw std::runtime_error("no valid building site");
}
static void relocation(){
    setup();auto* d=make(U::Terran_Supply_Depot,0,home()+xy(328,64));auto old=d->position;
    xy target=buildingSite(d);
    g_ui->u_unset_status_flag(d,unit_t::status_flag_completed);moveTo(d,target+xy(5,27));
    check(d->position==old,"#224 unfinished structure moved");
    g_ui->u_set_status_flag(d,unit_t::status_flag_completed);moveTo(d,target+xy(5,27));
    check(d->position==target,"#225 build grid");
    old=d->position;auto* blocker=make(U::Terran_Supply_Depot,1,home()+xy(500,128));
    moveTo(d,blocker->position);check(d->position==old,"#225 obstructed structure moved");
    auto* factory=make(U::Terran_Factory,0,home()+xy(512,256));auto* shop=make(U::Terran_Machine_Shop,0,home()+xy(625,300));
    factory->building.addon=shop;moveTo(factory,buildingSite(factory));
    check(!factory->building.addon&&shop->owner==11,"#226 remote addon");
    auto* m=make(U::Terran_Marine,0,home()+xy(180,64));auto point=buildingSite(d);
    g_ui->set_unit_order(m,g_ui->get_order_type(Orders::Move),m->position+xy(64,0));
    g_ui->queue_order_back(m,g_ui->get_order_type(Orders::Patrol),{m->position+xy(96,0),nullptr});
    old=m->position;moveTo(m,point);check(m->position!=old && m->order_type->id==Orders::Patrol,"#222 queued order");
    // Move a Wraith and a Goliath to a solid/off-map edge. Try exact map cells
    // until stock collision search rejects the ground unit and accepts the flyer.
    setup();auto* mech=make(U::Terran_Goliath,0,home()+xy(220,128));
    auto* air=spawn(U::Terran_Wraith,0,mech->position+xy(45,0));
    g_ui->st.locations[0]={g_ui->square_at(mech->position,100),0};
    xy blocked{};bool found=false;
    for(int x=32;x<int(g_ui->game_st.map_tile_width)*32 && !found;x+=32)
        for(int y=32;y<150 && !found;y+=32) {
            xy p(x,y);
            if(!g_ui->find_unit_placement(mech,p,true,false).first && g_ui->find_unit_placement(air,p,true,false).first){blocked=p;found=true;}
        }
    check(found,"#223 no blocked landing fixture");destination(blocked);auto before=air->position;
    execute(act(39,0,230,2,1));check(air->position==before,"#223 failed-first quota");
}

static void rescues(){
    auto start=[](U type) {
        setup();
        g_ui->st.players[3].controller=player_t::controller_rescue_passive;
        auto* subject=make(type,3,{850,850});
        spawn(U::Terran_Marine,0,subject->position+xy(28,0));
        subject->main_order_timer=0;
        return subject;
    };
    auto* marine=start(U::Terran_Marine);
    g_ui->st.tech_researched[3][TechTypes::Stim_Packs]=true;g_ui->st.upgrade_levels[3][UpgradeTypes::U_238_Shells]=1;
    g_ui->order_RescuePassive(marine);
    check(marine->owner==0 && !g_ui->player_has_researched(0,TechTypes::Stim_Packs) &&
          !g_ui->st.upgrade_levels[0][UpgradeTypes::U_238_Shells],"#251 rescue grants old technology");
    auto* drop=start(U::Terran_Dropship);auto* rider=make(U::Terran_Marine,3,drop->position+xy(128,32));
    g_ui->unit_load_target(drop,rider);g_ui->order_RescuePassive(drop);
    check(drop->owner==0 && rider->owner==3 && g_ui->u_loaded(rider),"#252 single ship stole cargo");
    auto* base=start(U::Terran_Command_Center);auto* addon=make(U::Terran_Machine_Shop,3,home()+xy(320,96));
    auto* halluc=make(U::Terran_Marine,3,home()+xy(300,128));g_ui->u_set_status_flag(halluc,unit_t::status_flag_hallucination);
    auto* academy=make(U::Terran_Academy,3,home()+xy(450,192));auto* barracks=make(U::Terran_Barracks,3,home()+xy(424,320));
    academy->building.researching_type=g_ui->get_tech_type(TechTypes::Stim_Packs);academy->building.upgrade_research_time=99;
    barracks->build_queue.push_back(g_ui->get_unit_type(U::Terran_Marine));const int minerals=g_ui->st.current_minerals[3];
    g_ui->order_RescuePassive(base);
    check(base->owner==0 && addon->owner==0 && halluc->owner==0,"#253 whole base transfer");
    check(academy->owner==0 && academy->building.researching_type && academy->building.upgrade_research_time==99 &&
          barracks->owner==0 && !barracks->build_queue.empty() && g_ui->st.current_minerals[3]==minerals,"#254 research and paid queue");
    addon=start(U::Terran_Machine_Shop);g_ui->order_RescuePassive(addon);check(addon->owner==0,"#253 standalone addon");
    auto* beacon=start(U::Special_Protoss_Beacon);int notes=g_ui->rescue_notifications;g_ui->order_RescuePassive(beacon);
    check(beacon->owner==0 && g_ui->rescue_notifications==notes+1 && g_ui->last_rescue_sound==32+int(g_ui->my_race) &&
          g_ui->rescue_flashes.count(beacon->sprite->index),"#289 beacon flash and sound");
}

static void compatibility(){
    setup();
    auto& g=*g_ui;
    auto* marine=make(U::Terran_Marine,1,{800,800});
    g.st.tech_researched[1][TechTypes::Stim_Packs]=true;
    g.st.upgrade_levels[1][UpgradeTypes::U_238_Shells]=1;
    execute(act(48,1,int(U::Terran_Marine),0,1));
    check(marine->owner==0 && g.player_has_researched(0,TechTypes::Stim_Packs) &&
          g.st.upgrade_levels[0][UpgradeTypes::U_238_Shells]==1,"scenario Give retains its own tech rules");
    const_cast<game_state&>(g.game_st).retail_parity224=false;
    auto* trap=make(U::Special_Floor_Gun_Trap,0,{800,928});around(trap);
    execute(act(42,0,int(U::Special_Floor_Gun_Trap),0,5));
    execute(act(42,0,int(U::Special_Floor_Gun_Trap),0,0));
    check(g.u_disabled(trap),"223 zero opcode playback");
    auto* zealot=make(U::Protoss_Zealot,0,{800,1000});around(zealot);
    execute(act(49,0,int(U::Protoss_Zealot),0x40000000u,1));
    check(zealot->hp==zealot->unit_type->hitpoints,"223 percent playback");
}

static void originalMission(int code,xy point,const char* cd){
    close_game();open_archive(3,cd);openbw_init_campaign(640,480,code);
    unit_t* trap=nullptr;
    for(auto& roster:g_ui->st.player_units)for(auto* u:ptr(roster))if(u->position==point && g_ui->unit_is_trap(u))trap=u;
    check(trap && g_ui->u_disabled(trap),"#219 stock initially disabled target");
    for(const auto& t:g_ui->game_st.triggers)for(const auto& a:t.actions) {
        if(a.type!=42||a.num_n||a.location<1||size_t(a.location)>g_ui->st.locations.size())continue;
        const auto& loc=g_ui->st.locations[a.location-1];
        for(int player=0;player<8;++player) {
            if(g_ui->trigger_find_unit(player,loc,a.group_n,a.extra_n)!=trap)continue;
            execute(a,player);check(!g_ui->u_disabled(trap),"#219 stock map could not enable trap");
            std::cout<<"PASS original mission "<<code<<" at "<<point.x<<","<<point.y<<"\n";return;
        }
    }
    throw std::runtime_error("#219 original toggle not found");
}
int main(int argc,char** argv){try{
    if(argc<2||argc>4)throw std::runtime_error("usage: retail_campaign_triggers224 CORE_MPQ_DIRECTORY [ORIGINAL_CD [GROUP]]");
    std::string p=argv[1];open_archive(0,p+"/StarDat.mpq");open_archive(1,p+"/BrooDat.mpq");open_archive(2,p+"/patch_rt.mpq");
    const std::string part=argc==4?argv[3]:"all";
    if(part=="all"||part=="traps")doodads();
    if(part=="all"||part=="unit")triggerActions();
    if(part=="all"||part=="move")relocation();
    if(part=="all"||part=="rescue")rescues();
    if(part=="all"||part=="compat")compatibility();
    if(argc>=3 && (part=="all"||part=="stock")){originalMission(4,{3104,496},argv[2]);originalMission(105,{2400,2800},argv[2]);}
    close_game();std::cout<<"PASS "<<checks<<" campaign trigger/rescue checks\n";
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<"\n";return 1;}}
