// Bounded host submission benchmark. Mesa software completion is not phone FPS.
#define main retained_gpu132_main
#include "native_gpu132.cpp"
#undef main
#include <chrono>
using Clock132=std::chrono::steady_clock;
static double elapsed132(Clock132::time_point a,Clock132::time_point b){return std::chrono::duration<double,std::milli>(b-a).count();}
static double average132(const std::vector<double>& v){double s=0;for(double x:v)s+=x;return s/v.size();}
static double percentile132(std::vector<double> v){std::sort(v.begin(),v.end());return v[size_t(std::ceil(v.size()*.95))-1];}
int main(int argc,char**argv){try{
 need(argc==2,"Usage: gpu_bench132 PACK");std::cout.setf(std::ios::unitbuf);Gpu132Egl egl;palette.prepare(wpe.data());auto pack=hd::read_pack(argv[1]);
 hd::TerrainFile file;file.open(std::string(argv[1])+"/hd2/tileset/jungle.dds.vr4",true);auto image=file.decode(17);std::vector<hd::Texel> tile(4096);for(size_t i=0;i<tile.size();++i)tile[i]={image.rgba[i*4],image.rgba[i*4+1],image.rgba[i*4+2],255,0};hd::Pose terrain{0,0,64,64,64,tile.data(),nullptr,hd::next_gpu_identity()};
 std::vector<std::shared_ptr<const hd::Sprite>> army;for(unsigned id:{0u,13u,36u,63u,122u,145u,228u,325u})army.push_back(pack->get(id,0,true));
 for(int zoom:{1,2})for(bool remastered:{false,true}){
  const int w=1040*zoom,h=480*zoom,shown=hd::hud_visible_rows(h,true);hd::LightingFrame lights;lights.reset(w*2,h*2);for(int i=0;i<8*zoom;++i)lights.add({float((i*137+123)%(w*2)),float((i*83+55)%(shown*2)),140,.5f,.7f,1.f,.9f});
  auto commands=[&](Frame&f){if(!remastered){for(int y=0;y<shown;y+=17)f.write(3,y,w-6,uint8_t(y));return;}hd::LightingScope scope(&lights);hd::DrawOptions option;option.opaque_terrain=option.flat_terrain_lighting=true;for(int y=0;y<shown;y+=32)for(int x=0;x<w;x+=32){if(f.useGPU)for(int row=y;row<std::min(y+32,shown);++row)f.write(x,row,std::min(32,w-x),uint8_t(x+row),true);f.draw(terrain,x,y,option);}for(int i=0;i<48*zoom*zoom;++i){const auto&pose=army[i%army.size()]->poses[0];int x=40+(i*97)%(w-80),y=35+(i*67)%(shown-70);f.draw(pose,x+3,y+3,{},false,true);f.draw(pose,x,y);}};
  std::vector<double> cpu,submit,complete;uint64_t draws=0,uploads=0,bytes=0,readback=0;size_t memory=0;
  for(int n=-3;n<9;++n){auto t0=Clock132::now();{Frame f(false,remastered,w,h,shown);commands(f);auto out=f.output();need(!out.empty(),"CPU benchmark empty");}auto t1=Clock132::now();auto before=gpu::statistics();auto t2=Clock132::now();{Frame f(true,remastered,w,h,shown);commands(f);f.detail.finish_gpu();auto t3=Clock132::now();glFinish();auto t4=Clock132::now();if(n>=0){cpu.push_back(elapsed132(t0,t1));submit.push_back(elapsed132(t2,t3));complete.push_back(elapsed132(t2,t4));auto after=gpu::statistics();draws+=after.draws-before.draws;uploads+=after.uploads-before.uploads;bytes+=after.uploaded_bytes-before.uploaded_bytes;readback+=after.readback_pixels-before.readback_pixels;memory=std::max(memory,after.texture_bytes);}}}
  need(readback==0,"Ordinary GPU benchmark performed CPU readback");std::cout<<"BENCH {\"zoom\":"<<zoom<<",\"remastered\":"<<(remastered?"true":"false")<<",\"samples\":9,\"warmup\":3,\"width\":"<<w<<",\"height\":"<<h<<",\"cpuMeanMs\":"<<average132(cpu)<<",\"cpuP95Ms\":"<<percentile132(cpu)<<",\"submitMeanMs\":"<<average132(submit)<<",\"submitP95Ms\":"<<percentile132(submit)<<",\"softwareCompleteMeanMs\":"<<average132(complete)<<",\"drawsPerFrame\":"<<draws/9<<",\"uploadsPerFrame\":"<<uploads/9<<",\"uploadedBytesPerFrame\":"<<bytes/9<<",\"readbackPixels\":"<<readback<<",\"textureBytes\":"<<memory<<"}\n";
 }
 gpu::release();std::cout<<"RESULT {\"passed\":true,\"realGLES\":true,\"hardwarePerformanceEvidence\":false,\"scope\":\"Synthetic placement of actual imported terrain and eight sprite bodies, fixed normal and zoomed viewport; three warmups and nine samples. Submit may block on Mesa software work. Classic CPU terrain/GRP raster is retained; this fixture only measures its palette presentation.\"}\n";
 }catch(const std::exception&e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
