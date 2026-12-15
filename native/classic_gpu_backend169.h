// Included inside gpu_renderer.cpp's private namespace after GL helpers.
// All resources belong to its render thread/context; no GL work on CPU mode.
class ClassicGpu169 {
  struct Entry {GLuint texture=0;int w=0,h=0,x=0,y=0;bool owned=false;size_t bytes=0;std::list<uint64_t>::iterator recent;};
  struct Atlas {GLuint texture=0;int x=0,y=0,row=0;};
  struct Program {
    GLuint id=0; GLint rect=-1,target=-1,source=-1,flipped=-1,effect=-1,remap=-1,
      rows=-1,threshold=-1,phase=-1,zero=-1,origin=-1,limit=-1;
  } sprite,fetchSprite210,patch,resolve,fog,batch;
  GLuint quadVao=0,batchVao=0,batchBuffer=0,batchTexture=0;
  std::vector<float> vertices;
  std::array<uint32_t,256> batchRemap{};bool batchZero=false;
  std::vector<Atlas> atlases;
  GLuint framebuffer=0,indices=0,background=0,table=0,selector=0,grid=0;
  int width=0,height=0;uint64_t epoch=0;bool active=false,changed=false;
  std::unordered_map<uint64_t,Entry> cache;
  std::list<uint64_t> order;
  size_t bytes=0;
  std::vector<uint8_t> readback, fogBytes198;
  std::array<uint8_t, 8192> darkBytes198{};
  int fogWidth198 = 0, fogHeight198 = 0;
  bool darkValid198 = false;
  std::array<uint8_t,256> effectRow210{};
  bool effectRowValid210=false;
  static constexpr size_t budget=32u<<20;
  static constexpr const char* head=R"GLSL(#version 300 es
precision highp float;precision highp int;
)GLSL";
  static Program make(const std::string& body,const char* vertexCode=vertex,bool fetch=false) {
    std::string source=std::string(head)+body;
    if (fetch) source=fetch_source210(std::move(source));
    Program p;p.id=program(source.c_str(),vertexCode);
    p.rect=glGetUniformLocation(p.id,"rect");p.target=glGetUniformLocation(p.id,"target");
    p.source=glGetUniformLocation(p.id,"source");p.flipped=glGetUniformLocation(p.id,"flipped");
    p.effect=glGetUniformLocation(p.id,"effect");p.remap=glGetUniformLocation(p.id,"remap[0]");
    p.rows=glGetUniformLocation(p.id,"rows");p.threshold=glGetUniformLocation(p.id,"threshold");
    p.phase=glGetUniformLocation(p.id,"phase");p.zero=glGetUniformLocation(p.id,"zeroTransparent");
    p.origin=glGetUniformLocation(p.id,"origin");p.limit=glGetUniformLocation(p.id,"limit");
    glUseProgram(p.id);
    for(const auto& item:std::array<std::pair<const char*,int>,5>{{{"inputTex",0},{"backgroundTex",1},{"tableTex",2},{"selectorTex",3},{"paletteTex",4}}})
      glUniform1i(glGetUniformLocation(p.id,item.first),item.second);
    return p;
  }
  void init() {
    if(sprite.id)return;
    const std::string spriteSource=R"GLSL(
uniform highp usampler2D inputTex,backgroundTex,tableTex,selectorTex;
uniform ivec4 source,limit;uniform ivec4 origin;uniform bool flipped,zeroTransparent;
uniform int effect,rows,threshold,phase;uniform uvec4 remap[64];
#ifdef FETCH_DESTINATION210
layout(location=0)inout highp uint outputIndex;
#define CURRENT_INDEX210 outputIndex
#else
layout(location=0)out highp uint outputIndex;
#define CURRENT_INDEX210 texelFetch(backgroundTex,dst,0).r
#endif
uint mapped(uint x){return remap[int(x)/4][int(x)%4];}
uint alphaIndex(uint x,uint old){uint row=(x+255u)&255u;return row>=uint(rows)?0u:texelFetch(tableTex,ivec2(int(old),int(row)),0).r;}
void main(){ivec2 dst=ivec2(gl_FragCoord.xy);ivec2 p=dst-source.xy;if(flipped)p.x=source.z-1-p.x;
uvec2 sampleValue=texelFetch(inputTex,p+origin.xy,0).rg;if(sampleValue.g==0u||(zeroTransparent&&sampleValue.r==0u))discard;
uint raw=sampleValue.r,value=mapped(raw);
if(effect!=0){uint old=CURRENT_INDEX210;
 if(effect==1)value=texelFetch(tableTex,ivec2(int(old),0),0).r;
 else if(effect==2)value=alphaIndex(value,old);
 else if(effect==3){value=alphaIndex(value,old);if(int(texelFetch(selectorTex,ivec2(int(raw),0),0).r)>threshold)value=mapped(raw);}
 else if(effect==4){int offset=int(texelFetch(selectorTex,ivec2(int(raw),0),0).r);
 if(offset<threshold)value=texelFetch(backgroundTex,ivec2(min(dst.x+offset,limit.z-1),dst.y),0).r;}}
outputIndex=value;}
)GLSL";
    sprite=make(spriteSource);
    if (supports_framebuffer_fetch210()) {
      try { fetchSprite210=make(spriteSource,vertex,true); }
      catch (const Error&) { fetchSprite210={}; }
    }
    const char* batchVertex=R"GLSL(#version 300 es
