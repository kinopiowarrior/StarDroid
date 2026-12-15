#ifndef STARDROID_PATCH_PROBE119_H
#define STARDROID_PATCH_PROBE119_H

#include "data_loading.h"
#include <array>
#include <cstring>
#include <stdexcept>
#include <sys/stat.h>
#include <vector>

// This diagnostic owns its reader. It never mounts archives or touches a game.
namespace patch_probe119 {
constexpr size_t MAX_ARCHIVE = 512u * 1024u * 1024u;
constexpr size_t MAX_MEMBER = 2u * 1024u * 1024u;
constexpr size_t MAX_PACKED = 4u * 1024u * 1024u;
constexpr size_t MAX_TOTAL = 16u * 1024u * 1024u;
constexpr size_t MAX_TABLE = 65536;
constexpr size_t CORE_MEMBERS = 14;
constexpr const char* NAMES[] = {
    "arr/units.dat", "arr/weapons.dat", "arr/flingy.dat", "arr/sprites.dat",
    "arr/images.dat", "arr/orders.dat", "arr/techdata.dat", "arr/upgrades.dat",
    "arr/sfxdata.dat", "arr/portdata.dat", "arr/mapdata.dat",
    "scripts/iscript.bin", "scripts/aiscript.bin", "scripts/bwscript.bin",
    // Optional detail layer distinguishes releases with unchanged gameplay.
    // Localized variants can fall back to the first14 member family signature.
    "rez/gluall.tbl", "rez/gluall_mac.tbl", "rez/titledlg.bin", "rez/titledlg_mac.bin",
    "rez/spd_dlg.bin", "rez/glubnres.res", "rez/gluchat.bin", "rez/minimappreview.bin",
    "rez/stat_txt.tbl", "templates/templates.lst", "templates/pgl(1).got",
    "glue/battle.net/icons/icons.pcx", "game/tfontgam.pcx", "rez/crdt_exp.txt", "templates/kbk(1).got"};

inline void require(bool condition) {
    if (!condition) throw std::runtime_error("Invalid or unsupported patch archive");
}
inline uint32_t u32(const uint8_t* p) {
    return uint32_t(p[0]) | uint32_t(p[1]) << 8 | uint32_t(p[2]) << 16 | uint32_t(p[3]) << 24;
}
inline void put32(std::vector<uint8_t>& out, uint32_t value) {
    for (unsigned shift = 0; shift != 32; shift += 8) out.push_back(uint8_t(value >> shift));
}

// Preflight table counts before the general map reader allocates them. Cache the
// accepted header so a concurrent write cannot change allocation bounds between
// preflight and parsing. All reads share one descriptor and frozen file bounds.
struct reader : bwgame::data_loading::file_reader<> {
    size_t length = 0, header_offset = 0;
    std::array<uint8_t, 32> header{};
    bool ready = false;
    explicit reader(bwgame::a_string path) : file_reader(std::move(path)) {
        struct stat info{};
        require(fstat(fileno(f), &info) == 0 && S_ISREG(info.st_mode)
                && info.st_size >= 32 && uint64_t(info.st_size) <= MAX_ARCHIVE);
        length = size_t(info.st_size);
        bool found = false;
        for (size_t offset = 0; offset <= 1024u * 1024u && offset <= length - 32; offset += 512) {
            file_reader::seek(offset);
            file_reader::get_bytes(header.data(), header.size());
            if (u32(header.data()) != 0x1a51504d) continue;
            // Patch files are standard archives, not protected UMS maps. Do not
            // let a malformed early signature select a different parser path.
            require(u32(header.data() + 4) == 32 && header[12] == 0 && header[13] == 0);
            unsigned exponent = header[14] | unsigned(header[15]) << 8;
            require(exponent <= 12);
            size_t archive_size = u32(header.data() + 8);
            size_t ht = u32(header.data() + 16), bt = u32(header.data() + 20);
            size_t hn = u32(header.data() + 24), bn = u32(header.data() + 28);
            require(archive_size >= 32 && archive_size <= length - offset);
            require(hn > 0 && hn <= MAX_TABLE && bn > 0 && bn <= MAX_TABLE);
            require(ht >= 32 && bt >= 32 && ht <= archive_size && bt <= archive_size);
            require(hn <= (archive_size - ht) / 16 && bn <= (archive_size - bt) / 16);
            require(ht + hn * 16 <= bt || bt + bn * 16 <= ht);
            header_offset = offset;
            length = offset + archive_size;
            found = true;
            break;
        }
        require(found);
        ready = true;
        file_reader::seek(0);
    }
    size_t size() const { return length; }
    void get_bytes(uint8_t* destination, size_t count) {
        size_t position = file_reader::tell();
        require(position <= length && count <= length - position);
        if (!count) return;
        file_reader::get_bytes(destination, count);
        // A concurrent rewrite of the launcher prefix must not introduce an
        // earlier, unvalidated MPQ header to the general archive scanner.
        if (ready && position < header_offset)
            std::memset(destination, 0, std::min(count, header_offset - position));
        if (ready && position < header_offset + header.size() && position + count > header_offset) {
            size_t first = std::max(position, header_offset);
            size_t last = std::min(position + count, header_offset + header.size());
            std::memcpy(destination + first - position, header.data() + first - header_offset, last - first);
        }
    }
};

inline bwgame::a_vector<uint8_t> read_member(bwgame::data_loading::mpq_file<reader>& archive,
        const char* name, const bwgame::data_loading::block_table_entry& block) {
    namespace data = bwgame::data_loading;
    require((block.flags & 0x80000000u) != 0 && (block.flags & 0x00100000u) == 0);
    require(block.size <= MAX_MEMBER && block.compressed_size <= MAX_PACKED);
    size_t start = archive.mpq.archive_offset + size_t(block.data_offset);
    require(start >= archive.mpq.archive_offset + 32 && start <= archive.file.size()
            && block.compressed_size <= archive.file.size() - start);
    bwgame::a_vector<uint8_t> output(block.size);
    if ((block.flags & 0x01000000u) != 0) {
        // Repackers may store an entire member as one compressed unit. Feed its
        // bounded, decrypted payload through the existing sector decoder.
        bwgame::a_vector<uint8_t> packed(block.compressed_size);
        archive.paged.seek(start);
        if (block.flags & 0x10000u) {
            const char* leaf = std::strrchr(name, '/');
            uint32_t key = data::string_hash(leaf ? leaf + 1 : name, 3, archive.mpq.crypt_table);
            if (block.flags & 0x20000u) key = (key + block.data_offset) ^ block.size;
            if (!packed.empty()) data::make_encrypted_reader(archive.paged, packed.size(), key,
                archive.mpq.crypt_table).get_bytes(packed.data(), packed.size());
        } else if (!packed.empty()) archive.paged.get_bytes(packed.data(), packed.size());
        if (packed.size() >= output.size()) {
            require(packed.size() == output.size()
                    || ((block.flags & 0x10000u) && packed.size() == ((output.size() + 3) & ~size_t(3))));
            for (size_t at = output.size(); at < packed.size(); ++at) require(packed[at] == 0);
            std::copy(packed.begin(), packed.begin() + output.size(), output.begin());
        } else {
            require((block.flags & 0x300u) != 0 && !packed.empty());
            std::vector<uint8_t> wrapped;
            wrapped.reserve(packed.size() + 8);
            put32(wrapped, 8); put32(wrapped, uint32_t(8 + packed.size()));
            wrapped.insert(wrapped.end(), packed.begin(), packed.end());
            data::data_reader<> raw(wrapped.data(), wrapped.data() + wrapped.size());
            auto clean = block;
            clean.data_offset = 0; clean.compressed_size = uint32_t(wrapped.size());
            clean.flags &= ~(0x10000u | 0x20000u | 0x01000000u | 0x04000000u);
            data::mpq_archive_file_reader<decltype(raw)> decoded(name, raw,
                std::max(size_t(512), output.size()), clean, 0, archive.mpq.crypt_table);
            decoded.get_bytes(output.data(), output.size());
        }
    } else {
        auto decoded = archive.mpq.open(name);
        // The engine supports protected maps whose packed-size field is stale.
        // A diagnostic patch probe must still bound the actual sector payloads.
        for (size_t end : decoded.compressed_sectors)
            require(end <= MAX_PACKED && end <= block.compressed_size);
        decoded.get_bytes(output.data(), output.size());
    }
    return output;
}

inline std::vector<uint8_t> inspect(const char* path) {
    require(path && *path);
    bwgame::data_loading::mpq_file<reader> archive(path);
    std::vector<uint8_t> output{'S','D','P','1','1','9',0,1};
    size_t decoded_total = 0, found = 0;
    for (const char* name : NAMES) {
        size_t n = std::strlen(name);
        put32(output, uint32_t(n)); output.insert(output.end(), name, name + n);
        auto* hash = archive.mpq.find_hash_table_entry(name);
        if (!hash) { put32(output, 0xffffffffu); continue; }
        require(hash->block_index < archive.mpq.block_table.size());
        const auto& block = archive.mpq.block_table[hash->block_index];
        require(block.size <= MAX_TOTAL - decoded_total);
        auto decoded = read_member(archive, name, block);
        decoded_total += decoded.size(); ++found;
        put32(output, uint32_t(decoded.size()));
        output.insert(output.end(), decoded.begin(), decoded.end());
    }
    require(found > 0);
    return output;
}
} // namespace patch_probe119
#endif
