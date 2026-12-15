#include "rar_extract.h"
#include <algorithm>
#include <array>
#include <cerrno>
#include <chrono>
#include <codecvt>
#include <cstring>
#include <dirent.h>
#include <fcntl.h>
#include <filesystem>
#include <locale>
#include <locale.h>
#include <map>
#include <mutex>
#include <set>
#include <stdexcept>
#include <sys/stat.h>
#include <sys/statvfs.h>
#include <unistd.h>
#define _UNIX 1
#include "dll.hpp"

// UnRAR source code may be used in any software to handle
// RAR archives without limitations free of charge, but cannot be
// used to develop RAR (WinRAR) compatible archiver and to
// re-create RAR compression algorithm, which is proprietary.
// Distribution of modified UnRAR source code in separate form
// or as a part of other software is permitted, provided that
// full text of this paragraph, starting from "UnRAR source code"
// words, is included in license, or in documentation if license
// is not available, and in source code comments of resulting package.
namespace stardroid { namespace archive {
namespace {
namespace fs = std::filesystem;
constexpr uint64_t mib = 1024 * 1024;
constexpr uint64_t max_dictionary = 256 * mib;
constexpr size_t max_path = 4096, max_volumes = 4096;
std::mutex decoder_mutex; // UnRAR has a process-global error handler.
#include "unicode_fold.h"
struct Fd {
    int value = -1;
    explicit Fd(int fd = -1) : value(fd) {}
    ~Fd() { if (value >= 0) ::close(value); }
    Fd(const Fd&) = delete;
    Fd& operator=(const Fd&) = delete;
};
struct Handle {
    HANDLE value = nullptr;
    ~Handle() { if (value) RARCloseArchive(value); }
};
struct ThreadLocale {
    locale_t local = newlocale(LC_CTYPE_MASK, "C.UTF-8", nullptr), previous = nullptr;
    ThreadLocale() { if (local) previous = uselocale(local); }
    ~ThreadLocale() { if (local) { uselocale(previous); freelocale(local); } }
};
std::wstring wide(const std::string& text) {
    return std::wstring_convert<std::codecvt_utf8<wchar_t>>().from_bytes(text);
}
std::string utf8(const std::wstring& text) {
    return std::wstring_convert<std::codecvt_utf8<wchar_t>>().to_bytes(text);
}
std::string folded(const std::string& text) {
    std::wstring out;
    for (uint32_t cp : wide(text)) {
        const auto* found = std::lower_bound(std::begin(fold_mappings), std::end(fold_mappings), cp,
            [](const FoldMapping& item, uint32_t key) { return item.source < key; });
        if (found != std::end(fold_mappings) && found->source == cp) {
            for (uint32_t mapped : found->target) if (mapped) out += wchar_t(mapped);
        } else out += wchar_t(cp);
    }
    return utf8(out);
}
std::string relative_path(const std::wstring& raw, bool directory) {
    if (raw.empty() || raw.size() >= max_path) throw std::runtime_error("RAR contains an empty or excessively long path.");
    std::wstring name(raw);
    for (auto& c : name) {
        if (c == L'\\') c = L'/';
        if (c == L':' || c < 32 || c == 127 || c > 0x10ffff || (c >= 0xd800 && c <= 0xdfff))
            throw std::runtime_error("RAR contains an unsafe file name.");
    }
    if (directory && name.back() == L'/') name.pop_back();
    std::string value = utf8(name);
    if (value.empty() || value.size() > max_path || value[0] == '/') throw std::runtime_error("RAR contains an absolute or excessively long path.");
    size_t start = 0, depth = 0;
    while (start <= value.size()) {
        size_t end = value.find('/', start); if (end == std::string::npos) end = value.size();
        std::string part = value.substr(start, end - start);
        if (part.empty() || part == "." || part == ".." || part.size() > 255 || ++depth > 64)
            throw std::runtime_error("RAR contains an unsafe or excessively deep path.");
        if (end == value.size()) break;
        start = end + 1;
    }
    return value;
}
void require_plain_path(const fs::path& path, bool directory) {
    if (!path.is_absolute()) throw std::runtime_error("Archive staging paths must be absolute.");
    fs::path part;
    for (const auto& component : path) {
        if (component == ".." || component == ".") throw std::runtime_error("Unsafe archive staging path.");
        part /= component;
        if (fs::is_symlink(fs::symlink_status(part))) throw std::runtime_error("Archive staging paths cannot contain links.");
    }
    if (directory ? !fs::is_directory(path) : !fs::is_regular_file(path))
        throw std::runtime_error("Archive staging file or folder is missing.");
}
std::string decoder_error(int code) {
    switch (code) {
        case ERAR_NO_MEMORY: return "Not enough memory to unpack this RAR. Use a smaller compression dictionary.";
        case ERAR_MISSING_PASSWORD: case ERAR_BAD_PASSWORD: return "Password-protected RAR files are not supported. Extract them first or create an archive without a password.";
        case ERAR_EOPEN: return "A RAR part is missing or unreadable. Select every part of this archive.";
        case ERAR_LARGE_DICT: return "This RAR uses more than 256 MB of dictionary memory. Repack it with a smaller dictionary.";
        case ERAR_USER_LIMIT: return "This RAR exceeds the memory or processing limit. Extract it first.";
        case ERAR_UNKNOWN_FORMAT: return "This RAR compression version is not supported.";
        case ERAR_EREFERENCE: return "RAR file references and links are not supported. Extract the archive first.";
        default: return "The RAR is damaged, incomplete, or has an invalid checksum. Copy all parts again.";
    }
}
// Preserve the failing operation and errno. The old generic folder error hid
// cache eviction (ENOENT), exhausted storage (ENOSPC/EDQUOT), and permissions.
std::string output_error(const std::string& operation, int error, int directory,
                         const std::string& relative = {}) {
    const char* name = "UNKNOWN";
    const char* advice = "Check the destination storage and retry the import.";
    switch (error) {
        case ENOENT: name = "ENOENT"; advice = "The temporary import folder disappeared. Retry the import."; break;
        case ENOSPC: name = "ENOSPC"; advice = "Not enough free storage. Free space and retry the import."; break;
        case EDQUOT: name = "EDQUOT"; advice = "The storage quota is full. Free space and retry the import."; break;
        case EACCES: name = "EACCES"; advice = "The app cannot write to the temporary import folder."; break;
        case EPERM: name = "EPERM"; advice = "Storage refused the temporary import operation."; break;
        case EROFS: name = "EROFS"; advice = "The destination storage is read-only."; break;
        case ENOTDIR: name = "ENOTDIR"; advice = "An output path is not a folder."; break;
        case EEXIST: name = "EEXIST"; advice = "An extracted output path already exists."; break;
        case ELOOP: name = "ELOOP"; advice = "An output path contains an unsupported link."; break;
        case EMFILE: name = "EMFILE"; break;
        case ENFILE: name = "ENFILE"; break;
        case EIO: name = "EIO"; break;
        case ENAMETOOLONG: name = "ENAMETOOLONG"; break;
    }
    std::string result = operation;
    if (!relative.empty()) {
        // ThrowNew in the JNI boundary expects modified UTF-8. Keep new path
        // diagnostics bounded ASCII, including names containing non-BMP text.
        result += " (";
        size_t displayed = 0;
        const char* hex = "0123456789ABCDEF";
        for (unsigned char c : relative) {
            size_t count = c >= 32 && c < 127 ? 1 : 4;
            if (displayed + count > 256) { result += "..."; break; }
            if (count == 1) result += char(c);
            else { result += "\\x"; result += hex[c >> 4]; result += hex[c & 15]; }
            displayed += count;
        }
        result += ")";
    }
    result += ". "; result += advice;
    result += " ["; result += name; result += "=" + std::to_string(error);
    struct statvfs space{};
    if (directory >= 0 && !::fstatvfs(directory, &space)) {
        uint64_t unit = space.f_frsize ? space.f_frsize : space.f_bsize;
        uint64_t blocks = space.f_bavail;
        uint64_t available = unit && blocks > UINT64_MAX / unit ? UINT64_MAX : blocks * unit;
        result += "; " + std::to_string(available / mib) + " MiB available";
    }
    return result + "]";
}
struct State {
    const Limits& limits;
    const Callbacks& callbacks;
    Result result;
    std::map<std::string, std::string> volumes;
    std::set<std::string> visited;
    std::map<std::string, std::pair<std::string, bool>> paths;
    std::set<std::string> explicit_paths;
    uint64_t current_size = 0, current_done = 0, declared = 0, path_bytes = 0;
    int output_fd = -1;
    bool current_file = false;
    std::chrono::steady_clock::time_point last_progress{};
    explicit State(const Limits& l, const Callbacks& c) : limits(l), callbacks(c) {}
    void fail(const std::string& error) { if (result.error.empty()) result.error = error; }
    bool progress(bool force = false, bool complete = false) {
        if (!result.error.empty()) return false;
        auto now = std::chrono::steady_clock::now();
        if (!force && now - last_progress < std::chrono::milliseconds(40)) return true;
        last_progress = now;
        if (callbacks.progress && !callbacks.progress(result.bytes, complete ? int64_t(result.bytes) : -1)) {
            result.cancelled = true; fail("Import cancelled."); return false;
        }
        return true;
    }
    void register_path(const std::string& value, bool directory) {
        if (value.size() > 16 * mib - path_bytes) throw std::runtime_error("RAR path inventory is too large.");
        path_bytes += value.size();
        std::string key = folded(value);
        if (!explicit_paths.insert(key).second) throw std::runtime_error("RAR contains duplicate or case-colliding paths.");
        size_t end = 0;
        for (;;) {
            end = value.find('/', end);
            bool last = end == std::string::npos;
            std::string prefix = last ? value : value.substr(0, end);
            std::string fold = folded(prefix);
            bool is_dir = !last || directory;
            auto entry = paths.emplace(fold, std::make_pair(prefix, is_dir));
            if (!entry.second && (entry.first->second.first != prefix || entry.first->second.second != is_dir))
                throw std::runtime_error("RAR contains conflicting file or folder paths.");
            if (paths.size() > 200000) throw std::runtime_error("RAR path inventory is too large.");
            if (last) break;
            ++end;
        }
    }
};
int callback(UINT message, LPARAM user, LPARAM first, LPARAM second) {
    auto& state = *reinterpret_cast<State*>(user);
    try {
        if (!state.result.error.empty()) return -1;
        if (message == UCM_NEEDPASSWORD || message == UCM_NEEDPASSWORDW) {
            state.fail(decoder_error(ERAR_MISSING_PASSWORD)); return -1;
        }
        if (message == UCM_LARGEDICT) { state.fail(decoder_error(ERAR_LARGE_DICT)); return -1; }
        if (message == 1000) return state.progress() ? 1 : -1;
        if (message == UCM_CHANGEVOLUME || message == UCM_CHANGEVOLUMEW) {
            std::string path = message == UCM_CHANGEVOLUMEW ? utf8(reinterpret_cast<wchar_t*>(first)) : std::string(reinterpret_cast<char*>(first));
            std::string key = folded(path);
            auto selected = state.volumes.find(key);
            if (selected == state.volumes.end()) {
                state.fail("Missing RAR part: " + fs::path(path).filename().string() + ". Select every part of this archive."); return -1;
            }
            if (second == RAR_VOL_ASK) {
                require_plain_path(selected->second, false);
                if (message == UCM_CHANGEVOLUMEW) {
                    std::wstring replacement = wide(selected->second);
                    std::copy(replacement.begin(), replacement.end(), reinterpret_cast<wchar_t*>(first));
                    reinterpret_cast<wchar_t*>(first)[replacement.size()] = 0;
                } else std::strcpy(reinterpret_cast<char*>(first), selected->second.c_str());
            } else state.visited.insert(key);
            return state.progress(true) ? 1 : -1;
        }
        if (message != UCM_PROCESSDATA) return 1;
        if (!state.current_file || second < 0 || uint64_t(second) > state.current_size - state.current_done || uint64_t(second) > state.limits.expanded - state.result.bytes) {
            state.fail("RAR expanded data exceeds its declared size or the import limit."); return -1;
        }
        size_t bytes = size_t(second);
        state.current_done += bytes; state.result.bytes += bytes;
        if (!state.progress()) return -1;
        if (state.output_fd >= 0) {
            const char* data = reinterpret_cast<const char*>(first);
            while (bytes) {
                ssize_t count = ::write(state.output_fd, data, bytes);
                if (count < 0 && errno == EINTR) continue;
                if (count <= 0) { int error = count < 0 ? errno : EIO; state.fail(output_error("Could not save extracted RAR data", error, state.output_fd)); return -1; }
                data += count; bytes -= size_t(count); state.result.written += uint64_t(count);
            }
        }
        return 1;
    } catch (const std::exception& error) { state.fail(error.what()); return -1; }
    catch (...) { state.fail("RAR callback failed."); return -1; }
}
int create_file(int root, const std::string& path) {
    Fd parent(::dup(root));
    if (parent.value < 0) { int error = errno; throw std::runtime_error(output_error("Cannot open RAR output directory", error, root)); }
    size_t start = 0;
    for (;;) {
        size_t end = path.find('/', start);
        if (end == std::string::npos) {
            int file = ::openat(parent.value, path.substr(start).c_str(), O_WRONLY | O_CREAT | O_EXCL | O_NOFOLLOW | O_CLOEXEC, 0600);
            if (file < 0) { int error = errno; throw std::runtime_error(output_error("Cannot create an extracted RAR file", error, parent.value, path)); }
            return file;
        }
        std::string part = path.substr(start, end - start);
        if (::mkdirat(parent.value, part.c_str(), 0700) < 0) {
            int error = errno;
            if (error != EEXIST) throw std::runtime_error(output_error("Cannot create a RAR output folder", error, parent.value, path.substr(0, end)));
        }
        int next = ::openat(parent.value, part.c_str(), O_RDONLY | O_DIRECTORY | O_NOFOLLOW | O_CLOEXEC);
        if (next < 0) { int error = errno; throw std::runtime_error(output_error("Unsafe or unreadable RAR output folder", error, parent.value, path.substr(0, end))); }
        ::close(parent.value); parent.value = next; start = end + 1;
    }
}
}
Result extract_rar(const std::vector<std::string>& volume_paths, const std::string& output, const Limits& limits, const Callbacks& callbacks) {
    std::lock_guard<std::mutex> lock(decoder_mutex);
    ThreadLocale locale;
    State state(limits, callbacks);
    bool owns_output = false;
    try {
        if (volume_paths.empty() || volume_paths.size() > max_volumes || !limits.entries || limits.entries > 100000
            || !limits.file || !limits.expanded || limits.file > limits.expanded || limits.expanded > UINT64_C(64) * 1024 * mib)
            throw std::runtime_error("Invalid RAR import limits or volume set.");
        require_plain_path(output, true);
        if (!fs::is_empty(output)) throw std::runtime_error("RAR output must be an empty staging folder.");
        owns_output = true;
        Fd root(::open(output.c_str(), O_RDONLY | O_DIRECTORY | O_NOFOLLOW | O_CLOEXEC));
        if (root.value < 0) { int error = errno; throw std::runtime_error(output_error("Cannot open the RAR output folder", error, -1)); }
        fs::path volume_parent = fs::path(volume_paths.front()).parent_path();
        for (const auto& path : volume_paths) {
            if (path.size() >= max_path || fs::path(path).parent_path() != volume_parent) throw std::runtime_error("RAR parts must be staged together in one folder.");
            require_plain_path(path, false);
            if (!state.volumes.emplace(folded(path), path).second) throw std::runtime_error("RAR parts have duplicate names.");
            Fd source(::open(path.c_str(), O_RDONLY | O_NOFOLLOW | O_CLOEXEC));
            unsigned char magic[8]{};
            ssize_t size = source.value >= 0 ? ::read(source.value, magic, sizeof(magic)) : -1;
            const unsigned char start[]{'R','a','r','!',0x1a,7};
            if (size < 7 || std::memcmp(magic, start, sizeof(start)) || !(magic[6] == 0 || (size == 8 && magic[6] == 1 && magic[7] == 0)))
                throw std::runtime_error("This is not a plain RAR archive. Self-extracting archives are not supported.");
        }
        if (!state.progress(true)) throw std::runtime_error(state.result.error);
        RAROpenArchiveDataEx info{};
        std::wstring first = wide(volume_paths.front());
        info.ArcNameW = first.data(); info.OpenMode = RAR_OM_EXTRACT;
        info.Callback = callback; info.UserData = reinterpret_cast<LPARAM>(&state);
        info.MaxAllocate = unsigned(max_dictionary / mib); info.MaxRuntime = 7200;
        Handle archive; archive.value = RAROpenArchiveEx(&info);
        if (!archive.value || info.OpenResult) throw std::runtime_error(state.result.error.empty() ? decoder_error(info.OpenResult) : state.result.error);
        state.visited.insert(folded(volume_paths.front()));
        if (info.Flags & ROADF_ENCHEADERS) throw std::runtime_error(decoder_error(ERAR_MISSING_PASSWORD));
        if ((info.Flags & ROADF_VOLUME) && !(info.Flags & ROADF_FIRSTVOLUME))
            throw std::runtime_error("The first RAR part is missing. Select the complete archive starting with part 1.");
        bool first_entry = true;
        for (;;) {
            if (!state.progress(true)) throw std::runtime_error(state.result.error);
            RARHeaderDataEx header{};
            std::array<wchar_t, max_path + 1> name{};
            header.FileNameEx = name.data(); header.FileNameExSize = name.size();
            int code = RARReadHeaderEx(archive.value, &header);
            if (!state.result.error.empty()) throw std::runtime_error(state.result.error);
            if (code == ERAR_END_ARCHIVE) break;
            if (code) throw std::runtime_error(decoder_error(code));
            if (++state.result.entries > limits.entries) throw std::runtime_error("RAR contains too many entries.");
            if (first_entry && (header.Flags & RHDF_SPLITBEFORE)) throw std::runtime_error("The first RAR part is missing. Select the complete archive starting with part 1.");
            first_entry = false;
            bool directory = (header.Flags & RHDF_DIRECTORY) != 0;
            if (header.RedirType || (header.HostOS == 3 && (header.FileAttr & S_IFMT) && !(directory ? S_ISDIR(header.FileAttr) : S_ISREG(header.FileAttr))))
                throw std::runtime_error("RAR links, devices, and special files are not supported. Use regular files only.");
            if (header.Flags & RHDF_ENCRYPTED) throw std::runtime_error(decoder_error(ERAR_MISSING_PASSWORD));
            if (uint64_t(header.DictSize) * 1024 > max_dictionary) throw std::runtime_error(decoder_error(ERAR_LARGE_DICT));
            std::string path = relative_path(name.data(), directory);
            state.register_path(path, directory);
            uint64_t size = (uint64_t(header.UnpSizeHigh) << 32) | header.UnpSize;
            if (size > limits.file || size > limits.expanded - state.declared || (directory && size))
                throw std::runtime_error("RAR expanded size exceeds the import limit.");
            state.declared += size; state.current_size = size; state.current_done = 0; state.current_file = true;
            bool accepted = !directory && (!callbacks.accept || callbacks.accept(path, size));
            if (!state.progress(true)) throw std::runtime_error(state.result.error);
            Fd file(accepted ? create_file(root.value, path) : -1);
            state.output_fd = file.value;
            // Test every regular entry, including unwanted entries, to preserve
            // solid state and verify CRC/BLAKE2 without giving UnRAR a disk path.
            code = RARProcessFileW(archive.value, RAR_TEST, nullptr, nullptr);
            state.output_fd = -1; state.current_file = false;
            if (!state.result.error.empty()) throw std::runtime_error(state.result.error);
            if (code) throw std::runtime_error(decoder_error(code));
            if (state.current_done != size) throw std::runtime_error("RAR entry ended before its declared size.");
            if (accepted) {
                if (::fsync(file.value)) { int error = errno; throw std::runtime_error(output_error("Could not finish saving the RAR file", error, file.value, path)); }
                int fd = file.value; file.value = -1;
                if (::close(fd)) { int error = errno; throw std::runtime_error(output_error("Could not close the extracted RAR file", error, root.value, path)); }
                ++state.result.files;
            }
        }
        if (state.visited.size() != volume_paths.size()) throw std::runtime_error("The selected RAR parts do not belong to one complete archive.");
        int close_code = RARCloseArchive(archive.value); archive.value = nullptr;
        if (close_code) throw std::runtime_error(decoder_error(close_code));
        if (!state.progress(true, true)) throw std::runtime_error(state.result.error);
        state.result.volumes = state.visited.size(); state.result.success = true;
    } catch (const std::exception& error) { state.fail(error.what()); }
    catch (...) { state.fail("Could not unpack this RAR archive."); }
    if (!state.result.success && owns_output) {
        std::error_code ignored;
        for (fs::directory_iterator it(output, ignored), end; !ignored && it != end; it.increment(ignored)) fs::remove_all(it->path(), ignored);
    }
    return state.result;
}
}}
