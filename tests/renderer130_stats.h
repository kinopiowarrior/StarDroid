#ifndef STARDROID_RENDERER130_STATS_H
#define STARDROID_RENDERER130_STATS_H
#include <cstddef>
#include <new>
namespace regression130 {
struct Counters {
 unsigned long long image_requests=0,image_hd=0,image_classic_mode=0,image_intentional=0,image_offscreen=0,image_missing_asset=0,image_transient_fallback=0;
 unsigned long long sprite_gets=0,sprite_nulls=0,detail_draws=0,detail_failures=0,detail_bad_alloc=0,detail_drops=0,terrain_gets=0,terrain_nulls=0;
 unsigned long long faults=0;
};
inline thread_local Counters counters;
inline thread_local long fail_detail_growth_after=-1;
inline void maybe_fail_detail_growth(size_t used,size_t capacity){if(fail_detail_growth_after<0)return;if(used==capacity && used>=size_t(fail_detail_growth_after)){fail_detail_growth_after=-1;++counters.faults;throw std::bad_alloc();}}
}
#endif
