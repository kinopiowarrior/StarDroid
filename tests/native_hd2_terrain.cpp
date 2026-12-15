#include "../native/remastered/terrain.h"
#include <fstream>
#include <iostream>
#include <filesystem>

namespace hd = stardroid::remastered::live;
using stardroid::remastered::FormatError;
static uint64_t checks = 0;
static void check(bool value) { ++checks; if (!value) throw std::runtime_error("terrain check failed: " + std::to_string(checks)); }
static void ppm(const std::string& path, const std::vector<uint8_t>& rgba, size_t w, size_t h) {
    std::ofstream out(path, std::ios::binary); out << "P6\n" << w << ' ' << h << "\n255\n";
    for (size_t i=0; i<w*h; ++i) out.write(reinterpret_cast<const char*>(rgba.data()+i*4),3);
}
int main(int argc, char** argv) {
    try {
        if (argc != 3) throw std::runtime_error("usage: terrain ROOT OUTPUT_DIRECTORY");
        const std::string root = argv[1], output = argv[2];
        // Retain one real DDS payload but vary its enclosing metadata. Every
        // invalid file must fail before it can enter the draw cache.
        std::vector<uint8_t> valid(2196);
        { std::ifstream in(root+"/hd2/tileset/badlands.dds.vr4",std::ios::binary);
          in.read(reinterpret_cast<char*>(valid.data()),valid.size()); check(bool(in)); }
        auto put32=[](std::vector<uint8_t>& b,size_t at,uint32_t value) { for(unsigned i=0;i<4;++i)b[at+i]=uint8_t(value>>(i*8)); };
        put32(valid,0,uint32_t(valid.size())); valid[4]=1; valid[5]=0;
        auto attempt=[&](const std::vector<uint8_t>& bytes,bool expected) {
            const auto path=output+"/malformed-test.vr4";
            {std::ofstream out(path,std::ios::binary);out.write(reinterpret_cast<const char*>(bytes.data()),bytes.size());}
            bool accepted=false;
            try { hd::TerrainFile f; f.open(path,true); f.decode(0); accepted=true; } catch(const FormatError&) {}
            check(accepted==expected);
        };
        attempt(valid,true);
        for(unsigned mode=0;mode<9;++mode) {
            auto bad=valid;
            switch(mode) {
            case 0: bad.resize(7);break;
            case 1: bad[4]=0;break;
            case 2: bad[6]=4;break;
            case 3: bad[12]=32;break;
            case 4: put32(bad,16,8193);break;
            case 5: bad.pop_back();break;
            case 6: bad.push_back(0);put32(bad,0,uint32_t(bad.size()));break;
            case 7: bad[20+84+3]='7';break;
            case 8: put32(bad,20+16,128);break;
            }
            attempt(bad,false);
        }
        uint64_t decoded = 0, pixels = 0, max_resident = 0;
        std::array<uint8_t,1024> wpe{};
        for (unsigned i=0;i<256;++i) { wpe[i*4]=wpe[i*4+1]=wpe[i*4+2]=uint8_t(i); wpe[i*4+3]=255; }
        hd::Palette palette; palette.prepare(wpe.data());
        hd::Terrain terrain;
        std::vector<uint8_t> indexed(32*32), classic(32*32*4), rendered(64*64*4);
        for (size_t t=0;t<8;++t) {
            hd::TerrainFile tiles,creep;
            const auto base = root + "/hd2/tileset/" + hd::Terrain::names[t];
            tiles.open(base + ".dds.vr4",true); creep.open(base + ".dds.grp",false);
            check(tiles.size() > 1000); check(creep.size()==37);
            terrain.select(root,t); check(terrain.tile_count()==tiles.size()); check(terrain.resident_bytes()==0);
            // A fully hidden overlay must not decode any tile/creep or change
            // the already rendered Classic underlay.
            {hd::DetailPlane hidden;std::fill(indexed.begin(),indexed.end(),99);
             check(hidden.begin(true,indexed.data(),32,32,32,0));
             check(!terrain.draw(0,false,0,0,32,32,hidden,palette,wpe.data(),indexed.data(),32,32,32));
             check(!terrain.draw(0,true,0,0,32,32,hidden,palette,wpe.data(),indexed.data(),32,32,32));
             check(terrain.resident_bytes()==0);check(std::all_of(indexed.begin(),indexed.end(),[](uint8_t v){return v==99;}));}
            std::vector<uint8_t> sheet(512*512*4,0);
            for (size_t id=0;id<tiles.size();++id) {
                const auto image = tiles.decode(id);
                check(image.width==64 && image.height==64 && image.rgba.size()==64*64*4);
                ++decoded; pixels += 64*64;
                hd::DetailPlane details;
                std::fill(indexed.begin(),indexed.end(),0); std::fill(classic.begin(),classic.end(),0);
                check(details.begin(true,indexed.data(),32,32,32));
                check(terrain.draw(id,false,0,0,32,32,details,palette,wpe.data(),indexed.data(),32,32,32));
                max_resident=std::max<uint64_t>(max_resident,terrain.resident_bytes());
                check(terrain.resident_bytes() <= (24u<<20));
                // Compare every output texel for a spread of tiles in each set.
                if (id % 89 == 0 || id < 64) {
                    details.present(rendered.data(),64*4,classic.data(),32*4,32,32);
                    for(size_t p=0;p<64*64;++p) {
                        for (size_t c=0;c<3;++c) check(rendered[p*4+c]==(image.rgba[p*4+3] ? image.rgba[p*4+c] : 0));
                    }
                }
                if (id>=512 && id<576) {
                    details.present(rendered.data(),64*4,classic.data(),32*4,32,32);
                    const size_t x=(id-512)%8*64,y=(id-512)/8*64;
                    for(size_t row=0;row<64;++row) std::memcpy(sheet.data()+((y+row)*512+x)*4,rendered.data()+row*64*4,64*4);
                }
            }
            for(size_t id=0;id<creep.size();++id) {
                const auto image=creep.decode(id); check(image.width<=64 && image.height<=64);
                ++decoded; pixels+=image.width*image.height;
                hd::DetailPlane details; std::fill(indexed.begin(),indexed.end(),99);
                check(details.begin(true,indexed.data(),32,32,32));
                check(terrain.draw(id,true,-3,-5,32,32,details,palette,wpe.data(),indexed.data(),32,32,32));
            }
            bool rejected=false; try { tiles.decode(tiles.size()); } catch(const FormatError&) {rejected=true;} check(rejected);
            ppm(output+"/"+hd::Terrain::names[t]+".ppm",sheet,512,512);
        }
        // Fog is applied after the HD terrain, and classic foreground writes
        // retire exactly their covered samples even if the palette value matches.
        terrain.select(root,0); hd::DetailPlane plane;
        std::fill(indexed.begin(),indexed.end(),0); std::fill(classic.begin(),classic.end(),0);
        check(plane.begin(true,indexed.data(),32,32,32));
        check(terrain.draw(500,false,0,0,32,32,plane,palette,wpe.data(),indexed.data(),32,32,32));
        plane.present(rendered.data(),256,classic.data(),128,32,32); const auto before=rendered;
        plane.fog(10,10,15); plane.fog(11,10,0); plane.retire(indexed.data()+10*32+12);
        plane.present(rendered.data(),256,classic.data(),128,32,32);
        for(int y=20;y<22;++y) for(int x=20;x<22;++x) for(int c=0;c<3;++c)
            check(rendered[(y*64+x)*4+c]==uint8_t((unsigned(before[(y*64+x)*4+c])*15+15)/31));
        for(int y=20;y<22;++y) for(int x=22;x<26;++x) for(int c=0;c<3;++c) check(rendered[(y*64+x)*4+c]==0);
        check(terrain.resident_bytes()>0); terrain.select(root+"/missing",0); check(!terrain.tile_count() && !terrain.resident_bytes());
        check(!terrain.draw(0,false,0,0,32,32,plane,palette,wpe.data(),indexed.data(),32,32,32));
        // The same water tile animates without touching land outside its mask.
        terrain.select(root,0);check(terrain.water_enabled());
        auto water_frame=[&](unsigned time){
            std::fill(indexed.begin(),indexed.end(),0);std::fill(classic.begin(),classic.end(),0);
            check(plane.begin(true,indexed.data(),32,32,32));terrain.begin_frame(time,0,0);
            check(terrain.draw(1816,false,0,0,32,32,plane,palette,wpe.data(),indexed.data(),32,32,32));
            plane.present(rendered.data(),256,classic.data(),128,32,32);return rendered;
        };
        const auto wave0=water_frame(0),wave1=water_frame(48);check(wave0!=wave1);
        check(water_frame(48)==wave1);check(water_frame(0)==wave0);
        ppm(output+"/water-0.ppm",wave0,64,64);ppm(output+"/water-48.ppm",wave1,64,64);
        hd::TerrainFile water_source;water_source.open(root+"/hd2/tileset/badlands.dds.vr4",true);const auto source=water_source.decode(1816);
        hd::TerrainFile water_mask;water_mask.open(root+"/hd2/tileset/badlands_mask.dds.grp",false,true);const auto mask=water_mask.decode(1);
        size_t animated=0,dry=0;
        for(size_t p=0;p<4096;++p){
            if(wave0[p*4]!=wave1[p*4]||wave0[p*4+1]!=wave1[p*4+1]||wave0[p*4+2]!=wave1[p*4+2])++animated;
            if(!mask.rgba[p*4]){++dry;for(size_t c=0;c<3;++c)check(wave0[p*4+c]==source.rgba[p*4+c]&&wave1[p*4+c]==source.rgba[p*4+c]);}
        }
        check(animated>10);check(dry>0);
        // Real imported star layers scroll, stay behind opaque platform tiles,
        // and remain subject to the same later fog/foreground plane operations.
        terrain.select(root,1);check(terrain.stars_enabled());
        std::vector<uint8_t> star_index(128*128),star_classic(128*128*4),star_out(256*256*4);
        auto star_frame=[&](int camera){
            std::fill(star_index.begin(),star_index.end(),0);hd::DetailPlane stars;
            check(stars.begin(true,star_index.data(),128,128,128));terrain.begin_frame(0,camera,camera/2);
            terrain.draw_stars(stars,palette,wpe.data(),star_index.data(),128,128,128);
            check(terrain.draw(1,false,0,0,32,32,stars,palette,wpe.data(),star_index.data(),128,128,128));
            stars.present(star_out.data(),256*4,star_classic.data(),128*4,128,128);return star_out;
        };
        const auto stars0=star_frame(0),stars1=star_frame(50);check(stars0!=stars1);
        check(star_frame(50)==stars1);check(star_frame(0)==stars0);
        ppm(output+"/stars-0.ppm",stars0,256,256);ppm(output+"/stars-50.ppm",stars1,256,256);
        hd::TerrainFile platform;platform.open(root+"/hd2/tileset/platform.dds.vr4",true);const auto opaque=platform.decode(1);
        for(size_t y=0;y<64;++y)for(size_t x=0;x<64;++x)for(size_t c=0;c<3;++c){
            check(stars0[(y*256+x)*4+c]==opaque.rgba[(y*64+x)*4+c]);
            check(stars1[(y*256+x)*4+c]==opaque.rgba[(y*64+x)*4+c]);
        }
        std::cout << "{\"passed\":true,\"checks\":" << checks << ",\"tilesets\":8,\"decodedFrames\":" << decoded << ",\"decodedPixels\":" << pixels << ",\"maxResidentBytes\":" << max_resident << "}\n";
    } catch(const std::exception& e) { std::cerr<<e.what()<<'\n'; return 1; }
}
