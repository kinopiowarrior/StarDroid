// Checks complete presentation through the production shader and an external
// EGLImage, including the flattened CPU frame and the separate GPU world.
#include "gpu132_egl.h"
#include "../native/gpu_composition132.h"
#include <array>
#include <iostream>

using Rgba = std::array<unsigned char, 4>;
constexpr int width = 16, height = 16;
using Pixels = std::array<Rgba, width * height>;

static GLuint texture(const Pixels& pixels) {
    GLuint id = 0;
    glGenTextures(1, &id);
    glBindTexture(GL_TEXTURE_2D, id);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, width, height, 0, GL_RGBA,
                 GL_UNSIGNED_BYTE, pixels.data());
    return id;
}

static Pixels frame(stardroid::gpu::Composition132& composer, GLuint world,
                    bool smooth, bool paused) {
    const float identity[] = {1,0,0,0, 0,1,0,0, 0,0,1,0, 0,0,0,1};
    composer.draw(width, height, world, 480, 376, smooth, identity, true,
                  0, true, 0, 0, paused);
    Pixels result{};
    glReadPixels(0, 0, width, height, GL_RGBA, GL_UNSIGNED_BYTE, result.data());
    if (glGetError() != GL_NO_ERROR) throw std::runtime_error("Frame read failed");
    return result;
}

static int checkFrames(stardroid::gpu::Composition132& composer, GLuint world, bool smooth) {
    auto initial = frame(composer, world, smooth, false);
    auto paused = frame(composer, world, smooth, true);
    auto resumed = frame(composer, world, smooth, false);
    if (initial != resumed) throw std::runtime_error("Resume failed to restore the original colors");
    int colorful = 0;
    for (size_t i = 0; i < initial.size(); ++i) {
        const auto& rgb = initial[i];
        const auto& gray = paused[i];
        colorful += rgb[0] != rgb[1] || rgb[1] != rgb[2];
        const int luma = int(std::lround(rgb[0]*.213 + rgb[1]*.715 + rgb[2]*.072));
        if (gray[0] != gray[1] || gray[1] != gray[2] || gray[3] != rgb[3] ||
            std::abs(int(gray[0]) - luma) > 2)
            throw std::runtime_error("Pause failed the composed-pixel reference");
    }
    if (colorful < width*height/2) throw std::runtime_error("Insufficient colored input");
    return int(initial.size());
}

int main() {
    try {
        Gpu132Egl egl(width, height);
        Pixels world{}, overlay{};
        for (int y = 0; y < height; ++y) {
            for (int x = 0; x < width; ++x) {
                world[y*width+x] = {static_cast<unsigned char>(x*15), 54, 230, 255};
                overlay[y*width+x] = y < 4 ? Rgba{240, 80, 6, 255}
                    : x < 6 ? Rgba{0, 0, 0, 0}
                    : x < 11 ? Rgba{83, 36, 13, 97}
                    : Rgba{30, 210, 70, 255};
            }
        }
        GLuint input = texture(world), ui = texture(overlay);
        auto create = reinterpret_cast<PFNEGLCREATEIMAGEKHRPROC>(eglGetProcAddress("eglCreateImageKHR"));
        auto bind = reinterpret_cast<PFNGLEGLIMAGETARGETTEXTURE2DOESPROC>(eglGetProcAddress("glEGLImageTargetTexture2DOES"));
        auto destroy = reinterpret_cast<PFNEGLDESTROYIMAGEKHRPROC>(eglGetProcAddress("eglDestroyImageKHR"));
        if (!create || !bind || !destroy) throw std::runtime_error("External EGL image unavailable");
        const EGLint attrs[] = {EGL_IMAGE_PRESERVED_KHR, EGL_TRUE, EGL_NONE};
        auto image = create(egl.display, egl.context, EGL_GL_TEXTURE_2D_KHR,
                            reinterpret_cast<EGLClientBuffer>(uintptr_t(ui)), attrs);
        if (image == EGL_NO_IMAGE_KHR) throw std::runtime_error("EGL image creation failed");
        stardroid::gpu::Composition132 composer;
        composer.initialize();
        glBindTexture(GL_TEXTURE_EXTERNAL_OES, composer.overlay_texture());
        bind(GL_TEXTURE_EXTERNAL_OES, image);
        int count = 0;
        for (auto mode : {GLuint(0), input})
            for (bool smooth : {false, true}) count += checkFrames(composer, mode, smooth);
        composer.release();
        destroy(egl.display, image);
        glDeleteTextures(1, &input);
        glDeleteTextures(1, &ui);
        std::cout << count << " composed pixels checked on " << egl.renderer() << '\n';
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
