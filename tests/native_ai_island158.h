// Actual disconnected terrain from the caller's campaign104 map. Controlled
// Original skirmish units exercise retirement, reservations and native ferrying.
static unit_t* island_unit158(UnitTypes type,int owner,xy origin) {
    const auto* ut=g_ui->get_unit_type(type);
    for(int ring=0;ring<24;++ring)for(int y=-ring;y<=ring;++y)for(int x=-ring;x<=ring;++x) {
        if(std::abs(x)!=ring&&std::abs(y)!=ring)continue;
        const xy pos=origin+xy(x*32,y*32);
        if(!g_ui->unit_type_can_fit_at(ut,pos)||(!g_ui->ut_flyer(ut)&&!g_ui->is_reachable(pos,origin)))continue;
        bool clear=true;for(auto* other:g_ui->find_units(g_ui->square_at(pos,80)))
            if(!g_ui->unit_dying(other))clear=false;
        if(!clear)continue;
        auto* u=g_ui->create_completed_unit(ut,pos,owner);need89(u,"Cannot create island fixture unit");
        if(g_ui->ut_building(u))g_ui->u_set_status_flag(u,unit_t::status_flag_grounded_building);
        g_ui->u_unset_status_flag(u,unit_t::status_flag_disabled);return u;
    }
    throw std::runtime_error("No clear original-island fixture position");
}
static void island_regressions158(const std::string& data) {
    const int before=checks89;
    close_game();open_archive(3,data+"/StarCraft.mpq");openbw_init_campaign(640,480,104);
    g_ui->competitive=false;g_ui->rep_on=false;
    const_cast<game_state&>(g_ui->game_st).triggers.clear();
    for(auto& t:g_ui->st.running_triggers)t.clear();
    unit_t* enemy=nullptr;xy home;bool haveHome=false;
    for(auto* u:ptr(g_ui->st.player_units[3]))if(g_ui->ut_resource_depot(u)){enemy=u;break;}
    for(auto* u:ptr(g_ui->st.player_units[1]))if(g_ui->unit_is(u,UnitTypes::Terran_Marine)){
        home=u->position;haveHome=true;break;
    }
    need89(enemy&&haveHome,"Missing imported campaign104 islands");
    const auto enemyId=g_ui->get_unit_id(enemy);const xy target=enemy->position;
    g_ui->u_unset_status_flag(enemy,unit_t::status_flag_invincible);
    auto& a=*g_campaign;a.threads.clear();a.spawned.clear();a.towns={};a.extra_towns={};
    a.region_policy112s={};a.regions112={};a.assaults158={};a.resource_guards97={};
    a.request_policies112={};a.pending_spending112={};a.defence_regions97={};
    a.defence_lists96={};a.defence_scripted97={};a.defence_alerts={};a.ai_error.clear();
    for(int p=0;p<12;++p){a_vector<unit_t*> remove;
        for(auto* u:ptr(g_ui->st.player_units[p]))if(u!=enemy&&!g_ui->ut_turret(u))remove.push_back(u);
        for(auto* u:remove)if(!g_ui->unit_dying(u))g_ui->kill_unit(u);
    }
    for(int i=0;i<96;++i)g_ui->state_functions::next_frame();
    a.melee_ai=true;a.melee_ai_level=3;a.ai_clock=100;a.presentation_mission=0;
    g_ui->st.players[1].race=race_t::terran;
    g_ui->st.players[1].controller=player_t::controller_computer_game;
    for(int p=0;p<12;++p)g_ui->st.alliances[1][p]=1;
    g_ui->st.alliances[1][3]=0;g_ui->outcome=0;
    for(int p=0;p<8;++p)g_ui->st.current_minerals[p]=g_ui->st.current_gas[p]=0;
    a.towns[1].active=true;a.towns[1].center=home;
    a.request_policies112[1].default_build=false;
    // Finish the launch/clear transition before enabling the transport manager.
    a.transports_off95[1]=true;
    std::vector<unit_id> cargo;
    for(int i=0;i<6;++i){auto* u=island_unit158(UnitTypes::Terran_Marine,1,home);
        need89(!g_ui->is_reachable(u,target),"Original-island cargo can walk to target");
        cargo.push_back(g_ui->get_unit_id(u));
    }
    const auto shipId=g_ui->get_unit_id(island_unit158(UnitTypes::Terran_Dropship,1,home+xy(128,128)));
    for(int i=0;i<96;++i)g_ui->state_functions::next_frame();
    auto script=attack_code158({12,6,0,0,13,14,11,36});a.ai_run(script);a.threads.push_back(script);
    for(int f=0;f<2100&&a.assaults158[1].empty();++f)native_step();
    need89(a.threads.empty()&&a.assaults158[1].size()==1
        &&a.assaults158[1][0].units.size()==6,"Island launch/clear did not retain its actual army");
    need89(a.assaults158[1][0].target_unit==enemyId&&a.assaults158[1][0].target==target,
        "Retired island force lost its own target");
    need89(a.towns[1].attackers.empty(),"Cleared island force still owns live-wave reservations");
    a.transports_off95[1]=false;
    // Ordinary launch may stop units at a disconnected target. Reproduce the
    // exact vulnerable predicate with genuine native attack orders retained by
    // a trigger/order retry while the same units already belong to the assault.
    for(auto id:cargo){auto* u=g_ui->get_unit(id);need89(u!=nullptr,"Retired island Marine vanished");
        g_ui->issue_order(u,false,g_ui->get_order_type(Orders::AttackMove),{target,nullptr});
        need89(u->order_type->id==Orders::AttackMove&&!g_ui->is_reachable(u,u->order_target.pos),
            "Retired island registration witness lacks blocked native AttackMove");
    }
    a.ai_register_blocked_attacks(1);
    need89(a.towns[1].attackers.empty(),"Blocked retired island force was registered again as live attackers");
    auto saved=save_game();const auto state=sync89();restore_game(saved);
    need89(sync89()==state,"Retired island state failed immediate save/hash restoration");
    a_vector<campaign_ai::request> requests;
    {campaign_ai::town_scope scope(*g_campaign,1,0);g_campaign->ai_airlifts(1,requests);}
    need89(g_campaign->towns[1].lifts.size()==1
        &&g_campaign->towns[1].lifts[0].transport==shipId
        &&g_campaign->towns[1].lifts[0].passengers.size()==6
        &&g_campaign->towns[1].lifts[0].target==target,
        "Retired island members did not feed a real transport job");
    std::set<uint32_t> loaded,delivered;bool loadingSaved=false,flightSaved=false;
    auto step=[&]{
        if(auto* objective=g_ui->get_unit(enemyId))objective->hp=fp8::integer(1250);
        native_step();
        for(auto id:cargo)if(auto* u=g_ui->get_unit(id)){
            if(g_ui->u_loaded(u))loaded.insert(id.raw_value);
            else if(loaded.count(id.raw_value)&&g_ui->is_reachable(u,target))delivered.insert(id.raw_value);
        }
    };
    auto continuation=[&]{
        auto snapshot=save_game();const auto initial=sync89();std::vector<uint64_t> hashes;
        for(int i=0;i<96;++i){step();hashes.push_back(sync89());}
        restore_game(snapshot);need89(sync89()==initial,"Island transport state lost fields on restore");
        for(int i=0;i<96;++i){step();need89(sync89()==hashes[i],"Island ferry saved continuation diverged");}
    };
    for(int f=0;f<6000&&delivered.size()<cargo.size();++f){
        step();
        if(!loadingSaved&&!loaded.empty()){loadingSaved=true;continuation();}
        bool flying=false;for(const auto& lift:g_campaign->towns[1].lifts)flying|=lift.phase==1;
        if(!flightSaved&&flying){flightSaved=true;continuation();}
    }
    need89(loadingSaved&&flightSaved,"Island regression never saved both loading and flight phases");
    need89(loaded.size()==cargo.size()&&delivered.size()==cargo.size(),
        "Original retired island force failed to load and land all six Marines");
    need89(g_campaign->towns[1].attackers.empty(),"Ferrying manufactured duplicate live-wave reservations");
    need89(g_campaign->ai_error.empty(),"Original retired ferry produced an AI error");
    std::cout<<"PASS Original retired island158: real campaign104 terrain, six Marines, "
        "launch/clear target, blocked reservation exclusion, native Dropship loading/landing "
        "and exact96-frame loading/flight continuations; checks="<<(checks89-before)<<"\n";
}
