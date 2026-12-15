#define main retained_async_gpu132_main
#include "native_gpu132.cpp"
#undef main
#include "async_fixture159.h"

int main(int argc,char**argv){try{
    need(argc==2,"Usage: async-gpu159 WORKDIR");const std::filesystem::path work=argv[1];
    async_fixture159::generation(work/"one");async_fixture159::generation(work/"two",0xf800);
    hd::active_memory_profile133.store(hd::BASE133);hd::async_render159.store(true);
    auto pack=hd::read_pack((work/"one").string());palette.prepare(wpe.data());
    auto context=std::make_unique<Gpu132Egl>();
    hd::LightingFrame lights;lights.reset(192,160);lights.add({44,38,100,.7f,.8f,.4f,1.1f});
    unsigned exact_cpu=0,exact_gpu=0;
    for(unsigned cycle=0;cycle<24;++cycle){
        if(cycle==8){pack->release_memory133();gpu::trim_hd_resources();}
        if(cycle==12){context.reset();gpu::abandon();context=std::make_unique<Gpu132Egl>();}
        if(cycle==16){pack=hd::read_pack((work/"two").string());gpu::trim_hd_resources();}
        if(cycle==20){hd::active_memory_profile133.store(hd::CLASSIC133);pack->release_memory133();
            need(!pack->get_for_render159(5,0,true),"Classic admitted async sprite");
            Frame classic_cpu(false,false),classic_gpu(true,false);
            compare("async-classic-mode",classic_cpu.output(),classic_gpu.output(),0);
            hd::active_memory_profile133.store(hd::BASE133);}
        const size_t frame=cycle%7;const bool lit=cycle%3!=0;
        pack->prefetch159(5,frame,lit,true);need(pack->drain_async159(),"GPU prefetch failed to settle");
        auto art=pack->get_for_render159(5,frame,lit);need(art&&!art->poses.empty(),"Async GPU art unavailable");
        const auto sync=hd::decode_body(*pack->animations[5],hd::bodies[5],frame,lit||!art->material.empty());
        need(async_fixture159::equal(*art,*sync),"Async/sync layer data differs");
        for(auto effect:{hd::SpriteEffect::Normal,hd::SpriteEffect::Cloak,hd::SpriteEffect::Additive}){
            hd::DrawOptions opt;opt.effect=effect;opt.opacity=cycle%2?128:255;opt.phase=cycle;
            auto render=[&](bool gpu_mode,const hd::Sprite& sprite){
                Frame target(gpu_mode,true);hd::LightingScope scope(lit?&lights:nullptr);
                target.draw(sprite.poses[0],24,28,opt);target.draw(sprite.poses[0],53,36,opt,true);
                return target.output();};
            auto cpu=render(false,*art),cpu_sync=render(false,*sync);
            need(cpu==cpu_sync,"Async load changed CPU output");++exact_cpu;
            auto accelerated=render(true,*art),gpu_sync=render(true,*sync);
            need(accelerated==gpu_sync,"Async load changed GPU output");++exact_gpu;
            compare("async-ready-"+std::to_string(cycle)+"-"+std::to_string(int(effect)),cpu,accelerated,3);
        }
    }
    gpu::release();context.reset();
    std::cout<<"RESULT {\"passed\":"<<(failures?"false":"true")<<",\"checks\":"<<checks<<",\"cases\":"<<cases
       <<",\"asyncSyncCpuExact\":"<<exact_cpu<<",\"asyncSyncGpuExact\":"<<exact_gpu
       <<",\"realContextRecreation\":true,\"phonePerformanceEvidence\":false}\n";
    return failures?1:0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
