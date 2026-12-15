// The runner adds one counter at the production block-lookup entry point.
#include <cstdint>
inline uint64_t terrain_block_lookups137=0;
#include "../native/remastered/compositor.h"
#include <iostream>
#include <stdexcept>
using namespace stardroid::remastered::live;
int main(){try{
 std::array<uint8_t,1024>wpe{};for(unsigned i=0;i<256;++i){wpe[i*4]=wpe[i*4+1]=wpe[i*4+2]=i;wpe[i*4+3]=255;}Palette palette;palette.prepare(wpe.data());const uint8_t white[3]={255,255,255};
 std::vector<Texel> pixels(4096);for(unsigned i=0;i<4096;++i)pixels[i]={uint8_t(i*17),uint8_t(i*31),uint8_t(i*43),255,0};Pose tile{0,0,64,64,64,pixels.data()};DrawOptions ground;ground.opaque_terrain=true;
 for(int zoom:{1,2})for(int pad:{0,7}){
  const int w=1040*zoom,h=480*zoom,shown=hud_visible_rows(h,true),pitch=w+pad;std::vector<uint8_t>indexed(size_t(pitch)*h,17),classic(size_t(w)*h*4),out(size_t(w)*h*4);DetailPlane plane;
  if(!plane.begin(true,indexed.data(),pitch,w,h,shown))throw std::runtime_error("begin failed");terrain_block_lookups137=0;
  for(int y=0;y<shown;y+=32)for(int x=0;x<w;x+=32)if(!plane.draw(tile,x,y,false,white,palette,wpe.data(),indexed.data(),false,ground))throw std::runtime_error("draw failed");
  const uint64_t lookups=terrain_block_lookups137;if(!lookups)throw std::runtime_error("counter adapter missing");
  for(int y=0;y<h;++y)for(int x=0;x<w;++x)std::memcpy(classic.data()+(size_t(y)*w+x)*4,wpe.data()+size_t(indexed[size_t(y)*pitch+x])*4,4);plane.present(out.data(),size_t(w)*4,classic.data(),size_t(w)*4,w,h,1);
  uint64_t hash=1469598103934665603ull;for(auto b:out)hash=(hash^b)*1099511628211ull;
  std::cout<<"CASE {\"zoomPercent\":"<<100/zoom<<",\"padding\":"<<pad<<",\"blockLookups\":"<<lookups<<",\"rasterHash\":\""<<hash<<"\"}\n";
 }
 std::cout<<"RESULT {\"passed\":true}\n";
 }catch(const std::exception&e){std::cerr<<e.what()<<'\n';return 1;}}
