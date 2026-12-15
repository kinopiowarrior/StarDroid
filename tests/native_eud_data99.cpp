#define EUD_AI96_NO_MAIN
#include "native_eud_ai96.cpp"
#undef EUD_AI96_NO_MAIN
static void open_data99(const std::string& map,int viewer=0){
 close_game();open_archive(3,map);int races[8]={1,1,1,1,1,1,1,1},controllers[8]={1,1,0,0,0,0,0,0};
 configured_init(640,480,viewer,races,controllers,0,true,false,true,nullptr,false,false,true,nullptr,nullptr,0,1,24);
 check96(g_campaign&&g_ui->game_st.eud_enabled95,"Data99 fixture failed to launch");
}
static void fields99(const std::string& map){
 open_data99(map);auto& c=*g_campaign;c.eud95_initialize();
 auto original=net_save();const auto baseWorld=world_bytes89();
 unsigned words=0;
 for(uint32_t at=eud_game_tail_begin99;at<eud_game_tail_end99;at+=4){
  check96(c.eud95_read(at)==0,"Reserved word did not start at zero");
  c.eud95_write(at,at^0xa5a5a5a5u);check96(c.eud95_read(at)==(at^0xa5a5a5a5u),"Reserved word write differed");++words;
 }
 check96(c.st.eud95.scratch.size()==words,"Reserved bank silently dropped words");
 c.eud95_write(0x58f524,0xa1b2c3d4);c.eud95_write(0x58f524,0x5500,0xff00);
 check96(c.eud95_read(0x58f524)==0xa1b255d4,"Reserved masked write changed other bytes");
 auto full=net_save();auto fullWorld=world_bytes89();net_restore(original);net_restore(full);compare_world89(fullWorld,"Full reserved bank restore differed");
 for(uint32_t at=eud_game_tail_begin99;at<eud_game_tail_end99;at+=4)c.eud95_write(at,0);
 check96(c.st.eud95.scratch.empty(),"Zero reserved words were retained as ambiguous scratch entries");
 uint32_t ignored=0;
 for(uint32_t at:{eud_game_tail_begin99-4,eud_game_tail_end99,eud_game_tail_begin99+1})check96(!eud_game_tail_address99(at),"Reserved address predicate escaped bounds");
 reject96([&]{c.eud95_read(eud_game_tail_end99);},"Read escaped reserved bank");
 reject96([&]{c.eud95_write(eud_game_tail_end99,1);},"Write escaped reserved bank");
 net_restore(original);
 auto rejectsave=[&](uint32_t at,uint32_t value){c.st.eud95.scratch[at]=value;auto bad=net_save();net_restore(original);reject96([&]{net_restore(bad);},"Invalid saved reserved bank accepted");compare_world89(baseWorld,"Rejected reserved save modified live world");};
 rejectsave(eud_game_tail_end99,1);rejectsave(eud_game_tail_begin99+1,1);rejectsave(eud_game_tail_begin99,0);
 // Old schemas retain their original eight-key address contract, including
 // forged saves small enough to pass the old count limit.
 c.st.eud95.scratch[eud_game_tail_begin99]=1;std::vector<uint8_t> oldBytes;
 native_save::Codec oldWriter(false,oldBytes,c.st);oldWriter.version=11;oldWriter.io(c.st.eud95);
 eud_state95 oldState;native_save::Codec oldReader(true,oldBytes,c.st);oldReader.version=11;
 reject96([&]{oldReader.io(oldState);},"Legacy schema admitted the new reserved bank");net_restore(original);
 auto* u=find89(UnitTypes::Terran_Marine,0);auto* other=find89(UnitTypes::Terran_Marine,1);check96(u&&other,"Missing collision units");
 const uint32_t address=c.eud95_unit_pointer(u);const auto queue=u->order_queue_count;const auto order=u->order_type;
 check96(c.unit_can_collide_with(u,other),"Fixture had no initial collision");
 c.eud95_write(address+0xdc,0x800000,0x800000);
 check96(c.u_gathering(u)&&!c.unit_can_collide_with(u,other),"Gathering flag did not affect native collision");
 check96(u->order_queue_count==queue&&u->order_type==order,"Raw gathering write synthesized an order");
 c.eud95_write(address+0xdc,0,0x800000);check96(c.unit_can_collide_with(u,other),"Cleared gathering flag did not restore collision");
 u->unit_id_generation=0x34561u; // Exercise nonzero expanded-pool generation bits.
 const auto oldId=c.get_unit_id(u);const auto oldGen=u->unit_id_generation;const auto newGen=(oldGen+1)&31u;const auto before=c.eud95_read(address+0xa4);
 c.eud95_write(address+0xa4,newGen<<8,0xff00);
 check96((u->unit_id_generation&31)==newGen&&(u->unit_id_generation&~31u)==(oldGen&~31u),"Generation byte damaged extended generation bits");
 check96(!c.get_unit(oldId)&&c.get_unit(c.get_unit_id(u))==u&&c.eud95_unit_from_pointer(address)==u,"Generation did not invalidate stale handles while retaining raw pointers");
 check96((c.eud95_read(address+0xa4)&~0xff00u)==(before&~0xff00u),"Generation byte changed adjacent fields");
 const auto newId=c.get_unit_id(u);auto generated=net_save();net_restore(generated);u=find89(UnitTypes::Terran_Marine,0);
 check96(!c.get_unit(oldId)&&c.get_unit(newId)==u,"Saved generation invalidation changed");
 const auto genWord=c.eud95_read(address+0xa4);
 check96(!c.eud95_write_unit_dword(address+0xa4,0x20ff00u,0xffffffu)&&c.eud95_read(address+0xa4)==genWord,"Invalid paired generation write partly mutated the unit");
 net_restore(original);auto* building=find89(UnitTypes::Terran_Command_Center,0);check96(building&&building->sprite&&building->sprite->main_image,"Missing damage-overlay building");
 const auto grps=c.global_st.image_grp;const auto los=c.global_st.image_lo_offsets;const unsigned id=unsigned(building->sprite->main_image->image_type->id);
 const uint32_t damage=0x66a210u+id*4;const uint32_t oldDamage=c.eud95_read(damage);const int states=c.damage_overlay_states(building);
 check96(oldDamage&&states>0,"Fixture has no cached damage overlay");
 c.eud95_write(damage,0);check96(c.damage_overlay_states(building)==0,"Zero damage filename did not suppress native overlay");
 c.eud95_write(damage,0x800000b9);check96(c.damage_overlay_states(building)==states,"Nonzero damage filename reloaded/changed cached LO");
 for(uint32_t col:{0x668aa0,0x66c538,0x66b1b0,0x66a210,0x667b00,0x666778,0x66d8c0}){
  c.eud95_write(col+937*4,0x89abcdef);c.eud95_write(col+937*4,0x5500,0xff00);
  check96(c.eud95_read(col+937*4)==0x89ab55ef,"Filename DWORD/masked write lost raw bits");
 }
 check96(c.global_st.image_grp==grps&&c.global_st.image_lo_offsets==los,"Filename edits changed cached global assets");
 auto names=net_save();const auto nameWorld=world_bytes89();net_restore(names);compare_world89(nameWorld,"Filename state restore differed");
 check96(c.damage_overlay_states(find89(UnitTypes::Terran_Command_Center,0))==states&&c.global_st.image_grp==grps&&c.global_st.image_lo_offsets==los,"Saved filename edit changed cached asset consumers");
 net_restore(original);u=find89(UnitTypes::Terran_Marine,0);
 const uint32_t dormant=0x665580u+188u*2u;const uint32_t oldDormant=c.eud95_requirement_half95(c.st.eud95,dormant);
 c.eud95_write(dormant,0xffff,0xffff);c.eud95_validate_requirements95(c.st.eud95);
 check96(c.eud95_requirements95(0,0,u)==-1,"Dormant requirement changed an unrelated consumer");
 auto staged=net_save();auto stagedWorld=world_bytes89();net_restore(staged);compare_world89(stagedWorld,"Dormant raw requirement could not survive save/load");
 reject96([&]{c.eud95_requirements95(4,188,u);},"Consumed out-of-block requirement did not fail");
 c.eud95_write(dormant,oldDormant,0xffff);
 check96(c.eud95_requirements95(4,188,u)==-1,"Repaired requirement did not recover native gate");
 std::cout<<"PASS "<<words<<" reserved words, bounded saves, seven filename columns, native damage/collision, stale unit handles and deferred requirement consumption\n";
}
static void gameplay99(const std::string& map){
 open_data99(map);std::vector<uint64_t> hashes;std::vector<uint8_t> saved,atSave;const auto start=find89(UnitTypes::Terran_Marine,0)->position;
 for(int frame=0;frame<240;++frame){
  if(frame==8){auto* u=find89(UnitTypes::Terran_Marine,0);uint32_t id=g_ui->get_unit_id(u).raw_value;g_ui->cmds.select(&id,1);g_ui->cmds.order(Orders::Move,xy(768,512),0,false);}
  tick96();hashes.push_back(sync89());if(frame==39){saved=net_save();atSave=world_bytes89();}
 }
 check96(find89(UnitTypes::Terran_Marine,0)->position!=start,"Data scene did not perform real movement");
 check96(g_campaign->st.eud95.scratch.at(0x58f524)==0xa1b255d4&&g_campaign->st.eud95.scratch.at(0x58f528)>1,"Native triggers did not consume persistent reserved values");
 const auto final=world_bytes89(),replay=native_replay::save();net_restore(saved);compare_world89(atSave,"Data save restore differed");
 while(g_ui->st.current_frame<240)tick96();compare_world89(final,"Data save continuation differed");
 for(int viewer=0;viewer<2;++viewer){open_data99(map,viewer);native_replay::open(replay.data(),replay.size());for(int frame=0;frame<240;++frame){tick96();check96(sync89()==hashes[frame],"Data continuous replay/viewpoint differed");}}
}
int main(int argc,char** argv){try{std::cout.setf(std::ios::unitbuf);check96(argc==3,"Usage native-eud-data99 CORE FIXTURE_DIR");core89(argv[1]);const auto map=std::string(argv[2])+"/eud99-data-runtime.scx";fields99(map);gameplay99(map);close_game();std::cout<<"RESULT {\"checks\":"<<checks96<<",\"reservedWords\":"<<(eud_game_tail_end99-eud_game_tail_begin99)/4<<",\"filenameColumns\":7,\"nativeDamageCache\":true,\"nativeGatheringCollision\":true,\"generationInvalidation\":true,\"deferredRequirementConsumption\":true,\"atomicRejectedSaves\":true,\"legacySchemaGuard\":true,\"nativeMovement\":true,\"saveContinuation\":true,\"replayFrames\":480,\"viewpoints\":2}\n";return 0;}catch(const std::exception& e){std::cerr<<"FAIL after "<<checks96<<" checks: "<<e.what()<<'\n';return 1;}}
