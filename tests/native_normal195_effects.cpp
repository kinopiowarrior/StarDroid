// Retain the existing independent GLES composition and compact-fog oracles.
#define main retained_gpu132_main
#include "native_gpu132.cpp"
#undef main
#include <chrono>
#include <cstdlib>
#include <fstream>

static void save165(const std::string& name,const Bytes& bytes) {
  if(const char* path=std::getenv("NORMAL195_EFFECT_CAPTURES")) {
    std::ofstream file(std::string(path)+"/"+name+".rgba",std::ios::binary);
    file.write(reinterpret_cast<const char*>(bytes.data()),bytes.size());need(bool(file),"capture failed");
  }
}
static Bytes downsample165(const Bytes& source,int width,int height) {
  Bytes out(size_t(width)*height*4);
  for(int y=0;y<height;++y)for(int x=0;x<width;++x)for(int c=0;c<4;++c)
    out[(size_t(y)*width+x)*4+c]=source[(size_t(y*2+1)*width*2+x*2+1)*4+c];
  return out;
}
#include "render165_fog.h"

static void effect195(const std::string& name,const Action& action,unsigned tolerance=0) {
  Frame cpu(false,true);action(cpu);const auto expected=cpu.output();
  Frame candidate(true,true);action(candidate);const auto actual=candidate.output();
  compare(name,expected,actual,tolerance);save165(name,actual);
}
static void effects195() {
  Fixture alpha(41,true),opaque(64,false),lit(43,true,true),pattern(37,false);
  opaque.pose.left=opaque.pose.top=0;for(auto& p:opaque.pixels)p.team=0;
  pattern.pose.left=-11;pattern.pose.top=5;for(auto& p:pattern.pixels){p.a=0;p.team=0;}
  hd::DrawOptions terrain;terrain.opaque_terrain=terrain.flat_terrain_lighting=true;
  auto ground=[&](Frame& f){for(int y=0;y<f.shown;y+=32)for(int x=0;x<f.w;x+=32)f.draw(opaque.pose,x,y,terrain);};
  for(auto kind:{hd::SpriteEffect::Normal,hd::SpriteEffect::Additive,hd::SpriteEffect::Blue,
      hd::SpriteEffect::Cloak,hd::SpriteEffect::Warp,hd::SpriteEffect::Solid,hd::SpriteEffect::Brighten}) {
    hd::DrawOptions o;o.effect=kind;o.opacity=191;o.phase=23;o.solid={{67,123,217}};
    o.warp_texture179=&pattern.pose;
    effect195("effect-"+std::to_string(int(kind)),[&](Frame& f){ground(f);f.draw(alpha.pose,20,16,o);f.draw(alpha.pose,25,21,o,true);f.draw(alpha.pose,2,4,o);f.draw(alpha.pose,90,69,o);});
  }
  for(unsigned opacity:{0u,1u,80u,128u,254u,255u}) {
    hd::DrawOptions o;o.effect=hd::SpriteEffect::Brighten;o.opacity=opacity;
    effect195("white-phase-opacity-"+std::to_string(opacity),[&](Frame& f){ground(f);f.draw(alpha.pose,25,21,o);});
  }
  hd::LightingFrame lights;lights.reset(192,160);lights.add({64,42,115,.3f,1.f,.7f,1.1f});
  for(bool field:{false,true}) {
    gpu::set_lighting_test163(field);
    for(auto kind:{hd::SpriteEffect::Normal,hd::SpriteEffect::Warp,hd::SpriteEffect::Brighten}) {
      hd::DrawOptions o;o.effect=kind;o.opacity=180;o.warp_texture179=&pattern.pose;o.unlit180=true;
      // The optional coarse lighting field has an existing approximation on the
      // lit background. The runner separately requires exact published-194 bytes.
      effect195(std::string(field?"field-":"standard-")+"unlit-"+std::to_string(int(kind)),[&](Frame& f){hd::LightingScope scope(&lights);ground(f);f.draw(lit.pose,25,21,o);},field?4:2);
    }
  }
  gpu::set_lighting_test163(false);
  effect195("alpha-then-CPU-write",[&](Frame& f){ground(f);f.draw(alpha.pose,20,16);f.write(8,19,43,13);});
  effect195("underlay-preserves-HD",[&](Frame& f){f.draw(alpha.pose,20,16);for(int y=2;y<45;++y)f.write(3,y,55,215,true);});
}

int main() {try {
  Gpu132Egl context;palette.prepare(wpe.data());effects195();fog_suite165();
  need(!failures,"Existing composition or compact fog pixels changed");
  gpu::release();
  std::cout<<"RESULT {\"passed\":true,\"checks\":"<<checks<<",\"cases\":"<<cases
      <<",\"realGLES\":true,\"renderer\":\""<<context.renderer()<<"\"}"<<std::endl;
  return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<std::endl;gpu::release();return 1;}}
