#include "rar_extract.h"
#include <iostream>
#include <string>
#include <vector>
int main(int argc, char** argv) {
    if (argc < 3) return 2;
    stardroid::archive::Limits limits;
    std::vector<std::string> volumes;
    std::string selection, output = argv[1];
    uint64_t cancel_at = UINT64_MAX;
    for (int i = 2; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--max-file") limits.file = std::stoull(argv[++i]);
        else if (arg == "--max-expanded") limits.expanded = std::stoull(argv[++i]);
        else if (arg == "--max-entries") limits.entries = std::stoull(argv[++i]);
        else if (arg == "--cancel-at") cancel_at = std::stoull(argv[++i]);
        else if (arg == "--select") selection = argv[++i];
        else volumes.push_back(arg);
    }
    size_t polls = 0;
    stardroid::archive::Callbacks callback;
    callback.accept = [&](const std::string& path, uint64_t size) {
        std::cout << "ENTRY\t" << size << "\t" << path << "\n";
        return selection.empty() || path.find(selection) != std::string::npos;
    };
    callback.progress = [&](uint64_t done, int64_t) { ++polls; return done < cancel_at; };
    auto result = stardroid::archive::extract_rar(volumes, output, limits, callback);
    std::cout << "RESULT\t" << result.success << "\t" << result.cancelled << "\t" << result.files << "\t" << result.entries << "\t" << result.volumes << "\t" << result.bytes << "\t" << result.written << "\t" << polls << "\t" << result.error << "\n";
    return result.success ? 0 : 1;
}
