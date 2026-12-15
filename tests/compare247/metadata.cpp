// Writes only the pre-existing terrain rule deltas for the optional SC4J reader.
// No simulation output, map-specific entries, art or replay state are read.
#include <array>
#include <cstdint>
#include <fstream>
#include <cstddef>
#include "terrain_compat110.h"
int main(int argc,char**argv) {
    if(argc!=2)return 2;
    std::ofstream f(argv[1],std::ios::binary);
    auto put=[&](uint64_t v,int n){for(int i=n-1;i>=0;--i)f.put(char(v>>(i*8)));};
    for(const auto& d:bwgame::terrain_compat110::definitions) {
        put(d.cv5_hash,8);put(d.vf4_hash,8);
        put(d.classic_groups,2);put(d.modern_groups,2);put(d.classic_megatiles,2);
        put(d.group_count,2);put(d.megatile_count,2);
        for(size_t i=0;i<d.group_count;++i) {
            auto& g=d.groups[i];put(g.index,2);put(g.flags,2);
            for(auto v:g.megatiles)put(v,2);
        }
        for(size_t i=0;i<d.megatile_count;++i)
            for(auto v:d.megatiles[i].flags)put(v,2);
    }
    f.close();return f?0:1;
}
