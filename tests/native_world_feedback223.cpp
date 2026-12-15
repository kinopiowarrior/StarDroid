// Normal game entry points with stock DAT/TBL inputs supplied by the caller.
#define main trigger_fixture_main
#include "native_ums_triggers89.cpp"
#undef main

static void rescue_cases() {
    for (int mode=0;mode<6;++mode) {
        setup();
        auto& ui=*g_campaign;
        ui.st.players[1].controller=player_t::controller_rescue_passive;
        auto* rescued=make(mode==3||mode==4?U::Terran_Marine:U::Terran_Command_Center,1,{1250,900});
        auto* distant=make(U::Terran_Vulture,1,{450,1550});
        auto* visitor=make(mode==3?U::Protoss_Pylon:U::Terran_Marine,0,{1550,1550});
        if(mode!=5)ui.move_unit(visitor,rescued->position+xy(32,0));
        if(mode==1)ui.u_unset_status_flag(rescued,unit_t::status_flag_completed);
        if(mode==2)ui.u_unset_status_flag(rescued,unit_t::status_flag_grounded_building);
        if(mode==3)ui.u_unset_status_flag(visitor,unit_t::status_flag_completed);
        rescued->main_order_timer=0;
        ui.order_RescuePassive(rescued);
        check(rescued->owner==(mode==5?1:0),"Visitor rescue eligibility");
        check(distant->owner==(mode==0?0:1),"Rescue spread from ineligible depot");
        check(ui.rescue_flashes.size()==size_t(mode!=5),"Only visited unit flashes");
        if(mode==5)check(rescued->main_order_timer==1,"Rescue rescan timer");
        else {
            check(ui.last_rescue_sound==32+int(ui.my_race),"Rescuer race sound");
            ui.st.current_frame+=45;
            check(!ui.selection_flash_unit(rescued->sprite),"Expired rescue ring");
        }
    }
}

