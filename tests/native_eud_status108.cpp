#define EUD_AI96_NO_MAIN
#include "native_eud_ai96.cpp"
#undef EUD_AI96_NO_MAIN

static const unsigned offsets108[]={0x114,0x115,0x116,0x117,0x118,0x119,0x11a,0x11b,0x124};
static void open108(const std::string& map,unsigned profile=1,bool network=true){
 close_game();open_archive(3,map);int races[8]={1,1,1,1,1,1,1,1},controllers[8]={1,network?1:0,0,0,0,0,0,0};
 configured_init(640,480,0,races,controllers,0,true,false,network,nullptr,false,false,true,nullptr,nullptr,0,profile,24);
 check96(g_campaign&&g_ui->game_st.eud_enabled95,"Status fixture not admitted as EUD");
}
static unit_t* raynor108(){auto* u=find89(UnitTypes::Hero_Jim_Raynor_Marine,0);check96(u&&u->index==0,"First CUnit/Raynor fixture changed");return u;}
// Observation must not increment EUD execution counters (which are hashed).
static unsigned timer108(unit_t* u,unsigned offset){uint32_t word=0;const auto address=g_campaign->eud95_unit_pointer(u)+offset;check96(g_campaign->eud95_read_unit_dword(address&~3u,word),"Timer native view missing");return (word>>(8*(offset&3)))&255u;}
static void write108(unit_t* u,unsigned offset,unsigned value){g_campaign->eud95_write_bytes(g_campaign->eud95_unit_pointer(u)+offset,value,1);}
static size_t images108(unit_t* u){size_t n=0;for(const auto& i:u->sprite->images){(void)i;++n;}return n;}
static void tick108(){if(net_active)tick96();else native_step();}

static void raw108(const std::string& map){
 open108(map);g_campaign->eud95_initialize();auto& c=*g_campaign;auto* u=raynor108();const auto base=c.eud95_unit_pointer(u);
 const auto flags=u->status_flags;const auto speed=u->flingy_top_speed;const auto image_count=images108(u);const auto health=u->hp;
 // Every unsigned byte value, in every byte lane, with unrelated bits seeded.
 c.eud95_write(base+0x114,0x12345678);c.eud95_write(base+0x118,0x21436587);u->acid_spore_count=2;u->acid_spore_time[0]=19;u->acid_spore_time[1]=23;
 for(unsigned offset:offsets108){
  const unsigned shift=(offset&3)*8;const uint32_t mask=255u<<shift,word=(base+offset)&~3u;
  for(unsigned value=0;value<256;++value){auto previous=c.eud95_read(word);write108(u,offset,value);check96(c.eud95_read(word)==((previous&~mask)|(value<<shift)),"Timer byte changed a neighboring field");}
 }
 check96(u->acid_spore_count==2&&u->acid_spore_time[0]==19&&u->acid_spore_time[1]==23,"Maelstrom write damaged acid-spore bookkeeping");
 check96(u->status_flags==flags&&u->flingy_top_speed==speed&&images108(u)==image_count&&u->hp==health,"Raw timer write invented cast side effects");
 for(auto offset:offsets108)write108(u,offset,0);u->acid_spore_count=0;u->acid_spore_time={};
 for(unsigned offset:offsets108){const auto hash=sync89();write108(u,offset,1);check96(sync89()!=hash,"Live timer edit missing from lockstep hash");write108(u,offset,0);}
 const auto dormant=sync89();u->cycle_counter^=1;check96(sync89()!=dormant,"Dormant timer phase missing from hash");u->cycle_counter^=1;
 c.eud95_write(base+0x114,0xa1b2c3d4);c.eud95_write(base+0x118,0x19283746);write108(u,0x124,255);
 for(unsigned offset:{0x114u,0x118u,0x124u}){auto old=c.eud95_read(base+offset);for(unsigned bit=0;bit<32;++bit){c.eud95_write(base+offset,old-(1u<<bit));c.eud95_write(base+offset,old);check96(c.eud95_read_shadow.empty()&&c.eud95_read(base+offset)==old,"Timer destructive reader failed to restore");}}
 const auto old=c.eud95_read(base+0x124);check96(!c.eud95_write_unit_dword(base+0x124,old^0x01000000u,0xffffffffu),"Adjacent acid-spore timer accepted by typed writer");
 c.eud95_write(base+0x124,old^0x100);check96(!c.eud95_read_shadow.empty()&&u->maelstrom_timer==255,"Invalid adjacent byte changed live timer");c.eud95_write(base+0x124,old);check96(c.eud95_read_shadow.empty(),"Mixed timer shadow failed to restore");
 auto saved=net_save();const auto world=world_bytes89();const auto hash=sync89();for(auto offset:offsets108)write108(u,offset,0);net_restore(saved);compare_world89(world,"All nine timers failed save round trip");check96(sync89()==hash,"Restored timer hash differs");
 u=raynor108();for(auto offset:offsets108)write108(u,offset,0);
 auto* hidden=c.create_initial_unit(c.get_unit_type(UnitTypes::Terran_Marine),xy(1000,1000),0);check96(hidden,"Hidden live timer fixture missing");c.hide_unit(hidden);write108(hidden,0x115,11);check96(hidden->stim_timer==11,"Allocated hidden live timer write rejected");
 auto* dying=c.create_initial_unit(c.get_unit_type(UnitTypes::Terran_Marine),xy(1200,1000),0);check96(dying,"Death timer fixture missing");const auto deadbase=c.eud95_unit_pointer(dying);
 write108(dying,0x115,29);c.kill_unit(dying);
 for(auto offset:offsets108){const auto at=(deadbase+offset)&~3u,previous=c.eud95_read(at);check96(c.eud95_write_unit_dword(at,previous,0xffffffffu),"Pending death no-op was rejected");check96(!c.eud95_write_unit_dword(at,previous^(1u<<((offset&3)*8)),0xffffffffu),"Pending death timer mutation accepted");}
 for(int i=0;i<4&&dying->order_state==0;++i)tick108();check96(dying->order_state==1&&dying->sprite,"Retained dead fixture did not reach animation");
 for(auto offset:offsets108){const auto at=(deadbase+offset)&~3u,previous=c.eud95_read(at);check96(!c.eud95_write_unit_dword(at,previous^(1u<<((offset&3)*8)),0xffffffffu),"Retained dead timer mutation accepted");}
 const auto dead_hash=sync89();dying->stim_timer^=1;check96(sync89()!=dead_hash,"Retained timer omitted from lockstep hash");dying->stim_timer^=1;
 const auto dead_phase=sync89();dying->cycle_counter^=1;check96(sync89()!=dead_phase,"Retained phase omitted from lockstep hash");dying->cycle_counter^=1;
 while(g_ui->st.current_frame%4)tick108();auto dead_save=net_save();const auto dead_world=world_bytes89();tick108();net_restore(dead_save);compare_world89(dead_world,"Retained timer save failed");
 for(int i=0;i<128;++i)tick108();for(auto offset:offsets108)check96(!c.eud95_write_unit_dword((deadbase+offset)&~3u,0x01010101,0xffffffffu),"Free timer mutation accepted");
 const auto unallocated=c.eud95_unit_base+1000*c.eud95_unit_stride;for(auto offset:offsets108)check96(!c.eud95_write_unit_dword((unallocated+offset)&~3u,1,0xffffffffu),"Unallocated timer mutation accepted");
}

