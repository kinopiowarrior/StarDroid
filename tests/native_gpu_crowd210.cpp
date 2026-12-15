// Measure completed GLES frames with imported Marine / Firebat bodies and shadows.
// See run_gpu_crowd210.py for asset extraction and the old/new/fallback comparison.
#include "gpu132_egl.h"
#include "gpu_renderer.h"
#include "remastered/compositor.h"
#include <chrono>
#include <fstream>
#include <iostream>

namespace hd = stardroid::remastered::live;
namespace gpu = stardroid::gpu;
using Clock = std::chrono::steady_clock;
constexpr int width = 480, height = 272;
using Palette = std::array<uint8_t,1024>;

struct AnimationFrame {
    int x, y;
    std::vector<uint8_t> pixels;
    hd::ClassicBitmap169 classic;
    std::shared_ptr<const hd::Sprite> hd;
};

using Army = std::array<std::array<AnimationFrame,8>,4>;

void read_exact(std::istream& input, void* dst, size_t size) {
    if (!input.read(static_cast<char*>(dst),size)) throw std::runtime_error("Short benchmark input");
}

void load_army(Army& army, const hd::Pack& pack, const std::string& directory) {
    const unsigned ids[]{226,227,239,240};
    for (unsigned i=0; i<army.size(); ++i) {
        std::ifstream input(directory+"/"+std::to_string(ids[i])+".mask",std::ios::binary);
        for (unsigned j=0; j<army[i].size(); ++j) {
            auto& frame=army[i][j];
            std::array<int32_t,4> bounds;
            read_exact(input,bounds.data(),sizeof(bounds));
            frame.x=bounds[0]; frame.y=bounds[1];
            int w=bounds[2],h=bounds[3];
            if (w<=0 || h<=0 || w>255 || h>255) throw std::runtime_error("Invalid GRP bounds");
            frame.pixels.resize(size_t(w)*h*2);
            read_exact(input,frame.pixels.data(),frame.pixels.size());
            frame.classic={100+i*8+j,w,h,frame.pixels.data()};
            frame.hd=pack.get(ids[i],j,true);
            if (!frame.hd || frame.hd->poses.empty()) throw std::runtime_error("Missing HD animation");
        }
    }
}

std::array<uint8_t,256> shadow_table(const Palette& palette) {
    std::array<uint8_t,256> dark{};
    for (int c=0;c<256;++c) {
        int best=std::numeric_limits<int>::max();
        for (int candidate=0;candidate<256;++candidate) {
            int error=0;
            for (int k=0;k<3;++k) {
                int d=int(palette[c*4+k])*6/10-palette[candidate*4+k];
                error+=d*d;
            }
            if (error<best) { best=error; dark[c]=uint8_t(candidate); }
        }
    }
    return dark;
}

uint64_t texture_hash() {
    auto pixels=gpu132_read_texture(gpu::world_texture(),gpu::world_width(),gpu::world_height());
    uint64_t h=1469598103934665603ull;
    for (uint8_t v:pixels) h=(h^v)*1099511628211ull;
    return h;
}

void classic_draw(const AnimationFrame& f,int x,int y,bool flip,bool shadow,int team,
                  const std::array<uint8_t,256>& dark) {
    hd::ClassicDraw169 o;
    o.x=x+f.x; o.y=y+f.y;
    o.left=std::max(0,o.x); o.right=std::min(width,o.x+f.classic.width);
    o.top=std::max(0,o.y); o.bottom=std::min(height,o.y+f.classic.height);
    o.flipped=flip;
    if (shadow) {
        o.effect=1; o.table=dark.data(); o.table_size=dark.size();
    } else {
        for (int k=8;k<16;++k) o.remap[k]=team ? k : 120+k;
    }
    if (!gpu::scene().classic_draw169(f.classic,o)) throw std::runtime_error("Classic GPU fallback");
}

