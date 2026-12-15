// Decode a real ANIM container and execute both production compositors. The
// tiny BC1 artwork is generated here; no redistributed game assets are needed.
#define main retained_gpu132_main
#include "native_gpu132.cpp"
#undef main
#include "async_fixture159.h"

static void blank_bright_fixture(const std::filesystem::path& path,bool blank_diffuse=false) {
    std::filesystem::create_directories(path);
    auto data=async_fixture159::animation(hd::bodies[5].frames);
    auto u32=[&](size_t offset){uint32_t n=0;for(unsigned i=0;i<4;++i)n|=uint32_t(data[offset+i])<<(i*8);return n;};
    const size_t frames=u32(0x154);
    // ANIM positions are HD coordinates; scale=2 divides them by two.
    for(unsigned frame=1;frame<hd::bodies[5].frames;frame+=2)data[frames+frame*16]=16;
    const size_t bright=u32(0x158+12),diffuse=u32(0x158);
    // The left 8x8 crop retains its authored material. In the right crop every
    // bright-layer pixel is transparent, while the diffuse crop stays opaque.
    for(unsigned y=0;y<2;++y)for(unsigned x=2;x<4;++x) {
        const size_t block=bright+128+(y*4+x)*8;
        std::fill(data.begin()+block,data.begin()+block+4,0);
        std::fill(data.begin()+block+4,data.begin()+block+8,255);
        if(blank_diffuse) {
            const size_t pixel=diffuse+128+(y*4+x)*8;
            std::fill(data.begin()+pixel,data.begin()+pixel+4,0);
            std::fill(data.begin()+pixel+4,data.begin()+pixel+8,255);
        }
    }
    std::ofstream out(path/hd::bodies[5].filename,std::ios::binary);
    out.write(reinterpret_cast<const char*>(data.data()),data.size());
}

static Bytes render_pose(const hd::Sprite* art,bool accelerated,bool lit) {
    Frame target(accelerated,true);
    hd::LightingFrame lights;lights.reset(192,160);lights.add({50,48,100,.7f,.8f,.4f,1.1f});
    hd::LightingScope scope(lit?&lights:nullptr);
    if(art)target.draw(art->poses[0],24,28);
    return target.output();
}

static void cache_stability(const std::filesystem::path& directory) {
    auto stable=[&](const std::shared_ptr<hd::Pack>& pack,size_t frame,const char* name) {
        auto art=pack->get_for_render159(5,frame,true);
        need(bool(art),std::string(name)+": warm frame missing");
        const auto count=pack->async_stats159().requested;
        const auto upgrades=pack->material_upgrades;
        for(unsigned n=0;n<48;++n) {
            pack->prefetch159(5,frame,true,true);
            need(pack->get_for_render159(5,frame,true)==art,std::string(name)+": replaced warm art");
        }
        need(pack->drain_async159(),std::string(name)+": did not drain");
        need(pack->async_stats159().requested==count&&pack->material_upgrades==upgrades,
             std::string(name)+": repeated material decode for a complete unlit crop");
        need(pack->get(5,frame,true)==art,std::string(name)+": synchronous lookup repeated decode");
    };
    hd::async_render159.store(true);
    auto cold=hd::read_pack(directory.string());
    cold->prefetch159(5,1,true,true);need(cold->drain_async159(),"Cold crop did not settle");
    stable(cold,1,"cold material request");
    cold->release_memory133();
    cold->prefetch159(5,1,true,true);need(cold->drain_async159(),"Trimmed crop did not reload");
    stable(cold,1,"trim/reload");
    auto seeded=hd::read_pack(directory.string());
    auto baked=seeded->get(5,1,false);need(baked&&!baked->poses[0].empty(),"Baked seed missing");
    seeded->prefetch159(5,1,true,true);need(seeded->drain_async159(),"Baked crop upgrade did not settle");
    stable(seeded,1,"baked seed upgrade");
    seeded->prefetch159(5,0,true,true);need(seeded->drain_async159(),"Lit neighbor did not settle");
    auto lit=seeded->get_for_render159(5,0,true);
    need(lit&&!lit->material.empty(),"Unlit crop disabled the neighboring lit crop");
    seeded->prefetch159(5,hd::bodies[5].frames-1,true,true);
    need(seeded->drain_async159(),"Intentional empty crop did not settle");
    auto empty=seeded->get_for_render159(5,hd::bodies[5].frames-1,true);
    need(empty&&empty->poses[0].empty(),"Intentional empty crop did not stay empty");
    need(!seeded->get_for_render159(5,hd::bodies[5].frames,true)&&!seeded->get_for_render159(999,0,true),
         "Invalid image or frame was admitted");
    hd::async_render159.store(false);
}

