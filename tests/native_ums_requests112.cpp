// Original request lifecycle regressions using caller-owned MPQ data.
#define main integration89_main
#include "native_ums_integration89.cpp"
#undef main

static void init_requests112() {
    close_game();open_archive(3,"app/src/main/assets/native/weave.scx");
    g_skirmish_expansion=true;mp_slot slot{0,race_t::zerg};init_game(640,480,0,&slot,1,false,1);
    need89(g_campaign!=nullptr,"Missing AI runtime");
    g_campaign->melee_ai=false;g_campaign->threads.clear();g_campaign->spawned.clear();
    g_campaign->towns={};g_campaign->extra_towns={};g_campaign->request_policies112={};
    g_campaign->pending_spending112={};
    g_campaign->regions112={};g_campaign->ai_clock=0;g_campaign->ai_error.clear();
    g_ui->competitive=false;g_ui->rep_on=false;
    g_ui->st.players[1].race=race_t::terran;
    g_ui->st.current_minerals[1]=10000;g_ui->st.current_gas[1]=10000;
    g_ui->st.supply_available[1][1]=fp1::integer(200);
}
static unit_t* create_requests112(UnitTypes type,int owner=1) {
    const auto* ut=g_ui->get_unit_type(type);
    for(int y=96;y<int(g_ui->game_st.map_height)-96;y+=64)for(int x=96;x<int(g_ui->game_st.map_width)-96;x+=64) {
        xy at{x,y};if(!g_ui->unit_type_can_fit_at(ut,at))continue;
        bool free=true;for(auto* u:g_ui->find_units(g_ui->square_at(at,80)))if(!g_ui->unit_dying(u))free=false;
        if(free)if(auto* u=g_ui->create_initial_unit(ut,at,owner))return u;
    }
    throw std::runtime_error("Cannot place request fixture unit");
}
static campaign_ai::thread run_requests112(std::initializer_list<uint8_t> code) {
    auto& bytes=g_campaign->scripts[0];bytes={0,0,0,0};bytes.insert(bytes.end(),code.begin(),code.end());
    const uint32_t end=bytes.size();for(unsigned i=0;i<4;++i)bytes[i]=uint8_t(end>>(8*i));
    campaign_ai::thread t;t.owner=1;t.pc=4;t.pos=g_campaign->towns[1].center;
    g_campaign->ai_run(t);return t;
}
static void train112() {
    init_requests112();auto* barracks=create_requests112(UnitTypes::Terran_Barracks);
    auto& a=g_campaign->towns[1];a.active=true;a.center=barracks->position;
    auto t=run_requests112({76,1,0,0,36});
    need89(!t.done&&t.pc==4&&t.wake==30,"train did not wait/retry at original30-frame cadence");
    need89(g_campaign->request_policies112[1].wanted_unit==0&&a.builds.empty(),"train became a permanent build goal");
    const int before=g_ui->st.current_minerals[1];g_campaign->ai_wanted_production112(1);
    need89(!barracks->build_queue.empty()&&g_ui->st.current_minerals[1]<before,"train did not start paid real production");
    need89(g_campaign->request_policies112[1].wanted_unit==-1,"Wanted slot was not consumed");
    need89(g_campaign->ai_owned_count112(1,0)==0,"Owned count counted a prospective queue");
    auto* marine=create_requests112(UnitTypes::Terran_Marine);
    need89(run_requests112({76,1,0,0,36}).done,"train failed to continue at actual owned threshold");
    g_ui->kill_unit(marine);g_ui->order_Die(marine);
    need89(a.builds.empty()&&g_campaign->request_policies112[1].wanted_unit==-1,"Completed train retained a replacement request");
    need89(run_requests112({70,2,0,0,36}).done,"do_morph incorrectly blocked its thread");
    need89(g_campaign->request_policies112[1].wanted_unit==0,"do_morph did not set one-shot wanted slot");
    run_requests112({70,2,8,0,36});
    need89(g_campaign->request_policies112[1].wanted_unit==8,"Wanted slot was not player-wide last-write-wins");
    g_campaign->ai_wanted_production112(1);
    need89(g_campaign->request_policies112[1].wanted_unit==-1,"Unserviceable one-shot wanted request persisted");
    std::cout<<"PASS original train/do_morph: real paid queues, exact owned counts,30-frame retry,nonblocking one-shot morph,no replacement goal\n";
}
static void requests112() {
    init_requests112();auto& a=g_campaign->towns[1];a.active=true;a.center={320,320};
    run_requests112({6,2,111,0,45,69,3,0,0,36});
    need89(a.builds.size()==1&&a.builds[0].priority==45,"build priority was lost");
    need89(a.player_needs112.size()==1&&a.player_needs112[0].priority==80,"player_need did not use original global request priority80");
    run_requests112({6,31,111,0,45,69,255,0,0,36});
    need89(a.builds.size()==1&&a.player_needs112.size()==1,"Packed request quantity above30 was accepted");
    g_campaign->extra_towns[1].push_back({});g_campaign->extra_towns[1][0].active=true;
    g_campaign->extra_towns[1][0].center={2000,2000};
    for(int i=0;i<3;++i)create_requests112(UnitTypes::Terran_Marine);
    a_vector<campaign_ai::request> pending;g_campaign->ai_player_need_requests112(1,a,pending);
    need89(pending.empty(),"player_need ignored owned units outside requesting town");
    for(int i=0;i<105;++i)g_campaign->ai_build_request112(a,7,1,50,true);
    need89(a.builds.size()+a.player_needs112.size()==100,"Town packed request capacity was not100");
    g_campaign->ai_validate_requests112();
    auto before=sync89();g_campaign->request_policies112[1].wanted_unit=8;
    need89(sync89()!=before,"Wanted slot missing from sync hash");
    auto saved=save_game();const auto expected=sync89();
    g_campaign->request_policies112={};a.player_needs112.clear();restore_game(saved);
    need89(sync89()==expected&&g_campaign->request_policies112[1].wanted_unit==8
        &&g_campaign->towns[1].player_needs112.size()==99,"Request continuation lost across save/restore");
    g_campaign->request_policies112[1].wanted_unit=228;bool rejected=false;
    try{g_campaign->ai_validate_requests112();}catch(const std::runtime_error&){rejected=true;}
    need89(rejected,"Invalid wanted-unit state accepted");
    std::cout<<"PASS original build/player_need:town slots100,quantity30,priority80,globalcounts,saved continuations,sync hashes,invalid state\n";
}
static void defaults112() {
    init_requests112();auto* barracks=create_requests112(UnitTypes::Terran_Barracks);
    auto& a=g_campaign->towns[1];a.active=true;a.center=barracks->position;
    run_requests112({35,36});g_campaign->ai_default_production112(1);
    need89(barracks->build_queue.empty(),"defaultbuild_off did not suppress default production");
    run_requests112({54,75,255,0,0,75,255,1,0,36});g_campaign->ai_default_production112(1);
    need89(barracks->build_queue.empty(),"define_max255 did not prohibit fallback roster");
    run_requests112({75,0,0,0,36});g_ui->st.current_minerals[1]=599;g_campaign->ai_default_production112(1);
    need89(barracks->build_queue.empty(),"Default production bypassed600mineral reserve");
    g_ui->st.current_minerals[1]=600;g_ui->st.current_gas[1]=299;g_campaign->ai_default_production112(1);
    need89(barracks->build_queue.empty(),"Default production bypassed300gas reserve");
    g_ui->st.current_gas[1]=300;g_campaign->ai_default_production112(1);
    need89(!barracks->build_queue.empty()&&barracks->build_queue.front()->id==UnitTypes::Terran_Marine
        &&g_ui->st.current_minerals[1]==550,"Default production did not train paid original Marine fallback");
    g_ui->cancel_build_queue(barracks);auto* second=create_requests112(UnitTypes::Terran_Barracks);
    g_ui->st.current_minerals[1]=600;g_campaign->ai_default_production112(1);
    need89(int(!barracks->build_queue.empty())+int(!second->build_queue.empty())==1,
        "Default reserve was checked once instead of before each producer");
    auto fatal=run_requests112({40,82,36});need89(fatal.done&&!g_campaign->ai_error.empty(),"fatal_error was silently ignored");
    need89(g_ui->st.current_minerals[1]==550,"Fatal script continued executing");
    std::cout<<"PASS default_build:toggle,600/300reserve,original Marine fallback,define_max0/255,paid resources,controlled fatal_error\n";
}
static void farms112() {
    init_requests112();auto& a=g_campaign->towns[1];a.active=true;
    g_ui->st.supply_available[1][1]=fp1::integer(10);g_ui->st.supply_used[1][1]=fp1::from_raw(8);
    a_vector<campaign_ai::request> req;g_campaign->ai_supply_requests112(1,req);
    need89(req.size()==1&&req[0].type==109,"farms_timing missed below13halfsupply boundary");
    run_requests112({50,36});req.clear();g_campaign->ai_supply_requests112(1,req);
    need89(req.empty(),"farms_notiming still built an advance supply structure");
    g_ui->st.supply_used[1][1]=fp1::integer(10);g_campaign->ai_supply_requests112(1,req);
    need89(req.size()==1,"farms_notiming failed to recover actual supply block");
    run_requests112({51,36});req.clear();g_ui->st.supply_used[1][1]=fp1::from_raw(7);g_campaign->ai_supply_requests112(1,req);
    need89(req.empty(),"farms_timing fired outside13halfsupply margin");
    std::cout<<"PASS farms_timing/notiming:exact13halfsupply threshold,advance-toggle,actual supply-block recovery\n";
}
static void profiles112() {
    for(int level=0;level<4;++level) {
        init_requests112();g_campaign->melee_ai=true;g_campaign->melee_ai_level=level;
        auto* cc=create_requests112(UnitTypes::Terran_Command_Center);
        auto& a=g_campaign->towns[1];a.active=true;a.center=cc->position;
        g_campaign->ai_manage(1);
        if(level<3)need89(!cc->build_queue.empty()&&cc->build_queue.front()->id==UnitTypes::Terran_SCV,
            "Existing Easy/Normal/Hard lost synthetic economy management");
        else need89(cc->build_queue.empty(),"Original received synthetic20worker skirmish supplementation");
    }
    init_requests112();g_campaign->melee_ai_level=2;
    auto* cc=create_requests112(UnitTypes::Terran_Command_Center);
    auto& a=g_campaign->towns[1];a.active=true;a.center=cc->position;g_campaign->ai_manage(1);
    need89(cc->build_queue.empty(),"UMS inherited selected custom skirmish economy policy");
    std::cout<<"PASS CPU policies:actual paid SCV economy onEasy/Normal/Hard,Original andUMS honor only scripted worker goals\n";
}
static void spending112() {
    init_requests112();auto* barracks=create_requests112(UnitTypes::Terran_Barracks);
    create_requests112(UnitTypes::Terran_Engineering_Bay);
    auto& a=g_campaign->towns[1];a.active=true;a.campaign=true;a.supply=false;a.center=barracks->position;
    g_campaign->request_policies112[1].default_build=false;
    g_campaign->extra_towns[1].push_back({});auto& other=g_campaign->extra_towns[1][0];other.active=true;other.center={2000,2000};
    other.upgrades.push_back({0,1,200});
    a_vector<campaign_ai::request> army{{0,1,50}};
    g_ui->st.current_minerals[1]=99;g_ui->st.current_gas[1]=100;
    g_campaign->ai_spend_requests112(1,army);
    need89(barracks->build_queue.empty()&&g_ui->st.current_minerals[1]==99,"Cheap unit starved a higher-priority campaign upgrade in another town");
    g_ui->st.current_minerals[1]=100;g_campaign->ai_spend_requests112(1,army);
    need89(g_ui->st.upgrade_upgrading[1][UpgradeTypes(0)]&&barracks->build_queue.empty()
        &&g_ui->st.current_minerals[1]==0,"Player-wide upgrade priority did not win actual spending");
    // An impossible expensive goal must not reserve resources indefinitely.
    other.upgrades.clear();g_ui->st.current_minerals[1]=50;
    g_campaign->ai_spend_requests112(1,{{1,1,250},{0,1,50}});
    need89(!barracks->build_queue.empty(),"Unavailable Ghost prerequisite starved a feasible Marine");
    init_requests112();barracks=create_requests112(UnitTypes::Terran_Barracks);
    auto& b=g_campaign->towns[1];b.active=true;b.campaign=true;b.supply=false;b.center=barracks->position;
    g_campaign->request_policies112[1].default_build=false;
    g_ui->st.current_minerals[1]=0;
    run_requests112({70,1,0,0,36});g_campaign->ai_wanted_production112(1);
    need89(g_campaign->pending_spending112[1].size()==1&&g_campaign->request_policies112[1].wanted_unit==-1,
        "Campaign do_morph resource wait was discarded after consuming wanted slot");
    auto saved=save_game();g_ui->st.current_minerals[1]=50;g_campaign->ai_spend_requests112(1,{});
    need89(!barracks->build_queue.empty()&&g_campaign->pending_spending112[1].empty(),"Pending paid request did not complete once affordable");
    const auto completed=sync89();restore_game(saved);g_ui->st.current_minerals[1]=50;g_campaign->ai_spend_requests112(1,{});
    need89(sync89()==completed,"Saved resource-wait spending continuation diverged");
    init_requests112();barracks=create_requests112(UnitTypes::Terran_Barracks);
    auto& c=g_campaign->towns[1];c.active=true;c.campaign=true;c.supply=false;c.center=barracks->position;
    g_campaign->request_policies112[1].default_build=false;
    for(int type=0;type<61;++type){c.upgrades.push_back({type,1,250});g_ui->st.upgrade_levels[1][UpgradeTypes(type)]=1;}
    for(int type=0;type<44;++type){c.techs.push_back({type,1,250});g_ui->st.tech_researched[1][TechTypes(type)]=true;}
    g_ui->st.current_minerals[1]=50;g_campaign->ai_spend_requests112(1,{{0,1,50}});
    need89(!barracks->build_queue.empty(),"More than63 satisfied historical goals starved unfinished work");
    std::cout<<"PASS original spending:player-wide upgrade priority,resource reservation,impossible-goal bypass,persistent do_morph resource wait,save continuation,105 completed goals do not starve active work\n";
}
static void merge112() {
    for(bool melee:{false,true})for(bool dark:{false,true}) {
        init_requests112();g_campaign->melee_ai=melee;g_campaign->melee_ai_level=3;
        auto type=dark?UnitTypes::Protoss_Dark_Templar:UnitTypes::Protoss_High_Templar;
        auto* first=create_requests112(type);create_requests112(type);
        auto& a=g_campaign->towns[1];a.active=true;a.center=first->position;
        const auto target=dark?UnitTypes::Protoss_Dark_Archon:UnitTypes::Protoss_Archon;
        need89(g_campaign->ai_produce(1,int(target)),"Original/UMS Templar merge request was rejected");
        a.active=false;
        for(int frame=0;frame<2400&&!count89(target,1);++frame)native_step();
        need89(count89(target,1)==1&&count89(type,1)==0,"Requested original merge did not become an actual Archon");
    }
    std::cout<<"PASS UMS andOriginal:actual Archon andDarkArchon merges consume eligible local Templar pairs\n";
}
static void gas_towns112() {
    for(bool melee:{false,true}) {
        init_requests112();g_campaign->melee_ai=melee;g_campaign->melee_ai_level=3;
        auto* first=create_requests112(UnitTypes::Terran_Refinery);
        auto* second=create_requests112(UnitTypes::Terran_Refinery);
        first->building.resource.resource_count=5000;second->building.resource.resource_count=5000;
        auto& main=g_campaign->towns[1];main.active=true;main.center=first->position;
        g_campaign->extra_towns[1].push_back({});auto& extra=g_campaign->extra_towns[1][0];extra.active=true;extra.center=second->position;
        std::array<unit_t*,2> existing{};
        for(int i=0;i<2;++i) {
            auto* worker=create_requests112(UnitTypes::Terran_SCV);existing[i]=worker;
            g_ui->move_unit(worker,first->position+xy(-80,-48+i*32));
            g_ui->issue_order(worker,false,g_ui->get_order_type(Orders::MoveToGas),{first->position,first});
        }
        for(int i=0;i<2;++i){auto* worker=create_requests112(UnitTypes::Terran_SCV);extra.workers.push_back(g_ui->get_unit_id(worker));}
        {campaign_ai::town_scope scope(*g_campaign,1,1);g_campaign->ai_mine(1);}
        int assigned=0;for(auto id:extra.workers){auto* worker=g_ui->get_unit(id);if(worker&&(worker->order_target.unit==second||worker->worker.gather_target==second))++assigned;}
        need89(assigned==2,"Another town's gas workers prevented this refinery from being staffed");
        need89(existing[0]->order_target.unit==first&&existing[1]->order_target.unit==first,
            "Staffing another refinery stole existing town gas workers");
    }
    std::cout<<"PASS UMS andOriginal:two-refinery gas staffing stays town-local and preserves existing gas workers\n";
}
static void static_defences112() {
    init_requests112();auto* worker=create_requests112(UnitTypes::Terran_SCV);
    auto* cc=create_requests112(UnitTypes::Terran_Command_Center);
    create_requests112(UnitTypes::Terran_Barracks);create_requests112(UnitTypes::Terran_Engineering_Bay);
    auto& a=g_campaign->towns[1];a.active=true;a.center=cc->position;a.supply=false;
    g_campaign->request_policies112[1].default_build=false;
    run_requests112({17,36});int pending=0;for(const auto& r:g_campaign->regions112[1])if(r.flags&2)++pending;
    need89(pending>0&&pending<=3,"build_bunkers did not flag at most3 owned regions");
    auto waiter=run_requests112({18,36});need89(!waiter.done&&waiter.pc==4&&waiter.wake==30,"wait_bunkers lost pending work or30-frame cadence");
    run_requests112({52,36});pending=0;for(const auto& r:g_campaign->regions112[1])if(r.flags&16)++pending;
    need89(pending>0&&pending<=6,"build_turrets did not flag at most6 owned regions");
    waiter=run_requests112({53,36});need89(!waiter.done&&waiter.wake==30,"wait_turrets ignored pending region work");
    auto saved=save_game();const auto hash=sync89();g_campaign->regions112[1].clear();restore_game(saved);
    need89(sync89()==hash&&!g_campaign->ai_static_defences_ready112(1,true),"Pending static defence flags did not survive save");
    // Isolate a single real region request and advance the unmodified native
    // placement/construction orders, including resource payment and SCV travel.
    worker=find89(UnitTypes::Terran_SCV,1);
    const int region=int(g_ui->get_region_at(worker->position)->index);
    for(auto& r:g_campaign->regions112[1])r.flags&=~18;
    g_campaign->ai_region112(1,region).flags|=2;
    const int minerals=g_ui->st.current_minerals[1];
    bool built=false;
    for(int frame=0;frame<2400;++frame) {
        if(frame%24==0)g_campaign->ai_static_defences112(1);
        native_step();
        if(g_campaign->ai_region_has_building112(1,region,125)){built=true;break;}
    }
    need89(built&&g_ui->st.current_minerals[1]<minerals,"Region bunker request did not produce an actual paid building");
    g_campaign->ai_static_defences112(1);
    need89(g_campaign->ai_static_defences_ready112(1,true)&&run_requests112({18,36}).done,"wait_bunkers did not release after actual construction began");
    std::cout<<"PASS region static defence:3bunker/6turret limits,30-frame waits,persistent flags,real SCV travel/paid placement,wait release\n";
}
int main(int argc,char** argv){try {
    std::cout.setf(std::ios::unitbuf);need89(argc==2,"Usage: native-ums-requests112 CORE_MPQ_DIR");core89(argv[1]);
    train112();requests112();defaults112();farms112();profiles112();spending112();merge112();gas_towns112();static_defences112();
    close_game();std::cout<<"PASS "<<checks89<<" UMS request112 checks\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';if(g_campaign)std::cerr<<"AI ERROR: "<<g_campaign->ai_error<<'\n';return 1;}}
