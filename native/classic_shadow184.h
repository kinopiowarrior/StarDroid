// Included in gpu_renderer.cpp's private namespace. Only immutable GRP masks
// enter this bounded cache; the caller changes epoch when assets are replaced.
struct ClassicShadow184 {
  struct Mask { GLuint texture=0;int width=0,height=0;size_t bytes=0;std::list<uint64_t>::iterator recent; };
  GLuint shader=0,table=0;
  uint64_t epoch=0;
  size_t bytes=0;
  bool unavailable=false,tableReady=false;
  std::array<uint8_t,256> tableBytes{};
  std::unordered_map<uint64_t,Mask> masks;
  std::list<uint64_t> order;
  static constexpr size_t budget=4u<<20;
  void clearMasks(bool context) {
    if(context)for(auto& pair:masks)glDeleteTextures(1,&pair.second.texture);
    masks.clear();order.clear();bytes=0;
  }
  void destroy(bool context) {
    clearMasks(context);
    if(context){if(shader){locations.erase(shader);glDeleteProgram(shader);}if(table)glDeleteTextures(1,&table);}
    shader=table=0;epoch=0;unavailable=tableReady=false;
  }
  bool has(uint64_t key,int w,int h) const {
    auto i=masks.find(key);return i!=masks.end()&&i->second.width==w&&i->second.height==h;
  }
  void prepare(uint64_t nextEpoch) {
    if(epoch!=nextEpoch){clearMasks(true);epoch=nextEpoch;}
    if(shader)return;
    const std::string source=std::string(R"GLSL(#version 300 es
precision highp float;precision highp int;
uniform sampler2D background;uniform sampler2D coverage;uniform sampler2D palette;
uniform highp usampler2D indices;uniform highp usampler2D nearest;uniform highp usampler2D diffuseTex;uniform highp usampler2D dark;
uniform int density;uniform vec2 sourceOrigin;uniform ivec2 sourceSize;uniform bool flipped;
)GLSL" STARDROID_WORLD_OUTPUTS204(3) R"GLSL(
)GLSL")+exact_index_shader184+R"GLSL(
void main(){glow204=vec4(0.,0.,0.,1.);ivec2 q=ivec2(gl_FragCoord.xy)/density;ivec2 s=q-ivec2(sourceOrigin);if(flipped)s.x=sourceSize.x-1-s.x;
 if(texelFetch(diffuseTex,s,0).g==0u)discard;
 bool has,exact;uint i=destinationIndex184(q,true,has,exact);uint k=texelFetch(dark,ivec2(int(i),0),0).r;
 color=vec4(texelFetch(palette,ivec2(int(k),0),0).rgb,1.);owned=vec4(128./255.,float(k)/255.,0.,1.);}
)GLSL";
    shader=program(source.c_str());
    for(auto p:{std::pair<Uniform,int>{Uniform::background,0},{Uniform::coverage,1},{Uniform::palette,2},{Uniform::indices,3},{Uniform::nearest,4},{Uniform::diffuseTex,5},{Uniform::dark,6}})
      glUniform1i(uniform(shader,p.first),p.second);
    table=texture(GL_R8UI,256,1,GL_RED_INTEGER,GL_UNSIGNED_BYTE);check("Classic shadow initialization184");
  }
  GLuint upload(const ClassicBitmap169& image,const ClassicDraw169& options,Statistics& counts) {
    if(!tableReady||std::memcmp(tableBytes.data(),options.table,256)){
      glBindTexture(GL_TEXTURE_2D,table);glTexSubImage2D(GL_TEXTURE_2D,0,0,0,256,1,GL_RED_INTEGER,GL_UNSIGNED_BYTE,options.table);
      check("Classic shadow remap184");std::memcpy(tableBytes.data(),options.table,256);tableReady=true;++counts.uploads;counts.uploaded_bytes+=256;
    }
    auto found=masks.find(image.identity);
    if(found!=masks.end()&&found->second.width==image.width&&found->second.height==image.height){
      order.splice(order.begin(),order,found->second.recent);return found->second.texture;
    }
    if(!image.pixels)return 0;
    if(found!=masks.end()){bytes-=found->second.bytes;glDeleteTextures(1,&found->second.texture);order.erase(found->second.recent);masks.erase(found);}
    const size_t size=size_t(image.width)*image.height*2;
    while(!order.empty()&&(bytes+size>budget||masks.size()>=1024)){
      auto old=masks.find(order.back());bytes-=old->second.bytes;glDeleteTextures(1,&old->second.texture);masks.erase(old);order.pop_back();
    }
    GLuint tex=texture(GL_RG8UI,image.width,image.height,GL_RG_INTEGER,GL_UNSIGNED_BYTE,image.pixels);
    try{
      check("Classic shadow mask184");order.push_front(image.identity);
      try{masks.emplace(image.identity,Mask{tex,image.width,image.height,size,order.begin()});}catch(...){order.pop_front();throw;}
    }catch(...){glDeleteTextures(1,&tex);throw;}
    bytes+=size;++counts.uploads;counts.uploaded_bytes+=size;return tex;
  }
  size_t memory() const {return bytes+(table?256:0);}
};
