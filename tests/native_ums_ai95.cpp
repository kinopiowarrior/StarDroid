// Real engine regression for original transports_off/check_transports bytecode.
#define main integration89_main
#include "native_ums_integration89.cpp"
#undef main
static void init_ai95(const char* map,int race=2){
 close_game();open_archive(3,map);int races[8]={1,race},slots[8]={1,2};configured_init(640,480,0,races,slots,1,true,true,false);
 g_ui->competitive=false;g_ui->rep_on=false;g_campaign->melee_ai=false;g_campaign->threads.clear();g_campaign->spawned.clear();
 g_campaign->towns={};g_campaign->extra_towns={};g_campaign->transports_off95={};
 auto& a=g_campaign->towns[1];a.active=true;a.center=g_campaign->ai_depots(1).front()->position;
 g_ui->st.current_minerals[1]=g_ui->st.current_gas[1]=5000;
}
static void opcode_ai95(uint8_t opcode,int owner=1){
 auto original=g_campaign->scripts[0];g_campaign->scripts[0]={6,0,0,0,opcode,36};
 campaign_ai::thread t;t.owner=owner;t.pc=4;t.id=0x35394941;t.pos=g_campaign->towns[owner].center;g_campaign->ai_run(t);
 g_campaign->scripts[0]=original;need89(t.done&&g_campaign->ai_error.empty(),"Transport opcode did not execute through stop");
}
static unit_t* unit_ai95(UnitTypes type,xy p,int owner=1){
 auto* ut=g_ui->get_unit_type(type);
 for(int radius=0;radius<=12;++radius)for(int dy=-radius;dy<=radius;++dy)for(int dx=-radius;dx<=radius;++dx){
  if(std::max(std::abs(dx),std::abs(dy))!=radius)continue;xy at=p+xy(dx*32,dy*32);
  if(!g_ui->unit_type_can_fit_at(ut,at))continue;
  bool free=true;for(auto* other:g_ui->find_units(g_ui->square_at(at,64)))if(!g_ui->unit_dying(other))free=false;
  if(free)if(auto* u=g_ui->create_initial_unit(ut,at,owner))return u;
 }
 throw std::runtime_error("Cannot place transport fixture unit type="+std::to_string(int(type)));
}
static void controls_ai95(const char* map){
 init_ai95(map);auto home=g_campaign->towns[1].center;home.x+=home.x>1024?-512:256;home.y+=home.y>1024?-384:256;
 auto* ship=unit_ai95(UnitTypes::Protoss_Shuttle,home+xy(256,0));
 auto* cargo=unit_ai95(UnitTypes::Protoss_Zealot,home+xy(256,96));
 g_ui->issue_order(ship,false,g_ui->get_order_type(Orders::Stop),{});
 need89(g_campaign->ai_available_transport(1,home)==ship,"Enabled manager cannot recruit eligible transport");
 a_vector<campaign_ai::request> requests;g_campaign->ai_transport_requests(1,8,requests);
 need89(std::any_of(requests.begin(),requests.end(),[](const campaign_ai::request& r){return r.type==69;}),"Enabled manager does not request Shuttle production");
 campaign_ai::airlift lift;lift.transport=g_ui->get_unit_id(ship);lift.passengers.push_back(g_ui->get_unit_id(cargo));lift.target=home;lift.landing=home;
 g_campaign->towns[1].lifts.push_back(lift);g_campaign->extra_towns[1].push_back({});g_campaign->extra_towns[1][0].lifts.push_back(lift);
 auto shipTarget=home+xy(384,128),cargoTarget=home+xy(352,192);
 action_functions af(g_ui->st,g_campaign->ai_actions);af.action_select(1,ship);need89(af.action_order(1,g_ui->get_order_type(Orders::Move),shipTarget,nullptr,nullptr,false),"Fixture player transport Move rejected");
 af.action_select(1,cargo);need89(af.action_order(1,g_ui->get_order_type(Orders::Move),cargoTarget,nullptr,nullptr,false),"Fixture player cargo Move rejected");
 opcode_ai95(43);need89(g_campaign->transports_off95[1]&&!g_campaign->transports_off95[0],"Off is not isolated to script owner");
 need89(g_campaign->towns[1].lifts.empty()&&g_campaign->extra_towns[1][0].lifts.empty(),"Off left stale town lift reservations");
 need89(!g_campaign->ai_available_transport(1,home),"Off recruited an existing transport");requests.clear();g_campaign->ai_transport_requests(1,8,requests);need89(requests.empty(),"Off requested new transport production");
 // Even stale/imported plans cannot issue orders while the controller is off.
 g_campaign->towns[1].lifts.push_back(lift);g_campaign->ai_airlifts(1,requests);
 need89(ship->order_type->id==Orders::Move&&ship->order_target.pos==shipTarget&&cargo->order_type->id==Orders::Move&&cargo->order_target.pos==cargoTarget,"Off overrode explicit player movement");
 opcode_ai95(43);opcode_ai95(44);need89(!g_campaign->transports_off95[1],"Check transports failed to reenable controller");
 need89(!g_campaign->ai_available_transport(1,home),"Reenable recruited a transport still following a player Move");
 g_ui->issue_order(ship,false,g_ui->get_order_type(Orders::Stop),{});need89(g_campaign->ai_available_transport(1,home)==ship,"Reenable did not restore idle transport recruitment");
 requests.clear();g_campaign->ai_transport_requests(1,8,requests);need89(!requests.empty(),"Reenable did not restore transport demand");
 std::cout<<"PASS real bytecode43/44: per-owner flag, multi-town reservation release, production demand, idle recruitment, and player Move preservation\n";
}
static void production_ai95(const char* map){
 init_ai95(map);auto home=g_campaign->towns[1].center;home.x+=home.x>1024?-512:256;home.y+=home.y>1024?-384:256;
 auto* pylon=unit_ai95(UnitTypes::Protoss_Pylon,home+xy(256,0));
 auto* robotics=unit_ai95(UnitTypes::Protoss_Robotics_Facility,pylon->position+xy(0,96));
 unit_ai95(UnitTypes::Protoss_Observatory,pylon->position+xy(96,0));
 for(int i=0;i<48;++i)g_ui->state_functions::next_frame();
 auto* shuttle=g_ui->get_unit_type(UnitTypes::Protoss_Shuttle);auto* observer=g_ui->get_unit_type(UnitTypes::Protoss_Observer);
 need89(g_ui->unit_can_build(robotics,shuttle)&&g_ui->unit_can_build(robotics,observer),"Paid-production fixture lacks powered producer/prerequisites");
 opcode_ai95(43);int minerals=g_ui->st.current_minerals[1],gas=g_ui->st.current_gas[1];
 need89(!g_campaign->ai_produce(1,69)&&!g_campaign->ai_produce(1,84),"Off allowed AI Shuttle or Observer production");
 need89(robotics->build_queue.empty()&&g_ui->st.current_minerals[1]==minerals&&g_ui->st.current_gas[1]==gas,"Off spent resources or queued production");
 // A direct player production command is deliberately outside the AI flag.
 action_functions af(g_ui->st,g_campaign->ai_actions);af.action_select(1,robotics);need89(af.action_train(1,observer),"Off blocked an explicit player Observer train order");
 opcode_ai95(44);need89(!robotics->build_queue.empty(),"Reenable canceled existing player production");
 g_ui->cancel_build_queue(robotics);for(int i=0;i<4;++i)g_ui->state_functions::next_frame();
 minerals=g_ui->st.current_minerals[1];gas=g_ui->st.current_gas[1];need89(g_campaign->ai_produce(1,69),"Reenable did not restore paid Shuttle production");
 need89(g_ui->st.current_minerals[1]==minerals-shuttle->mineral_cost&&g_ui->st.current_gas[1]==gas-shuttle->gas_cost,"Reenabled Shuttle did not use normal resource accounting");
 opcode_ai95(43);need89(!robotics->build_queue.empty(),"Off canceled previously queued production");
 std::cout<<"PASS actual powered Robotics: off suppresses AI Shuttle/Observer, preserves player train and queued production, and on restores paid construction\n";
}
static void scenario_transports_ai95(const char* map){
 init_ai95(map);auto home=g_campaign->towns[1].center;home.x+=home.x>1024?-512:256;home.y+=home.y>1024?-384:256;
 auto* cargo=unit_ai95(UnitTypes::Protoss_Probe,home+xy(256,0));
 auto* ship=unit_ai95(UnitTypes::Protoss_Shuttle,cargo->position+xy(0,-192));
 auto* foreign=unit_ai95(UnitTypes::Protoss_Shuttle,cargo->position+xy(0,96),0);
 auto cargoId=g_ui->get_unit_id(cargo),shipId=g_ui->get_unit_id(ship),foreignId=g_ui->get_unit_id(foreign);
 g_ui->st.locations.resize(1);auto& loc=g_ui->st.locations[0];loc.area={xy(32,cargo->position.y-24),xy(2016,cargo->position.y+24)};loc.elevation_flags=0;
 need89(g_ui->xy_length(cargo->position-(loc.area.from+loc.area.to)/2)>320,"Authored location fixture must exceed old town-radius scope");
 opcode_ai95(43);g_campaign->ai_start(1,0x72546e45u,1);
 need89(g_campaign->ai_error.empty()&&cargo->order_type->id==Orders::EnterTransport&&cargo->order_target.unit==ship,"EnTr did not select own nearest ship outside the authored cargo rectangle");
 int orders=g_campaign->towns[1].orders;g_campaign->ai_start(1,0x72546e45u,1);need89(g_campaign->towns[1].orders==orders,"Repeated EnTr restarted an already reserved passenger");
 need89(foreign->order_type->id!=Orders::PickupTransport,"EnTr commandeered another owner's transport");
 for(int f=0;f<720&&!g_ui->u_loaded(cargo);++f)g_ui->state_functions::next_frame();
 need89(g_ui->u_loaded(cargo)&&cargo->connected_unit==ship,"EnTr accepted an order without actually loading cargo");
 auto snapshot=save_game();auto unload=[&]{
  auto* activeShip=g_ui->get_unit(shipId);auto* activeCargo=g_ui->get_unit(cargoId);
  auto& area=g_ui->st.locations[0];area.area=g_ui->square_at(activeShip->position,64);
  g_campaign->ai_start(1,0x72547845u,1);need89(activeShip->order_type->id==Orders::Unload,"ExTr did not issue normal Unload order");
  for(int f=0;f<120;++f)g_ui->state_functions::next_frame();
  need89(!g_ui->u_loaded(activeCargo)&&!activeCargo->connected_unit,"ExTr did not actually unload its passenger");
 };
 unload();auto expected=world_bytes89();restore_game(snapshot);unload();compare_world89(expected,"Explicit transport load/unload continuation diverged after save restore");
 need89(g_ui->get_unit(foreignId)->owner==0,"Explicit transports altered other-owner state");
 std::cout<<"PASS original EnTr/ExTr: full authored rectangle, outside-region nearest own ship, worker cargo, actual load/unload with transports_off, repeated-order stability and exact save continuation\n";
 // Exercise the numeric interpreter instructions independently of built-in ID dispatch.
 init_ai95(map);home=g_campaign->towns[1].center;home.x+=home.x>1024?-512:256;home.y+=home.y>1024?-384:256;
 cargo=unit_ai95(UnitTypes::Protoss_Probe,home+xy(256,0));ship=unit_ai95(UnitTypes::Protoss_Shuttle,cargo->position+xy(0,-192));g_campaign->towns[1].center=cargo->position;
 opcode_ai95(85);need89(cargo->order_type->id==Orders::EnterTransport&&cargo->order_target.unit==ship,"Numeric opcode85 did not load a unit");
 for(int f=0;f<720&&!g_ui->u_loaded(cargo);++f)g_ui->state_functions::next_frame();need89(g_ui->u_loaded(cargo),"Numeric opcode85 loading did not complete");
 // Reuse the proved clear-ground load/drop geometry above, changing only
 // dispatch to numeric bytecode rather than the StarEdit built-in IDs.
 g_campaign->towns[1].center=ship->position;opcode_ai95(86);need89(ship->order_type->id==Orders::Unload,"Numeric opcode86 did not unload a unit");
 for(int f=0;f<120;++f)g_ui->state_functions::next_frame();need89(!g_ui->u_loaded(cargo),"Numeric opcode86 unloading did not complete");
 std::cout<<"PASS numeric85/86 bytecode performs real load and unload through engine orders\n";
}
static void capacity_ai95(const char* map){
 init_ai95(map);auto home=g_campaign->towns[1].center;home.x+=home.x>1024?-512:256;home.y+=home.y>1024?-384:256;
 auto* ship=unit_ai95(UnitTypes::Protoss_Shuttle,home);unit_ai95(UnitTypes::Terran_Bunker,home+xy(0,128));
 for(int i=0;i<12;++i)unit_ai95(UnitTypes::Terran_Marine,home+xy((i%4)*96,(i/4)*96+224));
 g_ui->st.locations.resize(1);auto& loc=g_ui->st.locations[0];loc.area=g_ui->map_bounds();loc.elevation_flags=0;
 g_campaign->ai_start(1,0x72546e45u,1);int seats=0,assigned=0;
 for(auto* u:ptr(g_ui->st.player_units[1]))if(u->order_type->id==Orders::EnterTransport){need89(u->order_target.unit==ship,"EnTr selected a Bunker instead of a transport");seats+=u->unit_type->space_required;++assigned;}
 need89(seats==8&&assigned==8,"EnTr overbooked or failed to fill available transport seats");
 int orders=g_campaign->towns[1].orders;g_campaign->ai_start(1,0x72546e45u,1);need89(g_campaign->towns[1].orders==orders,"Repeated EnTr overbooked existing reservations");
 std::cout<<"PASS EnTr reserves exactly eight seats, excludes Bunkers and stays stable on preserved trigger repetition\n";
}
static void original_ai95(const char* map){
 init_ai95(map);g_campaign->ai_start(1,0x50555350u,0);need89(!g_campaign->threads.empty(),"Original PSUP script missing");
 if(const char* dir=std::getenv("AI95_DUMP_SCRIPTS"))for(int file=0;file<2;++file){std::ofstream out(std::string(dir)+(file?"/bwscript.bin":"/aiscript.bin"),std::ios::binary);auto& bytes=g_campaign->scripts[file];out.write(reinterpret_cast<const char*>(bytes.data()),bytes.size());need89(out.good(),"Cannot dump caller AI script for static audit");}
 auto& t=g_campaign->threads.back();
 // PSUP deliberately yields twice before reaching its transport instruction.
 for(int step=0;step<4&&!t.done&&!g_campaign->transports_off95[1];++step){g_campaign->ai_clock=std::max(g_campaign->ai_clock,t.wake);g_campaign->ai_run(t);}
 need89(g_campaign->ai_error.empty()&&g_campaign->transports_off95[1],"Original PSUP fails at transports_off");
 need89(t.pc>31096,"Original PSUP did not continue beyond prior failing instruction");
 std::cout<<"PASS unmodified caller-archive PSUP executes transports_off and continues; pc="<<t.pc<<"\n";
}
int main(int argc,char** argv){try{std::cout.setf(std::ios::unitbuf);need89(argc==3,"CORE_DATA WEAVE_MAP");core89(argv[1]);controls_ai95(argv[2]);production_ai95(argv[2]);scenario_transports_ai95(argv[2]);capacity_ai95(argv[2]);original_ai95(argv[2]);close_game();std::cout<<"PASS "<<checks89<<" AI95 checks\n";return 0;}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<"\n";return 1;}}
