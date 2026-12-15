#ifndef STARDROID_CLASSIC_GPU169_H
#define STARDROID_CLASSIC_GPU169_H
#include <array>
#include <cstddef>
#include <cstdint>

namespace stardroid { namespace remastered { namespace live {
// Indices stay integer-valued until the final WPE lookup. Palette zero can be
// an opaque GRP pixel; coverage therefore has its own byte, never a color key.
struct ClassicBitmap169 {
    uint64_t identity=0;
    int width=0,height=0;
    const uint8_t* pixels=nullptr; // interleaved index, coverage (RG8UI)
};
struct ClassicDraw169 {
    int x=0,y=0,left=0,top=0,right=0,bottom=0;
    bool flipped=false,zero_transparent=false;
    // 0 normal remap; 1 destination lookup (shadow/bright); 2 alpha table;
    // 3 alpha then cloak selector; 4 copied-background cloak shimmer.
    int effect=0,threshold=0,phase=0,cloak_threshold=9;
    std::array<uint32_t,256> remap{};
    const uint8_t* table=nullptr;
    size_t table_size=0;
    const uint8_t* selector=nullptr;
    ClassicDraw169(){for(unsigned i=0;i<256;++i)remap[i]=i;}
};
}}}
#endif
