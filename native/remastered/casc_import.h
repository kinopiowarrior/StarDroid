#ifndef STARDROID_REMASTERED_CASC_IMPORT_H
#define STARDROID_REMASTERED_CASC_IMPORT_H
#include <cstddef>
#include <cstdint>
#include <functional>
#include <string>
namespace stardroid { namespace remastered {
struct ImportResult {
    bool success = false;
    bool cancelled = false;
    std::string error;
    size_t files = 0;
    uint64_t bytes = 0;
    size_t sprite_files = 0;
};
// Return false to cancel. Callbacks run synchronously on the importing thread.
using ImportProgress = std::function<bool(size_t, size_t, uint64_t, uint64_t, const std::string&)>;
// Input is an installation directory containing .build.info and Data/.
// Output must be a fresh empty private staging directory. This function never
// changes the active graphics generation; callers validate then activate it.
// Imported relative paths are lowercase; ANIM sprite files live at output root.
ImportResult import_installation(const std::string& input_root,
    const std::string& output_root, const ImportProgress& progress = {});
}}
#endif
