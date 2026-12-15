#pragma once
#include "map_compat116.h"
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <stdexcept>
#include <unordered_set>

// Bound protected CHK traversal before loading. EUD execution uses the virtual
// address interpreter; unsupported executed operations produce exact diagnostics.
inline bool ums_map_uses_eud95(const uint8_t* data,size_t size) {
 if(!data&&size)throw std::runtime_error("Missing UMS scenario data.");
 if(size>64u*1024*1024)throw std::runtime_error("UMS scenario exceeds 64 MB.");
 auto word=[](const uint8_t* p){return unsigned(p[0])|(unsigned(p[1])<<8);};
 auto dword=[](const uint8_t* p){return uint32_t(p[0])|(uint32_t(p[1])<<8)|(uint32_t(p[2])<<16)|(uint32_t(p[3])<<24);};
 auto extended=[](unsigned type){return type==228||type>232;};
 bool has_eud=false;
 auto compatible=[&](bool ordinary){has_eud|=!ordinary;};
 std::unordered_set<size_t> visited;
 for(size_t at=0;at<=size&&size-at>=8;){
  if(!visited.insert(at).second)break;
  if(visited.size()>262144)throw std::runtime_error("UMS scenario section limit exceeded.");
  uint32_t raw=dword(data+at+4);
  int64_t length=raw<=0x7fffffffu?int64_t(raw):int64_t(raw)-0x100000000ll;
  int64_t next=int64_t(at)+8+length;
  // Match the map loader's protected-CHK traversal: bounded signed jumps and
  // cycle detection. A jump contributes no section body.
  if(next<0||uint64_t(next)>size)break;
  if(length>=0&&!std::memcmp(data+at,"TRIG",4)){
   for(size_t offset=at+8;size_t(next)-offset>=2400;offset+=2400){
    const auto* t=data+offset;bool owned=false;
    for(int i=0;i<27;i++)owned|=t[2372+i]!=0;
    if(!owned||(dword(t+2368)&8))continue;
    for(int i=0;i<16;i++){const auto* c=t+i*20;if(!c[15])break;if(c[17]&2)continue;
     if(c[15]==15)compatible(dword(c+4)<=26&&!extended(word(c+12))&&word(c+18)!=0x4353);
    }
    for(int i=0;i<64;i++){const auto* a=t+320+i*32;if(a[28]&2)continue;if(!a[26])break;
     if(a[26]==45)compatible(dword(a+16)<=26&&!extended(word(a+24))&&word(a+30)!=0x4353);
    }
   }
  }
  at=size_t(next);
 }
 return has_eud;
}
inline void validate_ums_map_compatibility(const uint8_t* data,size_t size) {
 (void)ums_map_uses_eud95(data,size);
}
