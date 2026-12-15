// Included by the prepared ui.h inside bwgame after the original GRP decoder.
// CPU decode happens only on a cache miss; all repeated raster work is GLES.
#ifdef STARDROID_HD2_RUNTIME
inline std::vector<uint8_t> classic_pixels169(const grp_t::frame_t& frame) {
    std::vector<uint8_t> pixels(size_t(int(frame.size.x))*int(frame.size.y)*2,0);
    for(int y=0;y<int(frame.size.y);++y){
      const auto offset=frame.line_data_offset.at(y);
      if(offset>=frame.data_container.size())throw std::runtime_error("Classic GRP row exceeds image");
      const uint8_t* p=frame.data_container.data()+offset;const uint8_t* end=frame.data_container.data()+frame.data_container.size();
      for(int x=0;x<int(frame.size.x);){
        if(p==end)throw std::runtime_error("Classic GRP row truncated");
        const uint8_t command=*p++;const unsigned count=command&0x80?command&0x7f:command&0x40?command&0x3f:command;
        if(count>unsigned(int(frame.size.x)-x))throw std::runtime_error("Classic GRP run exceeds row");
        if(command&0x80){x+=count;continue;}
        const bool repeated=command&0x40;
        if(size_t(end-p)<(repeated?1:count))throw std::runtime_error("Classic GRP pixel data truncated");
        const uint8_t value=repeated?*p++:0;
        for(unsigned j=0;j<count;++j,++x){const size_t at=(size_t(y)*int(frame.size.x)+x)*2;pixels[at]=repeated?value:*p++;pixels[at+1]=255;}
      }
    }
    return pixels;
}

inline bool classic_frame169(const grp_t::frame_t& frame,uint8_t* dst,size_t pitch,
        size_t ox,size_t oy,size_t right,size_t bottom,
        stardroid::remastered::live::ClassicDraw169 options) {
    namespace hd=stardroid::remastered::live;
    auto* scene=hd::current_scene;int x,y;
    if(!scene||!scene->classic_position169(dst+oy*pitch+ox,pitch,x,y))return false;
    options.x=x-int(ox);options.y=y-int(oy);options.left=x;options.top=y;
    options.right=options.x+int(right);options.bottom=options.y+int(bottom);
    hd::ClassicBitmap169 image{uint64_t(reinterpret_cast<uintptr_t>(&frame))|1u,int(frame.size.x),int(frame.size.y),nullptr};
    if(scene->classic_has169(image.identity,image.width,image.height))return scene->classic_draw169(image,options);
    if(image.width<=0||image.height<=0||uint64_t(image.width)*image.height>(16u<<20))return false;
    auto pixels=classic_pixels169(frame);
    image.pixels=pixels.data();return scene->classic_draw169(image,options);
}
// Fully unseen terrain must collapse every palette index to one exact index.
// Otherwise old CPU synchronization's invisible hole indices could affect a
// destination reader after fog; custom tables keep the original fallback.
inline bool classic_shadow_fog_supported184(const uint8_t* dark) {
    return dark&&std::all_of(dark+1,dark+256,[=](uint8_t v){return v==dark[0];});
}
// The caller limits this cache to immutable, non-EUD GRPs. Scene epochs change
// with content reloads, preventing a reused frame address from inheriting a mask.
inline bool classic_shadow_frame184(const grp_t::frame_t& frame,int x,int y,
        size_t ox,size_t oy,size_t right,size_t bottom,bool flipped,
        const uint8_t* table,uint64_t epoch) {
    namespace hd=stardroid::remastered::live;
    auto* scene=hd::current_scene;
    if(!scene||!scene->classic_shadow_ready184(epoch))return false;
    hd::ClassicDraw169 o;o.x=x;o.y=y;o.left=x+int(ox);o.top=y+int(oy);
    o.right=x+int(right);o.bottom=y+int(bottom);o.flipped=flipped;
    o.effect=1;o.table=table;o.table_size=256;
    hd::ClassicBitmap169 image{uint64_t(reinterpret_cast<uintptr_t>(&frame))|1u,
                              int(frame.size.x),int(frame.size.y),nullptr};
    if(scene->classic_shadow_has184(image.identity,image.width,image.height))
        return scene->classic_shadow_draw184(image,o);
    if(image.width<=0||image.height<=0||uint64_t(image.width)*image.height>(2u<<20))return false;
    auto pixels=classic_pixels169(frame);image.pixels=pixels.data();
    return scene->classic_shadow_draw184(image,o);
}
#endif
