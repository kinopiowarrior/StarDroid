#include "../native/remastered/terrain.h"
#include <filesystem>
#include <fstream>
#include <iostream>
#include <chrono>
namespace hd=stardroid::remastered::live;
namespace fs=std::filesystem;
static unsigned checks=0;
static void need(bool v,const char* why){++checks;if(!v)throw std::runtime_error(why);}
static void ppm(const fs::path& path,const std::vector<uint8_t>& data,int w,int h){std::ofstream f(path,std::ios::binary);f<<"P6\n"<<w<<' '<<h<<"\n255\n";for(int i=0;i<w*h;++i)f.write(reinterpret_cast<const char*>(data.data()+i*4),3);}
static unsigned u16(const uint8_t* p){return unsigned(p[0])|unsigned(p[1])<<8;}
int main(int argc,char** argv){try{
    need(argc==3,"usage: terrain_ambient127 PACK CAPTURES");const fs::path root=argv[1],out=argv[2];fs::create_directories(out);
    std::array<uint8_t,1024>wpe{};for(unsigned i=0;i<256;++i)wpe[i*4]=wpe[i*4+1]=wpe[i*4+2]=uint8_t(i);
    hd::Palette palette;palette.prepare(wpe.data());hd::DetailPlane details;hd::Terrain terrain;
    constexpr int W=1024,H=512;std::vector<uint8_t> index(W*H),base(W*H*4),rgba(W*H*16);
    uint64_t max_foliage_bytes=0,total_draws=0;double render_ms=0;
    for(unsigned t=0;t<8;++t){
        const std::string name=hd::Terrain::names[t];terrain.select(root.string(),t);need(terrain.foliage_enabled(),"foliage load failed");
        max_foliage_bytes=std::max<uint64_t>(max_foliage_bytes,terrain.foliage_resident_bytes());need(max_foliage_bytes<(14u<<20),"foliage memory budget");
        const auto table=hd::terrain_read((root/"tileset"/(name+".fol")).string(),256u<<10);
        unsigned tile=0,best=0;
        for(size_t at=12;at<table.size();at+=14){float density;std::memcpy(&density,table.data()+at,4);unsigned n=0;for(int b=0;b<10;++b)n+=__builtin_popcount(table[at+4+b]);
            if(density>0&&n>best){best=n;tile=unsigned((at-12)/14);}}
        need(best>0,"missing authored foliage candidates");
        auto render=[&](unsigned frame,int camera=0,bool reject=false){
            std::fill(index.begin(),index.end(),0);std::fill(base.begin(),base.end(),0);need(details.begin(true,index.data(),W,W,H),"detail begin");
            terrain.begin_frame(frame,camera,0,4096);
            for(int y=0;y<H;y+=32)for(int x=-camera%32;x<W;x+=32)need(terrain.draw(tile,false,x,y,32,32,details,palette,wpe.data(),index.data(),W,W,H),"tile draw");
            terrain.draw_foliage([&](int,int){return reject?-1:int(tile);},details,palette,wpe.data(),index.data(),W,W,H);
            details.present(rgba.data(),W*8,base.data(),W*4,W,H);return rgba;
        };
        const auto start=std::chrono::steady_clock::now();const auto a=render(0),b=render(48);render_ms+=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();
        need(terrain.foliage_last_draws()>0,"no foliage drawn");total_draws+=terrain.foliage_last_draws();
        need(terrain.foliage_last_draws()<=256&&terrain.foliage_last_texels()<=(1u<<20),"foliage work budget");
        need(render(48)==b,"paused foliage changed");need(render(0)==a,"rewound foliage changed");
        // Changes in unseen creep cannot alter scenery eligibility; once
        // seen, creep persists in the presentation snapshot until seen clear.
        need(!terrain.observed_creep(3,32,0,false,true),"unknown creep leaked");
        need(terrain.observed_creep(3,32,0,true,true),"visible creep missed");
        need(terrain.observed_creep(3,32,0,false,false),"unseen creep retreat leaked");
        need(!terrain.observed_creep(3,32,0,true,false),"visible creep retreat missed");
        need(!terrain.observed_creep(3,32,1,false,true),"other player's creep snapshot leaked");
        const auto absent=render(0,0,true);need(absent!=a,"authored foliage made no visual difference");need(!terrain.foliage_last_draws(),"creep rejected terrain drew foliage");
        hd::enhanced_effects.store(false);const auto disabled=render(0);need(disabled==render(48),"disabled ambient retained animation");
        hd::enhanced_effects.store(true);need(render(0)==a,"reenabled ambient changed deterministic output");
        ppm(out/(name+"-ambient.ppm"),a,W*2,H*2);ppm(out/(name+"-ground.ppm"),absent,W*2,H*2);
        // A fixed world region has identical decoration pixels after camera
        // movement; tile/background light may vary, so compare foliage alone.
        auto scenery=[&](int camera){std::fill(index.begin(),index.end(),0);details.begin(true,index.data(),W,W,H);terrain.begin_frame(48,camera,0);
            terrain.draw_foliage([&](int,int){return int(tile);},details,palette,wpe.data(),index.data(),W,W,H);details.present(rgba.data(),W*8,base.data(),W*4,W,H);return rgba;};
        const auto left=scenery(0),right=scenery(32);
        for(int y=0;y<H*2;++y)for(int x=128;x<W*2-192;++x)for(int c=0;c<3;++c)need(left[(y*W*2+x+64)*4+c]==right[(y*W*2+x)*4+c],"foliage camera swim");
        std::cout<<"PASS foliage "<<name<<" tile "<<tile<<" draws "<<terrain.foliage_last_draws()<<"\n";
    }
    // Liquid math is presentation-only, deterministic, mask restricted, and
    // works with authored Ashworld heat as well as water. Desert stays still.
    for(unsigned t:{0u,3u,5u}){
        terrain.select(root.string(),t);need(terrain.heat_enabled()==(t==3),"wrong heat tileset");if(t==5){need(!terrain.water_enabled(),"Desert tar animated");continue;}
        const std::string prefix=(root/"hd2/tileset"/hd::Terrain::names[t]).string();const auto map=hd::terrain_read(prefix+".tmsk",128u<<10);
        hd::TerrainFile file,masks;file.open(prefix+".dds.vr4",true);masks.open(prefix+"_mask.dds.grp",false,true);
        unsigned tile=0,maskid=0;bool found=false;
        for(size_t at=8;at<map.size()&&!found;at+=4){const unsigned id=u16(map.data()+at),mi=u16(map.data()+at+2);const auto im=file.decode(id),mask=masks.decode(mi);unsigned bright=0,dry=0;
            for(unsigned p=0;p<4096;++p){bright+=mask.rgba[p*4]>128&&(t!=3||im.rgba[p*4]>100);dry+=mask.rgba[p*4]==0;}
            if(bright>200&&(t==3||dry>100)){tile=id;maskid=mi;found=true;}}
        need(found,"no mixed liquid region");const auto source=file.decode(tile),mask=masks.decode(maskid);
        auto render=[&](unsigned frame){std::fill(index.begin(),index.end(),0);details.begin(true,index.data(),W,W,H);terrain.begin_frame(frame,0,0);
            terrain.draw(tile,false,0,0,32,32,details,palette,wpe.data(),index.data(),W,W,H);details.present(rgba.data(),W*8,base.data(),W*4,W,H);return rgba;};
        const auto a=render(0),b=render(1),c=render(48);need(a!=b&&a!=c,"liquid did not animate at simulation frame cadence");
        need(render(48)==c&&render(0)==a,"liquid pause or replay rewind changed");
        for(int y=0;y<64;++y)for(int x=0;x<64;++x)if(!mask.rgba[(y*64+x)*4])for(int channel=0;channel<3;++channel)
            need(a[(y*W*2+x)*4+channel]==source.rgba[(y*64+x)*4+channel]&&c[(y*W*2+x)*4+channel]==source.rgba[(y*64+x)*4+channel],"liquid escaped mask");
        if(t==3){
            hd::TerrainWater heat;heat.load(root.string(),"ashworld",file.size());std::array<hd::Texel,4096> dark;
            dark.fill(hd::Texel{40,40,40,255,0});const auto* cold=heat.apply(tile,dark.data(),0,0,0,0,W,H,48);
            for(unsigned n=0;n<4096;++n)need(cold[n].r==40&&cold[n].g==40&&cold[n].b==40,"heat affected below-threshold ground");
        }
        ppm(out/(std::string(t==3?"heat":"water")+"-0.ppm"),a,W*2,H*2);ppm(out/(std::string(t==3?"heat":"water")+"-48.ppm"),c,W*2,H*2);
        std::cout<<"PASS liquid "<<hd::Terrain::names[t]<<" tile "<<tile<<" mask "<<maskid<<"\n";
    }
    // Renderer mode release retains last-seen terrain; a discarded timeline
    // clears it explicitly and backward frame time also rejects future memory.
    need(terrain.observed_creep(3,32,0,true,true),"creep snapshot setup");terrain.release();
    need(terrain.observed_creep(3,32,0,false,false),"SD mode release forgot terrain observation");
    terrain.clear_observations();need(!terrain.observed_creep(3,32,0,false,true),"restore retained discarded observation");
    terrain.begin_frame(48,0,0);terrain.observed_creep(3,32,0,true,true);terrain.begin_frame(0,0,0);
    need(!terrain.observed_creep(3,32,0,false,true),"rewind retained future terrain observation");
    // Invalid/new/absent metadata must fall back, never partially load a set.
    const auto bad=out/"bad-pack";fs::create_directories(bad/"tileset");fs::create_directories(bad/"hd2/tileset");
    for(const auto& file:{"tileset/foliage.bin","tileset/badlands.fol","hd2/tileset/foliage.anim"})fs::copy_file(root/file,bad/file,fs::copy_options::overwrite_existing);
    hd::TerrainFoliage foliage;foliage.load(bad.string(),"badlands");need(foliage.enabled(),"valid local foliage copy failed");
    for(unsigned kind:{56u,75u}){
        auto table=hd::terrain_read((root/"tileset/badlands.fol").string(),256u<<10);
        for(size_t at=12;at<table.size();at+=14){const float density=100;std::memcpy(table.data()+at,&density,4);std::fill_n(table.data()+at+4,10,0);table[at+4+kind/8]=uint8_t(0x80u>>(kind%8));}
        {std::ofstream f(bad/"tileset/badlands.fol",std::ios::binary);f.write(reinterpret_cast<const char*>(table.data()),table.size());}
        foliage.load(bad.string(),"badlands");need(foliage.enabled(),"animation fixture load");
        auto render=[&](unsigned frame){std::fill(index.begin(),index.end(),0);details.begin(true,index.data(),W,W,H);
            foliage.draw(frame,0,0,[](int,int){return 1;},details,palette,wpe.data(),index.data(),W,W,H);details.present(rgba.data(),W*8,base.data(),W*4,W,H);return rgba;};
        const auto a=render(0),b=render(48);need(a!=b,kind==56?"plant sway missing":"imported animation missing");
        need(render(48)==b&&render(0)==a,"scenery animation pause/rewind");
        ppm(out/(std::string(kind==56?"wind":"animated-scenery")+"-0.ppm"),a,W*2,H*2);
        ppm(out/(std::string(kind==56?"wind":"animated-scenery")+"-48.ppm"),b,W*2,H*2);
    }
    {std::fstream f(bad/"tileset/badlands.fol",std::ios::binary|std::ios::in|std::ios::out);f.seekp(4);char b=80;f.write(&b,1);}foliage.load(bad.string(),"badlands");need(!foliage.enabled()&&!foliage.resident_bytes(),"invalid catalog admitted");
    fs::copy_file(root/"tileset/badlands.fol",bad/"tileset/badlands.fol",fs::copy_options::overwrite_existing);fs::resize_file(bad/"hd2/tileset/foliage.anim",5000);
    foliage.load(bad.string(),"badlands");need(!foliage.enabled()&&!foliage.resident_bytes(),"truncated atlas admitted");fs::remove_all(bad);
    std::cout<<"{\"passed\":true,\"checks\":"<<checks<<",\"maxFoliageBytes\":"<<max_foliage_bytes<<",\"foliageDraws\":"<<total_draws<<",\"sixteenRenderMilliseconds\":"<<render_ms<<"}\n";
}catch(const std::exception&e){std::cerr<<e.what()<<'\n';return 1;}}
