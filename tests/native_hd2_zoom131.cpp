// Truecolor display-density resolve and the Android-only opaque HUD cutoff.
#include "../native/remastered/terrain.h"
#include <iostream>
#include <stdexcept>
using namespace stardroid::remastered::live;
static unsigned checks=0;
static void need(bool ok,const char* why){++checks;if(!ok)throw std::runtime_error(why);}
static std::array<uint8_t,1024> colors(){std::array<uint8_t,1024> c{};for(unsigned i=0;i<256;++i){c[i*4]=(i>>5)*255/7;c[i*4+1]=((i>>2)&7)*255/7;c[i*4+2]=(i&3)*255/3;c[i*4+3]=255;}return c;}
static const auto wpe=colors();static Palette palette;static const uint8_t white[3]={255,255,255};
struct Canvas {
 int w,h,pitch;std::vector<uint8_t> indexed;DetailPlane detail;
 Canvas(int width,int height,int pad,int visible):w(width),h(height),pitch(width+pad),indexed(size_t(pitch)*h,17){need(detail.begin(true,indexed.data(),pitch,w,h,visible),"begin failed");}
 void draw(const Pose& p,int x,int y,DrawOptions options={}){need(detail.draw(p,x,y,false,white,palette,wpe.data(),indexed.data(),false,options),"draw unexpectedly fell back");}
 std::vector<uint8_t> output(int density,int pad=13){size_t stride=size_t(w)*density*4+pad;std::vector<uint8_t> classic(size_t(w)*h*4),out(stride*h*density,0xcd);for(int y=0;y<h;++y)for(int x=0;x<w;++x)std::memcpy(classic.data()+(size_t(y)*w+x)*4,wpe.data()+size_t(indexed[size_t(y)*pitch+x])*4,4);detail.present(out.data(),stride,classic.data(),w*4,w,h,density);for(int y=0;y<h*density;++y)for(size_t x=size_t(w)*density*4;x<stride;++x)need(out[size_t(y)*stride+x]==0xcd,"resolve overwrote row padding");return out;}
};
static std::vector<Texel> texture(unsigned size,bool alpha=false){std::vector<Texel> t(size*size);for(unsigned y=0;y<size;++y)for(unsigned x=0;x<size;++x)t[y*size+x]={uint8_t(x*17+y*31+1),uint8_t(x*37+y*11+3),uint8_t(x*7+y*23+5),uint8_t(alpha?((x+y)%5?127:0):255),0};return t;}
static void resolve_case(int w,int h,int pad,int visible){Canvas full(w,h,pad,-1),clip(w,h,pad,visible);auto opaque=texture(64),alpha=texture(41,true);Pose tile{0,0,64,64,64,opaque.data()},sprite{-9,-7,41,41,41,alpha.data()};LightingFrame lights;lights.reset(w*2,h*2);lights.add({float(w),float(visible*2+12),90,1,.4f,.1f,.8f});LightingScope lighting(&lights);DrawOptions terrain;terrain.opaque_terrain=terrain.flat_terrain_lighting=true;
 for(int y=0;y<h;y+=32)for(int x=0;x<w;x+=32){full.draw(tile,x,y,terrain);clip.draw(tile,x,y,terrain);}
 for(int y=visible;y<h;++y)for(int x=0;x<w;++x)need(clip.indexed[size_t(y)*clip.pitch+x]==17,"Opaque hidden overlay changed existing Classic underlay");
 for(auto effect:{SpriteEffect::Normal,SpriteEffect::Additive,SpriteEffect::Cloak,SpriteEffect::Blue,SpriteEffect::Warp}){DrawOptions options;options.effect=effect;options.phase=23;full.draw(sprite,w/2,visible-3,options);clip.draw(sprite,w/2,visible-3,options);}
 for(int y=0;y<h;++y)for(int x=0;x<w;x+=7){full.detail.fog(x,y,((x+y)%31)+1);clip.detail.fog(x,y,((x+y)%31)+1);}
 // Classic foreground ownership and padded-row offsets cross block boundaries.
 for(int y=1;y<h;y+=19){full.detail.retire(full.indexed.data()+size_t(y)*full.pitch+1,std::min(35,w-1));clip.detail.retire(clip.indexed.data()+size_t(y)*clip.pitch+1,std::min(35,w-1));}
 const auto high=full.output(2),clipped=clip.output(2),low=clip.output(1);const size_t hiStride=size_t(w)*8+13,loStride=size_t(w)*4+13;
 for(int y=0;y<visible;++y)for(int x=0;x<w;++x)for(int c=0;c<4;++c){unsigned sum=0;for(int dy=0;dy<2;++dy)for(int dx=0;dx<2;++dx){const size_t at=size_t(y*2+dy)*hiStride+size_t(x*2+dx)*4+c;need(high[at]==clipped[at],"HUD cutoff changed visible HD light/effect/fog");sum+=high[at];}need(low[size_t(y)*loStride+x*4+c]==(sum+2)/4,"1x is not final truecolor box average");}
 // No holes in the invisible indexed terrain band, even with detail suppressed.
 if(visible<h)need(std::any_of(clip.indexed.begin()+size_t(visible)*clip.pitch,clip.indexed.end(),[](uint8_t v){return v!=17;}),"hidden indexed terrain was skipped");
 need(clip.detail.begin(false,clip.indexed.data(),clip.pitch,w,h,visible)==false,"disabled plane active");auto classic=clip.output(1),tight=clip.output(1,0);for(int y=0;y<h;++y)for(int x=0;x<w;++x)for(int c=0;c<4;++c){need(classic[size_t(y)*loStride+x*4+c]==wpe[size_t(clip.indexed[size_t(y)*clip.pitch+x])*4+c],"disabled1x did not copy classic");need(tight[(size_t(y)*w+x)*4+c]==classic[size_t(y)*loStride+x*4+c],"tight classic copy differs");}
 need(clip.detail.begin(true,clip.indexed.data(),clip.pitch,w,h,h),"full height recovery failed");clip.draw(tile,0,0,terrain);clip.output(1);
}
static void packed_average(){
 uint32_t random=0x651b17u;uint8_t storage[17];
 for(unsigned trial=0;trial<65536;++trial){
  for(unsigned i=1;i<17;++i){random=random*1664525u+1013904223u;storage[i]=uint8_t(random>>24);}
  if(trial<256)for(unsigned i=1;i<17;++i)storage[i]=uint8_t(trial);
  const uint32_t word=box_rgba4(storage+1);uint8_t out[4];std::memcpy(out,&word,4);
  for(unsigned c=0;c<4;++c){unsigned sum=0;for(unsigned i=0;i<4;++i)sum+=storage[1+i*4+c];need(out[c]==(sum+2)/4,"Packed RGBA average changed a channel/carry/rounding");}
 }
}
static void rounding(){
 for(int h=1;h<=1920;++h){int v=hud_visible_rows(h,true);need(v==std::min(h,(h*376+479)/480+1),"HUD cutoff lost fractional/bilinear guard row");need(hud_visible_rows(h,false)==h,"No-HUD viewport clipped");}
 need(hud_visible_rows(686,true)==539,"70% pinch zoom lost guard row");need(hud_visible_rows(2147483647,true)==1682195525,"HUD rounding overflowed");
 for(int h:{480,686,960})for(int density:{1,2})for(int physical:{480,720,960,1080,1170,1441}){
  const int rows=hud_visible_rows(h,true)*density;
  for(int y=0;y<physical;++y){
   if((y+.5)*480>=physical*376.)break;
   const double sample=(y+.5)*h*density/physical-.5;
   const int first=std::max(0,int(std::floor(sample))),second=std::min(h*density-1,first+1);
   need(first<rows && second<rows,"Canvas bilinear support reaches hidden diffuse rows");
  }
 }
}

