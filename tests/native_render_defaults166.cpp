// Build166 integrates automatic production policy with the immutable165 real
// GLES fixtures. The runner changes only their explicit A/B setter statements
// in its staging directory; production sources remain byte-bound to the ZIP.
static void automatic166(float,bool);
static float underlayZoom166=1.f;
#include "native_render165.cpp"
#include <limits>
static unsigned automaticCalls166=0,legacyCases166=0;
static void automatic166(float zoom,bool effects){
 ++automaticCalls166;
#ifdef RENDER166_BASELINE
 gpu::set_optimization_test(true,zoom);
 gpu::set_lighting_test163(effects&&!std::getenv("RENDER166_DIRECT"));
#else
 gpu::use_automatic_optimizations166(zoom,effects);
#endif
}
static void work166(const std::string&name,const gpu::Statistics&b,uint64_t water,uint64_t heat,uint64_t foliage){
 const auto a=gpu::statistics();
 need(a.hd_asset_bytes<=a.hd_asset_limit,"asset budget exceeded");
 need(a.light_field_bytes<=a.light_field_budget,"light field budget exceeded");
 std::cout<<"WORK166 {\"name\":\""<<name<<"\",\"density\":"<<a.world_density<<",\"automatic162\":"<<a.optimization_test<<",\"fieldEnabled\":"<<a.lighting_test
 <<",\"waterDraws\":"<<a.water_draws-b.water_draws<<",\"heatDraws\":"<<a.heat_draws-b.heat_draws<<",\"foliageDraws\":"<<a.foliage_draws-b.foliage_draws
 <<",\"cpuWaterPixels\":"<<hd::water165_cpu_pixels-water<<",\"cpuHeatPixels\":"<<hd::water165_heat_pixels-heat<<",\"cpuFoliagePixels\":"<<hd::foliage165_cpu_pixels-foliage
 <<",\"fieldPasses\":"<<a.light_field_passes-b.light_field_passes<<",\"fieldReused\":"<<a.light_field_reused_frames-b.light_field_reused_frames
 <<",\"starBatches\":"<<a.star_batches-b.star_batches<<",\"batchedStars\":"<<a.batched_stars-b.batched_stars<<",\"fogGridPasses\":"<<a.fog_grid_passes-b.fog_grid_passes
 <<",\"worldTargetBytes\":"<<a.world_target_bytes<<",\"waterFragmentSamples\":"<<a.water_fragment_samples-b.water_fragment_samples<<",\"heatFragmentSamples\":"<<a.heat_fragment_samples-b.heat_fragment_samples<<",\"foliageFragmentSamples\":"<<a.foliage_fragment_samples-b.foliage_fragment_samples<<",\"lightFieldSamples\":"<<a.light_field_samples-b.light_field_samples<<",\"fragmentLightEvaluations\":"<<a.lighting_fragment_light_evaluations-b.lighting_fragment_light_evaluations
 <<",\"uploads\":"<<a.uploads-b.uploads<<",\"uploadedBytes\":"<<a.uploaded_bytes-b.uploaded_bytes
 <<",\"waterFallback\":"<<a.water_fallback<<",\"heatFallback\":"<<a.heat_fallback<<",\"foliageFallback\":"<<a.foliage_fallback<<",\"fieldFallback\":"<<a.lighting_fallback
#ifndef RENDER166_BASELINE
 <<",\"waterFieldFallback\":"<<a.water_field_fallback166<<",\"heatFieldFallback\":"<<a.heat_field_fallback166<<",\"foliageFieldFallback\":"<<a.foliage_field_fallback166<<",\"starFallback\":"<<a.star_fallback166
#endif
 <<"}\n";
}
template<class F>static Bytes capture166(const std::string&name,F fn){const auto b=gpu::statistics();const auto w=hd::water165_cpu_pixels,h=hd::water165_heat_pixels,f=hd::foliage165_cpu_pixels;auto out=fn();save165(name,out);work166(name,b,w,h,f);return out;}
static Bytes stars166(hd::Terrain&t,float zoom,int camera,bool hdMode=true){
 automatic166(zoom,true);hd::enhanced_effects.store(true);Frame f(true,hdMode,192,144,131);hd::SceneScope scope(&gpu::scene());
 t.begin_frame(48,camera,camera/2,4096);t.begin_star_occlusion162(192,144);
 // A fully covered opaque tile and an adjacent transparent tile test that
 // occlusion removes only proven invisible stars, retaining ordered layers.
 t.star_opaque_tile162(1,1,1);t.star_opaque_tile162(0,2,1);
 if(hdMode)t.draw_stars(f.detail,palette,wpe.data(),f.indexed.data(),f.pitch,f.w,f.h);
 Fixture alpha(43,true);if(hdMode)f.draw(alpha.pose,75,61);
 f.write(5,70,97,33);f.detail.finish_gpu();auto out=gpu132_read_texture(gpu::world_texture(),gpu::world_width(),gpu::world_height());out.resize(size_t(gpu::world_width())*131*gpu::statistics().world_density*4);return out;
}
static Bytes material166(float zoom,bool effects,bool cartoon,bool useGPU=true){
 automatic166(zoom,effects);hd::enhanced_effects.store(effects);Frame f(useGPU,true,97,81,73);hd::SceneScope scene(useGPU?&gpu::scene():nullptr);
 hd::LightingFrame lights;lights.reset(194,162);lights.add({47,39,140,.7f,.3f,.2f,.9f});hd::LightingScope scope(effects?&lights:nullptr);
 Fixture fixture(61,true,!cartoon);hd::DrawOptions options;
 f.draw(fixture.pose,24,28,options);f.draw(fixture.pose,65,33,options,true);f.draw(fixture.pose,37,59,{},false,true);f.write(4,47,65,77);
 if(!useGPU){auto out=f.output();return zoom<=.7?downsample165(out,97,73):out;}
 f.detail.finish_gpu();auto out=gpu132_read_texture(gpu::world_texture(),gpu::world_width(),gpu::world_height());out.resize(size_t(gpu::world_width())*73*gpu::statistics().world_density*4);return out;
}

