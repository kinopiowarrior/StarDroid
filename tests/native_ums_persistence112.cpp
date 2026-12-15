// Policy identity is part of a portable save, independently of Java metadata.
#define main persistence112_retained_integration_main
#include "native_ums_integration89.cpp"
#undef main
static_assert(native_replay::ENGINE==112,"Requires engine112");
static void open112(int difficulty,bool ums=false) {
 close_game();open_archive(3,"app/src/main/assets/native/weave.scx");
 int races[8]={1,1,1,1,1,1,1,1},controllers[8]={1,2,0,0,0,0,0,0};
 if(ums) {
  auto owners=owner_bytes89(read_asset(3,"staredit/scenario.chk"),"OWNR");
  for(int i=1;i<8;++i)controllers[i]=(owners[i]==1||owners[i]==5)?2:0;
 }
 configured_init(640,480,0,races,controllers,difficulty,true,false,false,nullptr,false,false,ums);
 need89(g_campaign&&g_campaign->melee_ai==!ums,"Wrong save-policy fixture mode");
}
static std::vector<uint8_t> ai_bytes112() {
 auto bytes=world_bytes89();native_save::Codec c(false,bytes,g_ui->st);
 c.fields(g_campaign->extra_towns,g_campaign->request_policies112,g_campaign->pending_spending112,g_campaign->region_policy112s,g_campaign->regions112);
 return bytes;
}
static void checksum112(std::vector<uint8_t>& b) {
 auto h=native_save::hash_bytes(b.data(),b.size()-8);
 for(unsigned i=0;i<8;++i)b[b.size()-8+i]=uint8_t(h>>(8*i));
}
static void reject112(std::vector<uint8_t> b,const char* reason) {
 auto world=ai_bytes112();auto hash=sync89();bool rejected=false;
 try{restore_game(b);}catch(const std::exception&){rejected=true;}
 need89(rejected,reason);need89(ai_bytes112()==world&&sync89()==hash,"Rejected save changed live state");
}
static void identity112() {
 for(int level=0;level<4;++level) {
  open112(level);auto saved=save_game();need89(saved[8]==21,"Save is not schema21");
  const auto expected=ai_bytes112();const auto hash=sync89();
  g_campaign->melee_ai_level=(level+1)%4;reject112(saved,"Mismatched CPU difficulty accepted");
  g_campaign->melee_ai_level=level;restore_game(saved);
  need89(ai_bytes112()==expected&&sync89()==hash,"Matching CPU save changed state");
  auto bad=saved;bad[72]=4;checksum112(bad);reject112(bad,"Invalid CPU difficulty accepted");
  bad=saved;bad[64]=0;checksum112(bad);reject112(bad,"Mismatched AI policy accepted");
 }
 open112(3,true);auto saved=save_game();const auto before=ai_bytes112();const auto h=sync89();
 g_campaign->melee_ai_level=0;restore_game(saved);
 need89(ai_bytes112()==before&&sync89()==h,"UMS save depended on ignored CPU difficulty");
 std::cout<<"PASS schema21 policy identity: all four difficulties, canonical UMS, malformed header and atomic rejection\n";
}
static void state112() {
 open112(3);auto& c=*g_campaign;
 c.towns[1].player_needs112={{int(UnitTypes::Terran_Marine),7,80}};
 c.extra_towns[1].push_back({});c.extra_towns[1].back().player_needs112={{int(UnitTypes::Terran_SCV),4,70}};
 c.request_policies112[1].wanted_unit=int(UnitTypes::Terran_Marine);
 c.pending_spending112[1]={{int(UnitTypes::Terran_Siege_Tank_Tank_Mode),1,150}};
 c.request_policies112[1].default_build=false;c.request_policies112[1].farms_timing=false;
 auto& p=c.region_policy112s[1];p.repeat_attacks=4;p.default_min=6;p.max_force=20;p.target_expansion=true;
 const int ri=int(c.get_region_at(c.towns[1].center)->index);
 auto& r=c.ai_region112(1,ri);r.flags=2;r.state=5;r.last_scouted=c.ai_clock;
 c.ai_validate_requests112();c.ai_validate_regions112();auto expected=ai_bytes112();const auto h=sync89();auto saved=save_game();
 c.request_policies112={};c.pending_spending112={};c.region_policy112s={};c.regions112={};
 c.towns[1].player_needs112.clear();c.extra_towns[1].clear();
 restore_game(saved);need89(ai_bytes112()==expected&&sync89()==h,"Schema21 lost town/request/region state");
 auto probe=[&](auto& field,auto value){auto old=field;field=value;need89(sync89()!=h,"Persistent AI state absent from sync hash");field=old;};
 probe(c.request_policies112[1].wanted_unit,int(UnitTypes::Terran_SCV));
 probe(c.pending_spending112[1][0].priority,151);
 probe(c.request_policies112[1].default_build,true);probe(c.request_policies112[1].farms_timing,true);
 probe(c.region_policy112s[1].repeat_attacks,uint8_t(3));probe(c.region_policy112s[1].difficulty,uint8_t(2));
 probe(c.region_policy112s[1].default_min,uint8_t(9));probe(c.region_policy112s[1].max_force,uint16_t(22));
 probe(c.region_policy112s[1].target_expansion,false);probe(c.regions112[1][0].flags,uint16_t(0));
 probe(c.towns[1].player_needs112[0].amount,8);probe(c.extra_towns[1][0].player_needs112[0].amount,5);
 auto invalid=[&](auto mutate,auto restore,const char* why){mutate();bool rejected=false;try{save_game();}catch(const std::exception&){rejected=true;}restore();need89(rejected,why);};
 invalid([&]{c.request_policies112[1].wanted_unit=228;},[&]{c.request_policies112[1].wanted_unit=int(UnitTypes::Terran_Marine);},"Invalid wanted type saved");
 invalid([&]{c.towns[1].player_needs112[0].amount=31;},[&]{c.towns[1].player_needs112[0].amount=7;},"Invalid global need saved");
 invalid([&]{c.region_policy112s[1].difficulty=3;},[&]{c.region_policy112s[1].difficulty=0;},"Invalid script difficulty saved");
 invalid([&]{c.pending_spending112[1].push_back(c.pending_spending112[1][0]);},[&]{c.pending_spending112[1].pop_back();},"Duplicate pending spending request saved");
 invalid([&]{c.regions112[1].push_back(c.regions112[1][0]);},[&]{c.regions112[1].pop_back();},"Duplicate region saved");
 need89(ai_bytes112()==expected&&sync89()==h,"Validation probes changed persistent state");
 std::cout<<"PASS schema21 town/request/region save state, synchronization coverage and invariant rejection\n";
}
int main(int argc,char** argv){try{
 std::cout<<std::unitbuf;need89(argc==2,"Usage: persistence112 CORE");core89(argv[1]);
 identity112();state112();close_game();
 std::cout<<"RESULT {\"testedBuild\":"<<native_replay::ENGINE<<",\"targetSchema\":21,\"checks\":"<<checks89<<",\"passed\":true}\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
