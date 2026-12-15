#pragma once
#include <cstdint>
#include <cstring>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

// Keep in agreement with MapExpansion116.java. Presentation filters are backed
// by this bounded admission check before a Classic UMS match resets the world.
namespace stardroid_map116 {
enum requirement { unknown=0, classic=1, brood_war=2 };
inline unsigned word(const uint8_t* p){return unsigned(p[0])|(unsigned(p[1])<<8);}
inline uint32_t dword(const uint8_t* p){return uint32_t(word(p))|(uint32_t(word(p+2))<<16);}
inline bool brood_war_unit(unsigned type) {
 switch(type) {
 case 34:case 58:case 60:case 61:case 62:case 63:case 88:
 case 93:case 94:case 96:case 97:case 98:case 99:case 100:case 102:case 103:case 104:case 105:
 case 128:case 129:case 175:case 189:case 190:case 200:case 201:return true;
 default:return false;
 }
}
inline bool unit_condition(unsigned type){return type==2||type==3||type==5||type==6||type==7||type==8||type==15||type==16||type==17||type==18;}
inline bool unit_action(unsigned type){return type==7||type==11||type==17||type==18||type==20||type==22||type==23||type==24||type==25||type==29||type==33||type==34||type==36||type==38||type==39||type==42||type==43||type==44||type==45||type==46||type==48||type==49||type==50||type==51||type==53;}
struct span {size_t p=0,n=0;};
inline requirement classify(const uint8_t* b,size_t size) {
 if(!b&&size)throw std::runtime_error("No scenario in this map.");
 constexpr size_t max_bytes=64u*1024*1024,max_sections=262144;
 if(size>max_bytes)throw std::runtime_error("Map scenario exceeds 64 MB.");
 std::unordered_map<std::string,span> last;std::vector<span> units,things,triggers,briefings;std::unordered_set<size_t> visited;
 bool complete=true;size_t at=0,records=0;
 while(at<=size&&size-at>=8) {
  if(!visited.insert(at).second){complete=false;break;}
  if(visited.size()>max_sections)throw std::runtime_error("Map has too many sections.");
  uint32_t raw=dword(b+at+4);int64_t n=raw<=0x7fffffffu?int64_t(raw):int64_t(raw)-0x100000000ll;
  size_t p=at+8;int64_t next=int64_t(p)+n;
  if(next<0||uint64_t(next)>size){complete=false;break;}
  if(n<0)complete=false;
  else {
   std::string tag(reinterpret_cast<const char*>(b+at),4);span s{p,size_t(n)};last[tag]=s;size_t record=0;
   if(tag=="UNIT"){units.push_back(s);record=36;}
   if(tag=="THG2"){things.push_back(s);record=10;}
   if(tag=="TRIG"){triggers.push_back(s);record=2400;}
   if(tag=="MBRF"){briefings.push_back(s);record=2400;}
   if(record){if(s.n%record)complete=false;records+=s.n;if(records>2*max_bytes)throw std::runtime_error("Map records exceed safe processing limits.");}
  }
  at=size_t(next);
 }
 if(at!=size)complete=false;
 auto get=[&](const char* tag){auto i=last.find(tag);return i==last.end()?span{}:i->second;};
 const auto ver=get("VER "),type=get("TYPE"),era=get("ERA "),dim=get("DIM ");
 unsigned version=ver.n>=2?word(b+ver.p):0;
 if(version==205||version==206)return brood_war;
 if(type.n>=4&&!std::memcmp(b+type.p,"RAWB",4))return brood_war;
 if(era.n>=2&&(word(b+era.p)&7)>=5)return brood_war;
 unsigned width=dim.n==4?word(b+dim.p):0,height=dim.n==4?word(b+dim.p+2):0;
 if(width<1||width>256||height<1||height>256)complete=false;
 for(auto s:units)for(size_t p=s.p;p+36<=s.p+s.n;p+=36)
  if(word(b+p+4)<width*32&&word(b+p+6)<height*32&&brood_war_unit(word(b+p+8)))return brood_war;
 for(auto s:things)for(size_t p=s.p;p+10<=s.p+s.n;p+=10)
  if(!(word(b+p+8)&0x1000)&&word(b+p+2)<width*32&&word(b+p+4)<height*32&&brood_war_unit(word(b+p)))return brood_war;
 for(auto s:triggers)for(size_t p=s.p;p+2400<=s.p+s.n;p+=2400) {
  bool enabled=false;for(size_t i=0;i<27;i++)enabled|=b[p+2372+i]!=0;
  if(!enabled||(dword(b+p+2368)&8))continue;
  for(size_t i=0;i<16;i++) {
   size_t q=p+i*20;unsigned id=b[q+15];if(!id)break;if(b[q+17]&2)continue;
   if(unit_condition(id)&&brood_war_unit(word(b+q+12))&&(id!=15||(dword(b+q+4)<=26&&word(b+q+18)!=0x4353)))return brood_war;
  }
  for(size_t i=0;i<64;i++) {
   size_t q=p+320+i*32;unsigned id=b[q+26];if(b[q+28]&2)continue;if(!id)break;
   if(unit_action(id)&&brood_war_unit(word(b+q+24))&&(id!=45||(dword(b+q+16)<=26&&word(b+q+30)!=0x4353)))return brood_war;
  }
 }
 for(auto s:briefings)for(size_t p=s.p;p+2400<=s.p+s.n;p+=2400) {
  bool enabled=false;for(size_t i=0;i<27;i++)enabled|=b[p+2372+i]!=0;if(!enabled)continue;
  for(size_t i=0;i<64;i++) {
   size_t q=p+320+i*32;unsigned id=b[q+26];if(!id)break;if(b[q+28]&2)continue;
   if(id==5&&brood_war_unit(word(b+q+24)))return brood_war;
  }
 }
 auto settings=get("UNIx");
 if(settings.n>=228)for(unsigned i=0;i<228;i++)if(brood_war_unit(i)&&b[settings.p+i]==0)return brood_war;
 for(const char* tag:{"TECx","UPGx"}) {
  settings=get(tag);const bool tech=tag[0]=='T';unsigned begin=tech?24:46,end=tech?44:61;
  if(settings.n>=end)for(unsigned i=begin;i<end;i++)if(b[settings.p+i]==0)return brood_war;
 }
 settings=get("PUNI");
 if(settings.n>=5700)for(unsigned player=0;player<12;player++)for(unsigned i=0;i<228;i++)
  if(brood_war_unit(i)&&b[settings.p+2964+player*228+i]==0&&b[settings.p+player*228+i]!=0)return brood_war;
 for(const char* tag:{"PTEx","PUPx"}) {
  settings=get(tag);const bool tech=tag[1]=='T';unsigned n=tech?44:61,begin=tech?24:46;
  if(settings.n<38*n)continue;
  for(unsigned player=0;player<12;player++)for(unsigned i=begin;i<n;i++) {
   bool defaults=b[settings.p+26*n+player*n+i]!=0;
   size_t available=settings.p+(defaults?24*n:player*n)+i,level=settings.p+(defaults?25*n:12*n+player*n)+i;
   if(b[level]!=0||(!defaults&&b[available]!=0))return brood_war;
  }
 }
 return complete&&(version==59||version==63||version==64)?classic:unknown;
}
inline void validate(const uint8_t* data,size_t size,bool expansion) {
 if(expansion)return;
 const auto r=classify(data,size);
 if(r==brood_war)throw std::runtime_error("This map requires Brood War. Select Brood War to play it.");
 if(r!=classic)throw std::runtime_error("This map's StarCraft compatibility could not be confirmed. Select Brood War to play it.");
}
}
