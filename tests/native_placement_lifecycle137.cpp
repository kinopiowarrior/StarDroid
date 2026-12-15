// Replay exact command/frame/resize traces emitted by the production Java
// onTouchEvent/touch/reset methods; assert the actual engine draws each ghost.
#include "gpu132_egl.h"
#include "../native/gpu_renderer.h"
#define main retained_toggle127_main
#include "native_hd2_toggle127.cpp"
#undef main
#include <fstream>
#include <sstream>
static unsigned frames137=0,visible137=0,scenarios137=0;
static fs::path captures137;
static std::vector<uint8_t> render137(bool gpu,bool hdMode){
 const auto before=world();const auto orders=g_ui->outgoing;const int frame=g_ui->st.current_frame;
 const int w=openbw_framebuffer_width(),h=openbw_framebuffer_height(),shown=hd::hud_visible_rows(h,true),scale=hdMode?2:1;
 std::vector<uint8_t> pixels;
 if(gpu){g_ui->external_minimap=true;g_ui->hd2_output_requested=true;g_ui->hd2_visible_height=shown;hd::SceneScope scope(&stardroid::gpu::scene());openbw_render(0);stardroid::gpu::scene().flush();need(stardroid::gpu::valid(),"GPU ghost frame invalid");pixels=gpu132_read_texture(stardroid::gpu::world_texture(),stardroid::gpu::world_width(),stardroid::gpu::world_height());}
 else{pixels.resize(size_t(w)*h*scale*scale*4);render_world_pixels(pixels.data(),w*scale*4,w*scale,h*scale,0);pixels.resize(size_t(w)*shown*scale*scale*4);}
 need(before==world()&&orders==g_ui->outgoing&&frame==g_ui->st.current_frame,"Preview changed simulation/commands");++frames137;return pixels;
}
static void assert_visible137(int x,int y,bool hdMode,int scenario,UnitTypes building){
 need(g_ui->mouse_x==x&&g_ui->mouse_y==y,"Java/native pointer trajectory mismatch");
 const auto*pending=g_ui->pending_build;need(pending,"Interruption cancelled native placement");
 need(g_ui->outgoing.empty(),"Interruption committed native command");
 g_ui->pending_build=nullptr;auto absent=render137(false,hdMode);g_ui->pending_build=pending;
 auto cpu=render137(false,hdMode),gpu=render137(true,hdMode);
 need(absent.size()==cpu.size()&&cpu.size()==gpu.size(),"Ghost render dimensions mismatch");
 unsigned ink=0,maximum=0;
 for(size_t i=0;i<cpu.size();i++){ink+=cpu[i]!=absent[i];maximum=std::max(maximum,unsigned(std::abs(int(cpu[i])-int(gpu[i]))));}
 need(ink>100,"Pending build/buttons would remain but actual rendered ghost is absent");
 need(maximum<=(hdMode?3u:0u),"CPU/GPU ghost pixels differ");++visible137;
 if(scenario==1||scenario==9){fs::create_directories(captures137);std::ofstream image(captures137/(std::to_string(int(building))+"-hd"+std::to_string(hdMode)+"-scenario"+std::to_string(scenario)+".ppm"),std::ios::binary);image<<"P6\n"<<openbw_framebuffer_width()*(hdMode?2:1)<<" "<<hd::hud_visible_rows(openbw_framebuffer_height(),true)*(hdMode?2:1)<<"\n255\n";for(size_t i=0;i<cpu.size();i+=4)image.write(reinterpret_cast<const char*>(cpu.data()+i),3);}
}
int main(int argc,char**argv){try{
 std::cout.setf(std::ios::unitbuf);need(argc==5,"Usage: placement_lifecycle137 DATA PACK MAP TRACE");
 Gpu132Egl egl;fs::path data=argv[1],map=argv[3];pack_path=argv[2];
 open_archive(0,(data/"StarDat.mpq").string());open_archive(1,(data/"BrooDat.mpq").string());open_archive(2,(data/"patch_rt.mpq").string());
 need(set_hd2_sprites(pack_path,false)==999,"Incomplete graphics pack");original_pack=std::atomic_load(&hd::prepared_pack);hd::enhanced_effects.store(false);
 captures137=fs::path(argv[4]).parent_path()/"native-captures";
 std::ifstream stream(argv[4]);need(bool(stream),"Missing Java command trace");std::string text((std::istreambuf_iterator<char>(stream)),{});
 for(auto building:{UnitTypes::Terran_Barracks,UnitTypes::Protoss_Pylon,UnitTypes::Zerg_Hatchery})for(bool hdMode:{false,true}){
  std::istringstream lines(text);std::string line;int id=0;
  while(std::getline(lines,line)){
   std::istringstream row(line);char type;row>>type;
   if(type=='S'){
    row>>id;local_setup(map);openbw_resize(1040,480);openbw_set_view_scale(1);g_ui->fog_player=0;g_ui->my_player=0;g_ui->hud_bottom_inset=104;g_ui->host_controls_edge_scroll=true;openbw_set_external_cursor(1);
    for(auto&t:g_ui->st.tiles){t.visible=0;t.explored=0;}
    auto*u=worker(0);need(u,"No selected builder");if(building!=UnitTypes::Terran_Barracks){const auto type=building==UnitTypes::Protoss_Pylon?UnitTypes::Protoss_Probe:UnitTypes::Zerg_Drone;u=g_ui->create_completed_unit(g_ui->get_unit_type(type),u->sprite->position+xy(64,64),0);need(u,"Could not create race builder");g_ui->set_sprite_visibility(u->sprite,255);}g_ui->current_selection_clear();g_ui->current_selection_add(u);g_ui->clear_pending();g_ui->pending_build=g_ui->get_unit_type(building);g_ui->outgoing.clear();mode(hdMode);++scenarios137;
   }else if(type=='C'){int op,a,b,c,d;row>>op>>a>>b>>c>>d;command(op,a,b,c,d);}
   else if(type=='R'){int w,h;double z;row>>w>>h>>z;openbw_resize(w,h);openbw_set_view_scale(z);}
   else if(type=='F'){render137(false,hdMode);}
   else if(type=='V'){int x,y;row>>x>>y;assert_visible137(x,y,hdMode,id,building);}
   else throw std::runtime_error("Bad Java trace record");
  }
  std::cout<<"PASS actual ghost race_type="<<int(building)<<" hd="<<hdMode<<" touch/focus/CANCEL/orphan-UP/gap/unused-console/resize native trace\n";
 }
 close_game();stardroid::gpu::release();
 std::cout<<"RESULT {\"passed\":true,\"checks\":"<<checks<<",\"scenarios\":"<<scenarios137<<",\"ghostChecks\":"<<visible137<<",\"frames\":"<<frames137<<",\"realGLES\":true}\n";
 }catch(const std::exception&e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
