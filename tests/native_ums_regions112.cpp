// Actual native AI objects, orders, bytecode branches and saved continuation.
#define main integration89_main
#include "native_ums_integration89.cpp"
#undef main
static void init112() {
    close_game();open_archive(3,"app/src/main/assets/native/weave.scx");
    g_skirmish_expansion=true;mp_slot slot{0,race_t::zerg};init_game(640,480,0,&slot,1,false,1);
    g_campaign->melee_ai=false;g_campaign->threads.clear();g_campaign->spawned.clear();
    g_campaign->towns={};g_campaign->extra_towns={};g_campaign->region_policy112s={};g_campaign->regions112={};
    g_campaign->resource_guards97={};g_campaign->ai_clock=0;g_campaign->ai_error.clear();
    g_ui->competitive=false;g_ui->rep_on=false;
    for(int p=0;p<12;++p)g_ui->st.alliances[1][p]=1;g_ui->st.alliances[1][6]=0;
    g_ui->st.players[1].controller=player_t::controller_computer_game;
}
static unit_t* create112(UnitTypes type,int owner=1,int fromx=96) {
    auto* ut=g_ui->get_unit_type(type);
    for(int y=96;y<int(g_ui->game_st.map_height)-96;y+=64)
        for(int x=fromx;x<int(g_ui->game_st.map_width)-96;x+=64){
            xy at{x,y};if(!g_ui->unit_type_can_fit_at(ut,at))continue;
            bool free=true;for(auto* u:g_ui->find_units(g_ui->square_at(at,80)))if(!g_ui->unit_dying(u))free=false;
            if(free)if(auto* u=g_ui->create_initial_unit(ut,at,owner))return u;
        }
    throw std::runtime_error("Cannot place region fixture unit");
}
static void script112(std::initializer_list<uint8_t> code) {
    auto& b=g_campaign->scripts[0];b={0,0,0,0};b.insert(b.end(),code.begin(),code.end());
    uint32_t size=b.size();for(unsigned i=0;i<4;++i)b[i]=uint8_t(size>>(i*8));
}
static campaign_ai::thread thread112(){campaign_ai::thread t;t.owner=1;t.pc=4;t.pos={320,320};return t;}
static void rush112() {
    init112();create112(UnitTypes::Terran_Command_Center,6,1500);
    auto* barracks=create112(UnitTypes::Terran_Barracks,6,1500);
    g_ui->add_completed_unit(barracks,-1,false);g_ui->u_unset_status_flag(barracks,unit_t::status_flag_completed);
    need89(g_campaign->ai_rush112(1,{320,320},0),"rush0 missed incomplete actual Barracks");
    // Strict thresholds, complete-only counters, and the capped bunker score.
    std::vector<unit_t*> marines;
    for(int i=0;i<16;++i)marines.push_back(create112(UnitTypes::Terran_Marine,6,1500));
    need89(!g_campaign->ai_rush112(1,{320,320},1),"rush1 branched at16 instead of above16");
    marines.push_back(create112(UnitTypes::Terran_Marine,6,1500));
    script112({73,1,11,0,2,10,0,36});auto t=thread112();g_campaign->ai_run(t);
    need89(t.done&&t.pc==12&&g_campaign->ai_error.empty(),"rush opcode did not take strict count branch");
    g_campaign->towns[1].wave[0]=5;
    need89(g_campaign->ai_rush112(1,{320,320},1)&&g_campaign->towns[1].wave[0]==0,"rush did not consume its pending force");
    init112();create112(UnitTypes::Terran_Command_Center,6,1500);create112(UnitTypes::Terran_Bunker,6,1500);
    for(int i=0;i<3;++i)create112(UnitTypes::Terran_Marine,6,1500);
    need89(g_campaign->ai_rush112(1,{320,320},3),"rush capped bunker score did not include garrison capacity");
    need89(!g_campaign->ai_rush112(1,{320,320},5),"rush bunker score exceeded twice actual Marines");
    const int thresholds[14]={0,16,24,5,16,6,12,0,5,9,4,10,16,24};
    for(int category=1;category<14;++category) {
        init112();create112(UnitTypes::Terran_Command_Center,6,1500);
        for(int i=0;i<thresholds[category];++i)create112(UnitTypes::Terran_Marine,6,1500);
        need89(!g_campaign->ai_rush112(1,{320,320},category),"rush category branched at its exact threshold");
        create112(category==7?UnitTypes::Terran_Siege_Tank_Tank_Mode:UnitTypes::Terran_Marine,6,1500);
        need89(g_campaign->ai_rush112(1,{320,320},category),"rush category missed its above-threshold branch");
    }
    init112();need89(g_campaign->ai_rush112(1,{320,320},1),"rush failure to select target must branch");
    std::cout<<"PASS rush: real objects, incomplete building, strict boundary, bunker cap, force reset, all14 categories and no-enemy branch\n";
}
static void policy112() {
    init112();script112({79,3,77,34,9,46,0xf4,1,95,0,1,20,0,2,10,0,36});auto t=thread112();
    g_campaign->ai_run(t);const auto& p=g_campaign->region_policy112s[1];
    need89(p.repeat_attacks==3&&p.target_expansion&&p.default_min==9&&p.max_force==500,"Region policy opcodes lost operands");
    need89(t.done&&g_campaign->ai_error.empty(),"if_dif did not compare original player difficulty");
    script112({96,2,0,0,83,1,3,0,0,36});t=thread112();g_campaign->ai_run(t);
    need89(g_campaign->towns[1].wave[0]==5,"easy_attack/prep_down failed force additions");
    g_campaign->region_policy112s[1].difficulty=1;script112({96,2,0,0,36});t=thread112();g_campaign->ai_run(t);
    need89(g_campaign->towns[1].wave[0]==5,"easy_attack ignored original normal difficulty");
    create112(UnitTypes::Terran_Command_Center,6,1500);
    g_campaign->towns[1].wave[0]=0;
    need89(!g_campaign->ai_eval_harass112(1,{320,320}),"Empty force should not pass harass evaluation");
    g_campaign->towns[1].wave[0]=10;
    need89(g_campaign->ai_eval_harass112(1,{320,320}),"Actual planned force strength should pass harmless target");
    create112(UnitTypes::Terran_Battlecruiser,6,1500);
    g_campaign->ai_harass_factor112(1,1);
    need89(g_campaign->towns[1].wave[0]==30,"harass_factor did not scale the planned force");
    need89(g_campaign->ai_region_size112({320,320},1)==1,"region_size did not sum native connected tiles");
    g_campaign->ai_validate_regions112();
    auto before=sync89();g_campaign->region_policy112s[1].repeat_attacks^=1;need89(sync89()!=before,"Region policy missing from sync hash");
    auto saved=save_game();auto expected=g_campaign->region_policy112s[1].repeat_attacks;
    g_campaign->region_policy112s={};g_campaign->regions112={};restore_game(saved);
    need89(g_campaign->region_policy112s[1].repeat_attacks==expected,"Region policy save lost state");
    auto good=g_campaign->region_policy112s[1];g_campaign->region_policy112s[1].attack_phase=1;
    bool rejected=false;try{g_campaign->ai_validate_regions112();}catch(const std::exception&){rejected=true;}
    need89(rejected,"Impossible active saved attack was accepted");g_campaign->region_policy112s[1]=good;
    init112();auto* base=create112(UnitTypes::Terran_Command_Center);
    auto* intruder=g_ui->create_initial_unit(g_ui->get_unit_type(UnitTypes::Zerg_Overlord),base->position,6);
    need89(intruder!=nullptr,"Cannot place airborne territorial threat");
    auto& active=g_campaign->region_policy112s[1];active.attack_phase=2;active.target_region=int(g_ui->get_region_at(base->position)->index);
    active.staging_region=active.target_region;active.target=active.staging=base->position;active.target_unit=g_ui->get_unit_id(intruder);
    need89(!g_campaign->ai_secure112(1),"Attack-state overlay concealed an occupied home region from wait_secure");
    std::cout<<"PASS region controls: set_attacks/target_expansion, strength limits, if_dif, easy_attack, prep_down, harass strength/scale, terrain size, save/hash/rejection\n";
}
static void attacks112() {
    init112();auto* marine=create112(UnitTypes::Terran_Marine);auto* enemy=create112(UnitTypes::Terran_Command_Center,6,1500);
    auto marineId=g_ui->get_unit_id(marine),enemyId=g_ui->get_unit_id(enemy);
    auto& a=g_campaign->towns[1];a.center=marine->position;a.wave[0]=1;
    auto& policy=g_campaign->region_policy112s[1];policy.repeat_attacks=2;policy.target_expansion=true;
    need89(g_campaign->ai_attack112(1),"Available original force failed to launch");
    need89(policy.attack_phase==1&&a.attackers.size()==1&&policy.repeat_attacks==1&&!policy.target_expansion,"Original gathering/expansion attack lifecycle absent");
    auto target=policy.target;need89(marine->order_target.pos==a.center,"Original attack skipped its gather destination");
    script112({99,36});auto t=thread112();g_campaign->ai_run(t);
    need89(!t.done&&t.pc==4&&t.wake==30,"wait_finishattack did not wait for actual force");
    g_campaign->ai_clock=24;g_campaign->ai_attack_tick112(1);
    need89(policy.attack_phase==2&&marine->order_target.pos==target,"Gathered force did not advance to stored target");
    auto saved=save_game();for(int i=0;i<72;++i)native_step();auto expected=sync89();auto position=g_ui->get_unit(marineId)->position;
    need89(position!=a.center,"Original wave never physically moved");
    restore_game(saved);for(int i=0;i<72;++i)native_step();need89(sync89()==expected,"Saved attack/scout continuation diverged");
    enemy=g_ui->get_unit(enemyId);g_ui->kill_unit(enemy);g_ui->order_Die(enemy);
    g_campaign->ai_attack_tick112(1);need89(g_campaign->region_policy112s[1].attack_phase==0&&g_campaign->towns[1].attackers.empty(),"Destroyed target did not release attack reservations");
    t=thread112();g_campaign->ai_run(t);need89(t.done,"wait_finishattack remained blocked after completion");
    init112();marine=create112(UnitTypes::Terran_Marine);enemy=create112(UnitTypes::Terran_Wraith,6,1500);
    g_campaign->towns[1].center=marine->position;g_campaign->towns[1].wave[0]=1;
    need89(g_campaign->ai_attack112(1,false,true),"Quick force failed to target moving enemy");
    enemyId=g_ui->get_unit_id(enemy);g_ui->issue_order(enemy,false,g_ui->get_order_type(Orders::Move),{enemy->position+xy(256,0),nullptr});
    for(int i=0;i<48;++i)native_step();enemy=g_ui->get_unit(enemyId);g_campaign->ai_attack_tick112(1);
    const auto& moving=g_campaign->region_policy112s[1];
    need89(moving.target==enemy->position&&moving.target_region==int(g_ui->get_region_at(enemy->position)->index),"Moving attack target left a stale position/region");
    g_campaign->ai_validate_regions112();
    std::cout<<"PASS original attack: actual recruitment, gather/advance, stored target, expansion budget, wait lifecycle, physical movement, deterministic saved continuation and completion\n";
}
static void medic112() {
    init112();auto* marine=create112(UnitTypes::Terran_Marine);
    auto* medic=g_ui->create_initial_unit(g_ui->get_unit_type(UnitTypes::Terran_Medic),marine->position+xy(64,0),1);
    need89(medic!=nullptr,"Cannot place Medic near injured ally");
    auto medicId=g_ui->get_unit_id(medic),marineId=g_ui->get_unit_id(marine);
    marine->hp=fp8::integer(10);medic->energy=fp8::integer(100);
    g_ui->st.tech_researched[1][TechTypes::Healing]=true;g_ui->st.game->tech_available[1][TechTypes::Healing]=true;
    create112(UnitTypes::Terran_Command_Center,6,1500);
    auto& town=g_campaign->towns[1];town.center=medic->position;town.wave[34]=1;
    need89(g_campaign->ai_attack112(1),"Medic wave failed recruitment");
    g_campaign->ai_clock=24;g_campaign->ai_attack_tick112(1);
    need89(g_campaign->region_policy112s[1].attack_phase==2&&medic->order_type->id==Orders::HealMove,"Gathered Medic lost HealMove while assault began");
    for(int i=0;i<90;++i)native_step();marine=g_ui->get_unit(marineId);medic=g_ui->get_unit(medicId);
    need89(marine&&marine->hp>fp8::integer(10),"Assaulting Medic failed to heal a nearby injured ally");
    need89(medic&&medic->energy<fp8::integer(100),"Medic did not pay actual healing energy");
    std::cout<<"PASS Medic assault: gathered force preserves HealMove, actual nearby ally healing and energy expenditure\n";
}
static void patrol112() {
    init112();g_ui->st.players[1].controller=player_t::controller_occupied;
    auto* scout=create112(UnitTypes::Protoss_Observer);auto scoutId=g_ui->get_unit_id(scout);
    const xy start=scout->position;g_campaign->generic_targets111[1]={2000,2000};
    g_campaign->ai_make_patrol111(1,g_ui->square_at(start,20));
    need89(scout->order_type->id==Orders::AIPatrol,"StarEdit patrol still uses point-to-point Patrol");
    scout->main_order_timer=0;g_campaign->scenario_ai_patrol112(scout);
    need89(scout->order_type->id==Orders::AIPatrol&&scout->move_target.pos!=xy(2000,2000),"AIPatrol used unrelated generic destination");
    for(int i=0;i<96;++i)native_step();scout=g_ui->get_unit(scoutId);
    need89(scout&&scout->position!=start,"Region scout did not physically explore neighbors");
    need89(!g_campaign->regions112[1].empty(),"Scout visitation not retained");
    auto saved=save_game();for(int i=0;i<60;++i)native_step();auto expected=sync89();restore_game(saved);
    for(int i=0;i<60;++i)native_step();need89(sync89()==expected,"Patrol save continuation diverged");
    std::cout<<"PASS AIPatrol: original order152, ignores generic point, neighboring-region exploration, physical movement and saved scout continuation\n";
}
static void orders112() {
    init112();auto* marine=create112(UnitTypes::Terran_Marine);auto id=g_ui->get_unit_id(marine);xy home=marine->position;
    auto& guard=g_campaign->resource_guards97[1].emplace_back();guard.type=0;guard.unit=id;guard.home=home;
    g_ui->set_unit_order(marine,g_ui->get_order_type(Orders::AtkMoveEP),home+xy(8,0));marine->main_order_timer=0;
    g_ui->order_AtkMoveEP112(marine);need89(marine->order_type->id!=Orders::AtkMoveEP,"AtkMoveEP did not finish inside destination region");
    g_ui->set_unit_order(marine,g_ui->get_order_type(Orders::HarassMove),home);marine->main_order_timer=0;
    g_ui->order_HarassMove112(marine);need89(marine->order_type->id!=Orders::HarassMove,"HarassMove failed destination completion");
    g_ui->set_unit_order(marine,g_ui->get_order_type(Orders::ComputerReturn),home);g_ui->order_ComputerReturn112(marine);
    need89(marine->order_type->id==(g_ui->game_st.retail_parity223 ? Orders::Guard : Orders::PlayerGuard),"ComputerReturn did not return a real guard to idle");
    guard.home=home+xy(128,0);g_ui->set_unit_order(marine,g_ui->get_order_type(Orders::GuardPost));marine->main_order_timer=0;
    g_ui->order_GuardPost112(marine);need89(marine->order_type->id==Orders::ComputerReturn&&marine->order_target.pos==guard.home,"Displaced GuardPost did not issue ComputerReturn");
    g_campaign->resource_guards97[1].clear();g_ui->order_ComputerReturn112(marine);
    need89(marine->order_type->id==Orders::ComputerAI,"Unregistered return must relinquish guard order");
    std::cout<<"PASS AI orders: end-region attack, harass arrival, guarded return, displaced GuardPost and unregistered ComputerReturn\n";
}
int main(int argc,char** argv){try{
    std::cout.setf(std::ios::unitbuf);need89(argc==2,"Usage: native-ums-regions112 CORE_MPQ_DIR");core89(argv[1]);
    rush112();policy112();attacks112();medic112();patrol112();orders112();close_game();
    std::cout<<"RESULT {\"engineVersion\":"<<native_replay::ENGINE<<",\"checks\":"<<checks89<<",\"passed\":true}\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';if(g_campaign)std::cerr<<g_campaign->ai_error<<'\n';return 1;}}