static void truecolor(){Canvas c(1,1,0,-1);std::vector<Texel> t{{1,3,5,255,0},{9,11,13,255,0},{17,19,21,255,0},{25,27,29,255,0}};Pose p{0,0,2,2,2,t.data()};c.draw(p,0,0);auto out=c.output(1);need(out[0]==13&&out[1]==15&&out[2]==17&&out[3]==255,"1x lost exact non-palette truecolor");need(out[0]!=wpe[size_t(c.indexed[0])*4]||out[1]!=wpe[size_t(c.indexed[0])*4+1]||out[2]!=wpe[size_t(c.indexed[0])*4+2],"truecolor test accidentally used palette color");}
int main(){try{palette.prepare(wpe.data());rounding();packed_average();truecolor();resolve_case(53,47,7,31);resolve_case(53,47,7,0);resolve_case(53,47,7,47);resolve_case(1040,480,0,hud_visible_rows(480,true));resolve_case(2080,960,3,hud_visible_rows(960,true));std::cout<<"RESULT {\"passed\":true,\"checks\":"<<checks<<",\"cases\":5,\"maxLogicalWidth\":2080,\"maxLogicalHeight\":960,\"truecolor1x\":true,\"visibleBoxReferenceExact\":true,\"hiddenBandClipped\":true}\n";}catch(const std::exception&e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
