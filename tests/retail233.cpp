// Check construction refusals through the real PC-compatible order branches and local mixer.
#define main other_trigger_fixture_main
#include "native_ums_triggers89.cpp"
#undef main
using O=Orders;

static void clear233() {
    auto& g=*g_campaign;
    for(size_t i=0;i<g.sound_channels.size();++i) {native_sound::stop(i);g.sound_channels[i].playing=false;}
    std::fill(g.last_played_sound.begin(),g.last_played_sound.end(),decltype(g.last_played_sound)::value_type{});
    g.have_last_event=false;g.notice_portrait_until223={};g.alerts.clear();g.notice_dot_until224.clear();
}
static int playing233() {
    for(size_t i=0;i<g_ui->sound_channels.size();++i) {
        auto& c=g_ui->sound_channels[i];
        if(c.playing && native_sound::is_playing(i))return int(c.sound_type->id);
    }
    return -1;
}
static void placement233(bool dump) {
    setup();auto& g=*g_campaign;auto& rules=const_cast<game_state&>(g.game_st);
    for(int t=0;t<228;++t) {
        auto* ut=g.get_unit_type(U(t));
        int f=int(ut->group_flags);
        if(dump)std::cout<<"SITE "<<t<<" "<<f;
        for(int i=0;i<4;i++){
            int sound=g.site_sound233(ut,i>=2,i%2);
            if(dump)std::cout<<" "<<sound;
            check(sound==(i>=2?141:159)+3*(i%2)+(f&1?0:f&4?2:f&2?1:4),"DAT construction response");
        }
        if(dump)std::cout<<"\n";
    }
    auto* factory=make(U::Terran_Factory,0,home()+xy(400,0));
    auto* drone=make(U::Zerg_Drone,0,home()+xy(100,0));
    auto* scv=make(U::Terran_SCV,0,home()+xy(150,0));
    auto* probe=make(U::Protoss_Probe,0,home()+xy(220,0));
    auto* foreign=make(U::Zerg_Drone,1,home()+xy(280,0));
    auto select=[&](unit_t* u){
        g.current_selection_clear();g.current_selection_add(u);g.clear_pending();clear233();
    };
    auto notified=[&](unit_t* u){
        return g.production_portrait()==int(u->unit_type->id) && g.have_last_event &&
               g.last_event_pos==u->sprite->position && g.notice_dot_until224.count(g.get_unit_id(u).raw_value);
    };
    auto silent=[&](){
        return playing233()==-1 && !g.have_last_event && g.production_portrait()==-1 &&
            g.notice_dot_until224.empty() && g.alerts.empty();
    };
    for(auto* u:{scv,probe,drone,factory}) {
        int race=int(g.unit_race(u));
        for(int message=851;message<=862;message++) {
            select(u);if(u==factory)g.pending_addon=g.get_unit_type(U::Terran_Machine_Shop);
            auto seq=g.error_seq;
            g.raise_placement_error(message);
            check(playing233()==159+race && notified(u) && seq+1==g.error_seq && g.error_text==g.stat_name(message),"Preview sound, portrait, dot or message");
            auto expiry=g.notice_portrait_until223;auto serial=g.sound_play_serial;
            g.have_last_event=false;g.notice_dot_until224.clear();g.raise_placement_error(message);
            check(seq+2==g.error_seq && !g.have_last_event && serial==g.sound_play_serial && g.notice_dot_until224.empty() &&
                g.notice_portrait_until223==expiry,"Repeated refusal changed portrait or event position");
        }
        for(int branch=0;branch<4;branch++) {
            auto trigger=[&](){
                if(branch==1)g.on_worker_order_error223(u,0x358);
                else if(branch==3)g.on_landing_interrupted(u);
                else {g.pending_land=branch==2;g.raise_placement_error(855);}
            };
            select(u);auto seq=g.error_seq;trigger();
            check(playing233()==g.site_sound233(u->unit_type,branch>=2,branch&1) && notified(u),"Wrong command stage or race");
            check(g.error_seq==seq+(branch!=3),"Interrupted landing injected text");
            if(branch==2)check(g.error_text==g.stat_name(862),"Landing preview text");
            select(u);seq=g.error_seq;
            auto volume=g.global_volume;g.global_volume=0;trigger();g.global_volume=volume;
            check(silent() && g.error_seq==seq+(branch!=3),"Failed audio left a notification");
            for(int mode=0;mode<2;mode++){
                select(u);seq=g.error_seq;
                g.playback100.active=mode==0;g.spectator=mode==1;trigger();
                g.playback100.active=false;g.spectator=false;
                check(silent() && seq==g.error_seq,"Replay/spectator saw a personal placement warning");
            }
        }
    }
    select(foreign);auto seq=g.error_seq;
    g.raise_placement_error(856);g.on_landing_interrupted(foreign);g.on_worker_order_error223(foreign,0x358);
    check(silent() && seq==g.error_seq,"Foreign construction notice leaked");
    for(int stage:{1,2}){
        auto* u=make(U::Zerg_Drone,0,home()+xy(300,200+stage*100));
        select(u);seq=g.error_seq;
        g.set_unit_order(u,g.get_order_type(O::DroneLand),u->sprite->position);
        u->move_target.pos=u->sprite->position;u->order_state=stage;
        u->build_queue.push_back(g.get_unit_type(U::Zerg_Hatchery));
        g.queue_order_front(u,g.get_order_type(O::DroneBuild),u->sprite->position);
        g.u_set_status_flag(u,unit_t::status_flag_immovable);
        g.order_DroneLand(u);
        check(playing233()==144 && notified(u) && g.error_seq==seq && u->build_queue.empty(),"Interrupted Drone descent");
    }
    for(auto id:{U::Special_Zerg_Flag_Beacon,U::Special_Terran_Flag_Beacon,U::Special_Protoss_Flag_Beacon}){
        auto* beacon=make(id,0,home()+xy(500,500));xy original=beacon->sprite->position;
        for(int reason:{853,855,856}) {
            select(probe);seq=g.error_seq;
            auto location=reason==853 ? xy(-128,-128) : xy(960,960);
            if(reason!=853)for(int y=28;y<=32;y++)for(int x=28;x<=32;x++){
                auto& tile=g.st.tiles[y*g.game_st.map_tile_width+x];
                tile.visible=0;tile.explored=reason==856?1:0;
                tile.flags=(tile.flags&~tile_t::flag_unk4)|tile_t::flag_unbuildable;
            }
            g.set_unit_order(beacon,g.get_order_type(O::CTFCOP2),location);
            g.order_CTFCOPPlace105(beacon);
            check(!beacon->ctf_placed105 && beacon->sprite->position==original,"Refused beacon moved");
            check(playing233()==g.site_sound233(beacon->unit_type,false,false) && notified(beacon) &&
                  seq+1==g.error_seq && g.error_text==g.stat_name(reason),"CTF refusal used wrong source or reason");
        }
    }
    rules.retail_parity233=false;
    select(probe);check(g.placement_error_sound(860)==g.find_sound("PPrErr01"),"Changed legacy prediction");
    rules.retail_parity233=true;
    clear233();
}
static void ready233(bool dump){
    setup();auto& g=*g_campaign;
    auto* source=make(U::Terran_Marine,0,home()+xy(100,100));
    auto* original=source->unit_type;
    g.poll_events();
    auto flags=g.sound_flags223;
    for(int id=0;id<106;id++){
        auto* ut=g.get_unit_type(U(id));source->unit_type=ut;
        if(dump)std::cout<<"READY "<<id<<" "<<ut->ready_sound;
        for(int mode=0;mode<5;mode++){
            clear233();
            g.sound_flags223=mode==1 ? 0 : 7;
            g.campaign_speech_muted=mode==2;
            g.playback100.active=mode==3;
            g.spectator=mode==4;
            int before=g.ready_notifications;
            g.on_morph_ready225(source);
            const bool event=(mode<=1 && id!=73 && id!=85);
            if(dump)std::cout<<" "<<(g.have_last_event?g.last_ready_sound:-1);
            check(g.have_last_event==event && g.ready_notifications-before==int(event),"Suppressed or spurious ready notification");
            if(event)check(g.last_ready_sound==ut->ready_sound && g.production_portrait()==id,"Production identity or missing silent completion");
            if(!event || mode==1 || ut->ready_sound==0)check(playing233()==-1,"Disabled or absent ready clip played");
        }
        if(dump)std::cout<<"\n";
    }
    source->unit_type=original;g.sound_flags223=flags;
    g.campaign_speech_muted=g.playback100.active=g.spectator=false;
    g.on_trigger_create224(source);
    // Exercise the real final training tick. An intervening trigger can remove,
    // transfer or hide the result before the next UI polling pass.
    for(U id:{U::Terran_Marine,U::Terran_Siege_Tank_Tank_Mode,U::Protoss_Probe,U::Protoss_Archon,U::Protoss_Dark_Archon}) {
        clear233();auto count=g.ready_notifications;
        xy pos=home()+xy(0,300);
        auto* ut=g.get_unit_type(id);unit_t* u=nullptr;
        if(id==U::Protoss_Archon || id==U::Protoss_Dark_Archon){
            u=make(id,0,pos);
            g.set_unit_order(u,g.get_order_type(O::CompletingArchonSummon),u->position);
            u->order_state=1;u->order_signal&=~4;g.order_CompletingArchonSummon(u);
            check(!g.have_last_event,"Fusion voice before the animation signal");
            u->order_signal|=4;
            g.order_CompletingArchonSummon(u);
        } else {
            u=g.create_unit(ut,source->position,0);
            check(u!=nullptr,"Training fixture");
            u->remaining_build_time=1;
            check(g.resume_building_unit(u,true) && !g.u_completed(u) && !g.have_last_event,"Premature training notice");
            check(g.resume_building_unit(u,true) && g.u_completed(u),"Training failed");
        }
        check(g.ready_notifications==count+1 && g.last_ready_type==int(id) && g.have_last_event &&
              g.last_event_pos==u->sprite->position && g.production_portrait()==int(id),"Lost immediate completion");
        if(ut->ready_sound>0)check(playing233()==ut->ready_sound,"Incorrect trained voice");
        g.poll_events();
        check(g.ready_notifications==count+1,"Training repeated at next UI poll");
    }
    clear233();
}
static void aim233(bool dump) {
    setup();auto& g=*g_campaign;auto& rules=const_cast<game_state&>(g.game_st);
    unit_t hull{},turret{},target{};sprite_t body{},gun{},enemy{};
    hull.sprite=&body;turret.sprite=&gun;target.sprite=&enemy;
    hull.owner=turret.owner=0;target.owner=1;
    for(auto* obj:{&hull,&turret,&target}) {
        obj->status_flags=0;obj->subunit=nullptr;obj->movement_flags=0;
        obj->flingy_movement_type=0;obj->next_speed=0_fp8;
        obj->next_velocity_direction=0_dir;obj->heading=0_dir;
    }
    auto center=xy(1400,1400);
    body.position=gun.position=center;
    for(int t=0;t<228;t++) {
        auto* ut=g.get_unit_type(U(t));auto d=ut->dimensions;
        if(dump)std::cout<<"TYPE "<<t<<" "<<ut->flags<<" "<<int(WeaponTypes(ut->ground_weapon))<<" "<<int(WeaponTypes(ut->air_weapon))
            <<" "<<d.from.x<<" "<<d.from.y<<" "<<d.to.x<<" "<<d.to.y<<"\n";
    }
    for(int wp=0;wp<=130;wp++) {
        auto* w=wp==130 ? nullptr : g.get_weapon_type(WeaponTypes(wp));
        int limit=w?int(w->attack_angle.raw_value):0;
        if(dump && w)std::cout<<"WEAPON "<<wp<<" "<<limit<<" "<<w->min_range<<" "<<w->max_range<<"\n";
        for(int t:{0,103}){
            hull.unit_type=g.get_unit_type(U(t));
            for(xy v:{xy(0,0),xy(0,1),xy(0,-1),xy(2,-1),xy(-7,-9),xy(-5,1),xy(13,17),xy(256,1),xy(-1,256),xy(1,0),xy(-1,0)}) {
                int dir=g.direction_index(g.xy_direction(v));
                for(int off:{0,1,-1,limit,-limit,limit+1,-limit-1,127,128,129}) {
                    int initial=(dir+off)&255;
                    hull.heading=direction_t::from_raw(initial);
                    bool ok=g.unit_target_in_attack_angle(&hull,center+v,w);
                    int after=g.direction_index(hull.heading);
                    if(dump)std::cout<<"ANGLE "<<wp<<" "<<t<<" "<<v.x<<" "<<v.y<<" "<<initial<<" "<<ok<<" "<<after<<"\n";
                    check(after==(t==103?dir:initial),"Lost facing side effect");
                    check(ok==(t==103 || std::min(off&255,(-off)&255)<=limit),"Incorrect firing arc");
                }
            }
        }
    }
    flingy_type_t movement{};hull.flingy_type=turret.flingy_type=&movement;
    target.unit_type=g.get_unit_type(U::Terran_Marine);
    for(int t=0;t<228;t++) {
        hull.unit_type=g.get_unit_type(U(t));if(g.ut_turret(&hull))continue;
        const unit_type_t* gunType=hull.unit_type->turret_unit_type;
        hull.subunit=gunType && g.ut_turret(gunType)?&turret:nullptr;
        turret.unit_type=gunType;turret.subunit=&hull;
        gun.position=body.position+xy(7,5);
        auto* attacker=g.unit_attacking_unit(&hull);
        g.u_set_status_flag(&hull,unit_t::status_flag_burrowed,t==103);
        for(bool air:{false,true}){
            g.u_set_status_flag(&target,unit_t::status_flag_flying,air);
            auto* w=g.unit_target_weapon(&hull,&target);if(!w)continue;
            auto bounds=hull.unit_type->dimensions;
            int r=g.weapon_max_range(&hull,w);
            for(int mode=0;mode<8;++mode) {
                enemy.visibility_flags=mode==7?0:1;
                hull.movement_flags=mode==0||mode==2?0:2;
                turret.movement_flags=mode==2?2:0;
                hull.next_speed=turret.next_speed=fp8::integer(4);
                hull.flingy_acceleration=turret.flingy_acceleration=fp8::from_raw(64);
                hull.next_velocity_direction=turret.next_velocity_direction=0_dir;
                target.movement_flags=mode>=3 && mode<=6?2:0;
                int angle=mode==3?32:mode==4?33:mode==5?224:mode==6?223:0;
                target.next_velocity_direction=direction_t::from_raw(angle);
                int extra=g.unit_target_movement_range(attacker,&target);
                for(int d:{w->min_range,w->min_range+1,r-1,r,r+1,r+7,r+31,r+32,r+33}) {
                    int gap=bounds.to.x+target.unit_type->dimensions.from.x+1+d;
                    enemy.position=center+xy(gap,0);
                    for(unit_t* a:{&hull,attacker}){
                        rules.retail_parity233=false;
                        int old=g.unit_target_in_weapon_movement_range(a,&target)+2*g.unit_target_out_of_max_range(a,&target);
                        rules.retail_parity233=true;
                        bool in=g.unit_target_in_weapon_movement_range(a,&target);
                        bool out=g.unit_target_out_of_max_range(a,&target);
                        if(dump)std::cout<<"RANGE "<<t<<" "<<int(attacker->unit_type->id)<<" "<<int(a!=&hull)<<" "<<air<<" "<<mode<<" "<<angle
                            <<" "<<gap<<" "<<old<<" "<<(in+2*out)<<"\n";
                        check(out==(!enemy.visibility_flags || d>r+extra),"Range used the wrong movement or collision source");
                        check(in==(!out && (!w->min_range || d>w->min_range)),"Wrong firing bound");
                        if(!hull.subunit)break;
                    }
                }
            }
        }
    }
}
static void acquisition233() {
    setup();auto& g=*g_campaign;
    auto* lurker=make(U::Zerg_Lurker,0,home()+xy(180,180));
    auto* foe=make(U::Terran_Marine,1,lurker->sprite->position+xy(80,0));
    auto* air=make(U::Terran_Wraith,1,lurker->sprite->position+xy(64,32));
    auto* dev=make(U::Zerg_Devourer,0,lurker->sprite->position+xy(-20,-56));
    g.st.alliances[0][1]=0;
    foe->sprite->visibility_flags=air->sprite->visibility_flags=1;
    g.u_set_status_flag(lurker,unit_t::status_flag_burrowed);
    for(auto* actor:{lurker,dev})g.u_unset_status_flag(actor,unit_t::status_flag_can_turn);
    lurker->heading=-128_dir;
    check(g.find_acquire_target(lurker)==foe && lurker->heading==g.units_direction(lurker,foe),"Lurker failed to turn to target");
    auto heading=g.units_direction(dev,air);
    dev->heading=heading+1_dir;
    check(!g.find_acquire_target(dev),"Fixed air attack outside zero arc");
    dev->heading=heading;
    check(g.find_acquire_target(dev)==air,"Fixed air attack on bearing");
}
int main(int argc,char** argv)try{
    std::string p=argv[1];
    open_archive(0,p+"/StarDat.mpq");open_archive(1,p+"/BrooDat.mpq");open_archive(2,p+"/patch_rt.mpq");
    placement233(argc>2);ready233(argc>2);aim233(argc>2);acquisition233();
    if(argc==2)std::cout<<"PASS "<<checks<<" production, placement and targeting checks\n";
    return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<"\n";return 1;}
