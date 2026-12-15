// Stock MPQs are provided by the caller. Exercise production orders and callbacks.
#define main legacy_ums_fixture_main
#include "native_ums_triggers89.cpp"
#undef main

using O = Orders;
using T = TechTypes;
static auto& engine() { return *g_campaign; }
static unit_t* spawn(U type, xy p, int owner = 1) {
    auto& c = engine();
    auto* u = c.create_completed_unit(c.get_unit_type(type), p, owner);
    check(u != nullptr, "Fixture creation");
    return u;
}
static void research(int owner, T tech) {
    auto& c = engine();
    c.st.tech_researched[owner][tech] = true;
    c.st.game->tech_available[owner][tech] = true;
}
static void order(unit_t* u, O o, unit_t* target = nullptr) {
    auto& c = engine();
    if (target) c.set_unit_order(u,c.get_order_type(o),target);
    else c.set_unit_order(u,c.get_order_type(o));
}
static void fresh() {
    setup();
    auto& c = engine();
    c.st.alliances[0][1] = c.st.alliances[1][0] = 0;
}
template<typename F> static void unscored(unit_t* unit, F remove, const char* label) {
    auto& c=engine();
    const int owner=unit->owner, type=int(unit->unit_type->id);
    const auto losses=c.score_lost[owner], buildings=c.score_buildings_lost[owner], deaths=c.deaths[owner][type];
    remove();
    check(c.unit_dying(unit) && c.score_lost[owner]==losses && c.score_buildings_lost[owner]==buildings &&
          c.deaths[owner][type]==deaths,label);
}

