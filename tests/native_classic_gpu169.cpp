#include "gpu132_egl.h"
#include "../native/gpu_renderer.h"
#include "../native/remastered/compositor.h"
#include <iostream>
#include <numeric>
namespace hd=stardroid::remastered::live;namespace gpu=stardroid::gpu;
using Bytes=std::vector<uint8_t>;
static unsigned checks=0,cases=0;
void need(bool ok,const char* message){++checks;if(!ok)throw std::runtime_error(message);}
static constexpr int W=97,H=73,P=107;
struct Frame {
 Bytes cpu=Bytes(P*H),reference=Bytes(P*H);std::array<uint8_t,1024> palette{};hd::Palette quantizer;
 hd::DetailPlane plane;
 Frame(uint64_t epoch=10,bool mutableAssets=false){
  for(unsigned i=0;i<256;++i){palette[i*4]=i;palette[i*4+1]=uint8_t(i*19);palette[i*4+2]=uint8_t(i*37);palette[i*4+3]=255;}
  for(int y=0;y<H;++y)for(int x=0;x<W;++x)cpu[y*P+x]=reference[y*P+x]=uint8_t(x*13+y*27);
  hd::SceneScope scope(&gpu::scene());need(plane.begin(false,cpu.data(),P,W,H,H,palette.data()),"begin");
  need(gpu::scene().classic_enable169(epoch,mutableAssets),"Classic disabled");
 }
 void draw(const hd::ClassicBitmap169& image,const hd::ClassicDraw169& o){
  need(gpu::scene().classic_draw169(image,o),"Classic draw fell back");
  const auto before=reference;
  for(int y=std::max(0,o.top);y<std::min(H,o.bottom);++y)for(int x=std::max(0,o.left);x<std::min(W,o.right);++x){
   const int sx=o.flipped?image.width-1-(x-o.x):x-o.x,sy=y-o.y;const auto at=(size_t(sy)*image.width+sx)*2;
   const unsigned raw=image.pixels[at];if(!image.pixels[at+1]||(o.zero_transparent&&!raw))continue;
   unsigned value=o.remap[raw],old=before[y*P+x];
   auto alpha=[&](){unsigned row=(value+255)&255;return row>=o.table_size/256?0:unsigned(o.table[row*256+old]);};
   if(o.effect==1)value=o.table[old];
   else if(o.effect==2)value=alpha();
   else if(o.effect==3){value=alpha();if(o.selector[raw]>o.threshold)value=o.remap[raw];}
   else if(o.effect==4 && o.selector[raw]<o.cloak_threshold)value=before[y*P+std::min(W-1,x+int(o.selector[raw]))];
   reference[y*P+x]=uint8_t(value);
  }
 }
 void write(int x,int y,int n,uint8_t value){plane.retire(cpu.data()+y*P+x,n);std::fill_n(cpu.data()+y*P+x,n,value);std::fill_n(reference.data()+y*P+x,n,value);}
 void compare(const char* name){
  plane.finish_gpu();const auto rgba=gpu132_read_texture(gpu::world_texture(),gpu::world_width(),gpu::world_height());
  for(int y=0;y<H;++y)for(int x=0;x<W;++x)for(int c=0;c<4;++c){++checks;const auto at=(y*W+x)*4+c;
   if(rgba[at]!=palette[reference[y*P+x]*4+c])throw std::runtime_error(std::string(name)+" pixel "+std::to_string(x)+","+std::to_string(y)+" channel "+std::to_string(c)+" expected "+std::to_string(palette[reference[y*P+x]*4+c])+" actual "+std::to_string(rgba[at]));}
  ++cases;std::cout<<"CASE "<<name<<" exact\n";
 }
};
int main(){try{
 auto context=std::make_unique<Gpu132Egl>();
 Bytes pixels(31*29*2);for(int y=0;y<29;++y)for(int x=0;x<31;++x){pixels[(y*31+x)*2]=uint8_t(x*5+y*7);pixels[(y*31+x)*2+1]=(x+y)%5?255:0;}
 hd::ClassicBitmap169 image{19,31,29,pixels.data()};
 std::array<uint8_t,65536> table{};for(unsigned i=0;i<table.size();++i)table[i]=uint8_t((i/256)*3+(i%256)*7);
 std::array<uint8_t,256> selector{};for(unsigned i=0;i<256;++i)selector[i]=i%9;
 for(int effect=0;effect<=4;++effect)for(bool flip:{false,true}){
  Frame f;hd::ClassicDraw169 o;o.x=-3;o.y=11;o.left=0;o.top=11;o.right=28;o.bottom=40;o.effect=effect;o.flipped=flip;
  o.threshold=5;o.phase=57;o.table=table.data();o.table_size=effect==1?256:256*18;o.selector=selector.data();
  for(unsigned i=8;i<16;++i)o.remap[i]=128+i;
  f.draw(image,o);f.write(2,16,27,203);o.x=24;o.y=28;o.left=24;o.top=28;o.right=55;o.bottom=57;f.draw(image,o);
  f.compare(("effect-"+std::to_string(effect)+(flip?"-flip":"")).c_str());
  if(effect==4)for(int threshold:{0,4,8}){o.cloak_threshold=threshold;f.draw(image,o);f.compare("unseen-cloak-transition");}
  need(gpu::statistics().classic_readbacks==0,"Common effect performed readback");
 }
 {Frame f;hd::ClassicDraw169 o;o.x=3;o.y=3;o.left=3;o.top=3;o.right=34;o.bottom=32;o.zero_transparent=true;f.draw(image,o);f.compare("opaque-zero-vs-transparent");
  auto before=gpu::statistics();o.x=40;o.left=40;o.right=71;f.draw(image,o);f.compare("cache-hit");need(gpu::statistics().classic_texture_uploads==before.classic_texture_uploads,"Cache reuploaded immutable image");
  need(f.plane.sync_indexed(7,7,23,19,f.quantizer),"readback rejected");for(int y=7;y<19;++y)for(int x=7;x<23;++x)need(f.cpu[y*P+x]==f.reference[y*P+x],"readback lost palette index");
 }
 {Frame f;hd::ClassicDraw169 o;o.x=20;o.y=15;o.left=20;o.top=15;o.right=51;o.bottom=44;f.draw(image,o);
  std::array<uint8_t,8*8> grid{};for(unsigned i=0;i<grid.size();++i)grid[i]=i%32;
  hd::FogGrid165 g{grid.data(),8,8,-1,-1,13,19,table.data()};f.plane.begin_fog();need(f.plane.fog_grid165(g),"GPU fog rejected");
  for(int y=0;y<H;++y)for(int x=0;x<W;++x){unsigned light=g.light_at(x,y);if(light<31)f.reference[y*P+x]=table[light*256+f.reference[y*P+x]];}
  f.write(5,5,7,221);f.compare("fog-exact-palette-interpolation");
 }
 {Frame f(20);need(!gpu::scene().classic_has169(image.identity,image.width,image.height),"map change retained image");hd::ClassicDraw169 o;o.x=0;o.y=0;o.left=0;o.top=0;o.right=31;o.bottom=29;f.draw(image,o);f.compare("new-map-epoch");}
 {Frame f(20,true);need(!gpu::scene().classic_has169(image.identity,image.width,image.height),"mutable EUD retained stale image");pixels[0]=147;pixels[1]=255;hd::ClassicDraw169 o;o.right=31;o.bottom=29;f.draw(image,o);f.compare("mutable-EUD-assets");}
 {Frame f(21);hd::ClassicDraw169 o;const auto before=gpu::statistics();
  for(int i=0;i<400;++i){o.x=(i*13)%W-15;o.y=(i*7)%H-13;o.left=std::max(0,o.x);o.top=std::max(0,o.y);o.right=std::min(W,o.x+31);o.bottom=std::min(H,o.y+29);o.flipped=i%2;f.draw(image,o);}
  f.compare("400-ordered-atlas-sprites");const auto after=gpu::statistics();
  need(after.classic_draws-before.classic_draws==400,"Sprite count");need(after.draws-before.draws<=4,"Opaque sprites were not batched");
  need(after.classic_readbacks==before.classic_readbacks,"Opaque batch read back");need(after.classic_texture_uploads-before.classic_texture_uploads==1,"Atlas upload duplicated");
  std::cout<<"BATCH logical=400 gpu_draws="<<after.draws-before.draws<<" textures="<<after.classic_texture_uploads-before.classic_texture_uploads<<"\n";
 }
 {Frame f(22);hd::ClassicDraw169 o;o.right=31;o.bottom=29;o.effect=2;o.table=table.data();o.table_size=65536;f.draw(image,o);f.compare("256-row-alpha-zero-wrap");}
 {Frame f(22);hd::ClassicDraw169 o;o.right=31;o.bottom=29;f.draw(image,o);
  Bytes grid(300*3,12);hd::FogGrid165 g{grid.data(),300,3,0,0,0,0,table.data()};f.plane.begin_fog();need(!f.plane.fog_grid165(g),"Oversized grid should request safe fallback");
  need(f.plane.sync_indexed(0,0,W,H,f.quantizer),"Fog fallback read failed");
  for(int y=0;y<H;++y)for(int x=0;x<W;++x){f.cpu[y*P+x]=table[12*256+f.cpu[y*P+x]];f.reference[y*P+x]=table[12*256+f.reference[y*P+x]];}
  f.plane.end_fog(table.data());f.compare("fog-capability-fallback-exact-indices");
 }
 {Frame f(23);Bytes huge(2048*2048*2);for(size_t i=0;i<huge.size();i+=2){huge[i]=uint8_t(i/2);huge[i+1]=255;}
  hd::ClassicDraw169 o;o.right=8;o.bottom=8;
  for(int i=0;i<6;++i){hd::ClassicBitmap169 large{uint64_t(100+i),2048,2048,huge.data()};o.x=i;o.y=i;o.left=i;o.top=i;o.right=i+8;o.bottom=i+8;f.draw(large,o);}
  f.compare("bounded-atlas-eviction-preserves-pending-draws");need(gpu::statistics().classic_texture_bytes<=(33u<<20),"Classic cache exceeded budget");
  {hd::SceneScope scope(&gpu::scene());hd::DetailPlane details;need(details.begin(true,f.cpu.data(),P,W,H,H,f.palette.data()),"HD afterClassic failed");details.finish_gpu();}
  need(gpu::statistics().classic_texture_bytes==0,"HD transition retained Classic atlas");
 }
 gpu::release();need(gpu::statistics().classic_texture_bytes==0,"Release leaked Classic textures");
 {Frame f(24);hd::ClassicDraw169 o;o.right=31;o.bottom=29;f.draw(image,o);f.compare("Classic-after-HD-and-release");}
 context.reset();gpu::abandon();context=std::make_unique<Gpu132Egl>();
 {Frame f(24);need(!gpu::scene().classic_has169(image.identity,31,29),"Context loss retained stale texture name");hd::ClassicDraw169 o;o.right=31;o.bottom=29;f.draw(image,o);f.compare("new-context-after-abandon");}
 gpu::release();std::cout<<"RESULT {\"passed\":true,\"cases\":"<<cases<<",\"checks\":"<<checks<<"}\n";return 0;
 }catch(const std::exception& e){std::cerr<<e.what()<<'\n';gpu::release();return 1;}}
