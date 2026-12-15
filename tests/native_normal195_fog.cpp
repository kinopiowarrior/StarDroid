// Execute the real GLES backend. The reference retains the original synchronous
// GRP-shadow algorithm; the candidate uses the same mask and palette lookup on GPU.
#include "gpu132_egl.h"
#include "../native/gpu_renderer.h"
#include "../native/remastered/compositor.h"
#include <array>
#include <functional>
#include <fstream>
#include <iostream>
#include <stdexcept>
namespace hd=stardroid::remastered::live;namespace gpu=stardroid::gpu;
using Bytes=std::vector<uint8_t>;
static uint64_t reads=0;static bool rejectCompile=false;
extern "C" {
void __real_glReadPixels(GLint,GLint,GLsizei,GLsizei,GLenum,GLenum,void*);
void __wrap_glReadPixels(GLint x,GLint y,GLsizei w,GLsizei h,GLenum f,GLenum t,void*p){++reads;__real_glReadPixels(x,y,w,h,f,t,p);}
void __real_glGetShaderiv(GLuint,GLenum,GLint*);
void __wrap_glGetShaderiv(GLuint s,GLenum p,GLint*v){__real_glGetShaderiv(s,p,v);if(rejectCompile&&p==GL_COMPILE_STATUS){*v=GL_FALSE;rejectCompile=false;}}
}
static std::string outputDirectory;
static unsigned checks=0,cases=0;static void need(bool v,const char*m){++checks;if(!v)throw std::runtime_error(m);}
struct Assets{
 std::array<uint8_t,1024>wpe{};std::array<uint8_t,256>table{};std::array<uint8_t,8192>dark{};hd::Palette palette;
 Bytes mask;std::vector<hd::Texel>pixels,partial;hd::Pose ground,detail;hd::ClassicBitmap169 bitmap;
 Assets():mask(19*13*2),pixels(128*96),partial(7*9){
  for(int i=0;i<256;++i){wpe[i*4]=uint8_t((i>>5)*255/7);wpe[i*4+1]=uint8_t(((i>>2)&7)*255/7);wpe[i*4+2]=uint8_t((i&3)*255/3);wpe[i*4+3]=255;table[i]=uint8_t(i*37+11);}
  // Identical colors with deliberately different palette remaps expose accidental
  // re-quantization of already-exact indices.
  for(int i:{7,201})for(int c=0;c<3;++c)wpe[i*4+c]=wpe[c];
  palette.prepare(wpe.data());
  for(int l=0;l<32;++l)for(int i=0;i<256;++i)dark[l*256+i]=l==0?uint8_t(0):l==31?uint8_t(i):uint8_t((i*13+l*7)&255);
  for(int y=0;y<13;++y)for(int x=0;x<19;++x){mask[(y*19+x)*2]=uint8_t(x+y);mask[(y*19+x)*2+1]=(x*7+y*11)%5?255:0;}
  mask[0]=0;mask[1]=255;
  for(int y=0;y<96;++y)for(int x=0;x<128;++x)pixels[y*128+x]={uint8_t(x*19+y*5),uint8_t(x*7+y*17),uint8_t(x*13+y*3),255,0};
  for(int y=0;y<9;++y)for(int x=0;x<7;++x)partial[y*7+x]={uint8_t(230-x*11),uint8_t(13+y*19),113,uint8_t((x+y)%3?129:0),0};
  ground={0,0,128,96,128,pixels.data(),nullptr,hd::next_gpu_identity()};detail={-1,-1,7,9,7,partial.data(),nullptr,hd::next_gpu_identity()};
  bitmap={18401,19,13,mask.data()};
 }
};
struct Frame{
 static constexpr int w=64,h=48,pitch=71;
 Assets&a;Bytes indexed;hd::DetailPlane detailPlane;bool accelerated;unsigned shadows=0;uint64_t before;
 Frame(Assets&assets,bool fast,int density):a(assets),indexed(pitch*h,0xcd),accelerated(fast),before(reads){
  for(int y=0;y<h;++y)for(int x=0;x<w;++x)indexed[y*pitch+x]=(x+y)%3==0?201:(x+y)%3==1?7:0;
  gpu::set_optimization_test(true,density==1?.5f:1.f);hd::SceneScope scope(&gpu::scene());need(detailPlane.begin(true,indexed.data(),pitch,w,h,h,a.wpe.data()),"begin failed");
  need(detailPlane.configure_indexed165(0,0,nullptr,[](void*,size_t tile,uint8_t*dst,size_t stride,int,int,int l,int t,int r,int b){for(int y=t;y<b;++y)std::fill(dst+y*stride+l,dst+y*stride+r,uint8_t(tile));}),"deferred underlay setup failed");
  need(gpu::statistics().world_density==density,"density mismatch");
 }
 void ground(){const uint8_t t[3]={255,255,255};need(gpu::scene().draw(a.ground,0,0,false,t,false,{},nullptr),"ground draw failed");}
 void partial(){const uint8_t t[3]={255,255,255};need(gpu::scene().draw(a.detail,14,11,false,t,false,{},nullptr),"partial HD draw failed");}
 void write(bool underlay){for(int y=9;y<18;++y){if(underlay)gpu::scene().underlay(y*pitch+9,13);else gpu::scene().retire(y*pitch+9,13);std::fill_n(indexed.data()+y*pitch+9,13,201);}}
 void shadow(int x=8,int y=7,bool flip=false,int clip=0){
  hd::ClassicDraw169 o;o.x=x;o.y=y;o.left=x+clip;o.top=y+clip;o.right=x+19-clip;o.bottom=y+13-clip;o.flipped=flip;o.effect=1;o.table=a.table.data();o.table_size=256;
  const int l=std::max(0,o.left),t=std::max(0,o.top),r=std::min(w,o.right),b=std::min(h,o.bottom);
  if(accelerated){detailPlane.resolve_indexed165(l,t,r,b);need(gpu::scene().classic_shadow_ready184(184),"shadow unavailable");need(gpu::scene().classic_shadow_draw184(a.bitmap,o),"shadow draw rejected");}
  else{need(detailPlane.sync_indexed(l,t,r,b,a.palette),"shadow sync failed");for(int yy=t;yy<b;++yy)for(int xx=l;xx<r;++xx){const int mx=flip?18-(xx-x):xx-x;if(!a.mask[((yy-y)*19+mx)*2+1])continue;gpu::scene().retire(yy*pitch+xx,1);auto&v=indexed[yy*pitch+xx];v=a.table[v];}}
  ++shadows;
 }
 void fog(bool grid=false){
  gpu::scene().begin_fog();
  if(grid){std::array<uint8_t,16> levels{};for(unsigned i=0;i<levels.size();++i)levels[i]=uint8_t((i*7)%32);hd::FogGrid165 g;g.width=4;g.height=4;g.levels=levels.data();g.dark=a.dark.data();need(detailPlane.fog_grid165(g),"fog grid rejected");return;}
  for(int y=0;y<h;++y)for(int x=0;x<w;++x){unsigned level=(x/5+y/3)%32;gpu::scene().fog(x,y,level);auto&v=indexed[y*pitch+x];v=a.dark[level*256+v];}
  gpu::scene().end_fog(a.dark.data());
 }
 Bytes output(){gpu::scene().flush();glFinish();need(glGetError()==GL_NO_ERROR,"GL frame error");need(reads-before==(accelerated?0:shadows*2),"unexpected shadow readback count");return gpu132_read_texture(gpu::world_texture(),gpu::world_width(),gpu::world_height());}
 Bytes synced(){need(detailPlane.sync_indexed(0,0,w,h,a.palette),"final sync failed");Bytes out;for(int y=0;y<h;++y)out.insert(out.end(),indexed.begin()+y*pitch,indexed.begin()+y*pitch+w);return out;}
};
using Action=std::function<void(Frame&)>;
static void compare(Assets&a,const char*name,int density,const Action& action,bool indices=false){
 Frame baseline(a,false,density);action(baseline);auto expected=baseline.output();Bytes expectedIndex;if(indices)expectedIndex=baseline.synced();
#ifdef PUBLISHED_BASELINE184
 const auto& actual=expected;
#else
 Frame candidate(a,true,density);action(candidate);auto actual=candidate.output();Bytes actualIndex;if(indices)actualIndex=candidate.synced();
 if(actual!=expected){for(size_t i=0,n=0;i<actual.size()&&n<8;++i)if(actual[i]!=expected[i]){std::cerr<<name<<" diff "<<i<<" expected="<<int(expected[i])<<" got="<<int(actual[i])<<'\n';++n;}}
 need(actual==expected,"shadow output differed from retained exact fallback");if(indices)need(actualIndex==expectedIndex,"exact palette indices differed");
#endif
 if(!outputDirectory.empty()){std::ofstream file(outputDirectory+"/case-"+std::to_string(cases)+".rgba",std::ios::binary);file.write(reinterpret_cast<const char*>(actual.data()),actual.size());need(bool(file),"capture write failed");}
 ++cases;
 std::cout<<"CASE {\"name\":\""<<name<<"\",\"density\":"<<density<<",\"shadows\":"<<baseline.shadows<<",\"baselineReadbacks\":"<<baseline.shadows*2<<",\"candidateReadbacks\":0,\"changedChannels\":0,\"exactIndices\":"<<(indices?"true":"false")<<"}\n";
}