static void trigger_and_alert_cases() {
    setup();
    auto& ui=*g_campaign;
    auto* marine=make(U::Terran_Marine,0,{1400,900});
    for(int spell=0;spell<4;++spell) {
        ui.u_unset_status_flag(marine,unit_t::status_flag_disabled);
        ui.u_unset_status_flag(marine,unit_t::status_flag_cloaked);
        ui.u_unset_status_flag(marine,unit_t::status_flag_requires_detector);
        marine->lockdown_timer=spell==1?24:0;
        marine->stasis_timer=spell==2?24:0;
        marine->maelstrom_timer=spell==3?24:0;
        ui.set_doodad_state(marine,false);
        check(ui.u_disabled(marine)==(spell==0),"Doodad temporary disable");
        check(ui.u_cloaked(marine)==(spell==0),"Doodad cloak");
        check(ui.u_requires_detector(marine)==(spell==0),"Doodad detection");
    }
    for(auto id:{U::Special_Pit_Door,U::Special_Right_Pit_Door,U::Special_Upper_Level_Door,U::Special_Right_Upper_Level_Door}) {
        auto* door=make(id,1,{900,1050});
        ui.u_unset_status_flag(door,unit_t::status_flag_disabled);
        ui.u_unset_status_flag(door,unit_t::status_flag_no_collide);
        ui.set_doodad_state(door,false);
        check(door->sprite->elevation_level==1 && !ui.u_no_collide(door),"Opening door start");
        door->order_signal|=1;ui.execute_main_order(door);
        check(ui.u_no_collide(door),"Opening door end");
        ui.set_doodad_state(door,true);
        check(ui.u_no_collide(door) && door->sprite->elevation_level==door->unit_type->elevation_level,"Closing door start");
        door->order_signal|=1;ui.execute_main_order(door);
        check(!ui.u_no_collide(door),"Closing door end");
    }
    for(int type:{203,209,210,211,212,213}) {
        auto* trap=make(U(type),1,{890,1150});
        ui.set_unit_order(trap,ui.get_order_type(Orders::HiddenGun));
        trap->order_state=trap->main_order_timer=0;
        ui.order_HiddenGun(trap);
        check(trap->order_state==1 && trap->main_order_timer==0 && ui.u_cloaked(trap),"Hidden trap must spend one update initializing");
    }
    ui.alerts.clear();ui.have_last_event=true;ui.last_event_pos={92,68};
    for(int i=0;i<35;++i)execute(act(28));
    check(ui.alerts.size()==16 && ui.last_event_pos==xy(92,68),"Map ping capacity and event position");
    retail_lan200::bytes_t cmd={5,0,88,32,1,32,1};
    for(int a=0;a<2;++a)for(int b=0;b<2;++b) {
        ui.st.alliances[1][0]=a;ui.st.alliances[0][1]=b;ui.alerts.clear();
        retail_lan200::dispatch(1,cmd);
        check(ui.alerts.size()==size_t(a),"Directional LAN alliance");
        if(a)check(ui.alerts.front().kind==2,"Allied ping palette");
    }
    ui.alerts.clear();
    for(int i=0;i<35;++i)retail_lan200::dispatch(0,cmd);
    check(ui.alerts.size()==16 && ui.alerts.front().kind==0,"Own LAN ping capacity and palette");
    ui.alerts.clear();ui.resize(640,480);ui.screen_pos=marine->position-xy(160,96);
    ui.add_alert(marine);
    check(ui.alerts.empty() && ui.last_event_pos==xy(92,68) && !ui.minimap_blinks223.empty(),"Onscreen attack dot without sweep");
    ui.screen_pos={0,0};ui.alert_cooldown=0;ui.add_alert(marine);
    check(ui.alerts.size()==1 && ui.last_event_pos==marine->position,"Offscreen attack sweep");
    xy event=marine->position;
    ui.move_sprite(marine->sprite,event+xy(144,96));
    std::array<uint8_t,128*128> pixels{};ui.draw_minimap_pixels(pixels.data(),128,ui.get_minimap_bitmap_area(),false);
    check(ui.alerts.front().pos==event,"Stationary sweep on moving unit");
    // Render identical terrain and one sweep at different offsets within a single map tile.
    ui.minimap_blinks223.clear();
    auto ping_pixels=[&](xy position) {
        ui.alerts.clear();ui.add_minimap_sweep223(position,0);
        // Compare at animation frame 13, after the sweep converges. Each update is 100 ms.
        ui.alerts.front().ttl=ui.ALERT_TTL-13;
        std::array<uint8_t,128*128> bitmap{};
        ui.draw_minimap_pixels(bitmap.data(),128,ui.get_minimap_bitmap_area(),false);
        return bitmap;
    };
    const auto tile=ping_pixels({1024,1024});
    check(tile==ping_pixels({1040,1024}),"The same tile must draw the same ping");
    check(tile!=ping_pixels({1056,1024}),"Neighboring tile must move the ping");
    for(int size:{64,96,128,192,256}) {
        auto& game=const_cast<game_state&>(ui.game_st);
        game.map_tile_width=game.map_tile_height=size;
        int expected=size==96||size==192?96:128;
        check(ui.minimap_dimensions()==xy(expected,expected),"Retail minimap scale");
    }
}

