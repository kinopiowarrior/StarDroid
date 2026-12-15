// Compare Java preview classification with the actual native admission helper.
#include "ums_compat.h"
#include <fstream>
#include <iostream>
#include <iterator>
#include <vector>
int main(int argc,char**argv){try{
 for(int i=1;i<argc;i++){
  std::ifstream input(argv[i],std::ios::binary);
  if(!input)throw std::runtime_error("Cannot read supplied CHK");
  std::vector<uint8_t> data((std::istreambuf_iterator<char>(input)),{});
  std::cout<<argv[i]<<'\t'<<int(ums_map_uses_eud95(data.data(),data.size()))<<'\n';
 }
}catch(const std::exception&e){std::cerr<<e.what()<<'\n';return 1;}}
