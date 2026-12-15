// Execute the actual Terrain::draw -> GLES path against the retained CPU water
// implementation. All fixtures are authored synthetic DDS files, not game art.
#define main retained_gpu132_main
#include "native_gpu132.cpp"
#undef main
#include <chrono>
#include <cstdlib>
#include <fstream>
#include <filesystem>

static void save165(const std::string& name,const Bytes& bytes){
 if(const char* path=std::getenv("WATER165_CAPTURES")){
  std::ofstream f(std::string(path)+"/"+name+".rgba",std::ios::binary);
  f.write(reinterpret_cast<const char*>(bytes.data()),bytes.size());need(bool(f),"capture failed");
 }
}
struct Scenario165{
 std::string name;int width=96,height=80,visible=71;unsigned frame=0;int cameraX=0,cameraY=0;
 bool effects=true,lights=false,field=false,adaptive=false,heat=false;int tile=0,crop=32;bool edge=false,offscreen=false;
};
static Bytes downsample165(const Bytes& source,int width,int height){
 Bytes out(size_t(width)*height*4);
 for(int y=0;y<height;++y)for(int x=0;x<width;++x)for(int c=0;c<4;++c)
  out[(size_t(y)*width+x)*4+c]=source[(size_t(y*2+1)*width*2+x*2+1)*4+c];
 return out;
}
static Bytes render165(hd::Terrain& terrain,const Scenario165&s,bool useGpu,bool capture=true){
 hd::enhanced_effects.store(s.effects);gpu::set_lighting_test163(s.field);gpu::set_optimization_test(s.adaptive,s.adaptive?.5f:1.f);
 Frame f(useGpu,true,s.width,s.height,s.visible);hd::SceneScope scene(useGpu?&gpu::scene():nullptr);
 hd::LightingFrame lights;lights.reset(s.width*2,s.height*2);
 if(s.lights)for(int i=0;i<6;++i)lights.add({float(16+i*31),float(27+i*17),140,.16f,.22f,.12f,.25f});
 hd::LightingScope scope(s.lights?&lights:nullptr);
 terrain.begin_frame(s.frame,s.cameraX,s.cameraY,4096);
 const int begin=s.edge?-11:0;
 for(int y=begin;y<(s.offscreen?1:s.visible);y+=32)for(int x=s.offscreen?s.width+32:begin;x<(s.offscreen?s.width+33:s.width);x+=32)
  need(terrain.draw(s.tile,false,x,y,s.crop,s.crop,f.detail,palette,wpe.data(),f.indexed.data(),f.pitch,s.width,s.height),"terrain draw failed");
 if(useGpu){f.detail.finish_gpu();need(gpu::valid(),"GPU invalid after water");if(!capture){glFinish();need(glGetError()==GL_NO_ERROR,"water benchmark GL error");return{};}
  auto out=gpu132_read_texture(gpu::world_texture(),gpu::world_width(),gpu::world_height());out.resize(size_t(gpu::world_width())*s.visible*gpu::statistics().world_density*4);return out;}
 auto out=f.output();return s.adaptive?downsample165(out,s.width,s.visible):out;
}
static void stats165(const char*tag,const gpu::Statistics&before,const gpu::Statistics&after,uint64_t beforePixels,uint64_t beforeHeat,const Scenario165&s,double milliseconds=0){
 std::cout<<tag<<" {\"name\":\""<<s.name<<"\",\"width\":"<<s.width<<",\"height\":"<<s.height<<",\"frame\":"<<s.frame
 <<",\"adaptive\":"<<(s.adaptive?"true":"false")<<",\"lightingTest\":"<<(s.field?"true":"false")<<",\"lights\":"<<(s.lights?"true":"false")
 <<",\"cpuWaterPixels\":"<<hd::water165_cpu_pixels-beforePixels<<",\"cpuHeatPixels\":"<<hd::water165_heat_pixels-beforeHeat
 <<",\"uploads\":"<<after.uploads-before.uploads<<",\"uploadedBytes\":"<<after.uploaded_bytes-before.uploaded_bytes
 <<",\"cacheBytes\":"<<after.hd_asset_bytes<<",\"cacheLimit\":"<<after.hd_asset_limit<<",\"density\":"<<after.world_density
 <<",\"hostSoftwareGlesMs\":"<<milliseconds
 <<",\"gpuWaterDraws\":"<<after.water_draws-before.water_draws<<",\"gpuWaterFragmentSamples\":"<<after.water_fragment_samples-before.water_fragment_samples
 <<",\"waterImageUploads\":"<<after.water_image_uploads-before.water_image_uploads<<",\"waterImageUploadedBytes\":"<<after.water_image_uploaded_bytes-before.water_image_uploaded_bytes<<",\"waterFallback\":"<<(after.water_fallback?"true":"false")

#ifndef RENDER165_BASELINE
 <<",\"gpuHeatDraws\":"<<after.heat_draws-before.heat_draws<<",\"gpuHeatFragmentSamples\":"<<after.heat_fragment_samples-before.heat_fragment_samples
#endif
 <<"}\n";
}
static void water_suite165(const std::string& root){
 hd::Terrain water,heat;water.select(root,0);heat.select(root,3);
 need(water.water_enabled()&&!water.heat_enabled(),"water fixture not enabled");need(heat.water_enabled()&&heat.heat_enabled(),"heat fixture not enabled");
 std::vector<Scenario165> scenarios;
 for(unsigned phase:{0u,1u,2u,11u,48u,97u,100000u,117589u,0u}){Scenario165 s;s.name="phase-"+std::to_string(phase)+"-"+std::to_string(scenarios.size());s.frame=phase;scenarios.push_back(s);}
 for(int camera:{-13,31,129,4077,8177}){Scenario165 s;s.name="camera-"+std::to_string(camera);s.frame=39;s.cameraX=camera;s.cameraY=camera/2;scenarios.push_back(s);}
 {Scenario165 s;s.name="partial-alpha";s.tile=1;s.frame=11;scenarios.push_back(s);}
 {Scenario165 s;s.name="unmapped-dry";s.tile=2;s.frame=19;scenarios.push_back(s);}
 {Scenario165 s;s.name="full-mask";s.tile=3;s.frame=72;scenarios.push_back(s);}
 {Scenario165 s;s.name="clipped-origin";s.edge=true;s.frame=2;scenarios.push_back(s);}
 {Scenario165 s;s.name="cropped-tile";s.crop=19;s.frame=3;scenarios.push_back(s);}
 {Scenario165 s;s.name="effects-off";s.effects=false;s.frame=97;scenarios.push_back(s);}
 {Scenario165 s;s.name="offscreen";s.offscreen=true;s.frame=37;scenarios.push_back(s);}
 {Scenario165 s;s.name="dynamic-lights";s.lights=true;s.frame=7;scenarios.push_back(s);}
 {Scenario165 s;s.name="adaptive-density1";s.adaptive=true;s.frame=2;scenarios.push_back(s);}
 {Scenario165 s;s.name="adaptive-camera";s.adaptive=true;s.cameraX=117;s.cameraY=33;s.frame=3;scenarios.push_back(s);}
 for(bool adaptive:{false,true}){Scenario165 s;s.name=adaptive?"field-adaptive":"field-full";s.field=true;s.lights=true;s.adaptive=adaptive;s.frame=49;scenarios.push_back(s);}
 const auto waterScenarios=scenarios;
 for(const auto& base:waterScenarios){Scenario165 s=base;s.name="heat-"+base.name;s.heat=true;scenarios.push_back(s);}
 Bytes prior;
 for(const auto&s:scenarios){
  auto&terrain=s.heat?heat:water;const auto cpu=render165(terrain,s,false);const auto before=gpu::statistics();const auto pc=hd::water165_cpu_pixels,hc=hd::water165_heat_pixels;
  const auto accelerated=render165(terrain,s,true);save165(s.name,accelerated);save165(s.name+"-cpu",cpu);
  // The separately opted-in light-field approximation has its own quality gate
  // in lighting163. Compare it directly with delivered163 in the runner.
  if(!s.field)compare(s.name,cpu,accelerated,s.lights?3:1);
  stats165("WORK",before,gpu::statistics(),pc,hc,s);
  need(gpu::statistics().hd_asset_bytes<=gpu::statistics().hd_asset_limit,"water exceeded shared GPU cache budget");
 }
 {Scenario165 h;h.heat=true;h.frame=11;h.name="heat-pause";const auto paused=render165(heat,h,true);const auto before=gpu::statistics();const auto pc=hd::water165_cpu_pixels,hc=hd::water165_heat_pixels;need(paused==render165(heat,h,true),"paused heat changed");stats165("HEAT_REUSE",before,gpu::statistics(),pc,hc,h);h.frame=48;need(paused!=render165(heat,h,true),"heat not animating");h.frame=11;need(paused==render165(heat,h,true),"heat rewind changed");gpu::trim_hd_resources();need(paused==render165(heat,h,true),"heat trim changed");heat.release();heat.select(root,3);need(paused==render165(heat,h,true),"heat reload stale");heat.select(root+"/alternate",3);const auto alternateCpu=render165(heat,h,false),alternate=render165(heat,h,true);need(alternate!=paused,"heat alternate asset stale");compare("heat-alternate",alternateCpu,alternate,1);save165("heat-alternate",alternate);save165("heat-alternate-cpu",alternateCpu);heat.select(root,3);need(paused==render165(heat,h,true),"heat return asset stale");}
 Scenario165 repeat;repeat.name="pause";repeat.frame=11;const auto paused=render165(water,repeat,true);const auto before=gpu::statistics();const auto pc=hd::water165_cpu_pixels,hc=hd::water165_heat_pixels;
 need(paused==render165(water,repeat,true),"paused water changed");stats165("REUSE",before,gpu::statistics(),pc,hc,repeat);
 repeat.frame=48;const auto forward=render165(water,repeat,true);need(forward!=paused,"water animation not moving");repeat.frame=11;need(paused==render165(water,repeat,true),"water rewind changed frame pixels");
 gpu::trim_hd_resources();need(paused==render165(water,repeat,true),"trim did not restore water pixels");
 water.release();water.select(root,0);need(paused==render165(water,repeat,true),"terrain reload used stale texture identity");
 water.select(root+"/alternate",0);const auto alternateCpu=render165(water,repeat,false),alternate=render165(water,repeat,true);
 need(alternate!=paused,"alternate fixture did not change source image");compare("asset-reload-alternate",alternateCpu,alternate,1);save165("asset-reload-alternate",alternate);save165("asset-reload-alternate-cpu",alternateCpu);
 water.select(root,0);need(paused==render165(water,repeat,true),"return to original assets reused stale textures");
 // Cache pressure must not evict borrowed water textures between binding and
 // submission. Keep a large prior transient plus many immutable sprite poses.
 {std::vector<std::unique_ptr<Fixture>> pressure;Frame frame(true,true,96,80,71);
  for(int i=0;i<12;++i){pressure.emplace_back(std::make_unique<Fixture>(1024,false));frame.draw(pressure.back()->pose,4,4);}
  Fixture transient(2048,false);transient.pose.gpu_identity=0;frame.draw(transient.pose,4,4);frame.detail.finish_gpu();glFinish();
  need(gpu::statistics().hd_transient_bytes>0,"pressure fixture did not retain transient");
  need(gpu::statistics().hd_asset_bytes<=gpu::statistics().hd_asset_limit,"pressure setup exceeded shared budget");}
 const auto pressure=render165(water,repeat,true);need(paused==pressure,"water changed after large transient/cache pressure");save165("cache-pressure",pressure);
 need(gpu::statistics().hd_asset_bytes<=gpu::statistics().hd_asset_limit,"water cache pressure exceeded shared budget");

 // Test the largest admitted normal maps and animation wrap in the same
 // bounded shared GPU cache, after transient pressure.
 {hd::Terrain maximum;maximum.select(root+"/maximum",0);need(maximum.water_enabled(),"maximum normal fixture missing");
  for(unsigned phase:{0u,2u,4u,6u,8u,10u,12u,14u}){Scenario165 s;s.name="maximum-normal-"+std::to_string(phase);s.frame=phase;
   const auto cpu=render165(maximum,s,false),actual=render165(maximum,s,true);compare(s.name,cpu,actual,1);save165(s.name,actual);save165(s.name+"-cpu",cpu);
   need(gpu::statistics().hd_asset_bytes<=gpu::statistics().hd_asset_limit,"maximum normal cache exceeded limit");}
 }
 // Only the exact same terrain/model configuration changes between timings.
 // Finish waits for real GLES execution; readback is outside the timed path.
 if(!std::getenv("WATER165_FALLBACK"))for(bool heatMode:{false,true})for(int width:{192,512})for(int flags=0;flags<4;++flags){
  Scenario165 s;s.width=width;s.height=s.visible=width==192?128:384;s.frame=48;s.field=flags&2;s.adaptive=flags&1;s.lights=true;s.heat=heatMode;s.name=std::string(heatMode?"heat-bench-":"water-bench-")+std::to_string(width)+"-"+std::to_string(flags);auto& subject=heatMode?heat:water;
  for(int i=0;i<2;++i)render165(subject,s,true,false);
  std::vector<double> samples;gpu::Statistics first,last;uint64_t pixels=0,heatPixels=0;
  for(int i=0;i<5;++i){first=gpu::statistics();pixels=hd::water165_cpu_pixels;heatPixels=hd::water165_heat_pixels;const auto start=std::chrono::steady_clock::now();render165(subject,s,true,false);samples.push_back(std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count());last=gpu::statistics();}
  std::sort(samples.begin(),samples.end());stats165("BENCH",first,last,pixels,heatPixels,s,samples[2]);
 }
 // A moving camera and new normal frame each render must also stay bounded.
 Scenario165 animate;animate.width=512;animate.height=animate.visible=384;animate.name="animated-far";animate.lights=true;
 for(unsigned i=0;i<12;++i){animate.frame=i*2+1;animate.cameraX=int(i)*13;animate.cameraY=int(i)*7;const auto before=gpu::statistics();const auto p=hd::water165_cpu_pixels,h=hd::water165_heat_pixels;
  auto start=std::chrono::steady_clock::now();render165(water,animate,true,false);auto elapsed=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();stats165("ANIMATION",before,gpu::statistics(),p,h,animate,elapsed);
  need(gpu::statistics().hd_asset_bytes<=gpu::statistics().hd_asset_limit,"animated water cache unbounded");}
 hd::enhanced_effects.store(true);gpu::set_optimization_test(false,1.f);gpu::set_lighting_test163(false);
 std::cout<<"CACHE {\"pausedExact\":true,\"rewindExact\":true,\"trimExact\":true,\"terrainReloadExact\":true,\"sharedCacheBounded\":true,\"transientPressureExact\":true}\n";
}
#include "render165_extra.h"

