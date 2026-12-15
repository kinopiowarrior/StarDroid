// Compare decoded output against the previous decoder without copying game data.
#ifndef HD2_RUNTIME_HEADER
#define HD2_RUNTIME_HEADER "../native/remastered/runtime.h"
#endif
#include HD2_RUNTIME_HEADER
#include <chrono>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iostream>
#include <new>

namespace allocation_probe {
struct alignas(std::max_align_t) Header {size_t size;bool tracked;};
static bool enabled=false;
static size_t live=0,peak=0,calls=0,fail_size=0,failures=0,fail_after=0;
}
void* operator new(size_t size) {
 using namespace allocation_probe;
 if(fail_after && --fail_after==0){++failures;throw std::bad_alloc();}
 if(fail_size && size==fail_size){fail_size=0;++failures;throw std::bad_alloc();}
 auto* h=static_cast<Header*>(std::malloc(sizeof(Header)+(size?size:1)));
 if(!h)throw std::bad_alloc();h->size=size;h->tracked=enabled;
 if(enabled){live+=size;peak=std::max(peak,live);++calls;}
 return h+1;
}
void operator delete(void* ptr) noexcept {
 if(!ptr)return;auto* h=static_cast<allocation_probe::Header*>(ptr)-1;
 if(h->tracked)allocation_probe::live-=h->size;std::free(h);
}
void* operator new[](size_t size){return ::operator new(size);}
void operator delete[](void* ptr) noexcept{::operator delete(ptr);}
void operator delete(void* ptr,size_t) noexcept{::operator delete(ptr);}
void operator delete[](void* ptr,size_t) noexcept{::operator delete(ptr);}

