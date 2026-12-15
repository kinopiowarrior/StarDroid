// Caller-owned retail mission/terrain and exact modern CASC resources remain private.
#include "gpu132_egl.h"
#include "../native/runtime.cpp"
#include "../native/gpu_renderer.h"
#include <filesystem>
#include <fstream>
#include <iostream>
namespace fs=std::filesystem;
namespace hd=stardroid::remastered::live;
static unsigned checks=0,frames=0,negativeControls=0,visibleCases=0;
static std::array<std::vector<uint8_t>,3> legacy_reference;
static void need(bool ok,const char* why){++checks;if(!ok)throw std::runtime_error(why);}
// The synchronization hash is read-only; expose it for this campaign fixture
// without turning networking on during a render or simulation step.
static uint64_t simulation_hash158(){bool active=net_active;net_active=true;try{auto value=net_hash();net_active=active;return value;}catch(...){net_active=active;throw;}}
static void mount(const fs::path& data,const fs::path& patch){close_game();set_hd2_sprites("",false);open_archive(0,(data/"StarDat.mpq").string());open_archive(1,(data/"BrooDat.mpq").string());open_archive(2,patch.string());open_archive(3,(data/"BroodWar.mpq").string());}
static void init(){openbw_init_campaign(640,480,305);openbw_set_external_cursor(1);need(g_ui->game_st.tileset_index==1,"Wrong original mission tileset");}
static std::vector<uint8_t> cpu(){int w=openbw_framebuffer_width(),h=openbw_framebuffer_height();std::vector<uint8_t> result(size_t(w)*h*4);const auto hash=simulation_hash158();render_world_pixels(result.data(),w*4,w,h,0);need(simulation_hash158()==hash,"Classic presentation changed simulation");++frames;return result;}
static void gpu(const std::vector<uint8_t>& expected){g_ui->external_minimap=true;g_ui->hd2_output_requested=true;g_ui->hd2_visible_height=openbw_framebuffer_height();const auto hash=simulation_hash158();{hd::SceneScope scope(&stardroid::gpu::scene());openbw_render(0);stardroid::gpu::scene().flush();}need(stardroid::gpu::valid(),"GPU frame failed");auto result=gpu132_read_texture(stardroid::gpu::world_texture(),stardroid::gpu::world_width(),stardroid::gpu::world_height());need(expected==result,"Full real-mission CPU/GPU composition differs");need(simulation_hash158()==hash,"GPU changed simulation");++frames;}
static size_t star_difference(){auto saved=g_ui->classic_stars157;auto with=cpu();g_ui->classic_stars157.clear();auto without=cpu();g_ui->classic_stars157=std::move(saved);size_t n=0;for(size_t i=0;i<with.size();i+=4)n+=!std::equal(with.begin()+i,with.begin()+i+3,without.begin()+i);return n;}
static void capture(const fs::path& file,const std::vector<uint8_t>& data){std::ofstream f(file,std::ios::binary);f<<"P6\n"<<openbw_framebuffer_width()<<' '<<openbw_framebuffer_height()<<"\n255\n";for(size_t i=0;i<data.size();i+=4)f.write((const char*)data.data()+i,3);}
static void visible(const char* label,const fs::path& out){for(int view=0;view<3;++view){openbw_resize(view==2?1040:640,view==2?640:480);openbw_set_view_scale(view==2?.5:1.);g_ui->screen_pos=view==0?bwgame::xy{288,3552}:bwgame::xy{640,480};g_ui->fog_player=view==0?1:-1;need(g_ui->classic_stars157.star_count()==425,"Original star artwork not loaded");const auto p=cpu();gpu(p);if(std::string(label)=="legacy")legacy_reference[view]=p;else need(p==legacy_reference[view],"Repaired Classic frame differs from original legacy rendering");const auto n=star_difference();need(n>0,"No visible stars in real production frame");++visibleCases;if(view==1)capture(out/(std::string(label)+".ppm"),p);std::cout<<"CASE "<<label<<" view="<<view<<" visibleStarPixels="<<n<<'\n';}}
static void catalog(const fs::path& dir,const fs::path& artwork){fs::create_directories(dir/"sd/tileset");fs::copy_file(artwork,dir/"sd/tileset/platform.spk",fs::copy_options::overwrite_existing);std::vector<uint8_t> mask(hd::body_count);for(size_t i=0;i<mask.size();++i)if(hd::bodies[i].modifier==10){mask[i]=1;break;}std::ofstream f(dir/"carbot-hidden-shadows.bin",std::ios::binary);f.write((const char*)mask.data(),mask.size());}
int main(int argc,char**argv){try{std::cout.setf(std::ios::unitbuf);need(argc==5,"args DATA FIXTURE_DIR INDEXED_SPK OUTPUT");Gpu132Egl egl;fs::path data=argv[1],fixture=argv[2],spk=argv[3],out=argv[4];fs::create_directories(out);catalog(fixture/"pack",spk);catalog(fixture/"pack/carbot-render141",spk);
 // Actual complete startup reads the legacy archive through load_all_image_data.
 mount(data,data/"patch_rt.mpq");init();visible("legacy",out);
 // Exact already-imported modern root SPK (SHA251178...) reproduces the old
 // silent failure through the normal MPQ resource loader, not helper injection.
 mount(data,fixture/"wrong-modern.mpq");init();need(!g_ui->classic_stars157.ready(),"HD atlas accepted as indexed SPK");g_ui->fog_player=-1;g_ui->screen_pos={640,480};need(star_difference()==0,"Missing-input negative control unexpectedly has stars");capture(out/"missing-before.ppm",cpu());gpu(cpu());++negativeControls;
 // Existing core data is kept. A reimport supplies the separate SD artwork.
 for(const fs::path& pack:{fixture/"pack",fixture/"pack/carbot-render141"}){
  need(set_hd2_sprites(pack.string(),false)>0,"Prepared Classic pack rejected");need(!std::atomic_load(&hd::active_pack),"Classic pack activated HD output");visible(pack.filename()=="pack"?"reimport":"carbot-sd",out);
  set_graphics_memory_profile133(hd::BASE133);need(set_hd2_sprites(pack.string(),true)>0,"HD activation failed");g_ui->fog_player=-1;g_ui->screen_pos={640,480};need(star_difference()==0,"Classic artwork leaked into HD route");++negativeControls;
  set_graphics_memory_profile133(hd::CLASSIC133);g_ui->release_hd2_memory133();need(set_hd2_sprites(pack.string(),false)>0,"In-game SD switch failed");visible("after-sd-toggle",out);
 }
 // Re-entering an existing imported game must load fallback during ui.init.
 close_game();init();visible("reload",out);
 // New core conversion gets the exact indexed artwork at the legacy lookup.
 mount(data,fixture/"correct-modern.mpq");init();visible("new-import",out);
 g_ui->fog_player=1;for(auto& tile:g_ui->st.tiles)tile.visible=tile.explored=255;need(star_difference()==0,"Changed unexplored fog concealment");gpu(cpu());
 auto& game=const_cast<bwgame::game_state&>(g_ui->game_st);game.tileset_index=0;g_ui->fog_player=-1;need(star_difference()==0,"Stars leaked to non-space tileset");game.tileset_index=1;
 close_game();stardroid::gpu::release();std::cout<<"RESULT {\"passed\":true,\"checks\":"<<checks<<",\"frames\":"<<frames<<",\"visibleCases\":"<<visibleCases<<",\"negativeControls\":"<<negativeControls<<",\"originalMission\":305,\"originalStars\":425,\"gpu\":\""<<egl.renderer()<<"\"}\n";return 0;
 }catch(std::exception&e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
