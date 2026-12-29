#include "bwgame.h"
#include <iostream>
#include <stdexcept>
#include <cstdint>

using namespace bwgame;

int main() {
    uint64_t checks = 0;

    for (unsigned index : {
        1u, 1700u, 3400u, 4095u, 4096u,
        8191u, 8192u, 9999u, 10000u
    }) {
        for (unsigned gen = 0; gen < 131072u; ++gen) {
            unit_id id(index, gen);

            if (id.index() != index)
                throw std::runtime_error("Index mismatch");

            if (id.generation() != gen)
                throw std::runtime_error("Generation mismatch");

            if (id.raw_value > 0x7fffffffu)
                throw std::runtime_error("Invalid signed range");

            unit_id next(index, (gen + 1) % 131072u);

            if (id.raw_value == next.raw_value)
                throw std::runtime_error("Generation collision");

            ++checks;
        }

        std::cout << "PASS index " << index << std::endl;
    }

    std::cout << "PASS " << checks
              << " ID generation cases" << std::endl;

    std::cout << "=== GENERATION TEST PASSED ==="
              << std::endl;

    return 0;
}