static void ammunition() {
    fresh(); auto& c=engine();
    auto* target=spawn(U::Terran_Dropship,{920,820},0);
    auto* scourge=spawn(U::Zerg_Scourge,{900,820});
    order(scourge,O::SuicideUnit,target);
    unscored(scourge,[&]{check(c.create_bullet(c.get_weapon_type(WeaponTypes(55)),scourge,scourge->position,1,0_dir)!=nullptr,
                                  "Scourge weapon creation");},"#148 Scourge weapon");
    auto* mine=spawn(U::Terran_Vulture_Spider_Mine,{980,820});order(mine,O::SpiderMine);mine->order_state=6;mine->order_signal=1;
    unscored(mine,[&]{c.order_SpiderMine(mine);},"#194 Mine detonation");
    for(int state:{0,6}) {
        auto* n=spawn(U::Terran_Nuclear_Missile,{850+state*20,940});
        order(n,O::NukeLaunch);n->order_state=state;n->order_signal=1;
        unscored(n,[&]{c.order_NukeLaunch(n);},"#195 Launch cleanup");
    }
    auto* silo=spawn(U::Terran_Nuclear_Silo,{1100,940});
    auto* missile=spawn(U::Terran_Nuclear_Missile,{1100,940});
    c.hide_unit(missile);silo->building.silo.nuke=missile;
    unscored(missile,[&]{c.destroy_unit_impl(silo);},"#195 Silo payload");
    for(U type:{U::Protoss_Carrier,U::Hero_Gantrithor,U::Protoss_Reaver,U::Hero_Warbringer}) {
        auto* parent=spawn(type,{1150,800});
        bool carrier=c.unit_is_carrier(parent);
        auto* shot=spawn(carrier?U::Protoss_Interceptor:U::Protoss_Scarab,{1150,800});
        c.hide_unit(shot);shot->fighter.parent=parent;
        if(carrier){parent->carrier.inside_units.push_front(*shot);++parent->carrier.inside_count;}
        else {parent->reaver.inside_units.push_front(*shot);++parent->reaver.inside_count;}
        unscored(shot,[&]{c.destroy_unit_impl(parent);},"#196 Docked ammunition");
    }
    for(bool attack:{false,true}) {
        auto* interceptor=spawn(U::Protoss_Interceptor,{915,800});
        order(interceptor,attack?O::InterceptorAttack:O::InterceptorReturn,target);
        unscored(interceptor,[&]{if(attack)c.order_InterceptorAttack(interceptor);else c.order_InterceptorReturn(interceptor);},
                 "#196 Orphaned interceptor");
    }
    auto* reaver=spawn(U::Protoss_Reaver,{850,720});auto* scarab=spawn(U::Protoss_Scarab,{885,720});
    reaver->reaver.outside_units.push_front(*scarab);++reaver->reaver.outside_count;scarab->fighter.parent=reaver;scarab->fighter.is_outside=true;
    c.order_ReaverStop(reaver);
    check(scarab->order_type->id==O::SelfDestructing,"#199 Reaver Stop order");
    unscored(scarab,[&]{c.order_SelfDestructing(scarab);},"#199 Scarab removal");
    auto* marine=spawn(U::Terran_Marine,{900,680});
    int losses=c.score_lost[1], deaths=c.deaths[1][int(U::Terran_Marine)];
    c.unit_deal_damage(marine,marine->hp,target,0);
    check(c.score_lost[1]==losses+1 && c.deaths[1][int(U::Terran_Marine)]==deaths+1,"Combat casualty control");
}
static void map_removals() {
    fresh();auto& c=engine();auto* attacker=spawn(U::Terran_Marine,{480,450},0);
    auto* a=spawn(U::Zerg_Nydus_Canal,{800,800});auto* b=spawn(U::Zerg_Nydus_Canal,{1100,800});
    a->building.nydus.exit=b;b->building.nydus.exit=a;
    const int deaths=c.deaths[1][int(U::Zerg_Nydus_Canal)],losses=c.score_buildings_lost[1];
    c.unit_deal_damage(a,a->hp,attacker,0);c.destroy_unit_impl(a);
    check(c.unit_dying(b)&&c.score_buildings_lost[1]==losses+1&&c.deaths[1][int(U::Zerg_Nydus_Canal)]==deaths+1,"#197 Linked canal");
    unit_t* gas=nullptr;for(auto* u:ptr(c.st.visible_units))if(c.unit_is(u,U::Resource_Vespene_Geyser)){gas=u;break;}
    check(gas!=nullptr,"Stock geyser");auto* drone=spawn(U::Zerg_Drone,gas->position);
    c.st.current_minerals[1]=1000;drone->build_queue.push_back(c.get_unit_type(U::Zerg_Extractor));
    c.set_unit_order(drone,c.get_order_type(O::DroneBuild),gas->position);
    c.move_unit(drone,gas->position);c.st.tiles[c.tile_index(gas->position)].visible=0;
    unscored(drone,[&]{c.order_DroneBuild(drone);},"#198 Extractor Drone");check(c.unit_is(gas,U::Zerg_Extractor),"#198 Extractor created");
    for(U type:{U::Terran_Siege_Tank_Tank_Mode,U::Hero_Edmund_Duke_Tank_Mode}) {
        xy p={1550,730};auto* tank=spawn(type,p);spawn(U::Terran_Barracks,p);
        c.move_unit(tank,p);order(tank,O::Sieging);tank->order_state=1;
        unscored(tank,[&]{c.order_Sieging(tank);},"#200 Sieging collision");
    }
    auto* land=spawn(U::Terran_Barracks,{1600,1000});auto* friendling=spawn(U::Zerg_Zergling,land->position);
    auto* enemyling=spawn(U::Zerg_Zergling,land->position,0);
    c.move_unit(friendling,land->position);c.move_unit(enemyling,land->position);
    c.u_set_status_flag(friendling,unit_t::status_flag_burrowed);c.u_set_status_flag(enemyling,unit_t::status_flag_burrowed);
    c.u_unset_status_flag(land,unit_t::status_flag_grounded_building);
    c.set_unit_order(land,c.get_order_type(O::BuildingLand),land->position);
    land->move_target.pos=land->position;land->order_state=3;land->order_signal=0x10;
    unscored(friendling,[&]{c.order_BuildingLand(land);},"#200 Landing collision");check(!c.unit_dying(enemyling),"Landing enemy control");
    auto* larva=spawn(U::Zerg_Larva,{900,500});larva->connected_unit=nullptr;larva->move_target.pos=larva->position;
    c.st.tiles[c.tile_index(larva->position)].flags &= ~tile_t::flag_has_creep;
    unscored(larva,[&]{c.order_Larva(larva);},"#217 Larva cleanup");
    for(U type:{U::Resource_Mineral_Field,U::Resource_Mineral_Field_Type_2,U::Resource_Mineral_Field_Type_3})for(int amount:{4,8})
        for(U worker:{U::Terran_SCV,U::Zerg_Drone,U::Protoss_Probe}){
            auto* field=spawn(type,{1700,850},11);auto* miner=spawn(worker,{1700,920});
            c.set_unit_resources(field,amount);
            unscored(field,[&]{c.unit_gather_resources_from(miner,field);},"#218 Last mineral harvest");
        }
}