// A real shared-frame interaction: water and foliage reuse one light field,
// then units/shadows, compact fog and late indexed UI writes follow. Cartoon
// assets exercise the same compositor without optional material channels.
static Bytes mixed166(hd::Terrain&t,float zoom,bool effects,bool cartoon,bool hdMode=true){
 automatic166(zoom,effects);hd::enhanced_effects.store(effects);Frame f(true,hdMode,160,112,101);hd::SceneScope scene(&gpu::scene());
 hd::LightingFrame light;light.reset(320,224);light.add({71,59,170,.2f,.6f,.8f,.9f});light.add({231,111,130,.7f,.3f,.1f,.8f});hd::LightingScope lighting(effects?&light:nullptr);
 t.begin_frame(49,7,-7,4096);if(hdMode)need(f.detail.configure_indexed165(7,-7,nullptr,underlay_raster165),"mixed deferred setup");
 for(int y=-25;y<f.h;y+=32)for(int x=-7;x<f.w;x+=32){size_t id=((x+7)/32+(y+25)/32)%4;bool deferred=hdMode&&f.detail.can_defer_underlay165(x,y)&&t.draw_opaque_base165(id,x,y,f.detail,palette,wpe.data(),f.indexed.data(),f.pitch,f.w,f.h);
  if(deferred)f.detail.defer_underlay165(id,x,y);else{int l=std::max(0,x),r=std::min(f.w,x+32),top=std::max(0,y),b=std::min(f.h,y+32);for(int yy=top;yy<b;++yy)f.detail.underlay(f.indexed.data()+size_t(yy)*f.pitch+l,r-l);underlay_raster165(nullptr,id,f.indexed.data(),f.pitch,x,y,l,top,r,b);if(hdMode)t.draw(id,false,x,y,32,32,f.detail,palette,wpe.data(),f.indexed.data(),f.pitch,f.w,f.h);}}
 if(hdMode){auto query=[](int x,int y){return x<0||y<0||x>=64||y>=64?-1:(x/3+y/3)%4;};t.draw_foliage(query,f.detail,palette,wpe.data(),f.indexed.data(),f.pitch,f.w,f.h);Fixture unit(57,true,!cartoon);f.draw(unit.pose,33,26);f.draw(unit.pose,91,63,{},true);f.draw(unit.pose,73,39,{},false,true);}
 std::array<uint8_t,8192>dark{};for(unsigned l=0;l<32;++l)for(unsigned i=0;i<256;++i)dark[l*256+i]=palette.index((wpe[i*4]*l+15)/31,(wpe[i*4+1]*l+15)/31,(wpe[i*4+2]*l+15)/31);
 Fog165 fs;fs.width=f.w;fs.height=f.h;fs.visible=f.shown;fs.cameraX=7;fs.cameraY=-7;Bytes levels(size_t(fs.gridW)*fs.gridH);for(size_t i=0;i<levels.size();++i)levels[i]=uint8_t((i*13)%32);f.detail.begin_fog();hd::FogGrid165 grid{levels.data(),fs.gridW,fs.gridH,fs.baseX,fs.baseY,fs.cameraX,fs.cameraY,dark.data()};
 if(!f.detail.fog_grid165(grid)){f.detail.resolve_indexed165(0,0,f.w,f.shown);for(int y=0;y<f.shown;++y)for(int x=0;x<f.w;++x){const unsigned l=old_fog_light165(fs,levels,x,y);if(l<31){f.detail.fog(x,y,l);auto&p=f.indexed[size_t(y)*f.pitch+x];p=dark[l*256+p];}}f.detail.end_fog(dark.data());}
 f.write(5,11,71,39);need(f.detail.sync_indexed(17,21,37,41,palette),"mixed late indexed sync");f.write(19,24,29,71);f.detail.finish_gpu();auto out=gpu132_read_texture(gpu::world_texture(),gpu::world_width(),gpu::world_height());out.resize(size_t(gpu::world_width())*f.shown*gpu::statistics().world_density*4);return out;
}

