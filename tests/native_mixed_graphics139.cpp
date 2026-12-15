// Mixed presentation must not alter core-data or lockstep simulation hashes.
// One ordinary multiplayer map; host software GLES is not a handset test.
#include "gpu132_egl.h"
#include "../native/runtime.cpp"
#include "../native/gpu_renderer.h"
#include <iostream>
#include <filesystem>
namespace fs=std::filesystem;namespace hd=stardroid::remastered::live;
static void need(bool x,const char*s){if(!x)throw std::runtime_error(s);}
int main(int argc,char**argv){try{
 std::cout.setf(std::ios::unitbuf);need(argc==4,"args: DATA PACK MAP");Gpu132Egl egl;fs::path data=argv[1];
 open_archive(0,(data/"StarDat.mpq").string());open_archive(1,(data/"BrooDat.mpq").string());open_archive(2,(data/"patch_rt.mpq").string());
 const uint64_t assets=net_assets();int cases=0,frames=0;uint64_t initial=0;std::vector<uint64_t> sequence;
 for(int mode=0;mode<4;++mode)for(int viewer=0;viewer<2;++viewer){
  close_game();const int loaded=set_hd2_sprites(mode>=2?argv[2]:"",mode>=2);
  need(mode>=2?loaded>0:loaded==0,"Requested graphics pack unavailable");
  need(bool(std::atomic_load(&hd::active_pack))==(mode>=2),"Requested graphics mode was not active");
  open_archive(3,argv[3]);
  int races[8]={1,2,0,0,0,0,0,0},controllers[8]={1,1,0,0,0,0,0,0};
  configured_init(640,480,viewer,races,controllers,2,true,false,true);
  uint64_t h=net_hash();if(!cases)initial=h;need(h==initial,"Initial hashes differ by graphics mode/viewer");need(net_assets()==assets,"Graphics mode changed core hash");
  openbw_resize(viewer?1040:640,480);openbw_set_view_scale(viewer?.5:1.);g_ui->hud_bottom_inset=104;
  need(net_hash()==h,"Viewport changed simulation hash");
  for(int frame=0;frame<12;++frame){
   h=net_hash();int w=openbw_framebuffer_width(),height=openbw_framebuffer_height();
   if(mode%2){g_ui->external_minimap=true;g_ui->hd2_output_requested=true;g_ui->hd2_visible_height=hd::hud_visible_rows(height,true);hd::SceneScope scope(&stardroid::gpu::scene());openbw_render(0);stardroid::gpu::scene().flush();need(stardroid::gpu::valid(),"Invalid GPU frame");}
   else{int density=mode>=2?2:1;std::vector<uint8_t>p(size_t(w)*height*density*density*4);render_world_pixels(p.data(),w*density*4,w*density,height*density,0);}
   need(net_hash()==h,"Drawing changed simulation hash");
   std::array<std::vector<uint8_t>,8> inputs;net_apply_all(inputs);for(int k=0;k<4;++k)net_step();
   if(!cases)sequence.push_back(net_hash());else need(sequence[frame]==net_hash(),"Later simulation hashes differ");++frames;
  }
  std::cout<<"CASE mode="<<mode<<" viewer="<<viewer<<" initial="<<initial<<" assets="<<assets<<" final="<<net_hash()<<'\n';++cases;
 }
 close_game();stardroid::gpu::release();std::cout<<"RESULT {\"passed\":true,\"cases\":"<<cases<<",\"renderedFrames\":"<<frames<<",\"simulationFramesPerCase\":48,\"initialHash\":"<<initial<<",\"assetsHash\":"<<assets<<"}\n";
 }catch(std::exception&e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
