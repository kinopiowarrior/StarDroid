#include "gpu_composition132.h"
#include "gpu_renderer.h"
#include <EGL/egl.h>
#include <EGL/eglext.h>
#include <android/native_window_jni.h>
#include <jni.h>
#include <memory>
#include <sstream>
#include <thread>

namespace {
class Presenter132 {
  EGLDisplay display_ = EGL_NO_DISPLAY;
  EGLContext context_ = EGL_NO_CONTEXT;
  EGLSurface surface_ = EGL_NO_SURFACE;
  ANativeWindow* window_ = nullptr;
  bool lost_ = false;
  std::thread::id owner_ = std::this_thread::get_id();
  stardroid::gpu::Composition132 composition_;

  [[noreturn]] void fail(const char* operation) {
    const EGLint error = eglGetError();
    if (error == EGL_CONTEXT_LOST) lost_ = true;
    std::ostringstream message;
    message << operation << " (EGL 0x" << std::hex << error << ").";
    throw std::runtime_error(message.str());
  }

 public:
  ~Presenter132() { close(); }

  void open(JNIEnv* env, jobject surface) {
    window_ = ANativeWindow_fromSurface(env, surface);
    if (!window_) throw std::runtime_error("GPU display surface is unavailable.");
    display_ = eglGetDisplay(EGL_DEFAULT_DISPLAY);
    if (display_ == EGL_NO_DISPLAY) fail("GPU display is unavailable");
    EGLint major = 0, minor = 0;
    if (!eglInitialize(display_, &major, &minor)) fail("GPU display initialization failed");
    if (!eglBindAPI(EGL_OPENGL_ES_API)) fail("OpenGL ES is unavailable");
    const EGLint attributes[] = {
      EGL_SURFACE_TYPE, EGL_WINDOW_BIT,
      EGL_RENDERABLE_TYPE, EGL_OPENGL_ES3_BIT_KHR,
      EGL_RED_SIZE, 8, EGL_GREEN_SIZE, 8, EGL_BLUE_SIZE, 8, EGL_ALPHA_SIZE, 8,
      EGL_DEPTH_SIZE, 0, EGL_STENCIL_SIZE, 0, EGL_NONE
    };
    EGLConfig config = nullptr;
    EGLint count = 0;
    if (!eglChooseConfig(display_, attributes, &config, 1, &count) || count == 0)
      throw std::runtime_error("OpenGL ES 3.0 is unavailable; using CPU rendering.");
    EGLint format = 0;
    if (!eglGetConfigAttrib(display_, config, EGL_NATIVE_VISUAL_ID, &format)) fail("GPU display format is unavailable");
    if (ANativeWindow_setBuffersGeometry(window_, 0, 0, format) != 0)
      throw std::runtime_error("GPU display buffer setup failed.");
    const EGLint context_attributes[] = {EGL_CONTEXT_CLIENT_VERSION, 3, EGL_NONE};
    context_ = eglCreateContext(display_, config, EGL_NO_CONTEXT, context_attributes);
    if (context_ == EGL_NO_CONTEXT) fail("OpenGL ES 3.0 context creation failed");
    surface_ = eglCreateWindowSurface(display_, config, window_, nullptr);
    if (surface_ == EGL_NO_SURFACE) fail("GPU window creation failed");
    if (!eglMakeCurrent(display_, surface_, surface_, context_)) fail("GPU context activation failed");
    // Keep palette and RGBA bytes exact on mobile drivers, matching the
    // software renderer rather than the context's default dithering state.
    glDisable(GL_DITHER);
    // Choreographer already controls pacing. The compositor retains display
    // synchronization; this avoids introducing a second explicit frame wait.
    if (!eglSwapInterval(display_, 0)) fail("GPU display pacing setup failed");
    composition_.initialize();
  }

  GLuint texture() const { return composition_.overlay_texture(); }

  void make_current() {
    if (std::this_thread::get_id() != owner_) throw std::runtime_error("GPU display used from the wrong thread.");
    if (eglGetCurrentContext() != context_ && !eglMakeCurrent(display_, surface_, surface_, context_))
      fail("GPU context restoration failed");
  }

  void release_world() {
    make_current();
    stardroid::gpu::release();
  }

  void trim_hd_resources() {
    make_current();
    stardroid::gpu::trim_hd_resources();
  }