static void isolated166(const std::string&root){
 hd::Terrain water,heat;water.select(root,0);heat.select(root,3);
 for(int kind=0;kind<3;++kind)for(bool far:{false,true})for(int phase:{0,11,97}){
  std::string n=std::string(kind==0?"water":kind==1?"heat":"foliage")+"-"+std::to_string(far)+"-"+std::to_string(phase);
  capture166(n,[&](){if(kind==2){Foliage165 s;s.frame=phase;s.cameraX=31;s.cameraY=19;s.lights=true;s.field=true;s.adaptive=far;return foliage_render165(water,s,true);}Scenario165 s;s.frame=phase;s.cameraX=-13;s.cameraY=31;s.edge=true;s.lights=true;s.field=true;s.adaptive=far;return render165(kind==0?water:heat,s,true);});
 }
 // Change the dynamic light geometry after an optional effect shader rejects.
 // All still use the ordinary GPU effect and do not recreate CPU effect tiles.
 for(int kind=0;kind<3;++kind){Scenario165 s;s.width=101;s.height=87;s.visible=79;s.lights=true;s.frame=49;s.cameraX=17;
  capture166("changed-light-"+std::to_string(kind),[&](){if(kind==2){Foliage165 f;f.width=173;f.height=119;f.lights=true;f.frame=49;return foliage_render165(water,f,true);}return render165(kind==0?water:heat,s,true);});}
}
int main(int argc,char**argv){try{
 std::cout.setf(std::ios::unitbuf);need(argc==2,"fixture path required");palette.prepare(wpe.data());auto egl=std::make_unique<Gpu132Egl>();std::cout<<"DRIVER "<<egl->renderer()<<" | "<<egl->version()<<'\n';
 const std::string root=argv[1];const char* fault=std::getenv("RENDER166_FAULT");const bool faultRun=fault&&*fault;
 // Both builds execute this same sequence; the candidate always calls the
 // exported automatic policy while the oracle explicitly enables165 switches.
 isolated166(root);
 if(!faultRun){
  gpu::set_optimization_test(false,1);gpu::set_lighting_test163(false);basic();legacyCases166=cases;std::cout<<"LEGACY166 {\"checks\":"<<checks<<",\"cases\":"<<cases<<"}\n";
  for(bool effects:{false,true})for(bool cartoon:{false,true})for(float zoom:{1.f,.5f})capture166("material-"+std::to_string(effects)+"-"+std::to_string(cartoon)+"-"+std::to_string(zoom),[&](){return material166(zoom,effects,cartoon);});
  hd::Terrain water;water.select(root,0);
  for(bool hdMode:{false,true})for(bool effects:{false,true})for(bool cartoon:{false,true})for(float zoom:{1.f,.5f})capture166("mixed166-"+std::to_string(hdMode)+"-"+std::to_string(effects)+"-"+std::to_string(cartoon)+"-"+std::to_string(zoom),[&](){return mixed166(water,zoom,effects,cartoon,hdMode);});
  for(bool effects:{false,true})for(bool adaptive:{false,true})for(int tile:{0,1,2,3}){Scenario165 s;s.effects=effects;s.adaptive=adaptive;s.tile=tile;s.frame=48;s.lights=effects;capture166("terrain-flags-"+std::to_string(effects)+"-"+std::to_string(adaptive)+"-"+std::to_string(tile),[&](){return render165(water,s,true);});}
  for(float zoom:{1.f,.5f})for(int post=0;post<8;++post)for(int cam:{0,7,-7}){underlayZoom166=zoom;Underlay165 s;s.post=post;s.camera=cam;s.name="underlay166-"+std::to_string(zoom)+"-"+std::to_string(post)+"-"+std::to_string(cam);const auto original=underlay_render165(water,s,false);const auto current=capture166(s.name,[&](){return underlay_render165(water,s,true);});compare(s.name,original,current,0);}
  for(bool hdMode:{false,true})for(bool eud:{false,true}){underlayZoom166=.5f;Underlay165 s;s.hd=hdMode;s.eud=eud;s.post=7;capture166("classic-eud-"+std::to_string(hdMode)+"-"+std::to_string(eud),[&](){return underlay_render165(water,s,true);});}
  for(bool adaptive:{false,true})for(int mode:{0,1,2})for(int post:{0,1,2,3}){Fog165 s;s.adaptive=adaptive;s.mode=mode;s.post=post;s.cameraX=-19;s.cameraY=-37;s.mixed=true;const auto original=fog_render165(s,true,false);const std::string n="fog166-"+std::to_string(adaptive)+"-"+std::to_string(mode)+"-"+std::to_string(post);const auto now=capture166(n,[&](){return fog_render165(s,true,true);});compare(n,original,now,0);}
  // Paused zoom transitions cover the two distinct hysteresis boundaries.
  const float zooms[]={1,.74f,.70f,.72f,.749f,.75f,.72f,.5f,1,std::numeric_limits<float>::quiet_NaN()};const int expected[]={2,2,1,1,1,2,2,1,2,2};
  for(unsigned i=0;i<10;++i){automatic166(zooms[i],true);Frame f(true,true);f.detail.finish_gpu();need(gpu::statistics().world_density==expected[i],"adaptive zoom hysteresis wrong");std::cout<<"ZOOM166 {\"step\":"<<i<<",\"density\":"<<gpu::statistics().world_density<<"}\n";}
  automatic166(.5,true);{Frame f(true,false);f.detail.finish_gpu();need(gpu::statistics().world_density==1,"Classic target must remain native density");}
  const auto paused=material166(.5,true,false);need(paused==material166(.5,true,false),"paused material changed");gpu::trim_hd_resources();need(paused==material166(.5,true,false),"trim material changed");
  Scenario165 s;s.frame=11;s.lights=true;s.adaptive=true;auto waterPaused=render165(water,s,true);need(waterPaused==render165(water,s,true),"paused animated water changed");gpu::trim_hd_resources();need(waterPaused==render165(water,s,true),"water trim changed");water.release();water.select(root,0);need(waterPaused==render165(water,s,true),"water reload changed");water.select(root+"/alternate",0);need(waterPaused!=render165(water,s,true),"alternate pack stale");water.select(root,0);need(waterPaused==render165(water,s,true),"original pack return stale");
  gpu::release();egl.reset();egl=std::make_unique<Gpu132Egl>();need(waterPaused==render165(water,s,true),"new context changed water");gpu::abandon();egl.reset();egl=std::make_unique<Gpu132Egl>();need(waterPaused==render165(water,s,true),"context loss changed water");
  capture166("context-recovered",[&](){return material166(.5,true,false);});
 }
 hd::Terrain space;space.select(root,1);for(float zoom:{1.f,.5f})for(int camera:{0,-13,31,1024})capture166("stars-"+std::to_string(zoom)+"-"+std::to_string(camera),[&](){return stars166(space,zoom,camera);});
 gpu::release();need(glGetError()==GL_NO_ERROR,"final GLES error");
 std::cout<<"RESULT166 {\"passed\":"<<(failures?"false":"true")<<",\"checks\":"<<checks<<",\"legacyCases\":"<<legacyCases166<<",\"comparisonCases\":"<<cases<<",\"automaticPolicyCalls\":"<<automaticCalls166<<",\"faultRun\":"<<faultRun<<"}\n";return failures?1:0;
 }catch(const std::exception&e){std::cerr<<"FAIL "<<e.what()<<'\n';gpu::release();return 1;}}
