// Focused effects with independently specified compiled/raw operands. The
// temporary asset below exists only inside this test; production consumes the
// caller's unmodified asset plus actual map-authored writes.
#define EUD_ISCRIPT98_NO_MAIN
#include "native_eud_iscript98.cpp"
#undef EUD_ISCRIPT98_NO_MAIN
#include <unordered_set>

static unsigned cases99=0,continuationFrames99=0;
static std::vector<uint8_t> normalized99() {
 // EUD worlds intentionally require the native snapshot path rather than
 // copy_state. Temporarily normalize only representation fields, serialize all
 // world/campaign state, and restore those fields even if serialization throws.
 struct restore {std::vector<std::pair<image_t*,iscript_state_t>> scripts;
  ~restore(){for(auto& row:scripts)row.first->iscript_state=row.second;}
 } guard;
 auto& world=g_ui->st;std::unordered_set<image_t*> free;
 for(auto& i:world.images_container.free_list)free.insert(&i);
 for(size_t off=0;off<world.images_container.size;++off){auto* i=world.images_container.get(world.images_container.index_for(off));
  if(!free.count(i)){guard.scripts.emplace_back(i,i->iscript_state);g_ui->iscript_prepare_raw98(i->iscript_state);}
 }
 return world_bytes89();
}
struct test_asset99 {
 iscript_t& live;iscript_t original;size_t entry,loop;static constexpr uint32_t raw=60000;
 test_asset99(campaign_ui& c,const std::vector<uint8_t>& bytes,const std::vector<int>& words):
  live(const_cast<global_state&>(c.global_st).iscript),original(live) {
  live.raw_data98.resize(std::max(live.raw_data98.size(),size_t(raw)+bytes.size()+5));
  std::copy(bytes.begin(),bytes.end(),live.raw_data98.begin()+raw);
  uint32_t wait=raw+uint32_t(bytes.size());
  const uint8_t tail[]={5,3,7,uint8_t(wait),uint8_t(wait>>8)};
  std::copy(std::begin(tail),std::end(tail),live.raw_data98.begin()+wait);
  entry=live.program_data.size();live.program_data.insert(live.program_data.end(),words.begin(),words.end());loop=live.program_data.size();
  live.program_data.insert(live.program_data.end(),{0x808091+5,3,0x808091+7,int(loop)});
  live.raw_pc98.resize(live.program_data.size(),0);live.raw_pc98[entry]=raw;live.raw_pc98[loop]=wait;live.raw_pc98[loop+2]=wait+2;
 }
 ~test_asset99(){live=std::move(original);}
 void enter(campaign_ui& c,image_t* image,bool rawMode) {
  image->iscript_state.wait=0;image->iscript_state.return_address=0;
  image->iscript_state.program_counter=entry;image->iscript_state.raw_mode98=false;
  if(rawMode)c.iscript_prepare_raw98(image->iscript_state);
 }
};
struct result99 {std::vector<uint8_t> before,after;};
static result99 run_case99(const std::string& map,int opcode,bool rawMode,bool flipped,int level,bool noop=false) {
 open_iscript98(map);auto& c=*g_campaign;c.eud95_initialize();auto* u=find89(UnitTypes::Terran_Marine,0);
 check96(u&&u->sprite&&u->sprite->main_image,"Missing opcode test parent");auto* image=u->sprite->main_image;
 image->offset=xy(127,-127);image->sprite->elevation_level=level;
 image->frame_index_base=0;image->frame_index_offset=0;image->frame_index=0;
 c.i_set_flag(image,image_t::flag_horizontally_flipped,flipped);
 const unsigned imageID=unsigned(ImageTypes::IMAGEID_Marine_Shadow),spriteID=unsigned(SpriteTypes::SPRITEID_Hallucination_Death1);
 std::vector<uint8_t> raw;std::vector<int> compiled;xy expected;size_t lo=0,loEntry=0;bool found=false;
 const size_t imagesBefore=std::distance(image->sprite->images.begin(),image->sprite->images.end());
 const size_t thingsBefore=c.st.active_thingies_size;
 std::unordered_set<const thingy_t*> oldThings;for(auto* t:ptr(c.st.active_thingies))oldThings.insert(t);
 if(opcode==0x0d||opcode==0x0e){
  const auto& tables=c.global_st.image_lo_offsets.at(size_t(image->image_type->id));
  for(size_t n=0;n<tables.size()&&!found;++n){if(!tables[n]||tables[n]->empty())continue;
   const auto& entries=tables[n]->at(0);for(size_t j=0;j<entries.size()&&j<128;++j)if(entries[j]!=xy()){
    lo=n;loEntry=j;xy delta=entries[j];if(flipped)delta.x=-delta.x;
    expected=xy(int8_t(127+delta.x),int8_t(-127+delta.y));found=true;break;
   }
  }
  check96(found,"Imported Marine LO has no nonzero offset for coverage");
  raw={uint8_t(opcode),uint8_t(imageID),uint8_t(imageID>>8),uint8_t(lo),uint8_t(loEntry)};
  compiled={0x808091+opcode,int(imageID),int(lo),int(loEntry)};
 }else if(opcode==0x08||opcode==0x09||opcode==0x3d){
  expected=xy(-122,1); // (127+7, -127-128), stored as signed BYTEs.
  if(opcode==0x3d){raw={uint8_t(opcode),7,128};compiled={0x808091+opcode,7,128};
   check96(unsigned(image->image_type->id)+1==imageID,"Fixture next image is not Marine shadow");
  }else{raw={uint8_t(opcode),uint8_t(imageID),uint8_t(imageID>>8),7,128};compiled={0x808091+opcode,int(imageID),7,-128};}
 }else if(opcode==0x0c){
  raw={0x0c,0x3e,0x43,4,245,12};compiled={0x808091+0x0c,0x808091+0x3e,0x808091+0x43,0x808091+4,-11,12};
  expected=xy(-11,12);
 }else{
  raw={uint8_t(opcode),uint8_t(spriteID),uint8_t(spriteID>>8),249,11};
  compiled={0x808091+opcode,int(spriteID),-7,11};expected=image->sprite->position+image->offset+xy(-7,11);
 }
 test_asset99 asset(c,raw,compiled);asset.enter(c,image,rawMode);
 const auto originalWorld=world_bytes89();
 if(noop){auto temporary=image->iscript_state;c.iscript_execute(image,temporary,true);
  compare_world89(originalWorld,"Movement-prediction noop created an effect");return {};
 }
 {auto unit=c.make_thingy_setter(c.iscript_unit,u);auto flingy=c.make_thingy_setter(c.iscript_flingy,u);
  check96(c.iscript_execute(image,image->iscript_state),"Valid missing opcode did not finish");}
 check96(image->iscript_state.wait==2,"Opcode consumed wrong operands before wait");
 if(opcode==0x0d||opcode==0x0e||opcode==0x08||opcode==0x09||opcode==0x3d){
  check96(size_t(std::distance(image->sprite->images.begin(),image->sprite->images.end()))==imagesBefore+1,"LO operation created wrong number of images");
  auto it=image->sprite->images.iterator_to(*image);if(opcode==0x0d||opcode==0x08)--it;else ++it;auto* added=&*it;
  check96(added!=image&&unsigned(added->image_type->id)==imageID,"LO operation used wrong relative draw order");
  check96(added->offset==expected,"LO operation lost parent offset, flip, or signed-byte wrap");
 }else if(opcode==0x0c){check96(image->offset==expected,"Reserved no-op skipped following effect");}
 else{
  check96(c.st.active_thingies_size==thingsBefore+1,"Sprite operation created wrong number of thingies");
  thingy_t* added=nullptr;for(auto* t:ptr(c.st.active_thingies))if(!oldThings.count(t))added=t;
  check96(added&&unsigned(added->sprite->sprite_type->id)==spriteID,"Sprite operation selected wrong sprite");
  check96(added->sprite->position==expected,"Sprite operation lost signed offsets or parent image offset");
  unsigned expectedLevel=(opcode==0x0f||opcode==0x42)?uint8_t(level+1):
   (opcode==0x10?uint8_t(level-1):(opcode==0x11?1:(opcode==0x13?uint8_t(level):uint8_t(level-1))));
  check96(added->sprite->elevation_level==int(expectedLevel),"Sprite operation lost elevation semantics or BYTE wrap");
 }
 result99 result;result.before=normalized99();auto save=net_save();
 for(int n=0;n<12;++n)tick96();result.after=normalized99();const auto exact=world_bytes89();
 net_restore(save);for(int n=0;n<12;++n)tick96();compare_world89(exact,"New opcode effect lost save continuation");
 continuationFrames99+=24;
 return result;
}
static void focused99(const std::string& map) {
 for(int opcode:{0x08,0x09,0x0c,0x0d,0x0e,0x0f,0x10,0x11,0x13,0x14,0x3d,0x42})for(bool flipped:{false,true})for(int level:{0,6,255}){
  const auto compiled=run_case99(map,opcode,false,flipped,level);const auto raw=run_case99(map,opcode,true,flipped,level);
  check96(compiled.before==raw.before&&compiled.after==raw.after,"Compiled/raw effects changed normalized world");++cases99;
 }
 for(int opcode:{0x08,0x09,0x0c,0x0d,0x0e,0x0f,0x10,0x11,0x13,0x14,0x3d,0x42})for(bool raw:{false,true})run_case99(map,opcode,raw,false,6,true);
 open_iscript98(map);auto& c=*g_campaign;c.eud95_initialize();auto* image=find89(UnitTypes::Terran_Marine,0)->sprite->main_image;
 for(auto bytes:{std::vector<uint8_t>{0x0e,0,0,255,0},std::vector<uint8_t>{0x0e,0,0,2,255},std::vector<uint8_t>{0x10,255,255,0,0},std::vector<uint8_t>{0x12,0,0},std::vector<uint8_t>{0x2d}}){
  write_code98(c,60000,bytes);c.iscript_prepare_raw98(image->iscript_state);image->iscript_state.program_counter=c.iscript_raw_tag98|60000;image->iscript_state.wait=0;
  reject96([&]{c.iscript_execute(image,image->iscript_state);},"Invalid or still-unsupported opcode became a fabricated effect");
 }
 std::cout<<"PASS new opcode effects, signed coordinates, LO flip/byte wrap, noop, malformed operands and normalized compiled/raw parity\n";
}
#ifndef EUD_ISCRIPT99_NO_MAIN
int main(int argc,char** argv){try{
 std::cout<<std::unitbuf;check96(argc==3,"Usage native-eud-iscript99 CORE FIXTURES");core89(argv[1]);const std::string map=std::string(argv[2])+"/eud96-ai-payload.scx";
 focused99(map);iscript_asset98(map);iscript_mutation98(map);iscript_replay98(map);iscript_replay98(std::string(argv[2])+"/eud98-iscript-payload.scx",true);close_game();
 std::cout<<"RESULT {\"checks\":"<<checks96<<",\"effectParityCases\":"<<cases99<<",\"effectSaveContinuationFrames\":"<<continuationFrames99<<",\"replayFrames\":720,\"implementedOpcodeEffects\":67,\"recognizedOpcodes\":69}\n";return 0;
}catch(const std::exception& ex){std::cerr<<"FAIL: "<<ex.what()<<'\n';return 1;}}

#endif
