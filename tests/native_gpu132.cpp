// Execute the production GLES backend and compare it with the retained CPU
// compositor. No shader, GL call or SceneSink implementation is stubbed here.
#include "gpu132_egl.h"
#include "../native/gpu_renderer.h"
#include "../native/remastered/terrain.h"
#include <functional>
#include <iostream>
#include <iomanip>
#include <sstream>

namespace hd=stardroid::remastered::live;
namespace gpu=stardroid::gpu;
using Bytes=std::vector<uint8_t>;
static unsigned checks=0,cases=0,failures=0;
static void need(bool ok,const std::string& why){++checks;if(!ok)throw std::runtime_error(why);}
static std::array<uint8_t,1024> wpe=[] {
 std::array<uint8_t,1024> p{};
 for(unsigned i=0;i<256;++i){p[i*4]=uint8_t((i>>5)*255/7);p[i*4+1]=uint8_t(((i>>2)&7)*255/7);p[i*4+2]=uint8_t((i&3)*255/3);p[i*4+3]=255;}
 return p;
}();
static hd::Palette palette;
static const uint8_t tint[3]={39,185,253};
struct Frame {
 int w,h,shown,pitch;bool useGPU,hdEnabled;Bytes indexed;hd::DetailPlane detail;
 Frame(bool gpuMode,bool hdMode,int width=96,int height=80,int visible=71):w(width),h(height),shown(visible),pitch(width+7),useGPU(gpuMode),hdEnabled(hdMode),indexed(size_t(pitch)*height,0xda){
  for(int y=0;y<h;++y)for(int x=0;x<w;++x)indexed[size_t(y)*pitch+x]=uint8_t(x*11+y*19);
  hd::SceneScope scope(useGPU?&gpu::scene():nullptr);
  bool ready=detail.begin(hdEnabled,indexed.data(),pitch,w,h,shown,wpe.data());
  need(ready==(hdEnabled||useGPU),"Unexpected begin status");
  need(detail.gpu_active()==useGPU,"Did not use requested production backend");
 }
 void draw(const hd::Pose& pose,int x,int y,hd::DrawOptions options={},bool flip=false,bool shadow=false){
  need(detail.draw(pose,x,y,flip,tint,palette,wpe.data(),indexed.data(),shadow,options),"Pose unexpectedly fell back");
 }
 void write(int x,int y,int n,uint8_t value,bool underlay=false){
  auto* dest=indexed.data()+size_t(y)*pitch+x;
  if(underlay)detail.underlay(dest,n);else detail.retire(dest,n);
  std::fill(dest,dest+n,value);
 }
 Bytes output(){
  const int scale=hdEnabled?2:1;
  if(useGPU){detail.finish_gpu();need(gpu::valid(),"Production backend invalid");need(gpu::world_width()==w*scale&&gpu::world_height()>=shown*scale,"Unexpected GPU dimensions");auto out=gpu132_read_texture(gpu::world_texture(),gpu::world_width(),gpu::world_height());out.resize(size_t(w)*shown*scale*scale*4);return out;}
  Bytes classic(size_t(w)*h*4),out(size_t(w)*h*scale*scale*4);
  for(int y=0;y<h;++y)for(int x=0;x<w;++x)std::memcpy(classic.data()+(size_t(y)*w+x)*4,wpe.data()+size_t(indexed[size_t(y)*pitch+x])*4,4);
  detail.present(out.data(),size_t(w)*scale*4,classic.data(),w*4,w,h,scale);out.resize(size_t(w)*shown*scale*scale*4);return out;
 }
};
struct Fixture {
 std::vector<hd::Texel> pixels;
 std::vector<hd::MaterialTexel> material;
 hd::Pose pose;
 Fixture(int size,bool alpha,bool lit=false):pixels(size_t(size)*size),material(lit?size_t(size)*size:0){
  for(int y=0;y<size;++y)for(int x=0;x<size;++x){size_t i=size_t(y)*size+x;pixels[i]={uint8_t(x*17+y*31+1),uint8_t(x*37+y*11+3),uint8_t(x*7+y*23+5),uint8_t(alpha?((x+y)%5?127:0):255),uint8_t(x*13+y*7)};
   if(lit){auto&m=material[i];m={{uint8_t(x*2+51),uint8_t(y*3+11),231},uint8_t(x*7),uint8_t(y*5),{19,37,67},uint8_t(89+(x+y)%167),uint8_t(x*11+y*5),{3,11,5},uint8_t((x+y)%7?211:0)};}}
  pose={-7,-9,size,size,size,pixels.data(),lit?material.data():nullptr,hd::next_gpu_identity()};
 }
};
struct Comparison {std::string name;unsigned maxDelta=0;uint64_t changed=0,total=0;double mean=0;unsigned tolerance=0;};
static std::vector<Comparison> results;
static void compare(const std::string& name,const Bytes& cpu,const Bytes& actual,unsigned tolerance){
 need(cpu.size()==actual.size(),name+": mismatched output size");Comparison c;c.name=name;c.tolerance=tolerance;c.total=cpu.size();uint64_t sum=0;
 for(size_t i=0;i<cpu.size();++i){unsigned delta=unsigned(std::abs(int(cpu[i])-int(actual[i])));c.maxDelta=std::max(c.maxDelta,delta);c.changed+=delta!=0;sum+=delta;}
 c.mean=double(sum)/std::max(size_t(1),cpu.size());results.push_back(c);++cases;
 std::cout<<"CASE "<<name<<" max="<<c.maxDelta<<" changed="<<c.changed<<" mean="<<c.mean<<" tolerance="<<tolerance<<std::endl;
 if(c.maxDelta>tolerance){for(size_t i=0,printed=0;i<cpu.size()&&printed<12;++i)if(unsigned(std::abs(int(cpu[i])-int(actual[i])))>tolerance){std::cerr<<"DIFF "<<i<<" CPU="<<int(cpu[i])<<" GPU="<<int(actual[i])<<'\n';++printed;}}
 ++checks;if(c.maxDelta>tolerance){++failures;std::cerr<<"FAIL "<<name<<": GPU differs beyond declared tolerance\n";}
}
using Action=std::function<void(Frame&)>;
static void run(const std::string& name,const Action& action,unsigned tolerance=0,bool hdMode=true,int w=96,int h=80,int shown=71){
 Frame cpu(false,hdMode,w,h,shown);action(cpu);auto expected=cpu.output();
 Frame accelerated(true,hdMode,w,h,shown);action(accelerated);compare(name,expected,accelerated.output(),tolerance);
}
static void basic(){
 run("classic-indexed-palette",[](Frame&){},0,false);
 run("classic-padded-foreground-writes",[](Frame&f){for(int y=0;y<f.shown;y+=3)f.write(2,y,37,uint8_t(y*3));},0,false);
 Fixture alpha(41,true),opaque(64,false),lit(43,true,true);
 opaque.pose.left=opaque.pose.top=0;for(auto& p:opaque.pixels)p.team=0;
 hd::DrawOptions terrain;terrain.opaque_terrain=true;terrain.flat_terrain_lighting=true;
 auto ground=[&](Frame&f){for(int y=0;y<f.shown;y+=32)for(int x=0;x<f.w;x+=32)f.draw(opaque.pose,x,y,terrain);};
 run("opaque-terrain",ground);
 for(auto effect:{hd::SpriteEffect::Normal,hd::SpriteEffect::Additive,hd::SpriteEffect::Blue,hd::SpriteEffect::Cloak,hd::SpriteEffect::Warp,hd::SpriteEffect::Solid}){
  hd::DrawOptions option;option.effect=effect;option.opacity=191;option.phase=23;option.solid={{67,123,217}};
  if(effect==hd::SpriteEffect::Warp)option.warp_texture179=&opaque.pose;
  run("effect-"+std::to_string(int(effect)),[&](Frame&f){ground(f);f.draw(alpha.pose,20,16,option);f.draw(alpha.pose,25,21,option,true);f.draw(alpha.pose,2,4,option);f.draw(alpha.pose,90,69,option);});
 }
 for(unsigned threshold:{0u,4u,8u}){
  run("unseen-cloak-"+std::to_string(threshold),[&](Frame& f){
   ground(f);hd::DrawOptions o;o.effect=hd::SpriteEffect::Cloak;o.cloak_threshold=threshold;f.draw(alpha.pose,20,16,o);
  });
 }
 run("own-cloak-opacity128",[&](Frame&f){ground(f);hd::DrawOptions o;o.opacity=128;f.draw(opaque.pose,21,19,o);});
 run("shadow",[&](Frame&f){ground(f);f.draw(alpha.pose,20,16,{},false,true);});
 run("same-index-foreground-retirement",[&](Frame&f){ground(f);f.draw(alpha.pose,20,16);for(int y=10;y<45;y+=3)f.write(8,y,43,13);});
 run("classic-underlay-preserves-HD-logical-quad",[&](Frame&f){f.draw(alpha.pose,20,16);for(int y=2;y<45;++y)f.write(3,y,55,215,true);});
 std::array<uint8_t,32*256> dark{};for(unsigned light=0;light<32;++light)for(unsigned index=0;index<256;++index)dark[light*256+index]=palette.index((wpe[index*4]*light+15)/31,(wpe[index*4+1]*light+15)/31,(wpe[index*4+2]*light+15)/31);
 auto fog=[&](Frame&f){f.detail.begin_fog();for(int y=0;y<f.shown;++y)for(int x=0;x<f.w;++x){unsigned level=(x/3+y/4)%32;f.detail.fog(x,y,level);auto&pixel=f.indexed[size_t(y)*f.pitch+x];pixel=dark[level*256+pixel];}f.detail.end_fog(dark.data());};
 run("classic-fog-palette",fog,0,false);
 run("HD-fog-all32-levels",[&](Frame&f){ground(f);f.draw(alpha.pose,20,16);fog(f);});
 run("mixed-ownership-fog",[&](Frame&f){f.draw(alpha.pose,20,16);fog(f);});
 run("interleaved-classic-HD-layers",[&](Frame&f){ground(f);for(int i=0;i<8;++i){f.draw(alpha.pose,20+i*3,16+i);f.write(12,18+i*2,61,uint8_t(i*11));}});
 hd::LightingFrame lights;lights.reset(192,160);lights.add({64,42,115,.3f,1.f,.7f,1.1f});lights.add({148,145,100,1.f,.2f,.8f,.8f});
 run("terrain-dynamic-light",[&](Frame&f){hd::LightingScope scope(&lights);ground(f);},2);
 run("material-team-color-light",[&](Frame&f){hd::LightingScope scope(&lights);ground(f);f.draw(lit.pose,23,28);f.draw(lit.pose,62,30,{},true);},3);
 run("material-effects-disabled",[&](Frame&f){f.draw(lit.pose,23,28);f.draw(lit.pose,62,30,{},true);});
 for(int width:{53,127,208})run("resize-"+std::to_string(width),[&](Frame&f){ground(f);f.draw(alpha.pose,12,15);},0,true,width,82,73);
 run("return-classic-after-HD",[](Frame&f){f.write(3,4,21,19);},0,false,51,37,31);
}
static void actual_assets(const std::string& path){
 auto pack=hd::read_pack(path);need(pack->count==999,"Full actual sprite pack missing");
 hd::LightingFrame lights;lights.reset(384,320);lights.add({170,140,150,.8f,.5f,.2f,1.2f});
 for(unsigned id:{0u,13u,36u,63u,122u,145u,228u,325u,348u,508u,527u,758u}){
  auto art=pack->get(id,0);need(art&&!art->poses.empty(),"Actual pose unavailable "+std::to_string(id));const auto&pose=art->poses[0];
  run("actual-image-"+std::to_string(id),[&](Frame&f){hd::LightingScope scope(&lights);f.draw(pose,65,48);f.draw(pose,127,69,{},true);},3,true,192,160,143);
 }
 for(const auto* tileset:{"badlands","platform","install","ashworld","jungle","desert","ice","twilight"}){
  hd::TerrainFile file;file.open(path+"/hd2/tileset/"+tileset+".dds.vr4",true);const auto image=file.decode(std::min(size_t(17),file.size()-1));
  std::vector<hd::Texel> pixels(size_t(image.width)*image.height);for(size_t i=0;i<pixels.size();++i)pixels[i]={image.rgba[i*4],image.rgba[i*4+1],image.rgba[i*4+2],image.rgba[i*4+3],0};
  hd::Pose pose{0,0,int(image.width),int(image.height),int(image.width),pixels.data(),nullptr,hd::next_gpu_identity()};
  run(std::string("actual-terrain-")+tileset,[&](Frame&f){hd::LightingScope scope(&lights);hd::DrawOptions o;o.flat_terrain_lighting=o.opaque_terrain=true;for(int y=0;y<f.shown;y+=32)for(int x=0;x<f.w;x+=32)f.draw(pose,x,y,o);},2);
 }
}
int main(int argc,char**argv){try{
 std::cout.setf(std::ios::unitbuf);need(argc==2,"Usage: gpu132 NORMALIZED_HD_PACK");palette.prepare(wpe.data());
 std::string renderer,version;
 {Gpu132Egl egl;renderer=egl.renderer();version=egl.version();basic();actual_assets(argv[1]);gpu::release();need(!gpu::valid(),"release retained valid scene");}
 {Gpu132Egl egl;run("fresh-context-after-release",[](Frame&f){f.write(3,4,21,19);},0,false);gpu::abandon();}
 {Gpu132Egl egl;run("fresh-context-after-loss",[](Frame&f){f.write(3,4,21,19);},0,false);gpu::release();}
 std::cout<<"RESULT {\"passed\":"<<(failures?"false":"true")<<",\"checks\":"<<checks<<",\"cases\":"<<cases<<",\"renderer\":\""<<renderer<<"\",\"glVersion\":\""<<version<<"\",\"realGLES\":true,\"hardwarePerformanceEvidence\":false,\"results\":[";
 for(size_t i=0;i<results.size();++i){const auto&r=results[i];if(i)std::cout<<',';std::cout<<"{\"name\":\""<<r.name<<"\",\"maxChannelDelta\":"<<r.maxDelta<<",\"changedChannels\":"<<r.changed<<",\"meanAbsoluteDelta\":"<<r.mean<<",\"tolerance\":"<<r.tolerance<<'}';}
 std::cout<<"]}\n";return failures?1:0;
 }catch(const std::exception&e){std::cerr<<"FAIL "<<e.what()<<'\n';gpu::release();return 1;}}