static void consumers108(const std::string& map){
 open108(map);g_campaign->eud95_initialize();auto& c=*g_campaign;auto* u=raynor108();auto* weapon=c.unit_ground_weapon(u);check96(weapon,"Raynor weapon missing");
 const int ordinary=c.get_modified_weapon_cooldown(u,weapon);const auto speed=u->flingy_top_speed,health=u->hp;
 write108(u,0x115,3);check96(c.get_modified_weapon_cooldown(u,weapon)<ordinary&&u->flingy_top_speed==speed&&u->hp==health,"Raw stim failed cooldown or invented cast cost/cache refresh");
 c.update_unit_speed(u);check96(u->flingy_top_speed>speed,"Ordinary speed update ignored raw stim");write108(u,0x115,1);c.update_unit_status_timers(u);check96(!u->stim_timer&&u->flingy_top_speed==speed&&c.get_modified_weapon_cooldown(u,weapon)==ordinary,"Stim expiry failed speed/cooldown cleanup");
 c.st.game->tech_available[0][TechTypes::Stim_Packs]=true;c.action_select(0,u);check96(c.action_stim_pack(0)&&u->stim_timer&&u->hp==health-fp8::integer(10),"Native stim cast setup failed");write108(u,0x115,1);c.update_unit_status_timers(u);check96(!u->stim_timer&&u->flingy_top_speed==speed,"Edited active stim failed expiry");
 c.ensnare_unit(u);check96(u->flingy_top_speed<speed&&c.get_modified_weapon_cooldown(u,weapon)>ordinary,"Native ensnare cast setup failed");write108(u,0x116,1);c.update_unit_status_timers(u);check96(!u->ensnare_timer&&u->flingy_top_speed==speed&&!c.find_image(u,ImageTypes::IMAGEID_Ensnare_Overlay_Small,ImageTypes::IMAGEID_Ensnare_Overlay_Large),"Edited ensnare expiry failed speed/overlay cleanup");
 write108(u,0x116,9);check96(u->flingy_top_speed==speed&&c.get_modified_weapon_cooldown(u,weapon)>ordinary,"Raw ensnare cache/cooldown semantics differ");write108(u,0x116,0);
 c.lockdown_unit(u);c.stasis_unit(u);c.maelstrom_unit(u);write108(u,0x117,1);write108(u,0x119,2);write108(u,0x124,3);
 c.update_unit_status_timers(u);check96(!u->lockdown_timer&&u->stasis_timer==1&&u->maelstrom_timer==2&&c.unit_is_disabled(u)&&c.u_invincible(u),"First overlapping disable expiry unlocked unit");
 c.update_unit_status_timers(u);check96(!u->stasis_timer&&u->maelstrom_timer==1&&c.unit_is_disabled(u)&&!c.u_invincible(u),"Stasis expiry failed cleanup or ignored remaining maelstrom");
 c.update_unit_status_timers(u);check96(!c.unit_is_disabled(u)&&u->order_process_timer==15,"Final disable expiry failed native order resumption");
 c.stasis_unit(u);auto* overlay=c.find_image(u,ImageTypes::IMAGEID_Stasis_Field_Small,ImageTypes::IMAGEID_Stasis_Field_Large);write108(u,0x119,0);c.update_unit_status_timers(u);
 check96(c.u_invincible(u)&&c.find_image(u,ImageTypes::IMAGEID_Stasis_Field_Small,ImageTypes::IMAGEID_Stasis_Field_Large)==overlay,"Writing zero synthesized stasis expiry cleanup");c.remove_stasis(u);
 u->defensive_matrix_hp=fp8::integer(20);u->defensive_matrix_timer=168;c.create_defensive_matrix_image(u);write108(u,0x114,2);c.update_unit_status_timers(u);check96(u->defensive_matrix_hp==fp8::integer(20)&&u->defensive_matrix_timer==1,"Matrix ended before authored duration");
 c.update_unit_status_timers(u);check96(u->defensive_matrix_hp==0_fp8&&!c.find_image(u,ImageTypes::IMAGEID_Defensive_Matrix_Front_Small,ImageTypes::IMAGEID_Defensive_Matrix_Front_Large),"Matrix expiry retained absorption/overlay");
 auto* source=find89(UnitTypes::Terran_Marine,1);check96(source,"Irradiate source missing");c.irradiate_unit(u,source,1);write108(u,0x118,1);const auto irradiate_hp=u->hp;c.update_unit_status_timers(u);
 check96(u->hp<irradiate_hp&&!u->irradiate_timer&&!u->irradiated_by&&u->irradiate_owner==8&&!c.find_image(u,ImageTypes::IMAGEID_Irradiate_Small,ImageTypes::IMAGEID_Irradiate_Large),"Irradiate final tick failed damage/attribution/overlay cleanup");
 c.plague_unit(u);write108(u,0x11a,1);const auto plague_hp=u->hp;c.update_unit_status_timers(u);check96(u->hp<plague_hp&&!u->plague_timer&&!c.find_image(u,ImageTypes::IMAGEID_Plague_Overlay_Small,ImageTypes::IMAGEID_Plague_Overlay_Large),"Plague final tick failed damage/overlay cleanup");
 u->hp=1_fp8;write108(u,0x11a,1);c.update_unit_status_timers(u);check96(u->hp==1_fp8&&!c.unit_dying(u),"Plague bypassed nonlethal floor");u->hp=fp8::integer(100);
 bullet_t storm{};storm.sprite=u->sprite;storm.weapon_type=c.get_weapon_type(WeaponTypes::Psionic_Storm);storm.owner=1;storm.bullet_owner_unit=source;
 write108(u,0x11b,2);const auto storm_hp=u->hp;c.bullet_deal_splash_damage<false>(&storm);check96(u->hp==storm_hp,"Storm suppression ignored raw nonzero timer");c.update_unit_status_timers(u);c.bullet_deal_splash_damage<false>(&storm);check96(u->hp==storm_hp,"Storm suppression ended early");c.update_unit_status_timers(u);c.bullet_deal_splash_damage<false>(&storm);check96(u->hp<storm_hp&&u->storm_timer==1,"Expired storm timer failed actual damage reenable");
 // Main simulation cadence: no decrement until the unit's eighth status phase.
 write108(u,0x11b,0);write108(u,0x117,2);u->cycle_counter=0;
 for(int i=0;i<7;++i)tick108();check96(u->lockdown_timer==2&&c.unit_is_disabled(u),"Timer decremented before eighth engine frame");tick108();check96(u->lockdown_timer==1,"Eighth engine frame did not consume timer");for(int i=0;i<8;++i)tick108();check96(!u->lockdown_timer&&!c.unit_is_disabled(u),"Full engine expiry left unit disabled");
 auto* mover=c.create_initial_unit(c.get_unit_type(UnitTypes::Terran_Marine),xy(700,700),0);check96(mover,"Disabled movement fixture missing");const auto start=mover->position;
 c.set_unit_order(mover,c.get_order_type(Orders::Move),xy(1000,700));write108(mover,0x117,8);
 for(int i=0;i<32;++i)tick108();check96(mover->position==start&&mover->lockdown_timer,"Native Move order advanced while timer disabled unit");
 write108(mover,0x117,1);for(int i=0;i<80;++i)tick108();check96(!mover->lockdown_timer&&mover->position!=start,"Native Move order failed to resume after shortened timer expired");
}

