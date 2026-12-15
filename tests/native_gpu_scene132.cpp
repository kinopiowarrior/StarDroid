// Render-thread contract tests without GL or proprietary game files.
#include "../native/remastered/compositor.h"
#include <iostream>
#include <stdexcept>
using namespace stardroid::remastered::live;
static unsigned checks=0;
static void need(bool ok,const char* text) {++checks;if(!ok)throw std::runtime_error(text);}
struct Probe final:SceneSink {
    bool accept=true,hd=false;
    uint8_t* indexed=nullptr;
    size_t pitch=0;
    int width=0,height=0,visible=0;
    unsigned draws=0,retired=0,underlays=0,fogged=0,flushes=0,syncs=0,rectangles=0;
    unsigned sample_at_retire=0,sample_at_draw=0;
    const Pose* submitted=nullptr;
    const LightingFrame* lighting=nullptr;
    DrawOptions options;
    std::array<int,4> sync_bounds{};
    bool begin(uint8_t* p,size_t stride,int w,int h,int v,const uint8_t*,bool enabled)override {
        indexed=p;pitch=stride;width=w;height=h;visible=v;hd=enabled;return accept;
    }
    void retire(size_t offset,size_t count)override {retired+=unsigned(count);sample_at_retire=indexed[offset];}
    void underlay(size_t,size_t count)override {underlays+=unsigned(count);}
    bool draw(const Pose& pose,int,int,bool,const uint8_t*,bool,const DrawOptions& o,const LightingFrame* l)override {
        ++draws;sample_at_draw=indexed[0];submitted=&pose;options=o;lighting=l;return true;
    }
    void begin_fog()override {++flushes;}
    void fog(int,int,unsigned light)override {need(light<=31,"Unbounded fog level");++fogged;}
    void end_fog(const uint8_t*)override {++flushes;}
    void flush()override {++flushes;}
    bool sync_indexed(int l,int t,int r,int b,const Palette&)override {sync_bounds={l,t,r,b};++syncs;return true;}
    void rgba_rect(int,int,int,int,uint32_t)override {++rectangles;}
};
int main() {try {
    constexpr int w=12,h=8,pitch=16;
    std::array<uint8_t,pitch*h> indexed{};indexed.fill(7);
    std::array<uint8_t,1024> wpe{};
    for(unsigned i=0;i<256;++i){wpe[4*i]=wpe[4*i+1]=wpe[4*i+2]=uint8_t(i);wpe[4*i+3]=255;}
    Palette palette;palette.prepare(wpe.data());
    std::array<Texel,4> samples{{{255,0,0,255,0},{0,255,0,255,0},{0,0,255,255,0},{255,255,255,255,0}}};
    Pose pose{0,0,2,2,2,samples.data(),nullptr,next_gpu_identity()};
    const uint8_t white[3]={255,255,255};
    Probe sink;
    DetailPlane detail;
    need(!current_scene,"Initial scene leaked");
    {
        SceneScope scope(&sink);
        need(detail.begin(true,indexed.data(),pitch,w,h,5,wpe.data()),"GPU begin rejected valid frame");
        need(detail.gpu_active()&&sink.hd&&sink.visible==5,"HD mode/clip did not reach sink");
        detail.retire(indexed.data());indexed[0]=21;
        std::array<uint8_t,1> unrelated{{9}};
        detail.retire(unrelated.data());
        detail.underlay(indexed.data()+pitch,4);
        need(sink.retired==1&&sink.underlays==4,"Scratch/underlay ownership confused");
        LightingFrame light;light.reset(w*2,h*2);light.add({3,4,8,1,0,0,1});
        LightingScope lighting(&light);
        DrawOptions own_cloak;own_cloak.opacity=128;
        const auto before=indexed;
        need(detail.draw(pose,0,0,false,white,palette,wpe.data(),indexed.data(),false,own_cloak),"GPU pose fell back");
        need(indexed==before,"GPU draw still rasterized or quantized HD pixels on CPU");
        need(sink.draws==1&&sink.submitted==&pose&&sink.lighting==&light,"Raw pose/material/light data was not forwarded");
        need(sink.sample_at_retire==7&&sink.sample_at_draw==21,"Ordered prewrite/barrier contract changed");
        need(sink.options.opacity==128&&sink.options.effect==SpriteEffect::Normal,"Owned cloak became enemy refraction");
        own_cloak.effect=SpriteEffect::Cloak;
        detail.draw(pose,1,0,false,white,palette,wpe.data(),indexed.data(),false,own_cloak);
        need(sink.options.effect==SpriteEffect::Cloak,"Enemy refraction was flattened");
        detail.begin_fog();detail.fog(0,0,99);detail.fog(-1,0,12);detail.end_fog(wpe.data());
        need(sink.fogged==1,"Fog dispatch lost bounds");
        need(detail.sync_indexed(-3,-4,99,99,palette)&&sink.sync_bounds==std::array<int,4>{0,0,w,h},"Fallback readback bounds escaped frame");
        detail.rgba_rect(0,0,4,1,0xff18fc10);detail.rgba_rect(2,2,2,5,0xff18fc10);detail.finish_gpu();
        need(sink.rectangles==1&&sink.flushes==3,"Final/native UI barriers missing");
        need(detail.hidden_by_hud(5)&&!detail.hidden_by_hud(4),"HUD guard visibility changed");
        need(detail.begin(false,indexed.data(),pitch,w,h,-1,wpe.data())&&detail.gpu_active()&&!sink.hd,"Classic indexed path failed to use GPU sink");
        detail.sync_indexed(0,0,w,h,palette);
        need(sink.syncs==1,"Classic/EUD indexed effects unnecessarily read back GPU data");
        sink.accept=false;
        need(detail.begin(true,indexed.data(),pitch,w,h,-1,wpe.data())&&!detail.gpu_active(),"Unavailable GPU did not fall back to CPU");
        need(detail.draw(pose,0,0,false,white,palette,wpe.data(),indexed.data()),"CPU fallback draw failed");
        need(indexed[0]!=21,"CPU fallback stopped composing");
        need(!detail.begin(false,indexed.data(),pitch,w,h,-1,wpe.data()),"Disabled CPU detail unexpectedly active");
    }
    need(!current_scene,"Scene scope retained renderer across frames");
    need(pose.gpu_identity&&next_gpu_identity()!=pose.gpu_identity,"Asset allocation identities collide");
    std::cout<<"RESULT {\"passed\":true,\"checks\":"<<checks<<"}\n";
}catch(const std::exception& error){std::cerr<<error.what()<<'\n';return 1;}}
