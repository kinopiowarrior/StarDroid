// Retains every imported-file assertion from native_eud_graphics96.cpp.
// Imported original GRPs, virtual-memory edits, native pixels, save boundaries.
#define main graphics97_retained_main
#include "native_ums_integration89.cpp"
#undef main
#include <functional>
static unsigned checks97=0;
static void need97(bool x,const char* message){++checks97;need89(x,message);}
static void reject97(const std::function<void()>& f,const char* message){bool failed=false;try{f();}catch(const std::exception&){failed=true;}need97(failed,message);}
static std::vector<uint8_t> pixels97(unsigned kind,unsigned unit){
 const auto& grp=kind==0?g_ui->wire_big_grp:kind==1?g_ui->wire_grp:g_ui->wire_transport_grp;
 unit_t stub{};stub.unit_type=g_ui->get_unit_type(UnitTypes(unit));stub.hp=stub.unit_type->hitpoints;stub.shield_points=fp8::integer(stub.unit_type->shield_points);stub.wireframe_randomizer=2;
 size_t box=kind==1?32:64;const auto* p=g_ui->render_wireframe_unit(&stub,grp,box,kind);
 need97(p!=nullptr,"Missing wireframe pixels");return {p,p+box*box*4};
}

// New test97 coverage uses synthetic compressed bytes only in a presentation
// copy, restoring the original asset before retained imported-file checks.
static void zero_transparent97(){
 auto world=world89();auto sync=sync89();
 for(unsigned kind=0;kind<3;++kind){
  auto original=g_ui->eud96_graphics_raw96[kind];
  auto fixture=[&](const std::vector<std::vector<uint8_t>>& rows,unsigned width){
   auto& raw=g_ui->eud96_graphics_raw96[kind];size_t total=14+rows.size()*2;
   for(const auto& row:rows)total+=row.size();raw.assign(total,0);
   raw[0]=1;raw[2]=uint8_t(width);raw[4]=uint8_t(rows.size());raw[8]=uint8_t(width);raw[9]=uint8_t(rows.size());raw[10]=14;
   size_t cursor=rows.size()*2;
   for(size_t y=0;y<rows.size();++y){need97(cursor<65536,"Synthetic line offset exceeds GRP format");raw[14+y*2]=uint8_t(cursor);raw[15+y*2]=uint8_t(cursor>>8);std::copy(rows[y].begin(),rows[y].end(),raw.begin()+14+cursor);cursor+=rows[y].size();}
   std::array<uint8_t,8> h{};std::copy_n(raw.begin()+6,8,h.begin());return h;
  };
  auto header=fixture({{0x80,0x80,0x82,0x80,0x42,208},{0x01,216,0x80,0x80,0x03,217,218,219}},4);
  auto decoded=g_ui->eud96_decode_graphics_frame96(kind,header);
  need97(decoded.data_container==a_vector<uint8_t>({0x82,0x42,208,0x01,216,0x03,217,218,219}),"Empty transparent runs changed decoded pixels");
  need97(decoded.line_data_offset==a_vector<size_t>({0,3}),"Empty transparent runs changed row offsets");
  std::array<uint8_t,10> pixels{};pixels.front()=77;pixels.back()=88;
  draw_frame(decoded,false,pixels.data()+1,4,0,0,4,2,[](uint8_t color,uint8_t){return color;});
  need97(pixels==std::array<uint8_t,10>({77,0,0,208,208,216,217,218,219,88}),"Native raster differs or clipped output guard changed");
  header=fixture({{0x80,0x45,211}},4);decoded=g_ui->eud96_decode_graphics_frame96(kind,header);
  need97(decoded.data_container==a_vector<uint8_t>({0x44,211}),"Empty transparency changed terminal-run clipping");
  for(const auto& bad:std::vector<std::vector<uint8_t>>{{0x80,0x00},{0x80,0x40,208},{0x80,0x41},{0x80,0x04,1,2,3}}){
   header=fixture({bad},4);reject97([&]{g_ui->eud96_decode_graphics_frame96(kind,header);},"Malformed zero or truncated run became admissible");
  }
  header=fixture({std::vector<uint8_t>(4096,0x80)},4);
  reject97([&]{g_ui->eud96_decode_graphics_frame96(kind,header);},"All-empty transparent input escaped file bounds");
  g_ui->eud96_graphics_raw96[kind]=std::move(original);
 }
 need97(world89()==world&&sync89()==sync,"Presentation GRP decoding changed canonical simulation");
}


