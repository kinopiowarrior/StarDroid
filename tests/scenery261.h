#pragma once
// Stock CV5 scenery in the production CPU and OpenGL ES renderers.
// All game data and both HD render directories are supplied by the caller.
#include <gpu132_egl.h>
#include <../native/gpu_renderer.h>
#define main integration89_main
#include <native_ums_integration89.cpp>
#undef main

namespace gl = stardroid::gpu;
namespace hd = stardroid::remastered::live;
using Pixels = std::vector<uint8_t>;
constexpr int W=320,H=256, N=128;
static int density=1, frames=0, errors=0;
static std::string scene;

static void check(bool ok,const std::string& msg) {
    if(!ok) {std::cout<<"FAIL "<<scene<<" "<<msg<<"\n"; ++errors;}
}

static Pixels shot(bool gpu, xy cam) {
    g_ui->screen_pos=cam;
    ++frames;
    const int w=density*W,h=density*H;
    if(gpu){
        g_ui->external_minimap=true;
        g_ui->hd2_output_requested=true;
        g_ui->hd2_visible_height=H;
        hd::SceneScope scope(&gl::scene());
        const auto before=gl::statistics();
        openbw_render(0);
        gl::scene().flush();
        const auto now=gl::statistics();
        need89(gl::valid() && gl::world_width()==w && gl::world_height()==h,"Wrong GLES framebuffer");
        need89(density==2 ? now.draws>before.draws : now.classic_draws>before.classic_draws,
               "GLES draws missing");
        return gpu132_read_texture(gl::world_texture(),w,h);
    }
    Pixels p(w*h*4);
    render_world_pixels(p.data(),w*4,w,h,0);
    return p;
}

static int diff(const Pixels& a,const Pixels& b,int threshold=0,int dx=0,int dy=0) {
    int n=0;
    for(int y=0;y<H*density;++y) for(int x=0;x<W*density;++x) {
        const int xx=x+dx*density,yy=y+dy*density;
        if(xx<0||xx>=W*density||yy<0||yy>=H*density) continue;
        const auto i=(y*W*density+x)*4, j=(yy*W*density+xx)*4;
        for(int c=0;c<3;++c)if(std::abs(int(a[i+c])-int(b[j+c]))>threshold){++n;break;}
    }
    return n;
}

static void mask(xy center,int side,int distance=0,bool remembered=false) {
    for(int y=0;y<N;++y)for(int x=0;x<N;++x) {
        auto& tile=g_ui->st.tiles[y*N+x];
        const int dx=x-center.x/32,dy=y-center.y/32;
        const bool lit=side==0 || (side==1 && dx < -distance) || (side==2 && dx > distance)
                || (side==3 && dy < -distance) || (side==4 && dy > distance);
        tile.explored=lit?254:255;
        tile.visible=remembered?255:tile.explored;
    }
}

