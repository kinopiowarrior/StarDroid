#include "data_loading.h"
#include <fstream>
#include <iostream>
#include <sstream>
#include <iterator>
using namespace bwgame;
int main(int argc,char**argv){try{
  if(argc!=2)throw std::runtime_error("Usage: campaign-assets146 INPUT_TSV");
  std::ifstream input(argv[1]);if(!input)throw std::runtime_error("Cannot open input list");
  std::string line;unsigned count=0;size_t bytes=0;
  while(std::getline(input,line)) {
    std::istringstream row(line);std::string path,name,expected;
    std::getline(row,path,'\t');std::getline(row,name,'\t');std::getline(row,expected);
    data_loading::mpq_file<> mpq(path.c_str());a_vector<uint8_t> actual;mpq(actual,name.c_str());
    std::ifstream reference(expected,std::ios::binary);if(!reference)throw std::runtime_error("Missing expected bytes");
    std::vector<uint8_t> want((std::istreambuf_iterator<char>(reference)),{});
    if(actual.size()!=want.size()||!std::equal(actual.begin(),actual.end(),want.begin()))throw std::runtime_error("Decoded bytes differ: "+name);
    ++count;bytes+=actual.size();
  }
  if(!count)throw std::runtime_error("Empty input list");
  std::cout<<"RESULT {\"passed\":true,\"assets\":"<<count<<",\"bytes\":"<<bytes<<"}\n";return 0;
}catch(const std::exception&e){std::cerr<<e.what()<<'\n';return 1;}}
