// Asset-free bounds and byte-exact dirty-grid regression.
#include "../native-engine/eud_redraw103.h"
#include <cstdio>
#include <stdexcept>
using namespace bwgame::eud_redraw103;
static unsigned checks=0;
static void require(bool okay){++checks;if(!okay)throw std::runtime_error("dirty-grid regression");}
int main(){try{
 memory tiles{};uint32_t value=9;require(!dirty(tiles));require(!advance(tiles));
 for(unsigned i=0;i<bytes;i+=4){
  uint32_t expected=0x81020408u^i;require(write(tiles,base+i,expected,~0u));
  require(read(tiles,base+i,value)&&value==expected);
  require(write(tiles,base+i,0xffffffffu,0x00008001u));
  require(read(tiles,base+i,value)&&value==(expected|0x00008001u));
 }
 const auto saved=tiles;
 for(uint32_t at:{0u,base-4,base+1,base+bytes,0xfffffffcu}){
  require(!write(tiles,at,42,~0u));require(!read(tiles,at,value));require(tiles==saved);
 }
 require(dirty(tiles));require(advance(tiles));require(!dirty(tiles));require(!advance(tiles));
 require(saved!=tiles);tiles=saved;require(advance(tiles));
 for(auto byte:tiles)require(byte==0);
 std::printf("PASS %u dirty-grid assertions\n",checks);return 0;
}catch(const std::exception& e){std::fprintf(stderr,"FAIL %s\n",e.what());return 1;}}
