// Read only the caller's installed archives. Table copies stay in the temporary test directory.
#include "data_loading.h"
#include "../../native/audio.h"
#include <fstream>
#include <iostream>

int main(int argc, char** argv) {
  try {
    if (argc < 3) return 2;
    bwgame::data_loading::data_files_loader reader;
    for (int i = 2; i < argc; i++) reader.add_mpq_file(argv[i]);
    for (const char* file : {"mapdata.dat", "mapdata.tbl"}) {
      bwgame::a_vector<uint8_t> bytes;
      reader(bytes, std::string("arr/") + file);
      std::ofstream out(std::string(argv[1]) + "/" + file, std::ios::binary);
      out.write(reinterpret_cast<const char*>(bytes.data()), bytes.size());
      if (!out || bytes.empty()) throw std::runtime_error("Failed to read campaign table");
    }
    bwgame::a_vector<uint8_t> speech;
    reader(speech, "sound/terran/scv/tscrdy00.wav");
    auto clip = naudio::wav(speech.data(), speech.size());
    naudio::play_clip(clip, 62);
    int peak = 0;
    std::array<int16_t, 2048> samples;
    unsigned blocks = 0;
    while (naudio::playing(62) && blocks++ < 1500) {
      naudio::mix(samples.data(), samples.size()/2, 48000);
      for (int sample : samples) peak = std::max(peak, std::abs(sample));
    }
    if (peak == 0 || naudio::playing(62)) throw std::runtime_error("Installed unit PCM silent or stuck");
    std::cout << "PASS installed campaign tables and SCV ready line, " << blocks
              << " stereo blocks, peak " << peak << "\n";
  } catch (const std::exception& ex) {
    std::cerr << ex.what() << "\n";
    return 1;
  }
}
