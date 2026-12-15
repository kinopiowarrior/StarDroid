// Real headless EGL/GLES context for production renderer tests.
// Mesa llvmpipe provides shader correctness evidence, not phone GPU timing.
#ifndef STARDROID_TEST_GPU132_EGL_H
#define STARDROID_TEST_GPU132_EGL_H
#include <EGL/egl.h>
#include <EGL/eglext.h>
#include <GLES3/gl3.h>
#include <stdexcept>
#include <string>
#include <vector>

struct Gpu132Egl {
    EGLDisplay display=EGL_NO_DISPLAY;
    EGLSurface surface=EGL_NO_SURFACE;
    EGLContext context=EGL_NO_CONTEXT;
    static void require(bool ok,const char* reason) {
        if(!ok)throw std::runtime_error(std::string(reason)+" EGL="+std::to_string(eglGetError()));
    }
    explicit Gpu132Egl(int width=16,int height=16) {
#ifdef __ANDROID__
        display=eglGetDisplay(EGL_DEFAULT_DISPLAY);
#else
        auto platform=reinterpret_cast<PFNEGLGETPLATFORMDISPLAYEXTPROC>(eglGetProcAddress("eglGetPlatformDisplayEXT"));
        require(platform!=nullptr,"Surfaceless platform entry point unavailable");
        display=platform(0x31DD,nullptr,nullptr); // EGL_PLATFORM_SURFACELESS_MESA default display
#endif
        EGLint major=0,minor=0;
        require(display!=EGL_NO_DISPLAY&&eglInitialize(display,&major,&minor),"EGL initialize failed");
        require(eglBindAPI(EGL_OPENGL_ES_API),"ES API unavailable");
        const EGLint attributes[]={EGL_SURFACE_TYPE,EGL_PBUFFER_BIT,EGL_RENDERABLE_TYPE,EGL_OPENGL_ES3_BIT_KHR,
            EGL_RED_SIZE,8,EGL_GREEN_SIZE,8,EGL_BLUE_SIZE,8,EGL_ALPHA_SIZE,8,EGL_NONE};
        EGLConfig config{};EGLint count=0;
        require(eglChooseConfig(display,attributes,&config,1,&count)&&count==1,"RGBA8 GLES3 config unavailable");
        const EGLint surface_attributes[]={EGL_WIDTH,width,EGL_HEIGHT,height,EGL_NONE};
        surface=eglCreatePbufferSurface(display,config,surface_attributes);
        const EGLint context_attributes[]={EGL_CONTEXT_CLIENT_VERSION,3,EGL_NONE};
        context=eglCreateContext(display,config,EGL_NO_CONTEXT,context_attributes);
        require(surface!=EGL_NO_SURFACE&&context!=EGL_NO_CONTEXT,"ES3 context creation failed");
        require(eglMakeCurrent(display,surface,surface,context),"MakeCurrent failed");
        glDisable(GL_DITHER);
        require(glGetString(GL_VERSION)!=nullptr,"No real GLES context");
    }
    ~Gpu132Egl() {
        if(display!=EGL_NO_DISPLAY){
            eglMakeCurrent(display,EGL_NO_SURFACE,EGL_NO_SURFACE,EGL_NO_CONTEXT);
            if(context!=EGL_NO_CONTEXT)eglDestroyContext(display,context);
            if(surface!=EGL_NO_SURFACE)eglDestroySurface(display,surface);
            eglTerminate(display);
        }
    }
    Gpu132Egl(const Gpu132Egl&)=delete;
    Gpu132Egl& operator=(const Gpu132Egl&)=delete;
    std::string renderer()const{return reinterpret_cast<const char*>(glGetString(GL_RENDERER));}
    std::string version()const{return reinterpret_cast<const char*>(glGetString(GL_VERSION));}
};

// Tests only: production presentation must not round-trip the world through CPU.
inline std::vector<unsigned char> gpu132_read_texture(GLuint texture,int width,int height) {
    GLint previous=0;glGetIntegerv(GL_FRAMEBUFFER_BINDING,&previous);
    GLuint framebuffer=0;glGenFramebuffers(1,&framebuffer);glBindFramebuffer(GL_FRAMEBUFFER,framebuffer);
    glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,texture,0);
    if(glCheckFramebufferStatus(GL_FRAMEBUFFER)!=GL_FRAMEBUFFER_COMPLETE)throw std::runtime_error("GPU test readback FBO incomplete");
    std::vector<unsigned char> pixels(size_t(width)*height*4);
    glPixelStorei(GL_PACK_ALIGNMENT,1);glFinish();
    glReadPixels(0,0,width,height,GL_RGBA,GL_UNSIGNED_BYTE,pixels.data());
    const GLenum error=glGetError();glBindFramebuffer(GL_FRAMEBUFFER,GLuint(previous));glDeleteFramebuffers(1,&framebuffer);
    if(error!=GL_NO_ERROR)throw std::runtime_error("GPU readback GL error "+std::to_string(error));
    return pixels;
}
#endif
