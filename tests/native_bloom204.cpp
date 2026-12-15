// Compare the mobile postprocess with an independent downsampled Gaussian oracle.
#define main retained_gpu132_main
#include "native_gpu132.cpp"
#undef main
#include <set>

namespace {
constexpr int w=64,h=48,sw=2*w,sh=2*h;
struct Art {
  std::vector<hd::Texel> diffuse;
  std::vector<hd::MaterialTexel> materials;
  hd::Pose pose;
  explicit Art(bool emissive, bool transparent=false):diffuse(16*16),materials(16*16) {
    for(size_t n=0;n<diffuse.size();++n) {
      unsigned alpha=transparent?0:255;
      diffuse[n]={0,0,0,uint8_t(alpha),0};
      auto& m=materials[n];
      m.nx=m.ny=128; m.alpha=alpha;
      m.emit[0]=emissive?128:0; m.emit[1]=emissive?64:0;
    }
    pose={0,0,16,16,16,diffuse.data(),materials.data(),hd::next_gpu_identity()};
  }
};
Bytes render(bool on,Art& art,bool cover=false,bool fog=false,bool unlit=false) {
  gpu::set_bloom204(on);
  Frame f(true,true,w,h,h);
  std::fill(f.indexed.begin(),f.indexed.end(),0);
  hd::LightingFrame lights;lights.reset(sw,sh);
  hd::LightingScope scope(&lights);
  hd::DrawOptions opts;opts.unlit180=unlit;
  f.draw(art.pose,24,16,opts);
  if(cover) for(int row=16;row<24;++row) f.write(24,row,8,0);
  f.detail.finish_gpu();
  if(fog) {
    std::array<uint8_t,8192> dark{};
    f.detail.begin_fog();
    for(int y=0;y<h;++y) for(int x=0;x<w;++x) f.detail.fog(x,y,0);
    f.detail.end_fog(dark.data());
  }
  gpu::resolve_bloom204();
  return f.output();
}

int sample(const std::vector<int>& a,int lw,int lh,int x,int y){
  return a[std::clamp(y,0,lh-1)*lw+std::clamp(x,0,lw-1)];
}
std::vector<int> reference(const Bytes& source,unsigned channel){
  const int lw=sw/4,lh=sh/4;
  std::vector<int> low(lw*lh),next(lw*lh);
  for(int y=0;y<lh;++y)for(int x=0;x<lw;++x){
    int sum=0; for(int v=0;v<4;++v)for(int u=0;u<4;++u)sum+=source[((4*y+v)*sw+4*x+u)*4+channel];
    low[y*lw+x]=std::lround(sum/16.);
  }
  constexpr double k[]={0.227027,0.1945946,0.1216216,0.054054,0.016216};
  for(int axis=0;axis<2;++axis){
    for(int y=0;y<lh;++y)for(int x=0;x<lw;++x){
      double sum=0;
      for(int i=-4;i<=4;++i)sum+=k[std::abs(i)]*sample(low,lw,lh,x+(axis?0:i),y+(axis?i:0));
      next[y*lw+x]=std::lround(sum);
    }
    low.swap(next);
  }
  std::vector<int> result(sw*sh);
  for(int y=0;y<sh;++y)for(int x=0;x<sw;++x){
    double u=(x+.5)/4-.5,v=(y+.5)/4-.5;
    int i=int(std::floor(u)),j=int(std::floor(v));double a=u-i,b=v-j;
    double blur=(1-b)*((1-a)*sample(low,lw,lh,i,j)+a*sample(low,lw,lh,i+1,j))+
                  b*((1-a)*sample(low,lw,lh,i,j+1)+a*sample(low,lw,lh,i+1,j+1));
    int glow=std::lround(255.*(1.-std::exp(-1.1*blur/255.)));
    result[y*sw+x]=std::min(255,source[(y*sw+x)*4+channel]+glow);
  }
  return result;
}
}

int main(int argc,char**argv){try{
  Gpu132Egl egl;palette.prepare(wpe.data());
  Art emit(true),black(false),hidden(true,true);
  auto base=render(false,emit);need(gpu::statistics().bloom_bytes204==0,"default/disabled allocation");
  auto glow=render(true,emit);
  auto expected=reference(base,0),expectedGreen=reference(base,1);int delta=0,halo=0;
  for(size_t i=0;i<expected.size();++i){
    delta=std::max(delta,std::abs(expected[i]-int(glow[4*i])));
    delta=std::max(delta,std::abs(expectedGreen[i]-int(glow[4*i+1])));
    halo+=base[i*4]==0&&glow[i*4]>0;
    need(glow[i*4+2]==0,"invented blue emission");
    need(glow[i*4+1]<=glow[i*4]&&glow[i*4+3]==255,"emission hue or opacity");
  }
  need(delta<=2&&halo>50,"Gaussian reference or empty halo: "+std::to_string(delta)+"/"+std::to_string(halo));
  auto stats=gpu::statistics();
  need(stats.bloom_bytes204==4ull*sw*sh+8ull*(sw/4)*(sh/4)&&stats.bloom_low_pixels204==sw*sh/16,"memory and postprocess budget");
  for(auto& d:black.diffuse)d={250,250,250,255,0};
  for(auto& m:black.materials){m.bright[0]=m.bright[1]=m.bright[2]=255;m.ao=255;}
  need(render(true,black)==render(false,black),"bright diffuse-only object glows");
  need(render(true,emit,true)==render(false,emit,true),"bloom leaks from covered sprite");
  need(render(true,emit,false,true)==render(false,emit,false,true),"bloom bypasses fog");
  need(render(true,hidden)==render(false,hidden),"transparent sprite glows");
  need(render(true,emit,false,false,true)==render(false,emit,false,false,true),"unlit override glows");
  need(render(false,emit)==base,"off did not restore image");
  gpu::set_bloom204(true);
  { Frame classic(true,false,w,h,h);classic.output();need(gpu::statistics().bloom_bytes204==0,"classic kept bloom targets"); }
#ifndef __ANDROID__
  { Frame oversize(true,true,1280,600,600);need(gpu::statistics().bloom_bytes204==0,"oversize target exceeded budget"); }
#endif
  unsigned imported=0,changed=0; std::vector<unsigned> changedSources;
  if(argc==2){
    auto pack=hd::read_pack(argv[1]);std::set<unsigned> seen;
    for(unsigned id=0;id<pack->source.size();++id){
      int source=pack->source[id];
      if(source<0||!seen.insert(source).second)continue;
      auto art=pack->get(id,0,true);if(!art||art->poses.empty()||!art->poses[0].material)continue;
      auto draw=[&](bool on){gpu::set_bloom204(on);Frame f(true,true,128,96,96);
        hd::LightingFrame l;l.reset(256,192);hd::LightingScope scope(&l);
        f.draw(art->poses[0],64,48);f.detail.finish_gpu();gpu::resolve_bloom204();return f.output();};
      ++imported;
      if(draw(false)!=draw(true)){++changed;changedSources.push_back(source);}
    }
    need(imported>0&&changed>0,"imported materials did not exercise bloom");
  }
  gpu::release();
  for(auto id:changedSources)std::cout<<"EMISSIVE "<<id<<'\n';
  std::cout<<"RESULT {\"passed\":true,\"gaussianMaxByteError\":"<<delta<<",\"haloPixels\":"<<halo
           <<",\"importedMaterialPoses\":"<<imported<<",\"importedChanged\":"<<changed
           <<",\"checks\":"<<checks<<",\"renderer\":\""<<egl.renderer()<<"\"}\n";
  return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<"\n";return 1;}}
