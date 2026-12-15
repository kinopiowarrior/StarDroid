// Build with the same native integration flags as retail_ai222. Supply the core
// MPQ directory and, optionally, the Brood War CD archive for the actual mission.
#include "retail_ai_fixture.h"

static campaign_ai::thread run_script(int owner, std::initializer_list<uint8_t> code,
                                      xy position={}, int town=0) {
    auto& g=*g_campaign;
    auto& file=g.scripts[0];
    file.assign(4,0);
    file.insert(file.end(),code);
    file.push_back(36);
    file[0]=uint8_t(file.size());
    file[1]=uint8_t(file.size()>>8);
    campaign_ai::thread t{};
    t.owner=owner;t.pc=4;t.town_index=town;t.has_town197=true;t.pos=position;
    t.script_area197=g.square_at(position,8);
    g.ai_run(t);
    return t;
}

static void campaign_orders() {
    start222();
    auto& g=*g_campaign;
    const int player=2,enemy=5;
    auto* marine=place222(UnitTypes::Terran_Marine,player);
    for(auto& stance:g.st.alliances[player])stance=1;
    g.st.alliances[player][enemy]=0;
    place222(UnitTypes::Zerg_Lair,enemy);
    auto owns_hatch=[&](){
        g.st.current_minerals[player]=0;
        run_script(player,{93,131,0,10,0,36,82});
        return g.st.current_minerals[player]==2000;
    };
    need89(!owns_hatch(),"Lair counted as enemy Hatchery");
    place222(UnitTypes::Zerg_Hatchery,enemy);
    need89(owns_hatch(),"active enemy Hatchery missing");

    for(uint8_t op:{41,81,85,86}) {
        g.set_unit_order(marine,g.get_order_type(Orders::Guard));
        run_script(player,{op},marine->position+xy{0,128});
        need89(marine->order_type->id==Orders::Guard,"order escaped trigger rectangle");
    }
    run_script(player,{81},marine->position);
    need89(marine->order_type->id==Orders::AIPatrol,"patrol missed authored location");
    g.st.alliances[enemy][player]=g.st.alliances[player][enemy]=0;
    g.st.current_minerals[player]=0;
    run_script(player,{37,82});
    need89(g.st.players[player].controller==player_t::controller_rescue_passive &&
           g.st.alliances[player][enemy]==1 && g.st.alliances[enemy][player]==1 &&
           g.st.current_minerals[player]==2000,"rescue did not reset diplomacy and continue");

    for (int id:{1,8,16,21,51,99,100,104}) {
        const int owner=6;
        auto type=UnitTypes(id);
        const auto* ut=g.get_unit_type(type);
        auto tech=g.unit_is_wraith(ut)?TechTypes::Cloaking_Field:TechTypes::Personnel_Cloaking;
        g.st.game->tech_available[owner][tech]=true;
        g.st.tech_researched[owner][tech]=true;
        for(int y=160;y<1700 && !find89(type,owner);y+=160)
            for(int x=160;x<1700 && !find89(type,owner);x+=160)
                if(g.unit_type_can_fit_at(ut,{x,y}))
                    run_script(owner,{108,uint8_t(id),0,uint8_t(x),uint8_t(x>>8),uint8_t(y),uint8_t(y>>8)});
        auto* unit=find89(type,owner);
        need89(unit && g.u_cloaked(unit) && g.u_requires_detector(unit) &&
               unit->secondary_order_type->id==Orders::Cloak,"script-created Ghost/Wraith family cloak");
    }
}

