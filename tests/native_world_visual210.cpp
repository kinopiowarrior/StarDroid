// Build with native/generated/wasm_backend.cpp and libsmacker, like native_placement158.cpp.
#include "native_fixture.h"
#include "async_fixture159.h"
#ifdef WORLD_VISUAL_GLES210
#include "gpu132_egl.h"
#include "../native/gpu_renderer.h"
#endif
#include <filesystem>
#include <fstream>
namespace hd = stardroid::remastered::live;
using rgb = std::array<uint8_t,3>;

struct VisualSink : hd::SceneSink {
    uint8_t* canvas = nullptr;
    size_t pitch = 0;
    rgb tint{};
    bool drew = false;
    bool classic = false;
    bool admit = true;
    bool admit_sprite_upload198(const hd::Pose&,const hd::Pose*) override { return admit; }
    bool begin(uint8_t* indexed, size_t stride, int, int, int, const uint8_t*, bool) override {
        canvas=indexed; pitch=stride; return true;
    }
    bool draw(const hd::Pose&,int,int,bool,const uint8_t* color,bool,const hd::DrawOptions&,const hd::LightingFrame*) override {
        std::copy_n(color,3,tint.begin()); drew=true; return true;
    }
    bool classic_active169() const override { return classic; }
    bool classic_position169(const uint8_t* pixel,size_t,int& x,int& y) const override {
        const auto offset=size_t(pixel-canvas); x=int(offset%pitch); y=int(offset/pitch); return classic;
    }
    bool classic_draw169(const hd::ClassicBitmap169& b,const hd::ClassicDraw169& o) override {
        require(o.effect==2 && o.table_size==65536, "Classic GPU must blend against its indexed background");
        for (int y=o.top;y<o.bottom;++y) for(int x=o.left;x<o.right;++x) {
            size_t at=2*(size_t(y-o.y)*b.width+x-o.x);
            if (!b.pixels[at+1]) continue;
            auto& dest=canvas[y*pitch+x];
            dest=o.table[256*uint8_t(o.remap[b.pixels[at]]-1)+dest];
        }
        return true;
    }
    void retire(size_t,size_t) override {}
    void underlay(size_t,size_t) override {}
    void begin_fog() override {}
    void fog(int,int,unsigned) override {}
    void end_fog(const uint8_t*) override {}
    void flush() override {}
    bool sync_indexed(int,int,int,int,const hd::Palette&) override { return true; }
    void rgba_rect(int,int,int,int,uint32_t) override {}
};