precision highp float;layout(location=0)in vec4 vertexData;uniform vec2 target;out vec2 sourcePixel;
void main(){sourcePixel=vertexData.zw;gl_Position=vec4(vertexData.xy/target*2.-1.,0.,1.);}
)GLSL";
    batch=make(R"GLSL(
uniform highp usampler2D inputTex;uniform uvec4 remap[64];uniform bool zeroTransparent;
in vec2 sourcePixel;layout(location=0)out highp uint outputIndex;
void main(){uvec2 sampleValue=texelFetch(inputTex,ivec2(floor(sourcePixel)),0).rg;
if(sampleValue.g==0u||(zeroTransparent&&sampleValue.r==0u))discard;
uint x=sampleValue.r;outputIndex=remap[int(x)/4][int(x)%4];}
)GLSL",batchVertex);
    patch=make(R"GLSL(
uniform highp usampler2D inputTex,backgroundTex;layout(location=0)out highp uint outputIndex;
void main(){ivec2 p=ivec2(gl_FragCoord.xy);if(texelFetch(backgroundTex,p,0).r==0u)discard;outputIndex=texelFetch(inputTex,p,0).r;}
)GLSL");
    resolve=make(R"GLSL(
uniform highp usampler2D inputTex;uniform sampler2D paletteTex;layout(location=0)out vec4 color;
void main(){uint value=texelFetch(inputTex,ivec2(gl_FragCoord.xy),0).r;color=vec4(texelFetch(paletteTex,ivec2(int(value),0),0).rgb,1.);}
)GLSL");
    fog=make(R"GLSL(
uniform highp usampler2D inputTex,backgroundTex,tableTex;uniform ivec4 origin;uniform ivec4 source;
layout(location=0)out highp uint outputIndex;
int floor32(int n){return n>=0?n/32:-((-n+31)/32);}
void main(){ivec2 p=ivec2(gl_FragCoord.xy);uint value=texelFetch(backgroundTex,p,0).r;
ivec2 m=p+origin.xy-16;ivec2 t=ivec2(floor32(m.x),floor32(m.y)),f=m-t*32;
ivec2 g=clamp(t-origin.zw,ivec2(0),source.xy-2);
uint a=texelFetch(inputTex,g,0).r*uint(32-f.x)+texelFetch(inputTex,g+ivec2(1,0),0).r*uint(f.x);
uint b=texelFetch(inputTex,g+ivec2(0,1),0).r*uint(32-f.x)+texelFetch(inputTex,g+ivec2(1,1),0).r*uint(f.x);
uint light=(a*uint(32-f.y)+b*uint(f.y))>>10u;
outputIndex=light>=31u?value:texelFetch(tableTex,ivec2(int(value),int(light)),0).r;}
)GLSL");
    glGenFramebuffers(1,&framebuffer);
    glGenVertexArrays(1,&quadVao);glGenVertexArrays(1,&batchVao);glGenBuffers(1,&batchBuffer);
    glBindVertexArray(batchVao);glBindBuffer(GL_ARRAY_BUFFER,batchBuffer);glEnableVertexAttribArray(0);
    glVertexAttribPointer(0,4,GL_FLOAT,GL_FALSE,4*sizeof(float),nullptr);glBindBuffer(GL_ARRAY_BUFFER,0);
    table=texture(GL_R8UI,256,256,GL_RED_INTEGER,GL_UNSIGNED_BYTE);
    selector=texture(GL_R8UI,256,1,GL_RED_INTEGER,GL_UNSIGNED_BYTE);
    grid=texture(GL_R8UI,256,256,GL_RED_INTEGER,GL_UNSIGNED_BYTE);
    check("Classic integer programs169");
  }
  void bind(GLuint id,int unit){glActiveTexture(GL_TEXTURE0+unit);glBindTexture(GL_TEXTURE_2D,id);}
  void target() {
    glBindFramebuffer(GL_FRAMEBUFFER,framebuffer);glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,indices,0);
    const GLenum one=GL_COLOR_ATTACHMENT0;glDrawBuffers(1,&one);glViewport(0,0,width,height);
    glDisable(GL_BLEND);glDisable(GL_SCISSOR_TEST);glDisable(GL_DEPTH_TEST);glDisable(GL_CULL_FACE);
  }
  void quad(Program& p,int l,int t,int r,int b,Statistics& count) {
    glBindVertexArray(quadVao);
    glUseProgram(p.id);glUniform4f(p.rect,float(l),float(t),float(r),float(b));glUniform2f(p.target,float(width),float(height));
    glDrawArrays(GL_TRIANGLE_FAN,0,4);++count.draws;
  }
  void copy(int l,int t,int r,int b,Statistics& count){
    submit(count);
    target();glReadBuffer(GL_COLOR_ATTACHMENT0);bind(background,1);
    glCopyTexSubImage2D(GL_TEXTURE_2D,0,l,t,l,t,r-l,b-t);++count.copies;count.copied_pixels+=uint64_t(r-l)*(b-t);
  }
  void submit(Statistics& count){
    if(vertices.empty())return;target();bind(batchTexture,0);glBindVertexArray(batchVao);glBindBuffer(GL_ARRAY_BUFFER,batchBuffer);
    glBufferData(GL_ARRAY_BUFFER,vertices.size()*sizeof(float),vertices.data(),GL_STREAM_DRAW);glUseProgram(batch.id);
    glUniform2f(batch.target,float(width),float(height));glUniform1i(batch.zero,batchZero);glUniform4uiv(batch.remap,64,batchRemap.data());
    glDrawArrays(GL_TRIANGLES,0,GLsizei(vertices.size()/4));++count.draws;++count.classic_batches;
    count.uploaded_bytes+=vertices.size()*sizeof(float);++count.uploads;vertices.clear();glBindBuffer(GL_ARRAY_BUFFER,0);
  }
  void clearCache(){
    for(auto& pair:cache)if(pair.second.owned)glDeleteTextures(1,&pair.second.texture);
    for(auto& a:atlases)glDeleteTextures(1,&a.texture);
    cache.clear();order.clear();atlases.clear();vertices.clear();bytes=0;
  }
