#pragma once
#include <cstdint>
#include <functional>
#include <string>
#include <vector>
namespace stardroid { namespace archive {
struct Limits {
    uint64_t expanded = UINT64_C(32) * 1024 * 1024 * 1024;
    uint64_t file = UINT64_C(8) * 1024 * 1024 * 1024;
    size_t entries = 100000;
};
struct Callbacks {
    std::function<bool(const std::string&, uint64_t)> accept;
    // Total is -1 until the single-pass stream is complete. Includes ignored files.
    std::function<bool(uint64_t, int64_t)> progress;
};
struct Result {
    bool success = false, cancelled = false;
    size_t files = 0, entries = 0, volumes = 0;
    uint64_t bytes = 0, written = 0;
    std::string error;
};
// All source volumes must be staged regular files in the same private directory,
// in first-volume order. The output must be an existing empty private directory.
// Failure removes every file created in output. No game installation is modified.
Result extract_rar(const std::vector<std::string>& volumes, const std::string& output,
                   const Limits& limits, const Callbacks& callbacks);
}}
