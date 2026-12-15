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
int main(int argc,char** argv){try{
 std::cout<<std::unitbuf;check96(argc==3,"Usage native-eud-dying101 CORE FIXTURES");core89(argv[1]);const std::string root=argv[2];
 fields101(root+"/eud101-pending-death-fields.scx");const auto map=root+"/eud101-pending-death.scx";
 const auto compiled=gameplay101(map,false),raw=gameplay101(map,true);check96(compiled==raw,"Lifecycle compiled/raw whole-world mismatch");
 close_game();std::cout<<"RESULT {\"checks\":"<<checks96<<",\"rawCompiledFrames\":"<<compiled.size()<<",\"saveContinuationFrames\":"<<frames101<<",\"replayFrames\":"<<replays101<<",\"viewpoints\":2,\"postCleanupMutationRejected\":true,\"censusAndLists\":true,\"secondaryOrderStorage\":true}\n";return 0;
 }catch(const std::exception& e){std::cerr<<"FAIL after "<<checks96<<" checks: "<<e.what()<<'\n';return 1;}}