static void interpreter() {
    start222();
    auto& g=*g_campaign;
    const int p=2;
    g.st.lcg_rand_state=2;
    run_script(p,{105,0x15,0xcd,0x5b,7});
    need89(g.ai_random==123456789 && g.st.lcg_rand_state==2,"script seed changed active simulation stream");
    trigger::action random{};random.type=13;random.num_n=11;
    g.on_scenario_action(p,random);
    need89(g.switches[0] && g.st.lcg_rand_state==45390955,"switch after setup reseed diverged");
    place222(UnitTypes::Terran_Firebat,p);
    auto* marine=place222(UnitTypes::Terran_Marine,p);
    run_script(p,{92});
    const int region_id=int(g.get_region_at(marine->position)->index);
    const auto region=g.ai_region112(p,region_id);
    need89(region.state==5 && (region.flags&65)==65,"Guard All missed occupied region");
    g.ai_refresh_regions112(p);
    const auto refreshed=g.ai_region112(p,region_id);
    need89(refreshed.state==5 && (refreshed.flags&1),"refresh discarded guard assignment");
    g.st.current_minerals[p]=0;
    run_script(p,{12,30,0,0,13,82});
    need89(g.st.current_minerals[p]==2000,"attack preparation held script");
    run_script(p,{31,1});need89(!g.towns[p].wave[0],"suicide failed to clear prepared force");
    for(uint8_t n:{63,64}){
        run_script(p,{12,n,0,0});need89(!g.towns[p].wave[0],"accepted an oversized single batch");
    }
    g.extra_towns[p].emplace_back();
    run_script(p,{12,40,0,0});
    run_script(p,{12,40,32,0},{},1);
    need89(g.towns[p].wave[0]==40 && g.towns[p].wave[32]==23,"cross-town 63-unit roster");
    g.st.current_minerals[p]=-100;g.st.current_gas[p]=500;run_script(p,{82});
    need89(g.st.current_minerals[p]==1900 && g.st.current_gas[p]==500,"signed Give Money bounds");
    for(uint8_t op:{9,10,78,62,76}){
        auto waiting=run_script(p,{op,1,12,0});
        need89(!waiting.done && waiting.pc==4 && waiting.wake==g.ai_clock+31,"wait retry tick");
    }
    place222(UnitTypes::Terran_Siege_Tank_Tank_Mode,p);
    need89(run_script(p,{78,1,30,0}).done,"mobile tank missing from Siege Mode quota");
    place222(UnitTypes::Zerg_Lair,p);
    need89(!run_script(p,{78,1,131,0}).done,"Lair satisfied Wait Train Hatchery");
    need89(!run_script(p,{9,1,0,0}).done,"field Marine satisfied Wait Build");
    auto* unassigned=place222(UnitTypes::Terran_Barracks,p);
    need89(!run_script(p,{9,1,111,0}).done,"unassigned building satisfied a town wait");
    g.ai_attach_town_unit223(p,g.towns[p],unassigned);
    need89(run_script(p,{9,1,111,0}).done,"assigned town building did not satisfy Wait Build");
    for(auto race:{race_t::terran,race_t::zerg,race_t::protoss}) {
        g.st.players[p].race=race;
        const uint8_t worker=uint8_t(kit_for(race).worker);
        for(uint8_t op:{9,10}){
            g.towns[p].resource_area223=0;
            need89(!run_script(p,{op,12,worker,0}).done,"unassigned town lost worker quota");
            g.towns[p].resource_area223=249;
            need89(run_script(p,{op,12,worker,0}).done,"depleted town retained worker quota");
        }
    }

    auto& script=g.scripts[0];
    script.assign(74,35);script[0]=74;script[1]=script[2]=script[3]=0;script[72]=82;script[73]=36;
    campaign_ai::thread long_script;long_script.owner=p;long_script.pc=4;g.st.current_minerals[p]=0;
    g.ai_run(long_script);
    need89(long_script.done && g.st.current_minerals[p]==2000,"long script yielded before its first wait");
    script.assign(36,36);script[0]=36;script[1]=script[2]=script[3]=0;
    uint8_t nested[]={64,11,0,82,36,36,36,64,15,0,65,65};
    std::copy(std::begin(nested),std::end(nested),script.begin()+4);
    g.st.current_minerals[p]=0;campaign_ai::thread calls;calls.pc=4;calls.owner=p;g.ai_run(calls);
    need89(calls.done && !g.script_return223 && g.st.current_minerals[p]==0,"retail shared call/return slot");
    g.threads.assign(100,{});g.st.current_minerals[p]=0;g.spawned.clear();
    run_script(p,{72,8,0,82});
    need89(g.spawned.empty()&&g.st.current_minerals[p]==2000,"pool exhaustion aborted the parent script");
}

static void scheduling() {
    start222();auto& g=*g_campaign;const int p=0;
    g.st.game->start_locations[p]={320,384};
    auto& file=g.scripts[0];file.assign(108,0);
    auto put=[&](int at,uint32_t value){for(int i=0;i<4;++i)file[at+i]=uint8_t(value>>(i*8));};
    put(0,40);
    uint8_t code[]={35,2,5,0,36,54,2,5,0,36,33,36};
    std::copy(std::begin(code),std::end(code),file.begin()+4);
    const uint32_t off=0x33726554,on=0x35726554,ally=0x796c6c41;
    put(40,off);put(44,4);put(56,on);put(60,9);put(72,ally);put(76,14);
    g.st.players[p].controller=player_t::controller_occupied;
    g.ai_start(p,off,0);need89(g.threads.empty(),"ordinary AI allowed on human slot");
    need89(g.ai_trigger_allowed223(p,0x3069562bu)&&!g.ai_trigger_allowed223(p,ally),"permission exception for shared vision");
    g.st.players[p].controller=player_t::controller_computer_game;
    g.ai_start(p,off,0);g.ai_start(p,on,0);
    need89(g.threads.size()==2 && g.threads[0].pos==xy{},"locationless trigger started at player spawn");
    g.ai_tick();need89(!g.request_policies112[p].default_build,"oldest script ran first");
    auto* target=place222(UnitTypes::Terran_Marine,5);
    g.st.locations.resize(1);g.st.locations[0].area=g.square_at(target->position,8);
    g.st.alliances[p][5]=0;g.ai_start(p,ally,1);
    need89(g.st.alliances[p][5]==0,"built-in acted before the AI update");
    g.ai_tick();need89(g.st.alliances[p][5]==2,"scheduled built-in missed its real location");
}

