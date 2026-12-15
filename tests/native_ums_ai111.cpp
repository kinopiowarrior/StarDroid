// Ordinary AI bytecode regressions. Caller game assets stay outside delivery.
#define main integration89_main
#include "native_ums_integration89.cpp"
#undef main

static void init_ai111() {
    close_game();open_archive(3,"app/src/main/assets/native/weave.scx");
    g_skirmish_expansion=true;mp_slot slot{0,race_t::zerg};init_game(640,480,0,&slot,1,false,1);
    need89(g_campaign!=nullptr,"Missing native scenario AI");
    g_campaign->melee_ai=false;g_campaign->threads.clear();g_campaign->spawned.clear();
    g_campaign->towns={};g_campaign->extra_towns={};g_campaign->ai_clock=0;g_campaign->ai_error.clear();
    g_ui->competitive=false;g_ui->rep_on=false;
}
static void script_ai111(std::initializer_list<uint8_t> code) {
    g_campaign->scripts[0]={0,0,0,0};
    auto& b=g_campaign->scripts[0];b.insert(b.end(),code.begin(),code.end());
    uint32_t size=b.size();for(unsigned i=0;i<4;++i)b[i]=uint8_t(size>>(8*i));
}
static campaign_ai::thread thread_ai111(int owner=1,int pc=4) {
    campaign_ai::thread t;t.owner=owner;t.pc=pc;t.id=0x31313141;t.pos={320,320};return t;
}
static unit_t* create_ai111(UnitTypes type,int owner=1) {
    auto* ut=g_ui->get_unit_type(type);
    for(int y=96;y<int(g_ui->game_st.map_height)-96;y+=64)
        for(int x=96;x<int(g_ui->game_st.map_width)-96;x+=64) {
            xy at{x,y};if(!g_ui->unit_type_can_fit_at(ut,at))continue;
            bool free=true;for(auto* u:g_ui->find_units(g_ui->square_at(at,80)))if(!g_ui->unit_dying(u))free=false;
            if(free)if(auto* u=g_ui->create_initial_unit(ut,at,owner))return u;
        }
    throw std::runtime_error("Cannot place AI fixture unit");
}
static bool ownership_branch111(uint8_t op,UnitTypes type,int owner=1) {
    unsigned id=unsigned(type);script_ai111({op,uint8_t(id),uint8_t(id>>8),13,0,82,2,10,0,36});
    auto t=thread_ai111(owner);g_campaign->ai_run(t);
    need89(g_campaign->ai_error.empty(),"Ownership opcode failed");
    need89((t.done&&t.pc==14)||(!t.done&&t.pc==13&&t.wake==g_campaign->ai_clock+10),"Ownership opcode lost operand alignment");
    return t.done;
}
static void ownership111() {
    init_ai111();auto* barracks=create_ai111(UnitTypes::Terran_Barracks);
    auto* marine=g_ui->get_unit_type(UnitTypes::Terran_Marine);
    // An ordinary paid queue is not an owned unit until an object exists.
    action_functions af(g_ui->st,g_campaign->ai_actions);af.action_select(1,barracks);
    g_ui->st.current_minerals[1]=1000;g_ui->st.current_gas[1]=1000;
    g_ui->st.supply_available[1][1]=fp1::integer(200);
    need89(af.action_train(1,marine),"Fixture Marine training rejected");
    need89(!barracks->build_queue.empty(),"Fixture has no actual production queue");
    need89(!ownership_branch111(106,UnitTypes::Terran_Marine),"if_owned counted a queued Marine");
    need89(ownership_branch111(1,UnitTypes::Terran_Marine),"notowns_jump counted a queued Marine");
    auto* actual=create_ai111(UnitTypes::Terran_Marine);
    need89(ownership_branch111(106,UnitTypes::Terran_Marine),"if_owned missed a real Marine");
    need89(!ownership_branch111(1,UnitTypes::Terran_Marine),"notowns_jump missed a real Marine");
    need89(!ownership_branch111(106,UnitTypes::Terran_Marine,6),"if_owned read another player's units");
    auto* hive=create_ai111(UnitTypes::Zerg_Hive);
    (void)hive;
    need89(ownership_branch111(106,UnitTypes::Zerg_Hive),"if_owned missed actual Hive");
    need89(!ownership_branch111(106,UnitTypes::Zerg_Hatchery),"if_owned used prerequisite morph alias");
    g_ui->kill_unit(actual);g_ui->order_Die(actual);
    need89(!ownership_branch111(106,UnitTypes::Terran_Marine),"if_owned retained dead unit count");
    script_ai111({106,228,0,4,0,36});auto invalid=thread_ai111();g_campaign->ai_run(invalid);
    need89(invalid.done&&!g_campaign->ai_error.empty(),"Invalid ownership type was not bounded");
    std::cout<<"PASS AI ownership: actual objects, paid queued production, owner isolation, exact morph types, death and invalid operands\n";
}
static bool time_branch111(unsigned minutes,int frames,int paused=0) {
    script_ai111({49,uint8_t(minutes),12,0,82,2,10,0,36});
    g_ui->st.current_frame=frames;g_campaign->scenario_paused_frames=paused;
    g_campaign->ai_clock=0;auto t=thread_ai111();g_campaign->ai_run(t);
    need89(g_campaign->ai_error.empty(),"time_jump failed");
    return t.done;
}
static void time111() {
    init_ai111();
    for(unsigned minutes:{0u,1u,2u,60u,255u}) {
        int boundary=int(minutes)*60*16;
        if(boundary)need89(!time_branch111(minutes,boundary-1),"time_jump fired before elapsed-minute boundary");
        need89(time_branch111(minutes,boundary),"time_jump missed elapsed-minute boundary");
        need89(time_branch111(minutes,boundary+15),"time_jump failed after elapsed-minute boundary");
        if(boundary)need89(!time_branch111(minutes,boundary+95,96),"time_jump ignored paused scenario time");
        need89(time_branch111(minutes,boundary+96,96),"time_jump paused-time boundary wrong");
    }
    g_ui->st.current_frame=15;g_campaign->scenario_paused_frames=0;g_campaign->ai_clock=1000000;
    script_ai111({49,1,12,0,82,2,10,0,36});auto t=thread_ai111();g_campaign->ai_run(t);
    need89(!t.done,"time_jump used AI local clock instead of global scenario time");
    std::cout<<"PASS AI time_jump: elapsed scenario minutes, exact boundaries 0/1/2/60/255, pause and independent AI clock\n";
}
static void upgrades111() {
    init_ai111();script_ai111({71,82,36});
    auto run=[&]{auto t=thread_ai111();g_campaign->ai_run(t);need89(g_campaign->ai_error.empty(),"wait_upgrades errored");return t;};
    need89(run().done,"Empty upgrade requests should continue");
    g_campaign->towns[1].upgrades.push_back({int(UpgradeTypes::Terran_Infantry_Armor),2,50});
    auto waiting=run();need89(!waiting.done&&waiting.pc==4&&waiting.wake==30,"Upgrade wait did not retry with30-frame sleep");
    g_ui->st.upgrade_levels[1][UpgradeTypes::Terran_Infantry_Armor]=1;
    need89(!run().done,"Level2 wait ignored unstarted final level");
    g_ui->st.upgrade_upgrading[1][UpgradeTypes::Terran_Infantry_Armor]=true;
    need89(run().done,"Upgrade wait required completion instead of beginning final level");
    g_campaign->extra_towns[1].push_back({});g_campaign->extra_towns[1][0].techs.push_back({int(TechTypes::Stim_Packs),1,50});
    need89(!run().done,"Player-wide wait ignored another town's technology request");
    g_ui->st.tech_researching[1][TechTypes::Stim_Packs]=true;
    need89(run().done,"Technology already researching did not satisfy wait");
    g_ui->st.tech_researching[1][TechTypes::Stim_Packs]=false;g_ui->st.tech_researched[1][TechTypes::Stim_Packs]=true;
    need89(run().done,"Completed technology failed upgrade wait");
    g_campaign->towns[6].upgrades.push_back({int(UpgradeTypes::Terran_Infantry_Weapons),3,50});
    need89(run().done,"Upgrade wait mixed player requests");
    g_ui->st.upgrade_upgrading[1][UpgradeTypes::Terran_Infantry_Armor]=false;
    g_campaign->melee_ai=true;need89(run().done,"Noncampaign controller should not block this wait");
    g_campaign->towns[1].campaign=true;need89(!run().done,"Explicit campaign controller bypassed pending upgrade");
    std::cout<<"PASS AI wait_upgrades: all-town/player scope, upgrade levels, research start, technology, and campaign policy\n";
}
static void kills111() {
    init_ai111();script_ai111({98,2,10,0,82,36,97,82,2,1,0,36});
    // First thread marks itself killable and sleeps; foreign-owner killer
    // must continue its own instructions and remove the sleeper only on wake.
    g_campaign->threads.push_back(thread_ai111(1));g_campaign->threads.push_back(thread_ai111(6,10));
    auto& marked=g_campaign->threads[0];g_campaign->ai_run(marked);
    need89(marked.kill_state111==1&&!marked.done&&marked.wake==10,"killable did not persist across wait");
    g_ui->st.current_minerals[1]=g_ui->st.current_gas[1]=0;
    g_ui->st.current_minerals[6]=g_ui->st.current_gas[6]=0;
    g_campaign->ai_run(g_campaign->threads[1]);
    need89(marked.kill_state111==2&&!marked.done,"kill_thread did not mark foreign owner");
    need89(!g_campaign->threads[1].done&&g_ui->st.current_minerals[6]==2000,"kill_thread incorrectly terminated ordinary caller");
    auto saved=save_game();auto expectedHash=sync89();auto state=world_bytes89();
    for(int f=0;f<9;++f)g_campaign->ai_tick();
    need89(g_campaign->threads.size()==1&&!g_campaign->threads[0].done,"Killed sleeper removed too early");
    g_campaign->ai_tick();need89(g_campaign->threads.empty(),"Killed sleeper did not release thread slot at wake");
    need89(g_ui->st.current_minerals[1]==0,"Killed sleeper executed next opcode");
    auto after=world_bytes89();restore_game(saved);compare_world89(state,"Pending thread kill was not saved");
    need89(sync89()==expectedHash,"Pending thread kill synchronization hash changed on restore");
    auto beforeHash=sync89();g_campaign->threads[0].kill_state111=1;
    need89(sync89()!=beforeHash,"Synchronization hash omitted kill state");g_campaign->threads[0].kill_state111=2;
    for(int f=0;f<10;++f)g_campaign->ai_tick();compare_world89(after,"Pending thread kill continuation diverged");
    // A killable caller continues until its next yield, matching the separate
    // retail interpreter loop and scheduler removal test.
    init_ai111();script_ai111({98,97,82,2,3,0,82,36});g_campaign->threads.push_back(thread_ai111());
    g_ui->st.current_minerals[1]=g_ui->st.current_gas[1]=0;g_campaign->ai_run(g_campaign->threads[0]);
    need89(g_campaign->threads[0].kill_state111==2&&!g_campaign->threads[0].done&&g_ui->st.current_minerals[1]==2000,"Self-marked kill aborted current instruction run");
    g_ui->st.current_minerals[1]=0;for(int f=0;f<3;++f)g_campaign->ai_tick();
    need89(g_campaign->threads.empty()&&g_ui->st.current_minerals[1]==0,"Self-killed thread executed after sleep");
    // New multirun threads do not inherit their parent's killability.
    init_ai111();script_ai111({98,72,12,0,2,1,0,36,2,1,0,36});
    auto parent=thread_ai111();g_campaign->ai_run(parent);
    need89(parent.kill_state111==1&&g_campaign->spawned.size()==1&&!g_campaign->spawned[0].kill_state111,"multirun inherited killability");
    std::cout<<"PASS AI thread lifecycle: global deferred kill, caller continuation, children, exact save/hash continuation and slot release\n";
}
static void reclaim111() {
    init_ai111();script_ai111({72,13,0,2,1,0,0,4,0,36});
    g_campaign->threads.push_back(thread_ai111());
    for(int f=0;f<400;++f){g_campaign->ai_tick();need89(g_campaign->ai_error.empty(),"Repeated multirun exhausted stopped-thread slots");need89(g_campaign->threads.size()<=2,"Stopped threads accumulated");}
    std::cout<<"PASS AI 400 multirun cycles: completed child slots reclaimed\n";
}
static void patrol111() {
    init_ai111();for(auto& row:g_ui->st.alliances)row.fill(1);auto* flyer=create_ai111(UnitTypes::Terran_Wraith);
    auto* foreign=create_ai111(UnitTypes::Terran_Wraith,6);
    auto* building=create_ai111(UnitTypes::Terran_Barracks);
    auto id=g_ui->get_unit_id(flyer);xy start=flyer->position;
    const xy target=start+xy(256,0);
    g_ui->st.locations.resize(3);
    // Long authored source rectangle: the selected unit is far from its
    // center, outside the old 320-pixel town-radius approximation.
    g_ui->st.locations[0].area=g_ui->map_bounds();
    g_ui->st.locations[1].area={target-xy(20,20),target+xy(20,20)};
    g_ui->st.locations[2].area=g_ui->square_at(foreign->position,20);
    g_campaign->ai_start(1,0x67547453u,2);
    need89(g_campaign->generic_targets111[1]==target&&g_campaign->generic_targets111[6]==xy(),"Generic target was not per-owner location center");
    auto beforeHash=sync89();g_campaign->generic_targets111[6]={400,500};
    need89(sync89()!=beforeHash,"Generic target omitted from sync hash");
    auto before=save_game();g_campaign->generic_targets111={};restore_game(before);
    need89(g_campaign->generic_targets111[1]==target&&g_campaign->generic_targets111[6]==xy(400,500),"Generic targets lost during save/restore");
    flyer=g_ui->get_unit(id);foreign=find89(UnitTypes::Terran_Wraith,6);building=find89(UnitTypes::Terran_Barracks,1);
    auto oldForeign=foreign->order_type;auto oldBuilding=building->order_type;
    g_campaign->ai_start(1,0x74507453u,1);
    need89(g_campaign->ai_error.empty()&&flyer->order_type->id==Orders::Patrol&&flyer->order_target.pos==target,"StPt did not issue native patrol across exact source rectangle");
    need89(foreign->order_type==oldForeign&&building->order_type==oldBuilding,"StPt changed foreign or immovable unit");
    auto saved=save_game();bool outbound=false,returning=false;int peak=start.x;
    for(int i=0;i<300;++i){native_step();flyer=g_ui->get_unit(id);need89(flyer!=nullptr,"Patrol fixture flyer died");peak=std::max(peak,flyer->position.x);if(flyer->position.x>start.x+180)outbound=true;if(outbound&&flyer->position.x<start.x+64)returning=true;}
    need89(outbound&&returning,"Native patrol failed actual outward and return movement");
    auto expected=world_bytes89();auto expectedHash=sync89();restore_game(saved);
    for(int i=0;i<300;++i)native_step();compare_world89(expected,"Patrol save continuation diverged");
    need89(sync89()==expectedHash,"Patrol sync continuation diverged");
    // The generic numeric opcode path remains bounded to the native town area.
    init_ai111();script_ai111({80,36});auto set=thread_ai111(1);set.pos={640,512};g_campaign->ai_run(set);
    need89(set.done&&g_campaign->generic_targets111[1]==xy(640,512),"set_gencmd bytecode did not consume native anchor");
    auto* local=create_ai111(UnitTypes::Terran_Wraith);script_ai111({81,36});auto make=thread_ai111(1);make.pos=local->position;g_campaign->ai_run(make);
    need89(make.done&&local->order_type->id==Orders::Patrol&&local->order_target.pos==xy(640,512),"make_patrol bytecode failed native patrol");
    auto previous=g_campaign->generic_targets111[1];g_campaign->ai_start(1,0x67547453u,9999);
    need89(g_campaign->generic_targets111[1]==previous,"Invalid location changed generic target");
    std::cout<<"PASS StarEdit patrol adaptation: owner/source bounds, generic destination, actual round-trip motion, saved targets/orders and sync continuation\n";
}
static void codec111() {
    init_ai111();auto original=thread_ai111();original.kill_state111=2;
    std::vector<uint8_t> old;native_save::Codec writer(false,old,g_ui->st);writer.version=19;writer.io(original);
    auto migrated=thread_ai111();migrated.kill_state111=2;native_save::Codec reader(true,old,g_ui->st);reader.version=19;reader.io(migrated);
    need89(migrated.kill_state111==0&&reader.pos==old.size(),"Schema19 AI thread did not migrate to ordinary state");
    std::vector<uint8_t> current;native_save::Codec now(false,current,g_ui->st);now.io(original);
    auto restored=thread_ai111();native_save::Codec readNow(true,current,g_ui->st);readNow.io(restored);
    need89(restored.kill_state111==2&&current.size()==old.size()+8,"Schema20 AI thread field absent");
    current[current.size()-8]=3;bool rejected=false;
    try{native_save::Codec bad(true,current,g_ui->st);bad.io(restored);}catch(const std::exception&){rejected=true;}
    need89(rejected,"Invalid saved AI kill state accepted");
    std::cout<<"PASS AI schema19 default, schema20 roundtrip and invalid state rejection\n";
}
int main(int argc,char** argv){try {
    std::cout.setf(std::ios::unitbuf);need89(argc==2,"Usage: native-ums-ai111 CORE_MPQ_DIR");core89(argv[1]);
    ownership111();time111();upgrades111();kills111();reclaim111();codec111();patrol111();
    close_game();std::cout<<"PASS "<<checks89<<" UMS AI111 checks\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';if(g_campaign)std::cerr<<"AI ERROR: "<<g_campaign->ai_error<<'\n';return 1;}}
