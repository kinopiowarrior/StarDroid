#define EUD_ISCRIPT99_NO_MAIN
#include "native_eud_iscript99.cpp"
#undef EUD_ISCRIPT99_NO_MAIN

static unsigned frames101=0,replays101=0;
static void open_dying101(const std::string& map,int viewer=0) {
 close_game();open_archive(3,map);
 int races[8]={1,1,1,1,1,1,1,1},controllers[8]={1,1,0,0,0,0,0,0};
 configured_init(640,480,viewer,races,controllers,0,true,false,true,nullptr,false,false,true,nullptr,nullptr,0,1,24);
}
template<class List>static bool listed101(const List& list,const unit_t* u){for(const auto& n:list)if(&n==u)return true;return false;}
static void census101(campaign_ui& c,unit_t* u,bool active){
 check96(listed101(c.st.player_units[u->owner],u)==active,"Player-list membership differs from lifecycle phase");
 check96((listed101(c.st.visible_units,u)||listed101(c.st.hidden_units,u)||listed101(c.st.map_revealer_units,u))==active,
  "World-list membership differs from lifecycle phase");
 check96(listed101(c.st.dead_units,u)!=active,"Dead-list membership differs from lifecycle phase");
}
static void fields101(const std::string& map) {
 unit_t fresh;
 check96(!fresh.secondary_order_type&&!fresh.secondary_order_position101&&!fresh.secondary_order_state&&!fresh.current_build_unit,
  "Fresh unit construction did not zero dormant secondary fields");
 open_dying101(map);auto& c=*g_campaign;c.eud95_initialize();auto* u=find89(UnitTypes::Terran_Ghost,0);
 bool freeZero=true;for(const auto& slot:c.st.units_container.free_list)
  freeZero=freeZero&&!slot.secondary_order_type&&!slot.secondary_order_position101&&!slot.secondary_order_state&&!slot.current_build_unit;
 check96(freeZero,"Fresh free slots did not zero dormant secondary fields");
 auto* scv=find89(UnitTypes::Terran_SCV,1);check96(u&&scv,"Missing lifecycle fixture units");
 const auto uid=c.get_unit_id(u);const uint32_t p=c.eud95_unit_pointer(u),scvp=c.eud95_unit_pointer(scv);
 check96(c.eud95_read(scvp+0xe8)==0,"Secondary-order position did not initialize to zero");
 const auto hash0=sync89();scv->secondary_order_position101=0x12345678;
 check96(sync89()!=hash0,"Secondary-order position missing from synchronization hash");
 c.eud95_write(scvp+0xe8,0xab000000,0xff000000);check96(c.eud95_read(scvp+0xe8)==0xab345678,"Secondary-order masked write clobbered neighbors");
 auto save=net_save();auto world=world_bytes89();auto hash=sync89();c.eud95_write(scvp+0xe8,0);net_restore(save);
 compare_world89(world,"Secondary-order save roundtrip differs");check96(sync89()==hash,"Secondary-order saved hash differs");
 u=c.get_unit(uid);scv=c.eud95_unit_from_pointer(scvp);
 check96(c.eud95_read(scvp+0xe8)==0xab345678,"Secondary-order field did not survive restore");
 auto& game=const_cast<game_state&>(c.game_st);game.eud_enabled95=false;auto copy=copy_state(c.st);game.eud_enabled95=true;
 check96(copy.units_container.try_get(scv->index)->secondary_order_position101==0xab345678,"Secondary-order ordinary copy lost field");
 c.set_secondary_order(scv,scv->secondary_order_type);check96(c.eud95_read(scvp+0xe8)==0xab345678,"Identical secondary order unexpectedly reset data");
 c.set_secondary_order(scv,c.get_order_type(Orders::Cloak));check96(c.eud95_read(scvp+0xe8)==0,"Changed secondary order did not reset both WORDs");
 c.set_secondary_order(scv,c.get_order_type(Orders::Nothing));
 c.eud95_write(p+0xe8,0x87654321);
 c.eud95_write(p+0xe0,0x5a0000,0xff0000);
 check96(u->secondary_order_state==0x5a,"Live secondary-order state mask did not write the native byte");
 // The current-build pointer is native state, not a newly admitted raw write.
 // A Nothing secondary order must retain it exactly through conditional reset.
 u->current_build_unit=scv;
 c.kill_unit(u);check96(c.unit_dying(u)&&!c.unit_dead(u),"Kill did not retain pending-Die phase");census101(c,u,true);
 const auto count=c.st.unit_counts[0][UnitTypes::Terran_Ghost];
 c.eud95_write(p+0xa0,0xc8000000,0xffff0000);check96(u->energy.raw_value==0xc800,"Pending-Die energy scalar not written");
 const uint32_t original=c.eud95_read(p+0xa0);uint32_t accum=0;
 for(int bit=31;bit>=0;--bit){const auto mask=uint32_t(1)<<bit;if(c.eud95_read(p+0xa0)>=mask){c.eud95_write(p+0xa0,c.eud95_read(p+0xa0)-mask);accum+=mask;}}
 check96(accum==original&&c.eud95_read(p+0xa0)==0,"Mixed energy reader did not extract complete DWORD");
 c.eud95_write(p+0xa0,accum);check96(c.eud95_read_shadow.empty()&&c.eud95_read(p+0xa0)==original,"Mixed energy reader did not restore queue/energy");
 c.eud95_write(p+0xa0,original+0x01900000);check96(u->energy.raw_value==0xc990,"Real post-reader pending energy edit lost");
 save=net_save();world=world_bytes89();hash=sync89();net_restore(save);compare_world89(world,"Pending-death save differs");check96(sync89()==hash,"Pending-death hash differs");
 u=c.get_unit(uid);census101(c,u,true);
 const uint32_t order=c.eud95_read(p+0x4c);c.eud95_write(p+0x4c,3<<8,0xff00);
 check96(!c.unit_dying(u)&&u->order_type->id==Orders::PlayerGuard,"Raw order replacement did not cancel pending Die");
 check96(c.u_order_not_interruptible(u),"Raw order replacement incorrectly normalized a separate status bit");
 check96(c.st.unit_counts[0][UnitTypes::Terran_Ghost]==count,"Pending order edit changed census");census101(c,u,true);
 check96(c.eud95_read_shadow.empty(),"Real pending order edit was hidden in read shadow");
 c.kill_unit(u);c.eud95_write(p+0x4c,7,0xff);check96(u->owner==0&&!c.eud95_read_shadow.empty(),"Dying owner byte was transferred instead of shadowed");
 c.eud95_write(p+0x4c,0,0xff);check96(c.eud95_read_shadow.empty(),"Dying owner reader did not restore");
 check96(!c.eud95_write_unit_dword(p+0x4c,7,0xff),"Persistent dying owner mutation accepted");
 // Cleanup is a separate phase, and must not be bypassed by the new route.
 c.order_Die(u);check96(c.unit_dead(u),"Die handler did not complete cleanup");census101(c,u,false);
 check96(c.st.unit_counts[0][UnitTypes::Terran_Ghost]==count-1,"Die cleanup did not decrement census exactly once");
 reject96([&]{c.eud95_write(p+0x4c,3<<8,0xff00);},"Post-cleanup order edit resurrected detached unit");
 reject96([&]{c.eud95_write(p+0xa0,0x1000000,0xffff0000);},"Post-cleanup energy mutation accepted");
 auto deadSave=net_save();const auto deadWorld=world_bytes89();net_restore(deadSave);compare_world89(deadWorld,"Dead-list state failed save roundtrip");
 u=c.st.units_container.try_get((p-c.eud95_unit_base)/c.eud95_unit_stride);
 for(int n=0;n<240&&!listed101(c.st.units_container.free_list,u);++n)tick96();
 check96(listed101(c.st.units_container.free_list,u)&&!c.get_unit(uid),"Death animation did not recycle old unit identity");
 while(c.st.current_frame%4)tick96();
 check96(u->secondary_order_position101==0x87654321&&u->secondary_order_type->id==Orders::Nothing&&
  u->secondary_order_state==0x5a&&u->current_build_unit==c.eud95_unit_from_pointer(scvp),
  "Unchanged Nothing secondary order lost dormant fields");
 const auto dormantHash=sync89();u->secondary_order_position101^=1;
 check96(sync89()!=dormantHash,"Dormant secondary-order field missing from synchronization");u->secondary_order_position101^=1;
 u->secondary_order_state^=1;check96(sync89()!=dormantHash,"Dormant secondary-order state missing from synchronization");u->secondary_order_state^=1;
 auto* dormantBuild=u->current_build_unit;u->current_build_unit=nullptr;
 check96(sync89()!=dormantHash,"Dormant secondary-order build reference missing from synchronization");u->current_build_unit=dormantBuild;
 game.eud_enabled95=false;auto dormantCopy=copy_state(c.st);game.eud_enabled95=true;
 const auto* copiedFree=dormantCopy.units_container.try_get(u->index);
 check96(copiedFree&&listed101(dormantCopy.units_container.free_list,copiedFree)&&copiedFree->secondary_order_position101==0x87654321&&
  copiedFree->secondary_order_type==u->secondary_order_type&&copiedFree->secondary_order_state==0x5a&&
  copiedFree->current_build_unit==dormantCopy.units_container.try_get(dormantBuild->index),"Ordinary copy lost dormant secondary state");
 auto dormant=net_save();const auto dormantWorld=world_bytes89();
 auto reuse=[&](){
  // Retail insertion preserves the existing free-list head and links the
  // recycled slot immediately after it. Consume native allocation order.
  for(int attempt=0;attempt<3;++attempt){auto* n=c.create_unit(UnitTypes::Terran_Ghost,xy(256+attempt*32,256),0);
   check96(n!=nullptr,"Reallocation failed");if(n->index==(p-c.eud95_unit_base)/c.eud95_unit_stride)return n;}
  check96(false,"Freed CUnit slot was not reused");return (unit_t*)nullptr;
 };
 auto* reused=reuse();
 check96(reused->secondary_order_position101==0x87654321&&reused->secondary_order_state==0x5a&&
  reused->current_build_unit==c.eud95_unit_from_pointer(scvp)&&c.get_unit_id(reused).raw_value!=uid.raw_value,
  "Nothing slot reuse lost secondary fields or retained identity");
 const auto reusedWorld=world_bytes89();net_restore(dormant);compare_world89(dormantWorld,"Dormant save restore differs");
 reused=reuse();compare_world89(reusedWorld,"Dormant save/reuse continuation differs");
 net_restore(dormant);u=c.st.units_container.try_get((p-c.eud95_unit_base)/c.eud95_unit_stride);
 const auto dormantOrderHash=sync89();u->secondary_order_type=c.get_order_type(Orders::Cloak);
 check96(sync89()!=dormantOrderHash,"Dormant secondary-order identity missing from synchronization");
 auto changedOrderSave=net_save();
 reused=reuse();check96(reused->secondary_order_position101==0&&reused->secondary_order_state==0&&!reused->current_build_unit,
  "Non-Nothing slot reuse did not reset all secondary fields");
 const auto resetWorld=world_bytes89();net_restore(changedOrderSave);
 reused=reuse();compare_world89(resetWorld,"Dormant non-Nothing reset diverged after save");
 std::cout<<"PASS native pending/dead lists, energy reader/write, order replacement, secondary storage/reset, copy/save/reuse\n";
}
static void raw101(){auto& s=g_ui->st;std::unordered_set<image_t*> free;for(auto& i:s.images_container.free_list)free.insert(&i);
 for(size_t n=0;n<s.images_container.size;++n){auto* i=s.images_container.get(s.images_container.index_for(n));if(!free.count(i))g_ui->iscript_prepare_raw98(i->iscript_state);}}
