#include "casc_import.h"
#include "CascLib.h"
#include <algorithm>
#include <array>
#include <cctype>
#include <cerrno>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <fcntl.h>
#include <map>
#include <mutex>
#include <set>
#include <stdexcept>
#include <system_error>
#include <unistd.h>
#include <vector>

namespace stardroid { namespace remastered {
namespace {
namespace fs = std::filesystem;
constexpr uint64_t max_pack_bytes = UINT64_C(32) * 1024 * 1024 * 1024;
constexpr uint64_t max_file_bytes = UINT64_C(512) * 1024 * 1024;
constexpr size_t max_files = 100000;
std::mutex import_mutex;
struct Storage {
    HANDLE handle = nullptr;
    ~Storage() { if (handle) CascCloseStorage(handle); }
};
struct Search {
    HANDLE handle = INVALID_HANDLE_VALUE;
    ~Search() { if (handle != INVALID_HANDLE_VALUE) CascFindClose(handle); }
};
struct File {
    HANDLE handle = nullptr;
    ~File() { if (handle) CascCloseFile(handle); }
};
struct Output {
    int fd = -1;
    ~Output() { if (fd >= 0) ::close(fd); }
};
struct Entry {
    std::string source, output;
    uint64_t size = 0;
    bool sprite = false;
    std::array<uint8_t, MD5_HASH_SIZE> content_key{}, encoded_key{};
};
struct ClassicEntry199 {
    int rank;
    Entry entry;
    bool conflict = false;
};
bool has_key169(const std::array<uint8_t, MD5_HASH_SIZE>& key) {
    return std::any_of(key.begin(), key.end(), [](uint8_t value) { return value != 0; });
}
bool same_payload169(const Entry& a, const Entry& b) {
    if (a.size != b.size) return false;
    // CASC can enumerate multiple names for one content object. An identical
    // name or size alone does not prove that two records contain the same data.
    // Prefer content identity; only use encoding identity when neither record
    // supplies a content key. The copy still uses CASC_STRICT_DATA_CHECK.
    if (has_key169(a.content_key) || has_key169(b.content_key))
        return has_key169(a.content_key) && a.content_key == b.content_key;
    return has_key169(a.encoded_key) && a.encoded_key == b.encoded_key;
}
Entry entry169(const std::string& source, const std::string& output, const CASC_FIND_DATA& found, bool sprite = false) {
    Entry entry{source, output, found.FileSize, sprite};
    std::copy(std::begin(found.CKey), std::end(found.CKey), entry.content_key.begin());
    std::copy(std::begin(found.EKey), std::end(found.EKey), entry.encoded_key.begin());
    return entry;
}
bool starts(const std::string& value, const char* prefix) {
    return value.compare(0, std::strlen(prefix), prefix) == 0;
}
bool ends(const std::string& value, const char* suffix) {
    const size_t size = std::strlen(suffix);
    return value.size() >= size && value.compare(value.size() - size, size, suffix) == 0;
}
std::string lower_path(std::string value) {
    for (char& c : value) {
        if (c == '\\') c = '/';
        else if (c >= 'A' && c <= 'Z') c = char(c - 'A' + 'a');
    }
    return value;
}
bool safe_relative(const std::string& value) {
    if (value.empty() || value.size() > 512 || value[0] == '/' || value.find(':') != std::string::npos) return false;
    for (const auto& part : fs::path(value)) if (part == ".." || part == "." || part.empty()) return false;
    return true;
}
bool main_sprite(const std::string& name) {
    const std::string prefix = "hd2/anim/main_";
    if (name.size() != prefix.size() + 8 || !starts(name, prefix.c_str())) return false;
    for (size_t i = prefix.size(); i < prefix.size() + 3; ++i) if (name[i] < '0' || name[i] > '9') return false;
    return name.compare(name.size() - 5, 5, ".anim") == 0;
}
// Cartooned is optional presentation data. Its namespace never enters classic core conversion.
bool carbot_asset141(const std::string& name) {
    if (starts(name, "hd2/anim/carbot/") && (ends(name, ".anim") || name == "hd2/anim/carbot/skin.json")) return true;
    if (name == "anim/carbot/main.lit") return true;
    for (const char* p : {"hd2/carbot/tileset/", "hd2/carbot/unit/", "hd2/carbot/game/", "hd2/carbot/effect/", "hd2/carbot/parallax/", "hd2/carbot/cursor/", "hd2/carbot/glue/", "hd2/carbot/portrait/", "hd2/carbot/smk/"})
        if (starts(name, p)) return true;
    if ((starts(name, "carbot/portrait/") || starts(name, "carbot/glue/")) && ends(name, ".webm")) return true;
    if (starts(name, "carbot/tileset/") && (ends(name, ".fol") || ends(name, ".bin") || ends(name, ".cv5")
        || ends(name, ".vf4") || ends(name, ".vx4") || ends(name, ".vx4ex") || ends(name, ".wpe"))) return true;
    return false;
}
bool locale_tag149(const std::string& tag) {
    static const std::set<std::string> tags = {"enus", "kokr", "dede", "eses", "esmx", "frfr", "itit", "plpl", "ptbr", "ruru", "jajp", "zhcn", "zhtw"};
    return tags.count(tag) != 0;
}
bool locale_parts149(const std::string& name, std::string& tag, std::string& tail) {
    if (!starts(name, "locales/") || name.size() <= 20 || name.compare(12, 8, "/assets/") != 0) return false;
    tag = name.substr(8, 4); tail = name.substr(20);
    return locale_tag149(tag);
}
bool localized_interface(const std::string& name) {
    if (!starts(name, "locales/") || name.size() <= 24 || name.compare(12, 12, "/assets/rez/") != 0) return false;
    for (size_t i = 8; i < 12; ++i) if (name[i] < 'a' || name[i] > 'z') return false;
    if (name.find('/', 24) != std::string::npos) return false;
    return ends(name, ".txt") || ends(name, ".json");
}
bool locale_resource149(std::string tail) {
    // Localized current content normally has no SD prefix. Both namespaces are
    // valid, and Ogg speech still has legacy .wav lookup names at runtime.
    if (starts(tail, "sd/")) tail = tail.substr(3);
    else if (starts(tail, "hd2/")) tail = tail.substr(4);
    if (starts(tail, "rez/")) return ends(tail, ".txt") || ends(tail, ".json") || ends(tail, ".tbl");
    if (starts(tail, "campaign/")) return ends(tail, ".chk") || ends(tail, ".wav") || ends(tail, ".ogg");
    if (starts(tail, "sound/")) return ends(tail, ".wav") || ends(tail, ".ogg");
    if (starts(tail, "smk/")) return ends(tail, ".webm") || ends(tail, ".srt");
    if (starts(tail, "interstitials/")) return ends(tail, ".webm") || ends(tail, ".wav") || ends(tail, ".ogg");
    if (starts(tail, "font/")) return ends(tail, ".fnt") || ends(tail, ".dds") || ends(tail, ".ttf") || ends(tail, ".otf") || ends(tail, ".krf");
    if (starts(tail, "glue/")) return ends(tail, ".webm") || ends(tail, ".dds");
    return false;
}
bool localized_asset149(const std::string& name) {
    std::string tag, tail;
    return locale_parts149(name, tag, tail) && locale_resource149(tail);
}
bool selected(const std::string& name) {
    // The indexed Classic star artwork is separate from atlas metadata. Keep
    // one presentation copy even when existing converted core MPQs are kept.
    if (name == "sd/tileset/platform.spk") return true;
    if (carbot_asset141(name)) return true;
    if (starts(name, "hd2/anim/presale/") &&
        (main_sprite("hd2/anim/" + name.substr(17)) || name == "hd2/anim/presale/skin.json")) return true;
    if ((starts(name, "sd/glue/") || starts(name, "sd/portrait/")) && ends(name, ".webm")) return true;
    if (main_sprite(name)) return true;
    if (localized_interface(name) || localized_asset149(name)) return true;
    if (starts(name, "interstitials/") && (ends(name, ".webm") || ends(name, ".wav"))) return true;
    if (starts(name, "font/") && (ends(name, ".ttf") || ends(name, ".otf") || ends(name, ".fnt") || ends(name, ".dds") || ends(name, ".krf"))) return true;
    if (starts(name, "sd/rez/") && ends(name, ".ui.json")) return true;
    if (starts(name, "tileset/") && ends(name, ".fol")) return true;
    if (name == "tileset/foliage.bin" || name == "rez/flc.json") return true;
    // Several Remastered menu animations live at the installation root, not HD2.
    if (starts(name, "glue/") && name.size() >= 5 && name.compare(name.size() - 5, 5, ".webm") == 0) return true;
    for (const char* p : {"hd2/tileset/", "hd2/unit/", "hd2/game/", "hd2/effect/", "hd2/parallax/", "hd2/cursor/", "hd2/glue/", "hd2/portrait/", "hd2/smk/"})
        if (starts(name, p)) return true;
    for (const char* p : {"images.rel", "sd/images.rel", "arr/images.dat", "arr/images.tbl", "arr/portdata.dat", "arr/portdata.tbl", "anim/main.lit"})
        if (name == p) return true;
    return false;
}
struct LocalePreferences149 { std::string text = "enus", audio = "enus"; std::set<std::string> texts, audios; };
std::vector<std::string> split149(const std::string& text, char separator) {
    std::vector<std::string> result; std::string value;
    std::istringstream in(text);
    while (std::getline(in, value, separator)) result.push_back(value);
    return result;
}
LocalePreferences149 installed_locales149(const fs::path& root) {
    LocalePreferences149 result;
    std::ifstream in(root / ".build.info"); std::string line;
    if (!std::getline(in, line) || line.size() > 65536) return result;
    auto headers = split149(lower_path(line), '|');
    size_t active = headers.size(), tags = headers.size();
    for (size_t i = 0; i < headers.size(); ++i) {
        if (starts(headers[i], "active!")) active = i;
        if (starts(headers[i], "tags!")) tags = i;
    }
    size_t bytes = line.size();
    while (std::getline(in, line)) {
        bytes += line.size(); if (bytes > 1048576 || line.size() > 65536) break;
        auto fields = split149(lower_path(line), '|');
        if (active >= fields.size() || tags >= fields.size() || fields[active] != "1") continue;
        auto tokens = fields[tags];
        for (char& c : tokens) if (!(c >= 'a' && c <= 'z')) c = ' ';
        std::istringstream words(tokens); std::string previous, current;
        while (words >> current) {
            if (locale_tag149(previous) && (current == "text" || current == "speech")) {
                auto& values = current == "text" ? result.texts : result.audios;
                if (values.empty()) (current == "text" ? result.text : result.audio) = previous;
                values.insert(previous);
            }
            previous = current;
        }
        // Only the active installation row defines defaults. Inactive rows can
        // refer to languages downloaded for another installation/build.
        break;
    }
    return result;
}
struct LocaleEvidence149 { size_t text = 0, audio = 0, campaign = 0, speech = 0; bool labels = false; };
bool spoken149(const std::string& tail) {
    std::string path = tail;
    if (ends(path, ".ogg")) path = path.substr(0, path.size() - 4) + ".wav";
    // Shared beeps, alien noises, deaths and even isolated mission lines are
    // available under languages that were not downloaded. These opening and
    // human acknowledgement samples are positive evidence of a speech pack.
    for (const char* marker : {"sound/terran/marine/tmawht00.wav", "sound/terran/marine/tmayes00.wav", "sound/terran/marine/tmapss00.wav",
            "campaign/terran/terran01/staredit/wav/t1b00tad.wav", "campaign/terran/terran01/staredit/wav/t1b01udu.wav",
            "campaign/expterran/terran01/staredit/wav/t1b00tad.wav", "campaign/expterran/terran01/staredit/wav/t1b01gal.wav"})
        if (path == marker) return true;
    return false;
}
void evidence149(std::map<std::string, LocaleEvidence149>& evidence, const std::string& name) {
    std::string tag, tail; if (!locale_parts149(name, tag, tail)) return;
    if (starts(tail, "sd/")) tail = tail.substr(3);
    else if (starts(tail, "hd2/")) tail = tail.substr(4);
    auto& value = evidence[tag];
    if (tail == "rez/stat_txt.json" || tail == "rez/stat_txt.tbl") { value.labels = true; ++value.text; }
    else if (starts(tail, "rez/") && (starts(tail, "rez/est") || starts(tail, "rez/epilog") || starts(tail, "rez/finale")) && ends(tail, ".txt")) ++value.text;
    if ((starts(tail, "sound/") || starts(tail, "campaign/")) && (ends(tail, ".wav") || ends(tail, ".ogg"))) {
        ++value.audio; if (spoken149(tail)) ++value.speech;
    }
    if (starts(tail, "campaign/") && ends(tail, "/staredit/scenario.chk")) ++value.campaign;
}
std::string json_array149(const std::set<std::string>& values) {
    std::string result = "["; for (const auto& value : values) { if (result.size() > 1) result += ','; result += "\"" + value + "\""; } return result + "]";
}
void write_locales149(const fs::path& output, const LocalePreferences149& preferences, const std::map<std::string, LocaleEvidence149>& evidence) {
    std::set<std::string> texts, audios, campaigns;
    for (const auto& item : evidence) {
        const auto& e = item.second;
        if (e.labels) texts.insert(item.first);
        if (e.speech) audios.insert(item.first);
        if (e.campaign && (e.labels || e.speech)) campaigns.insert(item.first);
    }
    std::ostringstream json;
    json << "{\"schema\":149,\"preferredText\":\"" << preferences.text << "\",\"preferredAudio\":\"" << preferences.audio << "\","
         << "\"declaredTextLocales\":" << json_array149(preferences.texts) << ",\"declaredAudioLocales\":" << json_array149(preferences.audios)
         << ",\"textLocales\":" << json_array149(texts) << ",\"audioLocales\":" << json_array149(audios) << ",\"campaignLocales\":" << json_array149(campaigns) << ",\"locales\":{";
    bool first = true;
    for (const auto& item : evidence) {
        if (!first) json << ','; first = false; const auto& e = item.second;
        json << '\"' << item.first << "\":{\"textFiles\":" << e.text << ",\"audioFiles\":" << e.audio << ",\"campaignFiles\":" << e.campaign << ",\"speechFiles\":" << e.speech << '}';
    }
    json << "}}\n"; auto content = json.str(); Output out;
    out.fd = ::open((output / "locale-info149.json").c_str(), O_WRONLY | O_CREAT | O_EXCL | O_NOFOLLOW | O_CLOEXEC, 0600);
    if (out.fd < 0) throw std::runtime_error("Cannot save language information");
    size_t done = 0;
    while (done < content.size()) { ssize_t n = ::write(out.fd, content.data() + done, content.size() - done); if (n < 0 && errno == EINTR) continue; if (n <= 0) throw std::runtime_error("Cannot save language information"); done += size_t(n); }
    if (::fsync(out.fd) != 0) throw std::runtime_error("Cannot save language information");
}
// Legacy resources retained by current installations. Keep them separate from the
// published graphics pack until Java has converted and validated the classic data.
std::string classic_path140(const std::string& name) {
    // Modern parallax/star.spk is HD atlas metadata, not legacy SPK pixels.
    // The SD resource must win at the existing higher SD import rank.
    if (name == "sd/tileset/platform.spk") return "classic/parallax/star.spk";
    // The audio decoder accepts the Ogg signature independently of the legacy
    // .wav lookup name. Installed compact tracks avoid oversized PCM bundles.
    if (starts(name, "music/") && ends(name, ".ogg")) return "classic/" + name.substr(0, name.size()-4) + ".wav";
    if (starts(name, "sd/")) {
        std::string n = name.substr(3);
        // Cinematics retain their embedded soundtrack. Keep the installed
        // locale's SD movie independently of the selected graphics mode, just
        // like Classic portraits. The ranked content map below lets localized
        // SD files override the shared fallback without copying both versions.
        if (starts(n, "smk/") && ends(n, ".webm")) return "classic-webm/" + n;
        if ((starts(n, "campaign/") && (ends(n, ".chk") || ends(n, ".wav")))
            || (starts(n, "sound/") && ends(n, ".wav"))
            || (starts(n, "music/") && ends(n, ".wav"))
            || (starts(n, "font/") && ends(n, ".fnt"))
            || (starts(n, "glue/") && ends(n, ".dds"))
            || (starts(n, "game/") && ends(n, ".dds"))
            || (starts(n, "rez/") && (ends(n, ".json") || ends(n, ".txt")))) return "classic/" + n;
        return {};
    }
    if (starts(name, "arr/") || starts(name, "scripts/") || starts(name, "templates/")
        || starts(name, "triggers/") || starts(name, "dlgs/")) return "classic/" + name;
    if (name == "rez/stat_txt.tbl") return "classic/" + name;
    for (const char* prefix : {"unit/", "tileset/", "game/", "glue/", "cursor/", "parallax/"})
        if (starts(name, prefix) && name.find(".dds") == std::string::npos
            && !ends(name, ".webm") && !ends(name, ".anim") && !ends(name, ".fol")) return "classic/" + name;
    return {};
}
// Only the final CASC winner can identify the spoken locale. A locale preference
// alone says nothing about files taken from an unlocalized fallback.
void write_classic_sound_sources(const fs::path& output, const std::map<std::string, ClassicEntry199>& selected) {
    std::string rows;
    for (const auto& item : selected) {
        const auto& destination = item.first;
        if (!starts(destination, "classic/sound/") || !ends(destination, ".wav")) continue;
        std::string tag, tail;
        if (!locale_parts149(lower_path(item.second.entry.source), tag, tail)) continue;
        const std::string logical = destination.substr(8);
        if (logical.find_first_of("\t\r\n") != std::string::npos || logical.find("//") != std::string::npos) continue;
        // Optional metadata: very large non-stock catalogs retain ordinary audio import.
        if (rows.size() + logical.size() + tag.size() + 2 > 4 * 1024 * 1024) return;
        rows.append(logical).append("\t").append(tag).append("\n");
    }
    if (rows.empty()) return;
    Output file;
    file.fd = ::open((output / "classic/stardroid-unit-voice-sources.tsv").c_str(),
                     O_WRONLY | O_CREAT | O_EXCL | O_NOFOLLOW | O_CLOEXEC, 0600);
    if (file.fd < 0) throw std::runtime_error("Could not save Classic sound sources");
    size_t done = 0;
    while (done < rows.size()) {
        const auto n = ::write(file.fd, rows.data() + done, rows.size() - done);
        if (n < 0 && errno == EINTR) continue;
        if (n <= 0) throw std::runtime_error("Could not save Classic sound sources");
        done += size_t(n);
    }
    if (::close(file.fd) != 0) { file.fd = -1; throw std::runtime_error("Could not finish saving Classic sound sources"); }
    file.fd = -1;
}
ImportResult failure(ImportResult r, const std::string& text) { r.error = text; return r; }
}
ImportResult import_installation(const std::string& input_root, const std::string& output_root, const ImportProgress& progress) {
    std::lock_guard<std::mutex> lock(import_mutex);
    ImportResult result;
    try {
        if (input_root.empty() || output_root.empty()) return failure(result, "Choose the StarCraft folder containing Data and .build.info.");
        const fs::path input(input_root), output(output_root);
        if (!fs::is_directory(input) || !fs::is_regular_file(input / ".build.info"))
            return failure(result, "The selected folder is missing .build.info. Choose the StarCraft installation folder, one level above Data.");
        if (fs::exists(output) && (fs::is_symlink(output) || !fs::is_directory(output) || !fs::is_empty(output)))
            return failure(result, "The temporary import folder is not empty. Start the import again.");
        if (progress && !progress(0, 0, 0, 0, "Reading StarCraft installation")) { result.cancelled = true; return result; }
        Storage storage;
        if (!CascOpenStorage(input_root.c_str(), 0, &storage.handle))
            return failure(result, "Could not read the StarCraft installation. Copy the complete Data folder and its matching .build.info file, then try again.");
        CASC_FIND_DATA found{};
        Search search;
        search.handle = CascFindFirstFile(storage.handle, "*", &found, nullptr);
        if (search.handle == INVALID_HANDLE_VALUE) return failure(result, "The installation has no readable graphics files.");
        const auto preferences = installed_locales149(input);
        std::map<std::string, LocaleEvidence149> locale_evidence;
        std::vector<Entry> entries;
        std::map<std::string, ClassicEntry199> classic_entries;
        std::map<std::string, size_t> destinations;
        uint64_t total_bytes = 0;
        do {
            if (found.NameType != CascNameFull) continue;
            std::string source(found.szFileName), name = lower_path(source);
            std::string classic = classic_path140(name);
            int classic_rank = starts(name, "music/") ? 4 : starts(name, "sd/") ? 1 : 0;
            std::string locale, tail;
            if (locale_parts149(name, locale, tail)) {
                // A Battle.net installation can use different text and speech
                // packs. Embedded recordings follow the speech preference.
                bool recording = ends(tail, ".wav") || ends(tail, ".ogg") || ends(tail, ".webm");
                if (locale == (recording ? preferences.audio : preferences.text)) {
                    const bool sd = starts(tail, "sd/"), hd = starts(tail, "hd2/");
                    std::string logical = sd ? tail.substr(3) : hd ? tail.substr(4) : tail;
                    const bool voice = (starts(logical, "campaign/") || starts(logical, "sound/"))
                        && (ends(logical, ".wav") || ends(logical, ".ogg"));
                    if (voice || (starts(logical, "campaign/") && ends(logical, "/staredit/scenario.chk"))
                            || (starts(logical, "rez/") && (ends(logical, ".txt") || ends(logical, ".json") || logical == "rez/stat_txt.tbl"))) {
                        // A map references the legacy WAV name, even for a Vorbis payload.
                        // Prefer each locale's SD assets, then its root, then HD2.
                        const bool ogg = ends(logical, ".ogg");
                        if (ogg) logical.replace(logical.size() - 4, 4, ".wav");
                        classic = "classic/" + logical;
                        classic_rank = (sd ? 8 : hd ? 4 : 6) - (ogg ? 1 : 0);
                    } else if (sd) {
                        classic = classic_path140(tail);
                        classic_rank = 3;
                    }
                }
            }
            bool graphics = selected(name);
            if (localized_asset149(name) && !found.FileSize) continue;
            if (!graphics && (classic.empty() || !found.FileSize)) continue;
            if (!safe_relative(name)) return failure(result, "The installation contains an invalid graphics path.");
            // CASC enumerates files absent from a partial install. Only installed
            // payloads can win a destination; validate the required set below.
            if (!found.bFileAvailable) continue;
            if (!found.FileSize || found.FileSize > max_file_bytes || found.FileSize > max_pack_bytes - total_bytes)
                return failure(result, "The installation contains an invalid graphics file size.");
            evidence149(locale_evidence, name);
            bool sprite = main_sprite(name);
            std::string destination = sprite ? name.substr(std::strlen("hd2/anim/")) : name;
            if ((starts(name, "sd/glue/") || starts(name, "sd/portrait/")) && ends(name, ".webm")) destination = "classic-webm/" + name.substr(3);
            if (graphics) {
                auto entry = entry169(source, destination, found, sprite);
                auto prior = destinations.find(destination);
                if (prior != destinations.end()) {
                    auto& retained = entries[prior->second];
                    if (!same_payload169(retained, entry))
                        return failure(result, "The installation contains conflicting graphics paths: " + destination + ".");
                    if (entry.source < retained.source) retained = std::move(entry);
                } else {
                    destinations.emplace(destination, entries.size());
                    entries.push_back(std::move(entry));
                    total_bytes += found.FileSize;
                }
            }
            if (!classic.empty() && found.FileSize) {
                auto entry = entry169(source, classic, found);
                auto prior = classic_entries.find(classic);
                if (prior == classic_entries.end() || prior->second.rank < classic_rank)
                    classic_entries[classic] = {classic_rank, std::move(entry)};
                else if (prior->second.rank == classic_rank) {
                    // A later SD or installed-locale resource can supersede
                    // both fallbacks. Validate only the final winning rank so
                    // CASC enumeration order cannot reject unused content.
                    if (!same_payload169(prior->second.entry, entry)) prior->second.conflict = true;
                    else if (entry.source < prior->second.entry.source) prior->second.entry = std::move(entry);
                }
            }
            if (entries.size() > max_files) return failure(result, "The installation contains too many graphics files.");
        } while (CascFindNextFile(search.handle, &found));
        for (const auto& item : classic_entries) {
            if (item.second.conflict)
                return failure(result, "The installation contains conflicting classic paths: " + item.first + ".");
            const auto& entry = item.second.entry;
            if (entry.size > max_pack_bytes - total_bytes || entries.size() >= max_files)
                return failure(result, "The installation is too large.");
            total_bytes += entry.size; entries.push_back(entry);
        }
        if (!destinations.count("images.rel")) return failure(result, "The installation is missing its sprite index (images.rel).");
        for (const char* tileset : {"badlands", "platform", "install", "ashworld", "jungle", "desert", "ice", "twilight"}) {
            if (!destinations.count(std::string("hd2/tileset/") + tileset + ".dds.vr4"))
                return failure(result, "The installation is missing Remastered terrain. Finish downloading StarCraft: Remastered and copy the complete Data folder.");
        }
        if (std::none_of(entries.begin(), entries.end(), [](const Entry& e) { return e.sprite; }))
            return failure(result, "The installation is missing Remastered unit graphics.");
        // Write retained assets first, so hard links from disposable Classic
        // inputs always refer back to an already-synced retained file.
        std::sort(entries.begin(), entries.end(), [](const Entry& a, const Entry& b) {
            bool a_temp = starts(a.output, "classic/"), b_temp = starts(b.output, "classic/");
            if (a_temp != b_temp) return !a_temp;
            return a.output < b.output;
        });
        fs::create_directories(output);
        const auto space = fs::space(output);
        if (space.available < total_bytes + UINT64_C(32) * 1024 * 1024)
            return failure(result, "Not enough free space to import the Remastered graphics.");
        std::vector<char> buffer(1024 * 1024);
        std::map<std::string, fs::path> copied_sources;
        for (const Entry& entry : entries) {
            if (progress && !progress(result.files, entries.size(), result.bytes, total_bytes, entry.output)) { result.cancelled = true; return result; }
            // Raw locale resources and default Classic conversion can share
            // one source. A hard link avoids storing/copying the same payload
            // twice while the transaction prepares the Classic archives.
            const fs::path target = output / entry.output;
            fs::create_directories(target.parent_path());
            auto copied = copied_sources.find(entry.source);
            if (copied != copied_sources.end()) {
                std::error_code error;
                fs::create_hard_link(copied->second, target, error);
                if (!error) { ++result.files; result.bytes += entry.size; if (entry.sprite) ++result.sprite_files; continue; }
            }
            File file;
            if (!CascOpenFile(storage.handle, entry.source.c_str(), 0, CASC_OPEN_BY_NAME | CASC_STRICT_DATA_CHECK, &file.handle))
                return failure(result, "A Remastered graphics file could not be opened. Copy the complete installation again.");
            ULONGLONG actual_size = 0;
            if (!CascGetFileSize64(file.handle, &actual_size) || actual_size != entry.size)
                return failure(result, "A Remastered graphics file has an invalid size. Copy the installation again.");
            Output destination;
            destination.fd = ::open(target.c_str(), O_WRONLY | O_CREAT | O_EXCL | O_NOFOLLOW | O_CLOEXEC, 0600);
            if (destination.fd < 0) return failure(result, "Could not save the imported graphics. Check free space and try again.");
            uint64_t written = 0;
            while (written < entry.size) {
                DWORD got = 0;
                DWORD request = DWORD(std::min<uint64_t>(buffer.size(), entry.size - written));
                if (!CascReadFile(file.handle, buffer.data(), request, &got) || got == 0 || got > request)
                    return failure(result, "A Remastered graphics file is damaged or incomplete. Copy the installation again.");
                size_t done = 0;
                while (done < got) {
                    ssize_t n = ::write(destination.fd, buffer.data() + done, got - done);
                    if (n < 0 && errno == EINTR) continue;
                    if (n <= 0) return failure(result, "Could not save the imported graphics. Check free space and try again.");
                    done += size_t(n);
                }
                written += got;
                if (progress && !progress(result.files, entries.size(), result.bytes + written, total_bytes, entry.output)) { result.cancelled = true; return result; }
            }
            // The Classic directory is private scratch consumed by the MPQ
            // writer. Only final archives and retained graphics need a disk
            // barrier before commit. Close errors still abort on either path.
            if (!starts(entry.output, "classic/") && ::fsync(destination.fd) != 0)
                return failure(result, "Could not finish saving the imported graphics. Check free space and try again.");
            if (::close(destination.fd) != 0) { destination.fd = -1; return failure(result, "Could not finish saving the imported graphics. Check free space and try again."); }
            destination.fd = -1;
            copied_sources.emplace(entry.source, target);
            ++result.files;
            result.bytes += written;
            if (entry.sprite) ++result.sprite_files;
        }
        if (progress && !progress(result.files, entries.size(), result.bytes, total_bytes, "Graphics imported")) { result.cancelled = true; return result; }
        write_locales149(output, preferences, locale_evidence);
        write_classic_sound_sources(output, classic_entries);
        result.success = true;
        return result;
    } catch (const fs::filesystem_error&) {
        return failure(result, "Could not access the import files. Check the selected folder and available storage.");
    } catch (const std::bad_alloc&) {
        return failure(result, "Not enough memory to import this installation. Close other apps and try again.");
    } catch (const std::exception&) {
        return failure(result, "The Remastered import could not be completed.");
    }
}
}}
