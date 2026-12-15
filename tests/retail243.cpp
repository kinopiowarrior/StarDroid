// The row probes use controlled inputs. Only the dedicated flows step real units and save games.
#define main original89
#include "native_ums_triggers89.cpp"
#undef main
#include <cstdio>
#include <fstream>
#include <sstream>

template<class G> static void configure243(G& g, const std::string& mode) {
    bool eud = mode=="eud" || mode=="eud242";
    bool prior = mode=="prior" || mode=="eud242";
    check(eud || prior || mode=="current", "Unexpected test profile");
    g.st.game->eud_enabled95=eud;
#ifndef SOURCE_242
    g.st.game->retail_parity243=!prior;
    check(g.stock_rules243() == (!eud && !prior), "Incorrect stock rule selection");
#endif
}
#include "compare243/count.inc"
#include "compare243/extra.inc"
#include "compare243/award.inc"
#include "compare243/boards.inc"
#include "compare243/results.inc"
#include "compare243/supply.inc"
#include "compare243/signals.inc"
#ifndef SOURCE_242
#include "compare243/flows.inc"
#endif

static int run243(char** argv) {
    const std::string mode = argv[2];
    if (mode=="supply") return supply243(argv);
    if (mode=="signals") return signals243(argv);
    if (mode=="count") return census(argv);
    if (mode=="award") return awards243(argv);
    if (mode=="boards") return boards243(argv);
    if (mode=="results") return results243(argv);
    if (mode=="extra") return secondary243(argv);
#ifndef SOURCE_242
    if (mode=="flows") return flows243(argv);
#endif
    check(mode=="dat", "Unknown test suite");
#include "compare236/init.inc"
    for (auto n : {"units","weapons","orders","sprites","images","techdata","upgrades"}) {
        a_vector<uint8_t> data;
        g.load_data_file(data, format("arr/%s.dat", n));
        std::ofstream f(std::string(argv[3])+"/"+n+".dat", std::ios::binary);
        f.write((const char*)data.data(), data.size());
        check(bool(f), "Unable to write extracted data");
    }
    return 0;
}
int main(int argc,char** argv) {
    try {
        check(argc==4, "Usage: retail243 data suite mode");
        return run243(argv);
    } catch (const std::exception& e) {
        fprintf(stderr, "Comparison failed: %s\n",e.what());
        return 1;
    }
}
