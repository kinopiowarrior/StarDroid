#define EUD_AI96_NO_MAIN
#include "native_eud_ai96.cpp"
#undef EUD_AI96_NO_MAIN

static void open110(const std::string& map,unsigned profile=1,bool network=true){
 close_game();open_archive(3,map);int races[8]={1,1,1,1,1,1,1,1},controllers[8]={1,network?1:0,0,0,0,0,0,0};
 configured_init(640,480,0,races,controllers,0,true,false,network,nullptr,false,false,true,nullptr,nullptr,0,profile,24);
 check96(g_campaign&&g_ui->game_st.eud_enabled95,"Flags fixture not admitted as EUD");
}
static unit_t* raynor110(){auto* u=find89(UnitTypes::Hero_Jim_Raynor_Marine,0);check96(u&&u->index==0,"First CUnit/Raynor fixture changed");return u;}
static void tick110(){if(net_active)tick96();else native_step();}
static void flags110(unit_t* u,uint32_t value,uint32_t mask){g_campaign->eud95_write(g_campaign->eud95_unit_pointer(u)+0xdc,value,mask);}
static size_t images110(unit_t* u){return range_size(u->sprite->images);}
static constexpr uint32_t admitted110=0x30000400u;

static void raw110(const std::string& map){
 open110(map);g_campaign->eud95_initialize();auto& c=*g_campaign;auto* u=raynor110();const auto base=c.eud95_unit_pointer(u);const uint32_t original=u->status_flags;
 const auto speed=u->flingy_top_speed,hp=u->hp;const auto count=images110(u);
 for(uint32_t bits:{0x400u,0x10000000u,0x20000000u,admitted110}){
  flags110(u,bits,admitted110);check96(uint32_t(u->status_flags)==((original&~admitted110)|bits),"Raw flag write damaged neighbors");
  check96(c.eud95_read(base+0xdc)==uint32_t(u->status_flags),"Read did not expose native flags");
  const auto flag_hash=sync89();const auto active=u->status_flags;u->status_flags=int(original);check96(sync89()!=flag_hash,"Raw flag omitted from synchronized hash");u->status_flags=active;
  check96(u->flingy_top_speed==speed&&u->hp==hp&&images110(u)==count,"Raw flag store invented cache, cost or overlay effects");
 }
 for(uint32_t protected_bit:{2u,4u,8u,0x10u,0x20u,0x40u,0x40000000u,0x80000000u}){
  const auto old=u->status_flags;check96(!c.eud95_write_unit_dword(base+0xdc,uint32_t(old)^protected_bit,0xffffffffu),"Unrelated structural status bit became writable");check96(u->status_flags==old,"Rejected structural bit partially committed");
 }
 flags110(u,0,admitted110);check96(uint32_t(u->status_flags)==original,"Clear flags failed exact restoration");
 flags110(u,admitted110,admitted110);auto saved=net_save();const auto world=world_bytes89();const auto hash=sync89();flags110(u,0,admitted110);net_restore(saved);compare_world89(world,"Status flags save roundtrip changed world");check96(sync89()==hash,"Restored status flag hash differs");
 u=raynor110();flags110(u,0,admitted110);c.kill_unit(u);for(uint32_t bit:{0x400u,0x10000000u,0x20000000u}){uint32_t old=0;c.eud95_read_unit_dword(base+0xdc,old);check96(!c.eud95_write_unit_dword(base+0xdc,old^bit,0xffffffffu),"Pending death flag mutation accepted");}
 const auto unallocated=c.eud95_unit_base+1000*c.eud95_unit_stride;check96(!c.eud95_write_unit_dword(unallocated+0xdc,admitted110,admitted110),"Unallocated flag mutation accepted");
}

