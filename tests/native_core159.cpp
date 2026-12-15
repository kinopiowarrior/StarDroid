// Three independently reproduced engine boundaries. Original game data stays external.
#define main core159_unused_main
#include "native_ums_triggers89.cpp"
#undef main
#include <functional>
#include <vector>

static int cases159=0,failures159=0;
static uint64_t hash159(){bool old=net_active;net_active=true;uint64_t h=net_hash();net_active=old;return h;}
static void fresh159(){
 setup();g_ui->st.current_minerals[0]=g_ui->st.current_gas[0]=10000;
 for(auto& tile:g_ui->st.tiles){tile.visible=tile.explored=0;}
}
static unit_t* spawn159(U type,xy pos){auto* u=g_ui->create_completed_unit(g_ui->get_unit_type(type),pos,0);check(u,"Cannot create core159 fixture unit");return u;}
static void select159(unit_t* u){uint32_t id=g_ui->get_unit_id(u).raw_value;g_ui->cmds.select(&id,1);}
static bool cancelButton159(unit_t* u){g_ui->current_selection_clear();g_ui->current_selection_add(u);g_ui->refresh_card();for(const auto& c:g_ui->card)if(c.act==play_ui::C_CANCEL)return true;return false;}
static void apply159(){auto bytes=std::move(g_ui->outgoing);g_ui->outgoing.clear();check(!bytes.empty(),"Missing fixture command");g_ui->apply_commands(0,bytes.data(),bytes.size());}
static std::vector<uint8_t> cancelTape159(unit_t* u){a_vector<uint8_t> out;bw_cmd c(out);uint32_t id=g_ui->get_unit_id(u).raw_value;c.select(&id,1);c.bare(24);return {out.begin(),out.end()};}
static void tapeContinuation159(const std::vector<uint8_t>& tape,int frames){
 auto saved=save_game();std::vector<uint64_t> hashes;
 g_ui->apply_commands(0,tape.data(),tape.size());for(int f=0;f<frames;f++){native_step();hashes.push_back(hash159());}
 restore_game(saved);g_ui->apply_commands(0,tape.data(),tape.size());for(int f=0;f<frames;f++){native_step();check(hash159()==hashes[f],"Checkpoint command replay changed deterministic state hash");}
}
static unit_t* nydus159(){
 fresh159();spawn159(U::Zerg_Hive,{1456,1456});auto* drone=spawn159(U::Zerg_Drone,{1792,1785});
 for(int y=51;y<61;y++)for(int x=51;x<61;x++)g_ui->st.tiles[y*g_ui->game_st.map_tile_width+x].flags|=tile_t::flag_has_creep;
 const auto* type=g_ui->get_unit_type(U::Zerg_Nydus_Canal);xy pos={1792,1792};
 check(g_ui->can_place_building(drone,0,type,pos,true,false),"Nydus fixture location rejected");
 select159(drone);g_ui->cmds.build(Orders::DroneStartBuild,type->id,(pos.x-type->placement_size.x/2)/32,(pos.y-type->placement_size.y/2)/32);apply159();
 auto id=g_ui->get_unit_id(drone);for(int f=0;f<1200;f++){auto* u=g_ui->get_unit(id);if(u&&g_ui->unit_is(u,U::Zerg_Nydus_Canal)&&!g_ui->u_completed(u))return u;native_step();}
 throw std::runtime_error("Real Drone never began Nydus construction");
}
static void nydusCancel159(){
 auto* canal=nydus159();auto id=g_ui->get_unit_id(canal);int minerals=g_ui->st.current_minerals[0],gas=g_ui->st.current_gas[0];const auto* type=canal->unit_type;
 check(cancelButton159(canal),"Unfinished Nydus entrance lacks its Cancel button");
 check(g_ui->run_command(27),"Escape did not dispatch Nydus Cancel");
 std::vector<uint8_t> tape(g_ui->outgoing.begin(),g_ui->outgoing.end());g_ui->outgoing.clear();check(!tape.empty(),"Nydus Cancel button emitted no command");
 g_ui->apply_commands(0,tape.data(),tape.size());auto* drone=g_ui->get_unit(id);
 check(drone&&g_ui->unit_is(drone,U::Zerg_Drone)&&g_ui->u_completed(drone),"Unfinished entrance Nydus cancellation did not restore its Drone");
 check(g_ui->st.current_minerals[0]==minerals+type->mineral_cost*3/4&&g_ui->st.current_gas[0]==gas+type->gas_cost*3/4,"Nydus cancellation refund is not 75 percent");
 minerals=g_ui->st.current_minerals[0];gas=g_ui->st.current_gas[0];g_ui->apply_commands(0,tape.data(),tape.size());
 check(g_ui->st.current_minerals[0]==minerals&&g_ui->st.current_gas[0]==gas,"Duplicate cancel issued a second refund");
 canal=nydus159();tapeContinuation159(cancelTape159(canal),96);
 // The free exit has a live connection and must never refund/create a Drone.
 fresh159();auto* entrance=spawn159(U::Zerg_Nydus_Canal,{1792,1792});
 for(int y=60;y<70;y++)for(int x=60;x<70;x++)g_ui->st.tiles[y*g_ui->game_st.map_tile_width+x].flags|=tile_t::flag_has_creep;
 select159(entrance);g_ui->cmds.build(Orders::BuildNydusExit,U::Zerg_Nydus_Canal,63,63);apply159();
 for(int i=0;i<32&&!entrance->building.nydus.exit;i++)native_step();auto* exit=entrance->building.nydus.exit;
 check(exit&&!g_ui->u_completed(exit)&&exit->building.nydus.exit==entrance,"Actual Nydus exit order did not create connected incomplete exit");
 auto exitId=g_ui->get_unit_id(exit);minerals=g_ui->st.current_minerals[0];gas=g_ui->st.current_gas[0];
 tape=cancelTape159(exit);g_ui->apply_commands(0,tape.data(),tape.size());
 check(g_ui->get_unit(exitId)==exit&&g_ui->unit_is(exit,U::Zerg_Nydus_Canal)&&exit->building.nydus.exit==entrance,"Free Nydus exit was cancellable");
 check(g_ui->st.current_minerals[0]==minerals&&g_ui->st.current_gas[0]==gas,"Rejected exit cancellation refunded resources");
 check(!cancelButton159(exit),"Free connected Nydus exit still displays an unusable Cancel button");
}
static void unload159(){
 fresh159();auto* carrier=spawn159(U::Terran_Dropship,{1872,4049});auto* tank=spawn159(U::Terran_Siege_Tank_Tank_Mode,{1872,3900});
 check(g_ui->game_st.map_height==4096,"Unload regression needs 128-tile fixture");
 g_ui->unit_load_target(carrier,tank);check(g_ui->u_loaded(tank),"Tank did not load");carrier->main_order_timer=0;
 a_vector<uint8_t> out;bw_cmd c(out);c.unload(g_ui->get_unit_id(tank).raw_value);std::vector<uint8_t> tape(out.begin(),out.end());
 auto saved=save_game();g_ui->apply_commands(0,tape.data(),tape.size());
 check(!g_ui->u_loaded(tank),"Bottom-edge Dropship unload refused a nearby legal tank position");
 check(g_ui->unit_type_can_fit_at(tank->unit_type,tank->position),"Unloaded tank does not fit terrain");
 auto bb=g_ui->unit_inner_bounding_box(tank,tank->position);check(bb.to.y<=int(g_ui->game_st.map_height)-33,"Unloaded unit overlaps reserved bottom row");
 restore_game(saved);tapeContinuation159(tape,96);
 // Keep legal interior placement fast path and blocking-unit handling.
 fresh159();carrier=spawn159(U::Terran_Dropship,{2048,2048});tank=spawn159(U::Terran_Siege_Tank_Tank_Mode,{2048,1952});g_ui->unit_load_target(carrier,tank);carrier->main_order_timer=0;
 check(g_ui->action_unload(0,tank)&&!g_ui->u_loaded(tank),"Interior transport unloading regressed");
 check(!g_ui->action_unload(1,tank),"Remote owner could unload another player's unit");
 // All transport races, small/large passengers, all four map boundaries.
 for(U transport:{U::Terran_Dropship,U::Protoss_Shuttle,U::Zerg_Overlord})for(U passenger:{U::Terran_Marine,U::Terran_Siege_Tank_Tank_Mode,U::Protoss_Reaver})for(int edge=0;edge<4;edge++){
  fresh159();const auto* type=g_ui->get_unit_type(passenger);xy pos={2048,2048};
  if(edge==0)pos.y=int(g_ui->game_st.map_height)-32-type->dimensions.to.y;
  if(edge==1)pos.x=int(g_ui->game_st.map_width)-type->dimensions.to.x;
  if(edge==2)pos.y=type->dimensions.from.y-1;
  if(edge==3)pos.x=type->dimensions.from.x-1;
  carrier=spawn159(transport,{2048,2048});pos=g_ui->restrict_move_target_to_valid_bounds(carrier,pos);g_ui->move_unit(carrier,pos);
  auto* cargo=spawn159(passenger,{2000,1900});g_ui->unit_load_target(carrier,cargo);carrier->main_order_timer=0;
  check(g_ui->action_unload(0,cargo)&&!g_ui->u_loaded(cargo),"A transport boundary could not find a legal nearby unload");
  auto bounds=g_ui->unit_inner_bounding_box(cargo,cargo->position);
  check(bounds.from.x>=0&&bounds.from.y>=0&&bounds.to.x<int(g_ui->game_st.map_width)&&bounds.to.y<int(g_ui->game_st.map_height)-32,"Boundary unload escaped legal map area");
  check(g_ui->unit_type_can_fit_at(cargo->unit_type,cargo->position),"Boundary unload ignored ground terrain");
 }
}
static void weld159(){
 // Feed the real construction order a short contour inside its first sampled
 // weld move. The retry must consume exactly two extra RNG draws.
 fresh159();auto* worker=spawn159(U::Terran_SCV,{2222,1139});
 auto* shell=g_ui->create_unit(U::Terran_Factory,{2112,1056},0);check(shell&&!g_ui->u_completed(shell),"Missing unfinished Factory for weld test");
 g_ui->set_unit_order(worker,g_ui->get_order_type(Orders::ConstructingBuilding),shell);worker->order_state=4;shell->connected_unit=worker;
 xy p=shell->sprite->position;rect sprite{p-xy(int(shell->sprite->width/2),int(shell->sprite->height/2)),{}};sprite.to=sprite.from+xy(int(shell->sprite->width)-1,int(shell->sprite->height)-1);
 rect inside{p-shell->unit_type->placement_size/2+worker->unit_type->dimensions.from+xy(1,1),p+shell->unit_type->placement_size/2-xy(1,1)-worker->unit_type->dimensions.to-xy(1,1)};
 inside.from.x=std::max(inside.from.x,sprite.from.x);inside.from.y=std::max(inside.from.y,sprite.from.y);inside.to.x=std::min(inside.to.x,sprite.to.x);inside.to.y=std::min(inside.to.y,sprite.to.y);
 uint32_t seed=0;xy first;for(uint32_t n=1;n<10000;n++){
  g_ui->st.lcg_rand_state=n;first={g_ui->lcg_rand(9,sprite.from.x,sprite.to.x),g_ui->lcg_rand(9,sprite.from.y,sprite.to.y)};first=g_ui->restrict_move_target_to_valid_bounds(worker,first);
  if(worker->position.x-first.x>100&&worker->position.y-first.y>70){seed=n;break;}
 }
 check(seed!=0,"Could not generate a long construction movement");
 auto& contours=const_cast<game_state&>(g_ui->game_st).regions.contours;auto prior=contours;for(auto& list:contours)list.clear();
 xy middle=(first+worker->position)/2;contours[0].push_back({{middle.y-worker->unit_type->dimensions.from.y,middle.x-8,middle.x+8},0,0x3d});
 g_ui->st.lcg_rand_state=seed;g_ui->lcg_rand(9,sprite.from.x,sprite.to.x);g_ui->lcg_rand(9,sprite.from.y,sprite.to.y);
 xy expected{g_ui->lcg_rand(9,inside.from.x,inside.to.x),g_ui->lcg_rand(9,inside.from.y,inside.to.y)};expected=g_ui->restrict_move_target_to_valid_bounds(worker,expected);uint32_t expectedRng=g_ui->st.lcg_rand_state;
 g_ui->st.lcg_rand_state=seed;auto draws=g_ui->st.random_counts[9];worker->terrain_no_collision_bounds={{0,0},{0,0}};
 g_ui->order_ConstructingBuilding(worker);
 check(g_ui->st.random_counts[9]==draws+4&&g_ui->st.lcg_rand_state==expectedRng,"SCV obstructed weld move omitted deterministic retry RNG");
 check(worker->order_target.pos==expected&&worker->order_state==5,"SCV did not use its unobstructed inner weld position");
 contours=prior;
}
static void contours159(){
 fresh159();auto* worker=spawn159(U::Terran_SCV,{2222,1139});auto& contours=const_cast<game_state&>(g_ui->game_st).regions.contours;
 auto original=contours;
 for(int dir=0;dir<4;dir++){
  for(auto& list:contours)list.clear();xy from,to;
  if(dir==0){from={2222,1139};to={2082,1047};contours[0].push_back({{1080,2140,2156},0,0x3d});}
  if(dir==1){from={2082,1139};to={2222,1047};contours[1].push_back({{2150,1080,1096},1,0x32});}
  if(dir==2){from={2082,1047};to={2222,1139};contours[2].push_back({{1090,2140,2156},2,0x3d});}
  if(dir==3){from={2222,1047};to={2082,1139};contours[3].push_back({{2150,1080,1096},3,0x32});}
  g_ui->move_unit(worker,from);worker->terrain_no_collision_bounds={{0,0},{0,0}};
  check(g_ui->check_unit_movement_terrain_collision(worker,to-from),"Long diagonal movement skipped a complete short blocking contour");
  // Moving away or stopping before the obstacle remains clear.
  worker->terrain_no_collision_bounds={{0,0},{0,0}};check(!g_ui->check_unit_movement_terrain_collision(worker,(from-to)/8),"Movement away from contour was rejected");
  worker->terrain_no_collision_bounds={{0,0},{0,0}};check(!g_ui->check_unit_movement_terrain_collision(worker,(to-from)/8),"Short movement before obstacle was rejected");
 }
 contours=original;
 weld159();
}
int main(int argc,char** argv){
 try{check(argc>=2,"Usage: native_core159 CORE_MPQS [case]");std::string d=argv[1];open_archive(0,d+"/StarDat.mpq");open_archive(1,d+"/BrooDat.mpq");open_archive(2,d+"/patch_rt.mpq");
 auto run=[&](const char* name,std::function<void()> f){if(argc>2&&std::string(argv[2])!=name)return;++cases159;try{f();std::cout<<"PASS "<<name<<"\n";}catch(const std::exception& e){++failures159;std::cout<<"FAIL "<<name<<": "<<e.what()<<"\n";}};
 run("nydus",nydusCancel159);run("unload",unload159);run("contours",contours159);close_game();
 std::cout<<"RESULT {\"checks\":"<<checks<<",\"cases\":"<<cases159<<",\"failures\":"<<failures159<<"}\n";return failures159?1:0;
 }catch(const std::exception& e){std::cerr<<"FATAL "<<e.what()<<"\n";return 2;}
}
