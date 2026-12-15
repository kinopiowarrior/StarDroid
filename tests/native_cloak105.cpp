#define main cloak105_retained_integration_main
#include "native_ums_integration89.cpp"
#undef main
static_assert(native_replay::ENGINE==105,"Cloak evidence requires ENGINE105");
static unsigned checks105=0,saveFrames105=0,replayFrames105=0;
static void need105(bool b,const char*why){++checks105;need89(b,why);}
static void load105(const std::string& file,int viewer=0,unsigned timing=1){
 close_game();open_archive(3,file);int races[8]={1,1,1,1,1,1,1,1},controllers[8]={1,1,0,0,0,0,0,0};
 configured_init(640,480,viewer,races,controllers,0,true,false,true,nullptr,false,false,true,nullptr,nullptr,0,timing,24);
}
static void tick105(){if(g_ui->st.current_frame%native_network_turn_frames97==0){std::array<std::vector<uint8_t>,8> batch;net_apply_all(batch);}net_step();}
static unit_t* near105(){for(auto*u:ptr(g_ui->st.player_units[0]))if(g_ui->unit_is(u,UnitTypes::Terran_Marine)&&u->sprite->position.x<700)return u;return nullptr;}
static unit_t* far105(){for(auto*u:ptr(g_ui->st.player_units[0]))if(g_ui->unit_is(u,UnitTypes::Terran_Marine)&&u->sprite->position.x>700)return u;return nullptr;}
static void alias105(const std::string& file){
 // Each case starts with a clean real game, so cloak counters/list membership
 // are checked without manually clearing engine state.
 for(uint32_t alias:{0x10001u,0x10040u,0x40u,0x80000040u,0x10000u,0x18000u,0xffff0040u}){
  load105(file);auto& c=*g_campaign;c.eud95_initialize();c.st.trigger_timer=1000000;auto*u=find89(UnitTypes::Zerg_Overlord,0);auto*n=near105();auto*f=far105();
  need105(u&&n&&f&&!c.unit_air_weapon(u),"Missing natural no-air-weapon fixture");
  if(alias==0x10001u)need105(c.eud95_read(0x657678)==alias,"Pinned core default None alias differs");
  c.eud95_write(0x657678,alias);c.set_secondary_order(u,c.get_order_type(Orders::CloakNearbyUnits));
  auto saved=net_save();c.secondary_order_CloakNearbyUnits(u);const bool hit=(alias&0xffffu)==64;
  need105(bool(n->cloak_counter)==hit&&c.u_passively_cloaked(n)==hit,"None alias did not use signed16 search box and unsigned distance");
  need105(!f->cloak_counter&&!c.u_passively_cloaked(f),"Wrapped None alias cloaked distant target");
  if(hit){bool linked=false;for(auto&v:c.st.cloaked_units)linked|=&v==n;need105(linked,"Cloak target absent from real engine list");}
  auto after=world_bytes89();net_restore(saved);u=find89(UnitTypes::Zerg_Overlord,0);g_campaign->secondary_order_CloakNearbyUnits(u);compare_world89(after,"None aura saved state differs");
 }
 std::cout<<"PASS live None130 DAT alias, default/high-bit/zero/inverted ranges, native cloak list and save restore\n";
}
static void ordinary105(const std::string& file){
 load105(file);auto&c=*g_campaign;c.eud95_initialize();c.st.trigger_timer=1000000;auto*n=near105();auto*f=far105();auto*a=c.create_initial_unit(c.get_unit_type(UnitTypes::Protoss_Arbiter),xy(512,512),0);need105(a&&c.unit_air_weapon(a),"Normal Arbiter missing");
 c.set_secondary_order(a,c.get_order_type(Orders::CloakNearbyUnits));for(int i=0;i<30;++i)tick105();
 need105(c.u_passively_cloaked(n)&&c.u_requires_detector(n)&&!c.u_passively_cloaked(f)&&!c.u_passively_cloaked(a),"Ordinary Arbiter aura incorrect");
 c.move_unit(n,xy(1100,512));for(int i=0;i<30;++i)tick105();need105(!c.u_passively_cloaked(n)&&!c.u_requires_detector(n),"Moving out of ordinary aura did not decloak");
 // The exact target filters remain active for an authored non-Arbiter source.
 for(auto type:{UnitTypes::Terran_Supply_Depot,UnitTypes::Protoss_Arbiter,UnitTypes::Hero_Danimoth,UnitTypes::Powerup_Flag,UnitTypes::Terran_Nuclear_Missile}){
  load105(file);auto&d=*g_campaign;d.eud95_initialize();d.st.trigger_timer=1000000;auto*u=find89(UnitTypes::Zerg_Overlord,0);d.eud95_write(0x657678,0x10080);auto*t=d.create_initial_unit(d.get_unit_type(type),xy(560,600),0);need105(t,"Excluded target creation failed");d.secondary_order_CloakNearbyUnits(u);need105(!t->cloak_counter&&!d.u_passively_cloaked(t),"Cloak filter excluded unit incorrectly");
 }
 for(int mode=0;mode<3;++mode){load105(file);auto&d=*g_campaign;d.eud95_initialize();d.st.trigger_timer=1000000;auto*u=find89(UnitTypes::Zerg_Overlord,0);auto*t=near105();d.eud95_write(0x657678,0x10040);if(mode==0)d.u_set_status_flag(t,unit_t::status_flag_hallucination);else if(mode==1)t->order_type=d.get_order_type(Orders::WarpIn);else d.set_unit_owner(t,1,false);d.secondary_order_CloakNearbyUnits(u);need105(!t->cloak_counter,"Authored aura cloaked hallucination/WarpIn/other owner");}
 std::cout<<"PASS ordinary Arbiter cloak/decloak and all native target exclusions\n";
}
static void authored_arbiter105(const std::string&file){
 for(auto order:{Orders::Die,Orders::PlayerGuard}){
  load105(file);auto&c=*g_campaign;c.eud95_initialize();c.st.trigger_timer=1000000;auto*a=c.create_initial_unit(c.get_unit_type(UnitTypes::Protoss_Arbiter),xy(512,512),0);need105(a,"Authored Arbiter creation failed");
  c.eud95_write_bytes(0x6616e0+71,130,1);need105(!c.unit_air_weapon(a),"Arbiter authored None air weapon not live");a->order_type=c.get_order_type(order);c.set_secondary_order(a,c.get_order_type(Orders::CloakNearbyUnits));
  c.secondary_order_CloakNearbyUnits(a);need105(!near105()->cloak_counter&&!far105()->cloak_counter,"Default None Arbiter range became whole-map cloak");
  c.eud95_write(0x657678,0x10040);c.secondary_order_CloakNearbyUnits(a);need105(near105()->cloak_counter&&!far105()->cloak_counter&&!a->cloak_counter,"Arbiter None alias did not consume current DAT or exclude self");
 }
 std::cout<<"PASS map-authored Arbiter None130 and primary Die/PlayerGuard with live DAT aura\n";
}
static void upgrade105(const std::string&file){
 for(bool noWeapon:{true,false}){
  load105(file);auto&c=*g_campaign;c.eud95_initialize();c.st.trigger_timer=1000000;auto*u=near105();auto*t=far105();c.move_unit(t,u->sprite->position+xy(32,0));
  // Preserve the unit-specific upgrade with either the None alias or a valid
  // weapon whose authored base plus upgrade crosses signed32's maximum.
  if(noWeapon){c.eud95_write(0x6616e0,130,0xff);c.eud95_write(0x657678,0x10001);}
  else c.eud95_write(0x657470,0x7fffffffu);
  c.st.upgrade_levels[0][UpgradeTypes::U_238_Shells]=1;c.secondary_order_CloakNearbyUnits(u);need105(t->cloak_counter&&c.u_passively_cloaked(t),"Cloak range lost unit upgrade or DWORD overflow semantics");
 }
 std::cout<<"PASS None and valid near-limit weapon preserve unit range upgrade and DWORD overflow\n";
}
static std::vector<uint64_t> replay105(const std::string&file,int viewer,unsigned timing){
 load105(file,viewer,timing);std::vector<uint64_t> hashes;std::vector<uint8_t> saved;
 for(unsigned i=0;i<160;++i){tick105();hashes.push_back(sync89());if(i==3)saved=net_save();}
 need105(g_campaign->u_passively_cloaked(near105())&&g_campaign->u_requires_detector(near105())&&!g_campaign->u_passively_cloaked(far105()),"Authored None aura did not affect actual game state");
 auto expected=world_bytes89();auto replay=native_replay::save();net_restore(saved);for(unsigned i=4;i<160;++i){tick105();need105(sync89()==hashes[i],"Cloak save continuation differs");++saveFrames105;}compare_world89(expected,"Cloak saved final world differs");
 native_replay::open(replay.data(),replay.size());for(unsigned i=0;i<160;++i){native_step();need105(sync89()==hashes[i],"Cloak replay frame differs");++replayFrames105;}compare_world89(expected,"Cloak replay final world differs");return hashes;
}
int main(int argc,char**argv){try{std::cout.setf(std::ios::unitbuf);need105(argc==3,"Usage DATA FIXTURES");core89(argv[1]);std::string map=std::string(argv[2])+"/cloak105-none-aura.scx";alias105(map);ordinary105(map);authored_arbiter105(map);upgrade105(map);for(unsigned timing:{1u,2u}){auto a=replay105(map,0,timing),b=replay105(map,1,timing);need105(a==b,"Viewer changed cloak simulation");}std::cout<<"RESULT {\"engineVersion\":105,\"checks\":"<<checks105<<",\"saveFrames\":"<<saveFrames105<<",\"replayFrames\":"<<replayFrames105<<",\"passed\":true}\n";return 0;}catch(const std::exception&ex){std::cerr<<"FAIL: "<<ex.what()<<'\n';return 1;}}
