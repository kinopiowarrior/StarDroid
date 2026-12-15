#include "../native/remastered/compositor.h"
#include <iostream>
#include <stdexcept>
using namespace stardroid::remastered::live;
int main(){try{
 uint64_t checks=0;uint32_t random=0x71ac9765;uint8_t storage[9];
 for(unsigned light=0;light<=31;++light)for(unsigned first=0;first<256;++first)for(unsigned second=0;second<256;++second){
  // Adjacent high/low lanes and varying neighbors expose carries and masks.
  for(unsigned i=1;i<=8;++i){random=random*1664525u+1013904223u;storage[i]=uint8_t(random>>24);}
  storage[1]=first;storage[3]=second;uint8_t original[8];std::memcpy(original,storage+1,8);
  uint64_t bytes;std::memcpy(&bytes,storage+1,8);bytes=fog_rgba8(bytes,light);std::memcpy(storage+1,&bytes,8);
  for(unsigned i=0;i<8;++i){++checks;if(storage[i+1]!=(unsigned(original[i])*light+15)/31)throw std::runtime_error("packed fog rounding/carry mismatch");}
 }
 std::cout<<"RESULT {\"passed\":true,\"checks\":"<<checks<<",\"lightLevels\":32,\"adjacentLanePairs\":65536,\"unalignedStorage\":true}\n";
 }catch(const std::exception&e){std::cerr<<e.what()<<'\n';return 1;}}