namespace hd=stardroid::remastered::live;
namespace asset=stardroid::remastered;
static size_t checks=0;
static void check(bool ok,const char* why){++checks;if(!ok)throw std::runtime_error(why);}
struct Hash {
 uint64_t value=1469598103934665603ull;
 void add(const void* p,size_t n){auto* s=static_cast<const uint8_t*>(p);while(n--){value^=*s++;value*=1099511628211ull;}}
 template<class T>void scalar(T n){add(&n,sizeof(n));}
};
static uint64_t sprite_hash(const hd::Sprite& art,bool material) {
 Hash h;h.scalar(art.atlas.size());h.add(art.atlas.data(),art.atlas.size()*sizeof(hd::Texel));
 for(const auto& p:art.poses){h.scalar(p.left);h.scalar(p.top);h.scalar(p.width);h.scalar(p.height);h.scalar(p.stride);}
 if(material){h.scalar(art.material.size());h.add(art.material.data(),art.material.size()*sizeof(hd::MaterialTexel));}
 return h.value;
}
#ifndef HD2_BASELINE
static std::vector<uint8_t> synthetic_anim(unsigned w,unsigned h) {
 // Authored two-layer, single-pose BC1 asset. No retail pixels are embedded.
 const size_t frame=0x170,first=frame+16,dds=128+size_t((w+3)/4)*((h+3)/4)*8;
 std::vector<uint8_t> v(first+dds*2);
 auto u16=[&](size_t p,unsigned n){v[p]=uint8_t(n);v[p+1]=uint8_t(n>>8);};
 auto u32=[&](size_t p,uint32_t n){for(unsigned c=0;c<4;++c)v[p+c]=uint8_t(n>>(c*8));};
 u32(0,0x4d494e41);v[4]=2;v[5]=2;u16(8,2);u16(10,1);
 std::memcpy(v.data()+12,"diffuse",7);std::memcpy(v.data()+44,"bright",6);
 u16(0x14c,1);u16(0x14e,0xffff);u16(0x150,w*2);u16(0x152,h*2);u32(0x154,frame);
 u16(frame+8,w*2);u16(frame+10,h*2);
 for(unsigned l=0;l<2;++l){size_t d=0x158+l*12,b=first+l*dds;
  u32(d,b);u32(d+4,dds);u16(d+8,w);u16(d+10,h);
  u32(b,0x20534444);u32(b+4,124);u32(b+12,h);u32(b+16,w);u32(b+76,32);u32(b+80,4);u32(b+84,0x31545844);
  for(size_t p=b+128;p<b+dds;p+=8){u16(p,0xffff);u16(p+2,0);u32(p+4,0x1b1b1b1b);}
 }
 return v;
}
static void failure_checks(const std::shared_ptr<hd::Pack>& all) {
 const unsigned id=0;const auto anim=all->animations[id];
 check(anim&&anim->has_layer("bright"),"Test image lacks material");
 auto fresh=[&](){auto p=std::make_shared<hd::Pack>("");p->animations[id]=anim;p->source[id]=id;return p;};
 auto expected=hd::decode_body(*anim,hd::bodies[id],0,false);
 const size_t pixels=expected->atlas.size();check(pixels>0,"Missing test pixels");
 auto p=fresh();allocation_probe::fail_size=pixels*sizeof(hd::MaterialTexel);
 auto baked=p->get(id);check(allocation_probe::fail_size==0,"Material failure was not injected");
 check(baked&&baked->material.empty()&&baked->material_error==hd::Sprite::MaterialError::Memory,"Optional allocation lost HD art");
 check(sprite_hash(*baked,false)==sprite_hash(*expected,false),"Failure changed diffuse output");
 check(p->bytes==baked->bytes&&p->bytes==pixels*sizeof(hd::Texel)+sizeof(hd::Pose),"Fallback accounting uses full material size");
 const size_t loads=p->loads,fallbacks=p->material_fallbacks;
 for(int i=0;i<20;++i)check(p->get(id)==baked,"Failed optional material did not reuse baked cache");
 check(p->loads==loads&&p->material_fallbacks==fallbacks&&p->decode_failures==0,"Optional allocation retried per frame");
 p=fresh();auto base=p->get(id,0,false);check(base&&base->material.empty(),"Effects-off decoded optional material");
 check(p->get(id,0,true)==base,"Pinned baked frame was mutated");base.reset();
 auto lit=p->get(id,0,true);check(lit&&!lit->material.empty()&&p->material_upgrades==1,"Unpinned baked frame did not upgrade");
 check(p->get(id,0,false)==lit&&p->loads==2,"Effects-off downgraded complete cached frame");
 allocation_probe::fail_size=pixels*sizeof(hd::MaterialTexel);
 check(p->get(id)==lit&&allocation_probe::fail_size!=0,"Complete cached frame decoded again");allocation_probe::fail_size=0;
 p=fresh();base=p->get(id,0,false);base.reset();
 allocation_probe::fail_size=pixels*sizeof(hd::Texel);auto retained=p->get(id,0,true);
 check(allocation_probe::fail_size==0&&retained&&retained->material.empty(),"Upgrade allocation failure lost baked HD art");
 const auto upgrade_failures=p->allocation_failures;retained.reset();
 for(int i=0;i<20;++i)check(bool(p->get(id)),"Failed upgrade cache disappeared");
 check(p->loads==1&&p->allocation_failures==upgrade_failures,"Upgrade allocation retried per frame");
 // Fail each cache metadata allocation after the complete frame is decoded.
 p=fresh();allocation_probe::calls=0;allocation_probe::enabled=true;
 auto counted=p->get(id);allocation_probe::enabled=false;const size_t full_calls=allocation_probe::calls;
 check(counted&&!counted->material.empty(),"Reference cache admission failed");counted.reset();p.reset();
 size_t uncached=0;
 for(size_t nth=1;nth<=full_calls;++nth) {
  p=fresh();allocation_probe::fail_after=nth;auto result=p->get(id);allocation_probe::fail_after=0;
  if(result&&p->cache.empty()) {
   ++uncached;check(!result->material.empty()&&p->bytes==0&&p->recent.empty(),"Uncached HD frame damaged accounting");
   check(sprite_hash(*result,false)==sprite_hash(*expected,false),"Uncached HD frame changed pixels");
  }
 }
 check(uncached==3,"List, cache-node and bucket allocation failures did not retain HD");
 for(bool bad_diffuse:{false,true}) {
  auto bytes=synthetic_anim(64,64);const size_t layer=bad_diffuse?0:1;
  const size_t off=0x180+layer*(128+64*64/2);bytes[off+84]='?';
  auto bad=std::make_shared<asset::Anim>(asset::Anim::parse(std::move(bytes),hd::sprite_limits()));
  auto q=std::make_shared<hd::Pack>("");q->source[id]=id;q->animations[id]=bad;
  auto art=q->get(id);
  if(bad_diffuse)check(!art&&q->decode_failures==1,"Invalid diffuse was accepted");
  else {check(art&&art->material.empty()&&art->material_error==hd::Sprite::MaterialError::Format,"Invalid optional material lost HD art");
   check(q->get(id)==art&&q->loads==1&&q->material_errors==1,"Invalid optional material retried");}
 }
 // Diffuse fits the accepted base working limit; optional lighting exceeds it.
 auto large=std::make_shared<asset::Anim>(asset::Anim::parse(synthetic_anim(1200,1200),hd::sprite_limits()));
 auto q=std::make_shared<hd::Pack>("");q->source[id]=id;q->animations[id]=large;
 auto art=q->get(id);check(art&&art->material.empty()&&art->atlas.size()==1440000,"Optional estimate rejected valid diffuse");
 check(q->get(id)==art&&q->loads==1&&q->material_errors==1,"Over-budget material retried");
 // A pinned cache leaves enough room for diffuse, but not optional lighting.
 // Model exact accounting with one pinned reservation; no huge heap is needed.
 q=fresh();auto reservation=std::make_shared<hd::Sprite>();reservation->bytes=hd::max_pack_bytes-expected->bytes-100;
 q->recent.push_front(999999);q->cache.emplace(999999,hd::Pack::Cached{reservation,q->recent.begin()});q->bytes=reservation->bytes;
 auto pressure=q->get(id);check(pressure&&pressure->material.empty(),"Pinned cache did not preserve diffuse");
 const auto after=q->material_fallbacks;
 for(int i=0;i<20;++i)check(q->get(id)==pressure,"Pinned admission retried decode");
 check(q->loads==1&&q->material_fallbacks==after&&q->bytes<=hd::max_pack_bytes,"Pinned pressure accounting/retry failed");
 pressure.reset();reservation.reset();
 // Existing baked frames also stop futile material admission attempts.
 q=fresh();base=q->get(id,0,false);base.reset();
 reservation=std::make_shared<hd::Sprite>();reservation->bytes=hd::max_pack_bytes-q->bytes-100;
 q->recent.push_front(999999);q->cache.emplace(999999,hd::Pack::Cached{reservation,q->recent.begin()});q->bytes+=reservation->bytes;
 pressure=q->get(id);check(pressure&&pressure->material.empty(),"Failed upgrade lost existing baked frame");
 const auto failed_upgrade=q->material_fallbacks;pressure.reset();
 for(int i=0;i<20;++i){auto retained=q->get(id);check(retained&&!retained->material.size(),"Failed upgrade changed output");}
 check(q->loads==1&&q->material_fallbacks==failed_upgrade,"Failed pinned upgrade retried");
}
#endif
int main(int argc,char**argv){try{
 check(argc>=2,"Usage: cache130 IMPORT_GENERATION [--off|--quick]");
 const bool off=argc>2&&std::string(argv[2])=="--off";
 const bool quick=argc>2&&std::string(argv[2])=="--quick";
 auto pack=hd::read_pack(argv[1]);check(pack->count==999&&pack->direct_count==868,"Unexpected coverage");
 size_t frames=0,pixels=0,material_frames=0,peak=0,calls=0,accepted_cap_failures=0;
 double elapsed_ns=0;Hash output,base_output;
 for(unsigned id=0;id<hd::body_count;++id){
  if(pack->source[id]!=int(id))continue;const auto& anim=*pack->animations[id];
  for(size_t f=0;f<anim.frames().size();++f){
   if(quick&&f>0)continue;
   try{hd::frame_bytes(anim,f);}catch(const asset::FormatError&){++accepted_cap_failures;}
   allocation_probe::live=allocation_probe::peak=allocation_probe::calls=0;allocation_probe::enabled=true;
   const auto start=std::chrono::steady_clock::now();
#ifdef HD2_BASELINE
   auto sprite=hd::decode_body(anim,hd::bodies[id],f);
#else
   auto sprite=hd::decode_body(anim,hd::bodies[id],f,!off);
#endif
   const auto end=std::chrono::steady_clock::now();allocation_probe::enabled=false;
   elapsed_ns+=std::chrono::duration<double,std::nano>(end-start).count();
   peak=std::max(peak,allocation_probe::peak);calls+=allocation_probe::calls;
   check(bool(sprite),"Decode failed");
   output.scalar(sprite_hash(*sprite,!off));base_output.scalar(sprite_hash(*sprite,false));
   pixels+=sprite->atlas.size();material_frames+=!sprite->material.empty();++frames;
   sprite.reset();check(allocation_probe::live==0,"Decoder temporary allocation leaked");
  }
 }
#ifndef HD2_BASELINE
 if(!off)failure_checks(pack);
#endif
 std::cout<<"RESULT {\"passed\":true,\"checks\":"<<checks<<",\"images\":"<<pack->count<<",\"directImages\":"<<pack->direct_count<<",\"frames\":"<<frames<<",\"pixels\":"<<pixels<<",\"materialFrames\":"<<material_frames<<",\"acceptedCapFailures\":"<<accepted_cap_failures<<",\"decodeMilliseconds\":"<<elapsed_ns/1e6<<",\"maximumDecodeAllocationBytes\":"<<peak<<",\"decoderAllocations\":"<<calls<<",\"outputHash\":\""<<std::hex<<output.value<<"\",\"baseOutputHash\":\""<<base_output.value<<"\"}\n";
 }catch(const std::exception&e){allocation_probe::enabled=false;allocation_probe::fail_size=allocation_probe::fail_after=0;std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
