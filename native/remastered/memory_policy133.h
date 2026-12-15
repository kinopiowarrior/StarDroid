#ifndef STARDROID_MEMORY_POLICY133_H
#define STARDROID_MEMORY_POLICY133_H

#include <atomic>
#include <cstddef>

namespace stardroid { namespace remastered { namespace live {

// These values also cross the Java/native boundary. The device tier survives
// Classic mode, but the active profile admits no retained HD art in Classic.
enum MemoryProfile133 { CLASSIC133 = 0, BASE133 = 1, EXPANDED133 = 2 };
struct MemoryLimits133 {
    size_t sprite_bytes, terrain_bytes, gpu_bytes, foliage_bytes;
};
inline constexpr MemoryLimits133 memory_limits133(int profile) {
    return profile == EXPANDED133 ? MemoryLimits133{256u<<20,48u<<20,256u<<20,12u<<20} :
           profile == BASE133 ? MemoryLimits133{128u<<20,24u<<20,96u<<20,12u<<20} :
           MemoryLimits133{0,0,0,0};
}
inline std::atomic<int> active_memory_profile133{BASE133};
inline int configured_hd_profile133 = BASE133; // Protected by loader_mutex.
inline int memory_profile133() { return active_memory_profile133.load(std::memory_order_relaxed); }

}}}
#endif
