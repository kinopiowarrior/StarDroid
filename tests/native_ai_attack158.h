// Real interpreter, units, attack manager, simulation and save codec.
// Included by native_ai158.cpp after native_ums_integration89.cpp.
static void attack_init158() {
    close_game();open_archive(3,"app/src/main/assets/native/weave.scx");
    g_skirmish_expansion=true;mp_slot slot{0,race_t::zerg};
    init_game(640,480,0,&slot,1,false,1);
    need89(g_campaign!=nullptr,"Attack fixture has no campaign runtime");
    auto& a=*g_campaign;a.melee_ai=true;a.melee_ai_level=3;
    a.threads.clear();a.spawned.clear();a.towns={};a.extra_towns={};
    a.region_policy112s={};a.regions112={};a.resource_guards97={};a.assaults158={};
    a.request_policies112={};a.pending_spending112={};a.defence_regions97={};
    a.defence_lists96={};a.defence_scripted97={};a.defence_alerts={};
    a.ai_clock=0;a.ai_error.clear();a.towns[1].active=true;
    a.towns[1].center={320,320};a.request_policies112[1].default_build=false;
    g_ui->competitive=false;g_ui->rep_on=false;
    for(int p=0;p<12;++p)g_ui->st.alliances[1][p]=1;
    g_ui->st.alliances[1][6]=0;
    g_ui->st.players[1].controller=player_t::controller_computer_game;
    g_ui->st.players[1].race=race_t::terran;
    g_ui->st.current_minerals[1]=0;g_ui->st.current_gas[1]=0;
}
static unit_t* attack_unit158(int type,int owner=1,int fromx=96) {
    auto* ut=g_ui->get_unit_type(UnitTypes(type));
    for(int y=96;y<int(g_ui->game_st.map_height)-96;y+=64)
        for(int x=fromx;x<int(g_ui->game_st.map_width)-96;x+=64) {
            xy at{x,y};if(!g_ui->unit_type_can_fit_at(ut,at))continue;
            bool free=true;
            for(auto* u:g_ui->find_units(g_ui->square_at(at,80)))if(!g_ui->unit_dying(u))free=false;
            if(free)if(auto* u=g_ui->create_initial_unit(ut,at,owner))return u;
        }
    throw std::runtime_error("Cannot place native attack fixture unit");
}
static campaign_ai::thread attack_code158(std::initializer_list<uint8_t> code) {
    auto& bytes=g_campaign->scripts[0];bytes={0,0,0,0};
    bytes.insert(bytes.end(),code.begin(),code.end());
    uint32_t end=bytes.size();for(unsigned i=0;i<4;++i)bytes[i]=uint8_t(end>>(i*8));
    campaign_ai::thread t;t.owner=1;t.pc=4;t.pos=g_campaign->towns[1].center;
    return t;
}
static void attack_empty158() {
    attack_init158();attack_unit158(106,6,1500);
    auto t=attack_code158({14,36});g_campaign->ai_run(t);
    need89(t.done&&g_campaign->region_policy112s[1].attack_phase==0,
        "Empty initial attack_do stalled stock script");
    need89(g_campaign->towns[1].attacks==0,"Empty attack was counted as launched");
}
static void attack_prepare158() {
    attack_init158();attack_unit158(106,6,1500);
    auto t=attack_code158({12,1,0,0,13,2,60,0,36});g_campaign->ai_run(t);
    need89(!t.done&&t.pc==12&&t.wake==60,
        "attack_prepare blocked the following build-script instruction");
    need89(g_campaign->region_policy112s[1].attack_phase==1
        &&g_campaign->towns[1].attackers.empty(),"Zero-recruit preparation was forgotten");
    auto* marine=attack_unit158(0);const auto id=g_ui->get_unit_id(marine);
    g_campaign->ai_clock=24;g_campaign->ai_attack_tick112(1);
    need89(std::find(g_campaign->towns[1].attackers.begin(),g_campaign->towns[1].attackers.end(),id)
        !=g_campaign->towns[1].attackers.end(),"Later completed unit did not join prepared force");
    const auto started=g_campaign->region_policy112s[1].started;
    g_campaign->ai_attack112(1);
    need89(g_campaign->region_policy112s[1].started==started,
        "Repeated preparation reset its deadline");
}
static void attack_timeout158() {
    attack_init158();attack_unit158(106,6,1500);
    auto t=attack_code158({12,1,0,0,14,36});g_campaign->ai_run(t);
    need89(!t.done&&t.wake==30&&t.pc==8,"Nonempty attack_do failed to wait for grouping");
    g_campaign->threads.push_back(t);
    // ai_run retries every30 frames before the attack manager runs every24.
    // At1800 the wait retries first; phase2 must survive the1824 manager pass
    // so the1830 retry sees the completed timeout, rather than restarting it.
    for(int i=0;i<1799;++i)native_step();
    need89(!g_campaign->threads.empty()&&g_campaign->region_policy112s[1].attack_phase==1,
        "Empty force ended before its native grouping deadline");
    native_step();
    need89(g_campaign->ai_clock==1800&&g_campaign->region_policy112s[1].attack_phase==2,
        "No-unit grouping did not reach bounded timeout");
    for(int i=0;i<30;++i)native_step();
    need89(g_campaign->threads.empty(),"Timeout was lost between30-frame script and24-frame manager ticks");
    need89(g_campaign->towns[1].attacks==0,"No-unit deadline was counted as a real launched attack");
    for(int i=0;i<72;++i)native_step();
    need89(g_campaign->region_policy112s[1].attack_phase==0,
        "Expired empty attack retained its reservation forever");
}
static void attack_clear158() {
    attack_init158();auto* marine=attack_unit158(0);attack_unit158(106,6,1500);
    g_campaign->towns[1].center=marine->position;
    auto t=attack_code158({12,1,0,0,13,11,36});g_campaign->ai_run(t);
    need89(t.done&&g_campaign->region_policy112s[1].attack_phase==0
        &&g_campaign->towns[1].attackers.empty()&&g_campaign->towns[1].wave[0]==0,
        "attack_clear failed to abort gathering");
    need89(marine->order_type->id==Orders::Move&&marine->order_target.pos==g_campaign->towns[1].center,
        "Aborted gathering failed to return its unit home");

    attack_init158();marine=attack_unit158(0);auto* enemy=attack_unit158(106,6,1500);
    g_campaign->towns[1].center=marine->position;
    t=attack_code158({12,1,0,0,13,14,2,1,0,11,36});g_campaign->ai_run(t);
    need89(!t.done&&g_campaign->region_policy112s[1].attack_phase==1,"Ready force did not enter grouping");
    g_campaign->ai_clock=24;g_campaign->ai_attack_tick112(1);
    need89(g_campaign->region_policy112s[1].attack_phase==2&&g_campaign->towns[1].attacks==1,
        "Complete gathered force waited unnecessarily for deadline");
    need89(marine->order_type->id==Orders::AttackMove&&marine->order_target.pos==enemy->position,
        "Launched force has no native attack order toward its target");
    g_campaign->ai_clock=30;g_campaign->ai_run(t);
    need89(!t.done&&t.wake==31,"attack_do failed to resume once its force launched");
    const auto order=marine->order_type->id;const auto destination=marine->order_target.pos;
    g_campaign->ai_clock=31;g_campaign->ai_run(t);
    need89(t.done&&g_campaign->towns[1].wave[0]==0,
        "attack_clear failed after assault started");
    need89(marine->order_type->id==order&&marine->order_target.pos==destination,
        "attack_clear replaced an already launched unit's assault order");
}
static void attack_tanks158() {
    for(int requested:{5,30})for(int actual:{5,30}) {
        attack_init158();auto* tank=attack_unit158(actual);attack_unit158(106,6,1500);
        const auto id=g_ui->get_unit_id(tank);g_campaign->towns[1].center=tank->position;
        auto t=attack_code158({12,1,uint8_t(requested),0,13,36});g_campaign->ai_run(t);
        need89(t.done&&g_campaign->towns[1].attackers.size()==1
            &&g_campaign->towns[1].attackers.front()==id,
            "Attack tank request did not accept both tank-mode aliases");
        g_campaign->ai_clock=24;g_campaign->ai_attack_tick112(1);
        need89(g_campaign->region_policy112s[1].attack_phase==2,
            "Tank-mode alias was recruited but not counted as a complete force");
    }
}
static void attack_save158() {
    attack_init158();auto* marine=attack_unit158(0);attack_unit158(106,6,1500);
    const auto id=g_ui->get_unit_id(marine);const auto start=marine->position;
    g_campaign->towns[1].center=marine->position;
    auto t=attack_code158({12,1,0,0,13,14,11,36});g_campaign->ai_run(t);
    g_campaign->threads.push_back(t);
    auto saved=save_game();const auto initial=sync89();
    for(int i=0;i<96;++i)native_step();const auto expected=sync89();
    need89(g_ui->get_unit(id)&&g_ui->get_unit(id)->position!=start,
        "Prepared unit never physically moved after attack launch");
    need89(g_campaign->threads.empty()&&g_campaign->towns[1].attacks==1,
        "Saved attack script failed to finish one real launch");
    restore_game(saved);need89(sync89()==initial,"Saved grouping state lost fields immediately on restore");
    for(int i=0;i<96;++i)native_step();
    need89(sync89()==expected,"Saved attack/script/native movement continuation diverged");

    attack_init158();attack_unit158(106,6,1500);
    t=attack_code158({12,1,0,0,14,36});g_campaign->ai_run(t);g_campaign->threads.push_back(t);
    for(int i=0;i<900;++i)native_step();saved=save_game();
    for(int i=0;i<1000;++i)native_step();const auto emptyExpected=sync89();
    need89(g_campaign->threads.empty(),"Empty saved force did not time out");
    restore_game(saved);for(int i=0;i<1000;++i)native_step();
    need89(sync89()==emptyExpected,"Empty grouping deadline changed across save/restore");
}
static void attack_retired_recovery158() {
    for(int type:{5,103}) {
        attack_init158();auto* unit=attack_unit158(type);attack_unit158(106,6,1500);
        const auto id=g_ui->get_unit_id(unit);g_campaign->towns[1].center=unit->position;
        g_ui->st.tech_researched[1][TechTypes::Tank_Siege_Mode]=true;
        auto t=attack_code158({12,1,uint8_t(type),0,13,14,11,36});g_campaign->ai_run(t);
        g_campaign->ai_clock=24;g_campaign->ai_attack_tick112(1);
        g_campaign->ai_clock=30;g_campaign->ai_run(t);
        need89(t.done&&g_campaign->assaults158[1].size()==1
            &&g_campaign->assaults158[1][0].units.size()==1
            &&g_campaign->assaults158[1][0].units[0]==id,
            "attack_clear discarded the launched army's movement/combat tracking");
        // Use actual native siege/burrow actions and animation completion to
        // reproduce a surviving assault unit after its nearby fight ended.
        action_functions actions(g_ui->st,g_campaign->ai_actions);actions.action_select(1,unit);
        need89(type==5?actions.action_siege(1,false):actions.action_burrow(1,false),
            "Retired assault fixture failed to enter native siege/burrow action");
        for(int i=0;i<96;++i)g_campaign->state_functions::next_frame();
        unit=g_ui->get_unit(id);
        need89(unit&&(type==5?g_ui->unit_is_sieged_tank(unit):g_ui->u_burrowed(unit)),
            "Retired unit never completed its native siege/burrow animation");
        if(type==5)g_campaign->ai_tanks(1);else g_campaign->ai_lurkers(1);
        need89(unit->order_type->id==(type==5?Orders::Unsieging:Orders::Unburrowing),
            "Cleared assault's surviving tank/lurker stayed immobile after combat");
        const auto before=unit->position;
        for(int i=0;i<160;++i)native_step();unit=g_ui->get_unit(id);
        need89(unit&&!g_ui->unit_dying(unit)
            &&(type==5?g_ui->unit_is_unsieged_tank(unit):!g_ui->u_burrowed(unit)),
            "Cleared assault's recovery action never finished");
        need89(unit->position!=before,"Recovered retired tank/lurker did not continue its attack physically");
    }
}
static void attack_independent_waves158() {
    attack_init158();auto* old=attack_unit158(0);auto* enemy=attack_unit158(106,6,1500);
    const auto oldId=g_ui->get_unit_id(old),oldTarget=g_ui->get_unit_id(enemy);
    g_campaign->towns[1].center=old->position;
    auto t=attack_code158({12,1,0,0,13,14,11,36});g_campaign->ai_run(t);
    g_campaign->ai_clock=24;g_campaign->ai_attack_tick112(1);
    g_campaign->ai_clock=30;g_campaign->ai_run(t);
    need89(g_campaign->assaults158[1].size()==1,"First launched wave was not retained after clear");
    auto* next=attack_unit158(0);auto* nextEnemy=attack_unit158(106,6,800);
    const auto nextId=g_ui->get_unit_id(next),nextTarget=g_ui->get_unit_id(nextEnemy);
    t=attack_code158({12,1,0,0,13,14,11,36});g_campaign->ai_run(t);
    need89(!t.done&&g_campaign->region_policy112s[1].attack_phase==1,
        "Retired assault blocked independent new-wave preparation");
    need89(g_campaign->towns[1].attackers.size()==1&&g_campaign->towns[1].attackers[0]==nextId,
        "New wave stole a unit already assigned to a retired assault");
    need89(g_campaign->region_policy112s[1].target_unit==nextTarget
        &&g_campaign->assaults158[1][0].target_unit==oldTarget,
        "New wave overwrote the older assault's independent target");
    need89(old->order_type->id==Orders::AttackMove&&old->order_target.pos==enemy->position,
        "New-wave preparation recalled the older assault");
    g_campaign->threads.push_back(t);
    auto saved=save_game();const auto initial=sync89();
    std::vector<uint64_t> hashes;
    for(int i=0;i<160;++i){native_step();hashes.push_back(sync89());}
    need89(g_campaign->threads.empty()&&g_campaign->assaults158[1].size()==2,
        "Second wave failed to launch independently of the first assault");
    std::set<uint32_t> ids;
    for(const auto& group:g_campaign->assaults158[1])for(auto unitId:group.units)
        need89(ids.insert(unitId.raw_value).second,"A unit belongs to two retired assaults");
    need89(ids.count(oldId.raw_value)&&ids.count(nextId.raw_value),"Independent assaults lost live units");
    restore_game(saved);need89(sync89()==initial,"Schema23 omitted an active retired assault field");
    for(int i=0;i<160;++i){native_step();need89(sync89()==hashes[i],"Concurrent assault save replay diverged");}
    enemy=g_ui->get_unit(oldTarget);need89(enemy!=nullptr,"Original target vanished before retarget fixture");
    g_ui->kill_unit(enemy);g_ui->order_Die(enemy);
    for(int i=0;i<48;++i)native_step();
    bool retargeted=false;
    for(const auto& group:g_campaign->assaults158[1])
        if(std::find(group.units.begin(),group.units.end(),oldId)!=group.units.end())
            retargeted=group.target_unit==nextTarget;
    need89(retargeted,"Retired assault did not retarget after its original enemy was destroyed");
}
static void attack_invalid_saves158() {
    attack_init158();auto* marine=attack_unit158(0);attack_unit158(106,6,1500);
    g_campaign->towns[1].center=marine->position;
    auto t=attack_code158({12,1,0,0,13,14,11,36});g_campaign->ai_run(t);
    g_campaign->ai_clock=24;g_campaign->ai_attack_tick112(1);
    g_campaign->ai_clock=30;g_campaign->ai_run(t);
    need89(g_campaign->assaults158[1].size()==1,"Invalid-state fixture has no retired assault");
    const auto valid=g_campaign->assaults158;
    const auto live=g_campaign->towns[1].attackers;
    auto rejected=[&](auto mutate,const char* why) {
        mutate();bool failed=false;
        try{save_game();}catch(const std::exception&){failed=true;}
        g_campaign->assaults158=valid;g_campaign->towns[1].attackers=live;
        need89(failed,why);
    };
    rejected([&]{g_campaign->assaults158[1].push_back(valid[1][0]);},
        "Duplicate unit across retired groups was accepted");
    rejected([&]{g_campaign->towns[1].attackers.push_back(valid[1][0].units[0]);},
        "Duplicate unit across live and retired force was accepted");
    rejected([&]{g_campaign->assaults158[1][0].target={-1,0};},
        "Out-of-map retired assault target was accepted");
    rejected([&]{g_campaign->assaults158[1][0].last_progress=-1;},
        "Negative retired assault progress time was accepted");
    rejected([&]{g_campaign->assaults158[1][0].last_progress=g_campaign->ai_clock+1;},
        "Future retired assault progress time was accepted");
    rejected([&]{g_campaign->assaults158[1][0].units.clear();},
        "Empty retired assault group was accepted");
    rejected([&]{g_campaign->assaults158[1][0].units.assign(1701,valid[1][0].units[0]);},
        "Oversized retired assault unit list was accepted");
    rejected([&]{
        auto& groups=g_campaign->assaults158[1];groups={valid[1][0],valid[1][0]};
        groups[0].units.clear();groups[1].units.clear();
        for(unsigned i=0;i<1701;++i)groups[i<850?0:1].units.push_back(unit_id(i+1,1));
    },"Aggregate retired assault units exceeded the owner capacity");
    rejected([&]{g_campaign->assaults158[1][0].units[0]={};},
        "Null retired assault unit reference was accepted");

    auto good=save_game();const auto before=sync89();
    auto group=valid[1][0];std::vector<uint8_t> encoded,prefix;
    native_save::Codec groupCodec(false,encoded,g_ui->st);groupCodec.io(group);
    native_save::Codec prefixCodec(false,prefix,g_ui->st);prefixCodec.fields(group.target,group.target_unit);
    auto found=std::search(good.begin(),good.end(),encoded.begin(),encoded.end());
    need89(found!=good.end(),"Cannot locate serialized assault record for invalid-save fixture");
    need89(std::search(found+1,good.end(),encoded.begin(),encoded.end())==good.end(),
        "Serialized assault fixture is not unique");
    const size_t offset=size_t(found-good.begin())+prefix.size();auto bad=good;
    const uint64_t future=uint64_t(g_campaign->ai_clock)+1;
    for(unsigned i=0;i<8;++i)bad[offset+i]=uint8_t(future>>(8*i));
    const uint64_t checksum=native_save::hash_bytes(bad.data(),bad.size()-8);
    for(unsigned i=0;i<8;++i)bad[bad.size()-8+i]=uint8_t(checksum>>(8*i));
    native_save::verify(bad); // This must reach semantic candidate validation.
    bool failed=false;try{restore_game(bad);}catch(const std::exception&){failed=true;}
    need89(failed,"Checksum-valid malformed assault save was accepted");
    need89(sync89()==before&&save_game()==good,
        "Rejected malformed assault restore changed the running game");
}
static void attack_regressions158() {
    const int before=checks89;
    attack_empty158();attack_prepare158();attack_timeout158();attack_clear158();
    attack_tanks158();attack_save158();attack_retired_recovery158();attack_independent_waves158();
    attack_invalid_saves158();
    need89(g_campaign->ai_error.empty(),"Native attack regressions raised an interpreter error");
    std::cout<<"PASS Original attacks158: empty flush, asynchronous preparation, later recruits, "
        "30/24-frame timeout, clear before/after launch, tank aliases, physical movement, "
        "retired tank/lurker recovery, independent successive waves, retargeting and "
        "exact save continuation; checks="<<(checks89-before)<<"\n";
}
