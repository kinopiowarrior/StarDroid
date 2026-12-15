// Diagnostic only. Synthetic art exercises the unchanged production terrain/GLES path.
#define main retained_gpu132_main
#include "native_gpu132.cpp"
#undef main
#include <chrono>
#include <fstream>

extern uint64_t copies157, copyPixels157;
using Clock157=std::chrono::steady_clock;
static double median157(std::vector<double> v) {
 std::sort(v.begin(),v.end());return v[v.size()/2];
}
int main(int argc,char**argv) {try {
 need(argc==3,"usage: zoom157 SYNTHETIC_PACK CAPTURE_DIRECTORY");
 std::cout.setf(std::ios::unitbuf);Gpu132Egl egl;palette.prepare(wpe.data());
 std::cout<<"DRIVER "<<egl.renderer()<<"\n";
 hd::Terrain terrain;terrain.select(argv[1],1);
 need(terrain.tile_count()==2&&terrain.stars_enabled(),"Synthetic terrain/star fixture did not load");
 // No simulation, sprites, water or lighting. This isolates the platform path.
 hd::enhanced_effects.store(false);terrain.begin_frame(0,0,0,4096);
 auto render=[&](Frame&f,int mode) {
  // ui::update clears the indexed surface before stars/terrain each frame.
  std::fill(f.indexed.begin(),f.indexed.end(),0);
  if(mode>=2)terrain.draw_stars(f.detail,palette,wpe.data(),f.indexed.data(),f.pitch,f.w,f.h);
  for(int y=0;y<f.shown;y+=32)for(int x=0;x<f.w;x+=32) {
   bool opaque=mode==0||mode==3||(mode==4&&((x/32+y/32)%4==0));
   for(int row=y;row<std::min(y+32,f.shown);++row)
    f.write(x,row,std::min(32,f.w-x),opaque?22:0,true);
   need(terrain.draw(opaque?1:0,false,x,y,32,32,f.detail,palette,wpe.data(),f.indexed.data(),f.pitch,f.w,f.h),"Terrain fallback");
  }
 };
 const char* names[]={"opaque","void","stars_void","stars_opaque","stars_mixed"};
 for(int mode=0;mode<5;++mode) {
  // Exact small-scene CPU oracle; GPU captures never enter timed samples.
  Frame cpu(false,true,192,128,96);render(cpu,mode);auto expected=cpu.output();
  Frame accelerated(true,true,192,128,96);render(accelerated,mode);
  compare(std::string("platform-")+names[mode],expected,accelerated.output(),0);
 }
 for(int percent:{100,75,50})for(int mode=0;mode<5;++mode) {
  const int width=1040*100/percent,height=480*100/percent,shown=hd::hud_visible_rows(height,true);
  uint64_t draws=0,uploads=0,bytes=0,copies=0,copyPixels=0,readback=0;
  gpu::Statistics last{};std::vector<double> times;
  for(int sample=-2;sample<5;++sample) {
   const auto before=gpu::statistics();const auto copiesBefore=copies157,pixelsBefore=copyPixels157;
   const auto start=Clock157::now();
   Frame frame(true,true,width,height,shown);render(frame,mode);frame.detail.finish_gpu();glFinish();
   const auto end=Clock157::now();last=gpu::statistics();
   if(sample>=0) {
    times.push_back(std::chrono::duration<double,std::milli>(end-start).count());
    draws+=last.draws-before.draws;uploads+=last.uploads-before.uploads;
    bytes+=last.uploaded_bytes-before.uploaded_bytes;readback+=last.readback_pixels-before.readback_pixels;
    copies+=copies157-copiesBefore;copyPixels+=copyPixels157-pixelsBefore;
   }
  }
  need(readback==0,"Production performed CPU readback");
  const auto memory=terrain.memory_stats133();
  std::cout<<"BENCH {\"mode\":\""<<names[mode]<<"\",\"zoomPercent\":"<<percent
   <<",\"logicalWidth\":"<<width<<",\"logicalHeight\":"<<height<<",\"shownRows\":"<<shown
   <<",\"hdTargetPixels\":"<<uint64_t(width)*shown*4<<",\"worldTargetBytes\":"<<last.world_target_bytes
   <<",\"drawsPerFrame\":"<<draws/5<<",\"uploadsPerFrame\":"<<uploads/5
   <<",\"uploadedBytesPerFrame\":"<<bytes/5<<",\"gpuCopiesPerFrame\":"<<copies/5
   <<",\"copiedPixelsPerFrame\":"<<copyPixels/5<<",\"readbackPixels\":"<<readback
   <<",\"cachedPoses\":"<<last.hd_cached_poses<<",\"gpuAssetBytes\":"<<last.hd_asset_bytes
   <<",\"gpuCacheLimit\":"<<last.hd_asset_limit<<",\"terrainDecodedBytes\":"<<memory.decoded_bytes
   <<",\"hostSoftwareMedianMs\":"<<median157(times)<<",\"hostSoftwareSamplesMs\":[";
  for(size_t i=0;i<times.size();++i)std::cout<<(i?",":"")<<times[i];
  std::cout<<"]}\n";
 }
 // Same warm workload with larger cache. The work must be unchanged.
 for(int profile:{hd::BASE133,hd::EXPANDED133}) {
  hd::active_memory_profile133.store(profile);
  Frame frame(true,true,2080,960,hd::hud_visible_rows(960,true));
  auto before=gpu::statistics();auto previous=copies157;render(frame,2);frame.detail.finish_gpu();glFinish();
  auto after=gpu::statistics();
  std::cout<<"CACHE {\"profile\":"<<profile<<",\"draws\":"<<after.draws-before.draws
   <<",\"uploads\":"<<after.uploads-before.uploads<<",\"bytes\":"<<after.uploaded_bytes-before.uploaded_bytes
   <<",\"copies\":"<<copies157-previous<<",\"assetBytes\":"<<after.hd_asset_bytes
   <<",\"limit\":"<<after.hd_asset_limit<<"}\n";
 }
 hd::active_memory_profile133.store(hd::BASE133);
 Frame capture(true,true,320,192,160);render(capture,4);auto out=capture.output();
 std::ofstream ppm(std::string(argv[2])+"/synthetic-platform.ppm",std::ios::binary);
 ppm<<"P6\n640 320\n255\n";for(size_t i=0;i<out.size();i+=4)ppm.write(reinterpret_cast<char*>(out.data()+i),3);
 gpu::release();
 std::cout<<"RESULT {\"passed\":"<<(failures?"false":"true")<<",\"checks\":"<<checks
  <<",\"cpuGpuPixelCases\":"<<cases<<",\"hardwarePerformanceEvidence\":false}\n";
 return failures?1:0;
 }catch(const std::exception&e){std::cerr<<e.what()<<'\n';return 1;}}
