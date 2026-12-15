#pragma once
#include <algorithm>
#include <cerrno>
#include <cstdint>
#include <cstring>
#include <fcntl.h>
#include <iterator>
#include <string>
#include <sys/stat.h>
#include <unistd.h>
#include <vector>

// Presentation-only local assets. These paths never enter the core data
// loader, map checksum, EUD archive emulation or simulation state.
namespace content_languages149 {
inline constexpr const char* locales[] = {"enus", "ruru", "dede", "eses", "esmx", "frfr", "itit",
    "plpl", "ptbr", "kokr", "jajp", "zhcn", "zhtw"};

struct Selection {
    std::string generation;
    std::vector<std::string> text, media, preferred_core_unit_files;
};
static Selection selected;

inline std::vector<std::string> canonical(const std::vector<std::string>& values) {
    std::vector<std::string> result;
    for (auto value : values) {
        if (value.size() != 4) continue;
        bool valid = true;
        for (char& c : value) {
            if (c >= 'A' && c <= 'Z') c = char(c + ('a' - 'A'));
            if (c < 'a' || c > 'z') valid = false;
        }
        if (valid && std::find(std::begin(locales), std::end(locales), value) != std::end(locales) &&
            std::find(result.begin(), result.end(), value) == result.end())
            result.push_back(std::move(value));
        if (result.size() == 32) break;
    }
    return result;
}

inline bool configure(std::string generation, const std::vector<std::string>& text,
                      const std::vector<std::string>& media,
                      const std::vector<std::string>& preferred_core_unit_files = {}) {
    while (!generation.empty() && generation.back() == '/') generation.pop_back();
    if (!generation.empty() && (generation.front() != '/' || generation.find('\0') != std::string::npos))
        generation.clear();
    Selection next{std::move(generation), canonical(text), canonical(media), preferred_core_unit_files};
    std::sort(next.preferred_core_unit_files.begin(),next.preferred_core_unit_files.end());
    if (next.generation == selected.generation && next.text == selected.text && next.media == selected.media &&
            next.preferred_core_unit_files == selected.preferred_core_unit_files)
        return false;
    selected = std::move(next);
    return true;
}

inline std::string audio_path(const char* name) {
    if (!name) return {};
    std::string result;
    for (const unsigned char* p = reinterpret_cast<const unsigned char*>(name); *p; ++p) {
        if (result.size() >= 1024 || *p < 32 || *p == ':' || *p == 127) return {};
        unsigned char c = *p;
        if (c == '\\') c = '/';
        if (c >= 'A' && c <= 'Z') c += 'a' - 'A';
        result.push_back(char(c));
    }
    if (result.compare(0, 6, "sound/") && result.compare(0, 9, "campaign/")) return {};
    for (size_t start = 0; start < result.size();) {
        size_t end = result.find('/', start);
        if (end == std::string::npos) end = result.size();
        if (end == start || result.compare(start, end - start, ".") == 0 ||
            result.compare(start, end - start, "..") == 0) return {};
        start = end + 1;
    }
    if (result.size() < 5) return {};
    const auto suffix = result.substr(result.size() - 4);
    return suffix == ".wav" || suffix == ".ogg" ? result : std::string();
}

template<class Bytes> bool file(const std::string& path, Bytes& out) {
    struct Handle { int fd; ~Handle() { if (fd >= 0) ::close(fd); } } handle{
        ::open(path.c_str(), O_RDONLY | O_CLOEXEC | O_NOFOLLOW)};
    if (handle.fd < 0) return false;
    struct stat status{};
    constexpr uint64_t limit = 128u * 1024u * 1024u;
    if (fstat(handle.fd, &status) || !S_ISREG(status.st_mode) ||
        status.st_size <= 0 || uint64_t(status.st_size) > limit) return false;
    Bytes bytes(size_t(status.st_size));
    size_t position = 0;
    while (position < bytes.size()) {
        const auto amount = ::read(handle.fd, bytes.data() + position, bytes.size() - position);
        if (amount < 0 && errno == EINTR) continue;
        if (amount <= 0) return false;
        position += size_t(amount);
    }
    // Modern localized assets can contain Ogg audio, even behind a WAV name.
    // The existing bounded decoder handles both formats after lookup.
    if (!((bytes.size() >= 12 && !memcmp(bytes.data(), "RIFF", 4) && !memcmp(bytes.data() + 8, "WAVE", 4)) ||
          (bytes.size() >= 4 && !memcmp(bytes.data(), "OggS", 4)))) return false;
    out = std::move(bytes);
    return true;
}

// Called once per mounted catalog mission/generation. Older imports can lack
// a bundle hash binding. Compare with original installed CHKs when available
// so user-edited campaign scenarios can keep their embedded recordings.
template<class Bytes> bool stock_scenario(const std::string& prefix, const Bytes& scenario) {
    if (selected.generation.empty() || selected.media.empty() || prefix.empty() || scenario.empty()) return false;
    bool evidence = false;
    char buffer[8192];
    for (const auto* locale : locales) for (const auto* variant : {"sd/", "", "hd2/"}) {
        const auto name = selected.generation + "/locales/" + locale + "/assets/" + variant + prefix + "staredit/scenario.chk";
        struct Handle { int fd; ~Handle() { if (fd >= 0) ::close(fd); } } in{
            ::open(name.c_str(), O_RDONLY | O_CLOEXEC | O_NOFOLLOW)};
        struct stat status{};
        if (in.fd < 0 || fstat(in.fd, &status) || !S_ISREG(status.st_mode) ||
            status.st_size < 8 || status.st_size > 16 * 1024 * 1024) continue;
        evidence = true;
        if (uint64_t(status.st_size) != scenario.size()) continue;
        size_t position = 0;
        while (position < scenario.size()) {
            const auto length = ::read(in.fd, buffer, std::min(sizeof(buffer), scenario.size() - position));
            if (length < 0 && errno == EINTR) continue;
            if (length <= 0 || std::memcmp(buffer, scenario.data() + position, size_t(length))) break;
            position += size_t(length);
        }
        if (position == scenario.size()) return true;
    }
    // A voice-only import has no translated scenario. Catalog identity still
    // distinguishes it from a custom map, whose authored audio wins.
    return !evidence;
}

template<class Bytes> bool read_audio(const char* name, Bytes& out) {
    if (selected.generation.empty() || selected.media.empty()) return false;
    const auto logical = audio_path(name);
    if (logical.empty()) return false;
    const auto alternate = logical.substr(0, logical.size() - 4) +
        (logical.compare(logical.size() - 4, 4, ".wav") == 0 ? ".ogg" : ".wav");
    for (const auto& locale : selected.media) {
        // The native loader searches the mounted MPQs next. For a core clip
        // verified in the chosen language, only that locale's loose recording
        // may override it. Campaign audio and unverified clips keep all fallbacks.
        if (locale != selected.media.front() && logical.compare(0, 6, "sound/") == 0 &&
                std::binary_search(selected.preferred_core_unit_files.begin(), selected.preferred_core_unit_files.end(),logical)) break;
        const auto root = selected.generation + "/locales/" + locale + "/assets/";
        for (const auto* prefix : {"sd/", "", "hd2/"})
            for (const auto& path : {logical, alternate})
                if (file(root + prefix + path, out)) return true;
    }
    return false;
}
} // namespace content_languages149
