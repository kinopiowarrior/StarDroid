// Actual prepared ui::draw_tiles/draw_fog with a recording GPU adapter. GLES
// pixel comparisons are separate; these checks prove engine/fallback routing.
#include "../native-engine/ui/ui.h"
#include <iostream>
#include <stdexcept>
#include <random>
namespace bwgame {namespace ui {void log_str(a_string s){std::cerr<<s;}}}
extern "C" {int js_sound_load(const void*,unsigned){throw std::runtime_error("Unexpected audio");} void js_sound_free(int){} void js_sound_play(int,int,int,int){throw std::runtime_error("Unexpected audio");} int js_sound_is_playing(int){return 0;}void js_sound_stop(int){}void js_sound_set_volume(int,int){}}
using namespace bwgame;
namespace hd=stardroid::remastered::live;
static uint64_t checks=0,terrainCases=0,fogCases=0;
static void need(bool condition,const char* reason){++checks;if(!condition)throw std::runtime_error(reason);}
struct TestUI:ui_functions {
    explicit TestUI(game_player p):ui_functions(std::move(p)){}
#include "baseline_fog164.h"
#include "baseline_tiles164.h"
};
struct RecordingScene:hd::SceneSink {
    bool accept=true,draw_accept=true,enabled=true;int grids=0,old_pixels=0,ends=0,syncs=0,draws=0,retired=0;
    std::vector<uint8_t> captured;hd::FogGrid165 grid;
    bool begin(uint8_t*,size_t,int,int,int,const uint8_t*,bool hd)override{enabled=hd;return true;}
    void retire(size_t,size_t n)override{retired+=int(n);} void underlay(size_t,size_t)override{}
    bool draw(const hd::Pose&,int,int,bool,const uint8_t*,bool,const hd::DrawOptions&,const hd::LightingFrame*)override{++draws;return draw_accept;}
    void begin_fog()override{}
    void fog(int,int,unsigned)override{++old_pixels;}
    void end_fog(const uint8_t*)override{++ends;}
    bool fog_grid165(const hd::FogGrid165& value)override{
        if(!accept||!enabled||!value.valid())return false;
        captured.assign(value.levels,value.levels+size_t(value.width)*value.height);grid=value;grid.levels=captured.data();++grids;return true;
    }
    void flush()override{}
    bool sync_indexed(int,int,int,int,const hd::Palette&)override{++syncs;return true;}
    void rgba_rect(int,int,int,int,uint32_t)override{}
};
static void raster(void* context,size_t id,uint8_t* base,size_t pitch,int x,int y,int l,int t,int r,int b){
    draw_tile<true>(*static_cast<tileset_image_data*>(context),id,base+size_t(y)*pitch+x,pitch,l-x,t-y,r-x,b-y);
}
static std::vector<uint8_t> pattern(int width,int height,int pitch){
    std::vector<uint8_t> data(size_t(pitch)*height,0xed);
    for(int y=0;y<height;++y)for(int x=0;x<width;++x)data[size_t(y)*pitch+x]=uint8_t(x*19+y*13);
    return data;
}
static void basic_fog(TestUI& ui){
    const int w=123,h=91,pitch=131;ui.screen_width=w;ui.screen_height=h;ui.view_width=w;ui.view_height=h;
    std::mt19937 random(165);
    for(int y=0;y<13;++y)for(int x=0;x<16;++x){auto& tile=ui.st.tiles[y*16+x];tile.visible=uint8_t(random());tile.explored=uint8_t(tile.visible&random());}
    for(const auto camera:std::array<xy,6>{{{0,0},{1,31},{31,1},{32,32},{377,301},{-17,-1}}})
    for(int blur:{0,1,2,4})for(int viewer:{-1,0,3,7})for(int mode:{0,1,2,3}){
        ui.screen_pos=camera;ui.fog_blur_radius=blur;ui.fog_player=viewer;const_cast<game_state&>(ui.game_st).eud_enabled95=mode==3;
        ui.st.eud95.game_brightness97=mode==3?63:31;
        auto baseline=pattern(w,h,pitch),candidate=baseline;
        {hd::SceneScope scope(nullptr);ui.hd2_details.begin(false,baseline.data(),pitch,w,h,h,ui.tileset_img.wpe.data());ui.draw_fog_baseline164(baseline.data(),pitch);}
        RecordingScene scene;scene.accept=mode!=1;
        {hd::SceneScope scope(&scene);ui.hd2_details.begin(mode!=2,candidate.data(),pitch,w,h,h,ui.tileset_img.wpe.data());
            ui.hd2_details.configure_indexed165(camera.x,camera.y,&ui.tileset_img,raster);
            hd::ObserveFrame observe(&ui.hd2_details);ui.draw_fog(candidate.data(),pitch);
            const bool compact=mode==0;
            need((scene.grids==1)==compact,"Engine compact fog gate changed");
            need(compact?(scene.old_pixels==0&&scene.ends==0):scene.ends==1,"Fog applied twice or skipped fallback");
            if(compact){need(candidate==pattern(w,h,pitch),"Compact fog rebuilt full CPU viewport");need(scene.captured.size()<size_t(w)*h/4,"Fog upload not compact");}
            // A destination read must resolve exact Classic palette indices,
            // including zero fog and palette aliases, before remapping them.
            ui.hd2_details.sync_indexed(9,12,39,33,ui.hd2_palette);
            for(int y=12;y<33;++y)for(int x=9;x<39;++x){auto at=size_t(y)*pitch+x;need(candidate[at]==baseline[at],"Postfog destination read used stale index");put_indexed(candidate.data()+at,uint8_t(candidate[at]^0x5a));baseline[at]^=0x5a;}
            // Opaque spans can cover several cells and include padded pitch.
            ui.hd2_details.retire(candidate.data()+size_t(48)*pitch+75,112);std::fill_n(candidate.data()+size_t(48)*pitch+75,112,173);std::fill_n(baseline.data()+size_t(48)*pitch+75,112,173);
            ui.hd2_details.resolve_indexed165(0,0,w,h);need(candidate==baseline,"Lazy fog differs from exact164 original method");
            auto once=candidate;ui.hd2_details.resolve_indexed165(0,0,w,h);need(candidate==once,"Fog replayed twice");
        }
        ++fogCases;
    }
    const_cast<game_state&>(ui.game_st).eud_enabled95=false;
}
static void terrain(TestUI& ui,const std::string& pack_path){
    const int w=141,h=109,pitch=149;ui.screen_width=w;ui.screen_height=h;ui.view_width=w;ui.view_height=h;const_cast<game_state&>(ui.game_st).tileset_index=1;
    ui.st.tiles_mega_tile_index.resize(ui.st.tiles.size());
    ui.tileset_img.vr4.resize(16);ui.tileset_img.vx4.resize(4);
    for(unsigned i=0;i<16;++i)for(unsigned y=0;y<8;++y)for(unsigned x=0;x<8;++x){auto& tile=ui.tileset_img.vr4[i];const unsigned at=y*8+x,flip=y*8+7-x;using Word=vr4_entry::bitmap_t;const Word v=uint8_t(i*17+x*3+y*9);tile.bitmap[at/sizeof(Word)]|=v<<(8*(at%sizeof(Word)));tile.inverted_bitmap[flip/sizeof(Word)]|=v<<(8*(flip%sizeof(Word)));}
    for(unsigned i=0;i<4;++i)for(unsigned j=0;j<16;++j)ui.tileset_img.vx4[i].images[j]=((i+j)%16)*2+(j%2);
    hd::enhanced_effects.store(false);
    auto pack=std::make_shared<hd::Pack>(pack_path);
    for(auto camera:std::array<xy,3>{{{0,0},{7,13},{31,31}}})for(int mode:{0,1,2,3})for(int shown:{h,h-29}){
        ui.screen_pos=camera;ui.fog_player=0;ui.fog_blur_radius=2;
        for(size_t at=0;at<ui.st.tiles.size();++at){ui.st.tiles[at].flags=0;ui.st.tiles[at].visible=at%3?1:0;ui.st.tiles[at].explored=at%5?0:1;ui.st.tiles_mega_tile_index[at]=mode==0?1:uint16_t(at%4);}
        auto baseline=pattern(w,h,pitch),candidate=baseline;
        std::atomic_store(&hd::active_pack,std::shared_ptr<const hd::Pack>(pack));
        RecordingScene baseline_scene;baseline_scene.draw_accept=mode!=2;
        {hd::SceneScope scope(&baseline_scene);ui.hd2_details.begin(true,baseline.data(),pitch,w,h,shown,ui.tileset_img.wpe.data());hd::ObserveFrame observe(&ui.hd2_details);ui.draw_tiles_baseline164(baseline.data(),pitch);}

        RecordingScene scene;scene.draw_accept=mode!=2;scene.accept=mode!=3;
        {hd::SceneScope scope(&scene);ui.hd2_details.begin(true,candidate.data(),pitch,w,h,shown,ui.tileset_img.wpe.data());hd::ObserveFrame observe(&ui.hd2_details);ui.draw_tiles(candidate.data(),pitch);
            const auto before=ui.hd2_details.indexed_statistics165();
            need(mode==2?before.deferred_tiles==0:before.deferred_tiles>0,"Opaque terrain bypass gate changed");
            if(mode==0)need(before.resolved_tiles==0,"CPU raster ran beneath untouched opaque HD tiles");
            // Foreground indexed writes before fog must consume the base cell
            // exactly once, without later fallback erasing the foreground.
            for(int y=19;y<58;++y)for(int x=27;x<89;++x)if((x+y)%7==0){auto at=size_t(y)*pitch+x;put_indexed(candidate.data()+at,201);baseline[at]=201;}
            ui.hd2_details.sync_indexed(22,16,90,60,ui.hd2_palette);
            for(int y=16;y<60;++y)for(int x=22;x<90;++x)need(candidate[size_t(y)*pitch+x]==baseline[size_t(y)*pitch+x],"Deferred underlay changed a destination reader");
            ui.draw_fog(candidate.data(),pitch);
            // Baseline method consumes the completed Classic underlay.
            hd::DetailPlane temporary;std::swap(temporary,ui.hd2_details);
            ui.draw_fog_baseline164(baseline.data(),pitch);std::swap(temporary,ui.hd2_details);
            for(int y=71;y<82;++y)for(int x=4;x<79;++x)if(x%3==0){auto at=size_t(y)*pitch+x;put_indexed(candidate.data()+at,107);baseline[at]=107;}
            ui.hd2_details.resolve_indexed165(0,0,w,h);
            need(candidate==baseline,"Underlay/fog ordering differs from original Classic data");
            need(ui.hd2_details.indexed_statistics165().resolved_tiles==before.deferred_tiles,"Deferred terrain lost or resolved twice");
        }
        ++terrainCases;
    }
    std::atomic_store(&hd::active_pack,std::shared_ptr<const hd::Pack>{});
}
int main(int argc,char** argv){try{
    need(argc==2,"Expected synthetic pack");
    auto global=std::make_unique<global_state>();auto game=std::make_unique<game_state>();auto world=std::make_unique<state>();world->global=global.get();world->game=game.get();
    game->map_tile_width=16;game->map_tile_height=13;game->map_width=512;game->map_height=416;world->tiles.resize(208);
    game_player player;player.set_st(*world);auto ui=std::make_unique<TestUI>(std::move(player));ui->view_scale=fp16::integer(1);
    ui->tileset_img.wpe.resize(1024);for(int i=0;i<256;++i)for(int c=0;c<3;++c)ui->tileset_img.wpe[i*4+c]=uint8_t((i/2)*(c+1)); // deliberately aliased colors
    ui->hd2_palette.prepare(ui->tileset_img.wpe.data());ui->tileset_img.dark_pcx.data.resize(8192);
    // Deliberately not a simple brightness ramp: proves exact LUT/index reuse.
    for(int l=0;l<32;++l)for(int i=0;i<256;++i)ui->tileset_img.dark_pcx.data[l*256+i]=uint8_t(l==31?i:(i*7+l*13)^0x53);
    basic_fog(*ui);terrain(*ui,argv[1]);
    std::cout<<"RESULT {\"passed\":true,\"checks\":"<<checks<<",\"fogCases\":"<<fogCases<<",\"terrainCases\":"<<terrainCases<<",\"actualPreparedEngineMethods\":true,\"classicIndexedFallbackExact\":true,\"realGLES\":false}\n";
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