public:
  void frame(){active=false;changed=false;vertices.clear();}
  bool enabled()const{return active;}
  bool enable(int w,int h,uint64_t revision,bool mutableAssets,Statistics& count){
    init();
    if(epoch!=revision||mutableAssets){clearCache();epoch=revision;}
    if(width!=w||height!=h){
      glDeleteTextures(1,&indices);glDeleteTextures(1,&background);indices=background=0;
      width=w;height=h;indices=texture(GL_R8UI,w,h,GL_RED_INTEGER,GL_UNSIGNED_BYTE);
      background=texture(GL_R8UI,w,h,GL_RED_INTEGER,GL_UNSIGNED_BYTE);
    }
    target();if(glCheckFramebufferStatus(GL_FRAMEBUFFER)!=GL_FRAMEBUFFER_COMPLETE)throw Error("Classic GPU integer target unavailable");
    GLuint zero[4]={};glClearBufferuiv(GL_COLOR,0,zero);active=true;changed=true;
    check("Classic integer target169");return true;
  }
  bool has(uint64_t id,int w,int h)const{auto found=cache.find(id);return found!=cache.end()&&found->second.w==w&&found->second.h==h;}
  void patchCpu(GLuint cpu,GLuint dirty,int l,int t,int r,int b,Statistics& count){
    submit(count);
    target();bind(cpu,0);bind(dirty,1);quad(patch,l,t,r,b,count);changed=true;
  }
  bool draw(const ClassicBitmap169& image,const ClassicDraw169& o,Statistics& count){
    if(!active||!image.identity||image.width<=0||image.height<=0||image.width>4096||image.height>4096||
       uint64_t(image.width)*image.height*2>budget||o.effect<0||o.effect>4)return false;
    const int l=std::max(0,o.left),t=std::max(0,o.top),r=std::min(width,o.right),b=std::min(height,o.bottom);
    if(l>=r||t>=b)return true;
    if(l<o.x||t<o.y||r>int64_t(o.x)+image.width||b>int64_t(o.y)+image.height)return false;
    if(o.effect&&o.effect!=4&&(!o.table||!o.table_size||o.table_size>65536||o.table_size%256))return false;
    if((o.effect==3||o.effect==4)&&!o.selector)return false;
    auto found=cache.find(image.identity);
    if(found!=cache.end()&&(found->second.w!=image.width||found->second.h!=image.height)){
      submit(count);if(found->second.owned){bytes-=found->second.bytes;glDeleteTextures(1,&found->second.texture);}
      order.erase(found->second.recent);cache.erase(found);found=cache.end();
    }
    if(found==cache.end()){
      if(!image.pixels)return false;
      const size_t cost=size_t(image.width)*image.height*2;
      if(cache.size()>=8192){submit(count);clearCache();}
      glPixelStorei(GL_UNPACK_ALIGNMENT,1);glPixelStorei(GL_UNPACK_ROW_LENGTH,0);
      Entry e;e.w=image.width;e.h=image.height;e.bytes=cost;
      if(e.w<=2048&&e.h<=2048){
        Atlas* selected=nullptr;
        for(auto& a:atlases){if(a.x+e.w>2048){a.y+=a.row;a.x=0;a.row=0;}if(a.y+e.h<=2048){selected=&a;break;}}
        if(!selected){
          if(bytes+(8u<<20)>budget){submit(count);clearCache();}
          Atlas a;a.texture=texture(GL_RG8UI,2048,2048,GL_RG_INTEGER,GL_UNSIGNED_BYTE);atlases.push_back(a);bytes+=8u<<20;selected=&atlases.back();
        }
        e.texture=selected->texture;e.x=selected->x;e.y=selected->y;selected->x+=e.w;selected->row=std::max(selected->row,e.h);
        bind(e.texture,0);glTexSubImage2D(GL_TEXTURE_2D,0,e.x,e.y,e.w,e.h,GL_RG_INTEGER,GL_UNSIGNED_BYTE,image.pixels);
      }else{
        if(bytes+cost>budget){submit(count);clearCache();}
        e.texture=texture(GL_RG8UI,e.w,e.h,GL_RG_INTEGER,GL_UNSIGNED_BYTE,image.pixels);e.owned=true;bytes+=cost;
      }
      try{check("Classic immutable texture169");order.push_front(image.identity);e.recent=order.begin();
          try{found=cache.emplace(image.identity,e).first;}catch(...){order.pop_front();throw;}}
      catch(...){if(e.owned){glDeleteTextures(1,&e.texture);bytes-=cost;}throw;}
      ++count.uploads;count.uploaded_bytes+=cost;++count.classic_texture_uploads;
    }else order.splice(order.begin(),order,found->second.recent);
    const auto& entry=found->second;
    if(o.effect==0){
      if(!vertices.empty()&&(batchTexture!=entry.texture||batchRemap!=o.remap||batchZero!=o.zero_transparent||vertices.size()>=6*4*1024))submit(count);
      batchTexture=entry.texture;batchRemap=o.remap;batchZero=o.zero_transparent;
      const float u0=float(entry.x+(o.flipped?image.width-(l-o.x):l-o.x));
      const float u1=float(entry.x+(o.flipped?image.width-(r-o.x):r-o.x));
      const float v0=float(entry.y+t-o.y),v1=float(entry.y+b-o.y);
      const float data[]={float(l),float(t),u0,v0,float(r),float(t),u1,v0,float(r),float(b),u1,v1,float(l),float(t),u0,v0,float(r),float(b),u1,v1,float(l),float(b),u0,v1};
      vertices.insert(vertices.end(),std::begin(data),std::end(data));changed=true;++count.classic_draws;count.classic_pixels+=uint64_t(r-l)*(b-t);return true;
    }
    int sampleLeft=l,sampleRight=r;
    if(o.effect==4)sampleRight=std::min(width,r+8);
    const bool fetch = fetchSprite210.id && o.effect != 4;
    if (fetch) submit(count);
    else copy(sampleLeft,t,sampleRight,b,count);
    target();bind(found->second.texture,0);bind(background,1);bind(table,2);bind(selector,3);
    glPixelStorei(GL_UNPACK_ALIGNMENT,1);glPixelStorei(GL_UNPACK_ROW_LENGTH,0);
    if (o.table) {
      // Unit shadows repeatedly use the same 256-byte imported dark row.
      // Compare contents so a mutable map palette cannot inherit an old row.
      const bool single = o.table_size == effectRow210.size();
      if (!single || !effectRowValid210 || std::memcmp(effectRow210.data(),o.table,effectRow210.size())) {
        darkValid198=false;
        bind(table,2);
        glTexSubImage2D(GL_TEXTURE_2D,0,0,0,256,GLsizei(o.table_size/256),GL_RED_INTEGER,GL_UNSIGNED_BYTE,o.table);
        ++count.uploads;count.uploaded_bytes+=o.table_size;
        effectRowValid210=single;
        if (single) std::copy_n(o.table,effectRow210.size(),effectRow210.begin());
      }
    }
    if(o.selector){bind(selector,3);glTexSubImage2D(GL_TEXTURE_2D,0,0,0,256,1,GL_RED_INTEGER,GL_UNSIGNED_BYTE,o.selector);++count.uploads;count.uploaded_bytes+=256;}
    auto& drawProgram=fetch ? fetchSprite210 : sprite;
    glUseProgram(drawProgram.id);glUniform4i(drawProgram.source,o.x,o.y,image.width,image.height);glUniform1i(drawProgram.flipped,o.flipped);
    glUniform4i(drawProgram.origin,entry.x,entry.y,0,0);
    glUniform1i(drawProgram.effect,o.effect);glUniform1i(drawProgram.rows,GLint(o.table_size/256));glUniform1i(drawProgram.threshold,o.effect==4?o.cloak_threshold:o.threshold);
    glUniform1i(drawProgram.phase,o.phase);glUniform1i(drawProgram.zero,o.zero_transparent);glUniform4i(drawProgram.limit,sampleLeft,t,sampleRight,b);
    glUniform4uiv(drawProgram.remap,64,o.remap.data());quad(drawProgram,l,t,r,b,count);
    changed=true;++count.classic_draws;count.classic_pixels+=uint64_t(r-l)*(b-t);return true;
  }
  bool fogGrid(const FogGrid165& g,Statistics& count){
    if(!active||!g.valid()||g.width>256||g.height>256)return false;
    copy(0,0,width,height,count);target();bind(grid,0);glPixelStorei(GL_UNPACK_ALIGNMENT,1);glPixelStorei(GL_UNPACK_ROW_LENGTH,0);
    const size_t size = size_t(g.width) * g.height;
    if (fogWidth198 != g.width || fogHeight198 != g.height || std::memcmp(fogBytes198.data(), g.levels, size)) {
      glTexSubImage2D(GL_TEXTURE_2D,0,0,0,g.width,g.height,GL_RED_INTEGER,GL_UNSIGNED_BYTE,g.levels);
      fogBytes198.assign(g.levels, g.levels + size);
      fogWidth198 = g.width; fogHeight198 = g.height;
      ++count.uploads; count.uploaded_bytes += size; count.fog_grid_upload_bytes += size;
    }
    bind(background,1);bind(table,2);
    if (!darkValid198 || std::memcmp(darkBytes198.data(), g.dark, darkBytes198.size())) {
      glTexSubImage2D(GL_TEXTURE_2D,0,0,0,256,32,GL_RED_INTEGER,GL_UNSIGNED_BYTE,g.dark);
      std::memcpy(darkBytes198.data(), g.dark, darkBytes198.size());
      effectRowValid210=false;
      darkValid198 = true; ++count.uploads; count.uploaded_bytes += darkBytes198.size();
    }
    glUseProgram(fog.id);glUniform4i(fog.origin,g.camera_x,g.camera_y,g.base_tile_x,g.base_tile_y);glUniform4i(fog.source,g.width,g.height,0,0);
    quad(fog,0,0,width,height,count);changed=true;
    ++count.fog_grid_passes;return true;
  }
  void read(uint8_t* base,size_t pitch,int l,int t,int r,int b,Statistics& count){
    if(!active||l>=r||t>=b)return;submit(count);target();glReadBuffer(GL_COLOR_ATTACHMENT0);
    readback.resize(size_t(r-l)*(b-t));glPixelStorei(GL_PACK_ALIGNMENT,1);glPixelStorei(GL_PACK_ROW_LENGTH,0);
    glReadPixels(l,t,r-l,b-t,GL_RED_INTEGER,GL_UNSIGNED_BYTE,readback.data());check("Classic exact index read169");
    for(int y=t;y<b;++y)std::memcpy(base+size_t(y)*pitch+l,readback.data()+size_t(y-t)*(r-l),size_t(r-l));
    count.readback_pixels+=uint64_t(r-l)*(b-t);++count.classic_readbacks;
  }
  void resolveColor(GLuint destination,GLuint palette,Statistics& count){
    if(!active||!changed)return;submit(count);glBindFramebuffer(GL_FRAMEBUFFER,destination);const GLenum one=GL_COLOR_ATTACHMENT0;glDrawBuffers(1,&one);
    glViewport(0,0,width,height);glDisable(GL_BLEND);glDisable(GL_SCISSOR_TEST);bind(indices,0);bind(palette,4);
    quad(resolve,0,0,width,height,count);changed=false;check("Classic palette resolve169");
  }
  size_t memory()const{return bytes+size_t(width)*height*2+(table?65536:0)+(selector?256:0)+(grid?65536:0);}
  void destroy(bool context){
    if(context){clearCache();GLuint tex[]={indices,background,table,selector,grid};glDeleteTextures(5,tex);if(framebuffer)glDeleteFramebuffers(1,&framebuffer);
      for(auto* p:{&sprite,&fetchSprite210,&patch,&resolve,&fog,&batch})if(p->id){locations.erase(p->id);glDeleteProgram(p->id);}
      if(quadVao)glDeleteVertexArrays(1,&quadVao);if(batchVao)glDeleteVertexArrays(1,&batchVao);if(batchBuffer)glDeleteBuffers(1,&batchBuffer);}
    *this=ClassicGpu169{};
  }
};
