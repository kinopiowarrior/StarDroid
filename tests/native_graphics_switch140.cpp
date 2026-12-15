// Mixed presentation must not alter core-data or lockstep simulation hashes.
// One ordinary multiplayer map; host software GLES is not a handset test.
#include "gpu132_egl.h"
#define STARDROID_GPU_DIAGNOSTICS136 1
#include "../native/gpu_renderer.h"
#include "../native/runtime.cpp"
#include <iostream>
#include <filesystem>
namespace fs=std::filesystem;namespace hd=stardroid::remastered::live;
static void need(bool x,const char*s){if(!x)throw std::runtime_error(s);}
int main(int argc,char**argv){try{
 std::cout.setf(std::ios::unitbuf);need(argc==4,"args: DATA PACK MAP");Gpu132Egl egl;fs::path data=argv[1];
 open_archive(0,(data/"StarDat.mpq").string());open_archive(1,(data/"BrooDat.mpq").string());open_archive(2,(data/"patch_rt.mpq").string());
 const uint64_t assets=net_assets();int cases=0,frames=0,switches=0;uint64_t initial=0;std::vector<uint64_t> sequence;
 for(int mode=0;mode<6;++mode)for(int viewer=0;viewer<2;++viewer){
  close_game();const bool initialHD=mode==2||mode==3;
  set_graphics_memory_profile133(initialHD?hd::EXPANDED133:hd::CLASSIC133);
  const int loaded=set_hd2_sprites(mode>=2?argv[2]:"",initialHD);
  need(mode>=2?loaded>0:loaded==0,"Requested graphics pack unavailable");
  need(bool(std::atomic_load(&hd::active_pack))==initialHD,"Requested graphics mode was not active");
  open_archive(3,argv[3]);
  int races[8]={1,2,0,0,0,0,0,0},controllers[8]={1,1,0,0,0,0,0,0};
  configured_init(640,480,viewer,races,controllers,2,true,false,true);
  uint64_t h=net_hash();if(!cases)initial=h;need(h==initial,"Initial hashes differ by graphics mode/viewer");need(net_assets()==assets,"Graphics mode changed core hash");
  // Mirror NativeSurface.resizeWorld: zoom out enlarges the world viewport.
  openbw_resize(viewer?2080:640,viewer?960:480);openbw_set_view_scale(viewer?.5:1.);g_ui->hud_bottom_inset=viewer?208:104;
  need(net_hash()==h,"Viewport changed simulation hash");
  for(int frame=0;frame<12;++frame){
   h=net_hash();
   if(mode>=4&&(frame==2||frame==5||frame==8||frame==11)){
    const bool enable=frame==2||frame==8;
    set_graphics_memory_profile133(enable?hd::EXPANDED133:hd::CLASSIC133);
    if(!enable){trim_graphics_memory133();stardroid::gpu::trim_hd_resources();}
    need(set_hd2_sprites(argv[2],enable)>0,"Switch lost installed HD pack");
    need(bool(std::atomic_load(&hd::active_pack))==enable,"Mode switch failed");
    need(net_hash()==h&&net_assets()==assets,"Mode switch changed synchronized state");
    auto stats=graphics_memory_stats136();need(stats[0]==136,"Missing cache counters");
    if(!enable){
     for(int i:{3,4,5,6,12,13,14,15,16,17,18,19,20,21,22,26,27,28,31})need(stats[i]==0,"Classic retained HD cache data or budget");
    }else need(stats[4]>0&&stats[13]>0&&stats[19]>0,"HD budgets were not restored");
    ++switches;
   }
   const bool enabled=bool(std::atomic_load(&hd::active_pack));
   int w=openbw_framebuffer_width(),height=openbw_framebuffer_height();
   if(mode%2){g_ui->external_minimap=true;g_ui->hd2_output_requested=true;g_ui->hd2_visible_height=hd::hud_visible_rows(height,true);hd::SceneScope scope(&stardroid::gpu::scene());openbw_render(0);stardroid::gpu::scene().flush();need(stardroid::gpu::valid(),"Invalid GPU frame");}
   else{int density=enabled&&!viewer?2:1;std::vector<uint8_t>p(size_t(w)*height*density*density*4);render_world_pixels(p.data(),w*density*4,w*density,height*density,0);}
   need(net_hash()==h,"Drawing changed simulation hash");
   std::array<std::vector<uint8_t>,8> inputs;net_apply_all(inputs);for(int k=0;k<4;++k)net_step();
   if(!cases)sequence.push_back(net_hash());else need(sequence[frame]==net_hash(),"Later simulation hashes differ");++frames;
  }
  std::cout<<"CASE mode="<<mode<<" viewer="<<viewer<<" initial="<<initial<<" assets="<<assets<<" final="<<net_hash()<<'\n';++cases;
 }
 close_game();stardroid::gpu::release();std::cout<<"RESULT {\"passed\":true,\"cases\":"<<cases<<",\"renderedFrames\":"<<frames<<",\"modeSwitches\":"<<switches<<",\"simulationFramesPerCase\":48,\"initialHash\":"<<initial<<",\"assetsHash\":"<<assets<<"}\n";
 return 0;
 }catch(std::exception&e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
