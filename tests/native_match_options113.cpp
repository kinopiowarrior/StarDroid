// Actual ordered commands, resources, save/replay/seek, and two-peer determinism.
#define main match113_integration_main
#include "native_ums_integration89.cpp"
#undef main
static std::string fixture113;
static void setup113(unsigned options,bool ums=true,int race=1,bool network=false,int viewer=0){
 close_game();open_archive(3,fixture113);
 int races[]={race,race,1,1,1,1,1,1},controllers[]={1,network?1:0,0,0,0,0,0,0};
 configured_init(640,480,viewer,races,controllers,2,true,false,network,nullptr,false,false,ums,nullptr,nullptr,0,0,24,0,options);
 need89(g_ui->game_st.match_options113==options,"Configured setup lost options");
 need89(g_ui->original_larvae_selection==!(options&1)&&g_ui->single_larva_morph==bool(options&2),"Larva behavior differs from match rules");
}
static std::vector<unit_t*> units113(UnitTypes type,int owner=0){std::vector<unit_t*> out;for(auto* u:ptr(g_ui->st.player_units[owner]))if(g_ui->unit_is(u,type)&&!g_ui->unit_dying(u))out.push_back(u);std::sort(out.begin(),out.end(),[](auto* a,auto* b){return a->index<b->index;});return out;}
static void select113(const std::vector<unit_t*>& list){std::vector<uint32_t> ids;for(auto* u:list)ids.push_back(g_ui->get_unit_id(u).raw_value);g_ui->cmds.select(ids.data(),ids.size());}
static void apply113(){auto input=std::move(g_ui->outgoing);g_ui->outgoing.clear();g_ui->apply_commands(g_ui->my_player,input.data(),input.size());}
static unsigned casting113(const std::vector<unit_t*>& casters,Orders spell){unsigned n=0;for(auto* u:casters)if(u->order_type->id==spell)++n;return n;}
static unsigned pending113(const std::vector<unit_t*>& casters,Orders spell){unsigned n=casting113(casters,spell);for(auto* u:casters)for(auto& order:u->order_queue)if(order.order_type->id==spell)++n;return n;}
static void cast113(Orders order,xy position,uint32_t target=0,bool queue=false){g_ui->cmds.order(order,position,target,queue);apply113();}
static void smart113(){
 setup113(8);auto templars=units113(UnitTypes::Protoss_High_Templar);auto selected=templars;auto* marine=find89(UnitTypes::Terran_Marine,0);selected.push_back(marine);select113(selected);apply113();
 const xy point{928,576};cast113(Orders::CastPsionicStorm,point);need89(casting113(templars,Orders::CastPsionicStorm)==1,"One cast ordered multiple templars");
 auto* first=*std::find_if(templars.begin(),templars.end(),[](auto* u){return u->order_type->id==Orders::CastPsionicStorm;});need89(first->order_target.pos==point,"Spell point received army formation offset");
 cast113(Orders::CastPsionicStorm,point+xy(0,64));need89(casting113(templars,Orders::CastPsionicStorm)==2,"Second press restarted first caster");
 cast113(Orders::CastPsionicStorm,point+xy(0,128));need89(casting113(templars,Orders::CastPsionicStorm)==3,"Third press did not choose remaining caster");
 auto world=world_bytes89();cast113(Orders::CastPsionicStorm,point+xy(64,0));need89(world_bytes89()==world,"Spam replaced active casts");
 need89(marine->order_type->id!=Orders::CastPsionicStorm,"Mixed army unit received spell");
 auto saved=save_game();auto h=sync89();for(int i=0;i<160;++i)native_step();auto continued=sync89();restore_game(saved);need89(sync89()==h,"Smart-cast save changed pending orders");for(int i=0;i<160;++i)native_step();need89(sync89()==continued,"Smart-cast saved continuation differs");
 setup113(0);templars=units113(UnitTypes::Protoss_High_Templar);select113(templars);cast113(Orders::CastPsionicStorm,point);need89(casting113(templars,Orders::CastPsionicStorm)==3,"Classic disabled mode changed group casting");
 setup113(8);templars=units113(UnitTypes::Protoss_High_Templar);for(auto* u:templars)u->energy=fp8::integer(74);templars.back()->energy=fp8::integer(150);select113(templars);cast113(Orders::CastPsionicStorm,point);need89(casting113(templars,Orders::CastPsionicStorm)==1&&templars.back()->order_type->id==Orders::CastPsionicStorm,"Caster energy eligibility ignored");
 auto& queueRules=const_cast<game_state&>(g_ui->game_st);need89(!queueRules.order_can_be_queued101.at(size_t(Orders::CastPsionicStorm)),"Unexpected stock Storm queue policy");world=world_bytes89();cast113(Orders::CastPsionicStorm,point+xy(32,0),0,true);need89(world_bytes89()==world,"Shift ignored stock queue prohibition or restarted current caster");
 // Maps can explicitly mark a spell queueable. Preserve that authored flag
 // and account for the full energy already committed in its order queue.
 queueRules.order_can_be_queued101.at(size_t(Orders::CastPsionicStorm))=1;
 cast113(Orders::CastPsionicStorm,point+xy(32,0),0,true);need89(pending113(templars,Orders::CastPsionicStorm)==2,"Map-enabled queued cast did not reserve second spell");world=world_bytes89();cast113(Orders::CastPsionicStorm,point+xy(64,0),0,true);need89(world_bytes89()==world,"Shift casts overspent reserved energy");
 setup113(8);templars=units113(UnitTypes::Protoss_High_Templar);g_ui->st.tech_researched[0][TechTypes::Psionic_Storm]=false;select113(templars);cast113(Orders::CastPsionicStorm,point);need89(casting113(templars,Orders::CastPsionicStorm)==0,"Smart cast bypassed research");
 setup113(8,true,1,true);auto archons=units113(UnitTypes::Protoss_Dark_Archon);auto* own=find89(UnitTypes::Terran_Marine,0);auto* enemy=find89(UnitTypes::Terran_Ghost,1);need89(archons.size()==2&&enemy,"Missing targeted-spell units");select113(archons);cast113(Orders::CastMindControl,own->position,g_ui->get_unit_id(own).raw_value);need89(pending113(archons,Orders::CastMindControl)==0,"Mind control accepted own target");cast113(Orders::CastMindControl,enemy->position,g_ui->get_unit_id(enemy).raw_value);if(pending113(archons,Orders::CastMindControl)!=1){action_functions action(g_ui->st,g_ui->current_action_state);for(auto* u:archons)std::cerr<<"MIND DIAG energy="<<u->energy.integer_part()<<" order="<<int(u->order_type->id)<<" tech="<<g_ui->unit_can_use_tech(u,g_ui->get_tech_type(TechTypes::Mind_Control),0)<<" default="<<g_ui->default_action(u)<<" target="<<action.smart_cast_target113(u,g_ui->get_order_type(Orders::CastMindControl),enemy)<<" selected="<<g_ui->current_action_state.selection[0].size()<<"\n";}
 need89(pending113(archons,Orders::CastMindControl)==1,"Target spell selected multiple or no casters");
 for(int f=0;f<300;++f)g_ui->state_functions::next_frame();need89(enemy->owner==0,"Single mind-control cast did not execute");unsigned spent=0;for(auto* u:archons)spent+=u->energy<fp8::integer(100);need89(spent==1,"Targeted cast spent more than one caster's energy");
 setup113(8);templars=units113(UnitTypes::Protoss_High_Templar);own=find89(UnitTypes::Terran_Marine,0);g_ui->u_set_status_flag(own,unit_t::status_flag_invincible);own->stasis_timer=20;select113(templars);cast113(Orders::CastPsionicStorm,own->position,g_ui->get_unit_id(own).raw_value);need89(casting113(templars,Orders::CastPsionicStorm)==1,"Area cast incorrectly rejected clicked invincible/stasis unit");
 for(unsigned mask:{0u,8u}){
  setup113(mask);auto* cc=find89(UnitTypes::Terran_Command_Center,0);auto* type=g_ui->get_unit_type(UnitTypes::Terran_Comsat_Station);
  auto* scan=g_ui->create_initial_unit(type,cc->position-cc->unit_type->placement_size/2+type->addon_position+type->placement_size/2,0);need89(scan,"Missing scan fixture");g_ui->connect_addon(cc,scan);scan->energy=fp8::integer(150);
  need89(g_ui->addon_is_attached(scan),"Scan fixture is not attached");g_ui->current_selection_clear();g_ui->current_selection_add(scan);g_ui->refresh_card();char key=0;for(auto& c:g_ui->card)if(c.act==g_ui->C_SPELL&&c.tech==TechTypes::Scanner_Sweep)key=c.key;need89(key&&g_ui->run_command(key),"Scanner command card missing");g_ui->issue_target(point);apply113();need89(scan->order_type->id==Orders::CastScannerSweep,"Stationary Comsat failed standard command path");
  for(int f=0;f<12;++f)native_step();need89(scan->energy<fp8::integer(110)&&count89(UnitTypes::Spell_Scanner_Sweep,0)==1,"Scanner failed actual paid cast");
 }
 std::cout<<"PASS smart casting: mixed army, exact point, spam, energy/research/target rules, queued reservations, classic opt-out and save continuation\n";
}
static void startup113(){
 for(int race=0;race<3;++race)for(unsigned mask=0;mask<16;++mask){setup113(mask,false,race);for(auto* u:ptr(g_ui->st.player_units[0]))if(g_ui->ut_worker(u)){
  if((u->order_type->id==Orders::MoveToMinerals)!=bool(mask&4)){
   auto* depot=g_ui->find_nearest_active_resource_depot(u);std::cerr<<"START DIAG race="<<race<<" mask="<<mask<<" worker="<<u->index<<" pos="<<u->position.x<<","<<u->position.y<<" order="<<int(u->order_type->id)<<" idle="<<int(u->unit_type->human_ai_idle->id)<<" target="<<bool(u->order_target.unit)<<" queue="<<u->order_queue_count<<" hidden="<<g_ui->us_hidden(u)<<" disabled="<<g_ui->unit_is_disabled(u)<<" completed="<<g_ui->u_completed(u)<<" carried="<<u->worker.resources_carried<<" depot="<<bool(depot)<<" path="<<unsigned(u->pathing_flags)<<"\n";
   for(auto* mineral:ptr(g_ui->st.player_units[11]))if(g_ui->unit_is_mineral_field(mineral))std::cerr<<"MINERAL pos="<<mineral->position.x<<","<<mineral->position.y<<" count="<<mineral->building.resource.resource_count<<" reach="<<g_ui->is_reachable(u,mineral)<<" distance="<<(depot?g_ui->xy_length(depot->position-mineral->position):-1)<<"\n";
  }
  need89((u->order_type->id==Orders::MoveToMinerals)==bool(mask&4),"Starting harvest differs from option");
 }}
 setup113(4);auto workers=units113(UnitTypes::Terran_SCV);need89(workers.size()==4,"UMS startup injected/lost workers");for(auto* u:workers)need89(u->order_type->id==Orders::MoveToMinerals,"UMS idle worker did not harvest");auto initial=g_ui->st.current_minerals[0];for(int f=0;f<400;++f)native_step();need89(g_ui->st.current_minerals[0]>initial,"Starting workers never delivered minerals");
 setup113(0);workers=units113(UnitTypes::Terran_SCV);auto* ordered=workers[0];g_ui->set_unit_order(ordered,g_ui->get_order_type(Orders::Move),xy(700,1400));configure_match_options113(4);start_worker_harvesting113();need89(ordered->order_type->id==Orders::Move,"Autoharvest replaced authored active order");for(size_t i=1;i<workers.size();++i)need89(workers[i]->order_type->id==Orders::MoveToMinerals,"Idle workers were not assigned");native_step();g_ui->set_unit_order(workers[1],g_ui->get_order_type(Orders::Stop));need89(g_ui->st.current_frame>0,"Late-harvest test did not leave frame zero");auto afterStop=world_bytes89();start_worker_harvesting113();need89(world_bytes89()==afterStop,"Autoharvest ran after match start");
 setup113(3);command(27,1,0,0,0);command(28,0,0,0,0);need89(!g_ui->original_larvae_selection&&g_ui->single_larva_morph,"Global commands changed immutable match larvae rules");
 close_game();open_archive(3,fixture113);g_campaign_prefix="";mp_slot campaignSlot{0,race_t::protoss};init_game(640,480,0,&campaignSlot,1,true);need89(g_campaign&&!g_ui->game_st.match_options113&&g_ui->original_larvae_selection&&!g_ui->single_larva_morph,"Classic init inherited custom options");
 std::cout<<"PASS all16 option combinations x3races, actual mineral delivery, idle-only UMS start, global-control/campaign isolation\n";
}
static void larvae113(){
 for(unsigned mask:{0u,1u,2u,3u}){
  setup113(mask);g_ui->rep_on=false;g_ui->st.current_minerals[0]=5000;g_ui->st.current_gas[0]=5000;g_ui->st.supply_available[0][0]=fp1::integer(100);
  auto* first=g_ui->create_initial_unit(g_ui->get_unit_type(UnitTypes::Zerg_Hatchery),xy(1024,1200),0);
  auto* second=g_ui->create_initial_unit(g_ui->get_unit_type(UnitTypes::Zerg_Hatchery),xy(1408,1200),0);need89(first&&second,"Larva parents not created");
  std::vector<unit_id> ids;for(int k=0;k<6;++k){auto* parent=k<3?first:second;auto* larva=g_ui->create_initial_unit(g_ui->get_unit_type(UnitTypes::Zerg_Larva),parent->position+xy((k%3)*24,100),0);need89(larva,"Larva not created");larva->connected_unit=parent;ids.push_back(g_ui->get_unit_id(larva));}
  g_ui->current_selection_clear();g_ui->current_selection_add(first);g_ui->select_units_of_type(UnitTypes::Zerg_Larva);need89(g_ui->current_selection.size()==((mask&1)?6u:3u),"Match larva selection ignored parent/all-base option");
  g_ui->current_selection_clear();for(auto id:ids)g_ui->current_selection_add(g_ui->get_unit(id));g_ui->refresh_card();char key=0;for(auto& c:g_ui->card)if(c.act==g_ui->C_MORPH&&c.ut==UnitTypes::Zerg_Drone)key=c.key;need89(key&&g_ui->run_command(key),"Drone morph button unavailable");
  if(mask&2){need89(g_ui->run_command(key),"Second rapid morph not accepted");need89(g_ui->pending_larva_morphs.size()==2,"Rapid morphs reserved same larva");auto saved=save_game();restore_game(saved);need89(g_ui->pending_larva_morphs.size()==2,"Save lost pending single-larva inputs");}
  native_step();unsigned eggs=0;for(auto id:ids){auto* u=g_ui->get_unit(id);if(u&&(g_ui->unit_is(u,UnitTypes::Zerg_Egg)||!u->build_queue.empty()))++eggs;}
  need89(eggs==((mask&2)?2u:6u),"Match morph count differs from option");need89(g_ui->current_selection.size()==6&&g_ui->pending_larva_morphs.empty(),"Morph changed selection or leaked reservation");
 }
 std::cout<<"PASS both larvae options: parent/all-base selection, one/group morph, rapid presses and saved pending input\n";
}
static void replay113(){
 for(bool ums:{false,true}){
  setup113(15,ums);std::vector<uint64_t> hashes{sync89()};
  for(int f=0;f<240;++f){if(ums&&f==4){auto list=units113(UnitTypes::Protoss_High_Templar);select113(list);g_ui->cmds.order(Orders::CastPsionicStorm,xy(928,576),0,false);g_ui->cmds.order(Orders::CastPsionicStorm,xy(928,640),0,false);}native_step();hashes.push_back(sync89());}
  auto saved=save_game(),replay=native_replay::save();auto parsed=native_replay::parse(replay.data(),replay.size());need89(parsed.rules.match_options113==15,"Replay lost options");
  auto& rules=const_cast<game_state&>(g_ui->game_st);rules.match_options113=7;bool rejected=false;try{restore_game(saved);}catch(const std::exception&){rejected=true;}need89(rejected,"Save accepted wrong options");rules.match_options113=15;restore_game(saved);
  auto bad=saved;size_t optionOffset=g_campaign?80:64; // header has CPU fields since21 regardless campaign.
  optionOffset=80;bad[optionOffset]=16;auto sum=native_save::hash_bytes(bad.data(),bad.size()-8);for(int i=0;i<8;++i)bad[bad.size()-8+i]=uint8_t(sum>>(8*i));rejected=false;try{restore_game(bad);}catch(const std::exception&){rejected=true;}need89(rejected,"Save accepted unknown options");
  native_replay::open(replay.data(),replay.size());need89(g_ui->game_st.match_options113==15&&sync89()==hashes[0],"Replay startup options/harvest differ");for(int f=1;f<=240;++f){native_step();need89(sync89()==hashes[f],"Match-options replay diverged");}
  native_replay::seek(100);while(native_replay::seeking)native_replay::pump_seek();need89(sync89()==hashes[100],"Match-options replay seek diverged");
 }
 std::cout<<"PASS custom/UMS save option identity, exact replay/seek with smart spell commands and automatic harvest\n";
}
static void peers113(){
 std::vector<uint64_t> expected;std::vector<uint8_t> commands;
 for(int viewer=0;viewer<2;++viewer){setup113(15,true,1,true,viewer);if(viewer==0){auto list=units113(UnitTypes::Protoss_High_Templar);select113(list);g_ui->cmds.order(Orders::CastPsionicStorm,xy(928,576),0,false);commands=std::move(g_ui->outgoing);g_ui->outgoing.clear();}
  g_ui->apply_commands(0,commands.data(),commands.size());for(int f=0;f<100;++f){if(viewer==0)expected.push_back(net_hash());else need89(net_hash()==expected[f],"Different viewer changed synchronized options/commands");g_ui->state_functions::next_frame();}
 }
 auto before=net_hash();auto& rules=const_cast<game_state&>(g_ui->game_st);rules.match_options113^=8;need89(net_hash()!=before,"Network hash ignored options mismatch");rules.match_options113^=8;
 std::cout<<"PASS two independent viewer setups: identical100-frame synchronized commands, options mismatch hash\n";
}
int main(int argc,char** argv){try{std::cout.setf(std::ios::unitbuf);need89(argc==3,"Usage: match-options113 CORE FIXTURE");core89(argv[1]);fixture113=argv[2];bool passed=true;for(auto test:{startup113,larvae113,smart113,replay113,peers113})try{test();}catch(const std::exception& e){passed=false;std::cerr<<"SUITE FAIL "<<e.what()<<"\n";}need89(passed,"One or more match-option suites failed");close_game();std::cout<<"PASS "<<checks89<<" native match-options113 checks\n";return 0;}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