int main(int argc,char**argv) {
 try {
    require(argc==2,"Pass an empty fixture directory");
    auto fixture=std::make_unique<Fixture>();
    auto& ui=*fixture->ui;
    ui.screen_width=ui.screen_height=32;
    ui.screen_pos={0,0};
    auto& wpe=ui.tileset_img.wpe;
    wpe.resize(1024);
    for (unsigned i=0;i<256;++i) for(unsigned c=0;c<3;++c)wpe[i*4+c]=uint8_t(i);
    std::array<uint8_t,32*32> cpu,gpu;
    cpu.fill(20); gpu=cpu;
    auto& grp=fixture->grp; grp.width=8;grp.height=2;
    auto& frame=grp.frames[0];frame.offset={0,0};frame.size={8,2};frame.line_data_offset={0,4};
    frame.data_container={0x82,0x44,180,0x82,0x82,0x44,180,0x82};
    ui.draw_classic_ghost210(grp,{16,16},true,cpu.data(),32);
    const int tint=ui.ghost_ok[180], blend=(tint*172+20*83+127)/255;
    for(int y=0;y<32;++y)for(int x=0;x<32;++x)
        require(cpu[y*32+x]==(y>=15 && y<17 && x>=14 && x<18 ? blend :20),
                "Classic ghost coverage, alpha or transparency differs");
    VisualSink sink;
    {
        hd::SceneScope scene(&sink);sink.classic=true;
        ui.hd2_details.begin(false,gpu.data(),32,32,32,32,wpe.data());
        ui.draw_classic_ghost210(grp,{16,16},true,gpu.data(),32);
        require(cpu==gpu,"CPU/GPU Classic ghost blend differs");
        ui.hd2_details.release();
    }
#ifdef WORLD_VISUAL_GLES210
    {
        Gpu132Egl context;
        namespace gpu_renderer = stardroid::gpu;
        hd::SceneScope scene(&gpu_renderer::scene());
        gpu.fill(20);
        require(ui.hd2_details.begin(false,gpu.data(),32,32,32,32,wpe.data()),"Begin GLES indexed scene");
        require(gpu_renderer::scene().classic_enable169(210,false),"Enable GLES indexed scene");
        ui.draw_classic_ghost210(grp,{16,16},true,gpu.data(),32);
        ui.hd2_details.finish_gpu();
        auto rgba=gpu132_read_texture(gpu_renderer::world_texture(),32,32);
        for(size_t i=0;i<cpu.size();++i) for(unsigned c=0;c<3;++c)
            require(rgba[i*4+c]==wpe[cpu[i]*4+c],"Real GLES ghost differs from CPU");
        ui.hd2_details.release();
        gpu_renderer::release();
        std::cout<<"Real GLES matched every Classic preview pixel on "<<context.renderer()<<"\n";
    }
#endif
    std::filesystem::path root(argv[1]);
    async_fixture159::generation(root);
    constexpr unsigned tower=unsigned(ImageTypes::IMAGEID_7_13_Twilight);
    {
        auto data=async_fixture159::animation(hd::bodies[tower].frames);
        std::ofstream out(root/hd::bodies[tower].filename,std::ios::binary);
        out.write(reinterpret_cast<const char*>(data.data()),data.size());
    }
    require(set_hd2_sprites(root.string(),true)==3,"Load test graphics");
    constexpr unsigned id=0;
    const auto& asset=hd::bodies[id];
    grp.width=asset.grp_width;grp.height=asset.grp_height;grp.frames.resize(asset.frames);
    fixture->global.image_grp.resize(758);fixture->global.image_grp[id]=&grp;
    image_type_t image_type{};image_type.id=ImageTypes(id);
    sprite_t sprite{}; sprite.position={16,16};
    image_t image{};image.grp=&grp;image.image_type=&image_type;image.sprite=&sprite;sprite.main_image=&image;
    ui.img.player_minimap_colors[0]=220; ui.img.player_unit_colors[0].fill(60);
    ui.img.player_minimap_colors[1]=150;ui.img.player_unit_colors[1].fill(30);
    ui.prepare_hd2_palette();
    hd::SceneScope scene(&sink);sink.classic=false;
    ui.hd2_details.begin(true,gpu.data(),32,32,32,32,wpe.data());
    auto draw_tint=[&](unsigned row,const ui_functions::fog_appearance* seen=nullptr){
        sink.drew=false;
        require(ui.draw_hd2_image(&image,gpu.data(),32,row,seen) && sink.drew,"Draw HD test sprite");
        return sink.tint;
    };
    require(draw_tint(0)==rgb{{220,220,220}},"HD material uses imported team RGB");
    ui.img.remastered_player_tints[0]={{{244,4,4}},true};
    require(draw_tint(0)==rgb{{244,4,4}},"HD material preserves exact custom PC RGB");
    ui_functions::fog_appearance seen; sprite_type_t type{};
    seen.type=&type;seen.color=1;seen.ramp.fill(30);
    require(draw_tint(0,&seen)==rgb{{150,150,150}},"Stored observation retains HD team row");

    // One synthetic 64x64 HD terrain record is enough to test fallback choice.
    auto directory=root/"hd2"/"tileset";std::filesystem::create_directories(directory);
    std::array<uint8_t,148> tile{};tile[0]=148;tile[4]=1;tile[6]=2;tile[7]=16;
    tile[12]=tile[14]=64;tile[16]=128;
    std::ofstream out(directory/"twilight.dds.vr4",std::ios::binary);
    out.write(reinterpret_cast<const char*>(tile.data()),tile.size());out.close();
    ui.hd2_terrain.select(root.string(),7);
    require(ui.hd2_terrain.tile_count()==1,"Load HD terrain header");
    fixture->game.tileset_index=7;fixture->game.gfx_tiles.assign(32*32,tile_id(1183,0));
    auto& cv5=fixture->global.tileset_cv5[7];cv5.resize(1184*52);
    cv5[1183*52+3]=0x11;cv5[1183*52+4]=0x82;cv5[1183*52+5]=1;
    image_type.id=ImageTypes::IMAGEID_7_13_Twilight;type.id=SpriteTypes::SPRITEID_7_13_Twilight;sprite.sprite_type=&type;
    require(ui.hd2_baked_doodad210(&image),"Paired Twilight attachment can use its HD terrain frame");
    grp.width=hd::bodies[tower].grp_width;grp.height=hd::bodies[tower].grp_height;
    grp.frames.resize(hd::bodies[tower].frames);fixture->global.image_grp[tower]=&grp;
    require(bool(std::atomic_load(&hd::active_pack)->get(tower,0,false)),"Warm HD doodad frame");
    hd::async_render159.store(true);
    sink.admit=false;sink.drew=false;
    require(ui.draw_hd2_image(&image,gpu.data(),32,0,nullptr) && !sink.drew,
            "Deferred upload should retain the painted HD tower instead of overwriting it with Classic pixels");
    sink.admit=true;
    require(ui.draw_hd2_image(&image,gpu.data(),32,0,nullptr) && sink.drew,
            "Ready animation should resume over the baked terrain");
    cv5[1183*52+4]=0;
    sink.admit=false;
    require(!ui.draw_hd2_image(&image,gpu.data(),32,0,nullptr),
            "Standalone tower must fall back to its Classic sprite when upload is deferred");
    hd::async_render159.store(false);
    require(!ui.hd2_baked_doodad210(&image),"Standalone tower still renders during a cache miss");
    std::cout<<"Classic ghost coverage and GPU contract, HD team tint, custom tint, fog tint and terrain attachment passed\n";
    return 0;
 } catch (const std::exception& e) { std::cerr<<e.what()<<"\n";return 1; }
}
