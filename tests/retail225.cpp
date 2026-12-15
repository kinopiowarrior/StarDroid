// Command packets, indexed artwork and the replay viewer using supplied stock game data.
#define main other_trigger_fixture_main
#include "native_ums_triggers89.cpp"
#undef main

static void choose(std::initializer_list<unit_t*> units) {
    g_ui->current_selection_clear();
    for (auto* u : units) g_ui->current_selection_add(u);
    g_ui->outgoing.clear();
    g_ui->rescue_flashes.clear();
    g_ui->fog_flashes223.clear();
    g_ui->marker_start = -1;
}
static std::vector<uint8_t> last_packet() {
    const auto& bytes=g_ui->outgoing;
    std::vector<uint8_t> packet;
    for (size_t i=0;i<bytes.size();) {
        check(i+2<=bytes.size(),"Short command header");
        size_t n=bytes[i]+256*bytes[i+1]; i+=2;
        check(i+n<=bytes.size(),"Short command");
        packet.assign(bytes.begin()+i,bytes.begin()+i+n); i+=n;
    }
    return packet;
}
static campaign_ai::thread script224(int owner,std::initializer_list<uint8_t> code,xy pos={},bool town=true, int radius=1) {
    auto& g=*g_campaign;
    auto& file=g.scripts[0];file={uint8_t(code.size()+5),0,0,0};
    file.insert(file.end(),code.begin(),code.end());file.push_back(36);
    campaign_ai::thread t;t.owner=owner;t.pc=4;t.pos=pos;t.script_area197=g.square_at(pos,radius);t.has_town197=town;
    g.ai_run(t);check(g.ai_error.empty(),g.ai_error.c_str());
    return t;
}

