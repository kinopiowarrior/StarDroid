#ifndef STARDROID_ASYNC_FIXTURE159_H
#define STARDROID_ASYNC_FIXTURE159_H
#include "../native/remastered/runtime.h"
#include <filesystem>
#include <fstream>
#include <cstring>
namespace async_fixture159 {
namespace hd=stardroid::remastered::live;
inline std::vector<uint8_t> animation(unsigned frames,unsigned color=0x7bef,bool bad=false) {
    // Authored 16x8 BC1 layers with alternating 8x8 crops. No game artwork.
    constexpr unsigned layers=7,w=16,h=8;
    const size_t frame_table=0x158+layers*12,first=frame_table+frames*16,dds=128+w*h/2;
    std::vector<uint8_t> v(first+dds*layers);
    auto u16=[&](size_t p,unsigned n){v[p]=uint8_t(n);v[p+1]=uint8_t(n>>8);};
    auto u32=[&](size_t p,uint32_t n){for(unsigned c=0;c<4;++c)v[p+c]=uint8_t(n>>(c*8));};
    u32(0,0x4d494e41);v[4]=2;v[5]=2;u16(8,layers);u16(10,1);
    const char* names[]={"diffuse","bright","normal","specular","ao_depth","emissive","teamcolor"};
    for(unsigned i=0;i<layers;++i)std::memcpy(v.data()+12+i*32,names[i],std::strlen(names[i]));
    u16(0x14c,frames);u16(0x14e,0xffff);u16(0x150,w*2);u16(0x152,h*2);u32(0x154,frame_table);
    for(unsigned f=0;f<frames;++f){const size_t at=frame_table+f*16;
        u16(at,(f%2)*8);u16(at+4,4+(f%3));u16(at+6,2);u16(at+8,16);u16(at+10,16);}
    // Last frame is a legal intentionally empty frame.
    u16(frame_table+(frames-1)*16+8,0);u16(frame_table+(frames-1)*16+10,0);
    for(unsigned l=0;l<layers;++l){const size_t d=0x158+l*12,b=first+l*dds;
        u32(d,b);u32(d+4,dds);u16(d+8,w);u16(d+10,h);
        u32(b,0x20534444);u32(b+4,124);u32(b+12,h);u32(b+16,w);u32(b+76,32);u32(b+80,4);u32(b+84,bad&&l==0?0:0x31545844);
        for(size_t p=b+128;p<b+dds;p+=8){u16(p,l==0?color:l==1?0xffff:l==2?0x8410:l==3?0x0821:l==4?0x7fe0:l==5?0x1021:0x52aa);u16(p+2,0);u32(p+4,(p/8)%2?0x50505050:0x11111111);}
    }
    return v;
}
inline void generation(const std::filesystem::path& path,unsigned color=0x7bef,bool bad=false,bool material=true) {
    std::filesystem::create_directories(path);
    for(unsigned id:{0u,5u}){auto data=animation(hd::bodies[id].frames,color,bad);
        if(!material)std::fill(data.begin()+0x158+12,data.begin()+0x158+24,0); // legal absent bright layer
        std::ofstream out(path/hd::bodies[id].filename,std::ios::binary);out.write(reinterpret_cast<const char*>(data.data()),data.size());}
}
inline bool equal(const hd::Sprite& a,const hd::Sprite& b){
    if(a.atlas.size()!=b.atlas.size()||a.material.size()!=b.material.size()||a.poses.size()!=b.poses.size())return false;
    if((!a.atlas.empty()&&std::memcmp(a.atlas.data(),b.atlas.data(),a.atlas.size()*sizeof(hd::Texel)))||
       (!a.material.empty()&&std::memcmp(a.material.data(),b.material.data(),a.material.size()*sizeof(hd::MaterialTexel))))return false;
    for(size_t i=0;i<a.poses.size();++i){const auto& x=a.poses[i];const auto& y=b.poses[i];
        if(x.left!=y.left||x.top!=y.top||x.width!=y.width||x.height!=y.height||x.stride!=y.stride)return false;}
    return a.material_error==b.material_error;
}
}
#endif
