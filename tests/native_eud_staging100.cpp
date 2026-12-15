#define EUD_AI96_NO_MAIN
#include "native_eud_ai96.cpp"
#undef EUD_AI96_NO_MAIN

static void open_staging100(const std::string& map,int viewer=0) {
 close_game();open_archive(3,map);
 int races[8]={1,1,1,1,1,1,1,1},controllers[8]={1,1,0,0,0,0,0,0};
 configured_init(640,480,viewer,races,controllers,0,true,false,true,nullptr,false,false,true,nullptr,nullptr,0,1,24);
}
static void fields100(const std::string& map) {
 open_staging100(map);auto& c=*g_campaign;c.eud95_initialize();auto initial=net_save();
 for(unsigned index=0;index<130;++index) {
  const uint32_t byte=0x6566f8u+index,at=byte&~3u,shift=(byte&3u)*8u;
  const uint32_t before=c.eud95_read(at),mask=255u<<shift;
  for(unsigned value:{0u,1u,24u,25u,127u,128u,255u}) {
   c.eud95_write(at,value<<shift,mask);
   check96(c.eud95_read(at)==((before&~mask)|(value<<shift)),"Packed weapon byte changed neighbors");
   check96(c.game_st.weapon_types.vec[index].hit_type==int(value),"Raw hit type did not reach native DAT");
  }
  c.eud95_write(at,before);
 }
 // Only two bytes belong to the final DWORD; padding stays zero and rejects
 // nonzero writes before either legal neighbor can change.
 const auto tail=c.eud95_read(0x656778);
 reject96([&]{c.eud95_write(0x656778,0xff123456);},"Out-of-table padding became writable");
 check96(c.eud95_read(0x656778)==tail,"Rejected mixed write partly changed weapon data");
 c.eud95_write(0x656720,0x09000032);
 check96(c.eud95_read(0x656720)==0x09000032,"Original packed startup value rejected");
 auto staged=net_save();auto world=world_bytes89();auto hash=sync89();
 net_restore(initial);net_restore(staged);compare_world89(world,"Staged DAT lost in save/load");
 check96(sync89()==hash,"Staged DAT hash lost in save/load");
 bullet_t bullet{};bullet.weapon_type=&c.game_st.weapon_types.vec[40];
 reject96([&]{c.bullet_hit(&bullet);},"Unsupported consumed hit effect silently succeeded");
 c.eud95_write(0x656720,0,255);c.bullet_hit(&bullet);
 for(unsigned value:{19u,20u,23u,25u,255u}) {
  c.eud95_write(0x656720,value,255);
  reject96([&]{c.bullet_hit(&bullet);},"Retail unsupported effect bypassed dispatch failure");
 }
 net_restore(initial);
 check96(c.eud95_read(0x656720)!=0x09000032,"DAT baseline did not rewind");
 for(unsigned index=0;index<228;++index)for(unsigned part=0;part<4;++part) {
  const uint32_t byte=0x6617c8u+index*8u+part*2u,at=byte&~3u,shift=(byte&3u)*8u,mask=65535u<<shift;
  const uint32_t before=c.eud95_read(at);
  for(int value:{-32768,-16,-1,0,7,8192,32767}) {
   const uint32_t raw=uint32_t(uint16_t(value))<<shift;c.eud95_write(at,raw,mask);
   check96(c.eud95_read(at)==((before&~mask)|raw),"Signed dimension changed neighboring word");
   const auto& d=c.game_st.unit_types.vec[index].dimensions;
   const int values[]={d.from.x,d.from.y,d.to.x,d.to.y};
   check96(values[part]==value,"Signed DAT dimension decoded as unsigned");
  }
  c.eud95_write(at,before);
 }
 c.eud95_write(0x6617c8,0xfff0ffff);
 auto* marine=find89(UnitTypes::Terran_Marine,0);const auto bounds=c.unit_sprite_bounding_box(marine);
 check96(bounds.from==marine->sprite->position+xy(1,16),"Native collision box ignored signed extents");
 staged=net_save();world=world_bytes89();hash=sync89();net_restore(initial);net_restore(staged);
 compare_world89(world,"Signed dimensions lost during save/load");check96(sync89()==hash,"Signed dimension hash not restored");
 net_restore(initial);
 auto* dying=find89(UnitTypes::Terran_Marine,1);c.set_unit_owner(dying,7,false);c.kill_unit(dying);
 check96(c.unit_dying(dying)&&!c.unit_dead(dying),"Fixture did not retain a dying unit record");
 const uint32_t dyingAddress=c.eud95_unit_pointer(dying)+0x4c,dyingWord=c.eud95_read(dyingAddress);
 check96((dyingWord&255)==7,"Dying unit owner byte differs");
 c.eud95_write(dyingAddress,dyingWord-4);
 check96(c.eud95_read(dyingAddress)==dyingWord-4&&dying->owner==7,
  "Dying record subtract-reader mutated native ownership");
 uint32_t nativeWord=0;c.eud95_read_unit_dword(dyingAddress,nativeWord);
 check96(nativeWord==dyingWord&&!c.eud95_read_shadow.empty(),"Dying read shadow bypassed restoration guard");
 c.eud95_write(dyingAddress,dyingWord);
 check96(c.eud95_read_shadow.empty()&&c.eud95_read(dyingAddress)==dyingWord,
  "Restored dying record left a shadow or changed native state");
 check96(!c.eud95_write_unit_dword(dyingAddress,dyingWord-4,~0u),"Permanent dying-unit mutation admitted");
 net_restore(initial);
}
static void gameplay100(const std::string& map) {
 open_staging100(map);std::vector<uint64_t> hashes;std::vector<uint8_t> saved,atSave;
 const auto start=find89(UnitTypes::Terran_Marine,0)->position;
 for(int frame=0;frame<240;++frame) {
  if(frame==8) {auto* u=find89(UnitTypes::Terran_Marine,0);uint32_t id=g_ui->get_unit_id(u).raw_value;
   g_ui->cmds.select(&id,1);g_ui->cmds.order(Orders::Move,xy(768,512),0,false);}
  tick96();hashes.push_back(sync89());if(frame==39){saved=net_save();atSave=world_bytes89();}
 }
 check96(find89(UnitTypes::Terran_Marine,0)->position!=start,"Staged DAT prevented real movement");
 check96(g_campaign->game_st.weapon_types.vec[128].hit_type==255&&g_campaign->st.eud95.scratch.at(0x58f524)>1,
  "Authored triggers did not retain/consume encoded weapon byte");
 const auto final=world_bytes89(),replay=native_replay::save();
 net_restore(saved);compare_world89(atSave,"Staging save restore differs");
 while(g_ui->st.current_frame<240)tick96();compare_world89(final,"Staging save continuation differs");
 for(int viewer=0;viewer<2;++viewer) {open_staging100(map,viewer);native_replay::open(replay.data(),replay.size());
  for(int frame=0;frame<240;++frame){tick96();check96(sync89()==hashes[frame],"Staged DAT replay/viewpoint differs");}}
}
int main(int argc,char** argv) {try {
 std::cout.setf(std::ios::unitbuf);check96(argc==3,"Usage native-eud-staging100 CORE FIXTURES");core89(argv[1]);
 const auto map=std::string(argv[2])+"/eud100-weapon-staging.scx";fields100(map);gameplay100(map);close_game();
 std::cout<<"RESULT {\"checks\":"<<checks96<<",\"weaponRows\":130,\"dimensionRows\":228,\"signedNativeBounds\":true,\"stagedSave\":true,\"consumedInvalidEffectsRejected\":true,\"nativeMovement\":true,\"saveContinuation\":true,\"replayFrames\":480,\"viewpoints\":2}\n";return 0;
 }catch(const std::exception& error){std::cerr<<"FAIL after "<<checks96<<" checks: "<<error.what()<<'\n';return 1;}}
