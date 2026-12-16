// Regression for the Ice tree that lost its upper layer at the shroud boundary.
#include <gpu132_egl.h>
#include <../native/gpu_renderer.h>
#define main integration89_main
#include <native_ums_integration89.cpp>
#undef main

namespace gpu260 = stardroid::gpu;
namespace hd260 = stardroid::remastered::live;
using Frame260 = std::vector<uint8_t>;
static constexpr int w260 = 640, h260 = 480;

static Frame260 frame260(bool gpu) {
    g_ui->screen_pos = {704,800};
    if (gpu) {
        g_ui->external_minimap = true;
        g_ui->hd2_output_requested = true;
        g_ui->hd2_visible_height = h260;
        hd260::SceneScope scope(&gpu260::scene());
        const auto count = gpu260::statistics().classic_draws;
        openbw_render(0);
        gpu260::scene().flush();
        need89(gpu260::valid() && gpu260::statistics().classic_draws > count, "Classic GPU inactive");
        return gpu132_read_texture(gpu260::world_texture(), w260, h260);
    }
    Frame260 pixels(w260*h260*4);
    render_world_pixels(pixels.data(),w260*4,w260,h260,0);
    return pixels;
}

static void edge260(int column, bool memory=false) {
    for (int y=0;y<64;++y) for (int x=0;x<64;++x) {
        auto& t=g_ui->st.tiles[y*64+x];
        t.explored=x<column ? 254 : 255;
        t.visible=memory ? 255 : t.explored;
    }
}

static bool layer260(sprite_t* tree, bool gpu, int edge, bool memory) {
    edge260(edge,memory);
    const auto sync=sync89();
    const auto flag=tree->flags;
    const auto with=frame260(gpu);
    tree->flags|=sprite_t::flag_hidden;
    const auto without=frame260(gpu);
    tree->flags=flag;
    need89(sync==sync89(),"Rendering changed simulation state");
    int changed=0;
    // The tree's GRP ends where its 2x1 terrain base begins.
    for (int y=128;y<224;++y) for (int x=256;x<384;++x) {
        const size_t at=(y*w260+x)*4;
        changed+=std::memcmp(&with[at],&without[at],3)!=0;
    }
    std::cout << (gpu?"gpu":"cpu") << " edge=" << edge << " memory=" << memory
              << " canopy_pixels=" << changed << "\n";
    return changed>0;
}

int main(int argc,char** argv) {
    try {
        std::cout<<std::unitbuf;
        need89(argc==3,"Expected core directory and Ice fixture");
        Gpu132Egl context;
        core89(argv[1]);open_archive(3,argv[2]);
        int races[8]={1,1},players[8]={1,2};
        configured_init(w260,h260,0,races,players,1,true,false,false,nullptr,false,false,true);
        g_ui->rep_on=false;
        g_ui->fog_player=0;
        for(int i=0;i<3;++i)native_step();
        sprite_t* tree=nullptr;
        for(auto* t:ptr(g_ui->st.active_thingies))
            if(t->sprite && t->sprite->sprite_type->id==SpriteTypes::SPRITEID_12_7_Ice)
                tree=t->sprite;
        need89(tree && tree->width==128 && tree->height==224,"Expected 128x224 Ice tree");
        need89(g_ui->game_st.map_tile_width==64 && g_ui->game_st.map_tile_height==64,"Wrong map");
        bool passed=true;
        for (bool gpu:{false,true}) {
            passed &= !layer260(tree,gpu,0,false);
            // The last two columns of softened fog can shade the terrain
            // base before an explored tile reaches the PC rectangle.
            passed &= !layer260(tree,gpu,28,false);
            passed &= layer260(tree,gpu,29,false);
            passed &= layer260(tree,gpu,30,false);
            passed &= layer260(tree,gpu,31,false);
            passed &= layer260(tree,gpu,32,false);
            passed &= layer260(tree,gpu,32,true);
            passed &= layer260(tree,gpu,33,false);
            passed &= layer260(tree,gpu,64,false);
            const auto visibility=tree->visibility_flags;
            tree->visibility_flags=2;
            passed &= !layer260(tree,gpu,32,false);
            tree->visibility_flags=visibility;
        }
        close_game();
        gpu260::release();
        need89(passed,"Missing or exposed Ice tree canopy");
        std::cout<<"PASS Ice tree boundary\n";
    } catch(const std::exception& e) {std::cerr<<e.what()<<"\n";return 1;}
}
