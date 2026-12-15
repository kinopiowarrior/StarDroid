// Synthetic CASC adapter: exercise the production importer without game data.
#include "../native/remastered/casc_import.h"
#include "CascLib.h"
#include <algorithm>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <map>
#include <stdexcept>
#include <string>
#include <vector>
namespace fs = std::filesystem;
struct Asset {
    std::string name, bytes;
    bool available = true, no_keys = false, no_content_key = false;
    int size_delta = 0;
};
static std::vector<Asset> assets;
static std::map<std::string, uint64_t> keys;
static size_t cursor;
static int checks;
struct Open { Asset* asset; size_t offset = 0; };
static void check(bool condition, const std::string& name) {
    if (!condition) throw std::runtime_error(name);
    ++checks;
}
static void found(PCASC_FIND_DATA data) {
    const auto& asset = assets[cursor];
    std::memset(data, 0, sizeof(*data));
    check(asset.name.size() < sizeof(data->szFileName), "fixture path size");
    std::strcpy(data->szFileName, asset.name.c_str());
    data->NameType = CascNameFull;
    data->FileSize = asset.bytes.size() + asset.size_delta;
    data->bFileAvailable = asset.available;
    if (!asset.no_keys) {
        auto inserted = keys.emplace(asset.bytes, keys.size() + 1);
        uint64_t id = inserted.first->second;
        for (int i = 0; i < 8; ++i) {
            if (!asset.no_content_key) data->CKey[i] = uint8_t(id >> (8 * i));
            data->EKey[i] = uint8_t(id >> (8 * i));
        }
        data->EKey[15] = 1;
    }
}
extern "C" bool WINAPI CascOpenStorage(LPCTSTR, DWORD, HANDLE* storage) { *storage = &assets; return true; }
extern "C" bool WINAPI CascCloseStorage(HANDLE) { return true; }
extern "C" HANDLE WINAPI CascFindFirstFile(HANDLE, LPCSTR, PCASC_FIND_DATA data, LPCTSTR) {
    cursor = 0; if (assets.empty()) return INVALID_HANDLE_VALUE; found(data); return &cursor;
}
extern "C" bool WINAPI CascFindNextFile(HANDLE, PCASC_FIND_DATA data) {
    if (++cursor >= assets.size()) return false;
    found(data);
    return true;
}
extern "C" bool WINAPI CascFindClose(HANDLE) { return true; }
extern "C" bool WINAPI CascOpenFile(HANDLE, const void* name, DWORD, DWORD flags, HANDLE* file) {
    check((flags & CASC_STRICT_DATA_CHECK) != 0, "strict CASC data verification retained");
    for (auto& asset : assets) if (asset.name == static_cast<const char*>(name) && asset.available) {
        *file = new Open{&asset}; return true;
    }
    return false;
}
extern "C" bool WINAPI CascCloseFile(HANDLE file) { delete static_cast<Open*>(file); return true; }
extern "C" bool WINAPI CascGetFileSize64(HANDLE file, PULONGLONG size) {
    *size = static_cast<Open*>(file)->asset->bytes.size(); return true;
}
extern "C" bool WINAPI CascReadFile(HANDLE file, void* data, DWORD request, PDWORD size) {
    auto& f = *static_cast<Open*>(file);
    *size = std::min<size_t>(request, f.asset->bytes.size() - f.offset);
    std::memcpy(data, f.asset->bytes.data() + f.offset, *size); f.offset += *size; return true;
}
static std::string read(const fs::path& path) {
    std::ifstream in(path, std::ios::binary);
    return {std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()};
}
static std::vector<Asset> base() {
    std::vector<Asset> result = {{"images.rel", "sprite-index"}, {"hd2/anim/main_000.anim", "unit-sprite"}};
    for (const char* tile : {"badlands", "platform", "install", "ashworld", "jungle", "desert", "ice", "twilight"})
        result.push_back({std::string("hd2/tileset/") + tile + ".dds.vr4", std::string("terrain-") + tile});
    return result;
}
static stardroid::remastered::ImportResult run(const fs::path& work, const std::string& name,
    const std::string& locale = "enUS", const stardroid::remastered::ImportProgress& progress = {}) {
    auto input = work / (name + "-input"); fs::create_directories(input);
    std::ofstream(input / ".build.info") << "Active!DEC:1|Tags!STRING:0\n1|" << locale << " text " << locale << " speech\n";
    return stardroid::remastered::import_installation(input.string(), (work / name).string(), progress);
}
int main(int argc, char** argv) {
    try {
        check(argc >= 2, "work directory"); fs::path work = argv[1]; fs::create_directories(work);
        int scenarios = 0;
        // Real logical namespace overlap: the old importer rejected this even
        // though each source path and payload is valid and distinct.
        std::vector<Asset> variants = {
            {"sd/rez/network.json", "base-SD"},
            {"locales/enus/assets/rez/network.json", "localized-shared"},
            {"locales/enus/assets/sd/rez/network.json", "localized-SD"}};
        if (argc == 3 && std::string(argv[2]) == "--probe") {
            assets = base(); assets.insert(assets.end(), variants.begin(), variants.end());
            auto result = run(work, "overlap");
            std::cout << (result.success ? "SUCCESS" : result.error) << '\n';
            return result.success ? 0 : 4;
        }
        std::vector<int> order = {0, 1, 2};
        do {
            auto name = "priority-" + std::to_string(scenarios++);
            assets = base(); for (int index : order) assets.push_back(variants[index]);
            auto result = run(work, name); check(result.success, name + ": " + result.error);
            check(read(work/name/"classic/rez/network.json") == "localized-SD", name + " selected SD variant");
            check(read(work/name/"locales/enus/assets/rez/network.json") == "localized-shared", "shared locale preserved");
            check(read(work/name/"locales/enus/assets/sd/rez/network.json") == "localized-SD", "raw SD locale preserved");
        } while (std::next_permutation(order.begin(), order.end()));
        assets = base(); assets.insert(assets.end(), variants.begin(), variants.end());
        assets.push_back({"locales/dede/assets/rez/network.json", "German"});
        assets.push_back({"locales/dede/assets/sd/rez/network.json", "German-SD", false});
        auto result = run(work, "locale", "deDE"); ++scenarios;
        check(result.success, result.error); check(read(work/"locale/classic/rez/network.json") == "German", "installed locale fallback");
        assets = base(); assets.push_back({"parallax/star.spk", "HD-metadata"});
        assets.push_back({"sd/tileset/platform.spk", "Classic-star-pixels"});
        result = run(work, "stars"); ++scenarios;
        check(result.success, result.error); check(read(work/"stars/classic/parallax/star.spk") == "Classic-star-pixels", "Classic stars preserved");
        // Identical object aliases are safe; unproven or conflicting records
        // must still fail even when their normalized paths and sizes match.
        for (int test = 0; test < 10; ++test) {
            const auto name = "alias-" + std::to_string(test); assets = base();
            const bool graphic = test >= 6;
            Asset first{graphic ? "hd2/game/status.dds" : "arr/units.dat", "same-content"};
            Asset second{graphic ? "HD2/GAME/STATUS.DDS" : "ARR/UNITS.DAT", "same-content"};
            if (test == 1 || test == 7) second.bytes = "evil-content"; // Equal length, different content key.
            if (test == 2) second.size_delta = 1;
            if (test == 3 || test == 8) first.no_keys = second.no_keys = true;
            if (test == 4 || test == 9) first.no_content_key = second.no_content_key = true;
            if (test == 5) second.no_content_key = true; // One absent content key is not proof of identity.
            assets.push_back(first); assets.push_back(second);
            const bool success = test == 0 || test == 4 || test == 6 || test == 9;
            result = run(work, name); ++scenarios;
            check(result.success == success, name + ": " + result.error);
            if (success) {
                check(read(work/name/(graphic ? "hd2/game/status.dds" : "classic/arr/units.dat")) == "same-content", "alias bytes retained");
                check(result.files == 11, "aliases counted once");
            } else {
                check(result.error.find("conflicting") != std::string::npos, "genuine conflict rejected");
                check(!fs::exists(work/name), "conflict rejected before output writes");
            }
        }
        assets = base(); assets.push_back({"arr/../escape.dat", "not-allowed"});
        result = run(work, "traversal"); ++scenarios;
        check(!result.success && result.error.find("invalid graphics path") != std::string::npos, "traversal rejected");
        check(!fs::exists(work/"escape.dat") && !fs::exists(work/"traversal"), "no traversal output");
        assets = base(); result = run(work, "cancel", "enUS", [](size_t, size_t, uint64_t, uint64_t, const std::string&) { return false; }); ++scenarios;
        check(result.cancelled && !result.success && !fs::exists(work/"cancel"), "cancellation preserved");
        assets = base(); assets.push_back({"sd/smk/starintr.webm", "shared-movie"});
        assets.push_back({"locales/dede/assets/sd/smk/starintr.webm", "German-movie"});
        result = run(work, "movies", "deDE"); ++scenarios;
        check(result.success, result.error); check(read(work/"movies/classic-webm/smk/starintr.webm") == "German-movie", "localized movie retained");
        std::cout << "{\"passed\":true,\"scenarios\":" << scenarios << ",\"checks\":" << checks << "}\n";
    } catch (const std::exception& error) { std::cerr << error.what() << '\n'; return 1; }
}
