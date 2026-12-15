#ifndef STARDROID_GPU_TIMESTAMPS198_H
#define STARDROID_GPU_TIMESTAMPS198_H
#include "diagnostics159.h"
#include <EGL/egl.h>
#include <GLES3/gl3.h>
#include <GLES2/gl2ext.h>
#include <cstring>

namespace stardroid { namespace gpu {
class GpuTimestamps198;
inline GpuTimestamps198& timestamps198();
class GpuTimestamps198 {
    using Stage = native_diagnostics159::Stage;
    static constexpr unsigned phases = 4;
    static constexpr std::array<Stage, phases> stages{{Stage::World, Stage::Terrain, Stage::Sprites, Stage::Fog}};
    struct Frame {
        std::array<GLuint, phases * 2> ids{};
        unsigned started = 0, ended = 0;
        uint64_t generation = 0;
    };
    std::array<Frame, 4> frames_{};
    Frame* current_ = nullptr;
    int support_ = 0;
    uint64_t generation_ = 0;
    PFNGLQUERYCOUNTEREXTPROC stamp_ = nullptr;
    PFNGLGETQUERYOBJECTUI64VEXTPROC read_ = nullptr;
    PFNGLGETQUERYOBJECTUIVEXTPROC available_ = nullptr;
    PFNGLDELETEQUERIESEXTPROC remove_ = nullptr;

    void initialize() {
        support_ = -1;
        GLint count = 0; glGetIntegerv(GL_NUM_EXTENSIONS, &count);
        bool found = false;
        for (GLint i = 0; i < count; ++i) {
            const auto* name = reinterpret_cast<const char*>(glGetStringi(GL_EXTENSIONS, i));
            if (name && std::strcmp(name, "GL_EXT_disjoint_timer_query") == 0) { found = true; break; }
        }
        if (!found) return;
        stamp_ = reinterpret_cast<PFNGLQUERYCOUNTEREXTPROC>(eglGetProcAddress("glQueryCounterEXT"));
        read_ = reinterpret_cast<PFNGLGETQUERYOBJECTUI64VEXTPROC>(eglGetProcAddress("glGetQueryObjectui64vEXT"));
        available_ = reinterpret_cast<PFNGLGETQUERYOBJECTUIVEXTPROC>(eglGetProcAddress("glGetQueryObjectuivEXT"));
        remove_ = reinterpret_cast<PFNGLDELETEQUERIESEXTPROC>(eglGetProcAddress("glDeleteQueriesEXT"));
        auto gen = reinterpret_cast<PFNGLGENQUERIESEXTPROC>(eglGetProcAddress("glGenQueriesEXT"));
        auto bits = reinterpret_cast<PFNGLGETQUERYIVEXTPROC>(eglGetProcAddress("glGetQueryivEXT"));
        if (!stamp_ || !read_ || !available_ || !remove_ || !gen || !bits) return;
        GLint width = 0; bits(GL_TIMESTAMP_EXT, GL_QUERY_COUNTER_BITS_EXT, &width);
        if (width <= 0) return;
        for (auto& f : frames_) {
            gen(GLsizei(f.ids.size()), f.ids.data());
            if (std::find(f.ids.begin(), f.ids.end(), 0u) != f.ids.end()) return;
        }
        support_ = 1;
    }
    void discard_pending() {
        for (auto& f : frames_) if (f.generation) {
            native_diagnostics159::recorder().gpu_sample(f.generation, support_, Stage::Count, 0, true);
            f.generation = 0;
        }
    }
    void poll() {
        GLint disjoint = 0; glGetIntegerv(GL_GPU_DISJOINT_EXT, &disjoint);
        if (disjoint) { discard_pending(); return; }
        for (auto& f : frames_) {
            if (!f.generation) continue;
            if (f.generation != generation_ || !f.ended) { f.generation = 0; continue; }
            // Drivers can expose the end and start at different times. Never
            // read either value until both report available. Skip busy frames.
            bool ready = true;
            for (unsigned n = 0; n < phases && ready; ++n) if (f.ended & (1u << n)) {
                for (unsigned i = 0; i < 2; ++i) {
                    GLuint v = 0; available_(f.ids[n * 2 + i], GL_QUERY_RESULT_AVAILABLE_EXT, &v);
                    if (!v) { ready = false; break; }
                }
            }
            if (!ready) continue;
            std::array<std::array<GLuint64, 2>, phases> values{};
            for (unsigned n = 0; n < phases; ++n) if (f.ended & (1u << n))
                for (unsigned i = 0; i < 2; ++i) read_(f.ids[n * 2 + i], GL_QUERY_RESULT_EXT, &values[n][i]);
            glGetIntegerv(GL_GPU_DISJOINT_EXT, &disjoint);
            if (disjoint) { discard_pending(); return; }
            for (unsigned n = 0; n < phases; ++n) if (f.ended & (1u << n)) {
                const auto& t = values[n];
                native_diagnostics159::recorder().gpu_sample(f.generation, support_, stages[n],
                        t[1] - t[0], t[1] < t[0]);
            }
            f.generation = 0;
        }
    }
    void mark(Stage stage, bool begin) {
        if (!current_) return;
        for (unsigned n = 0; n < phases; ++n) if (stage == stages[n]) {
            const unsigned bit = 1u << n;
            if (begin) {
                if (current_->started & bit) return;
                current_->started |= bit;
            } else {
                if (!(current_->started & bit) || (current_->ended & bit)) return;
                current_->ended |= bit;
            }
            stamp_(current_->ids[2 * n + (begin ? 0 : 1)], GL_TIMESTAMP_EXT);
        }
    }
public:
    void begin_frame() {
        auto& recorder = native_diagnostics159::recorder();
        if (!recorder.enabled()) return;
        if (!support_) initialize();
        if (generation_ != recorder.generation()) {
            generation_ = recorder.generation();
            recorder.gpu_sample(generation_, support_, Stage::Count, 0, false);
        }
        if (support_ < 0) return;
        poll();
        for (auto& f : frames_) if (!f.generation) {
            f.generation = generation_; f.started = f.ended = 0; current_ = &f;
            native_diagnostics159::gpu_marker198 = [](Stage s, bool b) { timestamps198().mark(s, b); };
            return;
        }
        recorder.gpu_sample(generation_, support_, Stage::Count, 0, true);
    }
    void end_frame() { native_diagnostics159::gpu_marker198 = nullptr; current_ = nullptr; }
    void reset(bool haveContext) {
        end_frame();
        if (haveContext && remove_) for (auto& f : frames_) if (f.ids[0]) remove_(GLsizei(f.ids.size()), f.ids.data());
        *this = GpuTimestamps198{};
    }
};
inline GpuTimestamps198& timestamps198() { static GpuTimestamps198 t; return t; }
}}
#endif