static void carrier_cases() {
    setup();auto& ui=*g_campaign;
    auto* worker=make(U::Terran_SCV,0,{980,1080});
    for(int id:{128,129,215,216,217,218,219,220,221,222,223,224,225,226,227}) {
        if(id==int(U::Powerup_Flag))continue;
        auto* item=make(U(id),1,{1450,1250});
        ui.move_unit(item,worker->position);
        ui.order_campaign_powerup(item);
        check(worker->worker.powerup==item && ui.us_hidden(item) && item->order_type->id==Orders::Nothing,"Hidden carried order");
        uint32_t ptr=0;
        check(ui.eud95_read_unit_dword(ui.eud95_unit_pointer(item)+0xd4,ptr)
            && ptr==ui.eud95_unit_pointer(worker),"Map-readable carrier pointer");
        check(ui.ctf_validate105(),"Powerup link validator");
        if(id==218) {
            auto wid=ui.get_unit_id(worker),iid=ui.get_unit_id(item);
            auto snapshot=save_game();
            ui.drop_carried_items(worker);
            restore_game(snapshot);
            worker=ui.get_unit(wid);item=ui.get_unit(iid);
            check(worker && item && item->ctf_carrier105==worker && worker->worker.powerup==item,"Carried mission item save round-trip");
        }
        ui.drop_carried_items(worker);
        check(!ui.us_hidden(item) && !item->ctf_carrier105 && !worker->worker.powerup,"Dropped mission item");
        ui.move_unit(item,{1320,1280});
    }
}

static void casting_cases() {
    setup();auto& ui=*g_campaign;
    auto* cc=make(U::Terran_Command_Center,1,{1080,1440});
    auto* queen=make(U::Zerg_Queen,0,{800,1100});
    ui.set_unit_order(queen,ui.get_order_type(Orders::CastInfestation),cc);
    cc->hp=fp8::integer(750);int prior=ui.error_seq;
    ui.order_CastInfestation(queen);
    check(ui.error_seq==prior+1 && ui.error_text==ui.stat_name(0x365),"Queen half-HP failure feedback");
    cc->hp=fp8::integer(749);ui.set_unit_order(queen,ui.get_order_type(Orders::CastInfestation),cc);
    ui.order_CastInfestation(queen);
    check(queen->order_state==1 && ui.error_seq==prior+1,"Valid infestation");
    for(auto type:{U::Protoss_Arbiter,U::Terran_Comsat_Station}) {
        auto* caster=make(type,0,{1000,1300});caster->energy=0_fp8;
        prior=ui.error_seq;
        if(type==U::Protoss_Arbiter)ui.order_CastRecall(caster);else ui.order_CastScannerSweep(caster);
        check(ui.error_seq==prior+1 && ui.error_text==ui.err_message(ui.E_ENERGY,caster->unit_type),"Missing race-specific execution warning");
    }
    auto* templar=make(U::Protoss_High_Templar,0,{1100,1350});
    auto* archon=make(U::Protoss_Dark_Archon,0,{950,950});
    auto* vessel=make(U::Terran_Science_Vessel,0,{1100,1200});
    auto* enemy=make(U::Terran_Ghost,1,{700,950});
    ui.st.alliances[0][1]=ui.st.alliances[1][0]=0;
    for(auto order:{Orders::CastHallucination,Orders::CastFeedback,Orders::CastMindControl,Orders::CastDefensiveMatrix}) {
        auto* source=order==Orders::CastHallucination?templar:order==Orders::CastDefensiveMatrix?vessel:archon;
        auto* target=source==archon?enemy:queen;
        // Start from a caster whose birth animation and prior orders have finished.
        while(!source->order_queue.empty())ui.remove_queued_order(source,&source->order_queue.front());
        ui.u_unset_status_flag(source,unit_t::status_flag_order_not_interruptible);
        ui.u_unset_status_flag(source,unit_t::status_flag_iscript_nobrk);
        ui.set_unit_order(source,ui.get_order_type(order),target);
        source->energy=fp8::integer(0);source->order_process_timer=0;prior=ui.error_seq;
        const bool valid=ui.spell_order_valid(source);
        const bool target_ok=source->order_target.unit==target;
        ui.execute_main_order(source);
        if(ui.error_seq!=prior+1 || ui.error_text!=ui.err_message(ui.E_ENERGY,source->unit_type)) {
            std::cerr<<"order="<<int(order)<<" after="<<int(source->order_type->id)<<" seq="<<ui.error_seq<<" prev="<<prior
                     <<" target="<<target_ok<<" valid="<<valid<<" active="<<!ui.unit_is_disabled(source)<<" text="<<ui.error_text.c_str()
                     <<" expected="<<ui.err_message(ui.E_ENERGY,source->unit_type)<<"\n";
            throw std::runtime_error("Shared spell execution-time feedback");
        }
        ++checks;
    }
}