static std::vector<uint64_t> gameplay101(const std::string& map,bool raw) {
 open_dying101(map);std::vector<uint64_t> normalized,hashes;std::vector<uint8_t> saved,atSave;
 const auto id=g_ui->get_unit_id(find89(UnitTypes::Terran_Ghost,0));
 const auto movingId=g_ui->get_unit_id(find89(UnitTypes::Terran_Marine,0));
 for(int frame=0;frame<240;++frame){
  if(frame==32){uint32_t value=movingId.raw_value;g_ui->cmds.select(&value,1);g_ui->cmds.order(Orders::Move,xy(768,512),0,false);}
  if(raw)raw101();tick96();hashes.push_back(sync89());normalized.push_back(native_save::hash(normalized99()));
  if(frame==79){saved=net_save();atSave=world_bytes89();}
 }
 const auto final=world_bytes89(),replay=native_replay::save();
 check96(g_campaign->eud95_read(0x58f524)==1,"Authored Kill/edit trigger did not execute");
 auto* u=g_ui->get_unit(id);
 check96(u&&!g_ui->unit_dying(u)&&g_ui->u_order_not_interruptible(u),"Pending order replacement lost the unit or normalized separate raw flags");
 auto* moving=g_ui->get_unit(movingId);
 check96(moving&&moving->position!=xy(768,256),"Ordinary network movement did not advance the control Marine");
 check96(u->secondary_order_position101==0xa1b2c3d4,"Authored secondary position was not retained");
 net_restore(saved);compare_world89(atSave,"Lifecycle saved continuation starts differently");
 while(g_ui->st.current_frame<240){if(raw)raw101();tick96();}compare_world89(final,"Lifecycle saved continuation diverged");frames101+=160;
 if(!raw)for(int viewer=0;viewer<2;++viewer){open_dying101(map,viewer);native_replay::open(replay.data(),replay.size());
  for(int frame=0;frame<240;++frame){tick96();check96(sync89()==hashes[frame],"Lifecycle replay/network viewpoint differs");++replays101;}}
 return normalized;
}
static std::vector<int> counters102(const campaign_ui& c){
 std::vector<int> r;for(const auto* table:{&c.st.unit_counts,&c.st.completed_unit_counts})for(const auto& row:*table)r.insert(r.end(),row.begin(),row.end());return r;
}
static void readers102(const std::string& map){
 open_dying101(map);auto& c=*g_campaign;c.eud95_initialize();auto* u=find89(UnitTypes::Terran_Ghost,0);
 const auto p=c.eud95_unit_pointer(u);check96(u&&p,"Missing reader Ghost");
 for(unsigned owner=0;owner<12;++owner){
  c.set_unit_owner(u,owner,false);u->order_type=c.get_order_type(Orders::PlayerGuard);u->order_state=0;u->order_signal=0;
  const auto counts=counters102(c);
  const uint32_t original=c.eud95_read(p+0x4c);uint32_t accum=0;
  check96(original==0x300+owner,"Reader setup owner/order differs");
  for(int bit=31;bit>=0;--bit){uint32_t v=1u<<bit;if(c.eud95_read(p+0x4c)>=v){c.eud95_write(p+0x4c,c.eud95_read(p+0x4c)-v);accum+=v;}}
  check96(accum==original&&c.eud95_read(p+0x4c)==0,"Full owner/order reader failed to extract bits");
  check96(c.unit_dying(u)&&u->owner==int(owner),"Reader fabricated a native owner transfer");census101(c,u,true);
  c.eud95_write(p+0x4c,accum);
  check96(c.eud95_read_shadow.empty()&&!c.unit_dying(u)&&c.eud95_read(p+0x4c)==original,"Owner/order reader did not commit final restoration");
  check96(counters102(c)==counts,"Reader changed separate census memory");census101(c,u,true);
 }
 c.set_unit_owner(u,7,false);c.kill_unit(u);c.eud95_write(p+0x4c,3,0xff);
 c.eud95_write(p+0x4c,0x7f030000u,0xffff0000u);
 c.eud95_write(p+0x4c,7,0xff);
 check96(c.unit_dying(u)&&u->order_state==0&&!c.eud95_read_shadow.empty(),"Invalid Die/state candidate escaped its shadow");
 c.eud95_write(p+0x4c,3<<8,0xff00);
 check96(c.eud95_read_shadow.empty()&&c.eud95_read(p+0x4c)==0x7f030307u&&u->order_state==3&&u->order_signal==0x7f,
  "Masked owner-restored commit lost shadow order/state/signal");
 u->order_state=0;u->order_signal=0;c.kill_unit(u);c.eud95_write(p+0x4c,3,0xff);
 c.eud95_write(p+0x4c,0xff07,0xffff);
 check96(c.unit_dying(u)&&u->owner==7&&!c.eud95_read_shadow.empty(),"Invalid order255 committed during owner restoration");
 c.eud95_write(p+0x4c,0x307);check96(!c.unit_dying(u)&&c.eud95_read_shadow.empty(),"Corrected shadow order failed to commit");
 c.kill_unit(u);c.eud95_write(p+0x4c,3,0xff);c.order_Die(u);
 reject96([&]{c.eud95_write(p+0x4c,0x307);},"Shadow restoration resurrected a detached unit");
 check96(c.unit_dead(u)&&u->order_type->id==Orders::Die,"Rejected detached write changed order");census101(c,u,false);
 close_game();std::cout<<"PASS all12 owner readers, masked shadow commit and invalid/detached candidates\n";
}
static void status102(const std::string& map){
 open_dying101(map);auto& c=*g_campaign;c.eud95_initialize();auto* u=find89(UnitTypes::Terran_Ghost,0);auto* scv=find89(UnitTypes::Terran_SCV,1);
 check96(u&&scv,"Missing raw-status fixture units");const auto p=c.eud95_unit_pointer(u);
 const auto counts=counters102(c);
 const uint32_t original=c.eud95_read(p+0xdc);const auto modifier=u->sprite->main_image->modifier;
 for(uint32_t bit:{1u,0x100u,0x200u,0x800u,0x40000u,0x100000u}){
  for(uint32_t next:{original|bit,original&~bit}){
   c.eud95_write(p+0xdc,next);check96(c.eud95_read(p+0xdc)==next,"Raw status bit did not read back exactly");
   check96(counters102(c)==counts,"Raw status store synthesized census updates");
   check96(!listed101(c.st.cloaked_units,u)&&!u->cloak_counter&&!u->cloaked_unit_link.first&&!u->cloaked_unit_link.second,
    "Raw status store synthesized cloak membership/counter");
   check96(u->sprite->main_image->modifier==modifier,"Raw status store synthesized image cloak animation");census101(c,u,true);
  }
 }
 // The original whole-word write is admitted by field contracts, without a
 // map/slot/type special case, and its native consumers see the actual bits.
 c.eud95_write(p+0xdc,0x00a00900);check96(c.eud95_read(p+0xdc)==0x00a00900,"Full raw status replacement differs");
 check96(!c.u_completed(u)&&!c.u_ground_unit(u)&&!c.u_collision(u)&&c.u_requires_detector(u)&&c.u_passively_cloaked(u),"Native status predicates differ from raw word");
 check96(!c.unit_can_collide_with(scv,u),"Native collision consumer ignored no-collision status");
 c.eud95_write(p+0xe4,2);check96(!c.unit_is_undetected(u,1)&&c.unit_is_undetected(u,2),"Native detection consumer ignored raw cloak flags");
 for(uint32_t detected:{0xffffffffu,0xfffff000u,0x80000000u,0x7ffff000u,0x1000u}){
  c.eud95_write(p+0xe4,detected);check96(c.eud95_read(p+0xe4)==detected,"Raw detection bits were normalized before consumption");
  c.update_unit_detected_flags(u);check96(u->detected_flags==c.unit_calculate_detected_flags(u),"Detection refresh failed to replace raw mask");
 }
 c.eud95_write(p+0xdc,original|0x100);u->energy=fp8::integer(50);const auto energy=u->energy;
 c.update_unit_energy(u);check96(u->energy<energy,"RequiresDetector did not reach native energy consumption");
 c.eud95_write(p+0xdc,original|0x900);const auto passive=u->energy;c.update_unit_energy(u);
 check96(u->energy>passive,"PassivelyCloaked did not restore native energy regeneration");
 c.eud95_write(p+0xdc,(original|0x900)&~1u);const auto unfinished=u->energy;c.update_unit_energy(u);
 check96(u->energy==unfinished,"Raw Completed clear did not gate native energy update");
 c.eud95_write(p+0xdc,0x00a00900);auto saved=net_save();const auto world=world_bytes89();const auto hash=sync89();
 net_restore(saved);compare_world89(world,"Raw status/census/list save roundtrip differs");check96(sync89()==hash,"Raw status save changed synchronization hash");
 u=c.eud95_unit_from_pointer(p);for(int frame=0;frame<32;++frame)tick96();
 check96(u&&!c.unit_dying(u)&&c.u_requires_detector(u)&&c.u_passively_cloaked(u)&&!listed101(c.st.cloaked_units,u),"Native frame update synthesized or lost raw cloak state");
 check96(counters102(c)==counts,"Raw status frame processing changed separate census");
 // Unsupported structural toggles must reject the whole request atomically.
 for(uint32_t bit:{2u,4u,0x10u,0x20u,0x40u,0x1000u,0x2000u,0x40000000u}){
  const auto before=world_bytes89();check96(!c.eud95_write_unit_dword(p+0xdc,uint32_t(u->status_flags)^bit,0xffffffffu),"Unsupported structural status accepted");
  compare_world89(before,"Rejected status request partially changed native world");
 }
 c.eud95_write(p+0xdc,original);close_game();std::cout<<"PASS raw-status native consumers, independent lists/counters, save and atomic structural rejection\n";
}
static void open102(const std::string& map,int viewer){
 close_game();open_archive(3,map);int races[8]={1,1,1,1,1,1,1,1},controllers[8]={1,1,0,0,0,0,0,2};
 configured_init(640,480,viewer,races,controllers,0,true,false,true,nullptr,false,false,true,nullptr,nullptr,0,1,24);
}
static void gameplay102(const std::string& map){
 open102(map,0);auto* ghost=find89(UnitTypes::Terran_Ghost,7);auto* marine=find89(UnitTypes::Terran_Marine,0);
 check96(ghost&&marine&&ghost->index==0,"Authored102 unit layout differs");const auto id=g_ui->get_unit_id(ghost),mid=g_ui->get_unit_id(marine);
 std::vector<uint64_t> hashes;std::vector<uint8_t> saved,atSave;
 for(int frame=0;frame<240;++frame){
  if(frame==100){uint32_t value=mid.raw_value;g_ui->cmds.select(&value,1);g_ui->cmds.order(Orders::Move,xy(1280,256),0,false);}
  tick96();hashes.push_back(sync89());
  if(frame==47){saved=net_save();atSave=world_bytes89();check96(g_ui->get_unit(id)->status_flags==0x00a00900,"Authored raw status did not reach native unit");}
 }
 // Capture before diagnostic EUD reads, which increment synchronized counters.
 const auto final=world_bytes89(),replay=native_replay::save();
 check96(g_campaign->eud95_read(0x58f524)==1&&g_campaign->eud95_read(0x58f528)==1&&g_campaign->eud95_read(0x58f52c)==1,"Authored reader/status timeline incomplete");
 check96(g_ui->get_unit(id)&&!g_ui->unit_dying(g_ui->get_unit(id))&&g_campaign->eud95_read_shadow.empty(),"Authored destructive reader killed its target");
 check96(g_ui->get_unit(mid)->position!=xy(768,256),"Regular multiplayer command movement failed after raw unit edits");
 net_restore(saved);compare_world89(atSave,"102 saved intermediate raw status differs");
 while(g_ui->st.current_frame<240){if(g_ui->st.current_frame==100){uint32_t value=mid.raw_value;g_ui->cmds.select(&value,1);g_ui->cmds.order(Orders::Move,xy(1280,256),0,false);}tick96();}
 compare_world89(final,"102 raw reader/status saved continuation diverged");frames101+=192;
 for(int viewer=0;viewer<2;++viewer){open102(map,viewer);native_replay::open(replay.data(),replay.size());for(int frame=0;frame<240;++frame){tick96();check96(sync89()==hashes[frame],"102 raw reader/status replay or network viewpoint differs");++replays101;}}
 std::cout<<"PASS authored reader/status sequence, ordinary movement,192 save frames and480 replay frames\n";
}
static void probe102(const std::string& map){
 close_game();open_archive(3,map);auto chk=read_asset(3,"staredit/scenario.chk");auto owners=owner_bytes89(chk,"OWNR"),side=owner_bytes89(chk,"SIDE");
 int races[8]{},controllers[8]{},viewer=-1;
 for(int p=0;p<8;++p){races[p]=side[p]<3?side[p]:1;if(owners[p]==6||owners[p]==2){controllers[p]=1;if(viewer<0)viewer=p;}else if(owners[p]==5||owners[p]==1)controllers[p]=2;}
 check96(viewer>=0,"Original map has no human slot");
 configured_init(640,480,viewer,races,controllers,2,true,false,true,nullptr,false,false,true,nullptr,nullptr,viewer,1,24);
 std::cout<<"PROBE original loaded units="<<all89()<<"\n";
 for(int i=0;i<240;++i){tick96();if(i%24==23)std::cout<<"PROBE frame="<<g_ui->st.current_frame<<" units="<<all89()<<"\n";}
 std::cout<<"PASS 240 original-map development probe frames\n";
}
int main(int argc,char** argv){try{
 std::cout<<std::unitbuf;check96(argc==3||argc==4,"Usage native-eud-units102 CORE FIXTURES or CORE MAP probe");core89(argv[1]);const std::string root=argv[2];if(argc==4){check96(std::string(argv[3])=="probe","Unknown diagnostic mode");probe102(root);return 0;}
 readers102(root+"/eud101-pending-death-fields.scx");status102(root+"/eud101-pending-death-fields.scx");
 gameplay102(root+"/eud102-unit-readers.scx");
 fields101(root+"/eud101-pending-death-fields.scx");const auto map=root+"/eud101-pending-death.scx";
 const auto compiled=gameplay101(map,false),raw=gameplay101(map,true);check96(compiled==raw,"Lifecycle compiled/raw whole-world mismatch");
 close_game();std::cout<<"RESULT {\"checks\":"<<checks96<<",\"rawCompiledFrames\":"<<compiled.size()<<",\"saveContinuationFrames\":"<<frames101<<",\"replayFrames\":"<<replays101<<",\"viewpoints\":2,\"ownerReaders102\":12,\"newRawStatusBits102\":6,\"rawDetectionMaskCases102\":5,\"authored102SaveFrames\":192,\"authored102ReplayFrames\":480,\"postCleanupMutationRejected\":true,\"censusAndLists\":true,\"secondaryOrderStorage\":true}\n";return 0;
 }catch(const std::exception& e){std::cerr<<"FAIL after "<<checks96<<" checks: "<<e.what()<<'\n';return 1;}}
