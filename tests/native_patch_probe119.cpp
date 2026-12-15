#include "../native/patch_probe119.h"
#include <fstream>
#include <iostream>

int main(int argc, char** argv) {
    try {
        if (argc != 3) return 2;
        if (std::string(argv[1]) == "--check-header-cache") {
            patch_probe119::reader cached(argv[2]);
            patch_probe119::require(cached.header_offset == 512);
            auto header = cached.header;
            auto malicious = header;
            malicious[24] = malicious[25] = malicious[26] = malicious[27] = 0x7f;
            { std::fstream file(argv[2], std::ios::in | std::ios::out | std::ios::binary);
              file.write(reinterpret_cast<const char*>(malicious.data()), malicious.size());
              file.seekp(512); file.write(reinterpret_cast<const char*>(malicious.data()), malicious.size());
              patch_probe119::require(bool(file)); }
            std::array<uint8_t, 544> read{};
            cached.seek(0); cached.get_bytes(read.data(), read.size());
            for (size_t i = 0; i != 512; ++i) patch_probe119::require(read[i] == 0);
            patch_probe119::require(std::equal(header.begin(), header.end(), read.begin() + 512));
            bwgame::data_loading::paged_reader<patch_probe119::reader> paged(cached);
            auto archive = bwgame::data_loading::make_mpq_archive_reader(paged);
            patch_probe119::require(archive.archive_offset == 512 && archive.hash_table.size() == 32);
            std::cout << "PASS cached header and masked prefix during concurrent modification\n";
            return 0;
        }
        auto data = patch_probe119::inspect(argv[1]);
        std::ofstream output(argv[2], std::ios::binary);
        output.write(reinterpret_cast<const char*>(data.data()), data.size());
        if (!output) return 1;
        std::cout << data.size() << '\n';
        return 0;
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
