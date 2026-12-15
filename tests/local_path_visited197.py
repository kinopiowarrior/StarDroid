#!/usr/bin/env python3
"""Compare OpenBW's actual local-search inner functions with the captured sc4j test corpus."""
import hashlib
import json
import os
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
EXPECTED = "8f67ba219d97e17014a652847099bc876c8b90ed94167b136c033232fa17b4c0"

# The functions live inside pathfinder_find_short_path. Compile their verbatim
# bodies in a tiny driver. The wrapped insertion return only reports whether
# it completed or exited early; the production caller does not read a return.
def main():
    source = (ROOT / "native-engine/bwgame.h").read_text()
    search = source[source.index("void pathfinder_find_short_path("):]
    cache = search[search.index("\t\tstruct visited {"):search.index("\t\tauto merge_local_edge = ")]
    cache = cache.replace("(int)game_st.map_width", "256")
    mark = search[search.index("\t\tauto pf_mark_visited = "):search.index("\t\tauto pf_generate_neighbors ")]
    assert mark.rstrip().endswith("};")
    mark = mark.replace("return;", "return false;").rstrip()[:-2] + "return true; };"
    prelude = """
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <utility>
#include <vector>
template<class T> using a_vector = std::vector<T>;
struct xy { int x, y; };
struct rect { xy from, to; };
int main() {
    for (int sample = -1; sample < 1024; ++sample) {
"""
    probes = """
        if (sample == -1) {
            if (!pf_mark_visited({{10, 0}, {20, 5}})) return 1;
            if (pf_area_visited.size() != 4) return 2;
            const int boundaries[] = {0, 10, 21, 256};
            for (int i = 0; i < 4; ++i) if (pf_area_visited[i].x != boundaries[i]) return 3;
            if (pf_area_visited[1].y.size() != 1 ||
                pf_area_visited[1].y[0] != std::make_pair(0, 5) ||
                !pf_area_visited[0].y.empty() || !pf_area_visited[2].y.empty()) return 4;
            continue;
        }
        for (int operation = 0; operation < 64; ++operation) {
            const int left = (17 * sample + 37 * operation) % 240;
            const int top = (11 * sample + 53 * operation) % 240;
            const int right = left + (sample + 13 * operation) % 17;
            const int bottom = top + (3 * sample + 7 * operation) % 17;
            std::putchar(pf_mark_visited({{left, top}, {right, bottom}}) ? 1 : 0);
            for (int i = 0; i < 3; ++i) std::putchar(0);
            for (int probe = 0; probe < 8; ++probe) {
                const xy pos{(left + probe % 4 + 255) % 256, (top + probe / 4 + 255) % 256};
                std::putchar(pf_remove_visited_flags(pos, 255));
            }
        }
    }
}
"""
    with tempfile.TemporaryDirectory() as name:
        temp = Path(name)
        src = temp / "probe.cpp"
        exe = temp / "probe"
        src.write_text(prelude + cache + mark + probes)
        compiler = sys.argv[1:] or [os.getenv("CXX", "c++")]
        subprocess.run([*compiler, "-std=c++17", "-O2", src, "-o", exe], check=True)
        data = subprocess.check_output([exe])
    digest = hashlib.sha256(data).hexdigest()
    if len(data) != 786432 or digest != EXPECTED:
        raise ValueError(f"Unexpected captured records: {len(data)} bytes, SHA-256 {digest}")
    print(json.dumps({"cases": 1024, "rectangleInsertions": 65536, "directionProbes": 524288,
                      "bandBoundaries": [0,10,21,256], "sha256": digest}))

if __name__ == "__main__":
    main()