static void town_economy() {
    start222();auto& g=*g_campaign;
    const int p=4;
    g.st.players[p].race=race_t::terran;g.st.players[p].controller=player_t::controller_computer_game;
    g.st.current_minerals[p]=0;run_script(p,{3,82},{320,320});
    need89(!g.towns[p].active&&!g.st.current_minerals[p],"eliminated owner started a town");
    auto* base=place222(UnitTypes::Terran_Command_Center,p);
    auto* barracks=place222(UnitTypes::Terran_Barracks,p);
    place222(UnitTypes::Terran_Academy,p);place222(UnitTypes::Terran_Engineering_Bay,p);
    auto* only_worker=place222(UnitTypes::Terran_SCV,p);
    const xy site=base->position+xy{192,0};
    run_script(p,{3,56},site);run_script(p,{3},site);
    auto& town=g.towns[p];
    need89(town.center==site && g.extra_towns[p].size()==1,"town merged or snapped to depot");
    run_script(p,{59,1},site,1);
    need89(g.ai_unit_town(p,only_worker)==0 && g.extra_towns[p][0].old_peons==0,"took donor's last worker");
    g.st.game->tech_available[p][TechTypes::Stim_Packs]=true;
    g.st.game->max_upgrade_levels[p][UpgradeTypes::U_238_Shells]=1;
    g.st.current_minerals[p]=g.st.current_gas[p]=150;
    run_script(p,{8,0,0,30,8,8,0,30,7,1,16,0,30});
    g.ai_spend_requests112(p,{});
    need89(g.player_is_researching(p,TechTypes::Stim_Packs) &&
           !g.player_is_upgrading(p,UpgradeTypes::U_238_Shells),"Ter8 Academy picked range before Stim");
    run_script(p,{7,1,0,0,90,7,3,0,0,20});
    need89(town.upgrades.size()==3 && town.upgrades[1].amount==1 && town.upgrades[1].priority==90 &&
           town.upgrades[2].amount==3 && town.upgrades[2].priority==20,"upgrade priorities merged");
    town.techs.clear();town.upgrades.clear();town.research_order223.clear();
    g.request_policies112[p].default_build=false;
    run_script(p,{7,1,7,0,200});g.st.current_minerals[p]=g.st.current_gas[p]=1000;
    g.ai_spend_requests112(p,{});
    need89(!g.player_is_upgrading(p,UpgradeTypes::Terran_Infantry_Weapons),"zero capacity bought worker-ID upgrade");
    town.worker_limit223=3;g.ai_spend_requests112(p,{});
    need89(g.player_is_upgrading(p,UpgradeTypes::Terran_Infantry_Weapons),"worker-ID upgrade stayed blocked with capacity");
    auto* attacker=place222(UnitTypes::Terran_Marine,0);
    g.st.alliances[p][0]=g.st.alliances[0][p]=0;
    g.weapon_deal_damage(g.get_weapon_type(WeaponTypes::Gauss_Rifle),6_fp8,1,barracks,{},attacker,0);
    run_script(p,{6,1,0,0,90});g.ai_spend_requests112(p,town.builds);
    need89(town.attacked223 && barracks->build_queue.empty(),"attacked town started normal production");
    for(int i=0;i<100;++i)g.ai_build_request112(town,7,1,20,false);
    const auto previous=town.research_order223.size();
    run_script(p,{8,1,0,90,7,1,2,0,90});
    need89(town.research_order223.size()==previous &&
           town.techs.size()+town.upgrades.size()+town.builds.size()==100,"mixed request list exceeded limit");
    const auto goals=town.research_order223;
    g.script_return223=23;
    auto save=save_game();restore_game(save);
    need89(g.towns[p].research_order223==goals && g.towns[p].attacked223 &&
           g.towns[p].worker_limit223==3 && g.script_return223==23 &&
           g.towns[p].center==site && g.extra_towns[p].size()==1,"lost AI state across save/restore");
}

