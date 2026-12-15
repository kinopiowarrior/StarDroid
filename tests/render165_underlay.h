// Match the engine's original ordered Classic base -> HD overlay sequence and
// the new guarded opaque draw -> deferred Classic callback sequence.
static uint64_t underlay165_cpu_pixels=0;
static void underlay_raster165(void*,size_t tile,uint8_t*base,size_t pitch,int sx,int sy,int left,int top,int right,int bottom){for(int y=top;y<bottom;++y)for(int x=left;x<right;++x){base[size_t(y)*pitch+x]=uint8_t(tile*17+(x-sx)*11+(y-sy)*7);++underlay165_cpu_pixels;}}
struct Underlay165 {std::string name;int width=128,height=96,visible=83,post=0,camera=0;bool mixed=true,hd=true,eud=false;};
static uint64_t underlay165_deferred=0,underlay165_resolved=0;
static Bytes underlay_render165(hd::Terrain&terrain,const Underlay165&s,bool optimized,bool capture=true){
 gpu::set_optimization_test(false,1.f);gpu::set_lighting_test163(false);hd::enhanced_effects.store(true);Frame f(true,s.hd,s.width,s.height,s.visible);hd::SceneScope scene(&gpu::scene());terrain.begin_frame(11,s.camera,s.camera,4096);
#ifndef RENDER165_BASELINE
 if(optimized&&s.hd&&!s.eud)need(f.detail.configure_indexed165(s.camera,s.camera,nullptr,underlay_raster165),"underlay configure failed");
#else
 (void)optimized;
#endif
 const int start=-(s.camera>=0?s.camera%32:(s.camera%32+32)%32);
 for(int y=start;y<s.height;y+=32)for(int x=start;x<s.width;x+=32){const size_t ids[]={2,1,99,0,3};const size_t id=s.mixed?ids[size_t((x-start)/32+(y-start)/32)%5]:2;bool consumed=false;
#ifndef RENDER165_BASELINE
  consumed=optimized&&s.hd&&!s.eud&&f.detail.can_defer_underlay165(x,y)&&terrain.draw_opaque_base165(id,x,y,f.detail,palette,wpe.data(),f.indexed.data(),f.pitch,s.width,s.height);if(consumed)f.detail.defer_underlay165(id,x,y);
#endif
  if(!consumed){const int l=std::max(0,x),t=std::max(0,y),r=std::min(s.width,x+32),b=std::min(s.height,y+32);for(int yy=t;yy<b;++yy)f.detail.underlay(f.indexed.data()+size_t(yy)*f.pitch+l,size_t(r-l));underlay_raster165(nullptr,id,f.indexed.data(),f.pitch,x,y,l,t,r,b);if(s.hd&&!s.eud)terrain.draw(id,false,x,y,32,32,f.detail,palette,wpe.data(),f.indexed.data(),f.pitch,s.width,s.height);}
 }
 Fixture alpha(41,true);
 if(s.post==1)for(int y=9;y<s.visible;y+=7)f.write(13,y,std::min(s.width-13,73),uint8_t(y*9));
 if(s.post==2){need(f.detail.sync_indexed(3,8,91,62,palette),"underlay destination sync failed");for(int y=8;y<62;++y){const auto old=f.indexed[size_t(y)*f.pitch+11];f.write(11,y,63,uint8_t(old^0x37));}}
 if(s.post==3&&s.hd)f.draw(alpha.pose,33,21,{},false,true);
 if(s.post==4)f.detail.rgba_rect(13,14,73,41,0x8734bf22);
 if(s.post==5){if(s.hd&&!s.eud)need(!terrain.draw(99,true,32,32,17,19,f.detail,palette,wpe.data(),f.indexed.data(),f.pitch,s.width,s.height),"missing creep unexpectedly available");for(int y=32;y<51;++y)for(int x=32;x<49;x+=3)f.write(x,y,1,uint8_t(x+y));}
 if(s.post==6||s.post==7){std::array<uint8_t,8192>dark{};for(unsigned l=0;l<32;++l)for(unsigned i=0;i<256;++i)dark[l*256+i]=palette.index((wpe[i*4]*l+15)/31,(wpe[i*4+1]*l+15)/31,(wpe[i*4+2]*l+15)/31);Fog165 fs;fs.width=s.width;fs.height=s.height;fs.visible=s.visible;fs.cameraX=fs.cameraY=s.camera;Bytes levels(size_t(fs.gridW)*fs.gridH);for(size_t i=0;i<levels.size();++i)levels[i]=s.post==7?0:uint8_t((i*13)%32);f.detail.begin_fog();bool consumed=false;
#ifndef RENDER165_BASELINE
  if(optimized&&s.hd&&!s.eud){hd::FogGrid165 grid{levels.data(),fs.gridW,fs.gridH,fs.baseX,fs.baseY,fs.cameraX,fs.cameraY,dark.data()};consumed=f.detail.fog_grid165(grid);}
#endif
  if(!consumed){
#ifndef RENDER165_BASELINE
   f.detail.resolve_indexed165(0,0,s.width,s.visible);
#endif
   for(int y=0;y<s.visible;++y)for(int x=0;x<s.width;++x){unsigned level=old_fog_light165(fs,levels,x,y);if(level<31){f.detail.fog(x,y,level);auto&pixel=f.indexed[size_t(y)*f.pitch+x];pixel=dark[level*256+pixel];}}f.detail.end_fog(dark.data());}
  for(int y=5;y<s.visible;y+=9)f.write(2,y,63,uint8_t(y*7));need(f.detail.sync_indexed(17,21,37,41,palette),"underlay postfog sync failed");for(int y=21;y<41;++y){const uint8_t old=f.indexed[size_t(y)*f.pitch+23];f.write(23,y,11,uint8_t(old^0x29));}
 }
#ifndef RENDER165_BASELINE
 const auto stats=f.detail.indexed_statistics165();underlay165_deferred=stats.deferred_tiles;underlay165_resolved=stats.resolved_tiles;
#endif
 f.detail.finish_gpu();need(gpu::valid(),"underlay GPU invalid");if(!capture){glFinish();need(glGetError()==GL_NO_ERROR,"underlay GLES error");return{};}auto out=gpu132_read_texture(gpu::world_texture(),gpu::world_width(),gpu::world_height());out.resize(size_t(gpu::world_width())*s.visible*gpu::statistics().world_density*4);return out;
}
static void underlay_suite165(const std::string&root){hd::Terrain terrain;terrain.select(root,0);std::vector<Underlay165>scenarios;
 for(int post=0;post<8;++post)for(int camera:{0,7,-7}){Underlay165 s;s.post=post;s.camera=camera;s.name="underlay-"+std::to_string(post)+"-"+std::to_string(camera);scenarios.push_back(s);}
 {Underlay165 s;s.hd=false;s.name="underlay-classic";scenarios.push_back(s);}{Underlay165 s;s.eud=true;s.name="underlay-EUD";scenarios.push_back(s);}
 for(const auto&s:scenarios){const auto beforePixels=underlay165_cpu_pixels;const auto old=underlay_render165(terrain,s,false);const auto oldPixels=underlay165_cpu_pixels-beforePixels;const auto second=underlay165_cpu_pixels;const auto now=underlay_render165(terrain,s,true);compare(s.name,old,now,0);save165(s.name,now);std::cout<<"UNDERLAY {\"name\":\""<<s.name<<"\",\"originalCpuPixels\":"<<oldPixels<<",\"optimizedCpuPixels\":"<<underlay165_cpu_pixels-second<<",\"deferredTiles\":"<<underlay165_deferred<<",\"resolvedTiles\":"<<underlay165_resolved<<"}\n";}
 Underlay165 s;s.name="underlay-bench";s.width=512;s.height=s.visible=384;s.mixed=false;underlay_render165(terrain,s,true,false);if(!std::getenv("WATER165_FALLBACK")){std::vector<double>samples;uint64_t before=0;for(int i=0;i<5;++i){before=underlay165_cpu_pixels;auto start=std::chrono::steady_clock::now();underlay_render165(terrain,s,true,false);samples.push_back(std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count());}std::sort(samples.begin(),samples.end());std::cout<<"UNDERLAY_BENCH {\"name\":\"underlay-bench\",\"width\":512,\"height\":384,\"cpuUnderlayPixels\":"<<underlay165_cpu_pixels-before<<",\"deferredTiles\":"<<underlay165_deferred<<",\"hostSoftwareGlesMs\":"<<samples[2]<<"}\n";}
}
