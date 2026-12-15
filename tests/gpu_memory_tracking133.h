// Test-only linker wrappers. Every call still reaches the real GLES driver.
// Counts texture object ownership and requested storage, not driver overhead.
#ifndef STARDROID_TEST_GPU_MEMORY_TRACKING133_H
#define STARDROID_TEST_GPU_MEMORY_TRACKING133_H
#include "gpu132_egl.h"
#include <array>
#include <unordered_map>
#include <cstdint>

namespace memory_probe133 {
inline std::unordered_map<GLuint,uint64_t> textures;
inline std::array<GLuint,64> bindings{};
inline unsigned unit=0;
inline uint64_t live_bytes=0,peak_bytes=0,created=0,deleted=0;
inline unsigned pixel_bytes(GLint internal,GLenum format,GLenum type) {
 switch(internal){case GL_R8:case GL_R8UI:return 1;case GL_R16UI:return 2;case GL_R32F:return 4;case GL_RGBA8:return 4;case GL_RGBA32F:return 16;}
 unsigned channels=format==GL_RGBA?4:format==GL_RGB?3:format==GL_RG?2:1;
 return channels*(type==GL_FLOAT||type==GL_UNSIGNED_INT?4:type==GL_UNSIGNED_SHORT?2:1);
}
}
extern "C" {
void __real_glGenTextures(GLsizei,GLuint*);
void __real_glDeleteTextures(GLsizei,const GLuint*);
void __real_glActiveTexture(GLenum);
void __real_glBindTexture(GLenum,GLuint);
void __real_glTexImage2D(GLenum,GLint,GLint,GLsizei,GLsizei,GLint,GLenum,GLenum,const void*);
void __wrap_glGenTextures(GLsizei n,GLuint* names) {
 __real_glGenTextures(n,names);
 for(GLsizei i=0;i<n;++i)if(names[i]){memory_probe133::textures.emplace(names[i],0);++memory_probe133::created;}
}
void __wrap_glDeleteTextures(GLsizei n,const GLuint* names) {
 for(GLsizei i=0;i<n;++i){auto at=memory_probe133::textures.find(names[i]);if(at!=memory_probe133::textures.end()){memory_probe133::live_bytes-=at->second;memory_probe133::textures.erase(at);++memory_probe133::deleted;}}
 __real_glDeleteTextures(n,names);
}
void __wrap_glActiveTexture(GLenum name) {
 __real_glActiveTexture(name);memory_probe133::unit=unsigned(name-GL_TEXTURE0);
}
void __wrap_glBindTexture(GLenum target,GLuint name) {
 __real_glBindTexture(target,name);
 if(target==GL_TEXTURE_2D&&memory_probe133::unit<memory_probe133::bindings.size())memory_probe133::bindings[memory_probe133::unit]=name;
}
void __wrap_glTexImage2D(GLenum target,GLint level,GLint internal,GLsizei width,GLsizei height,GLint border,GLenum format,GLenum type,const void* data) {
 __real_glTexImage2D(target,level,internal,width,height,border,format,type,data);
 if(target==GL_TEXTURE_2D&&level==0&&memory_probe133::unit<memory_probe133::bindings.size()){
  auto at=memory_probe133::textures.find(memory_probe133::bindings[memory_probe133::unit]);
  if(at!=memory_probe133::textures.end()){
   const uint64_t bytes=width>0&&height>0?uint64_t(width)*height*memory_probe133::pixel_bytes(internal,format,type):0;
   memory_probe133::live_bytes=memory_probe133::live_bytes-at->second+bytes;at->second=bytes;
   memory_probe133::peak_bytes=std::max(memory_probe133::peak_bytes,memory_probe133::live_bytes);
  }
 }
}
}
#endif
