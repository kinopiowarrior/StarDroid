// Retain every engine101 effect/continuation test on the current engine.
// Adapt the longer save suffix and the now-supported raw movement byte range.
#define EUD_ISCRIPT101_NO_MAIN
#include "native_eud_iscript101.cpp"
#undef EUD_ISCRIPT101_NO_MAIN
static_assert(native_replay::ENGINE==105,"Retained animation evidence requires ENGINE105");

static void save_guards105(const std::string& map) {
 open_iscript98(map);auto& c=*g_campaign;c.eud95_initialize();auto& st=c.st;
 size_t mixed=0;net_hash_independent_flingy100(st,[&](uint64_t){++mixed;});
 check96(mixed==0,"Never-used standalone slot altered legacy hash projection");
 auto* f=c.create_independent_flingy100(c.get_unit_type(UnitTypes::Terran_Wraith)->flingy->id,xy(500,500));
 check96(f&&f->sprite,"Save guard fixture could not allocate");
 const auto beforeHash=sync89();f->velocity.x+=1_fp8;check96(sync89()!=beforeHash,"Active standalone velocity omitted from synchronization");f->velocity.x-=1_fp8;
 const auto before=world_bytes89();std::vector<uint8_t> bytes;native_save::Codec codec(false,bytes,st);
 native_save::header(codec,*g_ui,g_campaign);native_save::HostState host;codec.io(host);codec.world();
 const size_t tailEnd=bytes.size();
 // Locate the complete independently encoded slot inside the current world.
 // Schema18 adds fields after the old chat suffix; no fixed tail offset or
 // duplicated production suffix layout is safe here.
 std::vector<uint8_t> slotBytes;
 codec.fields(st.independent_flingy_active100,st.independent_flingy100.index,st.independent_flingy100);
 slotBytes.assign(bytes.begin()+tailEnd,bytes.end());bytes.resize(tailEnd);
 check96(slotBytes.size()==30*8,"Standalone current codec shape differs");
 auto where=std::search(bytes.begin(),bytes.end(),slotBytes.begin(),slotBytes.end());
 check96(where!=bytes.end(),"Encoded standalone slot absent from current world");
 const size_t tailStart=size_t(std::distance(bytes.begin(),where));
 check96(std::search(where+1,bytes.end(),slotBytes.begin(),slotBytes.end())==bytes.end(),"Encoded standalone slot is ambiguous in current world");
 codec.presentation(*g_ui,g_campaign);auto checksum=native_save::hash(bytes);codec.io(checksum);
 auto word=[&](std::vector<uint8_t>& data,size_t at,uint64_t value){for(int k=0;k<8;++k)data.at(at+k)=uint8_t(value>>(8*k));};
 check96(bytes[tailStart]==1&&bytes[tailStart+8]==0,"Standalone codec tail shape changed");
 auto* parent=find89(UnitTypes::Terran_Marine,0);
 // Word16 is flingy_movement_type. Engine105 retains every BYTE value;
 // reject 256 instead of the formerly unsupported but now valid value 3.
 for(auto change:std::vector<std::pair<unsigned,uint64_t>>{{0,0},{1,1},{3,0},{15,0},{16,256},{6,1},
  {3,codec.sprites.id(parent->sprite)},{3,codec.sprites.id(&st.sprites_container.free_list.front())}}){
  auto bad=bytes;word(bad,tailStart+change.first*8,change.second);word(bad,bad.size()-8,native_save::hash_bytes(bad.data(),bad.size()-8));
  const std::string why="Malformed standalone candidate snapshot accepted at word "+std::to_string(change.first)+" value "+std::to_string(change.second);
  reject96([&]{net_restore(bad);},why.c_str());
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
int main(int argc,char** argv){try{
 std::cout<<std::unitbuf;check96(argc==3,"Usage native-eud-iscript105 CORE FIXTURES");core89(argv[1]);const std::string map=std::string(argv[2])+"/eud96-ai-payload.scx";
 motion100(map);save_guards105(map);boundaries100(map);recursive100(map);map100(std::string(argv[2])+"/eud100-standalone-flingy.scx");retain99(map);iscript_asset98(map);iscript_mutation98(map);iscript_replay98(map);iscript_replay98(std::string(argv[2])+"/eud98-iscript-payload.scx",true);close_game();
 std::cout<<"RESULT {\"engineVersion\":105,\"retainedSuiteBuild\":101,\"passed\":true,\"checks\":"<<checks96<<",\"effectParityCases\":"<<parity100<<",\"effectSaveContinuationFrames\":"<<frames100+continuationFrames99<<",\"replayFrames\":"<<replays100+720<<",\"implementedOpcodeEffects\":69,\"recognizedOpcodes\":69}\n";return 0;
}catch(const std::exception& ex){std::cerr<<"FAIL: "<<ex.what()<<'\n';return 1;}}