// Pixel/line edits exercise the production virtual memory, decoder, cache,
// native rasterizer, save/restore, and error paths with original CC0 test bytes.
static void pixel_data103(){
 for(unsigned kind=0;kind<3;++kind){
  auto raw=g_ui->eud96_graphics_raw96[kind];
  const uint32_t base=g_ui->eud96_graphics_base96(kind);
  auto& bytes=g_ui->eud96_graphics_raw96[kind];
  bytes={2,0,4,0,2,0, 0,0,4,2,22,0,0,0, 0,0,4,2,22,0,0,0,
         4,0,9,0, 4,208,209,210,211, 0x44,212};
  const auto fixture=bytes;
  auto original=read_grp(data_loading::data_reader_le(bytes.data(),bytes.data()+bytes.size()));
  auto raster=[&](unsigned frame){
   const auto& decoded=g_ui->eud96_wire_frame96(kind,frame,original);
   std::array<uint8_t,10> out{};out.front()=77;out.back()=88;
   draw_frame(decoded,false,out.data()+1,4,0,0,4,2,[](uint8_t color,uint8_t){return color;});
   need97(out.front()==77&&out.back()==88,"Mutable GRP raster overwrote output guards");
   return std::vector<uint8_t>(out.begin()+1,out.end()-1);
  };
  auto write=[&](unsigned offset,unsigned value,unsigned size=1){
   g_campaign->eud95_write_bytes(base+offset,value,size);g_ui->eud96_finish_graphics96();
  };
  const auto baseline=raster(0);
  need97(baseline==std::vector<uint8_t>({208,209,210,211,212,212,212,212}),"Synthetic baseline raster differs");
  const auto header=g_ui->eud96_graphics_frame_header96(kind,0);
  write(28,220);auto edited=raster(0);
  need97(edited==std::vector<uint8_t>({208,220,210,211,212,212,212,212}),"Literal pixel edit not rendered");
  need97(g_ui->eud96_graphics_frame_header96(kind,0)==header,"Pixel write altered frame header");
  need97(raster(1)==edited,"Shared pixel backing did not update second frame");
  write(28,221);need97(raster(0)[1]==221,"Pixel-only edit reused stale header cache");
  auto overlay=g_ui->st.eud95.graphics_words96;auto saved=save_game();
  write(28,222);need97(raster(0)[1]==222,"Second pixel edit not rendered");
  restore_game(saved);need97(g_ui->st.eud95.graphics_words96==overlay,"Save lost pixel overlay");
  need97(raster(0)[1]==221,"Restoring pixel overlay retained newer cached pixels");
  write(28,209);need97(raster(0)==baseline&&g_ui->st.eud95.graphics_words96.empty(),"Pixel restoration retained stale cache or overlay");
  write(32,213);need97(raster(0)==std::vector<uint8_t>({208,209,210,211,213,213,213,213}),"Repeated pixel edit ignored");
  write(32,212);
  write(26,0x44);need97(raster(0)==std::vector<uint8_t>({208,208,208,208,212,212,212,212}),"RLE opcode edit ignored");
  write(26,0x84);need97(raster(0)==std::vector<uint8_t>({0,0,0,0,212,212,212,212}),"Transparent RLE edit ignored");
  write(26,4);
  write(22,9,2);need97(raster(0)==std::vector<uint8_t>(8,212),"Line-table edit ignored");
  write(22,4,2);need97(raster(0)==baseline,"Line-table restoration reused cache");
  // Malformed pixels retain authored bytes but cannot escape the allocation.
  for(const unsigned bad: {0u,0x40u}){
   write(26,bad);const auto state=g_ui->st.eud95.graphics_words96;
   reject97([&]{g_ui->eud96_decode_graphics_frame96(kind,header);},"Invalid RLE run admitted");
   const auto faults=g_ui->eud96_graphics_fallbacks96;
   need97(raster(0)==baseline,"Malformed pixel data did not use safe explicit fallback");
   need97(g_ui->eud96_graphics_fallbacks96==faults+1,"Malformed pixel fallback lacked diagnostic");
   need97(g_ui->st.eud95.graphics_words96==state,"Fallback rewrote map-authored pixels");
   need97(raster(0)==baseline&&g_ui->eud96_graphics_fallbacks96==faults+1,"Unchanged invalid raster was not cached");
   write(26,4);
  }
  write(22,0xffff,2);reject97([&]{g_ui->eud96_decode_graphics_frame96(kind,header);},"Line pointer escaped allocation");write(22,4,2);
  write(22,10,2);write(32,4);reject97([&]{g_ui->eud96_decode_graphics_frame96(kind,header);},"Truncated literal run escaped allocation");write(32,212);write(22,4,2);
  // Final partial DWORD remains byte-exact, including protected padding.
  g_campaign->eud95_write(base+32,0x000001d4);
  reject97([&]{g_ui->eud96_finish_graphics96();},"Allocation padding overwrite admitted");
  g_campaign->eud95_write(base+32,212);g_ui->eud96_finish_graphics96();
  need97(!g_ui->eud96_write_graphics96(base+36,1,0xffffffffu),"Out-of-allocation write admitted");
  reject97([&]{g_ui->eud96_write_graphics96(base+27,1,0xffffffffu);},"Unaligned raw graphics write admitted");
  need97(g_ui->st.eud95.graphics_words96.empty()&&raster(0)==baseline,"Pixel tests leaked mutable state");
  need97(bytes==fixture,"Mutable overlay overwrote imported baseline bytes");
  bytes=std::move(raw);g_ui->eud96_validate_graphics96();
 }
 // Test102's exact mixed frame-table/pixel boundary is now admitted for the
 // actual imported grpwire allocation. This is not a Binggeul playthrough.
 const auto& grp=g_ui->eud96_graphics_raw96[1];
 need97(grp.size()>1054&&g_ui->eud96_graphics_header_end96(1)==1054,"Unexpected imported grpwire layout");
 const uint32_t address=0x7110041c,word=g_campaign->eud95_read(address);
 g_campaign->eud95_write_bytes(address+2,4,1);g_ui->eud96_finish_graphics96();
 need97(g_campaign->eud95_read_bytes(address+2,1)==4,"Binggeul's first pixel byte was discarded");
 auto overlay=g_ui->st.eud95.graphics_words96;auto saved=save_game();
 g_campaign->eud95_write(address,word);g_ui->eud96_finish_graphics96();restore_game(saved);
 need97(g_ui->st.eud95.graphics_words96==overlay,"Actual imported pixel overlay lost on save/restore");
 g_campaign->eud95_write(address,word);g_ui->eud96_finish_graphics96();
}