static void computer_order_cases() {
    setup();auto& ui=*g_campaign;ui.st.players[1].controller=player_t::controller_computer_game;ui.towns[1].active=true;
    auto* ghost=make(U::Terran_Ghost,1,{512,640});
    ui.st.tech_researched[1][TechTypes::Personnel_Cloaking]=1;
    for(auto distance:{900,500}) {
        ghost->energy=fp8::integer(150);
        ui.set_unit_order(ghost,ui.get_order_type(Orders::CastNuclearStrike),ghost->position+xy(distance,0));
        ui.order_CastNuclearStrike(ghost);
        check(ghost->energy==(distance==500?fp8::integer(125):fp8::integer(150)),"AI Ghost approaching strike");
    }
    auto* silo=make(U::Terran_Nuclear_Silo,1,{1024,1152});
    auto* missile=make(U::Terran_Nuclear_Missile,1,{1100,1220});
    ui.set_unit_order(silo,ui.get_order_type(Orders::NukeTrain));silo->building.silo.nuke=missile;silo->order_state=1;
    ui.order_NukeTrain(silo);
    check(silo->building.silo.ready && silo->order_type->id==Orders::ComputerAI,"AI silo idle order");
    for(int heading:{255,0,1,2}) {
        auto* g=make(U::Terran_Ghost,0,{750,850});
        auto* s=make(U::Terran_Nuclear_Silo,0,{1350,1150});
        auto* n=make(U::Terran_Nuclear_Missile,0,{1200,1300});
        s->building.silo.nuke=n;s->building.silo.ready=true;
        ui.set_unit_order(g,ui.get_order_type(Orders::CastNuclearStrike),g->position+xy(0,-100));
        ui.set_unit_heading(g,direction_t::from_raw(heading));ui.order_CastNuclearStrike(g);
        check(bool(g->connected_unit)==(heading==0||heading==1),"North-facing nuclear launch boundary");
        s->building.silo.ready=false;
    }
    auto* colony=make(U::Zerg_Creep_Colony,1,{1100,1100});
    ui.order_InitCreepGrowth(colony);
    check(colony->order_type->id==Orders::ComputerAI && colony->secondary_order_type->id==Orders::SpreadCreep,"AI Creep Colony idle order");
    auto origin=ui.get_region_at(ghost->position)->index;
    const auto& regions=ui.game_st.regions.regions;
    for(const auto& r:regions) {
        if(r.index==origin || r.index==0)continue;
        xy pos=ui.ai_region_center112(r.index);
        if(pos.x<32 || pos.y<32)continue;
        auto* worker=make(U::Terran_SCV,1,pos);
        ui.move_unit(worker,pos);
        if(ui.get_region_at(worker->position)->index!=r.index)continue;
        ui.ai_region112(1,r.index).state=4;
        ui.set_unit_order(ghost,ui.get_order_type(Orders::NukeTrack));ghost->order_state=6;ghost->connected_unit=nullptr;
        ui.order_NukeTrack(ghost);
        check(ghost->order_type->id==Orders::Move && ghost->order_target.pos==pos,"AI Ghost returns to occupied home region");
        return;
    }
    throw std::runtime_error("No suitable home region in fixture");
}
int main(int argc,char**argv) {
    try {
        check(argc==2,"Expected directory with stock archives");
        const std::string dir=argv[1];
        open_archive(0,dir+"/StarDat.mpq");open_archive(1,dir+"/BrooDat.mpq");open_archive(2,dir+"/patch_rt.mpq");
        rescue_cases();trigger_and_alert_cases();carrier_cases();casting_cases();computer_order_cases();
        std::cout<<"PASS "<<checks<<" world, feedback and save checks\n";
        return 0;
    } catch(const std::exception& e) { std::cerr<<e.what()<<'\n';return 1; }
}
