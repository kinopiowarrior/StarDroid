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

int main(int argc,char** argv){try{
 need97(argc==3,"Usage: native-eud-graphics97 CORE EUD_MAP");core89(argv[1]);
 open_archive(3,argv[2]);auto chk=read_asset(3,"staredit/scenario.chk");auto owners=owner_bytes89(chk,"OWNR"),sides=owner_bytes89(chk,"SIDE");
 int races[8]{},controllers[8]{};for(int p=0;p<8;p++){races[p]=sides[p]<3?sides[p]:1;controllers[p]=owners[p]==6||owners[p]==2?(p==0?1:0):owners[p]==5||owners[p]==1?2:0;}
 configured_init(640,480,0,races,controllers,2,true,false,false,nullptr,false,false,true);
 need97(g_ui->game_st.eud_enabled95,"Fixture is not EUD");g_campaign->eud95_initialize();
 const auto& assets=g_ui->eud96_graphics_assets96();
 zero_transparent97();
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
 std::cout<<"PASS "<<checks97<<" wireframe EUD97 checks\n";close_game();return 0;
}catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}}
