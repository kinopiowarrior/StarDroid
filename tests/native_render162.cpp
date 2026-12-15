// Synthetic raster/submission probe; compiled only in private source copies.
#define main retained_gpu132_main
#include "native_gpu132.cpp"
#undef main
#include <chrono>
#include <fstream>
extern uint64_t copies160,copyPixels160;
using Clock160=std::chrono::steady_clock;
static double median160(std::vector<double> v){std::sort(v.begin(),v.end());return v[v.size()/2];}
#include "native_render_adaptive162.h"
int main(int argc,char**argv){try{
 need(argc==2,"render162 SYNTHETIC_PACK");std::cout.setf(std::ios::unitbuf);
 auto egl=std::make_unique<Gpu132Egl>();palette.prepare(wpe.data());
#ifndef RENDER_BASELINE162
 const bool enabled=std::getenv("RENDER162_ON")!=nullptr;gpu::set_optimization_test(enabled,1.f);
#endif
 std::cout<<"DRIVER "<<egl->renderer()<<'\n';
 basic(); // Retained blending/order/material/fog/resize/Classic cases.
 hd::Terrain terrain;terrain.select(argv[1],1);need(terrain.tile_count()==3&&terrain.stars_enabled(),"Fixture missing");
 Fixture actor(39,true,true);
 std::array<uint8_t,32*256> dark{};
 for(unsigned light=0;light<32;++light)for(unsigned i=0;i<256;++i)
  dark[light*256+i]=palette.index((wpe[i*4]*light+15)/31,(wpe[i*4+1]*light+15)/31,(wpe[i*4+2]*light+15)/31);
 auto render=[&](Frame& f,int mode,bool fog,bool effects){
  hd::SceneScope sceneScope162(f.useGPU?&gpu::scene():nullptr);
  std::fill(f.indexed.begin(),f.indexed.end(),0);hd::enhanced_effects.store(effects);terrain.begin_frame(23,7,3,4096);
  hd::LightingFrame lights;if(effects){lights.reset(f.w*2,f.shown*2);lights.add({91,73,180,.5f,.8f,.3f,1.1f});}
  hd::LightingScope scope(effects?&lights:nullptr);
#ifndef RENDER_BASELINE162
  if(f.useGPU&&terrain.begin_star_occlusion162(f.w,f.h))
    for(int row=0;row*32-3<f.shown;++row)for(int column=0;column*32-7<f.w;++column){
      unsigned id=mode==0?1:mode==3?((column+row)%4==0?1:0):mode==4?2:0;
      if(mode==4&&((column+row)%5==0))id=99999;
      terrain.star_opaque_tile162(id,column,row);
    }
#endif
  if(mode>=2)terrain.draw_stars(f.detail,palette,wpe.data(),f.indexed.data(),f.pitch,f.w,f.h);
  for(int y=-3;y<f.shown;y+=32)for(int x=-7;x<f.w;x+=32){
   const int column=(x+7)/32,row=(y+3)/32;
   unsigned id=mode==0?1:mode==3?((column+row)%4==0?1:0):mode==4?2:0;
   if(mode==4&&((column+row)%5==0))id=99999;
   const int left=std::max(0,x),right=std::min(f.w,x+32),top=std::max(0,y),bottom=std::min(f.shown,y+32);
   for(int yy=top;yy<bottom;++yy)f.write(left,yy,right-left,id?22:0,true);
   need(terrain.draw(id,false,x,y,32,32,f.detail,palette,wpe.data(),f.indexed.data(),f.pitch,f.w,f.h)==(id!=99999),"Unexpected terrain fallback");
   if(mode==4&&((column+row)%5==0)){
    need(terrain.draw(0,true,x,y,13,19,f.detail,palette,wpe.data(),f.indexed.data(),f.pitch,f.w,f.h),"Empty creep failed");
   }
  }
  if(effects)for(int i=0;i<6;++i)f.draw(actor.pose,35+i*37,31+i*13);
  if(fog){f.detail.begin_fog();for(int y=0;y<f.shown;++y)for(int x=0;x<f.w;++x){
   const unsigned light=(x/11+y/13)%32;f.detail.fog(x,y,light);auto& px=f.indexed[size_t(y)*f.pitch+x];px=dark[light*256+px];
  }f.detail.end_fog(dark.data());}
 };
 const char* names[]={"opaque","void","stars_void","stars_mixed","stars_partial_fallback"};
 for(int zoom:{100,75,50})for(int mode=0;mode<5;++mode)for(int flags=0;flags<4;++flags){
  const int w=160*100/zoom,h=112*100/zoom,shown=h-17;
  const auto label=std::string(names[mode])+"-z"+std::to_string(zoom)+"-f"+std::to_string(flags);
  run(label,[&](Frame& f){render(f,mode,flags&1,flags&2);},flags&2?3:0,true,w,h,shown);
 }
 for(int zoom:{100,75,50})for(int mode:{0,1,2,3}){
  const int w=1040*100/zoom,h=480*100/zoom,shown=hd::hud_visible_rows(h,true);
  uint64_t draws=0,uploads=0,bytes=0,copies=0,pixels=0;std::vector<double> cpuTimes,gpuTimes;gpu::Statistics last{};
  for(int sample=-2;sample<5;++sample){auto before=gpu::statistics();const auto copyBefore=copies160,pixelsBefore=copyPixels160;
   auto start=Clock160::now();Frame f(true,true,w,h,shown);render(f,mode,false,false);f.detail.finish_gpu();glFinish();auto end=Clock160::now();last=gpu::statistics();
   if(sample>=0){draws+=last.draws-before.draws;uploads+=last.uploads-before.uploads;bytes+=last.uploaded_bytes-before.uploaded_bytes;copies+=copies160-copyBefore;pixels+=copyPixels160-pixelsBefore;gpuTimes.push_back(std::chrono::duration<double,std::milli>(end-start).count());}
  }
  for(int sample=-1;sample<3;++sample){auto start=Clock160::now();Frame f(false,true,w,h,shown);render(f,mode,false,false);auto result=f.output();need(!result.empty(),"CPU output absent");auto end=Clock160::now();if(sample>=0)cpuTimes.push_back(std::chrono::duration<double,std::milli>(end-start).count());}
  std::cout<<"BENCH {\"mode\":\""<<names[mode]<<"\",\"zoomPercent\":"<<zoom<<",\"width\":"<<w<<",\"height\":"<<h<<",\"shownRows\":"<<shown
   <<",\"hdTargetPixels\":"<<uint64_t(w)*shown*4<<",\"worldTargetBytes\":"<<last.world_target_bytes<<",\"draws\":"<<draws/5<<",\"uploads\":"<<uploads/5<<",\"uploadedBytes\":"<<bytes/5<<",\"copies\":"<<copies/5<<",\"copiedPixels\":"<<pixels/5
   <<",\"gpuAssetBytes\":"<<last.hd_asset_bytes<<",\"gpuCacheLimit\":"<<last.hd_asset_limit<<",\"hostCpuMedianMs\":"<<median160(cpuTimes)<<",\"hostSoftwareGlesMedianMs\":"<<median160(gpuTimes)<<"}\n";
 }
 for(int profile:{hd::BASE133,hd::EXPANDED133}){hd::active_memory_profile133.store(profile);
  Frame f(true,true,2080,960,hd::hud_visible_rows(960,true));const auto before=gpu::statistics();const auto c=copies160;render(f,2,false,false);f.detail.finish_gpu();glFinish();const auto after=gpu::statistics();
  std::cout<<"CACHE {\"profile\":"<<profile<<",\"draws\":"<<after.draws-before.draws<<",\"uploads\":"<<after.uploads-before.uploads<<",\"bytes\":"<<after.uploaded_bytes-before.uploaded_bytes<<",\"copies\":"<<copies160-c<<",\"assetBytes\":"<<after.hd_asset_bytes<<",\"limit\":"<<after.hd_asset_limit<<"}\n";
 }
 hd::active_memory_profile133.store(hd::BASE133);gpu::release();egl.reset();egl=std::make_unique<Gpu132Egl>();
 
#ifndef RENDER_BASELINE162
 gpu::set_optimization_test(enabled,1.f);
#endif
 run("new-context-space",[&](Frame& f){render(f,3,true,false);});gpu::abandon();egl.reset();egl=std::make_unique<Gpu132Egl>();
 
#ifndef RENDER_BASELINE162
 gpu::set_optimization_test(enabled,1.f);
#endif
 run("context-loss-space",[&](Frame& f){render(f,2,true,false);});gpu::release();
#ifndef RENDER_BASELINE162
 adaptive162(terrain,actor,render);
#endif
 std::cout<<"RESULT {\"passed\":"<<(failures?"false":"true")<<",\"checks\":"<<checks<<",\"cases\":"<<cases<<",\"hardwarePerformanceEvidence\":false}\n";
 return failures?1:0;
 }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
