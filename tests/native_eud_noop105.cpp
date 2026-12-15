#define main noop105_retained_main
#include "native_ums_integration89.cpp"
#undef main
static unsigned checks105=0,saveFrames105=0,replayFrames105=0;
static void need105(bool b,const char* why){++checks105;need89(b,why);}
template<class List>static bool listed105(const List& list,const unit_t* u){for(const auto& n:list)if(&n==u)return true;return false;}
static void open105(const std::string& map,int viewer=0,unsigned timing=1){
 close_game();open_archive(3,map);int races[8]={1,1,1,1,1,1,1,1},controllers[8]={1,1,0,0,0,0,0,0};
 configured_init(640,480,viewer,races,controllers,0,true,false,true,nullptr,false,false,true,nullptr,nullptr,0,timing,24);
}
static void tick105(){if(g_ui->st.current_frame%4==0){std::array<std::vector<uint8_t>,8> commands;net_apply_all(commands);}net_step();}
static void fields105(const std::string& map){
 open105(map);auto& c=*g_campaign;c.eud95_initialize();auto* u=find89(UnitTypes::Terran_Ghost,0);need105(u,"Missing Ghost");
 const uint32_t p=c.eud95_unit_pointer(u);const auto index=u->index;
 c.eud95_write(p+8,0);c.kill_unit(u);
 need105(c.unit_dying(u)&&!c.unit_dead(u)&&u->order_state==0,"Kill did not retain pending Die");
 const uint32_t old84=c.eud95_read(p+0x84);const auto before=world_bytes89();const auto hash=sync89();
 for(uint32_t mask:{0u,~0u,0xffu,0xff00u,0x00ff0000u,0xff000000u})need105(c.eud95_write_unit_dword(p+8,0,mask),"Unchanged pending HP store rejected");
 need105(c.eud95_write_unit_dword(p+0x84,old84,0x00ff0000u),"Unchanged pending +84 byte rejected");
 compare_world89(before,"Unchanged pending stores changed native world");need105(sync89()==hash,"Unchanged pending stores changed hash");
 // Routed operations also update the VM's observable access counters. Check
 // their actual native state separately from the typed-store byte identity.
 for(uint32_t mask:{0u,~0u,0xffu,0xff00u,0x00ff0000u,0xff000000u})c.eud95_write(p+8,0,mask);
 need105(u->hp.raw_value==0&&c.unit_dying(u)&&u->order_state==0&&listed105(c.st.player_units[0],u)&&listed105(c.st.visible_units,u),"Unchanged store resurrected or advanced death");
 const auto routed=world_bytes89();need105(!c.eud95_write_unit_dword(p+8,0x80000000u,~0u),"Out-of-range pending HP mutation accepted");compare_world89(routed,"Rejected pending HP changed world");
 auto saved=net_save();for(int i=0;i<48;++i)tick105();const auto final=world_bytes89();
 need105(!listed105(c.st.player_units[0],c.st.units_container.try_get(index)),"No-op prevented ordinary death cleanup");
 net_restore(saved);need105(c.st.units_container.try_get(index)->order_state==0,"Saved pending phase changed");
 for(int i=0;i<48;++i){tick105();++saveFrames105;}compare_world89(final,"No-op pending save continuation differs");
 open105(map);auto& d=*g_campaign;d.eud95_initialize();u=find89(UnitTypes::Terran_Ghost,0);const auto q=d.eud95_unit_pointer(u);d.eud95_write(q+8,0);d.kill_unit(u);d.order_Die(u);
 need105(d.unit_dead(u)&&!listed105(d.st.player_units[0],u),"Cleanup did not detach unit");
 need105(listed105(d.st.dead_units,u),"Retained death animation missing from native dead list");
 const auto deadBefore=world_bytes89();const auto deadHash=sync89();
 for(uint32_t mask:{0u,~0u,0xffu,0xff00u,0x00ff0000u,0xff000000u})need105(d.eud95_write_unit_dword(q+8,0,mask),"Retained-death unchanged HP rejected");
 compare_world89(deadBefore,"Retained-death no-op changed native world");need105(sync89()==deadHash,"Retained-death no-op changed hash");
 need105(!d.eud95_write_unit_dword(q+8,1,~0u),"Retained-death changing HP write accepted");
 need105(!d.eud95_write_unit_dword(q+0xfc,0,~0u),"Unknown retained-death field accepted");
 auto deadSave=net_save();for(int i=0;i<48;++i)tick105();const auto deadFinal=world_bytes89();
 net_restore(deadSave);for(int i=0;i<48;++i){tick105();++saveFrames105;}compare_world89(deadFinal,"Retained-death save continuation differs");
 u=d.st.units_container.try_get((q-d.eud95_unit_base)/d.eud95_unit_stride);
 for(int i=0;i<240&&!listed105(d.st.units_container.free_list,u);++i)tick105();
 need105(listed105(d.st.units_container.free_list,u),"Dead unit was not recycled");
 need105(!d.eud95_write_unit_dword(q+8,0,~0u),"Free-slot unchanged HP store accepted");
 const auto absent=decltype(d.st.units_container)::index_for(d.st.units_container.size);
 need105(absent<1700&&!d.st.units_container.try_get(absent),"Fixture lacks an unallocated classic slot");
 need105(!d.eud95_write_unit_dword(d.eud95_unit_base+absent*d.eud95_unit_stride+8,0,~0u),"Unallocated unchanged HP accepted");
 std::cout<<"PASS pending/retained-death unchanged stores, zero/masked writes, unchanged world/hash, death cleanup/save, and changed/free/unknown rejection\n";
}
static void energy105(const std::string& map){
 open105(map);auto& c=*g_campaign;c.eud95_initialize();auto* u=find89(UnitTypes::Terran_Ghost,0);need105(u,"Missing energy Ghost");
 const uint32_t p=c.eud95_unit_pointer(u);const auto index=u->index;c.eud95_write(p+0xa0,0xc8000000u,0xffff0000u);c.kill_unit(u);c.order_Die(u);
 need105(c.unit_dead(u)&&listed105(c.st.dead_units,u)&&!listed105(c.st.player_units[0],u),"Energy case lacks retained dead record");
 for(unsigned field:{0x08u,0x20u,0x34u,0x4cu,0x54u,0x84u,0x90u,0x94u,0xdcu,0xe0u,0xe4u,0xe8u,0x110u,0x114u,0x118u}){
  uint32_t original=0;need105(c.eud95_read_unit_dword(p+field,original),"Retained readable field absent");uint32_t bits=0;
  for(int bit=31;bit>=0;--bit){
   const uint32_t amount=uint32_t(1)<<bit;auto value=c.eud95_read(p+field);if(value>=amount){c.eud95_write(p+field,value-amount);bits+=amount;}
   // The later retained-movement adapter admits the actual high byte at +94.
   // Its card/cloak neighbors stay immutable; all other fields in this loop
   // still use restoring shadows without changing their native values.
   const uint32_t expected=field==0x94u?((original-bits)&0xff000000u)|(original&0x00ffffffu):original;
   uint32_t actual=0;need105(c.eud95_read_unit_dword(p+field,actual)&&actual==expected&&c.unit_dead(u)&&listed105(c.st.dead_units,u)&&!listed105(c.st.player_units[0],u),"Restoring reader changed protected field or death lifecycle");
  }
  c.eud95_write(p+field,bits);uint32_t restored=0;
  need105(bits==original&&c.eud95_read_shadow.empty()&&c.eud95_read_unit_dword(p+field,restored)&&restored==original&&c.unit_dead(u)&&listed105(c.st.dead_units,u)&&!listed105(c.st.player_units[0],u),"Retained field reader did not restore native word and lifecycle");
 }
 const uint16_t unused=u->unused_0x08c105;c.eud95_write(p+0x8c,0xa55a,0xffffu);need105(u->unused_0x08c105==0xa55a&&c.eud95_read_shadow.empty(),"Restoring-read view hid admitted unused-WORD write");c.eud95_write(p+0x8c,unused,0xffffu);
 const auto originalOrder=c.eud95_read(p+0x4c);uint32_t orderBits=0;
 for(int bit=31;bit>=0;--bit){const uint32_t amount=uint32_t(1)<<bit;const auto value=c.eud95_read(p+0x4c);if(value>=amount){c.eud95_write(p+0x4c,value-amount);orderBits+=amount;}need105(c.unit_dead(u)&&u->order_state==1,"Retained owner/order reader changed native death phase");}
 c.eud95_write(p+0x4c,orderBits);need105(orderBits==originalOrder&&c.eud95_read_shadow.empty(),"Retained owner/order reader did not restore");
 need105(!c.eud95_write_unit_dword(p+0x4c,0,0xff0000u),"Actual retained order-state edit accepted");
 // An intentionally faulted pass cannot continue as a saveable frame: later
 // pass-finalization transactions (including current camera origin) stay open.
 // Restore a genuine pre-fault save after checking the rejected read shadow.
 auto beforeRejectedPass=net_save();const auto beforeRejectedWorld=world_bytes89();c.st.eud95.heads[7]=0;
 c.eud95_write(p+0x4c,0,0xff0000u);bool rejected=false;try{state_functions::execute_trigger_struct ets{};c.scenario_eud_triggers95(7,ets);}catch(const std::exception& e){rejected=std::string(e.what()).find("persistent write to read-only data")!=std::string::npos;}
 need105(rejected&&c.unit_dead(u),"Persistent retained order-state shadow survived trigger pass");c.eud95_write(p+0x4c,originalOrder);
 need105(c.eud95_read_shadow.empty(),"Rejected owner/order reader did not restore");
 bool saveRejected=false;try{net_save();}catch(const std::exception& e){saveRejected=std::string(e.what()).find("incomplete EUD current-origin transaction")!=std::string::npos;}
 need105(saveRejected,"Faulted trigger pass was incorrectly saveable after shadow repair");
 // net_restore keeps the campaign object but replaces its state/pool storage.
 net_restore(beforeRejectedPass);compare_world89(beforeRejectedWorld,"Pre-fault save did not restore complete native world");u=c.st.units_container.try_get(index);need105(u&&c.unit_dead(u)&&listed105(c.st.dead_units,u),"Pre-fault restore lost retained unit");
 uint32_t word=0;need105(c.eud95_read_unit_dword(p+0xa0,word)&&word==0xc80000e4u,"Energy/queue field layout differs");
 const auto oldHash=sync89();u->energy.raw_value^=1;need105(sync89()!=oldHash,"Retained energy missing from synchronization hash");u->energy.raw_value^=1;need105(sync89()==oldHash,"Retained energy hash did not restore");
 for(uint32_t mask:{0xffff0000u,0xff000000u,0x00ff0000u,0u}){
  uint32_t expected=(word&~mask)|(0x76540000u&mask);need105(c.eud95_write_unit_dword(p+0xa0,0x76540000u,mask),"Retained energy masked write rejected");
  need105(c.eud95_read_unit_dword(p+0xa0,word)&&word==expected,"Retained energy mask clobbered neighbor");
  need105(c.unit_dead(u)&&listed105(c.st.dead_units,u)&&!listed105(c.st.player_units[0],u),"Energy write changed death lifecycle");
 }
 need105(!c.eud95_write_unit_dword(p+0xa0,0,0xffffu),"Retained energy path changed build queue");
 c.eud95_write(p+0xa0,0xc8000000u,0xffff0000u);const auto original=c.eud95_read(p+0xa0);uint32_t accumulated=0;
 for(int bit=31;bit>=0;--bit){const uint32_t amount=uint32_t(1)<<bit;auto value=c.eud95_read(p+0xa0);if(value>=amount){c.eud95_write(p+0xa0,value-amount);accumulated+=amount;}}
 need105(accumulated==original&&c.eud95_read(p+0xa0)==0,"Retained energy reader lost bits");c.eud95_write(p+0xa0,accumulated);
 need105(c.eud95_read_shadow.empty()&&u->energy.raw_value==0xc800,"Retained energy reader did not restore actual WORD");
 c.eud95_write(p+0xa0,0x12340000u,0xffff0000u);auto saved=net_save();const auto atSave=world_bytes89();net_restore(saved);compare_world89(atSave,"Retained energy save roundtrip differs");
 for(int f=0;f<80;++f)tick105();const auto final=world_bytes89();u=c.st.units_container.try_get(index);need105(listed105(c.st.units_container.free_list,u),"Energy edit prevented native recycling");
 need105(!c.eud95_write_unit_dword(p+0xa0,0x56780000u,0xffff0000u),"Retained energy route admitted free slot");
 net_restore(saved);for(int f=0;f<80;++f){tick105();++saveFrames105;}compare_world89(final,"Retained energy save continuation differs");
 bool reused=false;for(int attempt=0;attempt<3;++attempt){auto* next=c.create_unit(UnitTypes::Terran_Ghost,xy(256+attempt*48,256),0);need105(next,"Ghost slot reuse failed");if(next->index==index){reused=true;need105(next->energy==c.unit_max_energy(next)/4,"Recycled unit retained authored death energy");break;}}
 need105(reused,"Retained energy slot was not reused");std::cout<<"PASS retained-death owner/order restoring reader, energy masks/reader, native field/hash/save, recycling and reuse reset\n";
}
static void authored105(const std::string& map,int viewer,unsigned timing,bool energy=false){
 open105(map,viewer,timing);std::vector<uint64_t> hashes;std::vector<uint8_t> saved;
 for(int f=0;f<96;++f){tick105();hashes.push_back(sync89());if(f==3)saved=net_save();if(energy&&f==9){auto* u=g_ui->st.units_container.try_get(0);need105(u&&g_ui->unit_dead(u)&&u->energy.raw_value==0x1234,"Authored retained energy did not reach the native field");}}
 const auto final=world_bytes89(),replay=native_replay::save();
 auto marker=g_ui->st.eud95.scratch.find(0x58f524);need105(marker!=g_ui->st.eud95.scratch.end()&&marker->second==106,"Authored pending and retained-death actions did not finish");
 need105(!find89(UnitTypes::Terran_Ghost,0),"Authored no-op resurrected Ghost");
 net_restore(saved);
 while(g_ui->st.current_frame<96){tick105();++saveFrames105;}compare_world89(final,"Authored save continuation differs");
 native_replay::open(replay.data(),replay.size());for(auto expected:hashes){native_step();++replayFrames105;need105(sync89()==expected,"Authored exact replay differs");}
 compare_world89(final,"Authored final replay world differs");
 std::cout<<"PASS authored no-op/energy="<<energy<<" replay/save viewer="<<viewer<<" timing="<<timing<<"\n";
}
static int probe105(const std::string& map,unsigned timing){
 try{close_game();open_archive(3,map);auto chk=read_asset(3,"staredit/scenario.chk");auto owners=owner_bytes89(chk,"OWNR"),side=owner_bytes89(chk,"SIDE");int races[8]{},controllers[8]{},viewer=-1;
  for(int p=0;p<8;p++){races[p]=side[p]<3?side[p]:1;if(owners[p]==6||owners[p]==2){controllers[p]=1;if(viewer<0)viewer=p;}else if(owners[p]==5||owners[p]==1)controllers[p]=2;}
  need105(viewer>=0,"Missing authored human");configured_init(640,480,viewer,races,controllers,0,true,false,true,nullptr,false,false,true,nullptr,nullptr,viewer,timing,24);
  for(int f=0;f<600&&!g_ui->outcome;++f)tick105();
  std::cout<<"PROBE {\"frames\":"<<g_ui->st.current_frame<<",\"outcome\":"<<g_ui->outcome<<",\"fullPlaythrough\":false}\n";return 0;
 }catch(const std::exception& e){
  if(g_ui&&g_campaign){const std::string message=e.what();const auto marker=message.find(" at 0x");if(marker!=std::string::npos){uint32_t at=uint32_t(std::stoul(message.substr(marker+4),nullptr,16));if(at>=0x59cca8u&&at<0x6283e8u){auto* u=g_ui->st.units_container.try_get((at-0x59cca8u)/336u);if(u){bool world=listed105(g_ui->st.visible_units,u)||listed105(g_ui->st.hidden_units,u)||listed105(g_ui->st.map_revealer_units,u);bool player=u->owner<12&&listed105(g_ui->st.player_units[u->owner],u);std::cout<<"UNIT index="<<u->index<<" hp="<<u->hp.raw_value<<" order="<<(u->order_type?int(u->order_type->id):-1)<<" state="<<int(u->order_state)<<" sprite="<<(u->sprite!=nullptr)<<" world="<<world<<" player="<<player<<" deadList="<<listed105(g_ui->st.dead_units,u)<<" free="<<listed105(g_ui->st.units_container.free_list,u)<<"\n";}}}}
  if(g_ui&&g_campaign)if(const auto* node=g_campaign->eud95_blob(g_ui->st.eud95.current,2408))for(unsigned i=0;i<64;++i){const auto* a=node+328+i*32;if(a[26]!=45)continue;const uint32_t at=g_campaign->eud95_address(g_campaign->eud95_le(a+16),a[24]|uint32_t(a[25])<<8,g_ui->st.eud95.owner);if(at<0x59cca8u||at>=0x6283e8u)continue;uint32_t old=0;if(!g_campaign->eud95_read_unit_dword(at,old))continue;const uint32_t amount=g_campaign->eud95_le(a+20),mask=(a[30]==0x53&&a[31]==0x43)?g_campaign->eud95_le(a):~0u;std::cout<<"ACTION index="<<i<<" address="<<std::hex<<at<<" old="<<old<<" op="<<unsigned(a[27])<<" amount="<<amount<<" mask="<<mask<<std::dec<<"\n";}
  if(g_campaign)for(const auto& entry:g_campaign->eud95_read_shadow)std::cout<<"SHADOW address="<<std::hex<<entry.first<<" original="<<entry.second.first<<" next="<<entry.second.second<<std::dec<<"\n";
  std::cout<<"BOUNDARY {\"frames\":"<<(g_ui?g_ui->st.current_frame:0)<<",\"error\":"<<json89(e.what())<<"}\n";return 3;
 }
}
int main(int argc,char** argv){try{
 std::cout<<std::unitbuf;need105(argc>=3,"Usage native-eud-noop105 DATA FIXTURES [probe TIMING]");core89(argv[1]);
 if(argc>3&&std::string(argv[3])=="probe")return probe105(argv[2],argc>4?std::atoi(argv[4]):1);
 const std::string dir=argv[2];fields105(dir+"/eud105-noop-inert.scx");energy105(dir+"/eud105-noop-inert.scx");for(unsigned timing:{1u,2u})for(int viewer:{0,1}){authored105(dir+"/eud105-noop-authored.scx",viewer,timing);authored105(dir+"/eud105-noop-energy.scx",viewer,timing,true);}
 std::cout<<"RESULT {\"passed\":true,\"engineVersion\":"<<native_replay::ENGINE<<",\"checks\":"<<checks105<<",\"saveFrames\":"<<saveFrames105<<",\"replayFrames\":"<<replayFrames105<<"}\n";return 0;
 }catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<"\n";return 1;}}
