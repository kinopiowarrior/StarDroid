// Extra build165 tests call production TerrainFoliage, not a test renderer.
struct Foliage165 {std::string name;unsigned frame=0;int cameraX=0,cameraY=0,width=160,height=112;bool lights=false,adaptive=false,holes=false,effects=true,field=false;};
static Bytes foliage_render165(hd::Terrain& terrain,const Foliage165&s,bool useGpu,bool capture=true){
 hd::enhanced_effects.store(s.effects);gpu::set_lighting_test163(s.field);gpu::set_optimization_test(s.adaptive,s.adaptive?.5f:1.f);
 Frame f(useGpu,true,s.width,s.height,s.height);hd::SceneScope scene(useGpu?&gpu::scene():nullptr);
 hd::LightingFrame lights;lights.reset(s.width*2,s.height*2);if(s.lights){lights.add({42,51,150,.3f,.6f,.4f,.5f});lights.add({217,137,130,.6f,.2f,.8f,.7f});}hd::LightingScope scope(s.lights?&lights:nullptr);
 terrain.begin_frame(s.frame,s.cameraX,s.cameraY,4096);
 // Region edges and artificial creep holes are read only map eligibility;
 // this fixture does not query live units or change placement with visibility.
 auto query=[&](int x,int y){if(x<0||y<0||x>=64||y>=64||(s.holes&&((x+2*y)%7==0)))return -1;return (x/3+y/3)%4;};
 terrain.draw_foliage(query,f.detail,palette,wpe.data(),f.indexed.data(),f.pitch,s.width,s.height);
 if(useGpu){f.detail.finish_gpu();need(gpu::valid(),"GPU invalid after foliage");if(!capture){glFinish();need(glGetError()==GL_NO_ERROR,"foliage benchmark GL error");return{};}auto out=gpu132_read_texture(gpu::world_texture(),gpu::world_width(),gpu::world_height());out.resize(size_t(gpu::world_width())*s.height*gpu::statistics().world_density*4);return out;}
 auto out=f.output();return s.adaptive?downsample165(out,s.width,s.height):out;
}
static void foliage_stats165(const char* tag,const Foliage165&s,const gpu::Statistics& before,uint64_t beforePixels,uint64_t beforeBytes,double ms=0){const auto after=gpu::statistics();
 std::cout<<tag<<" {\"name\":\""<<s.name<<"\",\"frame\":"<<s.frame<<",\"width\":"<<s.width<<",\"height\":"<<s.height<<",\"cpuFoliagePixels\":"<<hd::foliage165_cpu_pixels-beforePixels<<",\"cpuScratchBytes\":"<<hd::foliage165_cpu_bytes-beforeBytes<<",\"uploads\":"<<after.uploads-before.uploads<<",\"uploadedBytes\":"<<after.uploaded_bytes-before.uploaded_bytes<<",\"cacheBytes\":"<<after.hd_asset_bytes<<",\"cacheLimit\":"<<after.hd_asset_limit<<",\"hostSoftwareGlesMs\":"<<ms
#ifndef RENDER165_BASELINE
 <<",\"gpuFoliageDraws\":"<<after.foliage_draws-before.foliage_draws<<",\"atlasUploads\":"<<after.foliage_atlas_uploads-before.foliage_atlas_uploads<<",\"atlasUploadedBytes\":"<<after.foliage_atlas_uploaded_bytes-before.foliage_atlas_uploaded_bytes<<",\"cpuMappingEntries\":"<<after.foliage_mapping_entries-before.foliage_mapping_entries<<",\"mappingUniformBytes\":"<<after.foliage_mapping_bytes-before.foliage_mapping_bytes
#endif
 <<"}\n";need(after.hd_asset_bytes<=after.hd_asset_limit,"foliage exceeded shared cache");
}
static void foliage_suite165(const std::string&root){
 hd::Terrain terrain;terrain.select(root,0);need(terrain.foliage_enabled(),"foliage fixture not loaded");
 std::vector<Foliage165> scenarios;
 for(unsigned frame:{0u,1u,2u,3u,12u,24u,73u,97u,100000u}){Foliage165 s;s.frame=frame;s.name="foliage-frame-"+std::to_string(frame);scenarios.push_back(s);}
 for(int camera:{-19,1,31,63,127,1979,2047}){Foliage165 s;s.frame=11;s.cameraX=camera;s.cameraY=camera/2;s.name="foliage-camera-"+std::to_string(camera);scenarios.push_back(s);}
 for(int flags=0;flags<16;++flags){Foliage165 s;s.frame=24;s.lights=flags&1;s.adaptive=flags&2;s.holes=flags&4;s.field=flags&8;s.name="foliage-flags-"+std::to_string(flags);scenarios.push_back(s);}
 {Foliage165 s;s.effects=false;s.name="foliage-disabled";scenarios.push_back(s);}
 for(const auto&s:scenarios){const auto cpu=foliage_render165(terrain,s,false);const auto before=gpu::statistics();const auto pc=hd::foliage165_cpu_pixels,bc=hd::foliage165_cpu_bytes;const auto out=foliage_render165(terrain,s,true);save165(s.name,out);save165(s.name+"-cpu",cpu);if(!s.field)compare(s.name,cpu,out,s.lights?3:0);foliage_stats165("FOLIAGE",s,before,pc,bc);}
 Foliage165 s;s.name="foliage-pause";s.frame=24;const auto fixed=foliage_render165(terrain,s,true);const auto before=gpu::statistics();const auto pc=hd::foliage165_cpu_pixels,bc=hd::foliage165_cpu_bytes;
 need(fixed==foliage_render165(terrain,s,true),"paused foliage changed");foliage_stats165("FOLIAGE_REUSE",s,before,pc,bc);s.frame=97;need(fixed!=foliage_render165(terrain,s,true),"foliage animation did not move");s.frame=24;need(fixed==foliage_render165(terrain,s,true),"foliage rewind changed");gpu::trim_hd_resources();need(fixed==foliage_render165(terrain,s,true),"foliage trim changed");terrain.release();terrain.select(root,0);need(fixed==foliage_render165(terrain,s,true),"foliage reload changed");
 terrain.select(root+"/alternate",0);need(terrain.foliage_enabled(),"alternate foliage missing");const auto alternate=foliage_render165(terrain,s,true);need(alternate!=fixed,"foliage alternate asset stale");compare("foliage-reload-alternate",foliage_render165(terrain,s,false),alternate,0);save165("foliage-reload-alternate",alternate);terrain.select(root,0);need(fixed==foliage_render165(terrain,s,true),"foliage return asset stale");
 if(!std::getenv("WATER165_FALLBACK"))for(bool field:{false,true})for(bool adaptive:{false,true}){s.field=field;s.width=512;s.height=384;s.adaptive=adaptive;s.lights=true;s.name=std::string(adaptive?"foliage-bench-density1":"foliage-bench-density2")+(field?"-field":"-direct");for(int i=0;i<2;++i)foliage_render165(terrain,s,true,false);std::vector<double> timings;gpu::Statistics b;uint64_t pixels=0,bytes=0;for(int i=0;i<5;++i){b=gpu::statistics();pixels=hd::foliage165_cpu_pixels;bytes=hd::foliage165_cpu_bytes;auto start=std::chrono::steady_clock::now();foliage_render165(terrain,s,true,false);timings.push_back(std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count());}std::sort(timings.begin(),timings.end());foliage_stats165("FOLIAGE_BENCH",s,b,pixels,bytes,timings[2]);}
 hd::enhanced_effects.store(true);gpu::set_optimization_test(false,1.f);gpu::set_lighting_test163(false);
 std::cout<<"FOLIAGE_CACHE {\"pausedExact\":true,\"rewindExact\":true,\"trimExact\":true,\"reloadExact\":true,\"alternateReloadExact\":true,\"cacheBounded\":true}\n";
}
static void foliage_mapping165(){
 Fixture atlas(96,true);atlas.pose.left=atlas.pose.top=0;for(auto& p:atlas.pixels)p.team=0;gpu::set_lighting_test163(false);gpu::set_optimization_test(false,1.f);
 int index=0;for(float scale:{.5f,2.f/3.f,.75f,1.f,1.125f,4.f/3.f,1.5f})for(float sway:{-1.5f,-.5f,0.f,.5f,1.5f}){
  const int cw=31,ch=29,cx=7,cy=9,w=std::max(1,int(std::round(cw*scale))),h=std::max(1,int(std::round(ch*scale)));
  auto render=[&](bool accelerated){Frame f(accelerated,true,65,49,43);hd::SceneScope scene(accelerated?&gpu::scene():nullptr);hd::DrawOptions light;light.flat_terrain_lighting=true;bool consumed=false;
#ifndef RENDER165_BASELINE
   if(accelerated){hd::FoliageSurface165 surface;surface.atlas=atlas.pose;surface.crop_x=cx;surface.crop_y=cy;surface.crop_width=cw;surface.crop_height=ch;surface.width=w;surface.height=h;surface.scale=scale;surface.sway=sway;consumed=gpu::scene().draw_foliage165(surface,-3,5,light,nullptr);}
#endif
   if(!consumed){std::vector<hd::Texel> pixels(size_t(w+4)*h);for(int y=0;y<h;++y){const int shift=int(std::round(sway*(1.f-float(y)/h)));for(int x=0;x<w;++x){const unsigned tx=std::min<unsigned>(cw-1,unsigned(x/scale)),ty=std::min<unsigned>(ch-1,unsigned(y/scale));pixels[size_t(y)*(w+4)+x+2+shift]=atlas.pixels[size_t(cy+ty)*96+cx+tx];}}const hd::Pose pose{-3,5,w+4,h,w+4,pixels.data()};const uint8_t white[3]={255,255,255};need(f.detail.draw(pose,0,0,false,white,palette,wpe.data(),f.indexed.data(),false,light),"mapping draw rejected");}
   return f.output();};
  const std::string name="foliage-mapping-"+std::to_string(index++);const auto cpu=render(false),out=render(true);compare(name,cpu,out,0);save165(name,out);save165(name+"-cpu",cpu);
 }
}
#include "render165_fog.h"
#include "render165_underlay.h"
static void extra_suite165(const std::string& root){foliage_suite165(root);foliage_mapping165();fog_suite165();underlay_suite165(root);}
