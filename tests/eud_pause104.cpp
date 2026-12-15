#include "../native-engine/eud_pause104.h"
#include <iostream>
#include <stdexcept>
using namespace bwgame;
static unsigned checks=0;void need(bool x){++checks;if(!x)throw std::runtime_error("Pause table/state contract");}
int main(){try{
 for(unsigned owner=0;owner<8;++owner)for(unsigned n=0;n<256;++n){
  auto values=eud_pause104::defaults;bool paused=false;values[owner]=uint8_t(n);auto expected=values;
  need(eud_pause104::request(values,paused,owner,true,true,true)==(n!=0));need(paused==(n!=0));expected[owner]=uint8_t(n?n-1:0);need(values==expected);
  need(!eud_pause104::request(values,paused,owner,true,true,true));need(values==expected);
  need(eud_pause104::request(values,paused,(owner+1)%8,true,true,false)==(n!=0));need(!paused&&values==expected);
  values[owner]=uint8_t(n);need(!eud_pause104::request(values,paused,owner,true,false,true));need(values[owner]==n&&!paused);
  need(eud_pause104::request(values,paused,owner,false,true,true));need(values[owner]==n&&paused);
 }
 auto values=eud_pause104::defaults;bool paused=false;for(unsigned invalid:{8u,11u,~0u})need(!eud_pause104::request(values,paused,invalid,true,true,true));
 uint32_t value;for(uint32_t at:{0x58d714u,0x58d719u,0x58d720u,0x58d718u-100u,~0u}){need(!eud_pause104::read(values,at,value));need(!eud_pause104::write(values,at,~0u,~0u));}
 for(uint32_t at:{0x58d718u,0x58d71cu}){need(eud_pause104::read(values,at,value)&&value==0x03030303u);need(eud_pause104::write(values,at,0xdeadbeefu,0xff0055aau));need(eud_pause104::read(values,at,value)&&value==((0x03030303u&~0xff0055aau)|(0xdeadbeefu&0xff0055aau)));}
 std::cout<<"PASS "<<checks<<" asset-free exhaustive allowance transitions/unsigned bytes/masks/bounds\n";
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
