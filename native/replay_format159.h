#pragma once
// Admitted SC:R metadata is deliberately narrow: unknown simulation limits or
// feature versions need an explicit implementation, never an optimistic skip.
namespace native_replay {
template<class Reader,class Base> static void read_remastered_tail159(Parsed& p,Reader& reader,Base& base,uint32_t extension_offset) {
 need(extension_offset>=base.tell() && extension_offset<=base.size(),"Remastered replay extension offset is invalid.");
 // Display names are optional. Keep their reader inside this section so
 // damaged display-only data cannot consume the simulation extensions.
 auto available=extension_offset-base.tell();
 auto start=base.get_n(available);
 auto namesBase=bwgame::data_loading::data_reader_le(start,start+available);
 auto namesReader=bwgame::data_loading::make_replay_file_reader(namesBase);
 namesReader.remastered159=true;
 std::array<uint8_t,1152> names{};
 bool decoded=false;
 try { namesReader.get_bytes(names.data(),names.size()); decoded=true; }
 catch(const std::runtime_error&) { /* Header display names remain available. */ }
 if(decoded) {
  need(!namesBase.left(),"Remastered replay extension offset is invalid.");
  for(size_t slot=0;slot<p.names.size();++slot){
   auto display=clean(names.data()+slot*96,96);
   if(!display.empty())p.names[slot]=std::move(display);
  }
 }
 std::set<std::string> seen;
 while(base.left()) {
  need(base.left()>=8&&seen.size()<8,"Truncated Remastered replay metadata.");
  std::array<uint8_t,4> tag{};base.get_bytes(tag.data(),tag.size());std::string key(tag.begin(),tag.end());
  need(seen.insert(key).second,"Duplicate Remastered replay metadata.");
  size_t encoded=base.template get<uint32_t>(),decoded=0;
  if(key=="SKIN")decoded=5600;else if(key=="LMTS")decoded=28;else if(key=="BFIX")decoded=8;
  else if(key=="CCLR")decoded=192;else if(key=="GCFG")decoded=25;
  else need(false,"Replay uses unsupported Remastered metadata.");
  need(encoded<=base.left()&&encoded<=decoded+16,"Invalid Remastered metadata size.");
  auto before=base.tell();std::vector<uint8_t> bytes(decoded);reader.get_bytes(bytes.data(),bytes.size());
  need(base.tell()-before==encoded,"Remastered metadata size does not match its block.");
  if(key=="LMTS") {
   constexpr uint32_t classic[]={5000,2500,500,1700,100,2000,500};
   constexpr uint32_t expanded[]={10000,5000,1000,3400,400,4000,1000};
   bool small=true,large=true;for(int i=0;i<7;++i){small&=u32(bytes.data()+4*i)==classic[i];large&=u32(bytes.data()+4*i)==expanded[i];}
   need(small||large,"Replay uses unsupported Remastered engine limits.");p.expanded159=large;
  } else if(key=="BFIX")need(u32(bytes.data())==4&&u32(bytes.data()+4)==0,"Replay uses unsupported Remastered simulation fixes.");
  else if(key=="GCFG") {
   need(u32(bytes.data())==1,"Replay uses an unsupported Remastered configuration version.");
   const auto build=u32(bytes.data()+4);const auto flags=bytes[21];
   const bool tournament247 = build==13515 && flags==0x22 && !p.use_map_settings && p.top_bottom159 &&
       ((bytes[18]==1 && (bytes[19]==1 || bytes[19]==2)) || (bytes[18]==2 && bytes[19]==2));
   need((build==10145&&(flags==0||flags==4))||tournament247,
        "This Remastered game build/configuration is not yet supported.");
   // Offset8 is the recording timestamp. The remaining fields are kept at the
   // observed configuration profiles until their semantics are established.
   need(u32(bytes.data()+12)==0&&bytes[16]==5&&bytes[17]==0&&((bytes[18]==1&&bytes[19]==2)||tournament247)&&bytes[20]==1&&bytes[22]==0&&bytes[23]==0&&bytes[24]==0,
        "Replay uses unsupported Remastered game configuration flags.");
   p.tournament247=tournament247;
   p.scv_fix159=build>=9713;
  }
 }
 need(seen.count("LMTS")&&seen.count("BFIX")&&seen.count("GCFG"),"Remastered replay is missing simulation metadata.");
 if(p.tournament247) {
  need(p.expansion&&p.expanded159&&p.header[129]==15&&p.header[130]==0,"Unsupported tournament replay game type.");
  int side[3]{};
  for(int i=0;i<8;++i) {
   if(p.controllers[i]==0)continue;
   auto team=p.header[161+36*i+10];
   need(p.controllers[i]==bwgame::player_t::controller_occupied&&(team==1||team==2),"Unsupported tournament replay slots.");
   ++side[team];
  }
  need(side[1]==1&&side[2]==1,"Expected one human player on each side.");
 }
}
static std::vector<uint8_t> normalized159(const Parsed& p) {
 std::vector<uint8_t> bytes;
 bytes.reserve(p.actions.size()+p.map.size()+1024+4*((p.actions.size()+8191)/8192+(p.map.size()+8191)/8192));
 auto w=bwgame::data_loading::make_vector_writer(bytes);bwgame::data_loading::crc32_t crc;
 // The decoded bytes were already checked. Raw blocks avoid recompressing a
 // whole map just to feed the existing loader, and keep allocation bounded.
 auto block=[&](const uint8_t* data,size_t size){
  w.template put<uint32_t>(crc(data,size));w.template put<uint32_t>(uint32_t((size+8191)/8192));
  for(size_t offset=0;offset<size;offset+=8192){size_t n=std::min<size_t>(8192,size-offset);w.template put<uint32_t>(uint32_t(n));w.put_bytes(data+offset,n);}
 };
 auto number=[&](uint32_t n){std::array<uint8_t,4> raw{};for(int i=0;i<4;i++)raw[i]=uint8_t(n>>(i*8));block(raw.data(),raw.size());};
 number(0x53526572);block(p.header.data(),p.header.size());number(uint32_t(p.actions.size()));block(p.actions.data(),p.actions.size());
 number(uint32_t(p.map.size()));block(p.map.data(),p.map.size());return bytes;
}
}
