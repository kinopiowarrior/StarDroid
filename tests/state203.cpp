// Standalone host test. No recording or diagnostic code is linked into Android.
#include "../native/runtime.cpp"
#include "state203_base.h"
#include "state203_extra.h"
#include <fstream>
#include <iostream>

int main(int argc,char** argv) {
    try {
        if (argc != 5) throw std::runtime_error("Usage: state203 CORE REPLAY OUTPUT LAST_FRAME");
        std::string core = argv[1];
        open_archive(0,core+"/StarDat.mpq"); open_archive(1,core+"/BrooDat.mpq");
        open_archive(2,core+"/patch_rt.mpq");
        std::ifstream input(argv[2],std::ios::binary|std::ios::ate);
        auto length = input.tellg();
        if (length <= 0 || length > native_replay::MAX_FILE) throw std::runtime_error("Invalid replay size");
        std::vector<uint8_t> bytes(static_cast<size_t>(length));
        input.seekg(0);
        if (!input.read(reinterpret_cast<char*>(bytes.data()), length)) throw std::runtime_error("Incomplete replay");
        int frames = std::stoi(argv[4]);
        if (frames < 0 || frames > 8192) throw std::runtime_error("Frame window outside 0..8192");
        int last = std::min(frames,native_replay::parse(bytes.data(),bytes.size()).frames);
        native_replay::open(bytes.data(),bytes.size());
        std::ofstream out(argv[3],std::ios::binary);
        out.exceptions(std::ios::badbit|std::ios::failbit);
        out.write("SDSTATE1",8);
        for (int frame=0; frame<=last; ++frame) {
            auto samples = state203::base();
            auto extra = extra203();
            samples.insert(extra.begin(),extra.end());
            state203::Bytes head;
            head.put(g_ui->st.current_frame,4); head.put(samples.size(),2);
            out << head.data;
            for (const auto& sample : samples) {
                state203::Bytes h;
                h.put(sample.first,2); h.put(sample.second.size(),4);
                out << h.data << sample.second;
            }
            if (frame<last) native_replay::advance();
        }
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n'; return 1;
    }
}