static void string_allocation103(){
 const size_t limit=eud_string_bytes_limit103;
 need97(limit==64u*1024*1024,"String cap differs from admitted native CHK cap");
 need97(eud_string_allocation_size103(limit-1)==limit&&eud_string_allocation_size103(limit)==limit,"String padding crossed or shortened allocation cap");
 reject97([&]{eud_string_allocation_size103(limit+1);},"Oversized raw string allocation admitted");
 reject97([&]{eud_string_allocation_size103(std::numeric_limits<size_t>::max());},"String allocation size wrapped");
 std::vector<uint8_t> data;data.reserve(limit+1);data.resize(limit-8,0);
 std::vector<uint8_t> packed;
 {native_save::Codec c(false,packed,g_ui->st);c.packed_bytes(data,limit);}
 need97(packed.size()==native_save::MAX_BYTES,"String codec changed aggregate64MiB save boundary");
 packed.clear();packed.shrink_to_fit();data.resize(limit-7);
 reject97([&]{native_save::Codec c(false,packed,g_ui->st);c.packed_bytes(data,limit);},"Large string ignored aggregate64MiB save cap");
 packed.clear();data.resize(limit+1);
 reject97([&]{native_save::Codec c(false,packed,g_ui->st);c.packed_bytes(data,limit);},"Saved string above64MiB admitted");
 data.clear();data.shrink_to_fit();
 // A hostile length field must fail before allocating the claimed bytes.
 for(size_t declared: {limit+1,limit-8}){
  packed.assign(8,0);for(unsigned b=0;b<8;++b)packed[b]=uint8_t(uint64_t(declared)>>(8*b));
  reject97([&]{native_save::Codec c(true,packed,g_ui->st);c.packed_bytes(data,limit);},"Oversized or truncated saved string allocated");
  need97(data.empty(),"Failed string decode mutated target allocation");
 }
 // The raised cap is specific to strings; the trigger/default cap stays32MiB.
 packed.assign(8,0);const uint64_t declared=32u*1024*1024+1;
 for(unsigned b=0;b<8;++b)packed[b]=uint8_t(declared>>(8*b));
 reject97([&]{native_save::Codec c(true,packed,g_ui->st);c.packed_bytes(data);},"Default trigger byte limit unexpectedly changed");
}

