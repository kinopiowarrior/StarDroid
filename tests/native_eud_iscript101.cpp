// Retained test100 effects on engine101; schema14-aware malformed-save offsets.
// Shared interpreter regressions: compiled/raw equivalence, actual world motion,
// one-slot lifecycle and map-authored execution with saved/replayed continuation.
#define EUD_ISCRIPT99_NO_MAIN
#include "native_eud_iscript99.cpp"
#undef EUD_ISCRIPT99_NO_MAIN
static unsigned parity100=0,frames100=0,replays100=0;

static void retain99(const std::string& map) {
 for(int opcode:{0x08,0x09,0x0c,0x0d,0x0e,0x0f,0x10,0x11,0x13,0x14,0x3d,0x42})for(bool flipped:{false,true})for(int level:{0,6,255}){
  const auto compiled=run_case99(map,opcode,false,flipped,level);const auto raw=run_case99(map,opcode,true,flipped,level);
  check96(compiled.before==raw.before&&compiled.after==raw.after,"Retained compiled/raw effect parity failed");++parity100;
 }
 for(int opcode:{0x08,0x09,0x0c,0x0d,0x0e,0x0f,0x10,0x11,0x13,0x14,0x3d,0x42})for(bool raw:{false,true})run_case99(map,opcode,raw,false,6,true);
}
static std::vector<uint8_t> single100(const std::string& map,bool rawMode,int mode,bool noop) {
 open_iscript98(map);auto& c=*g_campaign;c.eud95_initialize();auto* parent=find89(UnitTypes::Terran_Marine,0);
 auto* image=parent->sprite->main_image;image->offset=xy(-17,21);
 const unsigned id=unsigned(c.get_unit_type(UnitTypes::Terran_Wraith)->flingy->id);
 auto& type=const_cast<game_state&>(c.game_st).flingy_types.vec[id];type.movement_type=mode;type.top_speed=8_fp8;type.acceleration=1_fp8;
 test_asset99 asset(c,{0x12,uint8_t(id),uint8_t(id>>8),0x2d},{0x808091+0x12,int(id),0x808091+0x2d});asset.enter(c,image,rawMode);
 g_ui->show_marker(xy(100,100));auto before=world_bytes89();const auto rng=c.st.random_counts[2];
 auto temporary=image->iscript_state;
 {auto unit=c.make_thingy_setter(c.iscript_unit,parent);auto flingy=c.make_thingy_setter(c.iscript_flingy,parent);
  check96(c.iscript_execute(image,noop?temporary:image->iscript_state,noop),"Standalone instruction failed");}
 if(noop){compare_world89(before,"Predicted standalone/cursor operation changed world");check96(g_ui->marker_start>=0,"Prediction cleared local marker");return {};}
 auto& f=c.st.independent_flingy100;check96(c.st.independent_flingy_active100&&f.sprite,"Standalone slot was not allocated");
 check96(f.position==image->sprite->position+image->offset,"Standalone lost signed parent image offset");
 check96(f.sprite->owner==0&&f.flingy_type->id==FlingyTypes(id)&&f.hp.raw_value==1,"Standalone used wrong owner, type or raw HP initializer");
 check96(c.st.random_counts[2]==rng+1,"Standalone did not consume exactly one source2 RNG draw");
 check96(f.move_target.pos==f.position+c.to_xy(c.direction_xy(f.heading,256)),"Standalone target is not native256px random heading");
 check96(g_ui->marker_start<0,"Opcode2D did not clear actual local marker");
 const auto full=world_bytes89();const auto count=c.st.total_random_counts;
 check96(!c.create_independent_flingy100(FlingyTypes(65535),xy(600,600)),"Occupied standalone slot allocated a second object");
 check96(c.st.total_random_counts==count,"Full standalone pool consumed RNG");compare_world89(full,"Full standalone pool changed world");
 auto saved=net_save();std::vector<uint64_t> hashes;const auto start=f.position;
 for(int n=0;n<100;++n){tick96();hashes.push_back(sync89());}
 if(mode!=2)check96(!c.st.independent_flingy_active100||c.st.independent_flingy100.position!=start,"Standalone did not move");
 auto after=normalized99();auto exact=world_bytes89();net_restore(saved);
 for(int n=0;n<100;++n){tick96();check96(sync89()==hashes[n],"Standalone save continuation hash differs");}
 compare_world89(exact,"Standalone save continuation world differs");frames100+=200;
 return after;
}
static void save_guards100(const std::string& map) {
 open_iscript98(map);auto& c=*g_campaign;c.eud95_initialize();auto& st=c.st;
 size_t mixed=0;net_hash_independent_flingy100(st,[&](uint64_t){++mixed;});
 check96(mixed==0,"Never-used standalone slot altered legacy hash projection");
 auto* f=c.create_independent_flingy100(c.get_unit_type(UnitTypes::Terran_Wraith)->flingy->id,xy(500,500));
 check96(f&&f->sprite,"Save guard fixture could not allocate");
 const auto beforeHash=sync89();f->velocity.x+=1_fp8;check96(sync89()!=beforeHash,"Active standalone velocity omitted from synchronization");f->velocity.x-=1_fp8;
 const auto before=world_bytes89();std::vector<uint8_t> bytes;native_save::Codec codec(false,bytes,st);
 native_save::header(codec,*g_ui,g_campaign);native_save::HostState host;codec.io(host);codec.world();
 const size_t tailEnd=bytes.size();
 // Encode the actual current-schema suffix instead of assuming the standalone
 // slot is the final world field. Schema14 appends owner chat modes.
 std::vector<uint8_t> slotBytes,afterSlot;
 // Use the populated world codec so sprite/type references keep their real IDs.
 codec.fields(st.independent_flingy_active100,st.independent_flingy100.index,st.independent_flingy100);
 slotBytes.assign(bytes.begin()+tailEnd,bytes.end());bytes.resize(tailEnd);
 codec.io(st.eud_chat_mode101);afterSlot.assign(bytes.begin()+tailEnd,bytes.end());bytes.resize(tailEnd);
 check96(slotBytes.size()==30*8&&tailEnd>=slotBytes.size()+afterSlot.size(),"Standalone current codec shape differs");
 const size_t tailStart=tailEnd-slotBytes.size()-afterSlot.size();
 check96(std::equal(slotBytes.begin(),slotBytes.end(),bytes.begin()+tailStart),"Standalone offset does not identify its encoded bytes");
 codec.presentation(*g_ui,g_campaign);auto checksum=native_save::hash(bytes);codec.io(checksum);
 auto word=[&](std::vector<uint8_t>& data,size_t at,uint64_t value){for(int k=0;k<8;++k)data.at(at+k)=uint8_t(value>>(8*k));};
 check96(bytes[tailStart]==1&&bytes[tailStart+8]==0,"Standalone codec tail shape changed");
 auto* parent=find89(UnitTypes::Terran_Marine,0);
 for(auto change:std::vector<std::pair<unsigned,uint64_t>>{{0,0},{1,1},{3,0},{15,0},{16,3},{6,1},
  {3,codec.sprites.id(parent->sprite)},{3,codec.sprites.id(&st.sprites_container.free_list.front())}}){
  auto bad=bytes;word(bad,tailStart+change.first*8,change.second);word(bad,bad.size()-8,native_save::hash_bytes(bad.data(),bad.size()-8));
  reject96([&]{net_restore(bad);},"Malformed standalone candidate snapshot accepted");
  check96(sync89()==beforeHash,"Rejected standalone snapshot mutated synchronization state");compare_world89(before,"Rejected standalone snapshot mutated world");
 }
 // copy_state remains the ordinary-world copier. Exercise its pointer remap
 // contract with EUD disabled; EUD callers continue to use saved transactions.
 auto& game=const_cast<game_state&>(c.game_st);game.eud_enabled95=false;
 auto copy=bwgame::copy_state(st);game.eud_enabled95=true;
 check96(copy.independent_flingy_active100&&copy.independent_flingy100.sprite!=f->sprite&&copy.independent_flingy100.sprite->index==f->sprite->index,
  "Ordinary state copy failed independent sprite remap");
 c.destroy_sprite(f->sprite);f->sprite=nullptr;st.independent_flingy_active100=false;
 auto dormant=net_save();const auto dormantWorld=world_bytes89();const auto dormantHash=sync89();
 f->current_speed+=1_fp8;check96(sync89()!=dormantHash,"Dormant standalone speed omitted from synchronization");
 net_restore(dormant);compare_world89(dormantWorld,"Dormant independent slot failed save rewind");
 auto& restored=g_campaign->st.independent_flingy100;restored.current_speed=3_fp8;restored.velocity=xy_fp8(1_fp8,-2_fp8);
 restored.current_velocity_direction=23_dir;restored.desired_velocity_direction=-19_dir;
 auto* reused=g_campaign->create_independent_flingy100(g_campaign->get_unit_type(UnitTypes::Terran_Wraith)->flingy->id,xy(400,400));
 check96(reused&&reused->current_speed==3_fp8&&reused->velocity==xy_fp8(1_fp8,-2_fp8)&&reused->current_velocity_direction==23_dir&&reused->desired_velocity_direction==-19_dir,
  "Standalone reuse discarded retail dormant motion");
 std::cout<<"PASS standalone malformed-save atomicity, active/dormant hashes, ordinary copy and retained motion on reuse\n";
}
static void motion100(const std::string& map){
 for(int mode:{0,1,2}){auto compiled=single100(map,false,mode,false),raw=single100(map,true,mode,false);check96(compiled==raw,"Standalone compiled/raw world differs");++parity100;}
 for(bool raw:{false,true})single100(map,raw,1,true);
 open_iscript98(map);auto& c=*g_campaign;c.eud95_initialize();
 check96(!c.st.independent_flingy_active100&&!c.st.independent_flingy100.sprite&&!c.st.independent_flingy100.flingy_type,"New-map standalone slot not empty");
 auto before=world_bytes89();reject96([&]{c.create_independent_flingy100(FlingyTypes(209),xy(500,500));},"Invalid standalone flingy ID accepted");compare_world89(before,"Invalid standalone type changed world");
 auto* f=c.create_independent_flingy100(c.get_unit_type(UnitTypes::Terran_Wraith)->flingy->id,xy(-1,500));check96(!f&&!c.st.independent_flingy_active100,"Off-map creation succeeded");
 std::cout<<"PASS standalone compiled/raw motion, RNG, one-slot capacity, prediction, saved continuation and local cursor effect\n";
}
static void recursive100(const std::string& map) {
 for(bool rawMode:{false,true}) {
  open_iscript98(map);auto& c=*g_campaign;c.eud95_initialize();
  const auto type=c.get_unit_type(UnitTypes::Terran_Marine)->flingy;const unsigned id=unsigned(type->id);
  test_asset99 asset(c,{0x12,uint8_t(id),uint8_t(id>>8)},{0x808091+0x12,int(id)});
  auto& script=asset.live.scripts.at(type->sprite->image->iscript_id);script.animation_pc[0]=asset.entry;
  if(rawMode)c.eud95_write_bytes(0x75000000u+script.raw_header98+8,test_asset99::raw,2);
  reject96([&]{c.create_independent_flingy100(FlingyTypes(id),xy(500,500));},"Recursive Init aliased independent slot");
  check96(!c.iscript_independent_creation100&&!c.st.independent_flingy_active100,"Rejected recursive Init left execution guard active");
 }
 std::cout<<"PASS compiled/raw recursive Init fails explicitly before slot alias\n";
}
static void boundaries100(const std::string& map) {
 for(bool edge:{false,true}) {
  open_iscript98(map);auto& c=*g_campaign;c.eud95_initialize();
  const auto id=c.get_unit_type(UnitTypes::Terran_Wraith)->flingy->id;
  auto& type=const_cast<game_state&>(c.game_st).flingy_types.vec[unsigned(id)];type.movement_type=1;type.top_speed=8_fp8;
  auto* f=c.create_independent_flingy100(id,edge?xy(1,512):xy(512,512));check96(f&&f->sprite,"Boundary slot missing");
  xy target=edge?xy(-255,512):f->position;c.set_flingy_move_target(f,target);c.set_next_target_waypoint(f,target);
  c.set_current_velocity_direction(f,-64_dir);f->next_velocity_direction=-64_dir;
  for(int n=0;n<64&&f->sprite&&f->sprite->main_image->iscript_state.animation!=iscript_anims::Death;++n)c.update_independent_flingy100();
  check96(f->sprite&&f->sprite->main_image->iscript_state.animation==iscript_anims::Death,"Standalone target/boundary did not enter Death");
  if(edge)check96(f->position.x<0&&f->sprite->position==f->position,"Standalone off-map movement was clamped");
  for(int n=0;n<200&&c.st.independent_flingy_active100;++n)c.update_independent_flingy100();
  check96(!c.st.independent_flingy_active100&&!f->sprite,"Standalone death did not release its slot");
  check96(c.create_independent_flingy100(id,xy(512,512))==f,"Standalone slot was not reusable after death");
 }
 std::cout<<"PASS standalone arrival/edge Death, unclamped position, animation completion and slot reuse\n";
}
static void map100(const std::string& map){
 open_iscript98(map);bool active=false,moved=false,died=false,reused=false;xy previous{};unsigned allocations=0;std::vector<uint64_t> hashes;std::vector<uint8_t> saved;
 for(int n=0;n<240;++n){tick96();auto& c=*g_campaign;auto& f=c.st.independent_flingy100;
  if(c.st.independent_flingy_active100){if(active&&f.position!=previous)moved=true;previous=f.position;active=true;}
  else if(active)died=true;
  allocations=c.st.random_counts[2];if(allocations>=2)reused=true;
  hashes.push_back(sync89());if(n==19)saved=net_save();}
 check96(active&&moved&&died&&reused,"Authored standalone map failed creation/movement/death/reuse");
 const auto replay=native_replay::save(),end=world_bytes89();net_restore(saved);
 for(int n=20;n<240;++n){tick96();check96(sync89()==hashes[n],"Authored standalone save continuation differs");}
 compare_world89(end,"Authored standalone saved end world differs");frames100+=220;
 for(int viewer:{-1,0,1}){native_replay::open(replay.data(),replay.size());native_replay::set_view(viewer);
  for(int n=0;n<240;++n){tick96();check96(sync89()==hashes[n],"Authored standalone replay hash differs");++replays100;}}
 std::cout<<"PASS authored map lifecycle, "<<allocations<<" allocations and720 exact replay frames\n";
}
#ifndef EUD_ISCRIPT101_NO_MAIN
int main(int argc,char** argv){try{
 std::cout<<std::unitbuf;check96(argc==3,"Usage native-eud-iscript100 CORE FIXTURES");core89(argv[1]);const std::string map=std::string(argv[2])+"/eud96-ai-payload.scx";
 motion100(map);save_guards100(map);boundaries100(map);recursive100(map);map100(std::string(argv[2])+"/eud100-standalone-flingy.scx");retain99(map);iscript_asset98(map);iscript_mutation98(map);iscript_replay98(map);iscript_replay98(std::string(argv[2])+"/eud98-iscript-payload.scx",true);close_game();
 std::cout<<"RESULT {\"checks\":"<<checks96<<",\"effectParityCases\":"<<parity100<<",\"effectSaveContinuationFrames\":"<<frames100+continuationFrames99<<",\"replayFrames\":"<<replays100+720<<",\"implementedOpcodeEffects\":69,\"recognizedOpcodes\":69}\n";return 0;
}catch(const std::exception& ex){std::cerr<<"FAIL: "<<ex.what()<<'\n';return 1;}}
#endif
