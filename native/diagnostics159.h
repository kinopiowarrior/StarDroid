#ifndef STARDROID_DIAGNOSTICS159_H
#define STARDROID_DIAGNOSTICS159_H

// Presentation-only, explicitly enabled evidence. No pointers to game state,
// files, game assets or network packets are retained by the recorder.
#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <limits>
#include <mutex>
#include <new>
#include <string>

namespace native_diagnostics159 {
enum class Stage : unsigned { Simulation, World, Terrain, Sprites, Fog, AssetDecode, Count };
enum class Code : unsigned { SlowStage, UnitNoProgress, OrderSwitches, AiWait };
inline const char* stage_name(Stage stage) {
    static const char* names[] = {"simulation", "world", "terrain", "sprites", "fog", "asset_decode"};
    return unsigned(stage) < unsigned(Stage::Count) ? names[unsigned(stage)] : "unknown";
}
inline const char* code_name(Code code) {
    switch (code) {
        case Code::SlowStage: return "slow_stage";
        case Code::UnitNoProgress: return "unit_no_progress_hint";
        case Code::OrderSwitches: return "order_switches_hint";
        case Code::AiWait: return "ai_wait_hint";
    }
    return "unknown";
}
inline uint64_t clock_ns() {
    return uint64_t(std::chrono::duration_cast<std::chrono::nanoseconds>(
        std::chrono::steady_clock::now().time_since_epoch()).count());
}
inline uint64_t add_saturated(uint64_t a, uint64_t b) {
    return b > std::numeric_limits<uint64_t>::max() - a ? std::numeric_limits<uint64_t>::max() : a + b;
}
struct Event {
    uint64_t elapsed_ms = 0;
    int64_t frame = -1;
    Code code = Code::SlowStage;
    Stage stage = Stage::World;
    int owner = -1;
    uint32_t object = 0;
    int64_t a = 0, b = 0, c = 0, d = 0;
};
struct Totals { uint64_t count = 0, us = 0, max_us = 0, suppressed = 0, last_ns = 0; };
class Recorder {
    static constexpr size_t capacity = 128;
    std::atomic<bool> recording_{false};
    std::atomic<uint64_t> generation_{1};
    mutable std::mutex mutex_;
    std::array<Event, capacity> events_{};
    std::array<Totals, unsigned(Stage::Count)> totals_{};
    struct GpuTotal { uint64_t count=0, ns=0, max_ns=0; };
    std::array<GpuTotal, unsigned(Stage::Count)> gpu_{};
    int gpu_status_ = 0;
    uint64_t gpu_dropped_ = 0;
    size_t next_ = 0, size_ = 0;
    uint64_t overwritten_ = 0, origin_ns_ = 0;
    std::array<uint64_t, 4> hint_window_{}, hint_count_{}, hint_suppressed_{};
    void push_locked(Event e, uint64_t now) {
        e.elapsed_ms = now >= origin_ns_ ? (now - origin_ns_) / 1000000 : 0;
        events_[next_] = e;
        next_ = (next_ + 1) % capacity;
        if (size_ < capacity) ++size_; else ++overwritten_;
    }
public:
    bool enabled() const noexcept { return recording_.load(std::memory_order_relaxed); }
    uint64_t generation() const noexcept { return generation_.load(std::memory_order_relaxed); }
    void set_enabled(bool on) {
        std::lock_guard<std::mutex> lock(mutex_);
        if (on == recording_.load(std::memory_order_relaxed)) return;
        recording_.store(false, std::memory_order_relaxed);
        generation_.fetch_add(1, std::memory_order_relaxed);
        if (on) {
            next_ = size_ = 0; overwritten_ = 0; totals_ = {}; gpu_ = {}; gpu_status_ = 0; gpu_dropped_ = 0;
            hint_window_ = {}; hint_count_ = {}; hint_suppressed_ = {};
            origin_ns_ = clock_ns();
        }
        // Stopping retains the bounded evidence until the next recording starts.
        recording_.store(on, std::memory_order_relaxed);
    }
    void duration(Stage stage, int64_t frame, uint64_t us, uint64_t generation,
                  uint64_t now = clock_ns()) noexcept {
        if (!enabled() || unsigned(stage) >= unsigned(Stage::Count)) return;
        try {
            std::lock_guard<std::mutex> lock(mutex_);
            if (!enabled() || generation != this->generation()) return;
            auto& t = totals_[unsigned(stage)];
            t.count = add_saturated(t.count, 1); t.us = add_saturated(t.us, us);
            if (us > t.max_us) t.max_us = us;
            const uint64_t threshold = stage == Stage::AssetDecode ? 20000 : stage == Stage::World ? 16000 : 8000;
            if (us < threshold) return;
            // At most one event per stage per wall-clock second; totals retain
            // every measured call and the maximum even when details are capped.
            if (t.last_ns && now >= t.last_ns && now - t.last_ns < 1000000000) { ++t.suppressed; return; }
            t.last_ns = now;
            Event e; e.frame = frame; e.stage = stage;
            e.a = int64_t(us > uint64_t(INT64_MAX) ? INT64_MAX : us);
            push_locked(e, now);
        } catch (...) {} // Diagnostics must never interrupt rendering or simulation.
    }
    void hint(Code code, int64_t frame, int owner, uint32_t object,
              int64_t a, int64_t b, int64_t c = 0, int64_t d = 0) noexcept {
        if (!enabled() || code == Code::SlowStage || unsigned(code) >= hint_window_.size()) return;
        try {
            std::lock_guard<std::mutex> lock(mutex_);
            if (!enabled()) return;
            const uint64_t now = clock_ns(); const unsigned index = unsigned(code);
            if (now < hint_window_[index] || now - hint_window_[index] >= 1000000000) {
                hint_window_[index] = now; hint_count_[index] = 0;
            }
            if (hint_count_[index] >= 8) { ++hint_suppressed_[index]; return; }
            ++hint_count_[index];
            Event e; e.code = code; e.frame = frame; e.owner = owner; e.object = object;
            e.a = a; e.b = b; e.c = c; e.d = d;
            push_locked(e, now);
        } catch (...) {}
    }
    void gpu_sample(uint64_t generation, int status, Stage stage, uint64_t ns, bool discarded) noexcept {
        std::lock_guard<std::mutex> lock(mutex_);
        if (!enabled() || generation != this->generation()) return;
        gpu_status_ = status;
        if (discarded) gpu_dropped_ = add_saturated(gpu_dropped_, 1);
        if (stage == Stage::Count || discarded) return;
        auto& total = gpu_[unsigned(stage)];
        total.count = add_saturated(total.count, 1);
        total.ns = add_saturated(total.ns, ns);
        total.max_ns = std::max(total.max_ns, ns);
    }
    std::string report() const {
        std::lock_guard<std::mutex> lock(mutex_);
        std::string result = enabled() ? "Native diagnostic recording: ON\n" : "Native diagnostic recording: OFF\n";
        result += "Local bounded history; hints are not confirmed bugs. Durations are wall-clock microseconds; ages are simulation frames. Nested stages overlap.\n";
        char row[512];
        std::snprintf(row, sizeof(row), "Retained events: %zu/128; overwritten: %llu\n", size_, (unsigned long long)overwritten_);
        result += row;
        std::snprintf(row, sizeof(row), "GPU phase timestamps: %s, dropped=%llu\n",
            gpu_status_ == 1 ? "available" : gpu_status_ < 0 ? "unsupported" : "unsampled", (unsigned long long)gpu_dropped_);
        result += row;
        if (gpu_status_ == 1) result += "GPU samples measure issued commands. Deferred batches count in the phase that submits them.\n";
        for (unsigned i = 0; i < gpu_.size(); ++i) {
            const auto& t = gpu_[i];
            if (!t.count) continue;
            std::snprintf(row, sizeof(row), "GPU %s: samples=%llu mean_us=%.3f max_us=%.3f\n",
                stage_name(Stage(i)), (unsigned long long)t.count, double(t.ns) / double(t.count) / 1000.0,
                double(t.max_ns) / 1000.0);
            result += row;
        }
        std::snprintf(row, sizeof(row), "Hint rate limits: movement=%llu order=%llu AI=%llu suppressed\n",
            (unsigned long long)hint_suppressed_[1], (unsigned long long)hint_suppressed_[2], (unsigned long long)hint_suppressed_[3]);
        result += row;
        for (unsigned i = 0; i < unsigned(Stage::Count); ++i) {
            const auto& t = totals_[i]; if (!t.count) continue;
            std::snprintf(row, sizeof(row), "Stage %s: calls=%llu mean_us=%llu max_us=%llu rate_limited=%llu\n",
                stage_name(Stage(i)), (unsigned long long)t.count, (unsigned long long)(t.us / t.count),
                (unsigned long long)t.max_us, (unsigned long long)t.suppressed);
            result += row;
        }
        for (size_t n = 0; n < size_; ++n) {
            const auto& e = events_[(next_ + capacity - size_ + n) % capacity];
            // Only enums and integers enter JSON; game names/text cannot inject rows.
            std::snprintf(row, sizeof(row), "{\"schema\":159,\"ms\":%llu,\"frame\":%lld,\"event\":\"%s\",\"stage\":\"%s\",\"owner\":%d,\"id\":%u,\"a\":%lld,\"b\":%lld,\"c\":%lld,\"d\":%lld}\n",
                (unsigned long long)e.elapsed_ms, (long long)e.frame, code_name(e.code), stage_name(e.stage),
                e.owner, e.object, (long long)e.a, (long long)e.b, (long long)e.c, (long long)e.d);
            result += row;
        }
        return result;
    }
};
inline Recorder& recorder() {
    // Android's libc++ destroys mutexes. A function-local Recorder destructor
    // would run before global HD packs join their late decoding workers. Keep
    // the sink alive for the process lifetime in fixed storage, without a heap
    // allocation or an exit-time destructor; static initialization is thread-safe.
    alignas(Recorder) static unsigned char storage[sizeof(Recorder)];
    static Recorder* const value = ::new (static_cast<void*>(storage)) Recorder();
    return *value;
}
inline bool enabled() noexcept { return recorder().enabled(); }
// Set only on the render thread while a sampled GLES frame is in flight.
using GpuMarker198 = void(*)(Stage, bool);
inline thread_local GpuMarker198 gpu_marker198 = nullptr;
class Scope {
    Stage stage_; int64_t frame_; uint64_t generation_ = 0, start_ = 0;
public:
    explicit Scope(Stage stage, int64_t frame = -1) noexcept : stage_(stage), frame_(frame) {
        if (enabled()) { generation_ = recorder().generation(); start_ = clock_ns(); if (gpu_marker198) gpu_marker198(stage_, true); }
    }
    ~Scope() noexcept {
        if (!start_) return;
        if (gpu_marker198) gpu_marker198(stage_, false);
        const uint64_t now = clock_ns();
        recorder().duration(stage_, frame_, now >= start_ ? (now - start_) / 1000 : 0, generation_, now);
    }
    Scope(const Scope&) = delete;
    Scope& operator=(const Scope&) = delete;
};
} // namespace native_diagnostics159
#endif
