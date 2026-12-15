// Completed-unit waits must create real, resource-paid production requests.
static unit_t* add_wait158(UnitTypes type,int owner,xy desired={512,512}) {
    for(int ring=0;ring<40;ring++)for(int y=-ring;y<=ring;y++)for(int x=-ring;x<=ring;x++){
        if(std::abs(x)!=ring&&std::abs(y)!=ring)continue;
        xy pos=desired+xy(x*32,y*32);const auto* ut=g_ui->get_unit_type(type);
        if(!g_ui->unit_type_can_fit_at(ut,pos))continue;
        bool free=true;for(auto* u:g_ui->find_units(g_ui->square_at(pos,72)))if(!g_ui->unit_dying(u))free=false;
        if(!free)continue;
        auto* u=g_ui->create_completed_unit(ut,pos,owner);if(!u)continue;
        if(g_ui->ut_building(u))g_ui->u_set_status_flag(u,unit_t::status_flag_grounded_building);
        g_ui->u_unset_status_flag(u,unit_t::status_flag_disabled);return u;
    }throw std::runtime_error("No space for AI wait fixture");
}
static void init_wait158(int race) {
    close_game();open_archive(3,"app/src/main/assets/native/weave.scx");
    int races[8]={1,race},slots[8]={1,2};configured_init(640,480,0,races,slots,3,true,false,false);
    g_ui->competitive=false;auto& a=*g_campaign;a.threads.clear();a.spawned.clear();
    for(int owner=0;owner<8;owner++){a_vector<unit_t*> gone;for(auto* u:ptr(a.st.player_units[owner]))if(!a.ut_turret(u))gone.push_back(u);for(auto* u:gone)if(!a.unit_dying(u))a.kill_unit(u);}
    for(int i=0;i<96;i++)a.state_functions::next_frame();
    a.towns={};a.extra_towns={};a.region_policy112s={};a.regions112={};a.request_policies112={};a.pending_spending112={};
    a.defence_lists96={};a.defence_regions97={};a.defence_scripted97={};a.resource_guards97={};a.panic_blocks97={};
    a.ai_clock=0;a.ai_error.clear();a.outcome=0;a.towns[1].active=true;a.towns[1].center={512,512};a.towns[1].campaign=true;a.towns[1].supply=false;
    a.request_policies112[1].default_build=false;
    a.st.current_minerals[1]=a.st.current_gas[1]=10000;a.st.supply_available[1][race]=fp1::integer(200);
}
static campaign_ai::thread code_wait158(std::initializer_list<uint8_t> code) {
    auto& b=g_campaign->scripts[0];b={0,0,0,0};b.insert(b.end(),code);unsigned size=b.size();for(unsigned i=0;i<4;i++)b[i]=uint8_t(size>>(8*i));
    campaign_ai::thread t;t.owner=1;t.pc=4;t.pos=g_campaign->towns[1].center;return t;
}
static void wait_force158() {
    for(int race:{1,2,0}) {
        init_wait158(race);auto& a=*g_campaign;const int type=race==1?32:race==2?65:38;
        unit_t* producer=nullptr;
        if(race==1){producer=add_wait158(UnitTypes::Terran_Barracks,1);add_wait158(UnitTypes::Terran_Academy,1);}
        if(race==2){producer=add_wait158(UnitTypes::Protoss_Gateway,1);add_wait158(UnitTypes::Protoss_Pylon,1,producer->position+xy(128,0));}
        if(race==0){producer=add_wait158(UnitTypes::Zerg_Hatchery,1);add_wait158(UnitTypes::Zerg_Hydralisk_Den,1);auto* larva=add_wait158(UnitTypes::Zerg_Larva,1,producer->position+xy(0,96));larva->connected_unit=producer;}
        a.towns[1].center=producer->position;
        for(int i=0;i<96;i++)a.state_functions::next_frame();
        auto t=code_wait158({62,1,uint8_t(type),0,36});a.ai_run(t);
        need89(!t.done&&t.pc==4&&t.wake==30&&a.request_policies112[1].wanted_unit==type,"wait_force did not request completed-unit training");
        const int minerals=a.st.current_minerals[1],gas=a.st.current_gas[1];
        a.ai_wanted_production112(1);
        need89(a.st.current_minerals[1]<minerals||a.st.current_gas[1]<gas,"wait_force did not pay for native production");
        a.threads={t};bool incomplete=false;
        for(int f=0;f<3600&&!a.threads.empty();f++) {
            native_step();
            if(a.ai_owned_count112(1,type)>a.ai_owned_count112(1,type,true)){incomplete=true;if(a.ai_owned_count112(1,type,true)<1)need89(!a.threads.empty(),"wait_force released an incomplete unit");}
        }
        need89(a.threads.empty()&&a.ai_owned_count112(1,type,true)>=1,"wait_force stalled before actual production completed");
        need89(incomplete,"Paid wait fixture never observed incomplete native production");
        need89(a.towns[1].builds.empty(),"wait_force became a permanent replacement goal");
        std::cout<<"PASS wait_force paid completion race="<<race<<"\n";
    }
    init_wait158(1);auto& a=*g_campaign;
    auto* barracks=add_wait158(UnitTypes::Terran_Barracks,1);a.towns[1].center=barracks->position;
    auto t=code_wait158({78,1,0,0,36});a.ai_run(t);
    need89(a.request_policies112[1].wanted_unit==-1&&!t.done,"wait_train incorrectly acquired production side effects");
    t=code_wait158({62,1,0,0,36});a.st.current_minerals[1]=0;a.ai_run(t);a.ai_wanted_production112(1);a.threads={t};
    need89(barracks->build_queue.empty(),"wait_force created a free unit without minerals");
    auto saved=save_game();std::vector<uint64_t> hashes;
    a.st.current_minerals[1]=1000;for(int i=0;i<480;i++){native_step();hashes.push_back(sync89());}
    restore_game(saved);g_campaign->st.current_minerals[1]=1000;
    for(int i=0;i<480;i++){native_step();need89(sync89()==hashes[i],"Saved blocked wait_force diverged after resources returned");}
    need89(g_campaign->ai_owned_count112(1,0,true)>0,"Restored stalled wait_force did not resume paid production");
    std::cout<<"PASS wait_train remains passive; no free units; saved stalled wait resumes deterministically\n";
}