static unsigned authored_cases=0;
static void authored_frames(const std::filesystem::path& directory,bool baseline,const std::filesystem::path& output) {
    auto pack=hd::read_pack(directory.string());
    std::filesystem::create_directories(output);
    struct Target {unsigned image,frame;};
    const Target targets[]={{17,387},{54,284},{29,292},{13,283},{8,233},{921,420},
                            {122,408},{122,409},{122,410},{122,411},{122,412},{122,413},{122,414}};
    std::vector<Bytes> synchronous;
    auto render=[&](const hd::Sprite* art,bool accelerated,bool lit) {
        Frame target(accelerated,true,256,224,224);
        hd::LightingFrame lights;lights.reset(512,448);lights.add({256,224,220,.7f,.8f,.4f,1.1f});
        hd::LightingScope scope(lit?&lights:nullptr);
        if(art)target.draw(art->poses[0],128,112);
        return target.output();
    };
    for(const auto target:targets) {
        const std::string name=std::to_string(target.image)+"-"+std::to_string(target.frame);
        const auto source=pack->source[target.image];
        need(source>=0,"Authored image is not mapped");
        const auto plain=hd::decode_body(*pack->animations[source],hd::bodies[source],target.frame,false);
        const auto material=hd::decode_body(*pack->animations[source],hd::bodies[source],target.frame,true);
        need(plain&&material&&!plain->poses[0].empty(),name+": authored pose missing");
        for(bool accelerated:{false,true}) {
            const auto background=render(nullptr,accelerated,true);
            const auto expected=render(plain.get(),accelerated,false);
            need(expected!=background,name+": authored diffuse reference invisible");
            for(bool lit:{false,true})for(bool with_material:{false,true}) {
                const auto pixels=render(with_material?material.get():plain.get(),accelerated,lit);
                need(pixels==(baseline&&lit&&with_material?background:expected),
                     name+": authored crop did not match the declared baseline/candidate behavior");
            }
        }
        const auto cpu=render(material.get(),false,true),accelerated=render(material.get(),true,true);
        compare("authored-"+name,cpu,accelerated,0);
        synchronous.push_back(accelerated);
        const std::string capture="authored-"+name+".rgba";
        std::ofstream file(output/capture,std::ios::binary);
        file.write(reinterpret_cast<const char*>(accelerated.data()),accelerated.size());
        need(bool(file),"Could not write authored capture");
        ++authored_cases;
    }
    // The same ANIM files still contain ordinary lit body poses. These must
    // keep their material maps, and their bytes must match the old renderer.
    for(unsigned id:{17u,54u,29u,13u,8u,921u,122u}) {
        auto art=pack->get(id,0,true);
        need(art&&!art->material.empty(),"Authored ordinary body lost lighting "+std::to_string(id));
        const auto cpu=render(art.get(),false,true),accelerated=render(art.get(),true,true);
        compare("authored-lit-neighbor-"+std::to_string(id),cpu,accelerated,3);
        std::ofstream file(output/("retained-lit-"+std::to_string(id)+".rgba"),std::ios::binary);
        file.write(reinterpret_cast<const char*>(accelerated.data()),accelerated.size());
        need(bool(file),"Could not write lit neighbor capture");
    }
    // The trimmed/cold path must converge to the same decoded pose without
    // requesting the absent optional material every visible frame.
    hd::async_render159.store(true);
    pack->release_memory133();
    for(const auto target:targets)pack->prefetch159(target.image,target.frame,true,true);
    need(pack->drain_async159(),"Authored cold poses did not load");
    const auto requests=pack->async_stats159().requested;
    size_t index=0;
    for(const auto target:targets) {
        const auto art=pack->get_for_render159(target.image,target.frame,true);
        need(art&&render(art.get(),true,true)==synchronous[index++],"Authored cold async pixels differ from sync pixels");
    }
    for(unsigned cycle=0;cycle<12;++cycle)for(const auto target:targets) {
        const auto art=pack->get_for_render159(target.image,target.frame,true);
        need(art&&!art->poses[0].empty(),"Authored async pose disappeared");
        pack->prefetch159(target.image,target.frame,true,true);
    }
    need(pack->drain_async159()&&pack->async_stats159().requested==requests,"Authored unlit poses repeatedly decoded materials");
    hd::async_render159.store(false);
}

