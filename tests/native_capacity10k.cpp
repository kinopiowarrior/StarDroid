#include "bwgame.h"
#include <iostream>
#include <vector>
#include <set>
#include <stdexcept>

using namespace bwgame;

static void require(bool ok, const char* msg) {
    if (!ok) throw std::runtime_error(msg);
}

int main() {
    try {
        object_container<unit_t, 10000, 17, 1700, 3400> pool;

        pool.allocation_limit = 10000;

        std::vector<unit_t*> units;
        std::set<size_t> indices;

        for (size_t i = 0; i < 10000; ++i) {
            auto* u = pool.top();

            require(u != nullptr, "Premature allocation failure");

            pool.pop();

            require(indices.insert(u->index).second,
                    "Duplicate unit index");

            require(pool.get(u->index) == u,
                    "Invalid unit lookup");

            units.push_back(u);

            if ((i + 1) % 1000 == 0)
                std::cout << "PASS allocation "
                          << i + 1 << std::endl;
        }

        require(pool.top() == nullptr,
                "Capacity exceeded");

        require(pool.size == 10000,
                "Incorrect pool size");

        require(pool.try_get(10000) == nullptr,
                "Out-of-range lookup");

        std::cout << "PASS hard capacity limit" << std::endl;

        for (auto* u : units) {
            require(pool.at(u->index) == u,
                    "Unstable unit pointer");
        }

        std::cout << "PASS stable unit pointers" << std::endl;

        for (unsigned index : {4095u, 4096u, 8191u,
                               8192u, 9999u, 10000u}) {
            unit_id id(index, 67);

            require(id.index() == index,
                    "Unit index truncated");

            require(id.generation() == 67,
                    "Generation truncated");

            std::cout << "PASS unit ID "
                      << index << std::endl;
        }

        for (size_t i = 0; i < 1000; ++i)
            pool.push(units[i]);

        std::set<size_t> recycled;

        for (size_t i = 0; i < 1000; ++i) {
            auto* u = pool.top();

            require(u != nullptr, "Recycle failed");

            pool.pop();

            require(recycled.insert(u->index).second,
                    "Duplicate recycled index");
        }

        require(pool.top() == nullptr,
                "Recycle capacity exceeded");

        std::cout << "PASS recycle 1000 slots" << std::endl;

        std::cout << "=== ALL 10K POOL TESTS PASSED ==="
                  << std::endl;

        return 0;
    }
    catch (const std::exception& e) {
        std::cerr << "FAIL: " << e.what() << std::endl;
        return 1;
    }
}
