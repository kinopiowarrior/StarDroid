#include <filesystem>
#include <iostream>
#include <string>
#include RAR_STORAGE_IMPLEMENTATION

int main(int argc, char** argv) {
    if (argc != 4) return 2;
    namespace fs = std::filesystem;
    fs::path output = argv[1];
    std::string mode = argv[3];
#ifdef RAR_STORAGE_FINAL170
    if (mode == "diagnostic") {
        std::string path = "Maps/";
        for (int i = 0; i < 200; ++i) path += "\xF0\x9F\x8C\x9F";
        auto message = stardroid::archive::output_error("Cannot create a RAR output folder", ENOSPC, -1, path);
        if (message.size() > 450 || message.find("\\xF0\\x9F\\x8C\\x9F") == std::string::npos || message.find("...") == std::string::npos)
            return 3;
        for (unsigned char c : message) if (c < 32 || c >= 127) return 4;
        std::cout << "RESULT\t1\t0\t" << message << '\n';
        return 0;
    }
#endif
    bool changed = false;
    stardroid::archive::Callbacks callbacks;
    callbacks.accept = [&](const std::string& path, uint64_t) {
        if (!changed && path.find('/') != std::string::npos) {
            changed = true;
            if (mode == "evict") fs::remove_all(output);
            if (mode == "replace") {
                fs::remove_all(output);
                fs::create_directory(output);
            }
            if (mode == "symlink") {
                fs::create_directory_symlink(output.parent_path() / "outside", output / path.substr(0, path.find('/')));
            }
            if (mode == "existing") fs::create_directories((output / path).parent_path());
        }
        return true;
    };
    callbacks.progress = [](uint64_t, int64_t) { return true; };
    auto result = stardroid::archive::extract_rar({argv[2]}, output.string(), {}, callbacks);
    std::cout << "RESULT\t" << result.success << "\t" << result.files << "\t" << result.error << '\n';
    return result.success ? 0 : 1;
}
