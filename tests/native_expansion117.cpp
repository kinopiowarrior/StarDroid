// Controlled scenarios exercise real native units/orders, save continuation,
// and actual combat. The optional negative control restores only defense116.
#define main retained_expansion117_main
#include "native_ums_integration89.cpp"
#undef main
static std::string map117;
static bool baseline117=false;
static int recovered117=0;
static unit_t* add117(UnitTypes type,int owner,xy pos,bool complete=true){
 auto* u=complete?g_ui->create_completed_unit(g_ui->get_unit_type(type),pos,owner):g_ui->create_unit(g_ui->get_unit_type(type),pos,owner);
 need89(u!=nullptr,"Cannot create expansion fixture unit");
 if(g_ui->ut_building(u))g_ui->u_set_status_flag(u,unit_t::status_flag_grounded_building);
 g_ui->u_unset_status_flag(u,unit_t::status_flag_disabled);return u;
}
static void reset117(int level=1){
 close_game();open_archive(3,map117);int races[8]={1,1,1,1,1,1,1,1},controllers[8]={1,2,0,0,0,0,0,0};
 configured_init(640,480,0,races,controllers,level,true,false,false,nullptr,false,false,true);
 g_ui->competitive=false;g_campaign->threads.clear();g_campaign->spawned.clear();
 for(int p=0;p<12;++p)for(auto* u:ptr(g_ui->st.player_units[p]))if(!g_ui->unit_dying(u))g_ui->kill_unit(u);
 g_campaign->melee_ai=true;g_campaign->melee_ai_level=level;g_campaign->base_defence_enabled=true;g_campaign->ai_clock=13000;
 for(int p=0;p<8;++p){g_campaign->towns[p]={};g_campaign->extra_towns[p].clear();g_campaign->defence_regions97[p].clear();g_campaign->defence_alerts[p]={};g_campaign->defence_scripted97[p]=false;g_campaign->defence_lists96[p]={};g_ui->st.current_minerals[p]=g_ui->st.current_gas[p]=0;}
 g_campaign->towns[1].active=true;g_campaign->towns[1].center={320,320};add117(UnitTypes::Terran_Command_Center,1,{320,320});
 add117(UnitTypes::Terran_Command_Center,0,{320,1792});
}
static unit_t* raid117(xy pos,UnitTypes type=UnitTypes::Terran_Marine){auto* u=add117(type,0,pos);u->sprite->visibility_flags|=2;return u;}
static int assigned117(){int n=0;for(auto& r:g_campaign->defence_regions97[1])n+=int(r.defenders.size());return n;}
static void observation117(const char* name,bool repaired){std::cout<<"OBSERVATION "<<name<<" repaired="<<repaired<<"\n";need89(repaired!=baseline117,name);recovered117+=repaired;}
static void distant117(){
 const UnitTypes bases[]={UnitTypes::Terran_Command_Center,UnitTypes::Zerg_Hatchery,UnitTypes::Protoss_Nexus};
 const UnitTypes troops[]={UnitTypes::Terran_Marine,UnitTypes::Zerg_Hydralisk,UnitTypes::Protoss_Dragoon};
 for(int level=0;level<3;++level)for(int race=0;race<3;++race){
  reset117(level);g_ui->st.players[1].race=race==0?race_t::terran:race==1?race_t::zerg:race_t::protoss;
  auto* base=add117(bases[race],1,{1600,512},false);need89(!g_ui->u_completed(base),"Expansion should still be under construction");
  auto* enemy=raid117({1792,512});std::vector<unit_t*> reserves;
  for(int i=0;i<10;++i)reserves.push_back(add117(troops[race],1,{384+32*(i%4),640+40*(i/4)}));
  need89(g_ui->units_distance(reserves.front(),base)>1024,"Fixture must exceed legacy defense radius");
  g_campaign->on_scenario_attack(base,enemy);g_campaign->ai_defend(1);
  bool advancing=false;for(auto* u:reserves)advancing|=u->order_type->id==Orders::AttackMove&&u->order_target.pos==enemy->position;
  observation117("Remote unfinished expansion receives reserves",advancing);
  if(!baseline117){need89(assigned117()<int(reserves.size()),"One raider pulled every idle unit");
   need89(!g_campaign->defence_scripted97[1],"Native response forged authored composition flag");
   for(auto* u:reserves)if(g_campaign->ai_defence_reserved97(1,u))need89(u->order_type->id==Orders::AttackMove&&u->order_target.pos==enemy->position,"Reserved defender lacks real attack order");
  }
 }
 reset117();auto* base=add117(UnitTypes::Protoss_Nexus,1,{1600,512},false);auto* enemy=raid117({1792,512});
 auto* reserve=add117(UnitTypes::Terran_Marine,1,{384,640});g_campaign->towns[1].active=false;
 g_campaign->extra_towns[1].push_back({});g_campaign->extra_towns[1].back().pending=true;g_campaign->extra_towns[1].back().center=base->position;
 g_campaign->on_scenario_attack(base,enemy);g_campaign->ai_defend(1);observation117("Pending expansion survives inactive main town",reserve->order_type->id==Orders::AttackMove&&reserve->order_target.pos==enemy->position);
}
static void simultaneous117(){
 reset117();auto* a=add117(UnitTypes::Terran_Command_Center,1,{1600,416},false);auto* b=add117(UnitTypes::Protoss_Nexus,1,{1600,1600},false);
 auto* ea=raid117({1792,416});auto* eb=raid117({1792,1600});std::vector<unit_t*> troops;
 for(int i=0;i<12;++i)troops.push_back(add117(UnitTypes::Terran_Marine,1,{384+(i%4)*32,832+(i/4)*40}));
 g_campaign->on_scenario_attack(a,ea);g_campaign->on_scenario_attack(b,eb);g_campaign->ai_defend(1);
 int first=0,second=0;std::set<unsigned> ids;
 for(auto& r:g_campaign->defence_regions97[1])for(auto id:r.defenders)need89(ids.insert(id.raw_value).second,"Defender assigned to multiple incidents");
 for(auto* u:troops)if(u->order_type->id==Orders::AttackMove){first+=u->order_target.pos==ea->position;second+=u->order_target.pos==eb->position;}
 observation117("Two simultaneous remote expansions receive separate responders",first>0&&second>0);
 if(baseline117)return;
 need89(assigned117()<=12,"Expansion response exceeded owner-wide reserve cap");g_campaign->ai_validate_defence97();
 // A second management pass must not restart healthy defensive movement.
 for(auto* u:troops)if(g_campaign->ai_defence_reserved97(1,u)){u->order_state=1;u->main_order_timer=7;}
 g_campaign->ai_clock+=24;g_campaign->ai_defend(1);
 for(auto* u:troops)if(g_campaign->ai_defence_reserved97(1,u))need89(u->order_state==1&&u->main_order_timer==7,"Healthy defensive path restarted");
 for(auto* u:troops)if(g_campaign->ai_defence_reserved97(1,u)){g_ui->issue_order(u,false,g_ui->get_order_type(Orders::Stop),{u->position,nullptr});}
 g_campaign->ai_attack(1,true);for(auto* u:troops)if(g_campaign->ai_defence_reserved97(1,u))need89(!g_campaign->ai_attacking_any115(1,u),"Offensive launch stole reserved defender");
 auto saved=save_game();const auto before=world_bytes89();const auto hash=sync89();restore_game(saved);
 need89(world_bytes89()==before&&sync89()==hash,"Native expansion reservations failed exact save roundtrip");
 for(int i=0;i<96;++i)native_step();auto continuation=world_bytes89();auto continuationHash=sync89();restore_game(saved);
 for(int i=0;i<96;++i)native_step();need89(world_bytes89()==continuation&&sync89()==continuationHash,"Expansion defense continuation diverged after restore");
 std::cout<<"PASS simultaneous raids, unique reservations, stable paths, wave exclusion, save/hash continuation\n";
}
static void preserve117(){
 reset117();auto* base=add117(UnitTypes::Terran_Command_Center,1,{1600,512},false);auto* enemy=raid117({1792,512});
 auto* moving=add117(UnitTypes::Terran_Marine,1,{800,800});g_campaign->towns[1].attackers.push_back(g_ui->get_unit_id(moving));
 g_ui->issue_order(moving,false,g_ui->get_order_type(Orders::AttackMove),{{320,1792},nullptr});moving->main_order_timer=9;
 auto* idleWave=add117(UnitTypes::Terran_Marine,1,{832,800});g_campaign->extra_towns[1].push_back({});g_campaign->extra_towns[1].back().attackers.push_back(g_ui->get_unit_id(idleWave));
 auto* fighter=add117(UnitTypes::Terran_Marine,1,{900,800});g_ui->issue_order(fighter,false,fighter->unit_type->attack_unit,{enemy->position,enemy});fighter->main_order_timer=8;
 auto* queued=add117(UnitTypes::Terran_Marine,1,{960,800});g_ui->set_queued_order(queued,false,g_ui->get_order_type(Orders::Move),{{800,900},nullptr});
 auto* ghost=add117(UnitTypes::Terran_Ghost,1,{1024,800});g_ui->issue_order(ghost,false,g_ui->get_order_type(Orders::CastLockdown),{enemy->position,enemy});
 auto* ship=add117(UnitTypes::Terran_Dropship,1,{1100,800});auto* passenger=add117(UnitTypes::Terran_Marine,1,{1100,850});
 campaign_ai::airlift lift;lift.transport=g_ui->get_unit_id(ship);lift.passengers.push_back(g_ui->get_unit_id(passenger));lift.target={320,1792};lift.landing=lift.target;g_campaign->extra_towns[1].back().lifts.push_back(lift);
 auto* worker=add117(UnitTypes::Terran_SCV,1,{1160,800});auto* spare=add117(UnitTypes::Terran_Battlecruiser,1,{384,640});
 g_campaign->on_scenario_attack(base,enemy);g_campaign->ai_defend(1);
 need89(moving->main_order_timer==9&&moving->order_target.pos==xy(320,1792),"Expansion response interrupted healthy attack wave");
 need89(!g_campaign->ai_defence_reserved97(1,idleWave),"Expansion response stole other town's attacker");
 need89(fighter->main_order_timer==8&&fighter->order_target.unit==enemy,"Expansion response interrupted active fight");
 need89(!queued->order_queue.empty()&&!g_campaign->ai_defence_reserved97(1,queued),"Expansion response stole queued unit");
 need89(ghost->order_type->id==Orders::CastLockdown,"Expansion response cancelled spell");
 need89(!g_campaign->ai_defence_reserved97(1,passenger)&&!g_campaign->ai_defence_reserved97(1,ship),"Expansion response stole transport job");
 need89(!g_campaign->ai_defence_reserved97(1,worker),"Expansion response drafted worker");
 // A single existing combatant already covers part of the required strength.
 need89(assigned117()<=1,"Existing fight was ignored when sizing reinforcement");
 std::cout<<"PASS healthy attack waves, cross-town ownership, active fights, casts, queues, workers and airlifts\n";
}
static void boundaries117(){
 for(int mode=0;mode<4;++mode){reset117(mode==2?3:1);if(mode==0)g_campaign->melee_ai=false;if(mode==1)g_campaign->base_defence_enabled=false;
  auto* base=add117(UnitTypes::Terran_Command_Center,1,{1600,512},false);auto* enemy=raid117({1792,512});auto* spare=add117(UnitTypes::Terran_Marine,1,{384,640});
  if(mode==3)enemy->sprite->visibility_flags&=~2;
  if(mode!=3)g_campaign->on_scenario_attack(base,enemy);g_campaign->ai_defend(1);
  need89(assigned117()==0&&spare->order_type->id!=Orders::AttackMove,"Expansion policy crossed UMS/Original/disabled/fog boundary");
 }
 reset117();auto* base=add117(UnitTypes::Terran_Command_Center,1,{1600,512});auto* enemy=raid117({1792,512});auto* wrong=add117(UnitTypes::Protoss_Zealot,1,{384,640});
 g_ui->kill_unit(enemy);enemy=raid117({1792,512},UnitTypes::Zerg_Guardian);auto* air=add117(UnitTypes::Terran_Marine,1,{416,640});g_campaign->ai_defend(1);
 need89(!g_campaign->ai_defence_reserved97(1,wrong)&&g_campaign->ai_defence_reserved97(1,air),"Anti-air response used incompatible weapons");
 reset117();base=add117(UnitTypes::Terran_Command_Center,1,{1600,512});enemy=raid117({1792,512});auto* ground=add117(UnitTypes::Terran_Marine,1,{384,640});
 auto* region=const_cast<regions_t::region*>(g_ui->get_region_at(enemy->position));auto group=region->group_index;region->group_index=group+100;
 g_campaign->ai_defend(1);need89(!g_campaign->ai_defence_reserved97(1,ground),"Ground responder crossed disconnected path groups");region->group_index=group;
 std::cout<<"PASS UMS/Original/disabled/fog, anti-air and reachability boundaries\n";
}
static void lifecycle117(){
 reset117();auto* base=add117(UnitTypes::Terran_Command_Center,1,{1600,512});auto* enemy=raid117({1792,512});auto* spare=add117(UnitTypes::Terran_Marine,1,{384,640});g_campaign->ai_defend(1);
 need89(g_campaign->ai_defence_reserved97(1,spare),"Lifecycle scenario lacks defender");g_ui->give_unit_to(spare,0);g_campaign->ai_clock+=24;g_campaign->ai_defend(1);need89(!g_campaign->ai_defence_reserved97(1,spare),"Ownership transfer retained defender");
 g_ui->give_unit_to(base,0);g_campaign->ai_clock+=24;g_campaign->ai_defend(1);need89(assigned117()==0,"Captured expansion retained responder reservation");
 reset117();base=add117(UnitTypes::Terran_Command_Center,1,{1600,512});enemy=raid117({1792,512});spare=add117(UnitTypes::Terran_Marine,1,{384,640});g_campaign->ai_defend(1);
 g_ui->kill_unit(enemy);g_campaign->ai_clock+=193;g_campaign->ai_defend(1);need89(g_campaign->defence_regions97[1].empty(),"Cleared raid retained expired reservations");
 std::cout<<"PASS ownership transfer, captured base and no-threat expiry\n";
}
static void sizing117(){
 reset117();auto* base=add117(UnitTypes::Terran_Command_Center,1,{1600,512});auto* enemy=raid117({1792,512});
 auto* firing=add117(UnitTypes::Terran_Battlecruiser,1,{1720,640});g_ui->issue_order(firing,false,firing->unit_type->attack_unit,{enemy->position,enemy});
 g_ui->u_set_status_flag(firing,unit_t::status_flag_order_not_interruptible);g_ui->u_set_status_flag(firing,unit_t::status_flag_iscript_nobrk);
 for(int i=0;i<8;++i)add117(UnitTypes::Terran_Marine,1,{384+32*i,640});g_campaign->ai_defend(1);
 need89(assigned117()==0&&firing->order_target.unit==enemy,"Firing animation was omitted from defensive strength");
 reset117();add117(UnitTypes::Terran_Command_Center,1,{1600,416});add117(UnitTypes::Protoss_Nexus,1,{1600,1600});
 for(int i=0;i<14;++i)raid117({1740+(i%4)*32,320+(i/4)*40});auto* second=raid117({1792,1600});
 for(int i=0;i<20;++i)add117(UnitTypes::Terran_Marine,1,{320+(i%5)*32,800+(i/5)*40});g_campaign->ai_defend(1);
 int remote=0;for(auto& region:g_campaign->defence_regions97[1])for(auto id:region.defenders)remote+=g_ui->get_unit(id)->order_target.pos==second->position;
 need89(assigned117()==12&&remote>0,"Large raid exhausted response before other expansion received help");
 std::cout<<"PASS firing strength, bounded reinforcement and distant-site fairness under large raid\n";
}
static void combat117(){
 reset117();auto* base=add117(UnitTypes::Terran_Command_Center,1,{1600,512});auto* enemy=raid117({1792,512},UnitTypes::Zerg_Zergling);
 for(int i=0;i<6;++i)add117(UnitTypes::Terran_Marine,1,{384+(i%3)*32,640+(i/3)*40});
 auto enemyId=g_ui->get_unit_id(enemy);int hp=enemy->hp.raw_value;
 g_ui->issue_order(enemy,false,enemy->unit_type->attack_unit,{base->position,base});
 // Advance only native frames: damage notification, scheduler, pathing and
 // weapons must actually cooperate; no injected defense call or orders.
 bool responded=false,damaged=false;
 for(int i=0;i<900;++i){native_step();responded|=assigned117()>0;auto* live=g_ui->get_unit(enemyId);damaged|=!live||g_ui->unit_dying(live)||live->hp.raw_value<hp;}
 need89(responded&&damaged,"Natural native frames did not bring distant defenders into combat");
 std::cout<<"PASS actual expansion raid, scheduled response, native travel and weapon damage over900frames\n";
}
int main(int argc,char**argv){try{std::cout.setf(std::ios::unitbuf);need89(argc==4,"CORE_DATA MAP candidate|baseline");core89(argv[1]);map117=argv[2];baseline117=std::string(argv[3])=="baseline";
 distant117();simultaneous117();if(!baseline117){preserve117();boundaries117();lifecycle117();sizing117();combat117();}close_game();
 std::cout<<"RESULT {\"passed\":true,\"checks\":"<<checks89<<",\"recoveredScenarios\":"<<recovered117<<",\"baselineDefense116\":"<<(baseline117?"true":"false")<<",\"engineVersion\":"<<native_replay::ENGINE<<"}\n";return 0;
 }catch(const std::exception&e){std::cerr<<"FAIL "<<e.what()<<"\n";return 1;}}
