// Independent review: full engine and original assets, exact Classic pixel parity.
#include "gpu132_egl.h"
#include "../native/gpu_renderer.h"
#define main retained_hd2_toggle127_main
#include "native_hd2_toggle127.cpp"
#undef main

static unsigned compared169=0;
static std::vector<uint8_t> render_review169(bool accelerated) {
    const auto before=world();const auto hash=synchronized_hash();const auto commands=g_ui->outgoing;
    const int frame=g_ui->st.current_frame;
    const int w=openbw_framebuffer_width(),h=openbw_framebuffer_height();
    const int shown=hd::hud_visible_rows(h,g_ui->hud_bottom_inset>0);
    std::vector<uint8_t> pixels;
    if(accelerated) {
        g_ui->external_minimap=true;g_ui->hd2_output_requested=false;g_ui->hd2_visible_height=shown;
        hd::SceneScope scope(&stardroid::gpu::scene());openbw_render(0);stardroid::gpu::scene().flush();
        need(stardroid::gpu::valid(),"Classic GPU frame invalid");
        pixels=gpu132_read_texture(stardroid::gpu::world_texture(),stardroid::gpu::world_width(),stardroid::gpu::world_height());
    } else {
        pixels.resize(size_t(w)*h*4);render_world_pixels(pixels.data(),w*4,w,h,0);pixels.resize(size_t(w)*shown*4);
    }
    need(before==world()&&hash==synchronized_hash()&&commands==g_ui->outgoing&&frame==g_ui->st.current_frame,
         "Rendering changed world/commands/tick");return pixels;
}
static void compare169(const std::string& label) {
    const auto cpu=render_review169(false),gpu=render_review169(true);
    need(cpu.size()==gpu.size(),"CPU/GPU dimensions differ");
    size_t changed=0;unsigned maxDiff=0;
    for(size_t i=0;i<cpu.size();++i){unsigned d=std::abs(int(cpu[i])-int(gpu[i]));maxDiff=std::max(maxDiff,d);changed+=d!=0;}
    std::cout<<"CASE "<<label<<" changed="<<changed<<" max="<<maxDiff<<std::endl;
    if(changed)for(size_t i=0,n=0;i<cpu.size()&&n<8;++i)if(cpu[i]!=gpu[i]){
        std::cout<<"DIFF x="<<(i/4)%openbw_framebuffer_width()<<" y="<<(i/4)/openbw_framebuffer_width()<<" channel="<<i%4<<" cpu="<<unsigned(cpu[i])<<" gpu="<<unsigned(gpu[i])<<std::endl;++n;
    }
    need(!changed,label+": exact Classic pixels differ");
    need(cpu==render_review169(false),label+": GPU changed following CPU pixels");++compared169;
}
int main(int argc,char**argv) {try {
    std::cout.setf(std::ios::unitbuf);need(argc==3,"Usage: classic_review169 DATA MAP");Gpu132Egl context;
    const fs::path data=argv[1];
    open_archive(0,(data/"StarDat.mpq").string());open_archive(1,(data/"BrooDat.mpq").string());open_archive(2,(data/"patch_rt.mpq").string());
    local_setup(argv[2]);g_ui->my_player=0;g_ui->fog_player=-1;g_ui->competitive=false;g_ui->hud_bottom_inset=104;g_ui->host_controls_edge_scroll=true;
    const xy center{1032,761};g_ui->screen_pos=center-xy(W/2,H/2);g_ui->clamp_viewport();
    const UnitTypes types[]={UnitTypes::Terran_Marine,UnitTypes::Terran_Medic,UnitTypes::Terran_Ghost,
        UnitTypes::Terran_Wraith,UnitTypes::Terran_Battlecruiser,UnitTypes::Zerg_Hydralisk,
        UnitTypes::Zerg_Mutalisk,UnitTypes::Zerg_Defiler,UnitTypes::Protoss_Dragoon,
        UnitTypes::Protoss_Dark_Templar,UnitTypes::Protoss_Dark_Archon,UnitTypes::Protoss_Carrier};
    std::vector<unit_t*> units;
    for(int i=0;i<12;++i){auto*u=g_ui->create_completed_unit(g_ui->get_unit_type(types[i]),center+xy((i%4-2)*70,(i/4-1)*70),i%2);need(u&&u->sprite,"spawn failed");units.push_back(u);}
    for(int i=0;i<8;++i)native_step();hd::enhanced_effects.store(false);
    compare169("all-races-first-frame");compare169("all-races-cache-hit");
    auto* image=units[2]->sprite->main_image;
    for(unsigned mod:{0u,1u,2u,3u,4u,5u,6u,7u,8u,9u,10u,12u,13u,14u,16u,17u}){
        const auto saved=*image;image->modifier=mod;image->modifier_data1=mod==12?20:mod==16?0:mod==13?1:4;
        image->modifier_data2=0;if(mod==9)image->remap_palette104=2;
        compare169("modifier-"+std::to_string(mod));*image=saved;
    }
    for(int i=0;i<8;++i){g_ui->st.players[0].color=i;compare169("team-color-"+std::to_string(i));}
    g_ui->fog_player=0;for(auto& t:g_ui->st.tiles){t.visible=255;t.explored=0;}compare169("explored-fog");
    for(auto& t:g_ui->st.tiles)t.explored=255;compare169("unexplored-shroud");g_ui->fog_player=-1;
    g_ui->st.game->eud_enabled95=true;compare169("EUD-classic-mutable-cache");
    const auto beforeTerrain=render_review169(false);
    const size_t tileAt=size_t(g_ui->screen_pos.y/32)*g_ui->game_st.map_tile_width+g_ui->screen_pos.x/32;
    const size_t mini=g_ui->tileset_img.vx4.at(g_ui->st.tiles_mega_tile_index.at(tileAt)&0x7fff).images[0]/2;
    for(unsigned word=0;word<16;++word)g_ui->st.eud95.terrain_words97[0x72400000u+uint32_t(mini*64+word*4)]=0xf0f0f0f0u;
    g_ui->invalidate_terrain_images97();compare169("EUD-terrain-write");
    need(beforeTerrain!=render_review169(false),"EUD terrain negative control made no visible change");
    for(unsigned word=0;word<16;++word)g_ui->st.eud95.terrain_words97[0x72400000u+uint32_t(mini*64+word*4)]=0xeeeeeeeeu;
    g_ui->invalidate_terrain_images97();compare169("EUD-terrain-rewrite");
    g_ui->st.eud95.terrain_words97.clear();g_ui->invalidate_terrain_images97();
    g_ui->st.game->eud_enabled95=false;compare169("EUD-terrain-restored");
    need(beforeTerrain==render_review169(false),"EUD terrain restoration retained modified pixels");
    const auto oldPalette=g_ui->tileset_img.wpe;
    for(size_t i=0;i<256;++i){g_ui->tileset_img.wpe[i*4]^=255;g_ui->tileset_img.wpe[i*4+1]^=127;}
    native_window_drawing::color paletteColors[256];
    auto updatePalette=[&]{for(size_t i=0;i<256;++i){auto&c=paletteColors[i];c.r=g_ui->tileset_img.wpe[i*4];c.g=g_ui->tileset_img.wpe[i*4+1];c.b=g_ui->tileset_img.wpe[i*4+2];c.a=g_ui->tileset_img.wpe[i*4+3];}g_ui->palette->set_colors(paletteColors);g_ui->prepare_hd2_palette();};
    updatePalette();compare169("live-palette-change");need(beforeTerrain!=render_review169(false),"Palette negative control made no visible change");
    g_ui->tileset_img.wpe=oldPalette;updatePalette();compare169("live-palette-restored");
    auto* builder=worker(0);need(builder,"No placement builder");
    g_ui->current_selection_clear();g_ui->current_selection_add(builder);openbw_set_external_cursor(1);
    for(auto& tile:g_ui->st.tiles){tile.visible=0;tile.explored=0;}
    const auto withoutPreview=render_review169(false);
    for(auto type:{UnitTypes::Terran_Supply_Depot,UnitTypes::Protoss_Pylon,UnitTypes::Zerg_Hatchery,UnitTypes::Terran_Refinery}) {
        g_ui->clear_pending();g_ui->pending_build=g_ui->get_unit_type(type);g_ui->mouse_x=270;g_ui->mouse_y=170;
        compare169("placement-"+std::to_string(int(type)));
        need(withoutPreview!=render_review169(false),"Placement preview negative control was invisible");
    }
    g_ui->pending_build=g_ui->get_unit_type(UnitTypes::Terran_Supply_Depot);
    for(auto cursor:{xy{0,0},xy{639,375},xy{310,350}}){g_ui->mouse_x=cursor.x;g_ui->mouse_y=cursor.y;compare169("placement-clipped-"+std::to_string(cursor.x));}
    g_ui->clear_pending();g_ui->current_selection_clear();
    g_ui->is_drag_selecting=true;g_ui->drag_select_from_x=31;g_ui->drag_select_from_y=19;g_ui->drag_select_to_x=319;g_ui->drag_select_to_y=402;
    compare169("drag-outline-crossing-HUD");g_ui->is_drag_selecting=false;
    for(auto camera:{xy{0,0},center-xy(64,64),center+xy(16,32)}){g_ui->screen_pos=camera;g_ui->clamp_viewport();compare169("camera-clipping-"+std::to_string(camera.x));}
    openbw_resize(1040,480);g_ui->hud_bottom_inset=104;compare169("widescreen");
    openbw_resize(2080,960);g_ui->hud_bottom_inset=208;compare169("zoomed-out");
    // Synthetic platform geometry with the real legacy SPK and tileset artwork.
    // This exercises the space-specific transparency path without claiming a retail mission run.
    openbw_resize(1040,640);g_ui->hud_bottom_inset=104;g_ui->screen_pos={320,320};
    auto& game=const_cast<game_state&>(g_ui->game_st);game.tileset_index=1;g_ui->set_image_data();
    for(auto& t:g_ui->st.tiles_mega_tile_index)t=0;
    for(auto& t:g_ui->st.tiles)t.flags&=~tile_t::flag_has_creep;
    need(g_ui->classic_stars157.star_count()>0,"Legacy SPK artwork was not loaded");
    compare169("space-platform-original-SPK");
    const auto withStars=render_review169(false);auto stars=g_ui->classic_stars157;g_ui->classic_stars157.clear();
    need(withStars!=render_review169(false),"No original stars visible in synthetic platform scene");g_ui->classic_stars157=std::move(stars);
    const auto at=size_t(g_ui->screen_pos.y/32+2)*game.map_tile_width+g_ui->screen_pos.x/32+2;
    g_ui->st.tiles.at(at).flags|=tile_t::flag_has_creep;compare169("space-creep-edges");
    g_ui->fog_player=0;for(auto& t:g_ui->st.tiles){t.visible=255;t.explored=0;}compare169("space-explored-fog");
    for(auto& t:g_ui->st.tiles)t.explored=255;compare169("space-unexplored-shroud");
    const auto stats=stardroid::gpu::statistics();need(stats.classic_draws>0,"No real Classic GPU draws occurred");
    close_game();stardroid::gpu::release();
    std::cout<<"RESULT {\"passed\":true,\"checks\":"<<checks<<",\"comparedFrames\":"<<compared169<<",\"classicDraws\":"<<stats.classic_draws<<",\"classicReadbacks\":"<<stats.classic_readbacks<<",\"realGLES\":true,\"phonePerformanceMeasured\":false}"<<std::endl;
} catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<std::endl;return 1;}}
