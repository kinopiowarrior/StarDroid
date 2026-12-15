// Deterministic raster and allocation-failure ownership tests; no game assets.
#include <cstdlib>
#include <new>
static bool fail_allocations=false,record_allocations=false;
static size_t allocations=0,largest_allocation=0;
void* operator new(std::size_t n) {
    if(record_allocations){++allocations;if(n>largest_allocation)largest_allocation=n;}
    if(fail_allocations)throw std::bad_alloc();
    if(void* p=std::malloc(n?n:1))return p;
    throw std::bad_alloc();
}
void operator delete(void* p) noexcept {std::free(p);}
void operator delete(void* p,std::size_t) noexcept {std::free(p);}
#include "../native/remastered/terrain.h"
#include <iostream>
#include <stdexcept>
using namespace stardroid::remastered::live;
static unsigned checks=0;
static void need(bool ok,const char* why){++checks;if(!ok)throw std::runtime_error(why);}
static std::array<uint8_t,1024> colors(){std::array<uint8_t,1024> c{};for(unsigned i=0;i<256;++i){c[i*4]=(i>>5)*255/7;c[i*4+1]=((i>>2)&7)*255/7;c[i*4+2]=(i&3)*255/3;c[i*4+3]=255;}return c;}
static const auto wpe=colors();static Palette palette;static const uint8_t white[3]={255,255,255};
static std::vector<Texel> pattern(bool translucent=false){std::vector<Texel> t(64*64);for(unsigned y=0;y<64;++y)for(unsigned x=0;x<64;++x)t[y*64+x]={uint8_t(x*29+y*17),uint8_t(x*7+y*31),uint8_t(x*19+y*3),uint8_t(translucent?((x+y)%5?127:0):255),0};return t;}
struct Canvas {
    int width,height,pitch;std::vector<uint8_t> indexed;DetailPlane detail;
    Canvas(int w,int h,int padding=0):width(w),height(h),pitch(w+padding),indexed(size_t(pitch)*h,17){need(detail.begin(true,indexed.data(),pitch,w,h),"Detail begin failed");}
    bool draw(const Pose& p,int x,int y,DrawOptions o={},bool flip=false){return detail.draw(p,x,y,flip,white,palette,wpe.data(),indexed.data(),false,o);}
    std::vector<uint8_t> pixels(){std::vector<uint8_t> classic(size_t(width)*height*4),out(size_t(width)*height*16);for(int y=0;y<height;++y)for(int x=0;x<width;++x)std::memcpy(classic.data()+(size_t(y)*width+x)*4,wpe.data()+indexed[size_t(y)*pitch+x]*4,4);detail.present(out.data(),width*8,classic.data(),width*4,width,height);return out;}
    void fallback(const Pose& p,int x,int y,bool retire){if(retire)for_each_texel(p,x,y,false,white,width*2,height*2,[&](int dx,int dy,uint8_t,uint8_t,uint8_t,uint8_t){detail.retire_xy(dx/2,dy/2);});blit_reduced(p,x,y,false,white,palette,wpe.data(),indexed.data(),pitch,width,height);}
};
static DrawOptions terrain(bool fast){DrawOptions o;o.flat_terrain_lighting=true;o.opaque_terrain=fast;return o;}
static void raster_equivalence(){auto texels=pattern();Pose p{0,0,64,64,64,texels.data()};
    for(int mode=0;mode<4;++mode)for(int test=0;test<10;++test){Canvas a(103,81,7),b(103,81,7);LightingFrame light;light.reset(206,162);if(mode>=2)light.add({float(mode==2?70:900),70,100,1,.3f,.1f,.9f});LightingScope scope(mode?&light:nullptr);Pose pose=p;int x=33,y=17;auto slow=terrain(false),fast=terrain(true);bool flip=false;
        if(test==1)x=-5;if(test==2)y=60;if(test==3)pose.width=48;if(test==4)pose.height=31;if(test==5)pose.left=-3;if(test==6)flip=true;if(test==7)slow.opacity=fast.opacity=127;if(test==8)slow.opacity=fast.opacity=0;if(test==9){slow.effect=fast.effect=SpriteEffect::Blue;}
        need(a.draw(p,0,0,terrain(false))&&b.draw(p,0,0,terrain(true)),"Opaque underlay draw failed");need(a.draw(pose,x,y,slow,flip)&&b.draw(pose,x,y,fast,flip),"Equivalence draw failed");
        for(int yy=0;yy<a.height;yy+=7)for(int xx=0;xx<a.width;++xx){a.detail.fog(xx,yy,xx%32);b.detail.fog(xx,yy,xx%32);}
        for(int yy=3;yy<a.height;yy+=11){a.detail.retire(a.indexed.data()+size_t(yy)*a.pitch+8,23);b.detail.retire(b.indexed.data()+size_t(yy)*b.pitch+8,23);}
        need(a.indexed==b.indexed,"Fast path changed indexed fallback");need(a.pixels()==b.pixels(),"Fast path changed visible RGBA/fog/foreground ownership");
    }
    auto alpha=pattern(true);Pose mask{0,0,64,64,64,alpha.data()};Canvas a(96,64),b(96,64);need(a.draw(p,0,0,terrain(false))&&b.draw(p,0,0,terrain(true)),"Underlay failed");need(a.draw(mask,16,0)&&b.draw(mask,16,0),"Transparent draw failed");need(a.pixels()==b.pixels(),"Transparent overlay changed");
}
static void failed_pose(bool opaque){auto solid=pattern(),alpha=pattern(true);Pose background{0,0,64,64,64,solid.data()},pose{0,0,64,64,64,opaque?solid.data():alpha.data()};Canvas expected(256,64),actual(256,64);need(expected.draw(background,0,0,terrain(true))&&actual.draw(background,0,0,terrain(true)),"Failure underlay failed");auto before=actual.pixels();expected.fallback(pose,16,0,true);
    allocations=0;record_allocations=true;fail_allocations=true;bool drawn=actual.draw(pose,16,0,terrain(opaque));fail_allocations=false;record_allocations=false;
    need(!drawn&&allocations==1,"Injected growth failure was not reached exactly once");need(actual.detail.active(),"Failed pose disabled the complete HD frame");actual.fallback(pose,16,0,false);auto after=actual.pixels();need(after==expected.pixels(),"Partial failed pose did not match ordered fallback reference");
    for(int y=0;y<64;++y)for(int x=0;x<32;++x)for(int c=0;c<4;++c)need(after[(size_t(y)*512+x)*4+c]==before[(size_t(y)*512+x)*4+c],"Failure changed HD pixels outside pose");
    // A fully transparent cloak must not allocate its refraction snapshot or
    // retire a background, even while the allocator rejects every allocation.
    DrawOptions invisible;invisible.effect=SpriteEffect::Cloak;invisible.opacity=0;allocations=0;record_allocations=true;fail_allocations=true;drawn=actual.draw(pose,64,0,invisible);fail_allocations=false;record_allocations=false;need(drawn&&allocations==0&&actual.pixels()==after,"Invisible pose changed coverage under pressure");
}
static void bounded_retry(){auto t=pattern();Pose p{0,0,64,64,64,t.data()};Canvas c(256,64);need(c.draw(p,0,0,terrain(true)),"Retry underlay failed");allocations=0;record_allocations=true;fail_allocations=true;unsigned fallbacks=0;for(int i=0;i<200;++i)fallbacks+=!c.draw(p,64,0,terrain(true));bool reused=c.draw(p,0,0,terrain(true));fail_allocations=false;record_allocations=false;need(fallbacks==200&&allocations==1&&reused,"Repeated failure attempted growth or disabled reused blocks");
    need(c.detail.begin(true,c.indexed.data(),c.pitch,c.width,c.height),"Retry next frame failed");need(c.draw(p,0,0,terrain(true)),"Reused next-frame block failed");allocations=0;record_allocations=true;fail_allocations=true;bool drawn=c.draw(p,64,0,terrain(true));fail_allocations=false;record_allocations=false;need(!drawn&&allocations==1,"Frame begin did not reset failed-growth latch");
    need(c.detail.begin(true,c.indexed.data(),c.pitch,c.width,c.height),"Recovery begin failed");for(int x=0;x<256;x+=32)need(c.draw(p,x,0,terrain(true)),"Recovery permanently retained fallback");
    Pose empty=p;empty.width=0;need(c.draw(empty,0,0,terrain(true)),"Empty pose rejected");
}
static size_t viewport_lifecycle(){auto t=pattern();Pose p{0,0,64,64,64,t.data()};const int pitch=3207,height=960;std::vector<uint8_t> index(size_t(pitch)*height,0);DetailPlane d;
    auto render=[&](int width,int h){need(d.begin(true,index.data(),pitch,width,h),"Viewport begin failed");for(int y=0;y<h;y+=32)for(int x=0;x<width;x+=32)need(d.draw(p,x,y,false,white,palette,wpe.data(),index.data(),false,terrain(true)),"Viewport tile fell back");};
    allocations=largest_allocation=0;record_allocations=true;render(3200,960);record_allocations=false;const size_t largest=largest_allocation;need(largest<=((size_t(pitch)*height+31)/32)*544,"Block capacity exceeded padded viewport bound");
    allocations=0;record_allocations=true;render(640,480);render(3200,960);record_allocations=false;need(allocations==0,"Wide-small-wide unnecessarily reallocated resident blocks");
    need(!d.begin(false,index.data(),pitch,3200,960),"Disabled detail plane stayed active");render(640,480);need(d.active(),"Re-enabled detail plane did not recover");return largest;
}
int main(){try{palette.prepare(wpe.data());raster_equivalence();failed_pose(false);failed_pose(true);bounded_retry();auto maximum=viewport_lifecycle();std::cout<<"RESULT {\"passed\":true,\"checks\":"<<checks<<",\"rasterCases\":41,\"failedPoseCases\":2,\"allocationAttemptsFor200Failures\":1,\"largestBlockAllocation\":"<<maximum<<",\"largestLogicalWidth\":3200,\"largestLogicalHeight\":960,\"paddedStride\":3207}\n";}catch(const std::exception&e){fail_allocations=record_allocations=false;std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
