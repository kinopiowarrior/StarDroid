// Imported original GRPs, virtual-memory edits, native pixels, save boundaries.
#define main graphics96_retained_main
#include "native_ums_integration89.cpp"
#undef main
#include <functional>
static unsigned checks96=0;
static void need96(bool x,const char* message){++checks96;need89(x,message);}
static void reject96(const std::function<void()>& f,const char* message){bool failed=false;try{f();}catch(const std::exception&){failed=true;}need96(failed,message);}
static std::vector<uint8_t> pixels96(unsigned kind,unsigned unit){
 const auto& grp=kind==0?g_ui->wire_big_grp:kind==1?g_ui->wire_grp:g_ui->wire_transport_grp;
 unit_t stub{};stub.unit_type=g_ui->get_unit_type(UnitTypes(unit));stub.hp=stub.unit_type->hitpoints;stub.shield_points=fp8::integer(stub.unit_type->shield_points);stub.wireframe_randomizer=2;
 size_t box=kind==1?32:64;const auto* p=g_ui->render_wireframe_unit(&stub,grp,box,kind);
 need96(p!=nullptr,"Missing wireframe pixels");return {p,p+box*box*4};
}
int main(int argc,char** argv){try{
 need96(argc==3,"Usage: native-eud-graphics96 CORE EUD_MAP");core89(argv[1]);
 open_archive(3,argv[2]);auto chk=read_asset(3,"staredit/scenario.chk");auto owners=owner_bytes89(chk,"OWNR"),sides=owner_bytes89(chk,"SIDE");
 int races[8]{},controllers[8]{};for(int p=0;p<8;p++){races[p]=sides[p]<3?sides[p]:1;controllers[p]=owners[p]==6||owners[p]==2?(p==0?1:0):owners[p]==5||owners[p]==1?2:0;}
 configured_init(640,480,0,races,controllers,2,true,false,false,nullptr,false,false,true);
 need96(g_ui->game_st.eud_enabled95,"Fixture is not EUD");g_campaign->eud95_initialize();
 const auto& assets=g_ui->eud96_graphics_assets96();
 const uint32_t pointers[]={0x68c204,0x68c1fc,0x68c1f4};
 for(unsigned kind=0;kind<3;++kind){
  uint32_t base=g_campaign->eud95_read(pointers[kind]);need96(base==g_ui->eud96_graphics_base96(kind),"GRP pointer not canonical");
  const auto& bytes=assets[kind];need96(!bytes.empty(),"Imported GRP missing");
  for(size_t offset=0;offset<bytes.size();offset+=4){uint32_t expected=0;for(unsigned b=0;b<4&&offset+b<bytes.size();b++)expected|=uint32_t(bytes[offset+b])<<(8*b);
   need96(g_campaign->eud95_read(base+uint32_t(offset))==expected,"Virtual asset differs from original GRP bytes");}
  const auto& grp=kind==0?g_ui->wire_big_grp:kind==1?g_ui->wire_grp:g_ui->wire_transport_grp;
  for(size_t frame=0;frame<grp.frames.size();++frame){
   auto actual=g_ui->eud96_decode_graphics_frame96(kind,g_ui->eud96_graphics_frame_header96(kind,frame));const auto& expected=grp.frames[frame];
   need96(actual.offset==expected.offset&&actual.size==expected.size,"Decoded frame dimensions differ");
   need96(actual.line_data_offset==expected.line_data_offset&&actual.data_container==expected.data_container,"Bounded frame decoder differs from native decoder");
  }
  // Legacy subtract/restore readers must see pointer shadow without touching assets.
  g_campaign->eud95_write(pointers[kind],base-0x1000);need96(g_campaign->eud95_read(pointers[kind])==base-0x1000,"GRP pointer shadow is not readable");
  g_campaign->eud95_write(pointers[kind],base);need96(g_campaign->eud95_read_shadow.empty(),"Restored GRP pointer leaked shadow");
  auto before=pixels96(kind,0),expected=pixels96(kind,1);need96(before!=expected,"Distinct original frames have equal pixels");
  std::array<uint8_t,8> original{};std::copy_n(bytes.begin()+6,8,original.begin());
  auto world=world89();uint64_t digest=sync89();
  for(unsigned byte=0;byte<8;byte++)g_campaign->eud95_write_bytes(base+6+byte,bytes[14+byte],1);
  g_ui->eud96_finish_graphics96();need96(!g_ui->st.eud95.graphics_words96.empty(),"Frame edit was discarded");
  need96(world89()!=world&&sync89()!=digest,"GRP edits not in save or lockstep state");
  auto changed=pixels96(kind,0);need96(changed==expected,"Native renderer ignored frame substitution");
  auto saved=save_game();auto edited=world89();
  for(unsigned byte=0;byte<8;byte++)g_campaign->eud95_write_bytes(base+6+byte,original[byte],1);
  g_ui->eud96_finish_graphics96();need96(g_ui->st.eud95.graphics_words96.empty(),"Restored original headers retained sparse edits");
  need96(pixels96(kind,0)==before,"Renderer cache retained stale frame edits");
  restore_game(saved);need96(world89()==edited,"Saved GRP overlay changed on restore");
  need96(pixels96(kind,0)==expected,"Saved GRP frame did not render after restore");
  for(unsigned byte=0;byte<8;byte++)g_campaign->eud95_write_bytes(base+6+byte,original[byte],1);
  g_ui->eud96_finish_graphics96();
  // Partial dword at +4 shares immutable file height with frame0's x/y.
  uint32_t header=g_campaign->eud95_read(base+4);
  g_campaign->eud95_write(base+4,header^1);
  reject96([&]{g_ui->eud96_finish_graphics96();},"Persistent frame edit modified immutable GRP height");
  g_campaign->eud95_write(base+4,header);g_ui->eud96_finish_graphics96();
  need96(g_campaign->eud95_read(base+4)==header,"Mixed header bit-reader did not restore");
  auto overlays=g_ui->st.eud95.graphics_words96;
  g_ui->st.eud95.graphics_words96[base]=0;reject96([&]{g_ui->eud96_validate_graphics96();},"Saved header count overwrite admitted");g_ui->st.eud95.graphics_words96=overlays;
  g_ui->st.eud95.graphics_words96[base+8]=0xffffffff;g_ui->st.eud95.graphics_words96[base+12]=0xffffffff;
  reject96([&]{g_ui->eud96_decode_graphics_frame96(kind,g_ui->eud96_graphics_frame_header96(kind,0));},"Unbounded malformed frame raster admitted");
  g_ui->eud96_validate_graphics96();auto malformed=g_ui->st.eud95.graphics_words96;auto fallbackCount=g_ui->eud96_graphics_fallbacks96;auto beforeFallback=world89();
  need96(pixels96(kind,0)==before,"Malformed cosmetic frame did not use original raster");
  need96(world89()==beforeFallback&&g_ui->st.eud95.graphics_words96==malformed,"Cosmetic fallback rewrote authored bytes or simulation");
  need96(g_ui->eud96_graphics_fallbacks96==fallbackCount+1,"Missing malformed cosmetic frame diagnostic");
  need96(pixels96(kind,0)==before&&g_ui->eud96_graphics_fallbacks96==fallbackCount+1,"Malformed raster fallback was not cached");
  auto malformedSave=save_game();g_ui->st.eud95.graphics_words96=overlays;restore_game(malformedSave);
  need96(g_ui->st.eud95.graphics_words96==malformed&&pixels96(kind,0)==before,"Saved cosmetic fallback did not preserve authored header");
  g_ui->st.eud95.graphics_words96=overlays;
  // Authored offscreen frame must clip safely and preserve output dimensions.
  g_campaign->eud95_write_bytes(base+6,255,1);g_campaign->eud95_write_bytes(base+7,255,1);g_ui->eud96_finish_graphics96();
  auto clipped=pixels96(kind,0);need96(std::all_of(clipped.begin(),clipped.end(),[](uint8_t b){return b==0;}),"Offscreen frame did not clip");
  for(unsigned byte=0;byte<8;byte++)g_campaign->eud95_write_bytes(base+6+byte,original[byte],1);g_ui->eud96_finish_graphics96();
  std::cout<<"GRP kind="<<kind<<" bytes="<<bytes.size()<<" frames="<<grp.frames.size()<<" PASS\n";
 }
 need96(g_ui->st.eud95.graphics_words96.empty(),"GRP tests leaked mutable state");
 // Original Potatos startup: correct SCV->Marine single/group headers, but
 // a group-frame offset copied into the separate transport asset is malformed.
 const auto marineSingle=pixels96(0,0),marineGroup=pixels96(1,0),stockTransport=pixels96(2,7);
 const uint32_t potato[][2]={{0x7100003c,0x000d0000},{0x71000040,0x07263f28},
  {0x7110003c,0x00070000},{0x71100040,0x041e2014},{0x7120003c,0x00070000},
  {0x71200040,0x041e2014},{0x71200044,0x04000000}};
 for(const auto& entry:potato)g_campaign->eud95_write(entry[0],entry[1]);
 g_ui->eud96_finish_graphics96();auto authored=g_ui->st.eud95.graphics_words96;
 need96(authored.size()==7,"Authored Potatos overlays changed");
 for(const auto& entry:potato)need96(g_campaign->eud95_read(entry[0])==entry[1],"Potatos authored header was silently rewritten");
 auto potatoSave=save_game();restore_game(potatoSave);
 need96(g_ui->st.eud95.graphics_words96==authored,"Unused malformed Potatos frame blocked save/restore");
 need96(pixels96(0,7)==marineSingle&&pixels96(1,7)==marineGroup,"Valid Potatos wireframe replacements stopped rendering");
 auto fallbackCount=g_ui->eud96_graphics_fallbacks96;auto beforeFallback=world89();
 need96(pixels96(2,7)==stockTransport,"Malformed Potatos transport frame did not use safe original raster");
 need96(g_ui->eud96_graphics_fallbacks96==fallbackCount+1&&world89()==beforeFallback,"Potatos cosmetic fallback changed simulation or lacked diagnostic");
 need96(pixels96(2,7)==stockTransport&&g_ui->eud96_graphics_fallbacks96==fallbackCount+1,"Potatos cosmetic fallback diagnostic repeated without a header change");
 std::cout<<"PASS "<<checks96<<" wireframe EUD96 checks\n";close_game();return 0;
}catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}}
