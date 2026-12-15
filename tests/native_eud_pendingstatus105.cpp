#define main pendingstatus105_retained_main
#include "native_ums_integration89.cpp"
#undef main
static_assert(native_replay::ENGINE==105,"Pending status evidence requires ENGINE105");
static unsigned checks105=0,saveFrames105=0,replayFrames105=0;
static void need105(bool b,const char* why){++checks105;need89(b,why);}
template<class List>static bool listed105(const List& list,const unit_t* u){for(const auto& n:list)if(&n==u)return true;return false;}
static void open105(const std::string& map,int viewer=0,unsigned timing=1){
 close_game();open_archive(3,map);int races[8]={1,1,1,1,1,1,1,1},controllers[8]={1,1,0,0,0,0,0,0};
 configured_init(640,480,viewer,races,controllers,0,true,false,true,nullptr,false,false,true,nullptr,nullptr,0,timing,24);
}
static void tick105(){if(g_ui->st.current_frame%4==0){std::array<std::vector<uint8_t>,8> commands;net_apply_all(commands);}net_step();}
static void fields105(const std::string& map){
 open105(map);auto& c=*g_campaign;c.eud95_initialize();auto* u=find89(UnitTypes::Terran_Ghost,0);auto* target=find89(UnitTypes::Terran_SCV,1);need105(u&&target,"Missing collision units");
 const uint32_t p=c.eud95_unit_pointer(u);const auto index=u->index;
 c.eud95_write(p+8,0);c.kill_unit(u);
 need105(c.unit_dying(u)&&!c.unit_dead(u)&&u->order_state==0,"Kill did not retain pending Die");
 need105(listed105(c.st.visible_units,u)&&listed105(c.st.player_units[0],u),"Pending unit detached before cleanup");
 need105(c.unit_can_collide_with(u,target)&&!c.u_gathering(u),"Initial collision predicate not active");
 const uint32_t old=c.eud95_read(p+0xdc);const auto hash=sync89();
 for(uint32_t mask:{0x800000u,0xff0000u,0xffffffffu}){
  need105(c.eud95_write_unit_dword(p+0xdc,old|0x800000u,mask),"Pending gathering bit write rejected");
  need105(c.eud95_read(p+0xdc)==(old|0x800000u)&&c.u_gathering(u),"Pending raw status mismatch");
  need105(!c.unit_can_collide_with(u,target),"Real collision predicate ignored pending gathering bit");
  need105(sync89()!=hash,"Pending collision flag missing from hash");
  need105(!target->worker.is_gathering&&target->worker.gather_target==nullptr,"Raw collision flag synthesized a gather operation");
  need105(c.eud95_write_unit_dword(p+0xdc,old,mask),"Pending gathering clear rejected");
  need105(c.unit_can_collide_with(u,target),"Cleared collision flag did not restore predicate");
 }
 // Read instrumentation changes VM counters; verify typed writes separately.
 const auto baseWorld=world_bytes89();const auto baseHash=sync89();
 need105(c.eud95_write_unit_dword(p+0xdc,old^0x800000u,~0u),"Set collision flag rejected");
 need105(c.eud95_write_unit_dword(p+0xdc,old,~0u),"Restore collision flag rejected");
 compare_world89(baseWorld,"Restored collision flag changed other native fields");need105(sync89()==baseHash,"Restored collision flag changed hash");
 for(uint32_t bit:{1u,4u,0x100u,0x200u,0x800u,0x8000u,0x10000u,0x20000u,0x40000u,0x80000u,0x100000u,0x200000u,0x400000u,0x1000000u,0x4000000u,0x8000000u,0x80000000u}){
  need105(!c.eud95_write_unit_dword(p+0xdc,old^bit,bit),"Unverified pending status bit admitted");compare_world89(baseWorld,"Rejected status bit partially changed world");
 }
 need105(!c.eud95_write_unit_dword(p+8,0x80000000u,~0u),"Invalid pending HP range admitted");compare_world89(baseWorld,"Rejected pending HP changed world");
 c.eud95_write(p+8,0x4dd6600u);need105(u->hp.raw_value==0x4dd6600u&&c.unit_dying(u)&&u->order_state==0,"Raw HP write canceled pending death");
 c.eud95_write(p+0xdc,~0u,0x800000u);
 need105(c.u_gathering(u)&&c.unit_dying(u)&&u->order_state==0&&listed105(c.st.player_units[0],u),"Routed gathering flag advanced death");
 auto saved=net_save();for(int i=0;i<48;++i)tick105();const auto final=world_bytes89();
 need105(!listed105(c.st.player_units[0],c.st.units_container.try_get(index)),"Gathering bit prevented death cleanup");
 net_restore(saved);u=c.st.units_container.try_get(index);need105(c.u_gathering(u)&&u->hp.raw_value==0x4dd6600u&&u->order_state==0,"Saved pending HP/status changed");
 for(int i=0;i<48;++i){tick105();++saveFrames105;}compare_world89(final,"Pending status save continuation differs");
 open105(map);auto& d=*g_campaign;u=find89(UnitTypes::Terran_Ghost,0);const auto q=d.eud95_unit_pointer(u);d.eud95_write(q+8,0);d.kill_unit(u);d.order_Die(u);
 need105(d.unit_dead(u)&&!listed105(d.st.player_units[0],u),"Cleanup did not detach unit");
 need105(!d.eud95_write_unit_dword(q+0xdc,~0u,0x800000u),"Detached status write accepted");
 for(int i=0;i<240&&!listed105(d.st.units_container.free_list,u);++i)tick105();
 need105(listed105(d.st.units_container.free_list,u),"Dead unit not recycled");
 need105(!d.eud95_write_unit_dword(q+0xdc,~0u,0x800000u),"Free-slot status write accepted");
 std::cout<<"PASS pending raw gathering flag, real collision consumer, masked set/clear, other-bit rejection, hash/save, ordinary cleanup and detached/free guards\n";
}
static void wireframe105(const std::string& map){
 open105(map);auto& c=*g_campaign;c.eud95_initialize();need105(g_ui->load_wire_grp(),"Wireframe originals missing");
 auto* u=c.create_initial_unit(c.get_unit_type(UnitTypes::Protoss_Zealot),{800,800},0);need105(u,"Missing wireframe unit");
 const auto address=c.eud95_unit_pointer(u)+0xe0;u->hp=fp8::from_raw(u->unit_type->hitpoints.raw_value*7/10);
 g_ui->current_selection.clear();g_ui->current_selection.push_back(g_ui->get_unit_id(u));
 need105(c.eud95_write_unit_dword(address,0,0xff00),"Live randomizer reset rejected");auto wireKey=std::string(g_ui->wires());
 need105(c.eud95_write_unit_dword(address,0x100,0xff00),"Live randomizer set rejected");need105(wireKey!=g_ui->wires(),"Randomizer did not invalidate wireframe redraw key");
 c.kill_unit(u);need105(c.unit_dying(u)&&u->order_state==0,"Wireframe unit not pending Die");
 const auto old=c.eud95_read(address);std::vector<std::vector<uint8_t>> pixels;
 for(unsigned byte=0;byte<4;++byte){
  const auto hash=sync89();const auto oldByte=u->wireframe_randomizer;
  need105(c.eud95_write_unit_dword(address,byte<<8,0xff00),"Pending randomizer byte rejected");
  need105(u->wireframe_randomizer==int(byte),"Randomizer not stored in native unit");
  if(oldByte!=int(byte))need105(sync89()!=hash,"Randomizer missing from canonical hash");
  const auto* image=g_ui->render_wireframe_unit(u,g_ui->wire_big_grp,64);need105(image,"Pending original wireframe failed rendering");pixels.emplace_back(image,image+64*64*4);
 }
 need105(pixels[0]!=pixels[1]&&pixels[1]!=pixels[2],"Real wireframe pixels ignored randomizer byte");
 for(unsigned byte=0;byte<256;++byte){need105(c.eud95_write_unit_dword(address,byte<<8,0xff00),"Valid randomizer byte rejected");need105(u->wireframe_randomizer==int(byte),"Randomizer byte truncated");}
 for(uint32_t mask:{0xffu,0xff0000u,0xff000000u}){
  const auto value=c.eud95_read(address);const auto before=world_bytes89();
  need105(!c.eud95_write_unit_dword(address,value^mask,mask),"Adjacent pending field admitted");compare_world89(before,"Rejected adjacent field partially mutated native world");
 }
 need105((c.eud95_read(address)&~0xff00u)==(old&~0xff00u),"Randomizer overwrote adjacent bytes");
 const auto index=u->index;auto saved=net_save();const auto stored=u->wireframe_randomizer;for(int i=0;i<48;++i)tick105();const auto final=world_bytes89();net_restore(saved);
 u=c.st.units_container.try_get(index);need105(u->wireframe_randomizer==stored&&u->order_state==0,"Pending randomizer save lost byte");
 for(int i=0;i<48;++i){tick105();++saveFrames105;}compare_world89(final,"Pending randomizer save continuation differs");
 std::cout<<"PASS all256 pending wireframe bytes, actual original pixels, redraw key, hash/save, adjacent-field guards\n";
}
static void retained105(const std::string& map){
 open105(map);auto& c=*g_campaign;c.eud95_initialize();auto* u=find89(UnitTypes::Terran_Ghost,0);need105(u,"Missing retained-state Ghost");const auto p=c.eud95_unit_pointer(u);
 c.kill_unit(u);need105(c.eud95_write_unit_dword(p+8,0x4dd6600u,~0u),"Pending retained HP store failed");need105(c.eud95_write_unit_dword(p+0xdc,~0u,0x800000u),"Pending retained status store failed");need105(c.eud95_write_unit_dword(p+0xe0,0x1700,0xff00),"Pending retained wireframe store failed");
 c.order_Die(u);need105(c.unit_dead(u)&&listed105(c.st.dead_units,u)&&!listed105(c.st.player_units[0],u),"Native death did not retain allocated record");
 need105(u->hp.raw_value==0x4dd6600u&&c.u_gathering(u)&&u->wireframe_randomizer==0x17,"Native cleanup discarded retained scalar values");
 uint32_t hp=0,status=0,wire=0;need105(c.eud95_read_unit_dword(p+8,hp)&&hp==0x4dd6600u,"Retained HP not mapped");need105(c.eud95_read_unit_dword(p+0xdc,status)&&(status&0x800000u),"Retained collision flag not mapped");need105(c.eud95_read_unit_dword(p+0xe0,wire)&&((wire>>8)&255)==0x17,"Retained wireframe byte not mapped");
 const auto hash=sync89();const auto before=world_bytes89();
 // Deliberate peer-state corruption is reverted immediately. It checks each
 // retained field's checksum contribution without admitting a dead EUD store.
 u->hp.raw_value^=256;need105(sync89()!=hash,"Retained HP missing from hash");u->hp.raw_value^=256;
 u->status_flags^=0x800000;need105(sync89()!=hash,"Retained status missing from hash");u->status_flags^=0x800000;
 u->wireframe_randomizer^=1;need105(sync89()!=hash,"Retained wireframe missing from hash");u->wireframe_randomizer^=1;
 compare_world89(before,"Reverted retained-field checksum probes changed world");need105(sync89()==hash,"Reverted retained-field checksum differs");
 for(auto edit:{std::make_pair(p+8,hp^256u),std::make_pair(p+0xdc,status^0x800000u),std::make_pair(p+0xe0,wire^0x100u)})need105(!c.eud95_write_unit_dword(edit.first,edit.second,~0u),"Actual retained death-field mutation admitted");
 compare_world89(before,"Rejected retained mutation changed world");auto saved=net_save();for(int i=0;i<48;++i)tick105();const auto final=world_bytes89();net_restore(saved);compare_world89(before,"Retained scalar save/load changed state");need105(sync89()==hash,"Retained scalar save/load changed hash");
 for(int i=0;i<48;++i){tick105();++saveFrames105;}compare_world89(final,"Retained scalar saved cleanup continuation differs");
 std::cout<<"PASS allocated death-record mapped scalars, exact per-field hash coverage, real-write rejection and native saved cleanup\n";
}
static std::vector<uint64_t> authored105(const std::string& map,int viewer,unsigned timing){
 open105(map,viewer,timing);std::vector<uint64_t> hashes;std::vector<uint8_t> saved;bool pending=false;const auto index=find89(UnitTypes::Terran_Ghost,0)->index;
 for(int f=0;f<96;++f){tick105();hashes.push_back(sync89());auto* u=g_ui->st.units_container.try_get(index);if(u&&u->order_state==0&&g_campaign->unit_dying(u)&&g_campaign->u_gathering(u)){pending=true;need105(u->wireframe_randomizer==1,"Authored wireframe byte missing");if(saved.empty())saved=net_save();}}
 need105(pending&&!saved.empty(),"Authored flag never reached pending death phase");const auto marker=g_ui->st.eud95.scratch.find(0x58f524);need105(marker!=g_ui->st.eud95.scratch.end()&&marker->second==105,"Authored flag actions did not finish");need105(!find89(UnitTypes::Terran_Ghost,0),"Authored status flag resurrected Ghost");
 const auto final=world_bytes89(),replay=native_replay::save();net_restore(saved);
 while(g_ui->st.current_frame<96){tick105();++saveFrames105;}compare_world89(final,"Authored status save continuation differs");
 native_replay::open(replay.data(),replay.size());for(auto expected:hashes){native_step();++replayFrames105;need105(sync89()==expected,"Authored status exact replay differs");}
 compare_world89(final,"Authored status replay final differs");
 std::cout<<"PASS authored status replay/save viewer="<<viewer<<" timing="<<timing<<"\n";return hashes;
}
static std::vector<uint8_t> pointer105(unsigned event,unsigned x,unsigned y){a_vector<uint8_t> out;bw_cmd cmd(out);cmd.eud_pointer105(event,{int(x),int(y)});return {out.begin(),out.end()};}
static int original105(const std::string& map,unsigned timing){
 close_game();open_archive(3,map);auto chk=read_asset(3,"staredit/scenario.chk");auto owners=owner_bytes89(chk,"OWNR"),side=owner_bytes89(chk,"SIDE");int races[8]{},controllers[8]{},viewer=-1;
 for(int p=0;p<8;p++){races[p]=side[p]<3?side[p]:1;if(owners[p]==6||owners[p]==2){controllers[p]=1;if(viewer<0)viewer=p;}else if(owners[p]==5||owners[p]==1)controllers[p]=2;}
 configured_init(640,480,viewer,races,controllers,2,true,false,true,nullptr,false,false,true,nullptr,nullptr,viewer,timing,24);
 try{for(int f=0;f<1200&&!g_ui->outcome;f+=4){std::array<std::vector<uint8_t>,8> cmds;if(f%128==64)cmds[viewer]=pointer105(3,320,200);else if(f%128==112)cmds[viewer]=pointer105(4,320,200);net_apply_all(cmds);for(int step=0;step<4;++step)net_step();}}
 catch(const std::exception& e){
  try{const std::string message=e.what();const auto pos=message.find(" at 0x");const uint32_t address=pos==std::string::npos?0:uint32_t(std::stoul(message.substr(pos+4),nullptr,16));
    std::cout<<"FAULT address="<<std::hex<<address<<" cp="<<g_ui->st.eud95.cp<<" owner="<<g_ui->st.eud95.owner<<std::dec<<"\n";
    if(message.find("order_DroneBuild")!=std::string::npos)for(int player=0;player<12;player++)for(const auto& record:g_ui->st.player_units[player])if(record.order_type&&record.order_type->id==Orders::DroneBuild)std::cout<<"FAULT_ORDER index="<<record.index<<" owner="<<int(record.owner)<<" type="<<int(record.unit_type->id)<<" state="<<int(record.order_state)<<" queue="<<record.build_queue.size()<<" hp="<<record.hp.raw_value<<" target="<<record.order_target.pos.x<<","<<record.order_target.pos.y<<" sprite="<<bool(record.sprite)<<"\n";

    try{const auto old=g_campaign->eud95_read(address);std::cout<<"FAULT_WORD before="<<std::hex<<old<<std::dec<<"\n";}catch(const std::exception&){}
    const auto* node=g_campaign->eud95_blob(g_ui->st.eud95.current,2408);if(node)for(unsigned i=0;i<64;i++){const auto* a=node+328+i*32;
      const auto at=g_campaign->eud95_address(int(g_campaign->eud95_le(a+16)),unsigned(a[24]|unsigned(a[25])<<8),g_ui->st.eud95.owner);
      if(a[26]==45&&at==address)std::cout<<"FAULT_ACTION index="<<i<<" modifier="<<unsigned(a[27])<<" value="<<std::hex<<g_campaign->eud95_le(a+20)<<" mask="<<g_campaign->eud95_le(a)<<std::dec<<"\n";}
    if(address>=0x59cca8&&address<0x59cca8+1700*336){const auto index=(address-0x59cca8)/336,offset=(address-0x59cca8)%336;const auto* u=g_ui->st.units_container.try_get(index);std::cout<<"FAULT_UNIT index="<<index<<" offset="<<std::hex<<offset<<std::dec<<" order="<<(u&&u->order_type?int(u->order_type->id):-1)<<" orderState="<<(u?int(u->order_state):-1)<<" sprite="<<bool(u&&u->sprite)<<" type="<<(u&&u->unit_type?int(u->unit_type->id):-1)<<"\n";}
  }catch(const std::exception&){}
  std::cout<<"BOUNDARY {\"frame\":"<<g_ui->st.current_frame<<",\"timingProfile\":"<<timing<<",\"trigger\":"<<g_ui->st.eud95.current<<",\"message\":"<<json89(e.what())<<"}\n";return 3;}
 std::cout<<"PROBE {\"frames\":"<<g_ui->st.current_frame<<",\"outcome\":"<<g_ui->outcome<<",\"timingProfile\":"<<timing<<",\"fullPlaythrough\":false}\n";return 0;
}
int main(int argc,char** argv){try{
 std::cout<<std::unitbuf;need105(argc>=3,"Usage native-eud-pendingstatus105 DATA FIXTURES");core89(argv[1]);if(argc>=4&&std::string(argv[3])=="probe")return original105(argv[2],argc>=5?std::stoul(argv[4]):2);
 const std::string dir=argv[2];fields105(dir+"/eud105-pendingstatus-inert.scx");wireframe105(dir+"/eud105-pendingstatus-inert.scx");retained105(dir+"/eud105-pendingstatus-inert.scx");for(unsigned timing:{1u,2u}){auto a=authored105(dir+"/eud105-pendingstatus-authored.scx",0,timing),b=authored105(dir+"/eud105-pendingstatus-authored.scx",1,timing);need105(a==b,"Viewpoint changed pending status simulation");}
 std::cout<<"RESULT {\"passed\":true,\"engineVersion\":"<<native_replay::ENGINE<<",\"checks\":"<<checks105<<",\"saveFrames\":"<<saveFrames105<<",\"replayFrames\":"<<replayFrames105<<"}\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<"\n";return 1;}}
