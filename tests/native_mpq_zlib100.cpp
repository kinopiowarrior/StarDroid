#include "data_loading.h"
#include <fstream>
#include <iostream>
#include <vector>
#include <iterator>
using namespace bwgame;
using namespace bwgame::data_loading;
static void require(bool yes, const char* why) { if (!yes) throw std::runtime_error(why); }
static std::vector<uint8_t> read(const char* path) {
    std::ifstream in(path, std::ios::binary);
    require(bool(in), "fixture open failed");
    return std::vector<uint8_t>((std::istreambuf_iterator<char>(in)), {});
}
int main(int argc, char** argv) { try {
    require(argc == 2 || argc == 4, "usage: fixture-bundle or --extract map output");
    if (argc == 4) {
        mpq_file<> archive(argv[2]); a_vector<uint8_t> bytes;
        archive(bytes, "staredit\\scenario.chk");
        std::ofstream out(argv[3], std::ios::binary);
        out.write((char*)bytes.data(), bytes.size()); require(bool(out), "extract write failed");
        std::cout << bytes.size() << '\n'; return 0;
    }
    auto input = read(argv[1]); data_reader<> r(input.data(), input.data()+input.size());
    const unsigned cases = r.get<uint32_t>(); unsigned checks = 0;
    for (unsigned i = 0; i != cases; ++i) {
        unsigned mode=r.get<uint8_t>(), valid=r.get<uint8_t>(), padding=r.get<uint8_t>();
        size_t capacity=r.get<uint32_t>(), n=r.get<uint32_t>(), expected_size=r.get<uint32_t>();
        auto bytes = r.get_vec<uint8_t>(n), expected = r.get_vec<uint8_t>(expected_size);
        std::vector<uint8_t> output(capacity+32, 0xa7); size_t produced = 0; bool success = false;
        try {
            if (mode == 0) produced=decompress_zlib100(bytes.data(),bytes.size(),output.data()+16,capacity,padding);
            else if (mode == 1) produced=decompress(bytes.data(),bytes.size(),output.data()+16,capacity,false,true);
            else {
                mpq_data archive(bytes.data(),bytes.size()); a_vector<uint8_t> decoded;
                archive(decoded,"staredit\\scenario.chk");
                require(decoded.size()<=capacity,"archive result exceeds fixture limit");
                std::copy(decoded.begin(),decoded.end(),output.begin()+16); produced=decoded.size();
            }
            success = true;
        } catch (const std::exception&) { }
        if (success != bool(valid)) { std::cerr << "case "<<i<<" mode "<<mode<<" expected "<<valid<<'\n'; return 2; }
        ++checks;
        for (unsigned at=0;at<16;++at) { require(output[at]==0xa7 && output[16+capacity+at]==0xa7,"output guard changed"); ++checks; }
        if (success) {
            require(produced==expected.size(),"decoded length mismatch"); ++checks;
            require(std::equal(expected.begin(),expected.end(),output.begin()+16),"decoded bytes mismatch"); ++checks;
            for (size_t at=produced;at<capacity;++at) require(output[16+at]==0xa7,"decoder wrote beyond produced bytes");
            ++checks;
        }
    }
    require(r.left()==0,"trailing fixture data");
    std::cout << "RESULT {\"cases\":"<<cases<<",\"checks\":"<<checks<<"}\n";
    return 0;
} catch (const std::exception& e) { std::cerr<<e.what()<<'\n';return 1; } }
