// Actual generated CASC core: all eight terrain sets, native render and save ABI.
#include "../native/runtime.cpp"
#include <iostream>
#include <functional>
using namespace bwgame;
static uint64_t checks140=0;
static void need140(bool okay,const char* why){++checks140;if(!okay)throw std::runtime_error(why);}
static void reject140(const std::function<void()>& action,const char* message){bool rejected=false;try{action();}catch(const std::exception&e){rejected=std::string(e.what()).find(message)!=std::string::npos;}need140(rejected,"Expected specific bounded terrain failure");}
static uint64_t hash140(){const bool old=net_active;net_active=true;try{const auto hash=net_hash();net_active=old;return hash;}catch(...){net_active=old;throw;}}
static std::vector<uint8_t> world140(){std::vector<uint8_t> result;native_save::Codec codec(false,result,g_ui->st);codec.world();return result;}
int main(int argc,char** argv){try{
 need140(argc==3,"Usage CASC_CORE FIXTURES");std::string core=argv[1],fixture=argv[2];
 open_archive(0,core+"/StarDat.mpq");open_archive(1,core+"/BrooDat.mpq");open_archive(2,core+"/patch_rt.mpq");
 for(int era=0;era<8;++era){close_game();open_archive(3,fixture+"/vx4ex140-"+std::to_string(era)+".scx");
  int races[8]={1,1,1,1,1,1,1,1},controllers[8]={1,0,0,0,0,0,0,0};
  configured_init(1040,480,0,races,controllers,0,true,false,false,nullptr,false,false,true);
  need140(g_campaign&&g_ui->game_st.eud_enabled95,"Modern EUD fixture failed to initialize");
  auto& c=*g_campaign;c.eud95_initialize();c.st.trigger_timer=1000000;c.fog_player=-1;
  const auto frame=c.st.current_frame;for(int i=0;i<4;++i)native_step();need140(c.st.current_frame==frame+4,"Modern core failed to step simulation");
  const auto& raw=c.eud96_terrain_assets96();need140(c.eud96_vx4_extended140&&c.tileset_img.vx4_extended140,"Runtime lost extended terrain width");
  need140(c.tileset_img.vx4.size()==raw[0].size()/64,"Runtime changed megatile count");
  need140(c.eud95_read(0x6d5ec8u)==0x72000000u&&c.eud95_read(0x628458u)==0x72100000u&&c.eud95_read(0x628444u)==0x72400000u,"Classic terrain pointer ABI moved");
  need140(c.eud95_read(0x5993d0u)==0x72200000u&&c.eud95_read(0x628494u)==0x72300000u&&c.eud95_read(0x6d1260u)==0x72320000u,"Other terrain pointer ABI moved");
  need140(c.eud95_read(0x72000000u)==c.eud95_le(c.global_st.tileset_cv5.at(era).data()),"CASC CV5 EUD bytes differ");
  const auto& vf=c.eud99_vf4_asset99();need140(c.eud95_read(0x72200000u)==c.eud95_le(vf.data()),"CASC VF4 EUD bytes differ");
  for(size_t at:{size_t(0),raw[1].size()-4})need140(c.eud95_read(0x72400000u+uint32_t(at))==c.eud95_le(raw[1].data()+at),"CASC VR4 EUD bytes differ");
  reject140([&]{c.eud95_read(0x72100000u);},"requires original classic game data");
  reject140([&]{c.eud95_write(0x72100000u,0);},"requires original classic game data");
  need140(c.st.eud95.terrain_words97.empty(),"Rejected VX4 write left overlay");
  c.st.eud95.terrain_words97[0x72100000u]=0;reject140([&]{c.eud97_validate_terrain97();},"requires original classic game data");c.st.eud95.terrain_words97.clear();
  c.eud99_validate_map_tiles99();const auto savedMega=c.st.tiles_mega_tile_index[0];
  c.st.tiles_mega_tile_index[0]=uint16_t(c.tileset_img.vx4.size()-1);c.eud99_validate_map_tiles99();
  c.st.tiles_mega_tile_index[0]=uint16_t(c.tileset_img.vx4.size());reject140([&]{c.eud99_validate_map_tiles99();},"cached terrain megatile");c.st.tiles_mega_tile_index[0]=savedMega;
  for(int zoom:{1,2}){openbw_resize(1040*zoom,480*zoom);const auto hash=hash140();openbw_render(0);need140(openbw_framebuffer()!=nullptr&&hash140()==hash,"Modern terrain render changed simulation");}
  auto initial=save_game();const auto before=world140();
  const uint32_t pixels=c.eud95_read(0x72400000u);c.eud95_write(0x72400000u,pixels^0x01020304u);c.eud97_finish_terrain97();
  const auto edited=world140();need140(edited!=before,"VR4 overlay absent from modern save state");auto saved=save_game();
  restore_game(initial);need140(world140()==before&&c.eud95_read(0x72400000u)==pixels,"Modern save rewind retained future overlay");
  restore_game(saved);need140(world140()==edited&&c.eud95_read(0x72400000u)==(pixels^0x01020304u),"Modern save lost valid VR4 overlay");
  need140(c.eud96_vx4_extended140,"Modern save validation lost extended width");
  std::cout<<"TILESET "<<era<<" native render/EUD/save passed\n"<<std::flush;
 }
 close_game();std::cout<<"RESULT {\"passed\":true,\"checks\":"<<checks140<<",\"tilesets\":8,\"renderFrames\":16,\"simulationFrames\":32,\"generatedCascCoreOnly\":true,\"fixedEudAddresses\":true,\"explicitClassicVx4Limit\":true,\"cv5Vf4Vr4Eud\":true,\"saveRewind\":true}\n";
}catch(const std::exception&e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
