#include "../native/remastered/terrain.h"
#include <iostream>
#include <stdexcept>
#include <tuple>
#include <set>
namespace hd=stardroid::remastered::live;
static unsigned checks=0;
static void need(bool v,const char* why){++checks;if(!v)throw std::runtime_error(why);}
static int floor32(int p){return p>=0?p/32:-((-p+31)/32);}
static void mask_cases(){
 hd::StarOcclusion162 mask;
 const int cameras[]={-35,-32,-1,0,1,31,32,35};
 for(int cx:cameras)for(int cy:cameras)for(unsigned bits=0;bits<16;++bits){
  const int w=45,h=37;mask.begin(cx,cy,w,h);std::set<std::pair<int,int>> opaque;
  for(int y=floor32(cy);y<=floor32(cy+h-1);++y)for(int x=floor32(cx);x<=floor32(cx+w-1);++x)
   if(bits&(1u<<((unsigned(x)&1)+2*(unsigned(y)&1)))){opaque.insert({x,y});mask.mark_opaque_tile(x,y);}
  for(int q=0;q<36;++q){int left=(q*31)%120-15,top=(q*13)%100-11,sw=1+(q*17)%80,sh=1+(q*7)%60;bool expected=true;
   for(int y=std::max(0,top);y<std::min(h*2,top+sh);++y)for(int x=std::max(0,left);x<std::min(w*2,left+sw);++x){
    // Independent brute force checks every visible HD sample, not tile-box corners.
    int wx=cx*2+x,wy=cy*2+y;int tx=wx>=0?wx/64:-((-wx+63)/64),ty=wy>=0?wy/64:-((-wy+63)/64);
    if(!opaque.count({tx,ty}))expected=false;
   }
   need(mask.covered(left,top,sw,sh)==expected,"Full footprint mask differs from per-sample oracle");
  }
 }
 mask.begin(0,0,64,64);mask.mark_opaque_tile(0,0);need(mask.covered(0,0,64,64),"Exact tile not covered");need(!mask.covered(0,0,65,64),"One-sample overhang incorrectly culled");
 mask.begin(0,0,64,64);need(!mask.covered(0,0,1,1),"Previous frame opacity survived reset");mask.clear();need(!mask.covered(0,0,1,1),"Disabled mask still culls");mask.begin(0,0,20000,1);need(!mask.active(),"Unbounded mask accepted");
}
struct Sink:hd::SceneSink{
 bool enabled=false,accept=false;unsigned batches=0,draws=0,max_batch=0;std::vector<hd::StarQuad162> crops;
 bool begin(uint8_t*,size_t,int,int,int,const uint8_t*,bool)override{return true;}
 void retire(size_t,size_t)override{}void underlay(size_t,size_t)override{}
 bool draw(const hd::Pose&p,int x,int y,bool,const uint8_t*,bool,const hd::DrawOptions&,const hd::LightingFrame*)override{
  ++draws;crops.push_back({p.left+x*2,p.top+y*2,0,0,p.width,p.height,p.gpu_identity});return true;
 }
 bool optimization_test162()const override{return enabled;}
 bool draw_stars162(const hd::Pose& p,const std::vector<hd::StarQuad162>& q)override{
  ++batches;max_batch=std::max(max_batch,unsigned(q.size()));need(p.width==16&&p.height==16&&p.stride==16&&p.gpu_identity,"Invalid layer atlas");
  if(!accept)return false;for(const auto&v:q){need(v.tx>=0&&v.ty>=0&&v.tx+v.width<=p.width&&v.ty+v.height<=p.height,"Invalid source crop");crops.push_back(v);}return true;
 }
 void begin_fog()override{}void fog(int,int,unsigned)override{}void end_fog(const uint8_t*)override{}void flush()override{}
 bool sync_indexed(int,int,int,int,const hd::Palette&)override{return true;}
 void rgba_rect(int,int,int,int,uint32_t)override{}
 void reset(){batches=draws=max_batch=0;crops.clear();}
};
using Key=std::tuple<int,int,int,int,uint64_t>;
static std::vector<Key> keys(const std::vector<hd::StarQuad162>& q){std::vector<Key> r;for(auto&v:q)r.emplace_back(v.left,v.top,v.width,v.height,v.gpu_identity);return r;}
static void terrain_cases(const std::string&pack){
 Sink sink;hd::SceneScope scope(&sink);hd::Terrain terrain;terrain.select(pack,1);need(terrain.stars_enabled(),"Star fixture did not load");
 const int w=160,h=96;std::vector<uint8_t> index(w*h);std::array<uint8_t,1024>wpe{};hd::Palette palette;hd::DetailPlane details;
 need(details.begin(true,index.data(),w,w,h,h,wpe.data()),"Scene begin failed");
 for(auto camera: {std::pair<int,int>{0,0},{17,31},{-3,-7},{1021,997}}){
  terrain.begin_frame(10,camera.first,camera.second);sink.reset();sink.enabled=false;
  need(!terrain.begin_star_occlusion162(w,h),"Default path started occlusion");terrain.draw_stars(details,palette,wpe.data(),index.data(),w,w,h);
  auto baseline=sink.crops;need(!baseline.empty()&&sink.batches==0,"Default star crops missing");
  terrain.begin_frame(11,camera.first,camera.second);sink.reset();sink.enabled=true;sink.accept=false;
  terrain.draw_stars(details,palette,wpe.data(),index.data(),w,w,h);need(keys(sink.crops)==keys(baseline),"Declined atlas fallback changed crop order");need(sink.batches==5,"Layer batch call count changed");
  terrain.begin_frame(12,camera.first,camera.second);sink.reset();sink.accept=true;
  terrain.draw_stars(details,palette,wpe.data(),index.data(),w,w,h);need(keys(sink.crops)==keys(baseline),"Accepted atlas changed authored crop order");need(sink.draws==0&&sink.batches==5,"Atlas did not replace individual crops");
  terrain.begin_frame(13,camera.first,camera.second);sink.reset();need(terrain.begin_star_occlusion162(w,h),"Test path did not start occlusion");
  for(int y=floor32(camera.second);y<=floor32(camera.second+h-1);++y)for(int x=floor32(camera.first);x<=floor32(camera.first+w-1);++x)terrain.star_opaque_tile162(1,x,y);
  terrain.draw_stars(details,palette,wpe.data(),index.data(),w,w,h);need(sink.crops.empty()&&sink.batches==0,"Fully hidden stars still submitted");
  terrain.begin_frame(14,camera.first,camera.second);sink.reset();need(terrain.begin_star_occlusion162(w,h),"Second mask begin failed");
  for(int y=floor32(camera.second);y<=floor32(camera.second+h-1);++y)for(int x=floor32(camera.first);x<=floor32(camera.first+w-1);++x)terrain.star_opaque_tile162(2,x,y);
  terrain.draw_stars(details,palette,wpe.data(),index.data(),w,w,h);need(keys(sink.crops)==keys(baseline),"Translucent tiles culled stars");
  terrain.begin_frame(15,camera.first,camera.second);sink.reset();terrain.draw_stars(details,palette,wpe.data(),index.data(),w,w,h);need(keys(sink.crops)==keys(baseline),"Stale opacity survived frame change");
 }
 sink.reset();sink.enabled=false;need(terrain.draw(0,false,0,0,32,32,details,palette,wpe.data(),index.data(),w,w,h),"Default empty tile failed");need(sink.draws==1,"Default empty tile changed");
 sink.reset();sink.enabled=true;need(terrain.draw(0,false,0,0,32,32,details,palette,wpe.data(),index.data(),w,w,h),"Optimized empty tile failed");need(sink.draws==0,"Empty tile was still submitted");
 need(terrain.draw(2,false,0,0,32,32,details,palette,wpe.data(),index.data(),w,w,h),"Partial tile failed");need(sink.draws==1,"Partial tile incorrectly skipped");
 need(!terrain.draw(999,false,0,0,32,32,details,palette,wpe.data(),index.data(),w,w,h),"Missing art fallback incorrectly elided");
}
static void dense_case(const std::string&pack){
 Sink sink;hd::SceneScope scope(&sink);hd::Terrain terrain;terrain.select(pack,1);need(terrain.stars_enabled(),"Dense star fixture did not load");
 const int w=32,h=32;std::vector<uint8_t> index(w*h);std::array<uint8_t,1024>wpe{};hd::Palette palette;hd::DetailPlane details;
 need(details.begin(true,index.data(),w,w,h,h,wpe.data()),"Dense scene begin failed");
 terrain.begin_frame(1,0,0);terrain.draw_stars(details,palette,wpe.data(),index.data(),w,w,h);auto baseline=keys(sink.crops);need(baseline.size()>4096*5,"Dense fixture did not exceed staging bound");
 sink.reset();sink.enabled=sink.accept=true;terrain.begin_frame(2,0,0);terrain.draw_stars(details,palette,wpe.data(),index.data(),w,w,h);
 need(keys(sink.crops)==baseline,"Bounded chunks changed dense authored order");need(sink.max_batch==4096&&sink.batches>5,"Dense batch staging was not bounded");
}
int main(int argc,char**argv){try{need(argc==3,"Expected fixture paths");mask_cases();terrain_cases(argv[1]);dense_case(argv[2]);std::cout<<"RESULT {\"passed\":true,\"checks\":"<<checks<<",\"oracle\":\"per-HD-sample independent coverage\",\"cameras\":4}"<<std::endl;return 0;}catch(const std::exception&e){std::cerr<<e.what()<<std::endl;return 1;}}
