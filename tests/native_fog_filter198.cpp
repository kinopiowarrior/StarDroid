#define main retained_placement158_main
#include "native_placement158.cpp"
#undef main
#include <chrono>

struct FogSink198 : stardroid::remastered::live::SceneSink {
    using Pose=stardroid::remastered::live::Pose;
    using Options=stardroid::remastered::live::DrawOptions;
    using Light=stardroid::remastered::live::LightingFrame;
    using Palette=stardroid::remastered::live::Palette;
    using Grid=stardroid::remastered::live::FogGrid165;
    bool capture=true; Grid grid{}; std::vector<uint8_t> levels;
    bool begin(uint8_t*,size_t,int,int,int,const uint8_t*,bool)override{return true;}
    void retire(size_t,size_t)override{} void underlay(size_t,size_t)override{}
    bool draw(const Pose&,int,int,bool,const uint8_t*,bool,const Options&,const Light*)override{return false;}
    bool classic_active169()const override{return true;}
    void begin_fog()override{} void fog(int,int,unsigned)override{} void end_fog(const uint8_t*)override{}
    bool fog_grid165(const Grid& g)override{grid=g;if(capture) levels.assign(g.levels,g.levels+size_t(g.width)*g.height);return true;}
    void flush()override{} bool sync_indexed(int,int,int,int,const Palette&)override{return true;}
    void rgba_rect(int,int,int,int,uint32_t)override{}
};
int main(){try{
    auto fixture=std::make_unique<Fixture158>(); auto& ui=*fixture->ui;
    ui.screen_width=ui.view_width=768; ui.screen_height=ui.view_height=512;ui.fog_player=0;ui.fog_blur_radius=2;
    const int w=int(ui.screen_width),h=int(ui.screen_height); std::vector<uint8_t> pixels(w*h);
    for(size_t n=0;n<ui.st.tiles.size();n++) {auto& t=ui.st.tiles[n];t.visible=uint8_t((n*37)>>3);t.explored=t.visible&uint8_t(n*17);}
    FogSink198 sink;stardroid::remastered::live::SceneScope gpu(&sink);
    ui.hd2_details.begin(false,pixels.data(),w,w,h,h,ui.tileset_img.wpe.data());
    auto render=[&] {ui.draw_fog(pixels.data(),w);};
    auto verify=[&] {
        render();const auto& grid=sink.grid; const int gw=grid.width,gh=grid.height,R=ui.fog_blur_radius,win=R*2+1;
        std::vector<uint8_t> horizontal(size_t(gw)*gh);
        for(int y=0;y<gh;++y)for(int x=0;x<gw;++x){unsigned sum=0;
            for(int dx=-R;dx<=R;++dx){int tx=std::clamp(grid.base_tile_x+std::clamp(x+dx,0,gw-1),0,int(ui.game_st.map_tile_width)-1);
                int ty=std::clamp(grid.base_tile_y+y,0,int(ui.game_st.map_tile_height)-1);
                sum+=ui.fog_tile_level(tx,ty,ui.fog_player<0?0:1u<<ui.fog_player,true);}
            horizontal[size_t(y)*gw+x]=uint8_t(sum/win);}
        for(int y=0;y<gh;++y)for(int x=0;x<gw;++x){unsigned sum=0;
            for(int dy=-R;dy<=R;++dy)sum+=horizontal[size_t(std::clamp(y+dy,0,gh-1))*gw+x];
            require(sink.levels[size_t(y)*gw+x]==sum/win,"Cached blur differs from fresh separable filter");}
    };
    for(int viewer:{0,1,-1})for(int radius:{2,0,1,4})for(int camera:{0,1,31,32,47}){
        ui.fog_player=viewer;ui.fog_blur_radius=radius;ui.screen_pos={camera,camera/2};verify();verify();}
    ui.fog_player=0;ui.fog_blur_radius=2;ui.screen_pos={32,32};
    fixture->tile(5,4).visible=0;verify();fixture->tile(5,4).visible=255;fixture->tile(5,4).explored=0;verify();
    ui.view_width=ui.screen_width=640;verify();ui.view_width=ui.screen_width=w;verify();
    sink.capture=false;
    for(bool changes:{false,true}) {
        std::vector<double> samples;
        for(int sample=0;sample<7;++sample){
            const auto start=std::chrono::steady_clock::now();
            for(int n=0;n<1500;++n){ui.screen_pos={33+(n%12),33};if(changes)fixture->tile(5,4).visible^=1;render();}
            samples.push_back(std::chrono::duration<double,std::micro>(std::chrono::steady_clock::now()-start).count()/1500);
        }
        std::sort(samples.begin(),samples.end());std::cout<<"FILTER "<<(changes?"dirty":"camera")<<" medianUs="<<samples[3]<<" samples=7 iterations=1500\n";
    }
    std::cout<<"PASS cached filtering across visibility, observer, kernel, shape, origin and camera-only moves\n";
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
