#define main original_hard_ai_fixture_main
#include "native_hard_ai193.cpp"
#undef main
#include <iomanip>
static void result(const char* label,bool ok){require(ok,label); std::cout<<"PASS "<<label<<std::endl;}
static void frame(){g_campaign->campaign_tick();g_ui->state_functions::next_frame();}
static unsigned listed(unit_t* u){for(auto* v:ptr(g_ui->st.cloaked_units))if(v==u)return 1;return 0;}
static void start_ums(const std::string& map){
    close_game();open_archive(3,map);int races[8]={1,1},controllers[8]={1,2};
    configured_init(640,480,0,races,controllers,0,true,false,false,nullptr,false,false,true);
}
static void timers_cloak(const std::string& path) {
    start_ums(path);
    unit_t *hero=nullptr,*lurker=nullptr,*ling=nullptr;
    for(auto* u:ptr(g_ui->st.player_units[0])) {
        if(g_ui->unit_is(u,U::Hero_Sarah_Kerrigan))hero=u;
        if(g_ui->unit_is(u,U::Zerg_Lurker))lurker=u;
        if(g_ui->unit_is(u,U::Zerg_Zergling))ling=u;
    }
    require(hero&&lurker&&ling,"Authored map unit missing");
    auto state=[&](unit_t* u){return g_ui->u_cloaked(u)&&g_ui->u_requires_detector(u)&&listed(u);};
    std::cout<<"hero at load cloak="<<g_ui->u_cloaked(hero)<<" detector="<<g_ui->u_requires_detector(hero)<<" list="<<listed(hero)<<" order="<<int(hero->secondary_order_type->id)<<std::endl;
    result("E09.preplaced-hero-at-load",state(hero));
    result("E09.preplaced-burrow",state(lurker)&&state(ling)&&g_ui->u_burrowed(lurker)&&g_ui->u_burrowed(ling));
    bool started=false,premature=false;
    int expired=-1,fire=-1,secs=-1;
    for(int i=0;i<100;++i){
        frame(); const int t=g_campaign->countdown_ms;
        if(t==3000)started=true;
        if(g_ui->st.current_minerals[0]==7&&t>0)premature=true;
        if(started&&t==0&&expired<0)expired=g_ui->st.current_frame;
        if(g_ui->st.current_minerals[0]==7&&fire<0){fire=g_ui->st.current_frame;secs=g_campaign->scenario_elapsed_seconds();}
    }
    std::cout<<"timer expiryFrame="<<expired<<" firedFrame="<<fire<<" elapsedSeconds="<<secs<<std::endl;
    result("E13.countdown-3s-conditional-reward",started&&!premature&&expired>=47&&expired<=49&&fire>=expired&&fire<=expired+3);
    std::cout<<"hero settled cloak="<<g_ui->u_cloaked(hero)<<" detector="<<g_ui->u_requires_detector(hero)<<" list="<<listed(hero)<<std::endl;
    result("E09.preplaced-hero-after-100-frames",state(hero));
    action_functions actions(g_ui->st,g_ui->current_action_state);
    g_ui->current_action_state.selection[0].clear();
    g_ui->current_action_state.selection[0].push_back(hero);
    bool accepted=actions.action_decloak(0);
    for(int f=0;f<100;++f)frame();
    std::cout<<"Hero player Decloak accepted="<<accepted<<" after100frames cloak="<<g_ui->u_cloaked(hero)<<" requiresDetector="<<g_ui->u_requires_detector(hero)<<std::endl;
    result("E09.preplaced-hero-player-decloak",accepted&&!g_ui->u_cloaked(hero)&&!g_ui->u_requires_detector(hero));
    lurker->sprite->flags|=sprite_t::flag_selected;
    int f=lurker->sprite->flags;
    g_ui->set_unit_order(lurker,g_ui->get_order_type(O::Unburrowing));
    {auto ctx=g_ui->make_thingy_setter(g_ui->iscript_unit,lurker);g_ui->order_Unburrowing(lurker);}
    result("E09.unburrow-preserves-other-sprite-flags",lurker->sprite->flags==(f&~sprite_t::flag_burrowed));
    for(int i=0;i<80;++i)frame();
    result("E09.unburrow-ends-cloak-and-detection-requirement",!g_ui->u_burrowed(lurker)&&!g_ui->u_cloaked(lurker)&&!g_ui->u_requires_detector(lurker));
}
static void fade(const std::string& map){
    setup(map,1);
    auto* ghost=add(U::Terran_Ghost,1,{400,440});
    auto* image=ghost->sprite->main_image;
    auto ctx=g_ui->make_thingy_setter(g_ui->iscript_unit,ghost);
    g_ui->cloak_unit(ghost);ghost->detected_flags=2;
    result("E09.fade-out-undetected-enemy",!g_ui->u_cloaked(ghost)&&g_ui->u_requires_detector(ghost)&&image->modifier==2&&g_ui->unit_is_undetected(ghost,0)&&!g_ui->unit_is_undetected(ghost,1));
    for(int k=0;k<32;++k)g_ui->image_update_cloak(image);
    result("E09.fully-cloaked",g_ui->u_cloaked(ghost)&&g_ui->u_requires_detector(ghost)&&image->modifier==3);
    g_ui->decloak_unit(ghost);
    result("E09.fade-in-undetected-enemy",g_ui->u_cloaked(ghost)&&!g_ui->u_requires_detector(ghost)&&g_ui->unit_is_undetected(ghost,0)&&image->modifier==4&&image->modifier_data1==8&&!(image->flags&image_t::flag_hidden));
    ghost->detected_flags|=1;
    result("E09.fade-in-detected-enemy",!g_ui->unit_is_undetected(ghost,0));
    ghost->detected_flags=2;
    for(int k=0;k<36;++k)g_ui->image_update_decloak(image);
    result("E09.decloaked-enemy-detectable",!g_ui->u_cloaked(ghost)&&!g_ui->u_requires_detector(ghost)&&!g_ui->unit_is_undetected(ghost,0)&&image->modifier==0);
}
static void groups(const std::string& map){
    setup(map,1);auto& st=g_ui->st;
    for(int n=0;n<8;++n){st.players[n].controller=n<5?player_t::controller_occupied:player_t::controller_inactive;st.players[n].victory_state=n==4?2:0;st.players[n].force=n%2+1;st.current_minerals[n]=0;}
    st.alliances[0][0]=1;st.alliances[0][1]=0;st.alliances[0][2]=2;st.alliances[0][3]=1;
    st.alliances[1][0]=2; st.alliances[2][0]=0;
    state_functions::execute_trigger_struct ets{};running_trigger rt{};running_trigger::action ra{};
    auto act=[&](int grp,int amount){trigger::action a{};a.type=26;a.num_n=8;a.group_n=grp;a.group2_n=amount;g_ui->execute_trigger_action(ets,0,rt,ra,a);};
    act(14,1);act(15,10);act(16,100);
    result("E13.foe-ally-neutral-outgoing-excludes-self",st.current_minerals[0]==0&&st.current_minerals[1]==1&&st.current_minerals[2]==10&&st.current_minerals[3]==100&&st.current_minerals[4]==0);
    act(13,300);result("E13.current-player",st.current_minerals[0]==300&&st.current_minerals[1]==1);
    act(18,400);act(19,500);result("E13.force-selectors-skip-defeated",st.current_minerals[0]==700&&st.current_minerals[1]==501&&st.current_minerals[2]==410&&st.current_minerals[3]==600&&st.current_minerals[4]==0);
    act(12,999);act(4,700);result("E13.no-player-and-explicit-defeated",st.current_minerals[0]==700&&st.current_minerals[4]==700);
    st.players[2].force=3;st.players[3].force=4;act(20,8);act(21,9);result("E13.force-three-and-four",st.current_minerals[2]==418&&st.current_minerals[3]==609);
    // Exercise the engine's live shared-army leader roster independently of
    // replay loading. Ordinary allied games use every active trigger owner.
    game_load_functions rules(st); rules.game_st.team_game=true;
    result("E13.ordinary-team-individual-owners",rules.game_st.trigger_slots195==all_player_slots);
    rules.game_st.trigger_slots195.fill(-1);
    rules.game_st.trigger_slots195[0]=1;
    rules.game_st.trigger_slots195[1]=0;
    rules.game_st.trigger_slots195[3]=3;
    st.players[0].force=2;st.players[1].force=1;st.players[2].force=1;st.players[3].force=4;
    trigger shared{}; shared.conditions[0].type=22;auto& a=shared.actions[0]; a.type=26;a.group_n=13;a.group2_n=1;a.num_n=8;
    for(int n=0;n<8;++n){st.running_triggers[n].clear();st.current_minerals[n]=0;if(n<5){st.running_triggers[n].emplace_back();st.running_triggers[n].back().t=&shared;}}
    st.trigger_timer=0;g_ui->process_triggers();
    std::cout<<"Team mode active-slot rewards: "<<st.current_minerals[0]<<","<<st.current_minerals[1]<<","<<st.current_minerals[2]<<","<<st.current_minerals[3]<<","<<st.current_minerals[4]<<std::endl;
    result("E13.team-leaders-only-iteration",st.current_minerals[0]==1&&st.current_minerals[1]==1&&st.current_minerals[2]==0&&st.current_minerals[3]==1&&st.current_minerals[4]==0);
    for(auto& r:st.running_triggers)r.clear();
}
static void opponents(const std::string& map) {
    setup(map,1);
    auto& st=g_ui->st;
    for (int p=0;p<8;++p) {
        st.players[p].controller=p<4 ? player_t::controller_occupied : player_t::controller_inactive;
        st.players[p].victory_state=0;
        st.players[p].force=p<2 ? 1 : 2;
        for (int other=0;other<8;++other) st.alliances[p][other]=p==other ? 2 : 0;
    }
    st.alliances[0][1]=st.alliances[1][0]=2;
    st.alliances[0][2]=st.alliances[2][0]=2;
    st.alliances[3][0]=2; // Only one side selected allied victory.
    auto exact=[&](int selected,int count) {
        trigger::condition c{}; c.type=14; c.group=selected; c.num_n=10; c.count_n=count;
        return g_ui->test_trigger_condition(c,0);
    };
    st.updated_opponents196=false;
    result("E13.legacy-opponents-direct-relations",exact(13,1));
    st.updated_opponents196=true;
    result("E13.opponents-mutual-allies-union",exact(13,3) && exact(1,2) && exact(2,2) && exact(3,3));
    st.players[4].controller=player_t::controller_rescue_passive;
    st.players[5].controller=player_t::controller_neutral;
    st.players[6].controller=player_t::controller_occupied;
    st.players[6].victory_state=2;
    result("E13.opponents-rescue-neutral-extra-slots",exact(4,0) && exact(5,0) && exact(8,0) && exact(11,0));
    result("E13.opponents-all-forces-and-defeated",exact(13,3) && exact(17,10) && exact(18,5) && exact(19,5));
    result("E13.opponents-empty-selector",exact(12,0) && exact(22,0));
    trigger award{};
    award.conditions[0].type=14; award.conditions[0].group=13;
    award.conditions[0].num_n=10; award.conditions[0].count_n=3;
    auto& add=award.actions[0];
    add.type=26; add.group_n=13; add.group2_n=47; add.num_n=8;
    for (auto& actions:st.running_triggers) actions.clear();
    st.running_triggers[0].emplace_back(); st.running_triggers[0].back().t=&award;
    st.trigger_timer=0; const auto before=st.current_minerals[0]; g_ui->process_triggers();
    result("E13.opponents-awards-resources-in-trigger-pass",st.current_minerals[0]==before+47);
    st.running_triggers[0].clear();
}
static void spells(const std::string& map){
    setup(map,1);
    auto* patient=add(U::Terran_Marine,0,{320,400});
    auto* medic=add(U::Terran_Medic,0,{340,400}); auto* vessel=add(U::Terran_Science_Vessel,0,{400,400});
    patient->hp-=fp8::integer(5);medic->energy=fp8::integer(40);
    g_ui->order_MedicIdle(medic);result("E08.medic-finds-patient",medic->order_type->id==O::MedicHeal&&medic->order_target.unit==patient);
    auto old=patient->hp,energy=medic->energy;medic->order_state=1;
    {auto ctx=g_ui->make_thingy_setter(g_ui->iscript_unit,medic);g_ui->order_MedicHeal(medic);}
    result("E08.medic-half-energy-per-hp",patient->hp-old==200_fp8&&energy-medic->energy==100_fp8&&patient->is_being_healed);
    old=patient->hp;patient->defensive_matrix_hp=fp8::integer(10);patient->defensive_matrix_timer=2;
    g_ui->weapon_deal_damage(g_ui->get_weapon_type(WeaponTypes::Gauss_Rifle),fp8::integer(6),1,patient,0_dir,nullptr,1);
    result("E08.matrix-before-hp",patient->hp==old-128_fp8&&patient->defensive_matrix_hp==fp8::integer(4));
    g_ui->update_unit_status_timers(patient);g_ui->update_unit_status_timers(patient);
    result("E08.matrix-expires",patient->defensive_matrix_timer==0&&patient->defensive_matrix_hp==0_fp8);
    patient->defensive_matrix_hp=fp8::integer(2);patient->defensive_matrix_timer=12;old=patient->hp;
    g_ui->weapon_deal_damage(g_ui->get_weapon_type(WeaponTypes::Gauss_Rifle),fp8::integer(6),1,patient,0_dir,nullptr,1);
    result("E08.matrix-overflow",patient->hp==old-fp8::integer(4)&&patient->defensive_matrix_hp==0_fp8&&patient->defensive_matrix_timer==0);
    g_ui->stasis_unit(patient);old=patient->hp;
    g_ui->weapon_deal_damage(g_ui->get_weapon_type(WeaponTypes::Gauss_Rifle),fp8::integer(6),1,patient,0_dir,nullptr,1);
    result("E08.stasis-blocks-damage-and-orders",g_ui->unit_is_disabled(patient)&&g_ui->u_invincible(patient)&&patient->hp==old);
    for(int i=0;i<131;++i)g_ui->update_unit_status_timers(patient);
    result("E08.stasis-restores",!g_ui->unit_is_disabled(patient)&&!g_ui->u_invincible(patient)&&patient->stasis_timer==0);
    g_ui->plague_unit(patient);old=patient->hp;
    const auto tick=fp8::integer(g_ui->get_weapon_type(WeaponTypes::Plague)->damage_amount)/76;g_ui->update_unit_status_timers(patient);
    result("E08.plague-tick",patient->hp==old-tick);
    patient->hp=tick;g_ui->update_unit_status_timers(patient);result("E08.plague-exact-lethal-threshold",patient->hp==tick);
    for(int i=0;i<80;++i)g_ui->update_unit_status_timers(patient);
    result("E08.plague-nonlethal",patient->hp>0_fp8&&patient->hp<=tick&&patient->plague_timer==0&&!g_ui->unit_dying(patient));
    auto* ov=add(U::Zerg_Overlord,1,{1040,600});auto* ling=add(U::Zerg_Zergling,1,{1040,640});auto* hydra=add(U::Zerg_Hydralisk,1,{1400,600});
    g_ui->unit_load_target(ov,ling);g_ui->unit_load_target(ov,hydra);
    require(g_ui->u_loaded(ling)&&g_ui->u_loaded(hydra),"Could not load both passengers");
    auto h1=ov->hp,h2=ling->hp,h3=hydra->hp;
    auto* w=g_ui->get_weapon_type(WeaponTypes::Irradiate);auto amount=fp8::integer(w->damage_amount)/w->cooldown;
    g_ui->irradiate_unit(ling,vessel,0);g_ui->update_unit_status_timers(ling);
    std::cout<<"Irradiate damage expected per passenger="<<amount.raw_value<<" actual source="<<(h2-ling->hp).raw_value<<" fellow="<<(h3-hydra->hp).raw_value<<" transport="<<(h1-ov->hp).raw_value<<" (1/256 HP)"<<std::endl;
    result("E08.irradiate-source-passenger",ling->hp==h2-amount);result("E08.irradiate-other-passenger",hydra->hp==h3-amount);result("E08.irradiate-spares-container",ov->hp==h1);
    auto* caster=add(U::Protoss_Dark_Archon,0,{600,840});auto* target=add(U::Terran_Marine,1,{672,840});auto* addon=add(U::Terran_Machine_Shop,1,{764,920});
    g_ui->u_set_status_flag(target,unit_t::status_flag_grounded_building);target->building.addon=addon;
    target->building.researching_type=nullptr;target->building.upgrading_type=nullptr;
    g_ui->set_unit_heading(caster,g_ui->xy_direction(target->position-caster->position));caster->energy=fp8::integer(200);
    // Match the reference order-handler fixture directly, after production warp initialization.
    caster->order_type=g_ui->get_order_type(O::CastMindControl);caster->order_target.unit=target;caster->order_target.pos=target->position;
    {auto ctx=g_ui->make_thingy_setter(g_ui->iscript_unit,caster);g_ui->set_next_target_waypoint(caster,target->sprite->position);
     std::cout<<"MindControl order="<<int(caster->order_type->id)<<" valid="<<g_ui->spell_order_valid(caster)<<" visible="<<g_ui->unit_can_see_target(caster,target)<<" range="<<g_ui->unit_target_in_range(caster,target,g_ui->unit_sight_range(caster,true))<<" heading="<<g_ui->is_facing_next_target_waypoint(caster,5_fp8)<<" occupied="<<g_ui->u_grounded_building(target)<<" spellTarget="<<(caster->order_target.unit==target)<<std::endl;
     g_ui->order_CastMindControl(caster);std::cout<<"MC owners="<<target->owner<<","<<addon->owner<<" connected="<<(target->building.addon==addon)<<" energy="<<caster->energy.raw_value<<std::endl;}
    result("E08.mind-control-transfers-grounded-synthetic-addon",target->owner==0&&addon->owner==0);
}
static void combat_wait_and_stim(const std::string& map) {
    setup(map,1);
    auto& ai=*g_campaign;
    auto* passenger=add(U::Protoss_Zealot,1,{448,560});
    const auto before=passenger->move_target.pos;
    ai.set_unit_order(passenger,ai.get_order_type(O::Pickup4),xy{1216,768});
    ai.order_pickup_wait(passenger);
    result("E11.pickup-no-transport",passenger->order_type->id!=O::Pickup4 && passenger->move_target.pos==before);
    auto* ship=add(U::Terran_Dropship,1,{736,560});
    const xy destination{1216,768};
    ai.set_unit_order(passenger,ai.get_order_type(O::Pickup4),destination);
    ai.order_pickup_wait(passenger);
    result("E11.pickup-rendezvous",passenger->order_target.unit==ship &&
        ship->order_type->id==O::PickupTransport && ship->order_target.unit==passenger);
    ai.move_unit(ship,passenger->position);
    ai.order_pickup_wait(passenger);
    result("E11.board-and-deliver",ai.u_loaded(passenger) && passenger->connected_unit==ship &&
        ship->order_type->id==O::MoveUnload && ship->order_target.pos==destination);
    setup(map,1);
    auto& original=*g_campaign;
    original.melee_ai_level=3;
    auto* marine=add(U::Terran_Marine,1,{640,640});
    auto* goliath=add(U::Terran_Goliath,0,{688,640});
    original.st.tech_researched[1][TechTypes::Stim_Packs]=true;
    original.st.game->tech_available[1][TechTypes::Stim_Packs]=true;
    for(auto* u:{marine,goliath}) u->sprite->visibility_flags=0xff;
    original.set_unit_order(marine,original.get_order_type(O::PlayerGuard));
    marine->hp=fp8::integer(20);
    original.ai_combat_abilities(1);
    result("E11.no-target-no-stim",!marine->stim_timer);
    original.set_unit_order(marine,original.get_order_type(O::AttackUnit),goliath);
    original.order_AttackUnit(marine);
    result("E11.stim-half-health",marine->hp==fp8::integer(10)&&marine->stim_timer);
    original.order_AttackUnit(marine);
    result("E11.stim-paid-once",marine->hp==fp8::integer(10));
}
int main(int argc,char** argv){try{
    require(argc==4,"Need data, flat fixture and UMS fixture");std::string data=argv[1];
    open_archive(0,data+"/StarDat.mpq");open_archive(1,data+"/BrooDat.mpq");open_archive(2,data+"/patch_rt.mpq");
    timers_cloak(argv[3]);fade(argv[2]);groups(argv[2]);opponents(argv[2]);spells(argv[2]);combat_wait_and_stim(argv[2]);close_game();
}catch(const std::exception& e){std::cerr<<"ERROR "<<e.what()<<std::endl;return 2;}}