static void migration103(const std::string& directory){
 std::ifstream manifest(directory+"/manifest.tsv");need97(manifest.good(),"Missing test102 save migration manifest");
 std::string line;unsigned count=0;
 while(std::getline(manifest,line)){
  if(line.empty()||line[0]=='#')continue;
  std::istringstream row(line);std::string label,map,name,frameText,profileText;
  need97(bool(std::getline(row,label,'\t')&&std::getline(row,map,'\t')&&std::getline(row,name,'\t')&&std::getline(row,frameText,'\t')&&std::getline(row,profileText)),"Malformed migration manifest row");
  const int expectedFrame=std::stoi(frameText),expectedProfile=std::stoi(profileText);
  std::ifstream file(directory+"/"+name,std::ios::binary);need97(file.good(),"Missing pristine102 save");
  std::vector<uint8_t> saved((std::istreambuf_iterator<char>(file)),{});
  need97(saved.size()>16&&native_replay::u32(saved.data()+8)==15&&native_replay::u32(saved.data()+12)==0,"Migration input is not actual schema15");
  map89(map);
  g_ui->st.eud95.damage_factors103[0]=123;
  g_ui->st.eud95.screen_redraw_tiles103.fill(1);
  restore_game(saved);
  need97(g_ui->st.current_frame==expectedFrame,"Schema15 migration changed simulation frame");
  need97(g_ui->st.eud95.timing_profile99==unsigned(expectedProfile),"Schema15 migration changed timing profile");
  need97(g_ui->st.eud95.damage_factors103==eud_damage_defaults103,"Schema15 migration inherited future damage factors");
  need97(std::all_of(g_ui->st.eud95.screen_redraw_tiles103.begin(),g_ui->st.eud95.screen_redraw_tiles103.end(),[](uint8_t b){return b==0;}),"Schema15 migration inherited future redraw flags");
  const auto world=world_bytes89();auto modern=save_game();
  need97(native_replay::u32(modern.data()+8)==16,"Migrated save did not use schema16");
  restore_game(modern);compare_world89(world,"Migrated schema16 re-save changed world");
  for(int i=0;i<120;++i)native_step();
  need97(g_ui->st.current_frame==expectedFrame+120,"Migrated save did not advance 120 simulation frames");
  const auto after=world_bytes89();restore_game(modern);for(int i=0;i<120;++i)native_step();
  compare_world89(after,"Migrated schema15 continuation differs after schema16 reload");
  std::cout<<"MIGRATION "<<label<<" schema15-to-16 frame="<<expectedFrame<<" continuation=120 PASS\n";++count;
 }
 need97(count==3,"Expected ordinary, Classic and Modern pristine102 saves");
}

