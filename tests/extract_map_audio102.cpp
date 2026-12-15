// Inventory helper: use the production MPQ reader, preserve raw CHK filename bytes.
#include "data_loading.h"
#include <fstream>
#include <iostream>
#include <sstream>
#include <iomanip>
#include <filesystem>
using namespace bwgame;
static int hex(char c){if(c>='0'&&c<='9')return c-'0';if(c>='a'&&c<='f')return c-'a'+10;if(c>='A'&&c<='F')return c-'A'+10;throw std::runtime_error("Invalid request hex");}
int main(int argc,char**argv){try{
 if(argc!=4)throw std::runtime_error("Usage: extract-map-audio102 ARCHIVE REQUESTS OUTPUT_DIR");
 data_loading::mpq_file<> archive(argv[1]);std::ifstream input(argv[2]);std::filesystem::create_directories(argv[3]);std::string line;
 while(std::getline(input,line)){
  auto tab=line.find('\t');if(tab==std::string::npos)throw std::runtime_error("Invalid request row");
  auto id=line.substr(0,tab),text=line.substr(tab+1);if(id.empty()||id.find_first_not_of("0123456789")!=std::string::npos||text.size()%2)throw std::runtime_error("Invalid request shape");
  a_string name;for(size_t i=0;i<text.size();i+=2)name.push_back(char(hex(text[i])*16+hex(text[i+1])));
  try{if(!archive.mpq.file_exists(name)){std::cout<<id<<"\tmissing\t0\n";continue;}
   auto reader=archive.mpq.open(name);if(reader.size()>128u*1024u*1024u)throw std::runtime_error("Audio inventory input exceeds128MiB");
   a_vector<uint8_t> bytes(reader.size());reader.get_bytes(bytes.data(),bytes.size());
   std::ofstream out(std::filesystem::path(argv[3])/(id+".bin"),std::ios::binary);out.write(reinterpret_cast<const char*>(bytes.data()),bytes.size());if(!out)throw std::runtime_error("Cannot write inventory output");
   std::cout<<id<<"\tread\t"<<bytes.size()<<"\n";
  }catch(const std::exception& e){std::string why=e.what();for(char&c:why)if(c=='\n'||c=='\r'||c=='\t')c=' ';std::cout<<id<<"\terror\t"<<why<<"\n";}
 }
 return input.bad()?1:0;
}catch(const std::exception&e){std::cerr<<e.what()<<'\n';return 1;}}
