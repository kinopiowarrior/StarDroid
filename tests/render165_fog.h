// Independent transcription of the delivered164 integer interpolation. New
// FogGrid165::light_at is never used as the reference for the GPU shader.
struct Fog165 {std::string name;int width=96,height=80,visible=71,cameraX=0,cameraY=0,baseX=-1,baseY=-1,gridW=7,gridH=6,mode=0,post=0;bool hd=true,mixed=false,adaptive=false,invalid=false;};
static uint64_t fog165_cpu_pixels=0;
static unsigned old_fog_light165(const Fog165&s,const Bytes&grid,int x,int y){
 const int mx=s.cameraX+x-16,my=s.cameraY+y-16;
 const int tx=mx>=0?mx/32:-int((-(int64_t)mx+31)/32),ty=my>=0?my/32:-int((-(int64_t)my+31)/32);
 const int fx=mx-tx*32,fy=my-ty*32,gx=std::max(0,std::min(s.gridW-2,tx-s.baseX)),gy=std::max(0,std::min(s.gridH-2,ty-s.baseY));
 const auto*top=grid.data()+size_t(gy)*s.gridW;const auto*bottom=top+s.gridW;
 return ((top[gx]*(32-fx)+top[gx+1]*fx)*(32-fy)+(bottom[gx]*(32-fx)+bottom[gx+1]*fx)*fy)>>10;
}
static Bytes fog_render165(const Fog165&s,bool accelerated,bool compact,bool capture=true){
 gpu::set_lighting_test163(false);gpu::set_optimization_test(s.adaptive,s.adaptive?.5f:1.f);
 Frame f(accelerated,s.hd,s.width,s.height,s.visible);hd::SceneScope scene(accelerated?&gpu::scene():nullptr);
 static Fixture opaque(64,false),alpha(41,true);opaque.pose.left=opaque.pose.top=0;for(auto&p:opaque.pixels)p.team=0;
 hd::DrawOptions terrain;terrain.opaque_terrain=true;terrain.flat_terrain_lighting=true;
 if(s.hd){if(!s.mixed)for(int y=0;y<s.visible;y+=32)for(int x=0;x<s.width;x+=32)f.draw(opaque.pose,x,y,terrain);f.draw(alpha.pose,20,16);f.draw(alpha.pose,53,39);}
 for(int y=5;y<s.visible;y+=17)f.write(2,y,19,uint8_t(y*7));
 std::array<uint8_t,8192>dark{};for(unsigned light=0;light<32;++light)for(unsigned i=0;i<256;++i)dark[light*256+i]=palette.index((wpe[i*4]*light+15)/31,(wpe[i*4+1]*light+15)/31,(wpe[i*4+2]*light+15)/31);
 Bytes grid(size_t(s.gridW)*s.gridH);for(int y=0;y<s.gridH;++y)for(int x=0;x<s.gridW;++x)grid[size_t(y)*s.gridW+x]=s.mode==1?0:s.mode==2?31:uint8_t((x*7+y*11+(x*y)%7)%32);
 f.detail.begin_fog();bool consumed=false;
#ifndef RENDER165_BASELINE
 if(accelerated&&compact){auto raster=[](void*,size_t,uint8_t*,size_t,int,int,int,int,int,int){throw std::runtime_error("unexpected deferred tile");};f.detail.configure_indexed165(s.cameraX,s.cameraY,nullptr,raster);
  hd::FogGrid165 g{grid.data(),s.gridW,s.gridH,s.baseX,s.baseY,s.cameraX,s.cameraY,dark.data()};if(s.invalid){auto invalid=g;invalid.width=1;need(!f.detail.fog_grid165(invalid),"invalid fog unexpectedly consumed");auto badGrid=grid;badGrid[0]=32;invalid=g;invalid.levels=badGrid.data();need(!f.detail.fog_grid165(invalid),"invalid fog level accepted");}
  consumed=f.detail.fog_grid165(g);
 }
#else
 (void)compact;
#endif
 if(!consumed){for(int y=0;y<s.visible;++y)for(int x=0;x<s.width;++x){++fog165_cpu_pixels;const unsigned light=old_fog_light165(s,grid,x,y);if(light>=31)continue;f.detail.fog(x,y,light);auto&p=f.indexed[size_t(y)*f.pitch+x];p=dark[light*256+p];}f.detail.end_fog(dark.data());}
 if(s.post==1){for(int y=7;y<s.visible;y+=13)f.write(11,y,std::min(39,s.width-11),uint8_t(y*3));if(s.hd)f.draw(alpha.pose,27,23);}
 if(s.post==2){need(f.detail.sync_indexed(5,9,47,39,palette),"post fog destination sync failed");for(int y=9;y<39;++y){const uint8_t old=f.indexed[size_t(y)*f.pitch+12];f.write(12,y,23,uint8_t(old^0x27));}}
 if(s.post==3&&accelerated)f.detail.rgba_rect(15,17,43,39,0x702080d0);
 if(accelerated){f.detail.finish_gpu();if(!capture){glFinish();need(glGetError()==GL_NO_ERROR,"fog benchmark GLES error");return{};}auto out=gpu132_read_texture(gpu::world_texture(),gpu::world_width(),gpu::world_height());out.resize(size_t(gpu::world_width())*s.visible*gpu::statistics().world_density*4);return out;}
 auto out=f.output();return s.adaptive&&s.hd?downsample165(out,s.width,s.visible):out;
}
static void fog_stats165(const char*tag,const Fog165&s,const gpu::Statistics&before,uint64_t cp,double ms=0){const auto after=gpu::statistics();std::cout<<tag<<" {\"name\":\""<<s.name<<"\",\"width\":"<<s.width<<",\"height\":"<<s.visible<<",\"gridBytes\":"<<s.gridW*s.gridH<<",\"cpuInterpolatedPixels\":"<<fog165_cpu_pixels-cp<<",\"uploads\":"<<after.uploads-before.uploads<<",\"uploadedBytes\":"<<after.uploaded_bytes-before.uploaded_bytes<<",\"hostSoftwareGlesMs\":"<<ms
#ifndef RENDER165_BASELINE
 <<",\"gpuGridPasses\":"<<after.fog_grid_passes-before.fog_grid_passes<<",\"gridUploadedBytes\":"<<after.fog_grid_upload_bytes-before.fog_grid_upload_bytes<<",\"cpuFogSampleCalls\":"<<after.fog_cpu_sample_calls-before.fog_cpu_sample_calls
#endif
 <<"}\n";}
