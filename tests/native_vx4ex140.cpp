// Verify actual classic/CASC terrain records against an independent byte raster.
#include "ui/ui.h"
#include <filesystem>
#include <fstream>
#include <iostream>
using namespace bwgame;
namespace fs=std::filesystem;
static uint64_t checks=0,tiles=0,pixels=0,wide=0;
static void need(bool v,const char* why){++checks;if(!v)throw std::runtime_error(why);}
static a_vector<uint8_t> read(const fs::path& path){std::ifstream f(path,std::ios::binary);if(!f)throw std::runtime_error("data_files_loader: "+path.string()+": file not found");return a_vector<uint8_t>((std::istreambuf_iterator<char>(f)),{});}
static uint32_t le(const a_vector<uint8_t>& b,size_t at,size_t width){uint32_t v=0;for(size_t i=0;i<width;++i)v|=uint32_t(b.at(at+i))<<(i*8);return v;}
template<class F> static void reject(F f,const char* why){bool rejected=false;try{f();}catch(const std::exception&){rejected=true;}need(rejected,why);}
int main(int argc,char**argv){try{
 need(argc==4,"Usage CLASSIC_CORE CASC_CLASSIC_ROOT MAP_FIXTURES");
 auto original=data_loading::data_files_directory(argv[1]);
 auto modern=[&](a_vector<uint8_t>& out,const a_string& name){std::string path(name.begin(),name.end());for(char&c:path){if(c=='\\')c='/';c=char(std::tolower(static_cast<unsigned char>(c)));}out=read(fs::path(argv[2])/path);};
 const char* names[]={"badlands","platform","install","AshWorld","Jungle","Desert","Ice","Twilight"};
 for(int era=0;era<8;++era){
  tileset_image_data old,now;load_tileset_image_data(old,era,original);load_tileset_image_data(now,era,modern);
  need(!old.vx4_extended140&&now.vx4_extended140,"Wrong VX4 format selection");
  a_vector<uint8_t> legacyVx,legacyVr;original(legacyVx,format("Tileset/%s.vx4",names[era]));original(legacyVr,format("Tileset/%s.vr4",names[era]));
  std::array<uint8_t,1024> legacyPixels{};
  for(size_t mega=0;mega<legacyVx.size()/32;++mega){
   draw_tile(old,mega,legacyPixels.data(),32,0,0,32,32);
   for(size_t mini=0;mini<16;++mini){const uint32_t ref=le(legacyVx,mega*32+mini*2,2);need(old.vx4[mega].images[mini]==ref,"Legacy reference changed");
    for(size_t y=0;y<8;++y)for(size_t x=0;x<8;++x)need(legacyPixels[(mini/4*8+y)*32+mini%4*8+x]==legacyVr.at(size_t(ref/2)*64+y*8+((ref&1)?7-x:x)),"Legacy native raster changed");
   }
  }
  a_vector<uint8_t> vx,vr;modern(vx,format("Tileset/%s.vx4ex",names[era]));modern(vr,format("Tileset/%s.vr4",names[era]));
  need(now.vx4.size()==vx.size()/64&&now.vr4.size()==vr.size()/64,"Terrain extent changed");
  std::array<uint8_t,1024> dst{};
  for(size_t mega=0;mega<now.vx4.size();++mega){
   draw_tile(now,mega,dst.data(),32,0,0,32,32);++tiles;
   for(size_t mini=0;mini<16;++mini){const uint32_t ref=le(vx,mega*64+mini*4,4);need(now.vx4[mega].images[mini]==ref,"32-bit minitile reference truncated");need(ref/2<now.vr4.size(),"Missing minitile");if(ref>65535)++wide;
    for(size_t y=0;y<8;++y)for(size_t x=0;x<8;++x){const auto expected=vr.at(size_t(ref/2)*64+y*8+((ref&1)?7-x:x));need(dst[(mini/4*8+y)*32+mini%4*8+x]==expected,"Native raster differs from raw asset");++pixels;}
   }
  }
  // Full game loader must accept each real modern terrain set and build map
  // collision/path regions without activating the classic approximation.
  auto player=std::make_unique<game_player>(modern);
  data_loading::mpq_file<> map(format("%s/terrain110-%d.scx",argv[3],era));a_vector<uint8_t> raw;map(raw,"staredit/scenario.chk");
  game_load_functions loader(player->st());loader.setup_info.create_no_units=true;loader.load_map_data(raw.data(),raw.size(),{},false);
  auto& state=player->funcs();need(state.game_st.tileset_index==size_t(era),"Wrong map tileset");need(!state.game_st.terrain_compat110_used,"Modern art used classic approximation");
  for(auto mega:state.st.tiles_mega_tile_index)need((mega&32767)<now.vx4.size(),"Map references absent modern megatile");
  std::cout<<"TILESET "<<era<<" megatiles="<<now.vx4.size()<<" minitiles="<<now.vr4.size()<<" passed\n"<<std::flush;
 }
 need(wide>0,"No actual wide references exercised");
 // These deliberately malformed inputs exercise the production fallback and
 // layout gates, independent of the real data test above.
 auto missing=[](a_vector<uint8_t>&,const a_string&){throw std::runtime_error("loader: file not found");};
 a_vector<uint8_t> data;reject([&]{load_terrain_vx4140(data,"tileset/test",missing);},"Missing files accepted");
 bool extendedCalled=false;auto corrupt=[&](a_vector<uint8_t>& out,const a_string& path){if(path=="t.vx4"){out.resize(1);}else{extendedCalled=true;out.resize(64);}};
 reject([&]{load_terrain_vx4140(data,"t",corrupt);},"Malformed classic data accepted");need(!extendedCalled,"Corrupt classic file silently fell back");
 auto decodeFailure=[&](a_vector<uint8_t>&,const a_string& path){if(path=="t.vx4")throw std::runtime_error("Corrupt archive member checksum");extendedCalled=true;};extendedCalled=false;reject([&]{load_terrain_vx4140(data,"t",decodeFailure);},"Corrupt archive accepted");need(!extendedCalled,"Corrupt archive silently fell back");
 auto both=[&](a_vector<uint8_t>&out,const a_string&path){if(path=="t.vx4")out.assign(32,0);else extendedCalled=true;};extendedCalled=false;need(!load_terrain_vx4140(data,"t",both)&&!extendedCalled,"Legacy VX4 lost precedence");
 for(size_t length:{size_t(0),size_t(63),size_t(64)*32769}){auto invalid=[&](a_vector<uint8_t>&out,const a_string&path){if(path=="t.vx4")throw std::runtime_error("loader: file not found");out.assign(length,0);};reject([&]{load_terrain_vx4140(data,"t",invalid);},"Malformed VX4EX layout accepted");}
 for(size_t length:{size_t(0),size_t(63),size_t(0x800040)}){data.assign(length,0);reject([&]{validate_terrain_vr4140(data);},"Malformed VR4 layout accepted");}
 tileset_image_data bad;auto badref=[&](a_vector<uint8_t>&out,const a_string&name){modern(out,name);if(name=="Tileset/badlands.vx4ex")for(size_t i=0;i<4;++i)out[i]=255;};reject([&]{load_tileset_image_data(bad,0,badref);},"Out-of-range VX4EX reference accepted");
 std::cout<<"RESULT {\"passed\":true,\"checks\":"<<checks<<",\"tilesets\":8,\"megatiles\":"<<tiles<<",\"pixels\":"<<pixels<<",\"wideReferences\":"<<wide<<",\"fullMapInitialization\":true,\"legacyPrecedence\":true,\"boundedMalformedFiles\":true}\n";
}catch(const std::exception&e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
