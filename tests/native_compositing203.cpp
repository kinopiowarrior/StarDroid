// Exercise the production CPU and GLES composition paths on imported poses.
#define main retained_gpu132_main
#include "native_gpu132.cpp"
#undef main
#include <set>

int main(int argc, char** argv) try {
    need(argc==2,"expected a directory of imported HD2 animations");
    Gpu132Egl context;
    std::cout<<"RENDERER "<<context.renderer()<<"\n";
    palette.prepare(wpe.data());
    auto pack=hd::read_pack(argv[1]);
    hd::LightingFrame lights;
    lights.reset(320,288);
    lights.add({165,151,98,1.2f,.2f,.4f,hd::authored_light_strength(75)});
    lights.add({131,129,69,.1f,.8f,1.5f,hd::authored_light_strength(55)});
    std::set<int> sources;
    unsigned poses=0,lit=0,baked=0,edge=0,holes=0;
    for (unsigned id=0;id<pack->source.size();++id) {
        const int source=pack->source[id];
        if (source<0 || !sources.insert(source).second) continue;
        const unsigned frames=hd::bodies[source].frames;
        for (unsigned frame:std::set<unsigned>{0,frames/2,frames-1}) {
            auto art=pack->get(id,frame,true);
            if (!art || art->poses[0].empty()) continue;
            const auto& pose=art->poses[0];
            bool contains_edge=false,contains_holes=false;
            for (int y=0;y<pose.height;++y) for (int x=0;x<pose.width;++x) {
                const int index=y*pose.stride+x;
                const unsigned alpha=pose.material ? pose.material[index].alpha : pose.first[index].a;
                contains_edge |= alpha>0 && alpha<255;
                contains_holes |= alpha==0;
            }
            edge+=contains_edge; holes+=contains_holes;
            ++poses;
            if (pose.material) ++lit; else ++baked;
            auto render=[&](bool accelerated) {
                Frame target(accelerated,true,160,144,144);
                hd::LightingScope scope(&lights);
                target.draw(pose,75,72);
                target.draw(pose,86,75,{},true);
                return target.output();
            };
            const auto expected=render(false);
            const auto actual=render(true);
            compare("source-"+std::to_string(source)+"-frame-"+std::to_string(frame),expected,actual,3);
        }
    }
    need(poses && lit && edge && holes,"missing lit poses or transparency coverage");
    gpu::release();
    unsigned maximum=0;
    for (const auto& c:results) maximum=std::max(maximum,c.maxDelta);
    std::cout<<"RESULT {\"passed\":"<<(failures?"false":"true")<<",\"sourceAnimations\":"<<sources.size()
             <<",\"poses\":"<<poses<<",\"materialPoses\":"<<lit<<",\"diffuseOnlyPoses\":"<<baked
             <<",\"posesWithPartialAlpha\":"<<edge<<",\"posesWithTransparentPixels\":"<<holes
             <<",\"maxChannelError\":"<<maximum<<"}\n";
    return failures?1:0;
} catch(const std::exception& e) {
    std::cerr<<"FAIL "<<e.what()<<'\n'; gpu::release(); return 1;
}