int main(int argc,char** argv) {try {
    need(argc==3||argc==4,"Usage: normal197-materials WORKDIR baseline|candidate [AUTHORED_HD_PACK]");
    const bool baseline=std::string(argv[2])=="baseline";
    need(baseline||std::string(argv[2])=="candidate","Unknown expected behavior");
    const std::filesystem::path work=argv[1];blank_bright_fixture(work/"synthetic");
    hd::active_memory_profile133.store(hd::BASE133);hd::async_render159.store(false);
    auto pack=hd::read_pack((work/"synthetic").string());
    auto plain=hd::decode_body(*pack->animations[5],hd::bodies[5],1,false);
    auto material=hd::decode_body(*pack->animations[5],hd::bodies[5],1,true);
    auto lit_neighbor=hd::decode_body(*pack->animations[5],hd::bodies[5],0,true);
    need(plain&&!plain->poses[0].empty()&&material&&!material->poses[0].empty(),"Valid diffuse crop missing");
    need(!lit_neighbor->material.empty(),"Fixture lacks material neighbor");
    if(baseline)need(!material->material.empty()&&std::all_of(material->material.begin(),material->material.end(),
        [](const hd::MaterialTexel& p){return p.alpha==0;}),"Fixture bright crop is not transparent");
    palette.prepare(wpe.data());Gpu132Egl context;
    unsigned blank_reproductions=0,visible_outputs=0;
    for(bool accelerated:{false,true}) {
        const auto background=render_pose(nullptr,accelerated,true);
        const auto expected=render_pose(plain.get(),accelerated,false);
        need(expected!=background,"Diffuse reference was invisible");
        for(bool lit:{false,true})for(bool with_material:{false,true}) {
            const auto pixels=render_pose(with_material?material.get():plain.get(),accelerated,lit);
            if(baseline&&lit&&with_material) {
                need(pixels==background,"Published baseline no longer reproduces the blank bright bug");
                ++blank_reproductions;
            } else {
                need(pixels==expected,"Unlit crop changed its diffuse appearance");
                ++visible_outputs;
            }
        }
    }
    for(bool lit:{false,true}) {
        compare(std::string("blank-bright-lighting-")+(lit?"on":"off"),
                render_pose(material.get(),false,lit),render_pose(material.get(),true,lit),0);
        compare(std::string("valid-bright-neighbor-")+(lit?"on":"off"),
                render_pose(lit_neighbor.get(),false,lit),render_pose(lit_neighbor.get(),true,lit),3);
    }
    blank_bright_fixture(work/"transparent",true);
    const auto transparent_pack=hd::read_pack((work/"transparent").string());
    const auto transparent=transparent_pack->get(5,1,true);
    need(transparent&&!transparent->poses[0].empty(),"Transparent authored crop metadata was lost");
    for(bool accelerated:{false,true})for(bool lit:{false,true})
        need(render_pose(transparent.get(),accelerated,lit)==render_pose(nullptr,accelerated,lit),
             "Intentionally transparent crop acquired visible fallback pixels");
    if(!baseline)cache_stability(work/"synthetic");
    if(argc==4)authored_frames(argv[3],baseline,work/"captures");
    gpu::release();
    std::cout<<"RESULT {\"passed\":"<<(failures?"false":"true")<<",\"baseline\":"<<(baseline?"true":"false")
             <<",\"checks\":"<<checks<<",\"cases\":"<<cases<<",\"reproducedBlankCpuGpu\":"<<blank_reproductions
             <<",\"visibleModeCombinations\":"<<visible_outputs<<",\"realGLES\":true,\"syntheticArtwork\":true"
             <<",\"stableMaterialCache\":"<<(baseline?"false":"true")<<",\"authoredPoseCases\":"<<authored_cases<<"}\n";
    return failures?1:0;
} catch(const std::exception& e) {std::cerr<<"FAIL "<<e.what()<<'\n';gpu::release();return 1;}}
