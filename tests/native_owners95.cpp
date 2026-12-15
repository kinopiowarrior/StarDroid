// Passive extended-owner compatibility; original fixtures plus unchanged maps.
#define main retained_integration89_main
#include "native_ums_integration89.cpp"
#undef main
#include <fstream>
static std::vector<unit_id> passive94(){std::vector<unit_id> r;for(auto* u:ptr(g_ui->st.player_units[11]))if(u->map_owner)r.push_back(g_ui->get_unit_id(u));return r;}
static void init94(const std::string& map){corpus89(map,0);net_active=false;if(g_campaign)g_campaign->network_scenario=false;}
static void reject94(const std::string& map,const std::string& text){bool good=false;std::string diagnostic;try{init94(map);}catch(const std::exception& e){diagnostic=e.what();good=diagnostic.find(text)!=std::string::npos;}if(!good)std::cerr<<"Ownership rejection mismatch map="<<map<<" expected="<<text<<" actual="<<diagnostic<<"\n";need89(good,"Unsupported extended owner was not rejected with its specific diagnostic");}
static void bounded_eup95(const std::string& map){
 init94(map);need89(g_ui->game_st.eud_enabled95,"Bounded EUP fixture did not enter EUD mode");
 // The single owner132 CC has the exact admitted28/3 zero-HP record and
 // executes the two ordinary loader setup updates before visible frame0.
 // Independent retail counter arithmetic: 0x581f94+132*4=Zerg P1 max;
 // 0x582024+132*4=Terran P1 max; 0x581fc4+132*4=Terran P1 available.
 need89(g_ui->st.eud_supply_max95[0][unsigned(race_t::zerg)].raw_value==401,"Bounded EUP total-building projection missing");
 need89(g_ui->st.eud_supply_max95[0][unsigned(race_t::terran)].raw_value==800,"Bounded EUP building-score projection missing");
 need89(g_ui->st.supply_available[0][unsigned(race_t::terran)].raw_value==1,"Bounded EUP loss projection missing");
 need89(g_campaign->deaths[0][117]==1,"Bounded EUP death projection missing");
 need89(g_ui->st.unit_counts[11][UnitTypes::Terran_Command_Center]==0&&g_ui->st.completed_unit_counts[11][UnitTypes::Terran_Command_Center]==0,"Bounded EUP polluted physical Neutral unit counts");
 save_roundtrip89();std::cout<<"PASS bounded owner132 zero-HP Command Center admission, exact counter/death projection, Neutral isolation and snapshot roundtrip\n";
}
static void filters94(const std::string& map){
 init94(map);auto ids=passive94();need89(ids.size()==244,"Not all244 raw extended owner bytes admitted");
 need89(g_ui->game_st.start_locations[0]==xy(64,64),"Invalid-owner starts corrupted a valid start");
 std::set<int> seen;for(auto id:ids){auto* u=g_ui->get_unit(id);need89(u&&u->owner==11&&u->sprite->owner==11,"Raw owner reached simulation/render player tables");seen.insert(u->map_owner);
  for(int group=0;group<27;group++)need89(!g_ui->trigger_unit_self_pred(0,u,group,229),"Extended decoration matched ordinary trigger ownership");}
 need89(seen.size()==244&&*seen.begin()==12&&*seen.rbegin()==255,"Raw owner identity lost");
 for(int group:{11,17})for(bool completed:{false,true}){
  need89(g_ui->trigger_command_count(0,group,215,completed)==1,"Command counted passive decoration as neutral");
  need89(g_ui->trigger_command_count(g_ui->trigger_bring_count(g_ui->st.locations[0]),0,group,215,completed)==1,"Bring counted passive decoration as neutral");
 }
 auto original=save_game();auto originalWorld=world_bytes89();auto sync=sync89();auto* first=g_ui->get_unit(ids.front());auto raw=first->map_owner;first->map_owner=raw==255?254:255;need89(sync89()!=sync,"Lockstep checksum ignored raw owner identity");first->map_owner=raw;
 for(int type:{22,23,24,25,38,49}){
  restore_game(original);state_functions::execute_trigger_struct ets;running_trigger rt{};running_trigger::action ra{};trigger::action a{};a.type=type;a.group_n=17;a.group2_n=0;a.extra_n=215;a.location=1;a.num_n=0;
  g_ui->execute_trigger_action(ets,0,rt,ra,a);
  for(auto id:ids){auto* u=g_ui->get_unit(id);need89(u&&!g_ui->unit_dying(u)&&u->map_owner>=12&&u->owner==11,"Trigger mutated excluded passive object");}
 }
 restore_game(original);auto* transferred=g_ui->get_unit(ids.front());g_ui->give_unit_to(transferred,0);need89(transferred->owner==0&&!transferred->map_owner,"Real ownership transfer retained passive exclusion");need89(g_ui->trigger_unit_self_pred(0,transferred,0,215),"Transferred object did not enter normal ownership");
 restore_game(original);compare_world89(originalWorld,"Schema7 passive save changed exact state");
 auto copy=copy_state(g_ui->st);state_functions f(copy);for(auto id:ids)need89(f.get_unit(id)&&f.get_unit(id)->map_owner==g_ui->get_unit(id)->map_owner,"State copy lost raw owner");
 render89();for(int i=0;i<240;i++)native_step();auto expected=world_bytes89();restore_game(original);for(int i=0;i<240;i++)native_step();compare_world89(expected,"Passive save continuation diverged");
 std::cout<<"PASS244 raw owners, invalid starts, neutral bounds/palette, all27group filters, Command/Bring/Kill/Remove/Give/HP/death isolation and attacker credit, statecopy, schema7/save continuation/hash/render\n";
}
static void death94(const std::string& map){
 init94(map);unit_t* extended=nullptr;unit_t* ordinary=nullptr;
 for(auto* u:ptr(g_ui->st.player_units[11]))if(g_ui->unit_is(u,UnitTypes::Terran_Science_Facility)){if(u->map_owner)extended=u;else ordinary=u;}
 need89(extended&&ordinary,"Disabled building death fixtures missing");
 auto* attacker=g_ui->create_initial_unit(g_ui->get_unit_type(UnitTypes::Terran_Battlecruiser),{3500,3500},0);need89(attacker!=nullptr,"Attacker fixture missing");
 auto deaths=g_campaign->deaths[11];auto losses=g_ui->score_buildings_lost[11];auto kills=g_campaign->kills[0][116];auto razed=g_ui->score_razed[0];auto points=g_ui->score_razings[0];int destroyScore=extended->unit_type->destroy_score;
 g_ui->unit_deal_damage(extended,fp8::integer(9999),attacker,0,false);
 need89(g_ui->unit_dying(extended),"Actual damage did not destroy passive building");
 need89(g_campaign->deaths[11]==deaths&&g_ui->score_buildings_lost[11]==losses,"Passive combat death leaked into Neutral/AllPlayers deaths or losses");
 need89(g_campaign->kills[0][116]==kills+1&&g_ui->score_razed[0]==razed+1&&g_ui->score_razings[0]==points+destroyScore&&attacker->kill_count==1,"Real attacker lost kill/raze/score/unit credit");
 g_ui->unit_deal_damage(ordinary,fp8::integer(9999),attacker,0,false);
 need89(g_campaign->deaths[11][116]==deaths[116]+1&&g_ui->score_buildings_lost[11]==losses+1,"Ordinary neutral combat death/loss stopped counting");
 need89(g_campaign->kills[0][116]==kills+2&&attacker->kill_count==2,"Ordinary kill credit changed");
 std::cout<<"PASS real damage isolates passive Deaths/losses and retains normal Neutral deaths and attacker kill/raze/score credit\n";
}
static void replay94(const std::string& map,int frames,size_t expectedCount){
 init94(map);std::vector<uint64_t> hashes{sync89()};auto count=passive94().size();need89(count==expectedCount,"Authored passive objects were dropped or duplicated");for(int i=0;i<frames&&!g_ui->outcome;i++){native_step();hashes.push_back(sync89());}auto recorded=native_replay::save();need89(!recorded.empty(),"Ownership replay not recorded");native_replay::open(recorded.data(),recorded.size());need89(passive94().size()==count,"Replay lost passive owner records");need89(sync89()==hashes[0],"Replay initial ownership mismatch");for(size_t i=1;i<hashes.size();i++){native_step();need89(sync89()==hashes[i],"Per-frame ownership replay mismatch");}
 std::cout<<"PASS actual map/fixture passive ownership replay frames="<<hashes.size()-1<<" passive="<<count<<"\n";
}
int main(int argc,char** argv){try{
 need89(argc==7,"usage owners95 CORE FIXTURES ZONE GUARDIANS KERRI LEGACY_SAVE");core89(argv[1]);std::string folder=argv[2];
 filters94(folder+"/owners-passive.scx");death94(folder+"/owners-disabled.scx");replay94(folder+"/owners-passive.scx",360,244);
 // The original memory fixture remains outside the admitted form: no EUD
 // trigger and flags/properties0/14. Its rejection is intentionally retained.
 for(auto name:{"armed","memory","live-powerup"})reject94(folder+"/owners-reject-"+name+".scx","Extended-player memory effects are not supported");
 for(auto name:{"dying","hallucinated"})reject94(folder+"/owners-reject-"+name+".scx","dying or temporary unit");
 bounded_eup95(folder+"/owners-bounded-eup.scx");
 init94(folder+"/owners-pure-sprites.scx");render89();need89(passive94().empty(),"Pure sprites became units");save_roundtrip89();
 for(int i:{3,4})replay94(argv[i],1200,i==3?15:2);
 init94(argv[5]);need89(g_ui->game_st.eud_enabled95,"Compiled owner map failed EUD admission; progression is tested separately");
 init94(folder+"/owners-legacy.scx");std::ifstream in(argv[6],std::ios::binary);std::vector<uint8_t> old((std::istreambuf_iterator<char>(in)),{});need89(old.size()>40&&native_replay::u32(old.data()+8)==6,"Independent baseline fixture is not schema6");restore_game(old);need89(passive94().empty(),"Schema6 fabricated rawowner identity");save_roundtrip89();
 close_game();std::cout<<"PASS ownership95 checks="<<checks89<<"\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<"\n";return 1;}}