static void consumers110(const std::string& map){
 open110(map);g_campaign->eud95_initialize();auto& c=*g_campaign;auto* u=raynor110();const auto* weapon=c.unit_ground_weapon(u);check96(weapon,"Raynor weapon missing");
 const int normal=c.get_modified_weapon_cooldown(u,weapon);const auto speed=u->flingy_top_speed;
 flags110(u,0x20000000u,0x20000000u);check96(c.get_modified_weapon_cooldown(u,weapon)==std::max(normal/2,5),"Raw cooldown flag missed native modifier");
 flags110(u,0,0x20000000u);check96(c.get_modified_weapon_cooldown(u,weapon)==normal,"Clear cooldown flag missed native modifier");
 flags110(u,0x10000000u,0x10000000u);check96(u->flingy_top_speed==speed,"Raw speed write eagerly refreshed cache");c.update_unit_speed(u);check96(u->flingy_top_speed>speed,"Native speed refresh ignored flag");
 const auto faster=u->flingy_top_speed;flags110(u,0,0x10000000u);check96(u->flingy_top_speed==faster,"Raw speed clear eagerly refreshed cache");c.update_unit_speed(u);check96(u->flingy_top_speed==speed,"Native speed refresh ignored clear");
 flags110(u,0x400,0x400);check96(c.unit_is_disabled(u)&&!c.unit_can_receive_order(u,c.get_order_type(Orders::Move),0),"Disabled bit did not block normal order acceptance");flags110(u,0,0x400);check96(!c.unit_is_disabled(u)&&c.unit_can_receive_order(u,c.get_order_type(Orders::Move),0),"Disabled clear did not restore order acceptance");
 auto* observer=c.create_initial_unit(c.get_unit_type(UnitTypes::Protoss_Observer),xy(900,900),0);check96(observer&&c.unit_can_detect(observer),"Detector fixture missing");flags110(observer,0x400,0x400);check96(!c.unit_can_detect(observer),"Raw disabled flag did not suppress detector");flags110(observer,0,0x400);check96(c.unit_can_detect(observer),"Raw disabled clear did not restore detector");
 auto* mover=c.create_initial_unit(c.get_unit_type(UnitTypes::Terran_Marine),xy(700,700),0);check96(mover,"Move fixture missing");const auto start=mover->position;c.set_unit_order(mover,c.get_order_type(Orders::Move),xy(1000,700));flags110(mover,0x400,0x400);
 for(int n=0;n<32;++n)tick110();check96(mover->position==start,"Disabled unit advanced existing Move order");flags110(mover,0,0x400);for(int n=0;n<80;++n)tick110();check96(mover->position!=start,"Cleared disabled flag failed movement resumption");
}

static void recorded110(const std::string& map,unsigned profile,bool network,bool writes){
 open110(map,profile,network);std::vector<uint64_t> hashes;std::vector<uint32_t> flag_states;std::vector<uint8_t> saved,at_save;const auto initial=raynor110()->position;const auto base_speed=raynor110()->flingy_top_speed;bool frozen=false,faster=false,cooldown=false,resumed=false;
 for(int frame=0;frame<240;++frame){tick110();auto* u=raynor110();hashes.push_back(sync89());flag_states.push_back(uint32_t(u->status_flags)&admitted110);
  if(frame==31){frozen=u->position==initial;faster=u->flingy_top_speed>base_speed;cooldown=g_campaign->get_modified_weapon_cooldown(u,g_campaign->unit_ground_weapon(u))<g_campaign->unit_ground_weapon(u)->cooldown;check96(g_campaign->unit_is_disabled(u)==writes,"Authored disable state differs");}
  if(frame==111)resumed=u->position!=initial;
  if(frame==47){saved=network?net_save():save_game();at_save=world_bytes89();}
 }
 check96(frozen==writes&&faster==writes&&cooldown==writes&&resumed,"Authored raw flags did not produce disable, refreshed speed, cooldown and resumed move");
 check96(!(uint32_t(raynor110()->status_flags)&admitted110)&&raynor110()->flingy_top_speed==base_speed,"Authored clear/ordinary speed refresh failed");for(int i=0;i<3;++i)check96(g_campaign->deaths[0][120+i]==1,"Authored flag stage did not execute");
 const auto final=world_bytes89(),replay=native_replay::save();if(network)net_restore(saved);else restore_game(saved);compare_world89(at_save,"Flag save changed world");check96(sync89()==hashes[47],"Flag saved hash differs");
 while(g_ui->st.current_frame<240){int f=g_ui->st.current_frame;tick110();check96(sync89()==hashes[f],"Flag save continuation diverged");}compare_world89(final,"Flag saved final world differs");
 for(int viewer:{-1,0,1}){if(!network&&viewer==1)continue;open110(map,profile,network);native_replay::open(replay.data(),replay.size());native_replay::set_view(viewer);
  for(int frame=0;frame<240;++frame){tick110();check96(sync89()==hashes[frame],"Flag replay diverged");check96((uint32_t(raynor110()->status_flags)&admitted110)==flag_states[frame],"Replayed flag state differs");}compare_world89(final,"Flag replay final world differs");}
}
int main(int argc,char** argv){try{
 std::cout.setf(std::ios::unitbuf);check96(argc==3,"Usage native-eud-flags110 CORE FIXTURE_DIR");core89(argv[1]);const std::string folder=argv[2],control=folder+"/eud-flags110-control.scx",positive=folder+"/eud-flags110.scx";
 raw110(control);std::cout<<"raw/guards/hash PASS\n";consumers110(control);std::cout<<"native consumers PASS\n";
 for(unsigned profile:{1u,2u})for(bool network:{false,true}){recorded110(control,profile,network,false);recorded110(positive,profile,network,true);std::cout<<"scenario profile="<<profile<<" network="<<network<<" PASS\n";}
 close_game();std::cout<<"RESULT {\"engineVersion\":"<<native_replay::ENGINE<<",\"checks\":"<<checks96<<",\"statusBits\":3,\"realConsumers\":true,\"rawWriteDoesNotRefreshSpeed\":true,\"saveContinuation\":true,\"timingProfiles\":2,\"singleAndMultiplayer\":true,\"recordedFrames\":1920,\"replayFrames\":4800,\"omittedWriteCounterfactual\":true}\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}}
