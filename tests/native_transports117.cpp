// Actual native orders and frame progression, including an exact patch-off control.
#define main integration89_main
#include "native_ums_integration89.cpp"
#undef main
static bool baseline117=false;
static std::string map117;
static int recovered117=0;
static unit_t* home117;
static unit_t* add117(UnitTypes type,int owner,xy pos){
 auto* u=g_ui->create_completed_unit(g_ui->get_unit_type(type),pos,owner);
 need89(u!=nullptr,"Cannot create controlled transport unit");
 if(g_ui->ut_building(u))g_ui->u_set_status_flag(u,unit_t::status_flag_grounded_building);
 g_ui->u_unset_status_flag(u,unit_t::status_flag_disabled);
 if(type==UnitTypes::Terran_Dropship||type==UnitTypes::Protoss_Shuttle||type==UnitTypes::Zerg_Overlord)
  for(int i=0;i<72;i++)g_ui->state_functions::next_frame();
 return u;
}
static void reset117(int level=1,UnitTypes ship=UnitTypes::Terran_Dropship){
 close_game();open_archive(3,map117);int races[8]={1,1,1,1,1,1,1,1},controllers[8]={1,2,0,0,0,0,0,0};
 configured_init(640,480,0,races,controllers,level,true,false,false,nullptr,false,false,true);
 g_ui->competitive=false;g_campaign->threads.clear();g_campaign->spawned.clear();
 for(int p=0;p<8;p++)for(auto* u:ptr(g_ui->st.player_units[p]))if(!g_ui->unit_dying(u))g_ui->kill_unit(u);
 for(int i=0;i<72;i++)g_ui->state_functions::next_frame();
 g_campaign->melee_ai=true;g_campaign->melee_ai_level=level;g_campaign->ai_clock=100;
 for(int p=0;p<8;p++){g_campaign->towns[p]={};g_campaign->extra_towns[p].clear();g_ui->st.current_minerals[p]=g_ui->st.current_gas[p]=0;}
 auto race=ship==UnitTypes::Zerg_Overlord?race_t::zerg:ship==UnitTypes::Protoss_Shuttle?race_t::protoss:race_t::terran;
 g_ui->st.players[1].race=race;
 auto& town=g_campaign->towns[1];town.active=true;town.center=xy(320,320);
 home117=add117(race==race_t::zerg?UnitTypes::Zerg_Hatchery:race==race_t::protoss?UnitTypes::Protoss_Nexus:UnitTypes::Terran_Command_Center,1,town.center);
 add117(UnitTypes::Terran_Command_Center,0,xy(1792,1792));
}
static bool idle117(unit_t* ship){return g_campaign->ai_idle(ship)||(ship->order_type->id==Orders::PickupIdle&&!ship->order_target.unit);}
static void recover117(){g_campaign->ai_clock=23;g_campaign->ai_tick();}
static void observe117(const char* name,bool fixed){std::cout<<"OBSERVATION "<<name<<" repaired="<<fixed<<'\n';need89(fixed!=baseline117,name);recovered117+=fixed;}
static void order117(unit_t* u,Orders order,xy pos={},unit_t* target=nullptr){g_ui->issue_order(u,false,g_ui->get_order_type(order),{pos,target});}
static bool returning117(unit_t* ship,unit_t* home=nullptr){return ship->order_type->id==Orders::Move&&ship->order_target.pos==(home?home:home117)->position;}
static void arrivals117(){
 for(int level=0;level<3;level++)for(auto type:{UnitTypes::Terran_Dropship,UnitTypes::Protoss_Shuttle,UnitTypes::Zerg_Overlord}){
  reset117(level,type);auto* ship=add117(type,1,xy(1216,1056));auto id=g_ui->get_unit_id(ship);
  if(type==UnitTypes::Zerg_Overlord)need89(!g_ui->unit_provides_space(ship),"Supply Overlord unexpectedly starts with Ventral Sacs");
  recover117();std::cout<<"SHIP type="<<int(type)<<" order="<<int(ship->order_type->id)<<" idle="<<idle117(ship)<<" flags="<<ship->status_flags<<" nobrk="<<g_ui->u_iscript_nobrk(ship)<<" homes="<<g_campaign->ai_depots(1).size()<<'\n';observe117("Idle empty transport returns on native difficulty",returning117(ship));
  if(baseline117)continue;
  auto saved=save_game();auto originalHash=sync89();std::vector<uint64_t> hashes;
  for(int i=0;i<240;i++){native_step();hashes.push_back(sync89());}
  restore_game(saved);need89(sync89()==originalHash,"Returning transport save lost synchronized state");
  home117=find89(type==UnitTypes::Zerg_Overlord?UnitTypes::Zerg_Hatchery:type==UnitTypes::Protoss_Shuttle?UnitTypes::Protoss_Nexus:UnitTypes::Terran_Command_Center,1);
  for(int i=0;i<240;i++){native_step();need89(sync89()==hashes[i],"Returning transport save continuation diverged");}
  // Slow, unupgraded Overlords need considerably longer than Dropships.
  for(int i=0;i<4800;i++){ship=g_ui->get_unit(id);if(idle117(ship)&&g_ui->xy_length(ship->position-home117->position)<=256)break;native_step();}
  ship=g_ui->get_unit(id);home117=find89(type==UnitTypes::Zerg_Overlord?UnitTypes::Zerg_Hatchery:type==UnitTypes::Protoss_Shuttle?UnitTypes::Protoss_Nexus:UnitTypes::Terran_Command_Center,1);
  need89(ship&&home117&&g_ui->xy_length(ship->position-home117->position)<=256,"Returned transport never reached its home town");
  auto pos=ship->position;for(int i=0;i<96;i++)native_step();need89(g_ui->xy_length(ship->position-pos)<=32,"Transport jitters after reaching home");
 }
 std::cout<<"PASS all three races and native difficulties, slow supply Overlord, arrival, no idle jitter and exact 240-frame restore\n";
}
static void evasion117(){
 for(auto type:{UnitTypes::Terran_Dropship,UnitTypes::Protoss_Shuttle,UnitTypes::Zerg_Overlord}){
  reset117(1,type);auto* ship=add117(type,1,xy(1056,1056));auto id=g_ui->get_unit_id(ship);auto* raider=add117(UnitTypes::Terran_Marine,0,xy(992,1056));
  order117(ship,Orders::PlayerGuard);g_ui->on_hit_change_target(ship,raider);
  need89(ship->order_type->id==Orders::Move,"Real native attacked transport did not evade");
  auto escape=ship->order_target.pos;recover117();need89(ship->order_target.pos==escape,"Recovery interrupted active evasive flight");
  g_ui->kill_unit(raider);g_campaign->towns[1].active=false;g_campaign->melee_ai=false;
  for(int i=0;i<2400&&!idle117(ship);i++)native_step();
  need89(idle117(ship),"Native evasive Move did not finish as idle");
  g_campaign->towns[1].active=true;g_campaign->melee_ai=true;recover117();observe117("Transport returns after attacker retreats and evade finishes",returning117(g_ui->get_unit(id)));
 }
}
static void delivery117(){
 for(auto type:{UnitTypes::Terran_Dropship,UnitTypes::Protoss_Shuttle,UnitTypes::Zerg_Overlord}){
  reset117(1,type);auto* ship=add117(type,1,xy(1216,1056));auto* cargo=add117(UnitTypes::Terran_Marine,1,xy(1216,1120));
  if(type==UnitTypes::Zerg_Overlord)g_ui->st.upgrade_levels[1][UpgradeTypes::Ventral_Sacs]=1;
  g_ui->unit_load_target(ship,cargo);need89(g_ui->u_loaded(cargo),"Real transport load failed");
  campaign_ai::airlift lift;lift.transport=g_ui->get_unit_id(ship);lift.passengers.push_back(g_ui->get_unit_id(cargo));lift.target=xy(1792,1792);lift.landing=ship->position;lift.phase=1;lift.started=g_campaign->ai_clock;lift.retry=g_campaign->ai_clock+240;
  g_campaign->towns[1].lifts.push_back(lift);order117(ship,Orders::MoveUnload,ship->position);
  recover117();need89(g_ui->u_loaded(cargo)&&ship->order_type->id==Orders::MoveUnload,"Return logic stole loaded delivery");
  ship->main_order_timer=0;need89(g_ui->unit_unload(cargo),"Real native cargo unload failed");recover117();
  need89(g_campaign->towns[1].lifts.empty(),"Completed delivery kept stale reservation");
  need89(cargo->order_type->id==Orders::AttackMove,"Unloaded attack passenger lost its objective");
  observe117("Completed real airlift returns empty transport",returning117(ship));
 }
 reset117();auto* ship=add117(UnitTypes::Terran_Dropship,1,xy(1216,1056));auto* cargo=add117(UnitTypes::Terran_Marine,1,xy(1216,1120));
 campaign_ai::airlift lift;lift.transport=g_ui->get_unit_id(ship);lift.passengers.push_back(g_ui->get_unit_id(cargo));lift.target=xy(1792,1792);lift.started=g_campaign->ai_clock;
 g_campaign->towns[1].lifts.push_back(lift);order117(ship,Orders::PickupTransport,cargo->position,cargo);g_ui->kill_unit(cargo);
 recover117();g_campaign->towns[1].active=false;for(int i=0;i<120;i++)native_step();g_campaign->towns[1].active=true;recover117();
 need89(g_campaign->towns[1].lifts.empty(),"Dead final passenger left stale lift");observe117("Aborted pickup with final passenger dead returns ship",returning117(ship));
 // Untracked cargo must protect a ship even when the tracked final passenger dies.
 reset117();ship=add117(UnitTypes::Terran_Dropship,1,xy(1216,1056));cargo=add117(UnitTypes::Terran_Marine,1,xy(1216,1120));auto* other=add117(UnitTypes::Terran_Marine,1,xy(1280,1120));
 g_ui->unit_load_target(ship,other);lift={};lift.transport=g_ui->get_unit_id(ship);lift.passengers.push_back(g_ui->get_unit_id(cargo));lift.phase=1;g_campaign->towns[1].lifts.push_back(lift);g_ui->kill_unit(cargo);
 order117(ship,Orders::PlayerGuard);recover117();need89(g_ui->u_loaded(other)&&ship->order_type->id==Orders::PlayerGuard,"Untracked loaded cargo was stolen after final tracked passenger died");
}
static void preservation117(){
 for(auto order:{Orders::Move,Orders::Follow,Orders::PickupTransport,Orders::MoveUnload,Orders::Unload,Orders::AttackMove,Orders::Patrol,Orders::HoldPosition}){
  reset117();auto* ship=add117(UnitTypes::Terran_Dropship,1,xy(1216,1056));auto* passenger=add117(UnitTypes::Terran_Marine,1,xy(1280,1120));
  auto* target=(order==Orders::Follow||order==Orders::PickupTransport)?passenger:nullptr;
  order117(ship,order,xy(1408,1056),target);ship->main_order_timer=9;recover117();
  need89(ship->order_type->id==order&&ship->main_order_timer==9,"Active transport/scout/support order was overwritten");
 }
 reset117();auto* ship=add117(UnitTypes::Terran_Dropship,1,xy(1216,1056));order117(ship,Orders::PlayerGuard);
 g_ui->set_queued_order(ship,false,g_ui->get_order_type(Orders::Move),{xy(1408,1056),nullptr});recover117();need89(!ship->order_queue.empty()&&ship->order_type->id==Orders::PlayerGuard,"Explicit queued command was overwritten");
 reset117();ship=add117(UnitTypes::Terran_Dropship,1,xy(1216,1056));auto* passenger=add117(UnitTypes::Terran_Marine,1,xy(1280,1120));order117(ship,Orders::PlayerGuard);order117(passenger,Orders::EnterTransport,ship->position,ship);recover117();need89(ship->order_type->id==Orders::PlayerGuard,"Unregistered pending passenger lost its transport");
 reset117();ship=add117(UnitTypes::Terran_Dropship,1,xy(1216,1056));order117(ship,Orders::PlayerGuard);g_ui->u_set_status_flag(ship,unit_t::status_flag_disabled);recover117();need89(ship->order_type->id==Orders::PlayerGuard,"Disabled ship received return order");
 reset117();ship=add117(UnitTypes::Terran_Dropship,1,xy(1216,1056));order117(ship,Orders::PlayerGuard);
 campaign_ai::resource_guard97 guard;guard.type=int(UnitTypes::Terran_Dropship);guard.unit=g_ui->get_unit_id(ship);guard.home=ship->position;g_campaign->resource_guards97[1].push_back(guard);
 recover117();need89(ship->order_type->id==Orders::PlayerGuard&&g_campaign->ai_defence_reserved97(1,ship),"Reserved resource guard was recalled from its home");
 for(int policy:{0,3}){reset117();ship=add117(UnitTypes::Terran_Dropship,1,xy(1216,1056));order117(ship,Orders::PlayerGuard);g_campaign->melee_ai=policy!=0;g_campaign->melee_ai_level=policy;recover117();need89(ship->order_type->id==Orders::PlayerGuard,"Campaign/UMS/Original transport policy changed");}
 std::cout<<"PASS active movement, escorts, pickup/drop, loaded/queued/passenger work, disabled and authored/Original policies\n";
}
static void homes117(){
 reset117();auto* ship=add117(UnitTypes::Terran_Dropship,1,xy(1216,1056));auto* expansion=add117(UnitTypes::Terran_Command_Center,1,xy(1056,576));
 auto* raider=add117(UnitTypes::Terran_Marine,0,xy(1056,640));raider->sprite->visibility_flags|=2;
 recover117();observe117("Return avoids owned depot under visible anti-air attack",returning117(ship,home117));
 order117(ship,Orders::PlayerGuard);g_ui->kill_unit(raider);recover117();observe117("Nearest safe expansion is a valid return town",returning117(ship,expansion));
 order117(ship,Orders::PlayerGuard);g_campaign->towns[1].active=false;recover117();observe117("Surviving expansion remains home when main manager is inactive",returning117(ship,expansion));
 order117(ship,Orders::PlayerGuard);g_ui->kill_unit(expansion);recover117();observe117("Destroyed home falls back to surviving depot",returning117(ship,home117));
 order117(ship,Orders::PlayerGuard);g_ui->kill_unit(home117);recover117();need89(ship->order_type->id==Orders::PlayerGuard,"No home produced an invented return destination");
 reset117();ship=add117(UnitTypes::Terran_Dropship,1,home117->position+xy(128,64));order117(ship,Orders::PlayerGuard);recover117();need89(ship->order_type->id==Orders::PlayerGuard,"Ship already in home radius was moved");
}
static void builder_save117(){
 reset117();auto* ship=add117(UnitTypes::Terran_Dropship,1,xy(1216,1056));auto* worker=add117(UnitTypes::Terran_SCV,1,xy(1216,1120));
 g_ui->unit_load_target(ship,worker);campaign_ai::airlift lift;lift.transport=g_ui->get_unit_id(ship);lift.passengers.push_back(g_ui->get_unit_id(worker));lift.target=xy(1408,1120);lift.landing=ship->position;lift.phase=1;lift.build_type=int(UnitTypes::Terran_Command_Center);lift.retry=1000;
 g_campaign->towns[1].lifts.push_back(lift);ship->main_order_timer=0;need89(g_ui->unit_unload(worker),"Builder unload failed");recover117();
 need89(g_campaign->towns[1].lifts.size()==1&&g_campaign->towns[1].lifts.front().phase==2,"Real builder did not enter post-drop footprint wait");
 need89(!returning117(ship),"Waiting builder transport was prematurely released");
 bool rejected=false;std::vector<uint8_t> saved;try{saved=save_game();}catch(const std::exception&){rejected=true;}
 observe117("Builder phase2 waiting save is accepted",!rejected);
 if(!baseline117){
  auto before=sync89();for(int i=0;i<120;i++)native_step();auto future=sync89();restore_game(saved);need89(sync89()==before,"Builder phase2 restore lost state");for(int i=0;i<120;i++)native_step();need89(sync89()==future,"Builder phase2 continuation diverged");
  // Phase2 is meaningful only for a build delivery, never an attack payload.
  g_campaign->towns[1].lifts.front().build_type=-1;rejected=false;try{save_game();}catch(const std::exception&){rejected=true;}need89(rejected,"Invalid combat phase2 save was accepted");
 }
}
int main(int argc,char**argv){try{
 std::cout.setf(std::ios::unitbuf);need89(argc==4,"CORE_DATA MAP candidate|baseline");core89(argv[1]);map117=argv[2];baseline117=std::string(argv[3])=="baseline";
 arrivals117();evasion117();delivery117();preservation117();homes117();builder_save117();close_game();
 std::cout<<"RESULT {\"passed\":true,\"checks\":"<<checks89<<",\"recoveredScenarios\":"<<recovered117<<",\"patchOffControl\":"<<(baseline117?"true":"false")<<",\"engineVersion\":"<<native_replay::ENGINE<<"}\n";return 0;
}catch(const std::exception&e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