static void fog_suite165(){
 std::vector<Fog165> scenarios;
 for(int camera:{-1048576,-65,-33,-32,-17,-1,0,1,15,16,31,32,1048448}){Fog165 s;s.cameraX=camera;s.cameraY=camera/2;s.name="fog-camera-"+std::to_string(camera);scenarios.push_back(s);}
 for(int flags=0;flags<8;++flags){Fog165 s;s.mixed=flags&1;s.adaptive=flags&2;s.mode=flags&4?1:0;s.name="fog-flags-"+std::to_string(flags);scenarios.push_back(s);}
 for(int mode:{0,1,2}){Fog165 s;s.mode=mode;s.gridW=s.gridH=2;s.baseX=3;s.baseY=-4;s.name="fog-small-"+std::to_string(mode);scenarios.push_back(s);}
 {Fog165 s;s.hd=false;s.name="fog-classic";scenarios.push_back(s);}
 {Fog165 s;s.invalid=true;s.name="fog-invalid-fallback";scenarios.push_back(s);}
 for(int post:{1,2,3})for(int mode:{0,1,2}){Fog165 s;s.post=post;s.mode=mode;s.mixed=true;s.name="fog-after-"+std::to_string(post)+"-"+std::to_string(mode);scenarios.push_back(s);}
 for(const auto&s:scenarios){const auto old=fog_render165(s,true,false);const auto before=gpu::statistics();const auto cp=fog165_cpu_pixels;const auto now=fog_render165(s,true,true);compare(s.name,old,now,0);save165(s.name,now);fog_stats165("FOG",s,before,cp);if(s.post<2&&!s.adaptive){const auto cpu=fog_render165(s,false,false);compare(s.name+"-cpu",cpu,now,0);save165(s.name+"-cpu",cpu);}}
 Fog165 s;s.name="fog-pause";s.mixed=true;const auto paused=fog_render165(s,true,true);const auto before=gpu::statistics();const auto cp=fog165_cpu_pixels;need(paused==fog_render165(s,true,true),"paused fog changed");fog_stats165("FOG_REUSE",s,before,cp);gpu::trim_hd_resources();need(paused==fog_render165(s,true,true),"fog trim changed");
 if(!std::getenv("WATER165_FALLBACK"))for(bool adaptive:{false,true}){s.width=512;s.height=384;s.visible=373;s.gridW=20;s.gridH=16;s.adaptive=adaptive;s.name=adaptive?"fog-bench-density1":"fog-bench-density2";for(int i=0;i<2;++i)fog_render165(s,true,true,false);std::vector<double>samples;gpu::Statistics b;uint64_t pixels=0;for(int i=0;i<5;++i){b=gpu::statistics();pixels=fog165_cpu_pixels;auto start=std::chrono::steady_clock::now();fog_render165(s,true,true,false);samples.push_back(std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count());}std::sort(samples.begin(),samples.end());fog_stats165("FOG_BENCH",s,b,pixels,samples[2]);}
 gpu::set_optimization_test(false,1.f);std::cout<<"FOG_CACHE {\"pausedExact\":true,\"trimExact\":true}\n";
}
