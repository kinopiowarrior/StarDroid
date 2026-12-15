#pragma once

#include <GLES3/gl3.h>
#include <GLES2/gl2ext.h>
#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <string>

namespace stardroid { namespace gpu {

// The display presenter owns these objects separately from the world renderer.
// Canvas supplies premultiplied RGBA through an external SurfaceTexture image.
class Composition132 {
  GLuint world_program_ = 0, overlay_program_ = 0;
  GLuint vao_ = 0, vertices_ = 0, overlay_texture_ = 0;

  static GLuint shader(GLenum type, const char* source) {
    GLuint result = glCreateShader(type);
    glShaderSource(result, 1, &source, nullptr);
    glCompileShader(result);
    GLint ok = 0;
    glGetShaderiv(result, GL_COMPILE_STATUS, &ok);
    if (!ok) {
      char log[1024] = {};
      glGetShaderInfoLog(result, sizeof(log), nullptr, log);
      glDeleteShader(result);
      throw std::runtime_error(std::string("GPU display shader failed: ") + log);
    }
    return result;
  }

  static GLuint program(const char* fragment) {
    const char* vertex =
        "attribute vec2 aPosition; attribute vec2 aUv;"
        "uniform mat4 uMatrix; varying highp vec2 vUv;"
        "void main(){gl_Position=vec4(aPosition,0.0,1.0);"
        "vUv=(uMatrix*vec4(aUv,0.0,1.0)).xy;}";
    GLuint v = shader(GL_VERTEX_SHADER, vertex), f = 0, p = 0;
    try {
      f = shader(GL_FRAGMENT_SHADER, fragment);
      p = glCreateProgram();
      glAttachShader(p, v); glAttachShader(p, f);
      glBindAttribLocation(p, 0, "aPosition");
      glBindAttribLocation(p, 1, "aUv");
      glLinkProgram(p);
      GLint ok = 0; glGetProgramiv(p, GL_LINK_STATUS, &ok);
      if (!ok) {
        char log[1024] = {}; glGetProgramInfoLog(p, sizeof(log), nullptr, log);
        throw std::runtime_error(std::string("GPU display program failed: ") + log);
      }
      glDeleteShader(v); glDeleteShader(f);
      return p;
    } catch (...) {
      if (p) glDeleteProgram(p);
      if (f) glDeleteShader(f);
      glDeleteShader(v);
      throw;
    }
  }

