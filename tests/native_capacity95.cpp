// Capacity, stable pool indexing, legacy migration and wire/replay admission.
#define main trigger_tests_main
#include "native_ums_triggers89.cpp"
#undef main
#include <fstream>
static void persist(const std::string& name,const std::vector<uint8_t>& b){std::ofstream o(name,std::ios::binary);o.write((const char*)b.data(),b.size());check(bool(o),"Cannot write fixture");}
static std::vector<uint8_t> read93(const std::string& name){std::ifstream i(name,std::ios::binary);return std::vector<uint8_t>(std::istreambuf_iterator<char>(i),{});}
static unit_t* legacy_setup93(){setup();auto* u=make(U::Terran_Marine,0,home()+xy(180,180));u->unit_id_generation=67;auto id=g_ui->get_unit_id(u);g_ui->current_selection={id};g_ui->groups[2]={id};g_ui->current_action_state.selection[0].clear();g_ui->current_action_state.selection[0].push_back(u);g_ui->ack_unit=id;g_ui->last_life[id.raw_value]=321;g_ui->last_stim[id.raw_value]=7;g_ui->announced[id.raw_value]=9;g_campaign->towns[0].attackers={id};g_campaign->counted_deaths.insert(id.raw_value);auto* carrier=make(U::Zerg_Overlord,0,home()+xy(300,100));g_ui->unit_load_target(carrier,u);g_ui->current_action_state.selection[0].clear();g_ui->current_action_state.selection[0].push_back(u);return u;}
static void classic_record93(const std::string& file){
 close_game();open_archive(3,"app/src/main/assets/native/weave.scx");int races[8]={0},controllers[8]={1};configured_init(640,480,0,races,controllers,2,true,false,false);
 std::ofstream hashes(file+".hashes");hashes<<sim_checksum(g_ui->st)<<"\n";
 auto* worker=find_unit_of_type(g_ui->st,0,U::Zerg_Drone);check(worker,"Missing classic replay worker");auto raw=g_ui->get_unit_id(worker).raw_value;g_ui->cmds.select(&raw,1);g_ui->cmds.order(Orders::Move,worker->position+xy(64,0),0,false);
 for(int frame=0;frame<120;frame++){native_step();hashes<<sim_checksum(g_ui->st)<<"\n";}check(openbw_save_replay()!=nullptr,"Classic recording missing");persist(file+".rep",std::vector<uint8_t>(g_ui->rep_out.begin(),g_ui->rep_out.end()));
}
#ifndef CAPACITY93_BASELINE
static void pools93(){
 object_container<unit_t,3400,17,1700> pool;std::vector<unit_t*> old;
 for(int i=0;i<1700;i++){auto* u=pool.top();check(u!=nullptr,"Classic allocation exhausted early");pool.pop();old.push_back(u);check(u->index==(i?1700-i:0),"Classic physical indices changed");check(pool.get(u->index)==u,"Classic lookup mismatch");}
 check(!pool.top(),"Classic cap exceeded");pool.allocation_limit=3400;std::vector<unit_t*> extra;
 for(int i=0;i<1700;i++){auto* u=pool.top();check(u!=nullptr,"Extended allocation exhausted early");pool.pop();extra.push_back(u);check(u->index==3399-i,"Extended physical index mismatch");check(pool.get(u->index)==u,"Extended lookup mismatch");}
 check(!pool.top(),"Extended capacity is unbounded");for(size_t i=0;i<old.size();i++)check(pool.at(old[i]->index)==old[i],"Extension moved an old slot");
 pool.push(extra[100]);auto* recycled=pool.top();pool.pop();check(recycled==extra[100],"Recycled extended slot not reused");check(!pool.try_get(4000),"Out-of-range index resolved");
 std::cout<<"PASS 1700 classic +1700 appended allocations, stable indices, full cap, recycle and bounds\n";
}
static uint64_t state_hash93(){bool active=net_active;net_active=true;auto h=net_hash();net_active=active;return h;}
static void classic_play93(const std::string& file){auto bytes=read93(file+".rep");native_replay::open(bytes.data(),bytes.size());check(g_ui->st.units_container.allocation_limit==1700,"Classic replay capacity changed");std::ifstream hashes(file+".hashes");unsigned expected=0;for(int frame=0;frame<=120;frame++){check(bool(hashes>>expected),"Missing independent replay checksum");check(sim_checksum(g_ui->st)==expected,"Classic replay differs from unchanged92 simulation");if(frame<120)native_step();}close_game();std::cout<<"PASS independent unchanged92 classic replay, full120-frame parity\n";}
static void legacy93(const std::string& file){
 setup();auto b=read93(file);restore_game(b);check(g_ui->st.units_container.allocation_limit==1700,"Old save did not keep classic capacity");check(g_ui->current_selection.size()==1,"Old selection lost");auto id=g_ui->current_selection.front();auto* u=g_ui->get_unit(id);check(u&&u->unit_id_generation==67,"Legacy generation was truncated");check(id.generation()==67,"Legacy ID did not recover full generation");check(g_ui->get_unit(classic_unit_id(u->index+1,3))==u,"Classic 5-bit generation lookup changed");check(!g_ui->get_unit(unit_id(u->index+1,3)),"Native stale low-generation ID aliases current unit");
 check(g_ui->groups[2][0]==id&&g_ui->current_action_state.selection[0][0]==u&&g_ui->ack_unit==id,"Legacy selection/control/ack migration failed");
 check(g_ui->last_life.at(id.raw_value)==321&&g_ui->last_stim.at(id.raw_value)==7&&g_ui->announced.at(id.raw_value)==9,"Legacy ID-keyed caches not migrated");
 check(g_campaign->towns[0].attackers[0]==id&&g_campaign->counted_deaths.count(id.raw_value),"Legacy AI/death IDs not migrated");check(u->connected_unit&&u->connected_unit->loaded_units[0]==id,"Legacy cargo ID not migrated");
 auto before=state_hash93();auto v6=save_game();restore_game(v6);check(state_hash93()==before,"Migrated schema6 round trip changed state");
 auto current=g_ui->current_selection.front();u=g_ui->get_unit(current);++u->unit_id_generation;check(!g_ui->get_unit(current),"Reused generation accepted stale ID");check(g_ui->get_unit(g_ui->get_unit_id(u))==u,"New generation cannot resolve");
 u->unit_id_generation=35;uint32_t stale=unit_id(u->index+1,3).raw_value;g_ui->cmds.select(&stale,1);check(g_ui->outgoing[2]==200,"Native stale reference downgraded to5-bit generation");g_ui->apply_commands(0,g_ui->outgoing.data(),g_ui->outgoing.size());g_ui->outgoing.clear();check(g_ui->current_action_state.selection[0].empty(),"Stale native command aliased unit after32 slot reuses");
 std::cout<<"PASS independently produced schema5 save, generation67, cargo/selection/control/cache/AI migration and schema6 continuation\n";
}
static void extended93(){
 setup();g_ui->st.units_container.allocation_limit=3400;g_ui->st.sprites_container.allocation_limit=5000;g_ui->st.images_container.allocation_limit=10000;g_ui->st.orders_container.allocation_limit=4000;
 // Map revealers consume real unit slots without forcing thousands of overlaps.
 while(g_ui->st.units_container.size<2601){auto* u=g_ui->create_initial_unit(g_ui->get_unit_type(U::Special_Map_Revealer),{64,64},0);check(u!=nullptr,"Could not allocate beyond classic capacity");}
 auto* marine=make(U::Terran_Marine,0,home()+xy(180,180));auto* transport=make(U::Zerg_Overlord,0,home()+xy(300,100));auto id=g_ui->get_unit_id(marine);check(id.index()>1700,"Fixture did not reach extended unit IDs");
 g_ui->cmds.select(&id.raw_value,1);check(g_ui->outgoing[2]==200,"Extended selection was truncated to classic");net_validate(g_ui->outgoing.data(),g_ui->outgoing.size());g_ui->apply_commands(0,g_ui->outgoing.data(),g_ui->outgoing.size());g_ui->outgoing.clear();check(g_ui->current_action_state.selection[0][0]==marine,"Extended selection targeted wrong slot");
 g_ui->cmds.order(Orders::AttackUnit,marine->position,id.raw_value,false);check(g_ui->outgoing[2]==204,"Extended order target was truncated");net_validate(g_ui->outgoing.data(),g_ui->outgoing.size());g_ui->outgoing.clear();
 g_ui->unit_load_target(transport,marine);g_ui->current_selection={id};g_ui->groups[0]={id};g_ui->cmds.unload(id.raw_value);check(g_ui->outgoing[2]==205,"Extended cargo reference was truncated");net_validate(g_ui->outgoing.data(),g_ui->outgoing.size());g_ui->outgoing.clear();
 campaign_ai::town town;town.active=true;town.center=marine->position;town.workers={id};town.expansion_number=1;town.pending=true;town.old_peons=3;g_campaign->extra_towns[0].push_back(town);g_campaign->wide_placement[0]=true;campaign_ai::thread thread;thread.owner=0;thread.done=true;thread.town_index=1;g_campaign->threads.push_back(thread);
 auto copy=copy_state(g_ui->st);state_functions f(copy);check(copy.units_container.allocation_limit==3400&&f.get_unit(id)&&f.get_unit(id)->connected_unit&&f.get_unit(id)->connected_unit!=transport,"Extended state copy lost/remapped pointers incorrectly");
 auto hash=state_hash93();auto saved=save_game();restore_game(saved);check(state_hash93()==hash,"Extended save/restore changed deterministic hash");check(g_ui->get_unit(id)&&g_ui->get_unit(id)->connected_unit,"Extended save lost cargo reference");check(g_campaign->extra_towns[0][0].workers[0]==id&&g_campaign->threads.back().town_index==1&&g_campaign->wide_placement[0],"New AI persistent state lost");
 auto* depot=make(U::Terran_Supply_Depot,0,home()+xy(500,200));check(depot->sprite->index>=2500,"Guest fog fixture did not reach extended sprite index");
 net_active=true;g_campaign->network_scenario=true;auto guest=net_save();g_ui->my_player=1;net_restore(guest);check(g_ui->my_player==1&&g_ui->fog_snapshots.size()==5000,"Guest restore discarded extended fog capacity");net_active=false;g_campaign->network_scenario=false;
 openbw_render(0);check(g_ui->fog_snapshots.size()>=5000,"Extended fog state too small");
 auto invalid=std::vector<uint8_t>{6,0,200,1,0,0,0,128};bool bad=false;try{net_validate(invalid.data(),invalid.size());}catch(...){bad=true;}check(bad,"Signed extended ID admitted to multiplayer");
 std::cout<<"PASS live extended command selection/target/cargo, state copier, save6 AI state/hash, rendering and malformed network reference\n";
}
static void admission93(){
 setup();native_replay::Parsed p;p.frames=10;p.controllers[0]=player_t::controller_occupied;p.races[0]=1;p.header[161+4]=0;p.actions={1,0,0,0,7,0,200,1,0x48,0x1d,0,0};
 bool bad=false;try{native_replay::validate_actions(p);}catch(...){bad=true;}check(bad,"Extended commands admitted without versioned footer");p.rules.present=true;native_replay::validate_actions(p);
 p.use_map_settings=true;for(int i=8;i<12;i++){p.controllers[i]=player_t::controller_computer_game;p.races[i]=7;}native_replay::validate_actions(p);p.use_map_settings=false;bad=false;try{native_replay::validate_actions(p);}catch(...){bad=true;}check(bad,"Non-UMS extra computer owner accepted");p.use_map_settings=true;
 auto base=g_ui->rep_map;p.map=base;p.map.insert(p.map.end(),{'W','A','V',' ',0xff,0xff,0xff,0x7f,1,2});native_replay::validate_map(p);
 p.map=base;p.map.insert(p.map.end(),{'T','R','I','G',0xff,0xff,0xff,0x7f,1,2});bad=false;try{native_replay::validate_map(p);}catch(...){bad=true;}check(bad,"Truncated gameplay trailer accepted");
 p.map=base;p.map.insert(p.map.end(),{1,2,3});native_replay::validate_map(p);
 std::vector<uint8_t> eud(2408);memcpy(eud.data(),"TRIG",4);eud[4]=0x60;eud[5]=9;eud[8+2372]=1;eud[8+15]=15;eud[8+4]=27;validate_ums_map_compatibility(eud.data(),eud.size());check(ums_map_uses_eud95(eud.data(),eud.size()),"EUD admission lost required VM detection");
 std::cout<<"PASS versioned extended replay admission, opaque trailer, truncated gameplay rejection and EUD admission\n";
}
#endif
int main(int argc,char** argv){try{std::cout.setf(std::ios::unitbuf);check(argc==3,"Usage: native-capacity93 CORE_DIR LEGACY_FIXTURE");std::string d=argv[1];open_archive(0,d+"/STARDAT.MPQ");open_archive(1,d+"/BROODAT.MPQ");open_archive(2,d+"/patch_rt.mpq");
#ifdef CAPACITY93_BASELINE
 legacy_setup93();persist(argv[2],save_game());classic_record93(argv[2]);std::cout<<"PASS schema5 fixture exported by unchanged source92\n";
#else
 pools93();classic_play93(argv[2]);legacy93(argv[2]);extended93();admission93();
#endif
 close_game();std::cout<<"PASS "<<checks<<" capacity checks\n";return 0;}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<"\n";return 1;}}
