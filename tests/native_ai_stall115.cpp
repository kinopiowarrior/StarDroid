// Controlled native scenarios complement the unmodified long team matches.
// The same executable can observe the unpatched AI header as a negative control.
#define main integration89_main
#include "native_ums_integration89.cpp"
#undef main
static bool baseline115=false;
static int recovered115=0;
static std::string map115;
static unit_t* enemy115;
static unit_t* add115(UnitTypes type,int owner,xy pos){
 auto* u=g_ui->create_completed_unit(g_ui->get_unit_type(type),pos,owner);
 need89(u!=nullptr,"Cannot create controlled AI unit");
 if(g_ui->ut_building(u))g_ui->u_set_status_flag(u,unit_t::status_flag_grounded_building);
 g_ui->u_unset_status_flag(u,unit_t::status_flag_disabled);return u;
}
static void reset115(int level=1){
 close_game();open_archive(3,map115);int races[8]={1,1,1,1,1,1,1,1},controllers[8]={1,2,0,0,0,0,0,0};
 configured_init(640,480,0,races,controllers,level,true,false,false,nullptr,false,false,true);
 g_ui->competitive=false;g_campaign->threads.clear();g_campaign->spawned.clear();
 for(int p=0;p<8;p++)for(auto* u:ptr(g_ui->st.player_units[p]))if(!g_ui->unit_dying(u))g_ui->kill_unit(u);
 g_campaign->melee_ai=true;g_campaign->melee_ai_level=level;g_campaign->ai_clock=13000;
 for(int p=0;p<8;p++){g_campaign->towns[p]={};g_campaign->extra_towns[p].clear();g_ui->st.current_minerals[p]=g_ui->st.current_gas[p]=0;}
 auto& town=g_campaign->towns[1];town.active=true;town.center=xy(320,320);
 add115(UnitTypes::Terran_Command_Center,1,town.center);
 enemy115=add115(UnitTypes::Terran_Command_Center,0,xy(1536,1536));
}
static void observation115(const char* name,bool repaired){
 std::cout<<"OBSERVATION "<<name<<" repaired="<<repaired<<"\n";
 need89(repaired!=baseline115,name);recovered115+=repaired;
}
static void enroll115(unit_t* u){g_campaign->towns[1].attackers.push_back(g_ui->get_unit_id(u));}
static void advance115(unit_t* u,xy target){g_ui->issue_order(u,false,g_ui->get_order_type(Orders::AttackMove),{target,nullptr});}
static void dispatch115(){
 for(int level=0;level<3;level++){
  reset115(level);std::vector<unit_t*> marines;
  for(int i=0;i<6;i++)marines.push_back(add115(UnitTypes::Terran_Marine,1,xy(600+32*i,576)));
  auto* bc=add115(UnitTypes::Terran_Battlecruiser,1,xy(640,704));
  g_campaign->ai_clock=level==0?19200:level==1?14400:12000;
  g_campaign->ai_manage(1);
  bool dispatched=g_campaign->ai_attacking(g_campaign->towns[1],bc);
  observation115(level==0?"Easy supplemental Battlecruiser":level==1?"Normal supplemental Battlecruiser":"Hard supplemental Battlecruiser",dispatched);
  if(!baseline115){
   int atHome=0;for(auto* u:marines)atHome+=!g_campaign->ai_attacking(g_campaign->towns[1],u);
   need89(atHome==4,"Periodic dispatch violated the four-Marine home floor");
   need89(bc->order_type->id==Orders::AttackMove,"Supplemental BC did not receive an attack order");
  }
 }
}
static void survivors115(){
 reset115();auto* old=add115(UnitTypes::Terran_Marine,1,xy(700,700));enroll115(old);
 const xy obsolete(256,1792);advance115(old,obsolete);g_campaign->ai_manage(1);
 observation115("Surviving wave abandons obsolete destination",old->order_target.pos==enemy115->position);
 // A later fresh wave must not duplicate the old force's membership.
 auto* fresh=add115(UnitTypes::Terran_Battlecruiser,1,xy(800,700));g_campaign->ai_attack(1,true);
 need89(g_campaign->ai_attacking(g_campaign->towns[1],old),"Old wave reservation lost");
 need89(g_campaign->ai_attacking(g_campaign->towns[1],fresh),"New wave omitted its fresh unit");
 need89(std::count(g_campaign->towns[1].attackers.begin(),g_campaign->towns[1].attackers.end(),g_ui->get_unit_id(old))==1,"Survivor enrolled twice");
 reset115();auto* alternate=add115(UnitTypes::Terran_Battlecruiser,1,xy(704,704));
 g_campaign->extra_towns[1].push_back({});auto& extra=g_campaign->extra_towns[1].back();extra.active=true;extra.center=xy(768,768);extra.attackers.push_back(g_ui->get_unit_id(alternate));
 g_campaign->ai_attack(1,true);
 observation115("Expansion wave is not enrolled in main town again",!g_campaign->ai_attacking(g_campaign->towns[1],alternate));
 if(!baseline115)need89(g_campaign->ai_count(1,int(UnitTypes::Terran_Battlecruiser),true,true)==0,"Expansion attacker counted as spare home force");
}
static void preservation115(){
 reset115();auto* moving=add115(UnitTypes::Terran_Marine,1,xy(700,700));enroll115(moving);advance115(moving,enemy115->position);
 moving->order_state=0;moving->main_order_timer=7;g_campaign->ai_manage(1);
 need89(moving->order_state==0&&moving->main_order_timer==7&&moving->order_target.pos==enemy115->position,"Healthy initial attack move was restarted");
 moving->order_state=1;moving->move_target.pos=enemy115->position;moving->main_order_timer=9;g_campaign->ai_manage(1);
 need89(moving->order_state==1&&moving->main_order_timer==9,"Healthy moving path was restarted");
 g_ui->issue_order(moving,false,moving->unit_type->attack_unit,{enemy115->position,enemy115});moving->main_order_timer=6;g_campaign->ai_manage(1);
 need89(moving->order_target.unit==enemy115&&moving->main_order_timer==6,"Active combat was interrupted");
 advance115(moving,xy(256,1792));g_ui->set_queued_order(moving,false,g_ui->get_order_type(Orders::Move),{xy(512,512),nullptr});auto queued=std::distance(moving->order_queue.begin(),moving->order_queue.end());g_campaign->ai_manage(1);
 need89(moving->order_target.pos==xy(256,1792)&&std::distance(moving->order_queue.begin(),moving->order_queue.end())==queued,"Explicit queued orders were overwritten");
 auto* ghost=add115(UnitTypes::Terran_Ghost,1,xy(896,768));enroll115(ghost);g_ui->issue_order(ghost,false,g_ui->get_order_type(Orders::CastLockdown),{enemy115->position,enemy115});g_campaign->ai_manage(1);
 need89(ghost->order_type->id==Orders::CastLockdown,"Active cast was overwritten");
 auto* ship=add115(UnitTypes::Terran_Dropship,1,xy(900,900));auto* cargo=add115(UnitTypes::Terran_Marine,1,xy(900,1000));enroll115(cargo);advance115(cargo,xy(256,1792));
 campaign_ai::airlift lift;lift.transport=g_ui->get_unit_id(ship);lift.passengers.push_back(g_ui->get_unit_id(cargo));lift.target=enemy115->position;lift.landing=enemy115->position;lift.started=g_campaign->ai_clock;
 g_campaign->towns[1].lifts.push_back(lift);
 // Queueing transport is its own valid mission, including before load begins.
 auto before=cargo->order_target.pos;g_campaign->towns[1].active=false;g_campaign->ai_attack(1,true);
 need89(cargo->order_target.pos==before,"Wave launch stole a reserved transport passenger");
 // The reserve sweep also preserves active units not yet in any wave.
 reset115();auto* combat=add115(UnitTypes::Terran_Battlecruiser,1,xy(1024,1024));
 g_ui->issue_order(combat,false,combat->unit_type->attack_unit,{enemy115->position,enemy115});
 combat->main_order_timer=8;g_campaign->ai_attack(1,true);
 observation115("Reserve sweep preserves unregistered active combat",combat->order_target.unit==enemy115&&combat->main_order_timer==8);
 reset115();auto* retaliation=add115(UnitTypes::Terran_Battlecruiser,1,xy(640,640));auto* raider=add115(UnitTypes::Terran_Marine,0,xy(800,800));
 advance115(retaliation,raider->position);g_campaign->ai_attack(1,true);
 observation115("Reserve sweep preserves live base retaliation",retaliation->order_target.pos==raider->position);
 reset115();auto* queuedIdle=add115(UnitTypes::Terran_Battlecruiser,1,xy(640,640));
 g_ui->set_queued_order(queuedIdle,false,g_ui->get_order_type(Orders::Move),{xy(896,896),nullptr});
 auto queueCount=std::distance(queuedIdle->order_queue.begin(),queuedIdle->order_queue.end());g_campaign->ai_attack(1,true);
 observation115("Reserve sweep preserves unregistered queued command",std::distance(queuedIdle->order_queue.begin(),queuedIdle->order_queue.end())==queueCount&&!g_campaign->ai_attacking(g_campaign->towns[1],queuedIdle));
 reset115();auto* stale=add115(UnitTypes::Terran_Battlecruiser,1,xy(640,640));advance115(stale,xy(256,1792));g_campaign->ai_attack(1,true);
 need89(stale->order_target.pos==enemy115->position&&g_campaign->ai_attacking(g_campaign->towns[1],stale),"Reserve sweep failed to collect an obsolete unregistered advance");
 for(int policy:{0,3}){
  reset115();auto* u=add115(UnitTypes::Terran_Marine,1,xy(700,700));enroll115(u);advance115(u,xy(256,1792));g_campaign->melee_ai=policy!=0;g_campaign->melee_ai_level=policy;
  g_campaign->ai_manage(1);need89(u->order_target.pos==xy(256,1792),"Campaign/UMS/Original order changed by native recovery");
 }
 std::cout<<"PASS healthy movement, combat, queued commands, spell cast, transport and Original/UMS policy preservation\n";
}
static void blocked115(){
 reset115();auto* u=add115(UnitTypes::Terran_Marine,1,xy(1336,1536));enroll115(u);advance115(u,enemy115->position);
 // A path ends at the edge of an occupied footprint while its strategic
 // destination remains the building centre. This is the reported front line.
 u->order_state=1;u->move_target.pos=u->position;enemy115->sprite->visibility_flags|=2;
 g_campaign->ai_manage(1);
 observation115("Stopped advance engages occupied enemy building",u->order_target.unit==enemy115);
 if(!baseline115){
  int hp=enemy115->hp.raw_value;g_campaign->towns[1].active=false;g_campaign->melee_ai=false;
  for(int i=0;i<360;i++)native_step();
  need89(enemy115->hp.raw_value<hp,"Recovered front-line Marine never damaged the enemy");
 }
 // Test actual map region disconnection as a controlled terrain boundary.
 reset115();u=add115(UnitTypes::Terran_Marine,1,xy(640,640));
 auto* island=add115(UnitTypes::Terran_Barracks,0,xy(960,960));
 auto* region=const_cast<regions_t::region*>(g_ui->get_region_at(island->position));auto group=region->group_index;
 need89(region!=g_ui->get_region_at(u->position)&&region!=g_ui->get_region_at(enemy115->position),"Fixture needs distinct terrain regions");
 region->group_index=group+100;
 g_campaign->ai_attack(1,true);
 observation115("Reachable enemy preferred over nearer island",u->order_target.pos==enemy115->position&&u->order_type->id==Orders::AttackMove);
 // If only the island remains, preserve the intended destination for transport.
 g_ui->kill_unit(enemy115);g_ui->issue_order(u,false,g_ui->get_order_type(Orders::Stop),{u->position,nullptr});
 auto* wrong=add115(UnitTypes::Terran_Barracks,0,xy(800,800));g_ui->u_set_status_flag(wrong,unit_t::status_flag_invincible);
 observation115("Transport fallback preserves attackable island objective",g_campaign->ai_drop_target(1,u)==island->position);
 region->group_index=group;
}
static void capabilities115(){
 for(auto type:{UnitTypes::Terran_Valkyrie,UnitTypes::Zerg_Devourer}){
  reset115();auto* unit=add115(type,1,xy(640,640));auto* air=add115(UnitTypes::Terran_Wraith,0,xy(1792,1792));
  g_campaign->ai_attack(1,true);
  observation115(type==UnitTypes::Terran_Valkyrie?"Valkyrie attacks an air target instead of ground base":"Devourer attacks an air target instead of ground base",unit->order_target.pos==air->position);
 }
 reset115();auto* zealot=add115(UnitTypes::Protoss_Zealot,1,xy(640,640));auto* lifted=add115(UnitTypes::Terran_Barracks,0,xy(960,960));
 g_ui->u_unset_status_flag(lifted,unit_t::status_flag_grounded_building);g_ui->u_set_status_flag(lifted,unit_t::status_flag_flying);
 g_campaign->ai_attack(1,true);
 observation115("Ground-only army bypasses lifted building",zealot->order_target.pos==enemy115->position);
 reset115();auto* medic=add115(UnitTypes::Terran_Medic,1,xy(640,640));auto* templar=add115(UnitTypes::Protoss_High_Templar,1,xy(704,640));
 g_campaign->ai_attack(1,true);
 need89(medic->order_type->id==Orders::HealMove&&medic->order_target.pos==enemy115->position,"Medic omitted from army support");
 need89(templar->order_type->id==Orders::AttackMove&&templar->order_target.pos==enemy115->position,"Caster omitted from army support");
 // An idle Medic's distinct native order must recover with its wave, while
 // an actual healing action remains untouched by maintenance and reserve sweep.
 g_ui->issue_order(medic,false,g_ui->get_order_type(Orders::MedicIdle),{medic->position,nullptr});g_campaign->ai_manage(1);
 if(!baseline115)need89(medic->order_type->id==Orders::HealMove,"Idle surviving Medic failed to rejoin wave");
 auto* patient=add115(UnitTypes::Terran_Marine,1,xy(768,640));patient->hp=fp8::integer(20);
 g_ui->issue_order(medic,false,g_ui->get_order_type(Orders::MedicHeal),{patient->position,patient});
 g_campaign->ai_manage(1);g_campaign->ai_attack(1,true);
 need89(medic->order_type->id==Orders::MedicHeal&&medic->order_target.unit==patient,"Active Medic healing was interrupted");
 std::cout<<"PASS race-specific weapon targets and Medic/caster support orders\n";
}
static void special_idle115(){
 for(auto type:{UnitTypes::Protoss_Carrier,UnitTypes::Protoss_Reaver}){
  auto guard=type==UnitTypes::Protoss_Carrier?Orders::Carrier:Orders::Reaver;
  auto fight=type==UnitTypes::Protoss_Carrier?Orders::CarrierFight:Orders::ReaverFight;
  reset115();auto* u=add115(type,1,xy(640,640));g_ui->issue_order(u,false,g_ui->get_order_type(guard),{u->position,nullptr});
  g_campaign->ai_attack(1,true);
  need89(g_campaign->ai_attacking(g_campaign->towns[1],u)&&u->order_target.pos==enemy115->position,"Targetless Carrier/Reaver guard omitted from reserves");
  g_ui->issue_order(u,false,g_ui->get_order_type(guard),{u->position,nullptr});g_campaign->ai_manage(1);
  if(!baseline115)need89(u->order_type->id==Orders::AttackMove&&u->order_target.pos==enemy115->position,"Idle Carrier/Reaver survivor failed to rejoin attack");
  // Both the guard order with a live target and its fight order are active.
  for(auto active:{guard,fight}){
   g_campaign->towns[1].attackers.clear();g_ui->issue_order(u,false,g_ui->get_order_type(active),{enemy115->position,enemy115});
   g_campaign->ai_attack(1,true);
   if(!baseline115)need89(u->order_type->id==active&&u->order_target.unit==enemy115,"Reserve sweep interrupted active Carrier/Reaver combat");
   enroll115(u);g_ui->issue_order(u,false,g_ui->get_order_type(active),{enemy115->position,enemy115});g_campaign->ai_manage(1);
   need89(u->order_type->id==active&&u->order_target.unit==enemy115,"Recovery interrupted active Carrier/Reaver combat");
  }
 }
 reset115();auto* medic=add115(UnitTypes::Terran_Medic,1,xy(640,640));auto* patient=add115(UnitTypes::Terran_Marine,1,xy(896,640));patient->hp=fp8::integer(20);
 enroll115(medic);g_ui->issue_order(medic,false,g_ui->get_order_type(Orders::HealMove),{patient->position,patient});g_campaign->ai_manage(1);
 need89(medic->order_type->id==Orders::HealMove&&medic->order_target.unit==patient,"Recovery interrupted friendly healing assignment");
 g_campaign->towns[1].attackers.clear();g_campaign->ai_attack(1,true);
 observation115("Reserve sweep preserves friendly healing assignment",medic->order_type->id==Orders::HealMove&&medic->order_target.unit==patient);
 std::cout<<"PASS special idle Carrier/Reaver dispatch, active combat and friendly Medic assignments\n";
}
int main(int argc,char**argv){try{
 std::cout.setf(std::ios::unitbuf);need89(argc==4,"CORE_DATA MAP candidate|baseline");core89(argv[1]);map115=argv[2];baseline115=std::string(argv[3])=="baseline";
 dispatch115();survivors115();preservation115();blocked115();capabilities115();special_idle115();close_game();
 std::cout<<"RESULT {\"passed\":true,\"checks\":"<<checks89<<",\"recoveredScenarios\":"<<recovered115<<",\"baselineAI114\":"<<(baseline115?"true":"false")<<",\"engineVersion\":"<<native_replay::ENGINE<<"}\n";return 0;
}catch(const std::exception&e){std::cerr<<"FAIL "<<e.what()<<"\n";return 1;}}