  void present(const float* matrix, bool world, int logical_width, int world_bottom, bool smooth, bool grayscale) {
    make_current();
    EGLint width = 0, height = 0;
    if (!eglQuerySurface(display_, surface_, EGL_WIDTH, &width) ||
        !eglQuerySurface(display_, surface_, EGL_HEIGHT, &height)) fail("GPU display resize failed");
    if (world && !stardroid::gpu::valid()) throw std::runtime_error("GPU world frame is unavailable.");
    composition_.draw(width, height, world ? stardroid::gpu::world_texture() : 0,
                     logical_width, world_bottom, smooth, matrix, true, 0, true,
                     stardroid::gpu::world_full_height(), stardroid::gpu::world_height(), grayscale);
    if (!eglSwapBuffers(display_, surface_)) fail("GPU presentation failed");
  }

  void close() noexcept {
    if (context_ != EGL_NO_CONTEXT) {
      // surfaceDestroyed stops new draws under the host's surfaceGate. Its
      // deferred worker cleanup must not rebind the already destroyed window.
      const bool owns_current = eglGetCurrentContext() == context_;
      const bool current = !lost_ && owns_current && glGetError() != 0x0507 /* GL_CONTEXT_LOST */;
      if (current) {
        stardroid::gpu::release();
        composition_.release();
      } else {
        stardroid::gpu::abandon();
        composition_.abandon();
      }
      if (owns_current) eglMakeCurrent(display_, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT);
    }
    if (surface_ != EGL_NO_SURFACE) eglDestroySurface(display_, surface_);
    if (context_ != EGL_NO_CONTEXT) eglDestroyContext(display_, context_);
    if (display_ != EGL_NO_DISPLAY) eglTerminate(display_);
    surface_ = EGL_NO_SURFACE; context_ = EGL_NO_CONTEXT; display_ = EGL_NO_DISPLAY;
    if (window_) ANativeWindow_release(window_);
    window_ = nullptr;
  }
};

void java_error(JNIEnv* env, const std::exception& error) {
  if (!env->ExceptionCheck()) env->ThrowNew(env->FindClass("java/lang/IllegalStateException"), error.what());
}
Presenter132* presenter(jlong handle) {
  if (!handle) throw std::runtime_error("GPU display is closed.");
  return reinterpret_cast<Presenter132*>(handle);
}
}

extern "C" JNIEXPORT jlong JNICALL
Java_org_openbw_androidtest_GpuPresenter132_nativeOpen(JNIEnv* env, jclass, jobject surface) {
  try {
    std::unique_ptr<Presenter132> value(new Presenter132());
    value->open(env, surface);
    return reinterpret_cast<jlong>(value.release());
  } catch (const std::exception& error) { java_error(env, error); return 0; }
}

extern "C" JNIEXPORT jint JNICALL
Java_org_openbw_androidtest_GpuPresenter132_nativeTexture(JNIEnv* env, jclass, jlong handle) {
  try { return static_cast<jint>(presenter(handle)->texture()); }
  catch (const std::exception& error) { java_error(env, error); return 0; }
}

extern "C" JNIEXPORT void JNICALL
Java_org_openbw_androidtest_GpuPresenter132_nativeMakeCurrent(JNIEnv* env, jclass, jlong handle) {
  try { presenter(handle)->make_current(); }
  catch (const std::exception& error) { java_error(env, error); }
}

extern "C" JNIEXPORT void JNICALL
Java_org_openbw_androidtest_GpuPresenter132_nativeReleaseWorld(JNIEnv* env, jclass, jlong handle) {
  try { presenter(handle)->release_world(); }
  catch (const std::exception& error) { java_error(env, error); }
}

extern "C" JNIEXPORT void JNICALL
Java_org_openbw_androidtest_GpuPresenter132_nativeTrimHdResources(JNIEnv* env, jclass, jlong handle) {
  try { presenter(handle)->trim_hd_resources(); }
  catch (const std::exception& error) { java_error(env, error); }
}

extern "C" JNIEXPORT void JNICALL
Java_org_openbw_androidtest_GpuPresenter132_nativePresent(JNIEnv* env, jclass, jlong handle,
    jfloatArray transform, jboolean world, jint logical_width, jint world_bottom, jboolean smooth, jboolean grayscale) {
  try {
    if (!transform || env->GetArrayLength(transform) != 16)
      throw std::runtime_error("GPU display transform is invalid.");
    float matrix[16]; env->GetFloatArrayRegion(transform, 0, 16, matrix);
    if (!env->ExceptionCheck()) presenter(handle)->present(matrix, world, logical_width, world_bottom, smooth, grayscale);
  } catch (const std::exception& error) { java_error(env, error); }
}

extern "C" JNIEXPORT void JNICALL
Java_org_openbw_androidtest_GpuPresenter132_nativeClose(JNIEnv*, jclass, jlong handle) {
  delete reinterpret_cast<Presenter132*>(handle);
}
