// Deterministic CPU-composition workload. Host timings are not handset FPS.
#include "../native/remastered/compositor.h"
#include <chrono>
#include <iostream>
#include <stdexcept>
#include <numeric>
using namespace stardroid::remastered::live;
using Clock137=std::chrono::steady_clock;
static uint64_t hash137(const std::vector<uint8_t>& a){uint64_t v=1469598103934665603ull;for(auto b:a)v=(v^b)*1099511628211ull;return v;}
static double elapsed137(Clock137::time_point a){return std::chrono::duration<double,std::milli>(Clock137::now()-a).count();}
static double median137(std::vector<double> a){std::sort(a.begin(),a.end());return a[a.size()/2];}
static std::array<uint8_t,1024> colors137(){std::array<uint8_t,1024>a{};for(unsigned i=0;i<256;++i){a[i*4]=(i>>5)*255/7;a[i*4+1]=((i>>2)&7)*255/7;a[i*4+2]=(i&3)*255/3;a[i*4+3]=255;}return a;}
int main(int argc,char**argv){try{
 const auto wpe=colors137();Palette palette;palette.prepare(wpe.data());const uint8_t white[3]={255,255,255};
 std::vector<Texel> opaque(4096),alpha(83*61);for(size_t i=0;i<opaque.size();++i)opaque[i]={uint8_t(i*17+13),uint8_t(i*29+5),uint8_t(i*43+1),255,0};for(size_t i=0;i<alpha.size();++i)alpha[i]={uint8_t(i*17),uint8_t(i*29),uint8_t(i*43),uint8_t(i%7?127:0),0};
 Pose tile{0,0,64,64,64,opaque.data()},sprite{-17,-13,83,61,83,alpha.data()};
 for(int percent:{100,75,50})for(int pad:{0,7})for(bool light:{false,true}){
  const int w=(1040*100+percent/2)/percent,h=(480*100+percent/2)/percent,shown=hud_visible_rows(h,true),pitch=w+pad;
  std::vector<uint8_t> indexed(size_t(pitch)*h,17),classic(size_t(w)*h*4),output(size_t(w)*h*4);DetailPlane detail;
  LightingFrame lights;lights.reset(w*2,h*2);if(light)for(int i=0;i<8;++i)lights.add({float(i*233+123),float(i*97+71),140,.4f,.7f,1.f,.9f});LightingScope scope(&lights);
  std::vector<double> terrain,sprites,fog,present,total;uint64_t sequence=1469598103934665603ull;
  for(int frame=-3;frame<13;++frame){auto start=Clock137::now();if(!detail.begin(true,indexed.data(),pitch,w,h,shown))throw std::runtime_error("begin failed");
   auto stage=Clock137::now();DrawOptions ground;ground.opaque_terrain=ground.flat_terrain_lighting=true;
   const int offset=frame<0?0:frame%3;for(int y=-offset;y<h;y+=32)for(int x=-offset;x<w;x+=32)if(!detail.draw(tile,x,y,false,white,palette,wpe.data(),indexed.data(),false,ground))throw std::runtime_error("terrain fallback");double t=elapsed137(stage);stage=Clock137::now();
   for(int n=0;n<48*10000/(percent*percent);++n){int x=(n*97+frame*3+w)%w,y=(n*67+frame+shown)%shown;DrawOptions opts;opts.opacity=191;opts.phase=frame+3;opts.effect=n%11==0?SpriteEffect::Additive:SpriteEffect::Normal;detail.draw(sprite,x,y,false,white,palette,wpe.data(),indexed.data(),false,opts);}double s=elapsed137(stage);stage=Clock137::now();
   for(int y=0;y<shown;++y)for(int x=0;x<w;++x){int level=(x/113+y/89)%32;detail.fog(x,y,level);}double f=elapsed137(stage);stage=Clock137::now();
   for(int y=0;y<h;++y)for(int x=0;x<w;++x)std::memcpy(classic.data()+(size_t(y)*w+x)*4,wpe.data()+size_t(indexed[size_t(y)*pitch+x])*4,4);
   detail.present(output.data(),size_t(w)*4,classic.data(),size_t(w)*4,w,h,1);double p=elapsed137(stage),all=elapsed137(start);
   if(frame>=0){terrain.push_back(t);sprites.push_back(s);fog.push_back(f);present.push_back(p);total.push_back(all);sequence=(sequence^hash137(output))*1099511628211ull;}
  }
  auto memory=detail.memory_stats133();std::cout<<"CASE {\"zoomPercent\":"<<percent<<",\"width\":"<<w<<",\"height\":"<<h<<",\"padding\":"<<pad<<",\"lights\":"<<(light?"true":"false")<<",\"terrainMedianMs\":"<<median137(terrain)<<",\"spritesMedianMs\":"<<median137(sprites)<<",\"fogMedianMs\":"<<median137(fog)<<",\"presentMedianMs\":"<<median137(present)<<",\"totalMedianMs\":"<<median137(total)<<",\"rasterSequence\":\""<<sequence<<"\",\"memoryBytes\":"<<memory.total_bytes<<"}\n";
 }
 std::cout<<"RESULT {\"passed\":true,\"cases\":12,\"samplesPerCase\":13,\"warmup\":3,\"hardwarePerformanceEvidence\":false}\n";
 }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