static int recorded108(const std::string& map,unsigned profile,bool network,bool writes){
 open108(map,profile,network);std::vector<uint64_t> hashes;std::vector<std::array<unsigned,9>> states;std::array<bool,9> seen{};std::vector<uint8_t> saved,at_save;
 const auto initial_hp=raynor108()->hp;bool faster=false,disabled=false;int final_hp=0;
 for(int frame=0;frame<360;++frame){
  tick108();auto* u=raynor108();std::array<unsigned,9> timers{};for(unsigned i=0;i<9;++i){timers[i]=timer108(u,offsets108[i]);seen[i]=seen[i]||timers[i];}states.push_back(timers);hashes.push_back(sync89());
  faster=faster||g_campaign->get_modified_weapon_cooldown(u,g_campaign->unit_ground_weapon(u))<g_campaign->unit_ground_weapon(u)->cooldown;disabled=disabled||g_campaign->unit_is_disabled(u);
  if(frame==143){saved=network?net_save():save_game();at_save=world_bytes89();}final_hp=u->hp.raw_value;
 }
 for(unsigned i=0;i<9;++i)check96(seen[i]==writes,"Authored scenario did not exercise every timer/counterfactual");
 check96(faster==writes&&disabled==writes&&(final_hp<initial_hp.raw_value)==writes,"Authored timer writes did not change native cooldown/disable/damage behavior");
 for(auto n:states.back())check96(n==0,"Authored timers did not expire");for(int i=0;i<5;++i)check96(g_campaign->deaths[0][120+i]==1,"Authored stage trigger failed");
 const auto final=world_bytes89(),replay=native_replay::save();if(network)net_restore(saved);else restore_game(saved);compare_world89(at_save,"Authored timer save changed world");check96(sync89()==hashes[143],"Restored timer hash differs before continuation");
 while(g_ui->st.current_frame<360){int f=g_ui->st.current_frame;tick108();check96(sync89()==hashes[f],"Timer save continuation diverged");}compare_world89(final,"Timer save continuation final world differs");
 for(int viewer:{-1,0,1}){if(!network&&viewer==1)continue;open108(map,profile,network);native_replay::open(replay.data(),replay.size());native_replay::set_view(viewer);
  for(int frame=0;frame<360;++frame){tick108();auto* u=raynor108();if(sync89()!=hashes[frame])std::cerr<<"Replay divergence profile="<<profile<<" network="<<network<<" viewer="<<viewer<<" frame="<<frame<<" actualFrame="<<g_ui->st.current_frame<<"\n";check96(sync89()==hashes[frame],"Timer replay hash diverged by viewpoint");for(unsigned i=0;i<9;++i)check96(timer108(u,offsets108[i])==states[frame][i],"Timer replay byte state diverged");}
  compare_world89(final,"Timer replay final world differs");
 }
 return final_hp;
}
int main(int argc,char** argv){try{
 std::cout.setf(std::ios::unitbuf);check96(argc==3,"Usage native-eud-status108 CORE FIXTURE_DIR");core89(argv[1]);const auto folder=std::string(argv[2]);const auto control=folder+"/eud-status108-control.scx",positive=folder+"/eud-status108.scx";
 raw108(control);std::cout<<"raw/guards/hash PASS\n";consumers108(control);std::cout<<"native consumers PASS\n";
 for(unsigned profile:{1u,2u})for(bool network:{false,true}){auto without=recorded108(control,profile,network,false);auto with=recorded108(positive,profile,network,true);check96(with<without,"Omitted-write health counterfactual missing");std::cout<<"scenario profile="<<profile<<" network="<<network<<" PASS\n";}
 close_game();std::cout<<"RESULT {\"engineVersion\":"<<native_replay::ENGINE<<",\"checks\":"<<checks96<<",\"timerBytes\":9,\"byteValuesPerField\":256,\"realConsumers\":true,\"rawZeroNotCastCleanup\":true,\"saveContinuation\":true,\"timingProfiles\":2,\"singleAndMultiplayer\":true,\"recordedFrames\":2880,\"replayFrames\":7200,\"omittedWriteCounterfactual\":true}\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}}
