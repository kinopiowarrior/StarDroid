// Production GLES resources and issued commands. Driver overrides exercise only
// the optional diagnostic extension's unavailable, busy and disjoint branches.
#define main retained_gpu132_main
#include "native_gpu132.cpp"
#undef main
#include "../native/diagnostics159.h"
#ifndef STARDROID_GRAPHICS_BASELINE198
#include "async_fixture159.h"
#endif
#include <GLES2/gl2ext.h>
#include <chrono>
#include <cstring>
namespace diag = native_diagnostics159;
static bool hideExtension, busy, disjoint, inverted;
static unsigned stamps, reads, unexpectedReads;
static PFNGLQUERYCOUNTEREXTPROC realStamp;
static PFNGLGETQUERYOBJECTUI64VEXTPROC realRead;
static PFNGLGETQUERYOBJECTUIVEXTPROC realAvailable;
extern "C" {
const GLubyte* __real_glGetStringi(GLenum, GLuint);
const GLubyte* __wrap_glGetStringi(GLenum p, GLuint i) {
    const auto* value = __real_glGetStringi(p,i);
    if (hideExtension && p == GL_EXTENSIONS && value && !std::strcmp((const char*)value,"GL_EXT_disjoint_timer_query")) return (const GLubyte*)"hidden";
    return value;
}
void __real_glGetIntegerv(GLenum, GLint*);
void __wrap_glGetIntegerv(GLenum p, GLint* value) {
    __real_glGetIntegerv(p,value);
    if (p == GL_GPU_DISJOINT_EXT && disjoint) { *value = 1; disjoint = false; }
}
__eglMustCastToProperFunctionPointerType __real_eglGetProcAddress(const char*);
__eglMustCastToProperFunctionPointerType __wrap_eglGetProcAddress(const char* name) {
    const auto ptr = __real_eglGetProcAddress(name);
    if (!ptr) return ptr;
    if (!std::strcmp(name,"glQueryCounterEXT")) {
        realStamp = reinterpret_cast<PFNGLQUERYCOUNTEREXTPROC>(ptr);
        return reinterpret_cast<__eglMustCastToProperFunctionPointerType>(+[](GLuint id,GLenum target){++stamps;realStamp(id,target);});
    }
    if (!std::strcmp(name,"glGetQueryObjectui64vEXT")) {
        realRead = reinterpret_cast<PFNGLGETQUERYOBJECTUI64VEXTPROC>(ptr);
        return reinterpret_cast<__eglMustCastToProperFunctionPointerType>(+[](GLuint id,GLenum p,GLuint64* out){
            if (busy) ++unexpectedReads;
            realRead(id,p,out);
            if (inverted) *out = (reads % 2 == 0) ? 100 : 10;
            ++reads;
        });
    }
    if (!std::strcmp(name,"glGetQueryObjectuivEXT")) {
        realAvailable = reinterpret_cast<PFNGLGETQUERYOBJECTUIVEXTPROC>(ptr);
        return reinterpret_cast<__eglMustCastToProperFunctionPointerType>(+[](GLuint id,GLenum p,GLuint* out){if(busy){*out=0;return;} realAvailable(id,p,out);});
    }
    return ptr;
}
}
#ifndef STARDROID_GRAPHICS_BASELINE198
static void diagnosticFrame() {
    gpu::DiagnosticFrame198 sample;
    diag::Scope world(diag::Stage::World);
    Frame f(true,false);
    for (auto stage : {diag::Stage::Terrain,diag::Stage::Sprites,diag::Stage::Fog}) {
        diag::Scope phase(stage); f.write(0,0,10,81); f.detail.finish_gpu();
    }
    glFlush();
}
static void timing() {
    diagnosticFrame(); need(stamps==0,"Disabled recording issued a query");
    diag::recorder().set_enabled(true); hideExtension=true; diagnosticFrame();
    need(diag::recorder().report().find("timestamps: unsupported")!=std::string::npos && stamps==0,"Unsupported extension reported timestamps");
    hideExtension=false;gpu::release(); busy=true;
    for (int i=0;i<12;++i) diagnosticFrame();
    need(stamps==32 && reads==0 && unexpectedReads==0,"Unavailable timestamps blocked or exceeded four frames");
    disjoint=true; busy=false; diagnosticFrame(); need(reads==0,"Disjoint timestamps were consumed");
    glFinish(); inverted=true; diagnosticFrame(); inverted=false; // deliberately invalidate completed pairs
    glFinish(); for(int i=0;i<6;++i){ diagnosticFrame(); glFinish(); }
    auto report=diag::recorder().report();
    for (auto label:{"GPU world: samples=","GPU terrain: samples=","GPU sprites: samples=","GPU fog: samples="}) need(report.find(label)!=std::string::npos,"Supported driver failed to report real GPU phase");
    need(unexpectedReads==0 && report.find("dropped=0\n")==std::string::npos,"Invalid timestamps not discarded");
    std::cout<<report.substr(report.find("GPU phase"),report.find("Hint rate")-report.find("GPU phase"));
    diag::recorder().set_enabled(false); const auto before=stamps; diagnosticFrame();need(stamps==before,"Stopped recording still issued queries");
    gpu::release();
}
#endif
static void fog() {
    Bytes levels{0,5,11,4,27,31,0,4,14,8,2,22,2,8,13,4};
    std::array<uint8_t,8192> dark{};
    for(unsigned l=0;l<32;++l)for(unsigned i=0;i<256;++i)dark[l*256+i]=uint8_t((i+l*11)%256);
    auto render=[&](int camera, bool hdMode){
        Frame f(true,hdMode,64,48,48); auto& scene=gpu::scene();
        if(!hdMode) need(scene.classic_enable169(1,false),"Classic GPU disabled");
        hd::FogGrid165 g{levels.data(),4,4,0,0,camera,-3,dark.data()};
        scene.begin_fog(); auto before=gpu::statistics(); need(scene.fog_grid165(g),"Grid not accepted");
        auto after=gpu::statistics(); auto pixels=f.output();
        if(!hdMode) for(int y=0;y<48;++y)for(int x=0;x<64;++x){
            const unsigned l=g.light_at(x,y), value=uint8_t(x*11+y*19), index=l<31?dark[l*256+value]:value;
            need(!std::memcmp(&pixels[(y*64+x)*4],&wpe[index*4],4),"Camera-aligned fog pixel differs");
        }
        return std::array<uint64_t,2>{after.fog_grid_upload_bytes-before.fog_grid_upload_bytes,after.uploaded_bytes-before.uploaded_bytes};
    };
    for(bool hdMode:{false,true}) {
        gpu::release(); gpu::use_automatic_optimizations166(1.f,true); const auto cold=render(0,hdMode); need(cold[0]==16,"Expected cold level grid transfer");
        uint64_t grid=0, total=0; for(int i=-16;i<16;++i){auto d=render(i,hdMode);grid+=d[0];total+=d[1];}
#ifdef STARDROID_GRAPHICS_BASELINE198
        if (!hdMode) need(grid==32*16 && total==32*8208,"Unexpected baseline transfer count");
#else
        need(grid==0,"Camera movement reuploaded fog levels"); need(total==0,"Camera pan reuploaded unchanged table");
#endif
        levels[5]^=7; need(render(17,hdMode)[0]==16,"Changed level grid was not uploaded");
        dark[27]^=37; auto d=render(22,hdMode);
#ifndef STARDROID_GRAPHICS_BASELINE198
        need(d[0]==0 && d[1]==8192,"Dark table dirtiness coupled to levels");
        if (!hdMode) {
            Frame f(true,false,64,48,48); auto& scene=gpu::scene();
            need(scene.classic_enable169(1,false),"Classic GPU disabled");
            uint8_t pixel[]={255,255}; hd::ClassicBitmap169 image{42,1,1,pixel}; hd::ClassicDraw169 draw;
            draw.right=draw.bottom=1; draw.effect=1; draw.table=dark.data()+256; draw.table_size=256;
            need(scene.classic_draw169(image,draw),"Could not exercise shared lookup texture");
            d=render(22,false); need(d[0]==0 && d[1]==8192,"Sprite did not invalidate shared dark table");
        }
#endif
        std::cout<<"FOG "<<(hdMode?"HD":"Classic")<<" coldBytes="<<cold[1]<<" camera32LevelBytes="<<grid<<" camera32AllBytes="<<total<<'\n';
    }
}
#ifndef STARDROID_GRAPHICS_BASELINE198
static void scheduling() {
    gpu::release(); std::array<std::vector<hd::Texel>,20> texels;std::array<hd::Pose,20> poses;
    for(unsigned i=0;i<poses.size();++i){texels[i].resize(16*16,{uint8_t(50+i*5),170,33,255,0});poses[i]={0,0,16,16,16,texels[i].data(),nullptr,hd::next_gpu_identity()};}
    unsigned frames=0; auto& scene=gpu::scene();
    auto draw=[&](bool warm){Frame f(true,true);auto before=gpu::statistics();unsigned accepted=0;
        for(auto& p:poses){if(scene.admit_sprite_upload198(p,nullptr)){f.draw(p,10,10);++accepted;}}
        auto after=gpu::statistics();const uint64_t newCount=after.scheduled_sprite_uploads198-before.scheduled_sprite_uploads198;
        need(newCount<=8,"Cold sprite uploads exceeded count budget");if(warm)need(newCount==0&&accepted==poses.size(),"Warm shared poses reuploaded or deferred");
        return accepted;};
    while(frames++<25 && draw(false)!=poses.size()){}
    need(frames>=3&&frames<=20,"Cold sprite uploads stalled or bypassed frame budget"); draw(true);
    auto stats=gpu::statistics();need(stats.scheduled_sprite_uploads198==poses.size()&&stats.deferred_sprites198>0&&stats.hd_asset_bytes<=stats.hd_asset_limit,"Residency budget or duplicate uploads");
    std::cout<<"SCHEDULE frames="<<frames<<" uploads="<<stats.scheduled_sprite_uploads198<<" deferred="<<stats.deferred_sprites198<<" uploadNs="<<stats.sprite_upload_ns198<<" residentBytes="<<stats.hd_asset_bytes<<'\n';
}
static void shared_residency(const std::filesystem::path& directory) {
    gpu::release(); async_fixture159::generation(directory); hd::async_render159.store(true);
    auto pack=hd::read_pack(directory.string());pack->source[6]=5;
    pack->prefetch159(5,1,true,true);need(pack->drain_async159(),"Shared pose did not prepare");
    auto lease=pack->get_for_render159(5,1,true);
    need(lease && !lease->material.empty(),"Shared lit fixture has no material");
    auto submit=[&](bool lit){
        auto alias=pack->get_for_render159(6,1,lit); need(alias==lease,"Alias duplicated CPU pose");
        const auto& pose=alias->poses[0]; Frame target(true,true);
        hd::LightingFrame lights; lights.reset(192,160); lights.add({25,29,100,.8f,.3f,.5f,.9f});
        hd::LightingScope lighting(lit?&lights:nullptr);
        need(gpu::scene().admit_sprite_upload198(pose,nullptr),"Warm alias blocked"); target.draw(pose,24,28);return target.output();
    };
    auto diffuse=submit(false), lit=submit(true);
    need(diffuse!=lit,"Diffuse and lit fixture outputs must differ");
    for(int i=0;i<24;++i) need(submit(i%2)==(i%2?lit:diffuse),"Repeated lighting switch changed pixels");
    auto warm=gpu::statistics();need(warm.scheduled_sprite_uploads198==1&&warm.hd_cached_poses==1,"Lighting switch duplicated GPU residency");
    gpu::trim_hd_resources();need(gpu::statistics().hd_cached_poses==0,"Trim retained shared GPU pose");
    need(submit(true)==lit&&gpu::statistics().scheduled_sprite_uploads198==2,"Shared pose did not repopulate after trim");
    std::cout<<"SHARED switches=24 warmNewUploads=0 residentPoses=1 trimRecoveryUploads=1\n";
}
#endif
int main(int argc,char** argv){try{
    Gpu132Egl context; palette.prepare(wpe.data());
#ifdef STARDROID_GRAPHICS_BASELINE198
    fog();
#else
    need(argc==2,"Expected local fixture directory");timing(); fog(); scheduling(); shared_residency(argv[1]);
#endif
    gpu::release();need(glGetError()==GL_NO_ERROR,"GLES error");std::cout<<"PASS graphics checks\n";return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
