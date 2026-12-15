// Real GLES regression for light uploads, stale-row retirement and shader math.
#define main retained_gpu132_main
#include "native_gpu132.cpp"
#undef main
#include <fstream>

int main(int argc,char**argv){try{
 Gpu132Egl egl;palette.prepare(wpe.data());basic();
 Fixture lit(43,true,true),tile(64,false);
 tile.pose.left=tile.pose.top=0;for(auto&p:tile.pixels)p.team=0;
 hd::DrawOptions terrain;terrain.opaque_terrain=terrain.flat_terrain_lighting=true;
 hd::LightingFrame lights;
 auto render=[&](Frame&f){hd::LightingScope scope(&lights);
   for(int y=0;y<f.shown;y+=32)for(int x=0;x<f.w;x+=32)f.draw(tile.pose,x,y,terrain);
   f.draw(lit.pose,23,28);f.draw(lit.pose,62,30,{},true);
 };
 // Preserve texture names across frames and vary light count, cells, colors,
 // position, intensity and radius independently. Compare each with CPU output.
 uint64_t checksum=1469598103934665603ULL;
 std::ofstream pixels;if(argc>1)pixels.open(argv[1],std::ios::binary);
 uint64_t initialBytes=0,stableBytes=0,movedBytes=0,emptyBytes=0;
 for(int step=0;step<12;++step){
   const int width=step==8?117:96, height=80;
   lights.reset(width*2,height*2);
   int count=step==0||step==6||step==11?0:step>=4&&step<=5?8:2;
   for(int i=0;i<count;++i)lights.add({float(44+i*11+(step==3?7:0)),float(38+i*9),
      float(step==9?75:115),.3f,step==10?.4f:1.f,.7f,step==7?1.8f:1.1f});
   Frame cpu(false,true,width,height,71);render(cpu);auto expected=cpu.output();
   Frame accelerated(true,true,width,height,71);
   auto before=gpu::statistics();render(accelerated);auto after=gpu::statistics();
   auto actual=accelerated.output();compare("light-lifecycle-"+std::to_string(step),expected,actual,3);
   for(uint8_t b:actual){checksum^=b;checksum*=1099511628211ULL;}
   if(pixels)pixels.write(reinterpret_cast<const char*>(actual.data()),actual.size());
   uint64_t bytes=after.uploaded_bytes-before.uploaded_bytes;
   if(step==1)initialBytes=bytes;if(step==2)stableBytes=bytes;if(step==3)movedBytes=bytes;if(step==6)emptyBytes=bytes;
 }
 // Matte materials must skip specular work while retaining light diffuse math.
 for(auto&m:lit.material)m.spec[0]=m.spec[1]=m.spec[2]=0;
 lit.pose.gpu_identity=hd::next_gpu_identity();lights.reset(192,160);lights.add({64,42,115,.3f,1.f,.7f,1.1f});
 run("matte-light-material",render,3);
 gpu::trim_hd_resources();need(gpu::statistics().hd_staging_bytes==0,"Trim retained lighting staging");
 run("light-after-resource-recreate",render,3);
 gpu::release();
 // More cached animation poses than the entry cap: a touched pose survives,
 // the oldest untouched one is evicted, and resizing an identity stays valid.
 {
   Frame f(true,true);Fixture tiny(1,false);tiny.pose.left=tiny.pose.top=0;
   std::vector<uint64_t> ids;
   for(int i=0;i<4096;++i){tiny.pose.gpu_identity=hd::next_gpu_identity();ids.push_back(tiny.pose.gpu_identity);f.draw(tiny.pose,0,0);}
   need(gpu::statistics().hd_cached_poses==4096,"Cache entry bound changed");
   tiny.pose.gpu_identity=ids[0];f.draw(tiny.pose,0,0);
   tiny.pose.gpu_identity=hd::next_gpu_identity();f.draw(tiny.pose,0,0);
   auto before=gpu::statistics();tiny.pose.gpu_identity=ids[0];f.draw(tiny.pose,0,0);
   need(gpu::statistics().uploads==before.uploads,"LRU evicted recently used pose");
   before=gpu::statistics();tiny.pose.gpu_identity=ids[1];f.draw(tiny.pose,0,0);
   need(gpu::statistics().uploads==before.uploads+2,"LRU retained oldest pose");
   Fixture resized(2,false);resized.pose.gpu_identity=ids[1];f.draw(resized.pose,0,0);
   need(gpu::statistics().hd_cached_poses==4096,"Resize broke LRU membership");
 }
 gpu::release();
 std::cout<<"RESULT {\"passed\":"<<(failures?"false":"true")<<",\"checks\":"<<checks<<",\"cases\":"<<cases
 <<",\"initialTwoLightDrawBytes\":"<<initialBytes<<",\"identicalTwoLightDrawBytes\":"<<stableBytes
 <<",\"movedTwoLightDrawBytes\":"<<movedBytes<<",\"emptyLightDrawBytes\":"<<emptyBytes
 <<",\"pixelChecksum\":"<<checksum<<",\"hardwarePerformanceEvidence\":false}\n";
 return failures?1:0;
 }catch(const std::exception&e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
