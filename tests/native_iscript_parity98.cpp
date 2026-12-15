// Independent unchanged-bytecode differential: compiled versus raw cursors.
#define main parity98_retained_main
#include "native_ums_integration89.cpp"
#undef main
#include <unordered_set>

static uint64_t parity_checks98=0, converted_images98=0, raw_waits98=0, raw_returns98=0;
static void parity_need98(bool value,const char* message){++parity_checks98;need89(value,message);}

template<class Fn>static void active_images98(state& s,Fn fn){
 auto& pool=s.images_container;std::unordered_set<image_t*> free;
 for(auto& image:pool.free_list)free.insert(&image);
 for(size_t offset=0;offset<pool.size;++offset){auto* image=pool.get(pool.index_for(offset));
  if(!free.count(image))fn(*image);
 }
}
static void activate98(){
 active_images98(g_ui->st,[](image_t& image){
  auto& script=image.iscript_state;
  if(script.wait>0)++raw_waits98;
  if(script.return_address)++raw_returns98;
  if(!script.raw_mode98)++converted_images98;
  g_ui->iscript_prepare_raw98(script);
 });
}
static uint64_t normalized_world98(){
 // Only the interpreter representation differs. Normalize it on a deep copy;
 // every other serialized world byte (including image frames, effects, RNG,
 // units, bullets, movement, orders, damage and native lists) stays in scope.
 auto copy=copy_state(g_ui->st);
 active_images98(copy,[](image_t& image){g_ui->iscript_prepare_raw98(image.iscript_state);});
 std::vector<uint8_t> bytes;native_save::Codec codec(false,bytes,copy);codec.world();
 return native_save::hash(bytes);
}
struct ParityRun98 {std::vector<uint64_t> hashes;int frames=0,outcome=0,deadZerglings=0;};
static ParityRun98 run98(const std::string& path,int frame_limit,bool raw){
 map89(path);ParityRun98 result;result.hashes.push_back(normalized_world98());
 auto* mover=find89(UnitTypes::Terran_Marine,0);if(!mover)mover=find89(UnitTypes::Protoss_Probe,0);
 if(mover){uint32_t id=g_ui->get_unit_id(mover).raw_value;g_ui->cmds.select(&id,1);g_ui->cmds.order(Orders::Move,mover->position+xy(48,32),0,false);}
 for(int frame=0;frame<frame_limit&&!g_ui->outcome;++frame){
  // Existing live images enter raw mode before each tick; images created during
  // the tick join at the next tick. New-image raw Init is tested separately by
  // the mutable-iscript focused suite, and is not claimed by this differential.
  if(raw)activate98();
  native_step();result.hashes.push_back(normalized_world98());
 }
 result.frames=g_ui->st.current_frame;result.outcome=g_ui->outcome;
 result.deadZerglings=g_campaign->deaths[6][unsigned(UnitTypes::Zerg_Zergling)];
 return result;
}
int main(int argc,char** argv){try{
 std::cout<<std::unitbuf;parity_need98(argc==3,"Usage: native-iscript-parity98 CORE FIXTURE_DIR");core89(argv[1]);
 const std::string fixtures=argv[2];int total=0;
 for(auto scenario:std::initializer_list<std::pair<const char*,int>>{{"ums89-settings.scx",720},{"ums89-defense.scx",1800}}){
  auto compiled=run98(fixtures+"/"+scenario.first,scenario.second,false);
  auto raw=run98(fixtures+"/"+scenario.first,scenario.second,true);
  parity_need98(compiled.frames==raw.frames&&compiled.outcome==raw.outcome,"Raw interpreter changed scenario length/outcome");
  parity_need98(compiled.hashes.size()==raw.hashes.size(),"Raw interpreter changed recorded frame count");
  for(size_t frame=0;frame<compiled.hashes.size();++frame){
   if(compiled.hashes[frame]!=raw.hashes[frame])std::cerr<<"DIFF "<<scenario.first<<" frame="<<frame<<" compiled="<<compiled.hashes[frame]<<" raw="<<raw.hashes[frame]<<'\n';
   parity_need98(compiled.hashes[frame]==raw.hashes[frame],"Raw interpreter changed normalized complete world");
  }
  if(std::string(scenario.first)=="ums89-defense.scx")parity_need98(raw.deadZerglings>=40&&raw.outcome==1,"Parity defense did not exercise five waves and actual combat deaths");
  total+=raw.frames;
  std::cout<<"PASS "<<scenario.first<<" frames="<<raw.frames<<" outcome="<<raw.outcome<<" exactNormalizedWorld=true\n";
 }
 parity_need98(converted_images98>100&&raw_waits98>100,"Raw interpreter differential had insufficient live animation activity");
 close_game();std::cout<<"RESULT {\"checks\":"<<parity_checks98<<",\"frames\":"<<total<<",\"convertedImages\":"<<converted_images98<<",\"midWaitSamples\":"<<raw_waits98<<",\"activeReturnSamples\":"<<raw_returns98<<",\"normalizedWorldParity\":true}\n";
 return 0;
}catch(const std::exception& ex){std::cerr<<"FAIL: "<<ex.what()<<'\n';return 1;}}