static void shared_assault_production() {
    start222();auto& g=*g_campaign;const int p=2;
    g.st.players[p].race=race_t::terran;
    g.towns[p].active=true;g.towns[p].center={1400,1400};
    g.extra_towns[p].emplace_back();auto& combat=g.extra_towns[p][0];
    combat.active=true;combat.center={330,660};
    g.request_policies112[p].default_build=false;
    place222(UnitTypes::Terran_Command_Center,p);
    auto* one=place222(UnitTypes::Terran_Barracks,p);
    auto* two=place222(UnitTypes::Terran_Barracks,p);
    g.ai_attach_town_unit223(p,combat,one);g.ai_attach_town_unit223(p,combat,two);
    g.st.current_minerals[p]=g.st.current_gas[p]=1200;
    run_script(p,{12,4,32,0},combat.center,1);
    auto queued=[&](){return one->build_queue.size()+two->build_queue.size();};
    g.ai_spend_requests112(p,{});
    need89(!queued(),"assault bypassed Academy requirement");
    place222(UnitTypes::Terran_Academy,p);
    g.st.game->unit_type_allowed[p][UnitTypes::Terran_Firebat]=false;
    g.ai_spend_requests112(p,{});need89(!queued(),"assault bypassed map unit permission");
    g.st.game->unit_type_allowed[p][UnitTypes::Terran_Firebat]=true;
    g.towns[p].limits[32]=1;
    g.ai_spend_requests112(p,{});g.ai_spend_requests112(p,{});
    need89(queued()==1 && combat.trained==1,"cross-town production missed or exceeded a limited in-flight request");
    g.towns[p].limits[32]=0;
    g.ai_spend_requests112(p,{});
    need89(queued()==2 && combat.trained==2,"second available cross-town producer did not train");
}

static void harvests() {
    start222();auto& g=*g_campaign;const int owner=2;
    for(auto race:{race_t::terran,race_t::zerg,race_t::protoss}) {
        g.st.players[owner].race=race;const auto type=kit_for(race).worker;
        unit_t* worker=nullptr;for(int i=0;i<12;++i)worker=place222(type,owner);
        g.towns[owner].active=true;g.towns[owner].workers.push_back(g.get_unit_id(worker));
        auto gas=race==race_t::terran?UnitTypes::Terran_Refinery:
            race==race_t::zerg?UnitTypes::Zerg_Extractor:UnitTypes::Protoss_Assimilator;
        for(auto resource:{UnitTypes::Resource_Mineral_Field,gas}){
            auto* node=place222(resource,resource==gas?owner:11);
            for(int difficulty:{1,2}){
                g.region_policy112s[owner].difficulty=difficulty;
                node->building.resource.resource_count=24;worker->carrying_flags=0;worker->worker.resources_carried=0;
                g.unit_gather_resources_from(worker,node);
                need89(node->building.resource.resource_count==16 && worker->worker.resources_carried==7+difficulty,
                       "hard-AI harvest amount or field depletion");
            }
        }
    }
}
int main(int argc,char** argv) {
    try {
        need89(argc==2||argc==3,"Usage: retail_ai223 CORE_DIR [BroodWar.mpq]");
        core89(argv[1]);campaign_orders();interpreter();scheduling();town_economy();shared_assault_production();harvests();
        if(argc==3){
            close_game();open_archive(3,argv[2]);openbw_init_campaign(640,480,502);
            auto& g=*g_campaign;auto& rule=g.game_st.triggers.at(66).conditions[1];
            need89(rule.type==2&&rule.unit_id==231&&rule.num_n==10,"Reign of Fire lost original defeat condition");
            const auto* hatch=g.get_unit_type(UnitTypes::Zerg_Hatchery);
            unit_t* unfinished=nullptr;
            for(int y=112;!unfinished && y<g.game_st.map_height-80;y+=64)
                for(int x=112;!unfinished && x<g.game_st.map_width-80;x+=64)
                    if(g.unit_type_can_fit_at(hatch,{x,y}))unfinished=g.create_unit(hatch,{x,y},g.my_player);
            need89(unfinished && !g.u_completed(unfinished) && g.test_trigger_condition(rule,g.my_player),
                   "unfinished Hatchery prevented retail defeat");
            auto updated=save_game();
            g.st.game->retail_parity223=false;g.apply_campaign_compatibility(502);
            need89(rule.num_n==1 && !g.test_trigger_condition(rule,g.my_player),"old mission rules lost unfinished-building exception");
            auto legacy=save_game();restore_game(updated);
            auto check_rule=[](int mode,bool defeat){
                auto& game=*g_campaign;auto& c=game.game_st.triggers.at(66).conditions[1];
                return c.num_n==mode && game.test_trigger_condition(c,game.my_player)==defeat;
            };
            need89(check_rule(10,true),"new save lost the completed-building test");
            restore_game(legacy);need89(check_rule(1,false),"legacy ruleset lost previous mission behavior");
        }
        close_game();std::cout<<"PASS: 223 campaign script, mission, spending, unit, worker and save/restore controls\n";
        return 0;
    }catch(const std::exception& e){std::cerr<<e.what()<<"\n";return 1;}
}
