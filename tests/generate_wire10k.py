from pathlib import Path

source = Path("native/multiplayer.h").read_text()
start = source.index("static void net_validate(")
end = source.index("static void configured_init(", start)
validator = source[start:end]

header = r"""
#include "bwgame.h"
#include "actions.h"
#include <iostream>
#include <vector>
#include <stdexcept>

using namespace bwgame;

struct MockUI {
    struct { bool team_game = false; } game_st;
    struct { int game_type = 0; } rep;
};

struct MockCampaign {
    bool eud101_valid_chat_mode101(int) { return true; }
};

static MockUI* g_ui = nullptr;
static MockCampaign* g_campaign = nullptr;
"""

test = r"""
static void check_packet(unsigned op, uint32_t raw, bool expected) {
    size_t n = op <= 202 ? 6 :
               op == 203 ? 12 :
               op == 204 ? 13 : 5;

    std::vector<uint8_t> p(n + 2, 0);
    p[0] = uint8_t(n);
    p[2] = uint8_t(op);

    if (op <= 202) p[3] = 1;

    size_t at = op <= 202 ? 4 :
                op <= 204 ? 7 : 3;

    for (int k = 0; k < 4; ++k)
        p[at+k] = uint8_t(raw >> (8*k));

    bool accepted = true;

    try {
        net_validate(p.data(), p.size());
    } catch (...) {
        accepted = false;
    }

    if (accepted != expected)
        throw std::runtime_error("Unexpected validation result");
}

int main() {
    try {
        for (unsigned op = 200; op <= 205; ++op) {
            for (unsigned index : {
                1u, 1700u, 3400u, 4095u, 4096u,
                8191u, 8192u, 9999u, 10000u
            }) {
                for (unsigned gen : {0u, 67u, 131071u}) {
                    unit_id id(index, gen);
                    check_packet(op, id.raw_value, true);
                }
            }

            check_packet(op, unit_id(10001, 67).raw_value, false);
            check_packet(op, unit_id(16383, 67).raw_value, false);
            check_packet(op, 0x80000001u, false);

            std::cout << "PASS opcode " << op << std::endl;
        }

        std::cout << "=== ALL 180 WIRE TESTS PASSED ==="
                  << std::endl;

        return 0;
    } catch (const std::exception& e) {
        std::cerr << "FAIL: " << e.what() << std::endl;
        return 1;
    }
}
"""

Path("tests/native_wire10k.cpp").write_text(
    header + validator + test, encoding="utf-8"
)

print("CREATED tests/native_wire10k.cpp")

