#include "data_loading.h"
#include <fstream>
#include <iostream>
#include <sstream>

// Filenames are raw MPQ bytes passed as hex, never locale-dependent argv text.
int main(int argc, char** argv) {
  if (argc != 3) return 2;
  bwgame::data_loading::mpq_file<> archive(argv[1]);
  std::ifstream list(argv[2]); std::string line; int checks = 0;
  while (std::getline(list, line)) {
    std::istringstream row(line); std::string name_hex, payload_hex, locale_text;
    row >> name_hex >> payload_hex >> locale_text;
    auto unhex=[](const std::string& hex) {
      bwgame::a_string out;
      for (size_t p=0;p+1<hex.size();p+=2) out.push_back(char(std::stoul(hex.substr(p,2),nullptr,16)));
      return out;
    };
    auto name=unhex(name_hex), expected=unhex(payload_hex);
    auto* found=archive.mpq.find_hash_table_entry(name);
    if (!found || found->locale != std::stoul(locale_text,nullptr,16)) {
      std::cerr << "locale/lookup mismatch " << name_hex << "\n"; return 1;
    }
    bwgame::a_vector<uint8_t> actual; archive(actual,name);
    if (actual.size()!=expected.size() || !std::equal(actual.begin(),actual.end(),reinterpret_cast<const uint8_t*>(expected.data()))) {
      std::cerr << "payload mismatch " << name_hex << "\n"; return 1;
    }
    ++checks;
  }
  std::cout << "native MPQ checks " << checks << " PASS\n";
  return checks ? 0 : 1;
}