int main(int argc,char** argv){try{
 need97(argc==3||argc==4,"Usage: native-eud-graphics103 CORE EUD_MAP [MIGRATION_DIR]");core89(argv[1]);
 open_archive(3,argv[2]);auto chk=read_asset(3,"staredit/scenario.chk");auto owners=owner_bytes89(chk,"OWNR"),sides=owner_bytes89(chk,"SIDE");
 int races[8]{},controllers[8]{};for(int p=0;p<8;p++){races[p]=sides[p]<3?sides[p]:1;controllers[p]=owners[p]==6||owners[p]==2?(p==0?1:0):owners[p]==5||owners[p]==1?2:0;}
 configured_init(640,480,0,races,controllers,2,true,false,false,nullptr,false,false,true);
 need97(g_ui->game_st.eud_enabled95,"Fixture is not EUD");g_campaign->eud95_initialize();
 const auto& assets=g_ui->eud96_graphics_assets96();
 zero_transparent97();
 pixel_data103();
 string_allocation103();
 const uint32_t pointers[]={0x68c204,0x68c1fc,0x68c1f4};
 for(unsigned kind=0;kind<3;++kind){
  uint32_t base=g_campaign->eud95_read(pointers[kind]);need97(base==g_ui->eud96_graphics_base96(kind),"GRP pointer not canonical");
  const auto& bytes=assets[kind];need97(!bytes.empty(),"Imported GRP missing");
  for(size_t offset=0;offset<bytes.size();offset+=4){uint32_t expected=0;for(unsigned b=0;b<4&&offset+b<bytes.size();b++)expected|=uint32_t(bytes[offset+b])<<(8*b);
   need97(g_campaign->eud95_read(base+uint32_t(offset))==expected,"Virtual asset differs from original GRP bytes");}
  const auto& grp=kind==0?g_ui->wire_big_grp:kind==1?g_ui->wire_grp:g_ui->wire_transport_grp;
  for(size_t frame=0;frame<grp.frames.size();++frame){
   auto actual=g_ui->eud96_decode_graphics_frame96(kind,g_ui->eud96_graphics_frame_header96(kind,frame));const auto& expected=grp.frames[frame];
   need97(actual.offset==expected.offset&&actual.size==expected.size,"Decoded frame dimensions differ");
   need97(actual.line_data_offset==expected.line_data_offset&&actual.data_container==expected.data_container,"Bounded frame decoder differs from native decoder");
  }
  // Legacy subtract/restore readers must see pointer shadow without touching assets.
  g_campaign->eud95_write(pointers[kind],base-0x1000);need97(g_campaign->eud95_read(pointers[kind])==base-0x1000,"GRP pointer shadow is not readable");
  g_campaign->eud95_write(pointers[kind],base);need97(g_campaign->eud95_read_shadow.empty(),"Restored GRP pointer leaked shadow");
  auto before=pixels97(kind,0),expected=pixels97(kind,1);need97(before!=expected,"Distinct original frames have equal pixels");
  std::array<uint8_t,8> original{};std::copy_n(bytes.begin()+6,8,original.begin());
  auto world=world89();uint64_t digest=sync89();
  for(unsigned byte=0;byte<8;byte++)g_campaign->eud95_write_bytes(base+6+byte,bytes[14+byte],1);
  g_ui->eud96_finish_graphics96();need97(!g_ui->st.eud95.graphics_words96.empty(),"Frame edit was discarded");
  need97(world89()!=world&&sync89()!=digest,"GRP edits not in save or lockstep state");
  auto changed=pixels97(kind,0);need97(changed==expected,"Native renderer ignored frame substitution");
  auto saved=save_game();auto edited=world89();
  for(unsigned byte=0;byte<8;byte++)g_campaign->eud95_write_bytes(base+6+byte,original[byte],1);
  g_ui->eud96_finish_graphics96();need97(g_ui->st.eud95.graphics_words96.empty(),"Restored original headers retained sparse edits");
  need97(pixels97(kind,0)==before,"Renderer cache retained stale frame edits");
  restore_game(saved);need97(world89()==edited,"Saved GRP overlay changed on restore");
  need97(pixels97(kind,0)==expected,"Saved GRP frame did not render after restore");
  for(unsigned byte=0;byte<8;byte++)g_campaign->eud95_write_bytes(base+6+byte,original[byte],1);
  g_ui->eud96_finish_graphics96();
  // Retail exits before dereferencing a zero-height frame's data pointer.
  // This hides the wireframe; it must not resurrect its stock raster.
  auto beforeEmptyFallback=g_ui->eud96_graphics_fallbacks96;
  g_campaign->eud95_write_bytes(base+9,0,1);g_campaign->eud95_write_bytes(base+10,0xffffffffu,4);
  g_ui->eud96_finish_graphics96();auto empty=pixels97(kind,0);
  need97(std::all_of(empty.begin(),empty.end(),[](uint8_t b){return b==0;}),"Zero-height authored frame did not stay transparent");
  need97(g_ui->eud96_graphics_fallbacks96==beforeEmptyFallback,"Zero-height frame dereferenced invalid data or used stock fallback");
  for(unsigned byte=0;byte<8;byte++)g_campaign->eud95_write_bytes(base+6+byte,original[byte],1);
  g_ui->eud96_finish_graphics96();
  // Partial dword at +4 shares immutable file height with frame0's x/y.
  uint32_t header=g_campaign->eud95_read(base+4);
  g_campaign->eud95_write(base+4,header^1);
  reject97([&]{g_ui->eud96_finish_graphics96();},"Persistent frame edit modified immutable GRP height");
  g_campaign->eud95_write(base+4,header);g_ui->eud96_finish_graphics96();
  need97(g_campaign->eud95_read(base+4)==header,"Mixed header bit-reader did not restore");
  auto overlays=g_ui->st.eud95.graphics_words96;
  g_ui->st.eud95.graphics_words96[base]=0;reject97([&]{g_ui->eud96_validate_graphics96();},"Saved header count overwrite admitted");g_ui->st.eud95.graphics_words96=overlays;
  g_ui->st.eud95.graphics_words96[base+8]=0xffffffff;g_ui->st.eud95.graphics_words96[base+12]=0xffffffff;
  reject97([&]{g_ui->eud96_decode_graphics_frame96(kind,g_ui->eud96_graphics_frame_header96(kind,0));},"Unbounded malformed frame raster admitted");
  g_ui->eud96_validate_graphics96();auto malformed=g_ui->st.eud95.graphics_words96;auto fallbackCount=g_ui->eud96_graphics_fallbacks96;auto beforeFallback=world89();
  need97(pixels97(kind,0)==before,"Malformed cosmetic frame did not use original raster");
  need97(world89()==beforeFallback&&g_ui->st.eud95.graphics_words96==malformed,"Cosmetic fallback rewrote authored bytes or simulation");
  need97(g_ui->eud96_graphics_fallbacks96==fallbackCount+1,"Missing malformed cosmetic frame diagnostic");
  need97(pixels97(kind,0)==before&&g_ui->eud96_graphics_fallbacks96==fallbackCount+1,"Malformed raster fallback was not cached");
  auto malformedSave=save_game();g_ui->st.eud95.graphics_words96=overlays;restore_game(malformedSave);
  need97(g_ui->st.eud95.graphics_words96==malformed&&pixels97(kind,0)==before,"Saved cosmetic fallback did not preserve authored header");
  g_ui->st.eud95.graphics_words96=overlays;
  // Authored offscreen frame must clip safely and preserve output dimensions.
  g_campaign->eud95_write_bytes(base+6,255,1);g_campaign->eud95_write_bytes(base+7,255,1);g_ui->eud96_finish_graphics96();
  auto clipped=pixels97(kind,0);need97(std::all_of(clipped.begin(),clipped.end(),[](uint8_t b){return b==0;}),"Offscreen frame did not clip");
  for(unsigned byte=0;byte<8;byte++)g_campaign->eud95_write_bytes(base+6+byte,original[byte],1);g_ui->eud96_finish_graphics96();
  std::cout<<"GRP kind="<<kind<<" bytes="<<bytes.size()<<" frames="<<grp.frames.size()<<" PASS\n";
 }
 need97(g_ui->st.eud95.graphics_words96.empty(),"GRP tests leaked mutable state");
 // Original Potatos startup: correct SCV->Marine single/group headers, but
 // a group-frame offset copied into the separate transport asset is malformed.
 const auto marineSingle=pixels97(0,0),marineGroup=pixels97(1,0),stockTransport=pixels97(2,7);
 const uint32_t potato[][2]={{0x7100003c,0x000d0000},{0x71000040,0x07263f28},
  {0x7110003c,0x00070000},{0x71100040,0x041e2014},{0x7120003c,0x00070000},
  {0x71200040,0x041e2014},{0x71200044,0x04000000}};
 for(const auto& entry:potato)g_campaign->eud95_write(entry[0],entry[1]);
 g_ui->eud96_finish_graphics96();auto authored=g_ui->st.eud95.graphics_words96;
 need97(authored.size()==7,"Authored Potatos overlays changed");
 for(const auto& entry:potato)need97(g_campaign->eud95_read(entry[0])==entry[1],"Potatos authored header was silently rewritten");
 auto potatoSave=save_game();restore_game(potatoSave);
 need97(g_ui->st.eud95.graphics_words96==authored,"Unused malformed Potatos frame blocked save/restore");
 need97(pixels97(0,7)==marineSingle&&pixels97(1,7)==marineGroup,"Valid Potatos wireframe replacements stopped rendering");
 auto fallbackCount=g_ui->eud96_graphics_fallbacks96;auto beforeFallback=world89();
 need97(pixels97(2,7)==stockTransport,"Malformed Potatos transport frame did not use safe original raster");
 need97(g_ui->eud96_graphics_fallbacks96==fallbackCount+1&&world89()==beforeFallback,"Potatos cosmetic fallback changed simulation or lacked diagnostic");
 need97(pixels97(2,7)==stockTransport&&g_ui->eud96_graphics_fallbacks96==fallbackCount+1,"Potatos cosmetic fallback diagnostic repeated without a header change");
 if(argc==4)migration103(argv[3]);
 std::cout<<"PASS "<<checks97<<" wireframe EUD103 checks\n";close_game();return 0;
}catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}}
