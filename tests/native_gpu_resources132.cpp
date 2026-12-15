// Real GLES calls with linker probes for object ownership and injected failures.
// The renderer, shaders and texture uploads execute unchanged on Mesa.
#include <cstdlib>
#include <new>
static bool fail_next_new=false;
void* operator new(std::size_t n) {
    if(fail_next_new){fail_next_new=false;throw std::bad_alloc();}
    if(void* p=std::malloc(n?n:1))return p;
    throw std::bad_alloc();
}
void operator delete(void* p) noexcept {std::free(p);}
void operator delete(void* p,std::size_t) noexcept {std::free(p);}
#include "gpu132_egl.h"
#include "../native/gpu_renderer.h"
#include <array>
#include <iostream>

namespace hd=stardroid::remastered::live;
namespace gpu=stardroid::gpu;
struct Object {GLuint id=0;bool alive=false;};
static std::array<Object,20000> textures{};
static size_t texture_records=0,texture_live=0,shader_live=0;
static unsigned fail_after_upload=0;
static bool fail_fragment=false;
extern "C" {
void __real_glGenTextures(GLsizei,GLuint*);
void __real_glDeleteTextures(GLsizei,const GLuint*);
void __real_glTexImage2D(GLenum,GLint,GLint,GLsizei,GLsizei,GLint,GLenum,GLenum,const void*);
GLuint __real_glCreateShader(GLenum);
void __real_glDeleteShader(GLuint);
void __real_glShaderSource(GLuint,GLsizei,const GLchar*const*,const GLint*);
void __wrap_glGenTextures(GLsizei n,GLuint* ids) {
    __real_glGenTextures(n,ids);
    for(GLsizei i=0;i<n;++i)if(ids[i]) {
        if(texture_records==textures.size())std::abort();
        textures[texture_records++]={ids[i],true};++texture_live;
    }
}
void __wrap_glDeleteTextures(GLsizei n,const GLuint* ids) {
    for(GLsizei i=0;i<n;++i)if(ids[i])for(size_t at=texture_records;at;--at)
        if(textures[at-1].alive&&textures[at-1].id==ids[i]) {
            textures[at-1].alive=false;--texture_live;break;
        }
    __real_glDeleteTextures(n,ids);
}
void __wrap_glTexImage2D(GLenum target,GLint level,GLint internal,GLsizei w,GLsizei h,GLint border,GLenum format,GLenum type,const void* data) {
    __real_glTexImage2D(target,level,internal,w,h,border,format,type,data);
    if(data&&fail_after_upload&&!--fail_after_upload)fail_next_new=true;
}
GLuint __wrap_glCreateShader(GLenum type) {GLuint id=__real_glCreateShader(type);if(id)++shader_live;return id;}
void __wrap_glDeleteShader(GLuint id) {if(id)--shader_live;__real_glDeleteShader(id);}
void __wrap_glShaderSource(GLuint shader,GLsizei count,const GLchar*const* source,const GLint* length) {
    GLint kind=0;glGetShaderiv(shader,GL_SHADER_TYPE,&kind);
    if(fail_fragment&&kind==GL_FRAGMENT_SHADER) {
        fail_fragment=false;const GLchar* invalid="deliberately invalid GLSL";
        __real_glShaderSource(shader,1,&invalid,nullptr);
    }else __real_glShaderSource(shader,count,source,length);
}
}
static unsigned checks=0;
static void need(bool ok,const char* message) {++checks;if(!ok)throw std::runtime_error(message);}
static std::array<uint8_t,1024> wpe{};
static std::array<uint8_t,16*16> indexed{};
static hd::Palette palette;
static const uint8_t white[3]={255,255,255};
static void begin() {
    indexed.fill(42);
    need(gpu::scene().begin(indexed.data(),16,16,16,16,wpe.data(),true),"GPU begin failed");
    gpu::scene().flush();
}
static void draw(hd::Pose pose,int x=1,int y=1) {
    need(gpu::scene().draw(pose,x,y,false,white,false,{},nullptr),"GPU draw failed");
}
int main() {try {
    Gpu132Egl egl;
    for(unsigned i=0;i<256;++i){wpe[i*4]=wpe[i*4+1]=wpe[i*4+2]=uint8_t(i);wpe[i*4+3]=255;}
    std::copy_n(wpe.data()+17*4,4,wpe.data()+42*4);
    palette.prepare(wpe.data());
    hd::Texel texel{123,0,0,255,0};
    hd::Pose pose{0,0,1,1,1,&texel};

    fail_fragment=true;bool failed=false;
    try{begin();}catch(const gpu::Error&){failed=true;}
    need(failed&&!fail_fragment,"Fragment failure was not injected");
    need(shader_live==0,"Failed fragment compilation leaked vertex shader");
    gpu::release();need(texture_live==0,"Shader failure retained textures");

    begin();const size_t baseline=texture_live;
    pose.gpu_identity=hd::next_gpu_identity();
    fail_after_upload=2;failed=false;
    try{draw(pose);}catch(const std::bad_alloc&){failed=true;}
    need(failed&&!fail_next_new&&!fail_after_upload,"Cache allocation failure was not reached");
    need(texture_live==baseline,"Failed cache insertion leaked freshly uploaded textures");
    gpu::release();need(texture_live==0&&shader_live==0,"Failure cleanup retained GL objects");

    begin();pose.gpu_identity=0;
    const size_t generated=texture_records;
    for(unsigned i=0;i<10;++i){texel.r=uint8_t(70+i);draw(pose);}
    need(texture_records==generated+2,"Dynamic tile uploads recreated texture objects");
    auto output=gpu132_read_texture(gpu::world_texture(),32,32);
    need(output[(2*32+2)*4]==79,"Reused transient texture retained old pixel data");
    need(gpu::scene().sync_indexed(0,0,16,16,palette),"ROI synchronization failed");
    need(indexed[0]==42&&indexed[15*16+15]==42,"ROI changed uncovered duplicate-palette indices");
    need(indexed[17]!=42,"ROI did not resolve covered HD pixel");
    gpu::scene().rgba_rect(2,3,3,4,0xff18fc10);
    output=gpu132_read_texture(gpu::world_texture(),32,32);
    for(unsigned y=6;y<8;++y)for(unsigned x=4;x<6;++x) {
        const size_t at=(y*32+x)*4;
        need(output[at]==16&&output[at+1]==252&&output[at+2]==24&&output[at+3]==255,"Tiny native RGBA outline lost logical coverage");
    }
    gpu::release();need(texture_live==0,"Transient release retained texture objects");

    begin();const size_t frame_objects=texture_live;
    const uint64_t first=hd::next_gpu_identity();
    for(unsigned i=0;i<4100;++i) {
        pose.gpu_identity=i?hd::next_gpu_identity():first;
        draw(pose);
        need(texture_live<=frame_objects+4096*2,"Tiny texture cache exceeded entry cap");
    }
    const auto uploads=gpu::statistics().uploads;
    pose.gpu_identity=first;draw(pose);
    need(gpu::statistics().uploads==uploads+2,"Oldest tiny pose was not evicted");
    gpu::release();need(texture_live==0&&shader_live==0,"Full cache release leaked GL objects");
    need(glGetError()==GL_NO_ERROR,"Resource tests retained GL error");
    std::cout<<"RESULT {\"passed\":true,\"checks\":"<<checks
             <<",\"textureObjectsCreated\":"<<texture_records
             <<",\"liveTextureObjectsAfterRelease\":"<<texture_live
             <<",\"injectedFailures\":2,\"cacheEntriesExercised\":4100,\"realGLES\":true,\"hardwarePerformanceEvidence\":false}\n";
}catch(const std::exception& error){fail_next_new=false;std::cerr<<"FAIL "<<error.what()<<'\n';gpu::release();return 1;}}
