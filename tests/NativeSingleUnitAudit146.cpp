#include "data_loading.h"
#include <fstream>
#include <iostream>
#include <iterator>

int main(int argc, char** argv) {
  try {
    if (argc != 4) return 2;
    bwgame::data_loading::file_reader<> disk(argv[1]);
    auto archive = bwgame::data_loading::make_mpq_archive_reader(disk);
    auto file = archive.open("staredit/scenario.chk");
    std::ifstream reference(argv[2], std::ios::binary);
    std::vector<uint8_t> expected((std::istreambuf_iterator<char>(reference)), {});
    if (file.size() != expected.size()) throw std::runtime_error("wrong declared length");
    std::vector<uint8_t> actual(file.size());
    const size_t chunks[] = {1, 3, 4, 511, 4095, 4096, 4097, 65535, 65536};
    file.get_bytes(nullptr, 0);
    size_t at = 0, i = 0;
    while (at < actual.size()) {
      const size_t n = std::min(actual.size() - at, chunks[i++ % 9]);
      file.get_bytes(actual.data() + at, n);
      at += n;
    }
    if (actual != expected) throw std::runtime_error("decoded bytes differ");
    bool rejected = false;
    try { uint8_t extra; file.get_bytes(&extra, 1); }
    catch (const std::exception&) { rejected = true; }
    if (!rejected) throw std::runtime_error("read after end accepted");
    // Reopening must reset the whole-file cipher state and compressed buffer.
    bwgame::a_vector<uint8_t> whole;
    bwgame::data_loading::mpq_file<> second(argv[1]);
    second(whole, "staredit/scenario.chk");
    if (whole.size() != expected.size() || !std::equal(whole.begin(), whole.end(), expected.begin()))
      throw std::runtime_error("whole-file read differs from chunked read");
    std::cout << "PASS " << argv[3] << " " << actual.size() << '\n';
  } catch (const std::exception& error) {
    std::cerr << error.what() << '\n';
    return 1;
  }
}