  void quad(GLuint program, GLenum target, GLuint texture, const float* matrix,
            float left, float top, float right, float bottom, bool texture_top_zero,
            float texture_bottom, bool grayscale) {
    const float first = texture_top_zero ? 0.f : 1.f;
    const float last = texture_top_zero ? texture_bottom : 0.f;
    const float data[] = {
      left, top, 0.f, first, left, bottom, 0.f, last,
      right, top, 1.f, first, right, bottom, 1.f, last
    };
    glUseProgram(program);
    glUniformMatrix4fv(glGetUniformLocation(program, "uMatrix"), 1, GL_FALSE, matrix);
    glUniform1i(glGetUniformLocation(program, "uTexture"), 0);
    glUniform1i(glGetUniformLocation(program, "uGrayscale"), grayscale);
    glActiveTexture(GL_TEXTURE0);
    glBindSampler(0, 0);
    glBindTexture(target, texture);
    glBindVertexArray(vao_);
    glBindBuffer(GL_ARRAY_BUFFER, vertices_);
    glBufferData(GL_ARRAY_BUFFER, sizeof(data), data, GL_STREAM_DRAW);
    glEnableVertexAttribArray(0); glEnableVertexAttribArray(1);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), nullptr);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), reinterpret_cast<void*>(2 * sizeof(float)));
    glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
  }

 public:
  Composition132() = default;
  Composition132(const Composition132&) = delete;
  Composition132& operator=(const Composition132&) = delete;

  // external_overlay=false exists only for host composition tests. Android's
  // presenter always requests the SurfaceTexture external-image shader.
  void initialize(bool external_overlay = true) {
    // Luminance is linear on premultiplied RGB, so filtering each source before
    // blending also filters translucent effects, markers, cursors and menus.
    const char* fragment = "uniform bool uGrayscale; varying highp vec2 vUv;"
      "void main(){vec4 color=texture2D(uTexture,vUv);"
      "if(uGrayscale)color.rgb=vec3(dot(color.rgb,vec3(0.213,0.715,0.072)));"
      "gl_FragColor=color;}";
    std::string rgba = std::string("precision highp float; uniform sampler2D uTexture;") + fragment;
    std::string external = std::string("#extension GL_OES_EGL_image_external : require\n"
      "precision highp float; uniform samplerExternalOES uTexture;") + fragment;
    world_program_ = program(rgba.c_str());
    overlay_program_ = program((external_overlay ? external : rgba).c_str());
    glGenVertexArrays(1, &vao_); glGenBuffers(1, &vertices_);
    glGenTextures(1, &overlay_texture_);
    const GLenum target = external_overlay ? GL_TEXTURE_EXTERNAL_OES : GL_TEXTURE_2D;
    glBindTexture(target, overlay_texture_);
    glTexParameteri(target, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(target, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(target, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(target, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    if (glGetError() != GL_NO_ERROR) throw std::runtime_error("GPU display resources are unavailable.");
  }

  GLuint overlay_texture() const { return overlay_texture_; }

  // UI texture coordinates use the SurfaceTexture-provided matrix. World
  // pixels map to exactly the same centered 480-high logical view as Canvas.
  void draw(int width, int height, GLuint world_texture, int logical_width,
            int world_bottom, bool smooth, const float* overlay_matrix,
            bool external_overlay = true, GLuint output_fbo = 0,
            bool world_top_zero = true, int world_full_height = 0,
            int world_texture_height = 0, bool grayscale = false) {
    if (width <= 0 || height <= 0 || logical_width <= 0) throw std::runtime_error("GPU display size is invalid.");
    static const float identity[16] = {1,0,0,0, 0,1,0,0, 0,0,1,0, 0,0,0,1};
    glBindFramebuffer(GL_FRAMEBUFFER, output_fbo);
    glViewport(0, 0, width, height);
    glDisable(GL_DEPTH_TEST); glDisable(GL_STENCIL_TEST); glDisable(GL_CULL_FACE);
    glDisable(GL_SCISSOR_TEST); glDisable(GL_BLEND);
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
    glClearColor(0.f, 0.f, 0.f, 1.f); glClear(GL_COLOR_BUFFER_BIT);
    if (world_texture) {
      const float scale = std::min(width / float(logical_width), height / 480.f);
      const float left = (width - logical_width * scale) * .5f;
      const float top = (height - 480.f * scale) * .5f;
      // Keep the fractional geometry and use an outward scissor. Canvas's
      // opaque HUD owns the shared fractional edge, so no black gap appears.
      const int x0 = std::max(0, int(std::floor(left)));
      const int x1 = std::min(width, int(std::ceil(left + logical_width * scale)));
      const int y0 = std::max(0, int(std::floor(top)));
      const int y1 = std::min(height, int(std::ceil(top + std::max(0, std::min(480, world_bottom)) * scale)));
      glEnable(GL_SCISSOR_TEST);
      glScissor(x0, height - y1, std::max(0, x1-x0), std::max(0, y1-y0));
      glActiveTexture(GL_TEXTURE0); glBindTexture(GL_TEXTURE_2D, world_texture);
      glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, smooth ? GL_LINEAR : GL_NEAREST);
      glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, smooth ? GL_LINEAR : GL_NEAREST);
      // The world renderer stores only visible rows plus a bilinear guard.
      // Match the full-height CPU bitmap's sampling without storing its hidden
      // HUD rows or stretching the visible portion to a 480-high rectangle.
      const bool cropped = world_full_height > 0 && world_texture_height > 0;
      const float bottom = cropped ? std::max(0, std::min(480, world_bottom)) : 480.f;
      const float texture_bottom = cropped ?
          world_full_height * (bottom / 480.f) / world_texture_height : 1.f;
      quad(world_program_, GL_TEXTURE_2D, world_texture, identity,
           2.f*left/width-1.f, 1.f-2.f*top/height,
           2.f*(left+logical_width*scale)/width-1.f, 1.f-2.f*(top+bottom*scale)/height,
           world_top_zero, texture_bottom, grayscale);
      glDisable(GL_SCISSOR_TEST);
    }
    glEnable(GL_BLEND); glBlendEquation(GL_FUNC_ADD);
    glBlendFunc(GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
    quad(overlay_program_, external_overlay ? GL_TEXTURE_EXTERNAL_OES : GL_TEXTURE_2D,
         overlay_texture_, overlay_matrix, -1.f, 1.f, 1.f, -1.f, false, 1.f, grayscale);
    glDisable(GL_BLEND); glBindVertexArray(0); glBindBuffer(GL_ARRAY_BUFFER, 0);
    if (glGetError() != GL_NO_ERROR) throw std::runtime_error("GPU display composition failed.");
  }

  void release() {
    if (world_program_) glDeleteProgram(world_program_);
    if (overlay_program_) glDeleteProgram(overlay_program_);
    if (vertices_) glDeleteBuffers(1, &vertices_);
    if (vao_) glDeleteVertexArrays(1, &vao_);
    if (overlay_texture_) glDeleteTextures(1, &overlay_texture_);
    abandon();
  }

  // Never delete stale numeric texture/program IDs in a replacement context.
  void abandon() { world_program_ = overlay_program_ = vao_ = vertices_ = overlay_texture_ = 0; }
};

} }