static void ai_orders() {
    fresh();auto& c=engine();c.st.players[1].controller=player_t::controller_computer_game;
    for(U type:{U::Protoss_Zealot,U::Protoss_Dragoon,U::Terran_Battlecruiser,U::Hero_Fenix_Dragoon,
                U::Zerg_Guardian,U::Zerg_Devourer,U::Zerg_Overlord,U::Protoss_Probe}) {
        auto* orig=spawn(type,{980,900},0);
        for(int owner:{0,1}){
            auto* copy=c.create_hallucination(orig,owner);
            bool military=owner==1 && (type==U::Protoss_Zealot||type==U::Protoss_Dragoon||type==U::Terran_Battlecruiser||type==U::Hero_Fenix_Dragoon);
            check(copy && (copy->military_home_region223==int(c.get_region_at(copy->position)->index))==military,"#201 Clone military region");
            if(military) check(c.has_order_ai223(copy),"#201 Military clone orders");
        }
    }
    for(U type:{U::Protoss_Carrier,U::Hero_Gantrithor,U::Protoss_Reaver,U::Hero_Warbringer})
        for(bool ammo:{false,true})for(int owner:{0,1}) {
            auto* unit=spawn(type,{1500,1450},owner);bool carrier=c.unit_is_carrier(unit);
            auto idle=carrier?O::Carrier:O::Reaver;
            if (c.ut_hero(unit) && owner==1) {
                check(!c.has_order_ai223(unit),"Unassigned hero control");
                auto& guard=c.resource_guards97[owner].emplace_back();
                guard.unit=c.get_unit_id(unit);guard.home=unit->position;
            }
            if(ammo){
                auto* shot=spawn(carrier?U::Protoss_Interceptor:U::Protoss_Scarab,unit->position,owner);
                c.hide_unit(shot);shot->fighter.parent=unit;
                if(carrier){unit->carrier.inside_units.push_front(*shot);++unit->carrier.inside_count;}
                else{unit->reaver.inside_units.push_front(*shot);++unit->reaver.inside_count;}
            }
            // Ally test actors to prevent accidental target acquisition between overlapping fixtures.
            c.st.alliances[0][1]=c.st.alliances[1][0]=1;
            order(unit,idle);unit->main_order_timer=0;
            if(carrier)c.order_Carrier(unit);else c.order_Reaver(unit);
            if(unit->order_type->id!=(owner?O::ComputerAI:idle))
                throw std::runtime_error("#204 type="+std::to_string(int(type))+" owner="+std::to_string(owner)+" ammo="+std::to_string(ammo)+
                    " order="+std::to_string(int(unit->order_type->id))+" hasAI="+std::to_string(c.has_order_ai223(unit)));
        }
    for(int owner:{0,1}) {
        auto* ling=spawn(U::Zerg_Zergling,{1120,890},owner);order(ling,O::EnterNydusCanal);c.order_EnterNydusCanal(ling);
        check(ling->order_type->id==(owner?O::ComputerAI:O::Guard),"#205 Missing Nydus");
        auto* zealot=spawn(U::Protoss_Zealot,{1100,830},owner);order(zealot,O::RechargeShieldsUnit);c.order_RechargeShieldsUnit(zealot);
        check(zealot->order_type->id==(owner?O::ComputerAI:O::Guard),"#205 Missing battery");
        order(ling,O::EnterNydusCanal);c.queue_order_back(ling,c.get_order_type(O::Move),{ling->position+xy(30,0),nullptr});c.order_EnterNydusCanal(ling);
        check(ling->order_type->id==O::Move,"#205 Queued order priority");
        auto* v=spawn(U::Terran_Vulture,{1200,920},owner);research(owner,T::Spider_Mines);v->vulture.spider_mine_count=3;
        c.set_unit_order(v,c.get_order_type(O::PlaceMine),v->position+xy(100,0));v->order_state=1;v->move_target.pos=v->position;c.order_PlaceMine(v);
        check(v->order_type->id==(owner?O::ComputerAI:O::PlaceMine)&&v->vulture.spider_mine_count==3,"#206 Short mine approach");
    }
    auto* guard=spawn(U::Terran_Marine,{930,900});auto old=guard->position+xy(100,0);
    auto& record=c.resource_guards97[1].emplace_back();record.unit=c.get_unit_id(guard);record.home=old;
    c.set_unit_order(guard,c.get_order_type(O::ComputerReturn),old);guard->order_state=1;guard->move_target.pos=guard->position;
    c.order_ComputerReturn112(guard);check(record.home==guard->position && guard->order_type->id==O::Guard,"#207 Guard home at reachable endpoint");
}
static void island_order(const std::string& data) {
    close_game(); open_archive(3,data+"/BroodWar.mpq"); openbw_init_campaign(640,480,305);
    auto& c=engine(); const int owner=7;
    c.st.players[owner].controller=player_t::controller_computer_game;
    auto* marine=spawn(U::Terran_Marine,{224,128},owner);
    c.move_unit(marine,{224,128});
    xy shore{1040,64};
    check(!c.is_reachable(marine->position,shore)&&c.get_region_at(shore)->walkable(),"#202 Stock Braxis islands");
    auto move=[&](xy to){c.set_unit_order(marine,c.get_order_type(O::Move),to);marine->move_target.pos=marine->position;c.order_Move(marine);};
    move(shore);check(marine->order_type->id==O::Move,"#202 No transport");
    spawn(U::Terran_Dropship,{254,128},owner);
    move({240,128});check(marine->order_type->id==O::Move,"#202 Connected ground");
    c.st.players[owner].controller=player_t::controller_occupied;move(shore);check(marine->order_type->id==O::Move,"#202 Human");
    c.st.players[owner].controller=player_t::controller_computer_game;move(shore);
    check(marine->order_type->id==O::Pickup4&&!marine->order_queue.empty()&&marine->order_queue.front().order_type->id==O::Move&&
        marine->order_queue.front().target.position==shore,"#202 AI pickup before original Move");
}
static void reactive_orders() {
    fresh();auto& c=engine();c.st.players[1].controller=player_t::controller_computer_game;
    for(int owner:{0,1}){research(owner,T::Personnel_Cloaking);research(owner,T::Cloaking_Field);research(owner,T::Stim_Packs);}
    auto* foe=spawn(U::Terran_Marine,{800,910},0);auto* flying=spawn(U::Terran_Wraith,{820,920},0);
    for(int id:{1,16,99,100,104,51,8,21})for(int energy:{24,25,70,85}) {
        auto* cloaker=spawn(U(id),{870,920});cloaker->energy=fp8::integer(energy);
        c.unit_deal_damage(cloaker,fp8::integer(1),foe,0);
        check((cloaker->secondary_order_type->id==O::Cloak)==(energy>=25)&&cloaker->energy==fp8::integer(energy>=25?energy-25:energy),"#203 Ghost/Wraith damage cloak");
        if(energy>=25){c.unit_deal_damage(cloaker,fp8::integer(1),foe,0);check(cloaker->energy==fp8::integer(energy-25),"Cloak not charged twice");}
    }
    auto* no_tech=spawn(U::Terran_Ghost,{920,940});no_tech->energy=fp8::integer(85);
    c.st.tech_researched[1][T::Personnel_Cloaking]=false;c.unit_deal_damage(no_tech,1_fp8,foe,0);check(no_tech->secondary_order_type->id!=O::Cloak,"#203 Research control");
    auto* human=spawn(U::Terran_Wraith,{870,960},0);human->energy=fp8::integer(85);
    c.unit_deal_damage(human,1_fp8,no_tech,1);check(human->secondary_order_type->id!=O::Cloak,"#203 Human control");
    for(auto* attacker:{foe,flying}) {
        auto* lurker=spawn(U::Zerg_Lurker,{890,890});c.set_unit_order(lurker,c.get_order_type(O::Move),xy(950,1000));
        c.unit_deal_damage(lurker,fp8::integer(5),attacker,0);check(lurker->order_type->id==O::Burrowing,"#212 Burrow on ground/air hit");
    }
    auto* victim=spawn(U::Protoss_Zealot,{1025,900},0);
    for(auto& tile:c.st.tiles)tile.visible=0;
    victim->sprite->visibility_flags=0xff;
    auto try_stim=[&](U type,O cmd,fp8 hp,fp8 targethp,int shield,int stim,int ensnare,bool expect) {
        auto* u=spawn(type,{1000,900});
        if (c.ut_hero(u)) {
            auto& guard=c.resource_guards97[1].emplace_back();
            guard.unit=c.get_unit_id(u);guard.home=u->position;
            check(c.has_order_ai223(u),"Hero has explicit guard AI");
        }
        u->hp=hp;u->stim_timer=stim;u->ensnare_timer=ensnare;
        victim->hp=targethp;victim->shield_points=fp8::integer(shield);
        order(u,cmd,victim);
        if(cmd==O::HoldPosition){c.order_HoldPosition(u);c.ai_combat_abilities(1);}
        else c.order_AttackUnit(u);
        if (u->hp!=(expect?hp-fp8::integer(10):hp)||u->stim_timer!=(expect?37:stim))
            throw std::runtime_error("#208-211 type="+std::to_string(int(type))+" order="+std::to_string(int(cmd))+" expected="+std::to_string(expect)+
                 " eligible="+std::to_string(c.has_order_ai223(u))+" used="+std::to_string(u->stim_timer));
    };
    for(U type:{U::Terran_Marine,U::Terran_Firebat,U::Hero_Jim_Raynor_Marine,U::Hero_Gui_Montag}) {
        bool ordinary=type==U::Terran_Marine||type==U::Terran_Firebat;
        try_stim(type,O::AttackUnit,fp8::integer(40),fp8::integer(100),0,0,0,ordinary);
        try_stim(type,O::HoldPosition,fp8::integer(40),fp8::integer(100),0,0,0,false);
    }
    for(U type:{U::Hero_Jim_Raynor_Marine,U::Hero_Gui_Montag}) {
        auto* hero=spawn(type,{1200,900},0);auto hp=hero->hp;c.action_select(0,hero);
        check(c.action_stim_pack(0)&&hero->hp==hp-fp8::integer(10),"Player hero Stim control");
    }
    try_stim(U::Terran_Marine,O::AttackUnit,fp8::integer(19)+128_fp8,fp8::integer(100),0,0,0,true);
    try_stim(U::Terran_Marine,O::AttackUnit,fp8::integer(19),fp8::integer(100),0,0,0,false);
    try_stim(U::Terran_Marine,O::AttackUnit,fp8::integer(40),fp8::integer(50)+128_fp8,49,0,0,true);
    try_stim(U::Terran_Marine,O::AttackUnit,fp8::integer(40),fp8::integer(50),49,0,0,false);
    try_stim(U::Terran_Marine,O::AttackUnit,fp8::integer(40),fp8::integer(100),0,6,12,true);
    try_stim(U::Terran_Marine,O::AttackUnit,fp8::integer(40),fp8::integer(100),0,6,0,false);
}
static void warnings_and_legacy() {
    fresh();auto& c=engine();auto* defiler=spawn(U::Zerg_Defiler,{1800,1500});auto* marine=spawn(U::Terran_Marine,{1850,1500},0);
    c.events_seeded=true;c.spectator=false;c.my_player=0;c.screen_pos={0,0};c.alert_cooldown=0;
    auto hp=marine->hp;c.plague(marine->position,defiler);
    check(marine->plague_timer==75 && marine->hp==hp && c.alert_cooldown==0 && marine->last_attacking_player==1,"#256 Plague cast");
    c.unit_deal_damage(marine,fp8::integer(1),defiler,1);check(c.alert_cooldown==100,"#256 Real attack warning");
    auto& game=const_cast<game_state&>(c.game_st);game.retail_parity224=false;
    auto* mine=spawn(U::Terran_Vulture_Spider_Mine,{1100,1000});order(mine,O::SpiderMine);mine->order_state=6;mine->order_signal=1;
    int losses=c.score_lost[1];c.order_SpiderMine(mine);check(c.score_lost[1]==losses+1,"223 casualty compatibility");
    auto* ling=spawn(U::Zerg_Zergling,{820,950});c.st.players[1].controller=player_t::controller_computer_game;
    order(ling,O::EnterNydusCanal);c.order_EnterNydusCanal(ling);check(ling->order_type->id==O::Guard,"223 idle compatibility");
    auto* wraith=spawn(U::Terran_Wraith,{920,890});research(1,T::Cloaking_Field);wraith->energy=fp8::integer(70);
    c.unit_deal_damage(wraith,fp8::integer(1),marine,0);check(wraith->secondary_order_type->id!=O::Cloak,"223 cloak compatibility");
}
int main(int argc,char** argv) {
    if(argc<2)return 2;
    try {
        std::string p=argv[1];open_archive(0,p+"/StarDat.mpq");open_archive(1,p+"/BrooDat.mpq");open_archive(2,p+"/patch_rt.mpq");
        std::string section=argc>2?argv[2]:"all";
        if(section=="all"||section=="ammo")ammunition();
        if(section=="all"||section=="map")map_removals();
        if(section=="all"||section=="ai")ai_orders();
        if(section=="all"||section=="reactive")reactive_orders();
        if(section=="all"||section=="warnings")warnings_and_legacy();
        if(section=="all"||section=="island")island_order(p);
        close_game();
        std::cout<<"PASS "<<checks<<" combat/order checks\n";return 0;
    }catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<"\n";return 1;}
}