static void lifecycle(Assets&a){
 gpu::trim_hd_resources();need(gpu::statistics().hd_resource_bytes==0,"trim retained HD resources");
 Frame f(a,true,2);f.ground();rejectCompile=true;need(!gpu::scene().classic_shadow_ready184(185),"compile refusal ignored");
 auto before=f.output();need(!gpu::scene().classic_shadow_ready184(185),"refused shader retried");need(before==gpu132_read_texture(gpu::world_texture(),gpu::world_width(),gpu::world_height()),"refusal consumed pixels");
 gpu::trim_hd_resources();Frame fresh(a,true,2);fresh.shadow();need(gpu::scene().classic_shadow_has184(a.bitmap.identity,19,13),"cache missing");
 need(gpu::scene().classic_shadow_ready184(186),"new epoch failed");need(!gpu::scene().classic_shadow_has184(a.bitmap.identity,19,13),"epoch retained old mask");
 hd::ClassicDraw169 o;o.effect=1;o.table=a.table.data();o.table_size=256;o.right=19;o.bottom=13;auto missing=a.bitmap;missing.pixels=nullptr;
 need(!gpu::scene().classic_shadow_draw184(missing,o),"missing mask consumed draw");
 need(gpu::scene().classic_shadow_draw184(a.bitmap,o),"reload failed");
 auto invalid=a.bitmap;invalid.width=1<<30;need(!gpu::scene().classic_shadow_draw184(invalid,o),"oversized mask accepted");
 gpu::scene().begin_fog();need(!gpu::scene().classic_shadow_ready184(186),"shadow accepted inside fog");gpu::scene().end_fog(a.dark.data());
 // Entry cap and byte cap are both enforced, including cold cache uploads.
 need(gpu::scene().classic_shadow_ready184(187),"cache epoch failed");
 for(unsigned i=0;i<1025;++i){auto item=a.bitmap;item.identity=20000+i;need(gpu::scene().classic_shadow_draw184(item,o),"entry-cap draw failed");}
 need(!gpu::scene().classic_shadow_has184(20000,19,13),"entry cap did not evict oldest mask");
 need(gpu::scene().classic_shadow_has184(21024,19,13),"newest mask evicted");
 Bytes big(1024*1024*2,255);auto large=a.bitmap;large.width=large.height=1024;large.pixels=big.data();
 for(int i=0;i<3;++i){large.identity=30000+i;need(gpu::scene().classic_shadow_draw184(large,o),"byte-cap draw failed");}
 need(!gpu::scene().classic_shadow_has184(30000,1024,1024),"byte cap did not evict oldest mask");
 need(gpu::scene().classic_shadow_has184(30002,1024,1024),"newest large mask evicted");
 need(gpu::statistics().hd_resource_bytes<(6u<<20),"shadow cache escaped its resource budget");
 gpu::release();need(!gpu::valid(),"release retained renderer");
}
int main(int argc,char**argv){try{
 if(argc>1)outputDirectory=argv[1];
 Gpu132Egl context;Assets a;std::cout<<"DRIVER "<<context.renderer()<<'\n'<<"GL_VERSION "<<context.version()<<'\n';
 for(int density:{1,2}){
  compare(a,"classic-alias-overlap",density,[](Frame&f){f.shadow();f.shadow(10,8);f.shadow(8,7,true);},true);
  compare(a,"HD-overlap",density,[](Frame&f){f.ground();f.shadow();f.shadow(10,8);f.shadow(8,7,true);},true);
  compare(a,"clipped-flipped-holes",density,[](Frame&f){f.ground();f.shadow(-6,-3,true);f.shadow(56,42);f.shadow(8,7,true,3);});
  compare(a,"shadow-partial-HD-shadow",density,[](Frame&f){f.ground();f.shadow();f.partial();f.shadow();},true);
  compare(a,"shadow-CPU-span-shadow",density,[](Frame&f){f.ground();f.shadow();f.write(false);f.shadow();},true);
  compare(a,"shadow-underlay-shadow",density,[](Frame&f){f.ground();f.shadow();f.write(true);f.shadow();},true);
  compare(a,"shadow-fog",density,[](Frame&f){f.ground();f.shadow();f.fog();},true);
  compare(a,"shadow-grid-fog",density,[](Frame&f){f.ground();f.shadow();f.fog(true);});
  compare(a,"shadow-fog-shadow",density,[](Frame&f){f.ground();f.shadow();f.fog();f.shadow();},true);
  compare(a,"grid-fog-shadow",density,[](Frame&f){f.fog(true);f.shadow();});
  compare(a,"shadow-grid-fog-shadow",density,[](Frame&f){f.ground();f.shadow();f.fog(true);f.shadow();});
  compare(a,"deferred-terrain-shadow",density,[](Frame&f){f.ground();f.detailPlane.defer_underlay165(201,0,0);f.shadow();f.shadow();});
  compare(a,"shadow-grid-zero-fog-shadow",density,[](Frame&f){f.ground();f.shadow();f.detailPlane.begin_fog();std::array<uint8_t,16> lv{};hd::FogGrid165 g;g.width=g.height=4;g.levels=lv.data();g.dark=f.a.dark.data();need(f.detailPlane.fog_grid165(g),"zero fog rejected");f.shadow(9,8,true);});
  compare(a,"CPU-fog-shadow",density,[](Frame&f){f.fog();f.shadow();});
  for(int frame=0;frame<5;++frame)compare(a,"seventeen-shadows-warm",density,[](Frame&f){f.ground();for(int i=0;i<17;++i)f.shadow((i%4)*13,(i/4)*8,i%2);});
 }
 if(argc>2)for(const char* tileset:{"badlands","platform","install","ashworld","jungle","desert","ice","twilight"}){
  Assets retail;
  auto read=[&](const char* suffix,auto& bytes){std::ifstream file(std::string(argv[2])+"/"+tileset+suffix,std::ios::binary);file.read(reinterpret_cast<char*>(bytes.data()),bytes.size());need(bool(file)&&file.peek()==EOF,"retail fixture read failed");};
  read(".dark.bin",retail.dark);read(".wpe",retail.wpe);retail.palette.prepare(retail.wpe.data());std::copy_n(retail.dark.data()+18*256,256,retail.table.data());
  need(std::all_of(retail.dark.begin(),retail.dark.begin()+256,[](uint8_t v){return v==0;}),"retail dark row zero not uniform");
  compare(retail,(std::string("retail-")+tileset+"-shadow-fog-overlap").c_str(),2,[](Frame&f){f.ground();f.shadow();f.shadow(11,8,true);f.fog(true);f.shadow(9,8,true);});
  compare(retail,(std::string("retail-")+tileset+"-zero-fog-holes").c_str(),2,[](Frame&f){f.ground();f.shadow();f.detailPlane.begin_fog();std::array<uint8_t,16>lv{};hd::FogGrid165 g;g.width=g.height=4;g.levels=lv.data();g.dark=f.a.dark.data();need(f.detailPlane.fog_grid165(g),"retail zero fog rejected");f.shadow(9,8,true);},true);
 }
#ifndef PUBLISHED_BASELINE184
 lifecycle(a);{Frame next(a,true,2);next.shadow();next.output();gpu::abandon();}
#else
 gpu::release();
#endif
 std::cout<<"RESULT {\"passed\":true,\"cases\":"<<cases<<",\"checks\":"<<checks<<",\"realGLES\":true,\"physicalAndroidTested\":false,\"hardwarePerformanceEvidence\":false}\n";return 0;
 }catch(const std::exception&e){std::cerr<<"FAIL "<<e.what()<<'\n';gpu::release();return 1;}}