using O=Orders;
using T=TechTypes;
static void cursors() {
    setup();auto& g=*g_campaign;
    auto* m=make(U::Terran_Marine,0,{640,800});
    auto* enemy=make(U::Terran_Marine,1,{890,810});
    auto* v=make(U::Terran_Vulture,1,{1010,810});
    auto* ghost=make(U::Terran_Ghost,0,{670,930});
    auto* bunker=make(U::Terran_Bunker,1,{1190,840});
    auto click=[&](unit_t* actor,play_ui::targ_t mode,unit_t* target){
        choose({actor});g.start_target(mode);
        if(target)target->sprite->visibility_flags=1;
        g.issue_target(target?target->position:xy(370,210),!target);
        return last_packet();
    };
    auto order=[](auto p,int n,bool live){return live ? p.size()==13&&p[0]==204&&p[11]==n&&(p[5]||p[6]||p[7]||p[8]) : p.size()==11&&p[0]==21&&p[9]==n&&!p[5]&&!p[6];};
    check(order(click(m,g.T_PATROL,enemy),152,true)&&!g.rescue_flashes.empty(),"308 patrol id");
    check(order(click(m,g.T_PATROL,nullptr),152,false),"308 patrol ground");
    check(order(click(m,g.T_ATTACK,nullptr),14,false),"309 blank ground");
    g.fog_player=0;
    for(auto& t:g.st.tiles){t.explored&=~1;t.visible|=1;}
    bunker->sprite->visibility_flags=1;g.snapshot_fog_sprite(bunker->sprite,bunker);bunker->sprite->visibility_flags=0;
    choose({m});g.start_target(g.T_ATTACK);g.issue_target(bunker->position);auto pkt=last_packet();
    check(order(pkt,9,false)&&pkt[7]==125,"309 remembered bunker");
    g.fog_player=-1;
    auto cast=[&](unit_t* u,T tech,O o,bool unit,int energy,unit_t* target){
        g.st.tech_researched[0][tech]=true;g.st.game->tech_available[0][tech]=true;
        g.pending_spell_order=o;g.pending_spell_unit=unit;u->energy=fp8::integer(energy);
        return click(u,g.T_SPELL,target);
    };
    check(cast(ghost,T::Lockdown,O::CastLockdown,true,150,enemy).empty() && g.error_text==g.stat_name(880),"310 invalid lockdown");
    check(order(cast(ghost,T::Lockdown,O::CastLockdown,true,150,v),115,true),"310 valid lockdown");
    check(cast(ghost,T::Lockdown,O::CastLockdown,true,25,v).empty() && g.error_text==g.stat_name(864),"311 energy");
    check(cast(ghost,T::Lockdown,O::CastLockdown,true,25,enemy).empty() && g.error_text==g.stat_name(880),"310 before energy");
    auto* gas=make(U::Resource_Vespene_Geyser,11,{1580,1660});
    auto* z=make(U::Zerg_Zergling,1,{1540,1180});
    for(auto type:{U::Terran_SCV,U::Zerg_Drone,U::Protoss_Probe}){
        auto* worker=make(type,0,{890,970});
        check(click(worker,g.T_GATHER,enemy).empty()&&g.error_text==g.stat_name(891),"312 reject gather");
        check(order(click(worker,g.T_GATHER,nullptr),6,false),"312 move");
        const int msg=type==U::Terran_SCV?893:type==U::Zerg_Drone?892:894;
        check(click(worker,g.T_GATHER,gas).empty()&&g.error_text==g.stat_name(msg),"312 raw geyser");
        if(type!=U::Terran_SCV)continue;
        check(click(worker,g.T_REPAIR,enemy).empty()&&g.error_text==g.stat_name(882),"313 reject repair");
        check(click(worker,g.T_REPAIR,z).empty()&&g.error_text==g.stat_name(883),"313 other race");
        check(order(click(worker,g.T_REPAIR,nullptr),6,false),"313 move");
        v->hp=fp8::integer(42);
        check(order(click(worker,g.T_REPAIR,v),34,true),"313 mechanical");
    }
    for(int which=0;which<2;++which) {
        auto* caster=make(which?U::Zerg_Defiler:U::Protoss_High_Templar,0,{1200,1200});
        auto tech=which?T::Plague:T::Psionic_Storm;
        auto o=which?O::CastPlague:O::CastPsionicStorm;
        check(order(cast(caster,tech,o,false,200,enemy),int(o),true),"314 moving target");
        check(order(cast(caster,tech,o,false,200,nullptr),int(o),false),"314 ground");
    }
    std::cout<<"PASS #308-314 cursor packets, costs and target checks\n";
}
static void combat() {
    setup();auto& g=*g_campaign;
    g.st.players[2].controller=player_t::controller_computer_game;g.st.alliances[2][0]=0;
    auto* shooter=make(U::Terran_Marine,0,{860,600});
    auto* w=g.get_weapon_type(WeaponTypes::Gauss_Rifle);
    auto miss=[&](unit_t* target){
        bullet_t b{};b.weapon_type=w;b.bullet_target=target;b.bullet_owner_unit=shooter;b.hit_flags=1;
        g.bullet_hit(&b);
    };
    for(int id:{21,16,20,82,8,1}){
        auto* victim=make(U(id),2,{990,600});victim->energy=fp8::integer(70);
        g.st.tech_researched[2][T::Personnel_Cloaking]=g.st.tech_researched[2][T::Cloaking_Field]=true;
        bool assigned=g.has_order_ai223(victim);miss(victim);
        check(bool(victim->auto_target_unit)==assigned,"305 AI miss response");
        if(!assigned)check(victim->energy==fp8::integer(70),"305 hero energy");
    }
    g.towns[2].active=true;g.base_defence_enabled=true;
    make(U::Terran_Supply_Depot,2,{1140,1300});
    auto* worker=make(U::Terran_SCV,2,{1190,1200});
    auto* ic=make(U::Protoss_Interceptor,0,{1300,1200});
    auto* carrier=make(U::Protoss_Carrier,0,{1530,1200});
    ic->fighter.parent=carrier;g.defence_alerts[2]={};
    g.on_unit_damage(worker,ic,true);
    check(g.defence_alerts[2].source==g.get_unit_id(carrier),"306 Carrier dispatch");ic->fighter.parent=nullptr;
    auto* guard=make(U::Terran_Marine,2,{925,920});
    auto* distant=make(U::Terran_Marine,0,{1500,920});
    campaign_ai::resource_guard97 post;post.type=0;post.unit=g.get_unit_id(guard);post.home={400,400};
    g.resource_guards97[2].push_back(post);g.set_unit_order(guard,g.get_order_type(O::AttackUnit),distant);
    g.order_AttackUnit(guard);check(guard->order_type->id==O::ComputerReturn&&guard->order_target.pos==post.home,"307 return");
    for(int mode=0;mode<6;++mode) {
        auto* b=make(U::Terran_Barracks,2,{660,1310});
        g.u_unset_status_flag(b,unit_t::status_flag_completed);
        b->hp=fp8::integer(mode==0?251:mode==1?250:249);
        if(mode==1||mode==2)miss(b);
        else if(mode==3)g.hallucinated_weapon_hit(w,b,{},shooter);
        else if(mode==4)g.plague(b->position,shooter);
        else {
            g.st.alliances[2][0]=mode==5;
            g.weapon_deal_damage(w,fp8::integer(6),1,b,{},shooter,0);
        }
        check(g.unit_dying(b)==(mode>=2),"315-316 pre-hit cancellation boundary");
    }
    std::cout<<"PASS #305-307,315-316 AI reaction and pre-hit controls\n";
}
static void orders() {
    setup();auto& g=*g_campaign;
    int p=2;g.st.players[p].controller=player_t::controller_computer_game;
    auto& plan=g.region_policy112s[p];auto& town=g.towns[p];auto& r=g.ai_region112(p,2);
    g.ai_clock=8000;
    for(int phase=0;phase<2;++phase)for(int state=0;state<10;++state) {
        plan.attack_phase=phase;r.state=state;g.st.current_minerals[p]=0;
        script224(p,{99,82});
        bool block=state==1||state==2||state==8||state==9;
        check(g.st.current_minerals[p]==(block?0:2000),"322 region wait");
    }
    plan.attack_phase=1;plan.started=6400;script224(p,{100});check(plan.started==5200,"323 existing attack");
    for(uint8_t mode:{0,1}){
        plan.attack_phase=1;plan.started=6400;plan.target_region=2;r.state=8;
        script224(p,{31,mode});
        check(!plan.attack_phase&&r.state==0&&plan.target_region<0&&plan.started==5200,"319 attack reservation");
    }
    auto* enemy=make(U::Terran_Marine,1,{980,740});g.st.alliances[p][1]=0;
    auto* engaged=make(U::Terran_Marine,p,enemy->position+xy(64,0));enemy->sprite->visibility_flags=255;
    g.set_unit_order(engaged,g.get_order_type(O::AttackUnit),enemy);engaged->order_state=1;
    g.ai_random_suicide(p);
    check(engaged->order_state==1&&engaged->order_target.unit==enemy,"320 in-range fight");
    town.wave[0]=1;check(g.ai_rush112(p,{500,500},0)&&town.wave[0],"321 no hostile base");
    g.st.game->resource_area_positions208={{1776,192}};auto& guards=g.resource_guards97[p];
    for(uint8_t type:{7,41,64}) {
        guards.clear();g.st.current_minerals[p]=0;script224(p,{63,type,0,82});
        check(g.st.current_minerals[p]==2000 && guards.size()==1&&guards[0].home==xy(1776,192),"324/326 worker on exhausted area");
    }
    guards.clear();g.watched_areas224[1]=true;script224(p,{63,0,0});check(guards.empty(),"325 reserved area");
    auto center=g.ai_region_center112(2);r.flags=g.valued_area222|g.guard_region223|1;r.state=5;
    script224(p,{47},center);check(!r.state&&(r.flags&64),"327 Guard All");
    town.center={1712,192};auto* patch=make(U::Resource_Mineral_Field,11,{1840,192});
    patch->building.resource.resource_count=1000;
    g.ai_place_guard222(p,0,1,1);check(guards.empty(),"328 no designated field");
    town.mineral225=g.get_unit_id(patch);g.ai_place_guard222(p,0,1,1);
    check(guards.size()==1&&guards[0].home==patch->position,"328 designated field");
    std::cout<<"PASS #319-328 AI script branch and guard controls\n";
}
static void missions() {
    for(auto result:{U::Zerg_Zergling,U::Zerg_Scourge,U::Zerg_Hydralisk,U::Zerg_Lurker,U::Zerg_Guardian,U::Zerg_Drone}) {
        setup();auto& g=*g_campaign;
        make(U::Zerg_Overlord,0,{780,700});
        auto* u=make(result==U::Zerg_Lurker?U::Zerg_Hydralisk:result==U::Zerg_Guardian?U::Zerg_Mutalisk:U::Zerg_Larva,0,{680,820});
        g.poll_events();g.alerts.clear();int before=g.ready_notifications;
        g.st.current_minerals[0]=g.st.current_gas[0]=10000;
        check(g.build_queue_push(u,g.get_unit_type(result)),"start egg");g.set_unit_order(u,g.get_order_type(O::ZergUnitMorph));g.order_ZergUnitMorph(u);
        auto previous=u->position;g.st.locations[0]={g.square_at(previous,16),0};
        g.st.locations.push_back({{{1030,970},{1100,1050}},0});
        execute(act(39,0,int(u->unit_type->id),2,1));
        check(u->position!=previous && u->order_type->id==O::ZergUnitMorph,"317 moved egg");
        u->order_state=2;u->order_signal|=4;g.order_ZergUnitMorph(u);
        check(g.unit_is(u,result)&&g.ready_notifications==before+1 && g.alerts.size()==1,"339 early ready");
        if(u->order_type->id==O::ZergBirth){u->order_signal|=4;g.order_ZergBirth(u);}
        g.poll_events();
        check(g.u_completed(u)&&g.ready_notifications==before+1&&g.alerts.size()==1,"340 duplicate egg");
    }
    setup();auto& g=*g_campaign;
    auto* queen=make(U::Zerg_Queen,0,{850,720});auto* victim=make(U::Terran_Marine,1,{1100,1000});
    g.poll_events();auto n=g.ready_notifications;g.spawn_broodlings(victim,queen);g.poll_events();
    check(g.ready_notifications==n,"341 spell spawns");
    g.st.players[3].controller=player_t::controller_rescue_passive;
    auto* ghost=make(U::Terran_Ghost,3,{700,960});auto* dying=make(U::Terran_Marine,0,ghost->position+xy(50,0));
    g.poll_events();n=g.ready_notifications;
    g.kill_unit(dying);ghost->main_order_timer=0;
    make(U::Terran_Marine,0,{1330,1100});
    g.order_RescuePassive(ghost);check(ghost->owner==0,"318 dying rescuer");
    g.poll_events();check(g.ready_notifications==n+1,"342 unrelated production lost");
    g.st.locations[0]={g.square_at(dying->position,2),0};
    check(g.trigger_find_unit(0,g.st.locations[0],0,0,true)==dying,"330 move location");
    execute(act(49,0,0,50,1));check(dying->hp==fp8::integer(20),"330 modify dying");
    auto* ship=make(U::Terran_Dropship,3,{550,420});auto* passenger=make(U::Terran_Marine,3,{680,420});
    g.unit_load_target(ship,passenger);g.rescue_unit224(ship,0);
    check(g.u_loaded(passenger)&&passenger->owner==3&&!g.trigger_unit_pred(0,ship,3,0,true,true),"329 owner match");
    std::cout<<"PASS #317-318,329-330,339-342 morph, rescue and scripted presentation\n";
}
static void panels(){
    setup();auto& g=*g_campaign;
    auto select=[&](unit_t* u){choose({u});g.refresh_card();return std::string(g.card_text.c_str());};
    auto col=[](const char* text,int n){
        std::string line(text);size_t at=0;
        while(n--){at=line.find('\t',at);check(at!=line.npos,"panel column");++at;}
        return std::stoi(line.substr(at));
    };
    for(auto pair:{std::pair<int,int>{131,132},{132,133},{141,137},{143,146},{143,144}}){
        auto* b=make(U(pair.first),0,{970,700});g.u_unset_status_flag(b,unit_t::status_flag_completed);
        b->build_queue.push_back(g.get_unit_type(U(pair.second)));
        g.set_unit_order(b,g.get_order_type(O::ZergBuildingMorph));
        std::string hp=std::to_string(b->unit_type->hitpoints.integer_part());
        check(select(b).find("HP "+hp+"/"+hp)!=std::string::npos,"348 structure life");
    }
    for(int owner:{0,1}){
        auto* gateway=make(U::Protoss_Gateway,owner,{1100,1020});
        gateway->build_queue.push_back(g.get_unit_type(U::Protoss_Zealot));
        g.u_set_status_flag(gateway,unit_t::status_flag_disabled);select(gateway);
        check(bool(*g.build_status())==!owner,"349 unpowered progress");
        if(owner){g.playback100.active=true;select(gateway);
            check(*g.build_status() && openbw_production_kind()==1 && openbw_production_queue_type(0)==65,"350 replay queue");
            g.playback100.active=false;}
    }
    auto* ship=make(U::Terran_Dropship,0,{650,520});
    for(auto type:{U::Terran_Marine,U::Terran_Vulture,U::Terran_Siege_Tank_Tank_Mode}){
        auto* member=make(type,0,{580,710});g.unit_load_target(ship,member);select(ship);
        int offset=type==U::Terran_Marine?0:type==U::Terran_Vulture?2:4;
        member->parasite_flags=2;ship->parasite_flags=0;
        check(std::string(g.cargo_status()).find("\t"+std::to_string(25+offset)+"\t8\n")!=std::string::npos,"351 passenger highlight");
        member->parasite_flags=0;ship->parasite_flags=2;
        check(std::string(g.cargo_status()).find("\t"+std::to_string(13+offset)+"\t8\n")!=std::string::npos,"351 transport highlight");
    }
    auto* ov=make(U::Zerg_Overlord,0,{830,550});select(ov);
    check(col(g.unit_details(),7)==8,"352 real Overlord");
    g.u_set_status_flag(ov,unit_t::status_flag_hallucination);
    check(col(g.unit_details(),7)==0,"352 false supply");
    for(auto type:{U::Terran_Refinery,U::Zerg_Extractor,U::Protoss_Assimilator}){
        auto* b=make(type,0,{550,1120});b->building.resource.resource_count=4321;
        check(select(b).find("4321")!=std::string::npos,"353 completed gas");
        g.u_unset_status_flag(b,unit_t::status_flag_completed);
        check(select(b).find("4321")==std::string::npos,"353 early gas");
    }
    for(int id:{13,203,209,210,211,212,213}){
        auto* u=make(U(id),0,{1090,1310});select(u);
        check(!col(g.unit_details(),13)&&std::string(g.unit_details()).find("\narmor\t")==std::string::npos,"354/355 special rows");
    }
    auto* m=make(U::Terran_Marine,0,{1000,780});m->hp=fp8::integer(20);
    auto* type=const_cast<unit_type_t*>(m->unit_type);auto original=type->hitpoints;
    for(int raw:{10368,0,10240}){type->hitpoints=fp8::from_raw(raw);check(select(m).find(raw?"HP 20/40":"HP 20/20")!=std::string::npos,"356 EUD life");}
    type->hitpoints=original;
    std::cout<<"PASS #348-356 supply, power, replay, resources, cargo and HP\n";
}
static void overlap() {
    setup();auto& g=*g_campaign;
    auto* local=make(U::Terran_Wraith,1,{1000,1080});auto* other=make(U::Terran_Wraith,0,{850,990});
    g.fog_player=g.my_player=1;g.st.players[1].color=1;
    auto area=g.get_minimap_bitmap_area();local->sprite->visibility_flags=other->sprite->visibility_flags=2;
    auto* sprite=other->sprite;
    auto sample=[&] {
        std::array<uint8_t,16384> a{};g.draw_minimap_pixels(a.data(),128,area,false);
        auto p=g.minimap_footprint225(local->unit_type,local->sprite->position,area).from;
        return a.at(p.y*128+p.x);
    };
    auto prior=sprite->position;
    auto own=sample();check(own==g.tileset_img.own_minimap_color,"360 own dot");
    sprite->position=local->sprite->position;check(sample()==own,"360 local overlap");
    sprite->position=prior;g.playback100.active=true;
    check(sample()==g.minimap_player_color101(1)&&sample()!=own,"361 replay color");g.playback100.active=false;
    std::cout<<"PASS #360-361 minimap priority and replay color\n";
}
static void visual() {
    setup();auto& g=*g_campaign;
    auto* m=make(U::Terran_Marine,0,{1450,1310});m->sprite->visibility_flags=1;
    g.screen_pos={0,0};g.poll_events();g.alerts.clear();g.transmission_focus_until224=std::chrono::steady_clock::now()+std::chrono::seconds(3);
    auto id=g.get_unit_id(m).raw_value;
    // Setup time can leave the shared 200 ms clock in either half of its cycle.
    // Exercise both PC deadlines explicitly, including the last millisecond before expiry.
    for(int phase:{1,0}){
        if((g.event_tick&1)!=phase)g.advance_alerts225(g.tick_origin225+std::chrono::milliseconds(100));
        check((g.event_tick&1)==phase,"344 initial warning phase");
        g.last_event_pos={160,96};g.add_alert(m);
        check(g.alerts.empty()&&g.last_event_pos==xy(160,96)&&g.minimap_blinks223.count(id),"338 transmission focus");
        const auto start=g.tick_origin225;
        const int expiry=phase ? 19900 : 20000;
        for(int t:{0,100,9999,10000,19899,19900,19999,20000}){
            g.advance_alerts225(start+std::chrono::milliseconds(t));
            check((g.alert_cooldown>0)==(t<10000),"344 global warning clock");
            check(bool(g.regional_warning_until223.count(id))==(t<expiry),"344 local warning clock");
        }
    }
    g.transmission_focus_until224={};g.add_alert(m);
    check(!g.minimap_blinks223.count(id)&&g.warned_dot225[id]==g.event_tick+8&&g.alerts.size()==1,"357 red warning");
    auto area=g.get_minimap_bitmap_area();check(g.img.minimap_blink225.frames.size()==20,"363 frame count");
    g.alerts.front().pos={1047,1055}; // #140 must quantize the sweep to tile 32,32.
    auto base=g.tick_origin225;
    for(int i=0;i<20;++i) {
        g.advance_alerts225(base+std::chrono::milliseconds(i*100));
        check(g.alerts.size()==1 && g.alerts[0].ttl==20-i && g.warned_dot225.count(id)==size_t(i<8),"362 duration");
        std::array<uint8_t,16384> a{},b{};
        g.draw_minimap_pixels(a.data(),128,area,false);
        auto list=g.alerts;g.alerts.clear();g.draw_minimap_pixels(b.data(),128,area,false);g.alerts=list;
        const auto& f=g.img.minimap_blink225.frames[i];
        draw_frame(f,false,b.data()+128*f.offset.y+f.offset.x,128,0,0,f.size.x,f.size.y,
            [&](uint8_t c,uint8_t){return g.img.blink_colors[16*8+c];});
        check(a==b,"363 stock frame pixels");
    }
    g.advance_alerts225(base+std::chrono::seconds(2));check(g.alerts.empty(),"362 expiry");
    g.alert_cooldown=0;g.regional_warning_until223.clear();g.add_alert(m);g.add_alert(m);
    check(!g.warned_dot225.count(id)&&g.minimap_blinks223[id]==g.event_tick+20,"357 repeat resets color");
    auto* cc=g.get_unit_type(U::Terran_Command_Center);
    for(int n:{64,128,256}) {
        g.st.game->map_tile_width=g.st.game->map_tile_height=n;
        auto marker=g.minimap_footprint225(m->unit_type,{976,976},area);
        auto second=g.minimap_footprint225(m->unit_type,{992,976},area);
        auto depot=g.minimap_footprint225(cc,{976,976},area);
        check(marker.to-marker.from==xy(2,2)&&depot.to-depot.from==(n==64?xy(4,4):n==128?xy(4,3):xy(2,2)),"358 footprints");
        check(second.from.x-marker.from.x==(n==64?1:0),"359 sub-tile step");
    }
    g.st.game->map_tile_width=g.st.game->map_tile_height=64;
    std::cout<<"PASS #338,344,357-359,362-363 clocks, indexed pixels and geometry\n";
}
int main(int argc,char** argv)try{
    if(argc!=2)return 2;std::string p=argv[1];
    open_archive(0,p+"/StarDat.mpq");open_archive(1,p+"/BrooDat.mpq");open_archive(2,p+"/patch_rt.mpq");
    int failed=0;
    for(auto f:{cursors,combat,orders,missions,visual,panels,overlap})try{f();}catch(const std::exception& x){std::cerr<<"FAIL "<<x.what()<<"\n";++failed;}
    close_game();std::cout<<checks<<" checks, "<<failed<<" failing groups\n";return failed!=0;
}catch(const std::exception& e){std::cerr<<e.what()<<"\n";return 1;}
