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
// The cursor, packet and order processor are distinct. Test all three.
static void init226() {
    setup();auto& g=*g_campaign;
    g.st.alliances[0][1]=g.st.alliances[1][0]=0;
    for (int i=0;i<44;++i) {
        g.st.tech_researched[0][T(i)]=true;
        g.st.game->tech_available[0][T(i)]=true;
    }
}
static std::vector<uint8_t> click226(unit_t* a,play_ui::targ_t mode,unit_t* target,int order,
                                    bool single=true,int energy=200,bool memory=false) {
    auto& g=*g_campaign;
    choose({a});g.error_text.clear();g.start_target(mode);
    g.pending_spell_order=O(order);g.pending_spell_unit=single;
    a->energy=fp8::integer(energy);
    if (target && !memory) target->sprite->visibility_flags=1;
    xy pos=target?target->position:xy(856,728);g.screen_pos=pos-xy(320,240);
    if (target && !memory)check(g.select_get_unit_at(pos)==target,"stale test location");
    g.issue_target(pos,!target);return last_packet();
}
static bool wire226(const std::vector<uint8_t>& pkt,int order,int known=228,bool live=false) {
    if(live)return pkt.size()==13 && pkt[0]==204 && pkt[11]==order && (pkt[5]||pkt[6]||pkt[7]||pkt[8]);
    return pkt.size()==11 && pkt[0]==21 && pkt[9]==order && pkt[7]+256*pkt[8]==known && !pkt[5]&&!pkt[6];
}
static void apply226() {
    auto& g=*g_campaign;
    auto bytes=g.outgoing;g.apply_commands(0,bytes.data(),bytes.size());
}
static void targeting226() {
    init226();auto& g=*g_campaign;
    auto* m=make(U(0),0,{660,420});
    auto* other=make(U(0),1,{920,600});
    auto* vehicle=make(U(2),0,{810,780});
    auto* medic=make(U(34),0,{470,680});
    auto* queen=make(U(45),0,{520,870});
    auto* center=make(U(106),1,{1280,1290});
    check(click226(medic,g.T_SPELL,m,177).empty() && g.error_text==g.stat_name(1324),"365 healthy");
    vehicle->hp=fp8::integer(12);
    check(click226(medic,g.T_SPELL,vehicle,177).empty(),"365 mechanical");
    m->hp=fp8::integer(15);check(wire226(click226(medic,g.T_SPELL,m,177),177,228,true),"365 injured");
    for(int hp:{749,750,751,1500}){
        center->hp=fp8::integer(hp);auto p=click226(queen,g.T_SPELL,center,27);
        check(hp<750?wire226(p,27,228,true):p.empty()&&g.error_text==g.stat_name(869),"366 threshold");
    }
    check(wire226(click226(queen,g.T_SPELL,nullptr,27),6),"367 infestation move");
    auto* ghost=make(U(1),0,{510,1170});
    auto* templar=make(U(63),0,{710,1170});
    auto* vessel=make(U(9),0,{940,1170});
    auto* field=make(U(176),11,{1460,1160});
    auto* air=make(U(8),1,{1320,410});
    check(wire226(click226(vehicle,g.T_ATTACK,air,8),8,228,true)&&g.error_text==g.stat_name(878),"399 attack air");
    check(wire226(click226(m,g.T_ATTACK,field,8),8,228,true)&&g.error_text==g.stat_name(876),"400 mineral");
    check(click226(templar,g.T_SPELL,m,182).empty()&&g.error_text==g.stat_name(1326),"402 self");
    check(click226(templar,g.T_SPELL,other,184,true,0).empty()&&g.error_text==g.stat_name(1329),"403/404 pool before cost");
    check(click226(vessel,g.T_SPELL,center,141,true,0).empty()&&g.error_text==g.stat_name(876),"404 structure before cost");
    check(click226(ghost,g.T_SPELL,nullptr,115).empty()&&g.error_text==g.stat_name(880),"405 empty ground");
    check(click226(vessel,g.T_SPELL,field,141).empty()&&g.error_text==g.stat_name(875),"406 invincible");
    g.u_set_status_flag(other,unit_t::status_flag_invincible);other->stasis_timer=16;
    check(wire226(click226(m,g.T_ATTACK,other,8),8,228,true)&&g.error_text==g.stat_name(899),"401 stasis");
    check(click226(vessel,g.T_SPELL,other,143).empty()&&g.error_text==g.stat_name(875),"407 stasis");
    auto* mine=make(U(2),0,{1470,820});
    auto& tile=g.st.tiles[g.tile_index(xy(856,728))];auto flags=tile.flags;
    tile.flags&=~(tile_t::flag_walkable|tile_t::flag_has_creep);
    check(click226(mine,g.T_SPELL,nullptr,132,false).empty()&&g.error_text==g.stat_name(901),"378 blocked tile");
    tile.flags|=tile_t::flag_has_creep;check(wire226(click226(mine,g.T_SPELL,nullptr,132,false),132),"378 creep");
    tile.flags=flags;
    g.st.tiles[g.tile_index(m->position)].flags|=tile_t::flag_walkable;
    check(wire226(click226(mine,g.T_SPELL,m,132,false),132,228,true),"383 mine reference");
    auto* tank=make(U(30),0,{550,460});
    check(wire226(click226(tank,g.T_ATTACK,nullptr,8),2),"stationary ground attack");
    check(wire226(click226(tank,g.T_ATTACK,center,8),8,228,true)&&g.error_text==g.stat_name(887),"stationary max");
    g.move_unit(tank,center->position-xy(100,0));
    check(wire226(click226(tank,g.T_ATTACK,center,8),8,228,true)&&g.error_text==g.stat_name(888),"stationary min");
    choose({m,tank});g.start_target(g.T_ATTACK);g.error_text.clear();g.issue_target(center->position);
    check(g.error_text==g.stat_name(888)&&wire226(last_packet(),8,228,true),"group range");
    choose({m,tank});g.start_target(g.T_ATTACK);g.issue_target({256,292},true);
    check(wire226(last_packet(),14),"mixed ground");
    choose({medic});g.start_target(g.T_SPELL);g.pending_spell_order=O::HealMove;g.custom_target225=true;
    g.issue_target(vehicle->position);
    check(wire226(last_packet(),177,228,true),"EUD cursor retains custom targeting");
    std::cout<<"PASS target errors, attacks and EUD bypass\n";
}
static void approach226(){
    init226();auto& g=*g_campaign;g.fog_player=0;
    auto* cc=make(U(106),1,{1460,1360});
    auto* field=make(U(176),11,{1540,1060});
    auto* gas=make(U(188),11,{1070,1310});
    auto* ref=make(U(110),0,{1190,940});
    auto* ref2=make(U(110),1,{1280,1700});
    auto* scv=make(U(7),0,{410,490});
    auto* drone=make(U(41),0,{650,450});
    auto* queen=make(U(45),0,{480,660});
    auto* cruiser=make(U(12),0,{790,460});
    auto* ghost=make(U(1),0,{890,460});
    auto* vessel=make(U(9),0,{940,640});
    auto* transport=make(U(11),0,{760,720});
    g.u_unset_status_flag(ref,unit_t::status_flag_completed);
    check(wire226(click226(scv,g.T_GATHER,ref,79),79,228,true),"374/382 incomplete");
    check(wire226(click226(transport,g.T_UNLOAD,scv,112,false),112,228,true),"381 live");
    scv->hp=fp8::integer(30);
    check(wire226(click226(scv,g.T_REPAIR,scv,34),34,228,true),"self repair packet");
    apply226();check(scv->order_type->id!=O::Repair,"self repair prohibited by simulation");
    for(auto& t:g.st.tiles){t.explored&=~1;t.visible|=1;}
    for(auto* u:{cc,field,gas,ref2}) {
        u->sprite->visibility_flags=1;g.snapshot_fog_sprite(u->sprite,u);u->sprite->visibility_flags=0;
    }
    auto fog=[&](unit_t* actor,play_ui::targ_t mode,unit_t* target,int o,bool single=true){
        return click226(actor,mode,target,o,single,200,true);
    };
    for (int smart:{0,8}) {
        g.st.game->match_options113=smart;
        check(wire226(fog(queen,g.T_SPELL,cc,27),28,106),"368 Infest");
        apply226();check(queen->order_type->id==O::MoveToInfest&&queen->order_unit_type==cc->unit_type,"368 sim");
        check(wire226(fog(cruiser,g.T_SPELL,cc,113),114,106),"369 Yamato");
        apply226();check(cruiser->order_type->id==O::MoveToFireYamatoGun && !cruiser->order_target.unit,"369 sim");
        check(wire226(fog(ghost,g.T_SPELL,cc,115),115,106),"370 Lockdown");
        apply226();check(ghost->order_type->id==O::CastLockdown && !ghost->order_target.unit,"370 sim");
        g.set_unit_order(cruiser,g.get_order_type(O::Stop));g.set_unit_order(ghost,g.get_order_type(O::Stop));
    }
    check(fog(scv,g.T_REPAIR,field,34).empty()&&g.error_text==g.stat_name(883),"371 resource");
    check(fog(scv,g.T_GATHER,gas,79).empty()&&g.error_text==g.stat_name(893),"372 geyser");
    check(fog(drone,g.T_GATHER,ref2,79).empty()&&g.error_text==g.stat_name(891),"373 other race");
    check(wire226(fog(transport,g.T_LOAD,cc,94),6,106),"375 move");
    check(wire226(fog(scv,g.T_PATROL,cc,152),152,106),"379 Patrol");
    check(wire226(fog(vessel,g.T_SPELL,cc,122,false),122,106),"380 EMP");
    check(wire226(fog(transport,g.T_UNLOAD,cc,112,false),112,106),"381 Unload");
    check(wire226(fog(scv,g.T_GATHER,field,79),80,176),"382 Harvest2");
    auto* before382=scv->order_type;
    auto* target382=scv->order_target.unit;
    apply226();
    check(scv->order_type==before382 && scv->order_target.unit==target382,
          "382 PC receiver ignores outbound Harvest2");
    check(fog(vessel,g.T_SPELL,cc,141).empty()&&g.error_text==g.stat_name(876),"408 fog matrix");
    std::cout<<"PASS fog, explicit harvest, smart cast and simulation\n";
}
static void cargo226() {
    init226();auto& g=*g_campaign;
    auto* ship=make(U(11),0,{650,820});auto* bunker=make(U(125),0,{920,680});
    auto* enemy=make(U(0),1,{1200,830});auto* ling=make(U(37),0,{920,910});
    g.u_set_status_flag(ling,unit_t::status_flag_burrowed);
    check(click226(ship,g.T_LOAD,enemy,94).empty()&&g.error_text==g.stat_name(889),"376 hostile load");
    check(click226(ship,g.T_LOAD,ling,94).empty()&&g.error_text==g.stat_name(890),"burrowed load");
    check(wire226(click226(bunker,g.T_LOAD,enemy,95),95,228,true),"bunker dispatch");
    apply226();check(enemy->order_type->id!=O::EnterTransport,"bunker owner check");
    check(wire226(click226(bunker,g.T_LOAD,nullptr,95),23),"bunker empty");
    for(int i=0;i<8;i++)g.unit_load_target(ship,make(U(0),0,{890,950}));
    auto* extra=make(U(0),0,{620,660});
    check(click226(ship,g.T_LOAD,extra,94).empty()&&g.error_text==g.stat_name(890),"377 cargo full");
    std::cout<<"PASS transport validation and Bunker orders\n";
}
static void script226() {
    init226();auto& g=*g_campaign;int p=2;
    g.st.players[p].controller=player_t::controller_computer_game;
    auto* bunker=make(U(125),p,{1152,896});
    auto* scv=make(U(7),p,{520,896});
    std::vector<unit_t*> squad;
    for(int i=0;i<5;i++)squad.push_back(make(U(0),p,{1120,620}));
    squad.front()->maelstrom_timer=20;
    script224(p,{41},bunker->position,true,880);
    check(scv->order_type->id==O::EnterTransport && scv->order_target.unit==bunker,"384/385 distant SCV");
    for(auto* u:squad)check(u->order_target.unit==bunker,"388/389 ignore reservations");
    auto* far=make(U(125),p,{1640,920});g.u_set_status_flag(bunker,unit_t::status_flag_disabled);
    g.set_unit_order(scv,g.get_order_type(O::Stop));
    script224(p,{41},scv->position,true,65);
    check(scv->order_type->id==O::Stop,"386 no second bunker");
    script224(p,{85},scv->position,true,65);
    check(scv->order_target.unit==far,"387 EnTr fallback");
    auto* ship=make(U(11),p,{710,1370});
    for(int stage=0;stage<3;stage++) {
        if(stage==1)g.unit_load_target(ship,squad.back());
        if(stage==2)ship->lockdown_timer=40;
        g.set_unit_order(ship,g.get_order_type(stage?O::Unload:O::Move),xy(1580,1420));ship->order_state=2;
        script224(p,{86},ship->position,true,128);
        check(ship->order_type->id==O::MoveUnload && !ship->order_state && ship->order_target.pos==ship->position,"390-393 fresh exit");
    }
    for(int slot:{3,8,9,10,11})for(int op:{87,88}) {
        g.st.current_minerals[p]=0;
        script224(p,{uint8_t(op),uint8_t(slot),82});
        check(g.st.current_minerals[p]==2000 && bool(g.st.shared_vision[slot]&(1<<p))==(op==87),"394 player vision and continue");
    }
    std::cout<<"PASS campaign entry, exit, disabled passengers and shared vision\n";
}
static void dots226() {
    init226();auto& g=*g_campaign;g.fog_player=0;
    auto* m=make(U(0),0,{1280,1280});m->sprite->visibility_flags=1;auto id=g.get_unit_id(m).raw_value;
    const auto area=g.get_minimap_bitmap_area();auto box=g.minimap_footprint225(m->unit_type,m->position,area);
    auto sample=[&](){
        std::array<uint8_t,16384> image{};
        g.draw_minimap_pixels(image.data(),128,area,false);
        return int(image.at(box.from.y*128+box.from.x));
    };
    const int normal=sample();check(normal==g.tileset_img.own_minimap_color,"local color");
    g.alerts.clear();g.event_tick=0;g.blink_attacked_unit223(m);auto time=g.tick_origin225;
    for (int i=0;i<=40;i++) {
        g.advance_alerts225(time+std::chrono::milliseconds(100*i));
        if (i==20) check(g.minimap_blinks223.at(id)-g.event_tick-1==9,"410 redraw budget");
        check(sample()==((i&2)?g.tileset_img.hit_minimap_color226:normal),"409 two colors");
    }
    check(g.minimap_blinks223.empty(),"410 expires");
    for(int c:{16,17}) {
        g.add_minimap_sweep223({128,128},c==16);
        auto& map=c==16?g.warned_dot225:g.notice_dot_until224;map[id]=g.event_tick+8;
        time=g.tick_origin225;
        for(int i=0;i<=8;i++){
            g.advance_alerts225(time+std::chrono::milliseconds(100*i));
            check(sample()==((i&2)?c:normal),"411 warning or ready");
        }
        check(map.empty(),"411 budget");g.alerts.clear();
    }
    m->sprite->visibility_flags=0;g.blink_attacked_unit223(m);time=g.tick_origin225;
    g.advance_alerts225(time+std::chrono::seconds(5));
    check(g.minimap_blinks223.at(id)-g.event_tick==20,"412 hidden dot");
    m->sprite->visibility_flags=1;g.advance_alerts225(time+std::chrono::milliseconds(5400));
    check(g.minimap_blinks223.at(id)-g.event_tick==18,"412 visible again");
    for(int i=203;i<=213;i++)check(!g.minimap_type226(g.get_unit_type(U(i))),"hidden map decorations");
    check(g.minimap_type226(g.get_unit_type(U(201))),"non-door decoration");
    std::cout<<"PASS indexed pixels and redraw timing\n";
}
int main(int argc,char** argv)try{
    if(argc!=2)return 2;std::string p=argv[1];
    open_archive(0,p+"/StarDat.mpq");open_archive(1,p+"/BrooDat.mpq");open_archive(2,p+"/patch_rt.mpq");
    int failed=0;
    for(auto f:{targeting226,approach226,cargo226,script226,dots226})try{f();}catch(const std::exception& x){std::cerr<<"FAIL "<<x.what()<<"\n";++failed;}
    close_game();std::cout<<checks<<" checks, "<<failed<<" failing groups\n";return failed!=0;
}catch(const std::exception& e){std::cerr<<e.what()<<"\n";return 1;}
