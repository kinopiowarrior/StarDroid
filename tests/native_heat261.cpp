// Stress the Ashworld heat mask at the production frame and tile scales.
#define main retained_gpu132_main
#include "native_gpu132.cpp"
#undef main
#include <set>

static Bytes heat_frame(hd::Terrain& terrain, unsigned tile, unsigned tick,
                        int x, int y, bool accelerated) {
    Frame frame(accelerated,true,32,32,32);
    hd::SceneScope scope(accelerated?&gpu::scene():nullptr);
    terrain.begin_frame(tick,x,y,4096);
    need(terrain.draw(tile,false,0,0,32,32,frame.detail,palette,wpe.data(),
                      frame.indexed.data(),frame.pitch,32,32),"Missing heat tile");
    if(!accelerated)return frame.output();
    frame.detail.finish_gpu();
    need(gpu::valid(),"GLES heat frame missing");
    return gpu132_read_texture(gpu::world_texture(),64,64);
}

int main(int argc,char** argv) {
    try {
        need(argc==3,"Expected ashworld.cv5 and an HD render directory");
        Gpu132Egl context;
        palette.prepare(wpe.data());
        hd::enhanced_effects.store(true);
        hd::Terrain terrain;
        terrain.select(argv[2],3);
        need(terrain.heat_enabled(),"Ashworld heat assets missing");
        const auto cv=hd::terrain_read(argv[1],128*1024);
        const auto mapping=hd::terrain_read(std::string(argv[2])+"/hd2/tileset/ashworld.tmsk",128*1024);
        need(cv.size()%52==0 && mapping.size()>=8 && mapping.size()%4==0,"Invalid terrain table");
        auto word=[](const Bytes& r,size_t n){return unsigned(r[n])|(unsigned(r[n+1])<<8);};
        std::set<unsigned> hot,all;
        for(size_t at=8;at<mapping.size();at+=4)hot.insert(word(mapping,at));
        for(size_t base=0;base<cv.size();base+=52)
            for(size_t at=base+20;at<base+52;at+=2)all.insert(word(cv,at));
        std::set<unsigned> frames={3,8};
        for(unsigned t=0;t<=200;t+=11)frames.insert(t);
        for(unsigned t:{2048,31000,100000})
            for(unsigned dt:{0,127,254})frames.insert(t+dt);
        unsigned i=0,pairs=0,worst=0,outliers=0;
        const auto before=gpu::statistics().heat_draws;
        for(auto tile:all){
            const int x=(59+i%10)*32,y=(108+i/10%8)*32;
            ++i;
            if(!hot.count(tile))continue;
            for(auto tick:frames){
                auto cpu=heat_frame(terrain,tile,tick,x,y,false);
                auto gl=heat_frame(terrain,tile,tick,x,y,true);
                need(cpu.size()==gl.size(),"Frame shape changed");
                for(size_t k=0;k<cpu.size();++k){
                    unsigned d=std::abs(int(cpu[k])-int(gl[k]));
                    worst=std::max(worst,d);
                    if(d>1 && outliers++<5)
                        std::cout<<"tile="<<tile<<" frame="<<tick<<" channel="<<k<<" delta="<<d<<"\n";
                }
                ++pairs;
            }
        }
        const auto draws=gpu::statistics().heat_draws-before;
        gpu::release();
        std::cout<<"Heat tiles="<<hot.size()<<" phases="<<frames.size()<<" pairs="<<pairs
                 <<" GLES="<<draws<<" max_delta="<<worst<<" over_1="<<outliers<<"\n";
        need(pairs==714*30 && draws==pairs && !outliers,"Heat comparison failed");
        return 0;
    } catch(const std::exception& e){std::cerr<<e.what()<<"\n";return 1;}
}