void measure(const Army& army,const Palette& palette,const hd::Palette& quant,
             const std::array<uint8_t,256>& dark,const hd::LightingFrame& lights,
             std::vector<uint8_t>& base,bool remastered,int units) {
    const uint8_t red[]{244,4,4},blue[]{12,72,204};
    std::vector<double> samples;
    uint64_t digest=0,copies=0,draws=0,uploads=0,bytes=0,copiedPixels=0;
    for (int sample=0;sample<16;++sample) {
        auto before=gpu::statistics();
        auto start=Clock::now();
        hd::SceneScope scene(&gpu::scene());
        hd::DetailPlane plane;
        if (!plane.begin(remastered,base.data(),width,width,height,height,palette.data()))
            throw std::runtime_error("GPU scene unavailable");
        if (!remastered && !gpu::scene().classic_enable169(210,false))
            throw std::runtime_error("Classic GPU disabled");
        hd::LightingScope lighting(&lights);
        for (int i=0;i<units;++i) {
            int x=12+(i*97+sample%4*3)%(width-24);
            int y=9+(i*57+sample%4)%(height-18);
            int frame=(i+sample%4)%8;
            int unit=(i%5) ? 2 : 0;
            for (int layer:{1,0}) {
                const auto& f=army[unit+layer][frame];
                if (remastered) {
                    if (!plane.draw(f.hd->poses[0],x,y,i%3==0,(i%2)?blue:red,quant,
                                    palette.data(),base.data(),layer==1))
                        throw std::runtime_error("HD GPU fallback");
                } else classic_draw(f,x,y,i%3==0,layer==1,i%2,dark);
            }
        }
        plane.finish_gpu(); glFinish();
        auto end=Clock::now();
        if (sample>=4) samples.push_back(std::chrono::duration<double,std::milli>(end-start).count());
        if (sample>=12) digest=digest*31+texture_hash();
        auto after=gpu::statistics();
        copies+=after.copies-before.copies; copiedPixels+=after.copied_pixels-before.copied_pixels;
        draws+=after.draws-before.draws; uploads+=after.uploads-before.uploads;
        bytes+=after.uploaded_bytes-before.uploaded_bytes;
    }
    std::sort(samples.begin(),samples.end());
    std::cout<<(remastered?"HD":"Classic")<<" "<<units<<" median="<<(samples[5]+samples[6])/2
             <<" p90="<<samples[10]<<" copies="<<copies/16<<" draws="<<draws/16
             <<" uploads="<<uploads/16<<" bytes="<<bytes/16<<" copiedPixels="<<copiedPixels/16
             <<" hash="<<std::hex<<digest<<std::dec<<std::endl;
}

int main(int argc,char** argv) {
    try {
        if (argc!=4) throw std::runtime_error("Expected HD pack, GRP masks and WPE palette");
        Gpu132Egl egl;
        hd::set_memory_profile133(hd::BASE133);
        auto pack=hd::read_pack(argv[1]);
        Army army; load_army(army,*pack,argv[2]);
        Palette palette{}; std::ifstream input(argv[3],std::ios::binary);
        read_exact(input,palette.data(),palette.size());
        auto dark=shadow_table(palette); hd::Palette quant; quant.prepare(palette.data());
        std::vector<uint8_t> base(width*height);
        for(int y=0;y<height;++y) for(int x=0;x<width;++x) base[y*width+x]=32+(x/7+y/13)%32;
        hd::LightingFrame lights;lights.reset(width*2,height*2);
        for(int i=0;i<4;++i) lights.add({float(60+i*210),float(80+i%3*150),110.f,.35f,.5f,.3f,.8f});
        std::cout<<egl.renderer()<<std::endl;
        for (bool mode:{false,true}) for (int n:{16,128,320})
            measure(army,palette,quant,dark,lights,base,mode,n);
        gpu::release();
    } catch (const std::exception& e) {
        std::cerr<<e.what()<<'\n';return 1;
    }
}