int main(int argc,char**argv){try{
 std::cout.setf(std::ios::unitbuf);need(argc==2,"usage: water165 FIXTURE");palette.prepare(wpe.data());auto egl=std::make_unique<Gpu132Egl>();
 std::cout<<"DRIVER "<<egl->renderer()<<" | "<<egl->version()<<'\n';basic();std::cout<<"BASIC {\"cases\":"<<cases<<"}\n";water_suite165(argv[1]); extra_suite165(argv[1]);
 gpu::release();need(!gpu::valid(),"release retained water scene");egl.reset();egl=std::make_unique<Gpu132Egl>();
 hd::Terrain terrain,heat;terrain.select(argv[1],0);heat.select(argv[1],3);Scenario165 s;s.name="fresh-context";s.frame=7;auto a=render165(terrain,s,true);save165(s.name,a);auto h=render165(heat,s,true);save165("heat-fresh-context",h);Foliage165 fs;fs.frame=24;auto foliage=foliage_render165(terrain,fs,true);save165("foliage-fresh-context",foliage);Fog165 fogState;fogState.cameraX=-19;fogState.cameraY=-37;fogState.mixed=true;const auto fog=fog_render165(fogState,true,true);save165("fog-fresh-context",fog);gpu::abandon();egl.reset();egl=std::make_unique<Gpu132Egl>();
 need(a==render165(terrain,s,true),"context loss changed water");need(h==render165(heat,s,true),"context loss changed heat");need(foliage==foliage_render165(terrain,fs,true),"context loss changed foliage");need(fog==fog_render165(fogState,true,true),"context loss changed fog");gpu::release();need(glGetError()==GL_NO_ERROR,"final GLES error");
 std::cout<<"RESULT {\"passed\":"<<(failures?"false":"true")<<",\"checks\":"<<checks<<",\"cases\":"<<cases<<",\"realGLES\":true,\"physicalAndroidTested\":false,\"contextRecoveryExact\":true,\"results\":[";
 for(size_t i=0;i<results.size();++i){const auto&r=results[i];if(i)std::cout<<',';std::cout<<"{\"name\":\""<<r.name<<"\",\"maxChannelDelta\":"<<r.maxDelta<<",\"changedChannels\":"<<r.changed<<",\"meanAbsoluteDelta\":"<<r.mean<<",\"tolerance\":"<<r.tolerance<<'}';}
 std::cout<<"]}\n";return failures?1:0;
 }catch(const std::exception&e){std::cerr<<"FAIL "<<e.what()<<'\n';gpu::release();return 1;}}
