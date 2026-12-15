// Real imported data, normal resource payment, unit orders and frame progression.
#define main integration89_main
#include "native_ums_integration89.cpp"
#undef main
static bool baseline140=false;
static int repaired140=0;
static std::string data140,flat140;
static void observation140(bool value,const char* why){std::cout<<"OBSERVATION "<<why<<" fixed="<<value<<'\n';need89(value!=baseline140,why);repaired140+=value;}
static unit_t* add140(UnitTypes type,int owner,xy pos){auto* u=g_ui->create_completed_unit(g_ui->get_unit_type(type),pos,owner);need89(u,"Cannot create controlled AI unit");if(g_ui->ut_building(u))g_ui->u_set_status_flag(u,unit_t::status_flag_grounded_building);g_ui->u_unset_status_flag(u,unit_t::status_flag_disabled);return u;}
static void clear140(){g_ui->competitive=false;g_campaign->threads.clear();g_campaign->spawned.clear();for(int p=0;p<12;p++){a_vector<unit_t*> remove;for(auto* u:ptr(g_ui->st.player_units[p]))if(!g_ui->ut_turret(u))remove.push_back(u);for(auto* u:remove)if(!g_ui->unit_dying(u))g_ui->kill_unit(u);}for(int i=0;i<96;i++)g_ui->state_functions::next_frame();g_campaign->towns={};for(auto& x:g_campaign->extra_towns)x.clear();g_campaign->ai_clock=100;g_ui->outcome=0;for(int p=0;p<8;p++)g_ui->st.current_minerals[p]=g_ui->st.current_gas[p]=0;}
static void controlled140(int race=0,int level=1){close_game();open_archive(3,flat140);int races[8]={1,race},slots[8]={1,2};configured_init(640,480,0,races,slots,level,true,false,false,nullptr,false,false,true);clear140();g_campaign->melee_ai=true;g_campaign->melee_ai_level=level;g_ui->st.players[1].race=race_t(race);g_ui->st.players[1].controller=player_t::controller_computer_game;g_ui->st.supply_available[1][race]=fp1::integer(200);auto& a=g_campaign->towns[1];a.active=true;a.center={512,512};}
static void transport_requests140(){
 for(int level=0;level<4;level++)for(int race=0;race<3;race++){
  controlled140(race,level);a_vector<campaign_ai::request> req;g_campaign->ai_transport_requests(1,8,req);int type=race==0?42:race==1?11:69;int requested=0;for(auto r:req)if(r.type==type)requested=r.amount;need89(requested==1,"One-worker/default ferry demand changed");
  g_campaign->transports_off95[1]=true;req.clear();g_campaign->ai_transport_requests(1,16,req);need89(req.empty(),"Authored transports_off ignored");
 }
 controlled140();auto* lair=add140(UnitTypes::Zerg_Lair,1,{512,512});add140(UnitTypes::Zerg_Spawning_Pool,1,{768,512});
 // Existing supply carriers must already meet the transport request, or
 // priority-110 Overlord morphs consume the only larva and mask gas starvation.
 add140(UnitTypes::Zerg_Overlord,1,{512,800});add140(UnitTypes::Zerg_Overlord,1,{640,800});
 auto* larva=add140(UnitTypes::Zerg_Larva,1,{544,640});larva->connected_unit=lair;g_ui->st.current_minerals[1]=1000;g_ui->st.current_gas[1]=199;
 // This priority is created by a blocked real attack, unlike the ordinary
 // optional upgrade request. An army morph must not consume its saved gas.
 g_campaign->ai_transport_requests(1,16,g_campaign->towns[1].builds);
 g_campaign->towns[1].builds.push_back({38,12,100});add140(UnitTypes::Zerg_Hydralisk_Den,1,{768,768});
 for(int i=0;i<96;i++)g_ui->state_functions::next_frame();
 g_campaign->ai_manage(1);bool reserved=g_ui->st.current_gas[1]==199&&!g_ui->st.upgrade_upgrading[1][UpgradeTypes::Ventral_Sacs];
 observation140(reserved,"Ventral Sacs budget survives affordable army demand");
 // Remove other production and supply work, then exercise the native action.
 for(auto* u:ptr(g_ui->st.player_units[1]))if(g_ui->unit_is(u,UnitTypes::Zerg_Larva))g_ui->kill_unit(u);
 g_ui->st.current_minerals[1]=1000;g_ui->st.current_gas[1]=200;g_campaign->towns[1].builds.clear();g_campaign->ai_manage(1);
 need89(g_ui->st.upgrade_upgrading[1][UpgradeTypes::Ventral_Sacs],"Affordable transport upgrade did not start");need89(g_ui->st.current_gas[1]==0,"Transport upgrade did not pay real gas cost");
 // Campaign/Original spending rules must not pick up the custom reservation.
 for(bool original:{false,true}){controlled140();lair=add140(UnitTypes::Zerg_Lair,1,{512,512});g_ui->st.current_minerals[1]=1000;g_ui->st.current_gas[1]=200;g_campaign->towns[1].active=false;g_campaign->melee_ai=original;g_campaign->melee_ai_level=3;g_campaign->ai_transport_requests(1,8,g_campaign->towns[1].builds);g_campaign->ai_manage(1);need89(!g_ui->st.upgrade_upgrading[1][UpgradeTypes::Ventral_Sacs],"Inactive authored town gained custom transport spending");}
}
static void ghost140(){
 controlled140(1);add140(UnitTypes::Terran_Command_Center,1,{512,512});auto* barracks=add140(UnitTypes::Terran_Barracks,1,{896,512});add140(UnitTypes::Terran_Academy,1,{1200,512});auto* facility=add140(UnitTypes::Terran_Science_Facility,1,{512,896});auto* covert=add140(UnitTypes::Terran_Covert_Ops,1,{640,928});facility->building.addon=covert;covert->connected_unit=facility;
 auto* first=add140(UnitTypes::Terran_Ghost,1,{960,800});auto* second=add140(UnitTypes::Terran_Ghost,1,{1000,800});g_campaign->towns[1].attackers={g_ui->get_unit_id(first),g_ui->get_unit_id(second)};
 add140(UnitTypes::Terran_Medic,1,{1050,800});add140(UnitTypes::Terran_Medic,1,{1100,800});for(int i=0;i<96;i++)g_ui->state_functions::next_frame();
 g_campaign->towns[1].builds={{0,12,76}};g_campaign->ai_clock=10001;g_ui->st.current_minerals[1]=1000;g_ui->st.current_gas[1]=0;
 // The higher priority Ghost used to reserve the empty gas bank indefinitely,
 // although two healthy Ghosts were already serving in the attack force.
 g_campaign->ai_manage(1);bool marine=!barracks->build_queue.empty()&&barracks->build_queue.front()->id==UnitTypes::Terran_Marine;
 observation140(marine,"Deployed Ghosts no longer starve affordable Marines");
}
static void construction140(){
 controlled140(1);add140(UnitTypes::Terran_Command_Center,1,{512,512});
 auto* first=add140(UnitTypes::Terran_SCV,1,{640,640});g_ui->st.current_minerals[1]=1000;
 need89(g_campaign->ai_produce(1,109),"First paid supply order rejected");
 unit_t* abandoned=nullptr;
 for(int f=0;f<1200&&!abandoned;f++){g_ui->state_functions::next_frame();for(auto* u:ptr(g_ui->st.player_units[1]))if(g_ui->unit_is(u,UnitTypes::Terran_Supply_Depot))abandoned=u;}
 need89(abandoned&&!g_ui->u_completed(abandoned),"First construction never started");
 auto* second=add140(UnitTypes::Terran_SCV,1,{704,640});need89(g_campaign->ai_produce(1,109),"Second paid supply order rejected");
 unit_t* staffed=nullptr;
 for(int f=0;f<1200&&!staffed;f++){g_ui->state_functions::next_frame();for(auto* u:ptr(g_ui->st.player_units[1]))if(u!=abandoned&&g_ui->unit_is(u,UnitTypes::Terran_Supply_Depot))staffed=u;}
 need89(staffed&&!g_ui->u_completed(abandoned),"Overlapping construction fixture failed");
 need89(g_ui->has_active_builder113(staffed),"Second construction has no real SCV");
 g_ui->issue_order(first,false,g_ui->get_order_type(Orders::Stop),{});
 for(int f=0;f<24;f++)g_ui->state_functions::next_frame();
 need89(!g_ui->has_active_builder113(abandoned),"Stopped SCV still owns construction");
 auto* reserve=add140(UnitTypes::Terran_SCV,1,staffed->position+xy(96,0));(void)reserve;(void)second;
 g_campaign->ai_clock=240;g_campaign->ai_resume_construction(1);
 bool rescued=false;for(auto* u:ptr(g_ui->st.player_units[1]))if(g_ui->unit_is(u,UnitTypes::Terran_SCV)&&u->order_type->id==Orders::ConstructingBuilding&&u->order_target.unit==abandoned)rescued=true;
 observation140(rescued,"Staffed sites no longer starve abandoned construction recovery");
 if(!baseline140){for(int f=0;f<1200;f++)g_ui->state_functions::next_frame();need89(g_ui->u_completed(abandoned)&&g_ui->u_completed(staffed),"Recovered paid construction did not finish");}
}
static unit_t* room140(UnitTypes type,int owner,xy origin){
 for(int ring=0;ring<24;ring++)for(int y=-ring;y<=ring;y++)for(int x=-ring;x<=ring;x++){
  if(std::abs(x)!=ring&&std::abs(y)!=ring)continue;xy pos=origin+xy(x*32,y*32);const auto* ut=g_ui->get_unit_type(type);
  if(!g_ui->unit_type_can_fit_at(ut,pos)||(!g_ui->ut_flyer(ut)&&!g_ui->is_reachable(pos,origin)))continue;bool clear=true;for(auto* u:g_ui->find_units(g_ui->square_at(pos,80)))if(!g_ui->unit_dying(u))clear=false;
  if(clear)return add140(type,owner,pos);
 }throw std::runtime_error("No open fixture position");
}
static void assault140(){
 close_game();open_archive(3,data140+"/StarCraft.mpq");openbw_init_campaign(640,480,104);g_ui->competitive=false;
 const_cast<game_state&>(g_ui->game_st).triggers.clear();for(auto& t:g_ui->st.running_triggers)t.clear();
 unit_t* enemy=nullptr;xy home;for(auto* u:ptr(g_ui->st.player_units[3]))if(g_ui->ut_resource_depot(u)){enemy=u;break;}
 for(auto* u:ptr(g_ui->st.player_units[1]))if(g_ui->unit_is(u,UnitTypes::Terran_Marine)){home=u->position;break;}
 need89(enemy,"Missing island scenario enemy");auto enemyId=g_ui->get_unit_id(enemy);xy target=enemy->position;g_ui->u_unset_status_flag(enemy,unit_t::status_flag_invincible);enemy->hp=fp8::integer(20000);
 g_campaign->threads.clear();g_campaign->spawned.clear();g_campaign->towns={};for(auto& t:g_campaign->extra_towns)t.clear();
 for(int p=0;p<12;p++){a_vector<unit_t*> remove;for(auto* u:ptr(g_ui->st.player_units[p]))if(u!=enemy&&!g_ui->ut_turret(u))remove.push_back(u);for(auto* u:remove)if(!g_ui->unit_dying(u))g_ui->kill_unit(u);}
 for(int i=0;i<96;i++)g_ui->state_functions::next_frame();g_campaign->melee_ai=true;g_campaign->melee_ai_level=1;g_campaign->ai_clock=100;g_ui->st.players[1].race=race_t::zerg;g_ui->st.players[1].controller=player_t::controller_computer_game;g_ui->outcome=0;
 g_ui->st.current_minerals[1]=g_ui->st.current_gas[1]=0;g_ui->st.upgrade_levels[1][UpgradeTypes::Ventral_Sacs]=0;const_cast<game_state&>(g_ui->game_st).max_upgrade_levels[1][UpgradeTypes::Ventral_Sacs]=1;
 auto& town=g_campaign->towns[1];town.active=true;town.center=home;
 std::vector<unit_id> cargo;for(int i=0;i<8;i++){auto* u=room140(UnitTypes::Terran_Marine,1,home);need89(!g_ui->is_reachable(u,target),"Transport fixture is not on another island");cargo.push_back(g_ui->get_unit_id(u));town.attackers.push_back(cargo.back());}
 a_vector<campaign_ai::request> requests;g_campaign->ai_airlifts(1,requests);int ships=0;for(auto r:requests)if(r.type==42)ships=r.amount;observation140(ships==2,"Normal assault requests two carriers for one full initial wave");
 room140(UnitTypes::Zerg_Lair,1,home+xy(-256,-256));
 std::vector<unit_id> carriers;for(int i=0;i<2;i++)carriers.push_back(g_ui->get_unit_id(room140(UnitTypes::Zerg_Overlord,1,home+xy(64*i,64))));
 for(int i=0;i<8;i++){auto* u=room140(UnitTypes::Terran_Marine,1,home);cargo.push_back(g_ui->get_unit_id(u));town.attackers.push_back(cargo.back());}
 for(int i=0;i<96;i++)g_ui->state_functions::next_frame();g_ui->st.current_minerals[1]=1000;g_ui->st.current_gas[1]=200;std::set<unsigned> loaded,delivered;bool twoJobs=false,saved=false,researchStarted=false,researchFinished=false;int peak=0;
 for(int frame=0;frame<22000&&delivered.size()<cargo.size();frame++){
  // Keep a legal, attackable objective alive until the last ship arrives.
  // Zerg regeneration clamps artificial over-max HP, so replenish it normally.
  if(auto* objective=g_ui->get_unit(enemyId))objective->hp=fp8::integer(1250);native_step();researchStarted|=g_ui->st.upgrade_upgrading[1][UpgradeTypes::Ventral_Sacs];researchFinished|=g_ui->player_has_upgrade(1,UpgradeTypes::Ventral_Sacs);if(frame%24)continue;peak=std::max(peak,int(g_campaign->towns[1].lifts.size()));twoJobs|=g_campaign->towns[1].lifts.size()>=2;
  for(auto id:cargo)if(auto* u=g_ui->get_unit(id)){if(g_ui->u_loaded(u)){need89(researchFinished,"Overlord loaded cargo before Ventral Sacs completed");loaded.insert(id.raw_value);}else if(loaded.count(id.raw_value)&&g_ui->is_reachable(u,target))delivered.insert(id.raw_value);}
  if(loaded.size()>=2&&!saved){auto snapshot=save_game();std::vector<uint64_t> hashes;for(int i=0;i<48;i++){native_step();hashes.push_back(sync89());}restore_game(snapshot);for(int i=0;i<48;i++){native_step();need89(sync89()==hashes[i],"Two-Overlord ferry diverged after restore");}saved=true;}
 }
 for(auto id:cargo)if(!delivered.count(id.raw_value)){auto* u=g_ui->get_unit(id);std::cout<<"MISSING "<<id.raw_value<<" loadedBefore="<<loaded.count(id.raw_value)<<" live="<<bool(u);if(u)std::cout<<" pos="<<u->position.x<<","<<u->position.y<<" order="<<int(u->order_type->id)<<" loaded="<<g_ui->u_loaded(u)<<" dying="<<g_ui->unit_dying(u);std::cout<<"\n";}
 std::cout<<"ASSAULT loaded="<<loaded.size()<<" delivered="<<delivered.size()<<" peakJobs="<<peak<<'\n';need89(researchStarted&&researchFinished&&g_ui->st.current_gas[1]==0,"Island army did not pay for and complete Ventral Sacs");need89(twoJobs&&saved&&delivered.size()==16,"Two real Overlords did not load and deliver the island army");
}
static void growth140(){
 close_game();open_archive(3,"app/src/main/assets/native/weave.scx");int races[8]={1,1},slots[8]={1,2};configured_init(640,480,0,races,slots,1,true,false,false);g_ui->competitive=false;
 for(int frame=0;frame<30000;frame++)native_step();
 int barracks=g_campaign->ai_count(1,111,true),factories=g_campaign->ai_count(1,113,true),tanks=g_campaign->ai_count(1,5),goliaths=g_campaign->ai_count(1,3),marines=g_campaign->ai_count(1,0),firebats=g_campaign->ai_count(1,32);
 std::cout<<"GROWTH barracks="<<barracks<<" factories="<<factories<<" tanks="<<tanks<<" goliaths="<<goliaths<<" marines="<<marines<<" firebats="<<firebats<<" minerals="<<g_ui->st.total_minerals_gathered[1]<<" gas="<<g_ui->st.total_gas_gathered[1]<<'\n';
 observation140(barracks>=2&&factories>=2&&tanks>=2&&goliaths>=2&&marines>=8&&firebats>=2,"Normal Terran grows a second production line and mixed army");need89(g_campaign->ai_error.empty(),"Normal Terran script errored");
 auto saved=save_game();std::vector<uint64_t> hashes;for(int i=0;i<120;i++){native_step();hashes.push_back(sync89());}restore_game(saved);for(int i=0;i<120;i++){native_step();need89(sync89()==hashes[i],"Normal AI save continuation differs");}
}
static void profiles140(){
 for(bool expansion:{false,true})for(int race=0;race<3;race++)for(int level=0;level<4;level++){
  close_game();open_archive(3,"app/src/main/assets/native/weave.scx");int races[8]={1,race},slots[8]={1,2};configured_init(640,480,0,races,slots,level,expansion,false,false);for(int f=0;f<240;f++)native_step();need89(g_campaign->ai_error.empty()&&g_campaign->towns[1].active,"Race/difficulty startup failed");need89(g_campaign->original_ai112()==(level==3),"Authored AI policy changed");auto bytes=save_game();for(int i=0;i<24;i++)native_step();auto h=sync89();restore_game(bytes);for(int i=0;i<24;i++)native_step();need89(sync89()==h,"CPU policy continuation changed");if(level==3)std::cout<<"PRESERVED original "<<expansion<<" "<<race<<" "<<h<<"\n";
 }
}
static void authored140(){
 close_game();open_archive(3,data140+"/StarCraft.mpq");openbw_init_campaign(640,480,104);
 for(int f=0;f<600;f++)native_step();need89(!g_campaign->custom_melee_ai112(),"Campaign picked custom skirmish policy");
 need89(g_campaign->ai_error.empty(),"Authored campaign AI errored");std::cout<<"PRESERVED campaign104 "<<sync89()<<"\n";
}
int main(int argc,char**argv){try{std::cout.setf(std::ios::unitbuf);need89(argc>=4,"CORE_DATA FLAT_MAP candidate|baseline [growth|assault]");data140=argv[1];flat140=argv[2];baseline140=std::string(argv[3])=="baseline";core89(data140);if(argc==5){if(std::string(argv[4])=="growth")growth140();else assault140();}else{transport_requests140();ghost140();construction140();assault140();growth140();profiles140();authored140();}close_game();std::cout<<"RESULT {\"passed\":true,\"checks\":"<<checks89<<",\"repairedScenarios\":"<<repaired140<<",\"baseline\":"<<(baseline140?"true":"false")<<"}\n";return 0;}catch(const std::exception&e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
