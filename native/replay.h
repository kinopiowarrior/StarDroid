#pragma once
#include "ums_compat.h"
// Classic .rep playback plus an integrity-checked StarDroid settings footer.
// Computer scripts are simulated locally; the footer preserves their exact setup.
namespace native_replay {
constexpr size_t MAX_FILE=128u*1024*1024, MAX_ACTIONS=16u*1024*1024, MAX_MAP=64u*1024*1024, MAX_ARCHIVE101=32u*1024*1024;
constexpr size_t FOOTER_FIXED_BYTES101=8+4+8+8+4+5+12*12+12*4+3+4+4+4+4+4+4+8+4+8;
constexpr uint64_t MAGIC=0x3130505244445453ull; // STDDRP01
// UMS map rules, per-owner triggers and scenario checkpoints change simulation.
constexpr uint32_t ENGINE=258;
struct Rules {
 bool present=false,heroes=false,teams=false,defenders=true,network=false,extended=false,observer159=false;int difficulty=2,player=0;unsigned ai=0;
 uint64_t signature=0,initial=0;
 uint32_t engine=ENGINE;
 uint32_t timing_profile99=0,provider_rate99=bwgame::eud_provider_rate_default99,options109=0,repulse_layout109=1,match_options113=0;
 std::array<std::array<uint8_t,12>,12> alliances{};
 std::array<uint32_t,12> vision{};
 std::vector<uint8_t> eud_archive;
 std::vector<uint8_t> original_archive101;
};
struct Parsed {
 std::array<uint8_t,633> header{};bwgame::a_vector<uint8_t> actions,map,recorded_actions198;
 Rules rules;size_t classicSize=0,headerStart=0,headerEnd=0;int frames=0;bool zlibClassic245=false,expansion=true,use_map_settings=false,remastered159=false,expanded159=false,top_bottom159=false,scv_fix159=false,tournament247=false;std::string title,mapName;
 std::array<int,12> controllers{},races{};std::array<std::string,12> names{};
};
static Rules recording;
static std::string recording_error101;
static Parsed playing;
static std::vector<uint8_t> opened;
static bool active=false;
static int viewpoint=-1;
// Checkpoints are disposable accelerators, never replay-file data. Their full
// action cursor and local AI state must travel with the serialized world.
constexpr size_t MAX_CHECKPOINT_BYTES=48u*1024*1024,MAX_CHECKPOINTS=8;
constexpr int CHECKPOINT_INTERVAL=24*30,SEEK_BATCH_FRAMES=128;
struct Checkpoint {int frame=0;std::vector<uint8_t> bytes;bwgame::selection_history247 history;};
static std::vector<Checkpoint> checkpoints;
static bool seeking=false,checkpoint_disabled=false;
static int seek_target=0;
static size_t cache_bytes(){size_t n=0;for(auto& c:checkpoints)n+=c.bytes.capacity();return n;}
static void remember_checkpoint();
static bool is_active(){return active;}
static std::string clean(const uint8_t* p,size_t n) {std::string s;for(size_t i=0;i<n&&p[i];i++)if(p[i]>=32&&p[i]!=127)s+=char(p[i]);return s;}
static uint32_t u32(const uint8_t* p){return uint32_t(p[0])|uint32_t(p[1])<<8|uint32_t(p[2])<<16|uint32_t(p[3])<<24;}
static void need(bool yes,const char* why){if(!yes)throw std::runtime_error(why);}
} // namespace native_replay
#include "replay_format159.h"
namespace native_replay {
// Validate the command stream without running it or replacing the current game.
// In particular, the engine's debugging action 210 is not a classic replay
// command and can dereference an invalid unit. It must never reach execution.
template<class Block, class Command> static void walk_validated_actions197(const Parsed& p, const bwgame::a_vector<uint8_t>& actions, Block block, Command command) {
 std::array<int,256> owners;owners.fill(-1);
 for(int slot=0;slot<12;slot++) {
  uint32_t id=u32(p.header.data()+161+slot*36+4);
  if(slot<8&&id<owners.size()&&owners[id]<0)owners[id]=slot;
  bool active=p.controllers[slot]==bwgame::player_t::controller_occupied||p.controllers[slot]==bwgame::player_t::controller_computer_game;
  if(active&&slot>=8)need(p.use_map_settings,"Extra computer owners require a UMS replay.");
  if(active&&slot<8)need(id<owners.size()&&owners[id]==slot&&
   (p.races[slot]<3||(p.use_map_settings&&p.races[slot]==3)),"Invalid replay player identity or race.");
 }
 for(size_t frameAt=0;frameAt<actions.size();) {
  need(actions.size()-frameAt>=5,"Truncated replay action frame.");
  need(u32(actions.data()+frameAt)<=unsigned(p.frames),"Invalid replay action frame.");
  size_t at=frameAt+5,end=at+actions[frameAt+4];
  need(end<=actions.size(),"Truncated replay action frame.");
  block(frameAt);
  while(at<end) {
   const size_t command_start=at;
   need(end-at>=2,"Truncated replay command.");
   int owner=owners[actions[at++]];unsigned op=actions[at++];
   need(owner>=0&&owner<8&&(p.controllers[owner]==bwgame::player_t::controller_occupied||p.controllers[owner]==bwgame::player_t::controller_computer_game),"Replay command refers to an inactive or unknown player.");
   auto bytes=[&](size_t count){need(count<=end-at,"Truncated replay command.");const uint8_t* data=actions.data()+at;at+=count;return data;};
   auto word=[](const uint8_t* data){return unsigned(data[0])|(unsigned(data[1])<<8);};
   auto unitType=[&](unsigned type,bool nullable=false){need(type<unsigned(bwgame::UnitTypes::None)||(nullable&&type==unsigned(bwgame::UnitTypes::None)),"Invalid replay unit type.");};
   auto orderType=[&](unsigned type){need(type<unsigned(bwgame::Orders::None),"Invalid replay order type.");};
   auto extendedId=[&](const uint8_t* d){uint32_t raw=u32(d);need(raw<=0x7fffffffu&&(raw&4095)<=3400,"Invalid extended replay unit reference.");};
   if(op>=96&&op<=101)need(p.remastered159,"Remastered commands require a Remastered replay.");
   auto modernId=[&](const uint8_t* d){uint32_t tag=u32(d);if(tag&&tag!=65535u){unsigned slot=tag&(p.expanded159?8191u:2047u);need(p.tournament247||(slot&&slot<=(p.expanded159?3400u:1700u)),"Invalid Remastered replay unit slot.");}};
   if((op>=200&&op<=209)||op==211||op==212||op==213||op==214||op==215||op==216)need(p.rules.present,"Extended commands require a StarDroid replay footer.");
   if((op>=206&&op<=209)||op==211||op==212||op==213||op==214||op==215)need(p.use_map_settings,"EUD input commands require a Use Map Settings replay.");
   switch(op) {
    case 99:case 100:case 101:{unsigned count=bytes(1)[0];need(count<=12,"Invalid replay selection size.");for(unsigned i=0;i<count;i++)modernId(bytes(4));break;}
    case 96:{auto d=bytes(11);modernId(d+4);unitType(word(d+8),true);need(d[10]<=1,"Invalid replay queued-order flag.");break;}
    case 97:{auto d=bytes(12);modernId(d+4);unitType(word(d+8),true);orderType(d[10]);need(d[11]<=1,"Invalid replay queued-order flag.");break;}
    case 98:modernId(bytes(4));break;
    case 217:{
     need(p.rules.present&&p.rules.engine>=221&&!p.rules.network&&!p.rules.observer159
          &&owner==p.rules.player&&p.controllers[owner]==bwgame::player_t::controller_occupied,
          "Repeated critter selection requires an offline StarDroid player recording.");
     const auto* tag=bytes(4);extendedId(tag);
     const unsigned slot=u32(tag)&4095u;
     need(slot&&slot<=(p.rules.extended?3400u:1700u),"Invalid critter replay unit slot.");
     break;
    }
    case 216:need(!p.rules.network&&p.controllers[owner]==bwgame::player_t::controller_occupied,"Cinematic skip requires a single-player human replay.");break;
    case 200:case 201:case 202:{unsigned count=bytes(1)[0];need(count<=12,"Invalid replay selection size.");for(unsigned i=0;i<count;i++)extendedId(bytes(4));break;}
    case 203:{auto d=bytes(11);extendedId(d+4);unitType(word(d+8),true);need(d[10]<=1,"Invalid replay queued-order flag.");break;}
    case 204:{auto d=bytes(12);extendedId(d+4);unitType(word(d+8),true);orderType(d[10]);need(d[11]<=1,"Invalid replay queued-order flag.");break;}
    case 205:extendedId(bytes(4));break;
    case 215:need(bytes(5)[4]<=45,"Invalid replay drop-window countdown.");need(p.rules.network&&p.controllers[owner]==bwgame::player_t::controller_occupied,"Invalid replay drop-window owner.");break;
    case 206:need(bytes(2)[1]<=1,"Invalid replay EUD key state.");break;
    case 207:bytes(4);break;
    case 208:bytes(1);break;
    case 209:break;
    case 213:{const auto* d=bytes(5);need(bwgame::eud_mouse105::valid_event(d[0],word(d+1),word(d+3)),"Invalid replay EUD pointer event.");need(p.controllers[owner]==bwgame::player_t::controller_occupied,"Invalid replay EUD pointer owner.");break;}
    case 212:{unsigned mode=bytes(1)[0];need(mode<=4,"Unsupported replay EUD chat editing mode.");need(p.controllers[owner]==bwgame::player_t::controller_occupied,"Invalid replay EUD chat editor owner.");need(!mode||(p.rules.network?mode>=2:mode==1),"Replay chat mode differs from recorded scenario.");break;}
    case 214:{auto d=bytes(2);need(d[0]>=2&&d[0]<=4&&p.rules.network,"Invalid replay EUD chat recipient mode.");need(p.controllers[owner]==bwgame::player_t::controller_occupied,"Invalid replay EUD chat recipient owner.");break;}
    case 211:{unsigned size=bytes(1)[0];need(size&&size<=180,"Invalid replay EUD chat length.");const auto* data=bytes(size);need(bwgame::valid_eud_chat96(data,size),"Invalid replay EUD chat bytes.");need(p.controllers[owner]==bwgame::player_t::controller_occupied,"Invalid replay EUD chat sender.");break;}
    case 9:case 10:case 11:{unsigned count=bytes(1)[0];need(count<=12,"Invalid replay selection size.");bytes(count*2);break;}
    case 12:{auto d=bytes(7);orderType(d[0]);unitType(word(d+5));break;}
    case 13:bytes(2);break;
    case 14:bytes(4);break;
    case 19:{auto d=bytes(2);need((d[0]<=2&&d[1]<10)||(p.tournament247&&d[0]==1&&d[1]<18),"Invalid replay control group.");break;}
    case 20:{auto d=bytes(9);unitType(word(d+6),true);need(d[8]<=1,"Invalid replay queued-order flag.");break;}
    case 21:{auto d=bytes(10);unitType(word(d+6),true);orderType(d[8]);need(d[9]<=1,"Invalid replay queued-order flag.");break;}
    case 16:case 17:case 24:case 25:case 27:case 28:case 39:case 42:case 46:case 49:case 51:case 52:case 54:case 90:break;
    case 26:case 30:case 37:case 38:case 40:case 43:case 44:need(bytes(1)[0]<=1,"Invalid replay queued-order flag.");break;
    case 31:case 35:case 53:unitType(word(bytes(2)));break;
    case 32:{unsigned slot=word(bytes(2));need(slot<5||slot==254,"Invalid replay training queue slot.");break;}
    case 33:case 34:case 45:case 87:bytes(1);break;
    case 41:bytes(2);break;
    case 47:case 88:bytes(4);break;
    case 48:need(bytes(1)[0]<unsigned(bwgame::TechTypes::None),"Invalid replay technology.");break;
    case 50:need(bytes(1)[0]<unsigned(bwgame::UpgradeTypes::None),"Invalid replay upgrade.");break;
    case 92:bytes(81);break;
    case 18:
     // A classic One on One recording can include a rejected cheat request.
     // Preserve its bytes and timing. Multiplayer simulation consumes it with
     // cheats disabled, as on PC. StarDroid and single-player rules stay strict.
     if(!p.remastered159&&!p.rules.present&&p.header[60]==4&&
        std::count(p.controllers.begin(),p.controllers.begin()+8,bwgame::player_t::controller_occupied)==2 &&
        u32(bytes(4))==1)break;
     throw std::runtime_error("Replays with cheat commands are unsupported.");
    case 210:throw std::runtime_error("Replays with cheat commands are unsupported.");
    default:throw std::runtime_error("Replay contains an unsupported command.");
   }
   command(command_start,at);
  }
  frameAt=end;
 }
}
template<class Block, class Command> static void walk_validated_actions197(const Parsed& p, Block block, Command command) {
 walk_validated_actions197(p,p.actions,block,command);
}
static void validate_actions(const Parsed& p) {
 walk_validated_actions197(p, [](size_t){}, [](size_t,size_t){});
}
} // namespace native_replay
#include "replay_schedule197.h"
#include "replay_apm198.h"
namespace native_replay {
// Bound the total decoded allocation, including duplicate/overlapping string
// offsets. Sorting offsets lets us locate all terminators in one reverse scan.
static void validate_strings(const uint8_t* data,size_t size,unsigned wordSize,bool protectedTable=false) {
 // Protected CHKs may append a short STR copy. The native loader returns
 // before reading its count, leaving decoded text from the earlier copy.
 // Section byte bounds were already checked by each_map_chunk.
 if(protectedTable&&size<wordSize)return;
 need(size>=wordSize,"Truncated replay string table.");
 auto number=[&](size_t at){return wordSize==4?u32(data+at):unsigned(data[at])|(unsigned(data[at+1])<<8);};
 size_t count=number(0),budget=32u*1024*1024;
 // EUD protectors deliberately advertise inflated STR/STRx counts and use
 // data bytes as offsets. Match the bounded native loader: only complete
 // offset entries exist, invalid offsets become a fixed placeholder, and an
 // unterminated string ends at this section's boundary. Ordinary replays keep
 // strict table validation. CHK section bounds remain checked independently.
 if(protectedTable)count=std::min(count,(size-wordSize)/wordSize);
 need(count<=(size-wordSize)/wordSize&&count<=budget/sizeof(bwgame::a_string),"Replay string table is too large or truncated.");
 std::vector<uint32_t> offsets;offsets.reserve(count);size_t total=count*sizeof(bwgame::a_string);
 for(size_t i=0;i<count;i++){auto offset=number((i+1)*wordSize);
  if(offset>=size){need(protectedTable,"Invalid replay string offset.");constexpr size_t placeholder=sizeof("<invalid string offset>");need(placeholder<=budget-total,"Replay string table is too large or truncated.");total+=placeholder;}
  else offsets.push_back(offset);
 }
 std::sort(offsets.begin(),offsets.end(),std::greater<uint32_t>());
 size_t scan=size,terminator=size;
 for(auto offset:offsets){while(scan>offset){--scan;if(data[scan]==0)terminator=scan;}
  need(protectedTable||terminator<size,"Unterminated replay map string.");size_t length=terminator-offset+(terminator<size?1:0);
  need(length<=budget-total,"Replay string table is too large or truncated.");total+=length;
 }
}
// CHK fields used for allocation need admission bounds before the map loader.
template<class F> static void each_map_chunk(const Parsed& p,F&& visit) {
 std::unordered_set<size_t> visited;
 for(size_t at=0;at<p.map.size();){
  if(p.map.size()-at<8)break; // The game loader ignores opaque trailing bytes.
  if(!visited.insert(at).second)break;
  need(visited.size()<=262144,"Replay map contains too many chunks.");
  const auto* tag=p.map.data()+at;uint32_t raw=u32(tag+4);
  int64_t size=raw<=0x7fffffffu?int64_t(raw):int64_t(raw)-0x100000000ll;
  int64_t next=int64_t(at)+8+size;
  if(next<0||uint64_t(next)>p.map.size()) {
   // Protected maps can end in an opaque WAV/editor trailer. Preserve its
   // bytes and stop where the game loader stops, while rejecting truncation
   // of every gameplay/allocation-bearing section we understand.
   static const char* critical[]={"VER ","DIM ","ERA ","OWNR","SIDE","STR ","STRx","SPRP","FORC","VCOD","MTXM","THG2","MASK","UNIS","UPGS","TECS","PUNI","UPGR","PTEC","UNIx","UPGx","TECx","PUPx","PTEx","UNIT","UPRP","MRGN","TRIG","COLR"};
   for(auto name:critical)need(memcmp(tag,name,4)!=0,"Truncated replay gameplay section.");
   break;
  }
  if(size>=0)visit(tag,tag+8,size_t(size));
  at=size_t(next);
 }
}
// Some competitive maps store arbitrary bytes in the unused portion of a
// classic string directory. Recognize the two real title/description entries
// before applying the loader's bounded placeholder policy to the other slots.
// Still require a complete directory, real terminators and the allocation cap.
static bool classic_labels245(const uint8_t* data,size_t size) {
 if(size<6)return false;
 auto word=[&](size_t offset){return size_t(data[offset])|(size_t(data[offset+1])<<8);};
 size_t count=word(0);
 if(count<2||count>(size-2)/2||data[size-1]!=0)return false;
 for(size_t i:{size_t(2),size_t(4)}){
  size_t start=word(i);
  if(start<2+count*2||start>=size)return false;
 }
 return true;
}
static void validate_map(const Parsed& p,bool externalClassic=false) {
 bool haveStrings=false;
 const bool competitive=externalClassic&&!p.use_map_settings&&!p.remastered159;
 bool dimensions=false,terrain=false;unsigned width=0,height=0;
 const bool protectedStrings=p.remastered159||(p.use_map_settings&&ums_map_uses_eud95(p.map.data(),p.map.size()));
 each_map_chunk(p,[&](const uint8_t* tag,const uint8_t* data,size_t size){
  if(!memcmp(tag,"DIM ",4)) {
   // The native loader reads every DIM prefix and allocates only after the
   // final copy. Protected CHKs can discard zero/oversized earlier values.
   need(size>=4,"Replay map dimensions are missing.");width=unsigned(data[0])|(unsigned(data[1])<<8);height=unsigned(data[2])|(unsigned(data[3])<<8);
   dimensions=true;
  }else if(!memcmp(tag,"MTXM",4))terrain=true;
  else if(!memcmp(tag,"STRx",4))validate_strings(data,size,4,protectedStrings);
  else if(!memcmp(tag,"STR ",4)){
   // A short extra STR has no count. The map loader keeps the earlier table.
   if(size<2 && competitive && haveStrings)return;
   validate_strings(data,size,2,protectedStrings||(competitive&&classic_labels245(data,size)));
   haveStrings=size>=2;
  }
  else if(!memcmp(tag,"OWNR",4)||!memcmp(tag,"SIDE",4)) {
   need(size>=12,"Truncated replay player slots.");
   // Protected UMS maps retain arbitrary metadata bytes for the four extra
   // owners (for example 255/255 in the maze corpus). These are not lobby slots.
   for(int i=0;i<12;i++)need(data[i]<=8||(p.use_map_settings&&i>=8),"Invalid replay map player slots.");
  }
 });
 need(dimensions,"Replay map dimensions are missing.");
 need(width&&height&&width<=256&&height<=256,"Replay map dimensions are unsupported.");
 // MTXM copies overlay prefixes of a zero-initialized, dimension-bounded
 // tile array. A short/empty first copy is valid, as is an odd-byte tail in
 // a later copy; declared section truncation is still rejected above.
 need(terrain,"Replay map terrain is missing.");
}
static Parsed parse(const uint8_t* data,size_t size) {
 need(data&&size>=40&&size<=MAX_FILE,"Replay exceeds 128 MiB or is empty.");
 auto base=bwgame::data_loading::data_reader_le(data,data+size);
 auto reader=bwgame::data_loading::make_replay_file_reader(base);Parsed p;
 auto magic=reader.get<uint32_t>();need(magic==0x53526572||magic==0x53526573,"Unsupported replay format.");
 p.remastered159=magic==0x53526573;reader.remastered159=p.remastered159;uint32_t extension_offset=p.remastered159?base.get<uint32_t>():0;
 // Pre-extension reRS recordings can use zlib with classic 16-bit tags.
 // PKWARE blocks begin with a 0 or 1. Only enable zlib on a compressed
 // header with a valid DEFLATE header, then use one codec for every block.
 if(!p.remastered159 && base.left()>=14){
  const auto* block=data+base.tell();
  unsigned cmf=block[12],flg=block[13];
  p.zlibClassic245=u32(block+4)==1 && u32(block+8)<p.header.size() &&
   u32(block+8)>=2 && cmf==0x78 && !(flg&32) && ((cmf*256+flg)%31==0);
  reader.remastered159=p.zlibClassic245;
 }
 p.headerStart=base.tell();reader.get_bytes(p.header.data(),p.header.size());p.headerEnd=base.tell();auto* h=p.header.data();
 p.expansion=h[0]!=0;p.frames=int(u32(h+1));
 need(h[0]<=1&&p.frames>0&&p.frames<=24*60*60*24,"Replay duration is invalid.");
 p.title=clean(h+24,24);p.mapName=clean(h+97,32);
 unsigned gameType=unsigned(h[60])|(unsigned(h[61])<<8);
 need(gameType==2||gameType==3||gameType==4||gameType==10||gameType==15,"Only melee, free-for-all, One on One, Top vs Bottom and Use Map Settings replays are supported.");
 p.use_map_settings=gameType==10;p.top_bottom159=gameType==15;
 if(p.use_map_settings){
  need((unsigned(h[129])|(unsigned(h[130])<<8))==10&&h[137]==0&&h[138]==0&&h[147]==0,"Replay UMS rules disagree with its game type.");
  for(int i=0;i<8;i++)need(h[625+i]<=1,"Invalid replay starting-unit flag.");
 }
 // Header slots start at byte 161; player id/controller/race/force/name are fixed-size.
 for(int i=0;i<12;i++) {size_t at=161+i*36;p.controllers[i]=h[at+8];p.races[i]=h[at+9];p.names[i]=clean(h+at+11,25);
  need((p.controllers[i]<=8&&p.races[i]<=7)||(p.use_map_settings&&i>=8),"Invalid replay player slots.");}
 if(gameType==4){
  int competitors=0;
  for(int i=0;i<8;i++) {
   int c=p.controllers[i];
   if(c==bwgame::player_t::controller_occupied||c==bwgame::player_t::controller_computer_game||c==bwgame::player_t::controller_computer)++competitors;
  }
  need(competitors==2 && h[129]==4 && h[130]==0,"Invalid One on One replay setup.");
 }
 // UMS COLR entries are authored bytes, including palette-overrun values.
 // Preserve their raw identity as the map loader does; rendering retains its
 // existing bounded owner-color fallback. Ordinary lobby colors stay strict.
 for(int i=0;i<8;i++)need(u32(h+593+i*4)<(p.use_map_settings?256u:16u),"Invalid replay player colors.");
 auto block=[&](bwgame::a_vector<uint8_t>& out,size_t maximum){size_t n=reader.get<uint32_t>();need(n<=maximum,"Replay data is too large.");out.resize(n);if(n||!p.remastered159)reader.get_bytes(out.data(),n);};
 block(p.actions,MAX_ACTIONS);block(p.map,MAX_MAP);need(p.map.size()>=16,"Replay map is missing.");p.classicSize=base.tell();
 // Reject invalid action frame boundaries before any game is replaced.
 int previous=-1;for(size_t at=0;at<p.actions.size();) {
  need(p.actions.size()-at>=5,"Truncated replay action frame.");int frame=int(u32(p.actions.data()+at));size_t n=p.actions[at+4];at+=5;
  need(frame>=previous&&frame<=p.frames&&n<=p.actions.size()-at,"Invalid replay action timeline.");previous=frame;at+=n;
 }
 // 1.18-era files can append exactly one compressed display-name block
 // without the later extension index. Never interpret trailing bytes as rules.
 if(p.zlibClassic245 && base.left()){
  std::array<uint8_t,1152> displayNames{};
  reader.get_bytes(displayNames.data(),displayNames.size());
  need(!base.left(),"Unexpected trailing replay data.");
  for(size_t slot=0;slot<p.names.size();++slot){
   auto name=clean(displayNames.data()+slot*96,96);
   if(!name.empty())p.names[slot]=std::move(name);
  }
 }
 validate_map(p,!base.left());
 if(p.use_map_settings)validate_ums_map_compatibility(p.map.data(),p.map.size());
 if(p.remastered159)read_remastered_tail159(p,reader,base,extension_offset);
 else if(base.left()) {
  need(base.get<uint64_t>()==MAGIC,"Unsupported replay extension or Remastered replay.");
  auto engine=base.get<uint32_t>();
  // Previous recordings retain their original EUD field availability and
  // the160 AI policy, before any trigger or computer script starts.
  // All StarDroid replay versions since 221 have per-version rule switches.
  need((engine>=221 && engine<=ENGINE)||engine==217||engine==207||engine==200||engine==198||engine==197||engine==196||engine==195||engine==194||engine==193||engine==174||engine==171||engine==169||engine==168||engine==161||engine==160,"The selected replay was recorded with a different version of the app.");
  auto& r=p.rules;r.engine=engine;r.present=true;r.signature=base.get<uint64_t>();r.initial=base.get<uint64_t>();r.ai=base.get<uint32_t>();
  r.difficulty=base.get<uint8_t>();r.player=base.get<uint8_t>();auto boolean=[&](){unsigned v=base.get<uint8_t>();need(v<=1,"Invalid replay flags.");return v!=0;};r.heroes=boolean();r.teams=boolean();r.defenders=boolean();
  need(r.ai<256&&bwgame::valid_ai_difficulty112(r.difficulty)&&r.player<8,"Invalid replay setup.");
  unsigned ai=0;for(int i=0;i<8;i++)if(p.controllers[i]==bwgame::player_t::controller_computer_game)ai|=1u<<i;
  need(ai==r.ai,"Replay computer setup does not match its header.");
  for(auto& row:r.alliances)for(auto& v:row){v=base.get<uint8_t>();need(v<=2,"Invalid replay alliances.");}
  for(auto& v:r.vision){v=base.get<uint32_t>();need(v<4096,"Invalid replay vision.");}
  r.network=boolean();r.extended=boolean();r.observer159=boolean();
  if(r.observer159){need(!p.use_map_settings&&!r.network&&__builtin_popcount(r.ai)>=2,"Invalid observer replay setup.");for(int i=0;i<8;i++)need(p.controllers[i]!=bwgame::player_t::controller_occupied,"Observer replay contains a human combatant.");}
  else need(p.controllers[r.player]==bwgame::player_t::controller_occupied,"Replay player setup does not match its header.");
  r.timing_profile99=base.get<uint32_t>();r.provider_rate99=base.get<uint32_t>();r.options109=base.get<uint32_t>();r.repulse_layout109=base.get<uint32_t>();
  r.match_options113=base.get<uint32_t>();need(!(r.match_options113&~15u),"Invalid replay Match Options.");
  need(!(r.options109&~3u)&&(p.use_map_settings||!r.options109),"Invalid replay EUD options.");
  need(r.repulse_layout109<=1,"Invalid replay repulsion layout.");
  need(bwgame::eud99_valid_timing99(r.timing_profile99,r.provider_rate99),"Invalid replay EUD timing profile.");
  need(p.use_map_settings||r.timing_profile99==0,"Replay EUD timing profile requires Use Map Settings.");
  need(!r.extended||p.use_map_settings,"Extended unit capacity requires a UMS replay.");
  need(!p.use_map_settings||(!r.heroes&&!r.teams),"Replay UMS rules conflict with custom-game modes.");
  const uint32_t archive_size=base.get<uint32_t>();
  need(archive_size<=eud_archive95::max_blob_size&&base.left()>=20&&archive_size<=base.left()-20,"Invalid replay EUD archive metadata length.");
  r.eud_archive.resize(archive_size);base.get_bytes(r.eud_archive.data(),archive_size);
  eud_archive95::validate(r.eud_archive);
  need(p.use_map_settings||r.eud_archive.empty(),"EUD archive metadata requires a UMS replay.");
  const uint64_t original_identity=base.get<uint64_t>();
  const uint32_t original_size=base.get<uint32_t>();
  need(original_size<=MAX_ARCHIVE101&&base.left()>=8&&original_size<=base.left()-8,"Invalid replay original archive length.");
  need(bool(original_size)==!r.eud_archive.empty(),"Replay archive bytes and metadata disagree.");
  r.original_archive101.resize(original_size);base.get_bytes(r.original_archive101.data(),original_size);
  need(base.left()==8,"Unexpected replay data.");auto expected=base.get<uint64_t>();
  need(expected==native_save::hash_bytes(data,size-8),"Replay is damaged.");
  need(original_identity==(original_size?eud_archive95::content_hash101(r.original_archive101.data(),original_size):0),"Replay original archive content differs.");
  if(original_size){
   // Decode only after all lengths and the complete footer checksum pass, and
   // before close_game() can replace the current world. Validate both identities.
   bwgame::data_loading::mpq_data archive(r.original_archive101.data(),r.original_archive101.size());
   need(eud_archive95::build(r.original_archive101.data(),r.original_archive101.size(),archive.mpq.archive_offset)==r.eud_archive,"Replay original archive metadata differs.");
   // Opening a compressed single-unit member allocates its decoded buffer.
   // Check its declared size against the bounded scenario before opening it.
   const auto* original=archive.mpq.find_hash_table_entry("staredit/scenario.chk");
   need(original&&original->block_index<archive.mpq.block_table.size()&&archive.mpq.block_table[original->block_index].size==p.map.size(),"Replay original archive scenario size differs.");
   auto file=archive.mpq.open("staredit/scenario.chk");
   need(file.size()==p.map.size(),"Replay original archive scenario size differs.");
   std::array<uint8_t,65536> buffer{};size_t at=0;
   while(at<p.map.size()){const size_t count=std::min(buffer.size(),p.map.size()-at);file.get_bytes(buffer.data(),count);need(std::equal(buffer.begin(),buffer.begin()+count,p.map.begin()+at),"Replay original archive scenario differs.");at+=count;}
  }
 }
 if(!p.rules.present&&!p.use_map_settings)for(int i=0;i<8;i++)need(p.controllers[i]!=bwgame::player_t::controller_computer_game&&p.controllers[i]!=bwgame::player_t::controller_computer,"This computer-player replay lacks StarDroid AI settings. Record a new replay.");
 if(p.use_map_settings&&!p.rules.present&&ums_map_uses_eud95(p.map.data(),p.map.size()))
  need(false,"EUD replays require a StarDroid95 recording with recorded input and archive metadata.");
 if(p.use_map_settings)for(int i=0;i<8;i++)need(p.header[161+i*36+10]<=4,"Invalid replay force assignment.");
 if(p.top_bottom159)for(int i=0;i<8;i++)if(p.controllers[i]==bwgame::player_t::controller_occupied)need(p.header[161+i*36+10]>=1&&p.header[161+i*36+10]<=2,"Invalid Top vs Bottom team assignment.");
 validate_actions(p);
 normalize_scr_schedule197(p);
 return p;
}
static void reset(){replay_apm198.clear();g_replay_map_reader101.reset();recording=Rules();recording_error101.clear();playing=Parsed();std::vector<uint8_t>().swap(opened);active=false;viewpoint=-1;
 checkpoints.clear();seeking=false;seek_target=0;checkpoint_disabled=false;replay_seek_audio_muted=false;}
static void begin() {
 recording=Rules();recording_error101.clear();if(!g_ui||!g_ui->rep_on||g_ui->st.current_frame!=0)return;
 auto& r=recording;r.observer159=g_ui->observer159;r.extended=g_ui->st.units_container.allocation_limit>1700;r.present=true;r.player=g_ui->my_player;r.heroes=g_ui->game_st.hero_mode;r.teams=g_ui->game_st.team_game;r.difficulty=g_campaign?g_campaign->melee_ai_level:bwgame::clamp_ai_difficulty112(g_terran_ai_level);
 r.network=g_ui->network_scenario;
 r.match_options113=g_ui->game_st.match_options113;
 r.options109=g_ui->st.eud95.options109;r.repulse_layout109=g_ui->st.eud95.repulse_layout109;
 r.timing_profile99=g_ui->st.eud95.timing_profile99;r.provider_rate99=g_ui->st.eud95.provider_rate99;
 r.eud_archive=g_ui->game_st.eud_archive95;
 if(!r.eud_archive.empty()){
  if(!g_mission||g_mission->file.size()>MAX_ARCHIVE101)recording_error101="Recording this EUD map needs an original archive no larger than 32 MiB.";
  else {
   auto& file=g_mission->file;const size_t previous=file.tell();r.original_archive101.resize(file.size());
   try{file.seek(0);file.get_bytes(r.original_archive101.data(),r.original_archive101.size());file.seek(previous);}catch(...){file.seek(previous);throw;}
  }
 }
 for(int i=0;i<8;i++)if(g_ui->st.players[i].controller==bwgame::player_t::controller_computer_game)r.ai|=1u<<i;
 for(int i=0;i<12;i++){r.vision[i]=g_ui->st.shared_vision[i];for(int j=0;j<12;j++)r.alliances[i][j]=g_ui->st.alliances[i][j];}
 r.defenders=g_campaign?g_campaign->base_defence_enabled:true;r.signature=native_save::assets_signature(*g_ui,g_campaign);r.initial=bwgame::sim_checksum(g_ui->st);
}
static std::vector<uint8_t> save() {
 if(active||!g_ui||!g_ui->rep_on||!recording.present)return {};
 need(recording_error101.empty(),recording_error101.c_str());
 need(g_ui->rep.map_data_size<=MAX_MAP,"Replay scenario exceeds 64 MiB.");
 size_t history_size=0;for(const auto& block:g_ui->rep.history){need(block.size()<=MAX_ACTIONS-history_size,"Replay actions exceed 16 MiB.");history_size+=block.size();}
 const auto* data=openbw_save_replay();if(!data)return {};
 size_t n=openbw_replay_len();const size_t extras=recording.eud_archive.size()+recording.original_archive101.size();
 need(n<=MAX_FILE-FOOTER_FIXED_BYTES101&&extras<=MAX_FILE-FOOTER_FIXED_BYTES101-n,"Replay is too large.");std::vector<uint8_t> out(data,data+n);out.reserve(n+extras+FOOTER_FIXED_BYTES101);
 auto w=bwgame::data_loading::make_vector_writer(out);auto& r=recording;
 w.put<uint64_t>(MAGIC);w.put<uint32_t>(ENGINE);w.put<uint64_t>(r.signature);w.put<uint64_t>(r.initial);w.put<uint32_t>(r.ai);
 w.put<uint8_t>(r.difficulty);w.put<uint8_t>(r.player);w.put<uint8_t>(r.heroes);w.put<uint8_t>(r.teams);w.put<uint8_t>(r.defenders);
 for(auto& row:r.alliances)for(auto v:row)w.put<uint8_t>(v);for(auto v:r.vision)w.put<uint32_t>(v);
 w.put<uint8_t>(r.network);w.put<uint8_t>(r.extended);w.put<uint8_t>(r.observer159);
 w.put<uint32_t>(r.timing_profile99);w.put<uint32_t>(r.provider_rate99);w.put<uint32_t>(r.options109);w.put<uint32_t>(r.repulse_layout109);w.put<uint32_t>(r.match_options113);
 w.put<uint32_t>(uint32_t(r.eud_archive.size()));w.put_bytes(r.eud_archive.data(),r.eud_archive.size());
 w.put<uint64_t>(r.original_archive101.empty()?0:eud_archive95::content_hash101(r.original_archive101.data(),r.original_archive101.size()));
 w.put<uint32_t>(uint32_t(r.original_archive101.size()));w.put_bytes(r.original_archive101.data(),r.original_archive101.size());
 w.put<uint64_t>(native_save::hash_bytes(out.data(),out.size()));
 need(out.size()==n+extras+FOOTER_FIXED_BYTES101,"Replay footer size differs from its bounded layout.");return out;
}
static int recorded_owner(const Parsed& p){
 if(p.rules.present)return p.rules.player;
 for(int i=0;i<8;i++)if(p.controllers[i]==bwgame::player_t::controller_occupied)return i;
 return 0;
}
static std::string info(const uint8_t* data,size_t size) {
 auto p=parse(data,size);std::string s=std::to_string(p.frames)+"\t"+(p.expansion?"1":"0")+"\t"+(p.rules.present?"1":"0")+"\t"+p.mapName+"\t"+p.title;
 s+="\t"+std::string(p.use_map_settings?"1":"0")+"\t"+std::to_string(recorded_owner(p))+"\t"+std::to_string(p.header[58]);
 for(int i=0;i<8;i++)if(p.controllers[i]==bwgame::player_t::controller_occupied||p.controllers[i]==bwgame::player_t::controller_computer_game)s+="\n"+std::to_string(i)+"\t"+std::to_string(p.races[i])+"\t"+p.names[i];return s;
}
static void refresh_scenario_view(){
 if(!g_campaign)return;
 g_campaign->scenario_view_player=viewpoint;
 g_campaign->objectives=viewpoint>=0?g_campaign->scenario_objectives[viewpoint]:0;
 g_ui->campaign_speech_muted=viewpoint>=0&&g_campaign->scenario_speech_muted[viewpoint];
}
static void set_view(int owner) {
 if(!active||!g_ui)return;if(owner<0||owner>7||(g_ui->observer159&&!(g_ui->observer_players159()&(1u<<owner))))owner=-1;
 g_ui->transmission_focus_until224={};g_ui->notice_dot_until224.clear();g_ui->warned_dot225.clear();g_ui->minimap_blinks223.clear();
 viewpoint=owner;g_ui->fog_player=owner;if(g_ui->observer159)g_ui->observer_view159=owner;g_ui->current_selection_clear();g_ui->clear_fog_memory223();
 if(g_campaign)g_campaign->events.clear();refresh_scenario_view();
 if(owner>=0)g_ui->center_on(g_ui->game_st.start_locations[owner]);
}
static const char* resources() {
 static std::string text;int owner=viewpoint>=0?viewpoint:(g_ui->observer159?g_ui->observer_owner159():g_ui->my_player);
 int race=playing.races[owner];
 if(viewpoint<0&&!g_ui->current_selection.empty())if(auto* u=g_ui->get_unit(g_ui->current_selection.front());u&&u->owner<8){owner=u->owner;race=int(g_ui->unit_race(u));}
 if(race<0||race>2)race=1;auto& st=g_ui->st;
 text=std::to_string(int(st.current_minerals[owner]))+"\t"+std::to_string(int(st.current_gas[owner]))+"\t"+std::to_string(st.supply_used[owner][race].raw_value/2)+"\t"+std::to_string(std::min<int>(g_ui->max_supply95(owner,race).raw_value/2,st.supply_available[owner][race].raw_value/2));
 int activeRaces=1<<race;for(auto* u:bwgame::ptr(st.player_units[owner]))if(!g_ui->unit_dying(u)&&!g_ui->ut_turret(u)){int r=int(g_ui->unit_race(u));if(r>=0&&r<3)activeRaces|=1<<r;}
 text+="\t"+std::to_string(activeRaces);for(int r=0;r<3;r++)text+="\t"+std::to_string(st.supply_used[owner][r].raw_value/2)+"\t"+std::to_string(std::min<int>(g_ui->max_supply95(owner,r).raw_value/2,st.supply_available[owner][r].raw_value/2));
 return text.c_str();
}
static void open(const uint8_t* data,size_t size) {
 auto parsed=parse(data,size);std::vector<uint8_t> owned(data,data+size);close_game();
 try {
  playing=std::move(parsed);opened=std::move(owned);auto& p=playing;auto& r=p.rules;g_skirmish_expansion=p.expansion;
  if(!r.original_archive101.empty())g_replay_map_reader101.reset(new bwgame::data_loading::mpq_data(r.original_archive101.data(),r.original_archive101.size()));
  g_loader=new loader_t(bwgame::data_loading::data_files_directory<loader_t>(""));bwgame::game_player player(*g_loader);
  int owner=recorded_owner(p);
  auto race=bwgame::race_t(p.races[owner]>=0&&p.races[owner]<3?p.races[owner]:1);
  if(r.ai||p.use_map_settings){g_campaign=new bwgame::campaign_ui(std::move(player),owner,race);g_ui=g_campaign;g_campaign->use_map_settings=p.use_map_settings;}else g_ui=new bwgame::play_ui(std::move(player),owner,race);
  // Classic files have no StarDroid network-mode flag. Multiple occupied human
  // slots are the available evidence; our own recordings preserve it exactly.
  int humans=0;for(int i=0;i<8;i++)humans+=p.controllers[i]==bwgame::player_t::controller_occupied;
  g_ui->network_scenario=r.present?r.network:humans>1;
  g_ui->recorded_critter_events221=r.present&&r.engine>=221&&!r.network;
  if(g_campaign){g_campaign->sound_file=mission_sound;g_campaign_prefix="";}
  g_ui->exit_on_close=false;g_ui->load_data_file=load_scenario_resource101;g_ui->refresh_sound_resources102=refresh_scenario_audio102;g_ui->init();
  // Select simulation behavior before the map creates its initial units.
  g_ui->st.game->updated_ai193 = r.present && r.engine >= 193;
  g_ui->st.game->updated_rules194 = r.present ? r.engine >= 194 : p.remastered159;
  g_ui->st.game->updated_rules195 = !r.present || r.engine >= 195;
  g_ui->st.game->initial_rules197 = !r.present || r.engine >= 197;
  g_ui->st.game->initial_rules198 = !r.present || r.engine >= 198;
  g_ui->st.game->initial_rules200 = r.present && r.engine >= 200;
  g_ui->st.game->retail_parity221 = !r.present || r.engine >= 221;
  g_ui->st.game->retail_parity223 = !r.present || r.engine >= 223;
  g_ui->st.game->retail_parity224 = !r.present || r.engine >= 224;
  g_ui->st.game->retail_parity225 = !r.present || r.engine >= 225;
  g_ui->st.game->retail_parity226 = !r.present || r.engine >= 226;
  g_ui->st.game->retail_parity227 = !r.present || r.engine >= 227;
  g_ui->st.game->retail_parity228 = !r.present || r.engine >= 228;
  g_ui->st.game->retail_parity229 = !r.present || r.engine >= 229;
  g_ui->st.game->retail_parity230 = !r.present || r.engine >= 230;
  g_ui->st.game->retail_parity231 = !r.present || r.engine >= 231;
  g_ui->st.game->retail_parity232 = !r.present || r.engine >= 232;
  g_ui->st.game->retail_parity233 = !r.present || r.engine >= 233;
  g_ui->st.game->retail_parity234 = !r.present || r.engine >= 234;
  g_ui->st.game->retail_parity235 = !r.present || r.engine >= 235;
  g_ui->st.game->retail_parity236 = !r.present || r.engine >= 236;
  g_ui->st.game->retail_parity237 = !r.present || r.engine >= 237;
  g_ui->st.game->retail_parity238 = !r.present || r.engine >= 238;
  g_ui->st.game->retail_parity239 = !r.present || r.engine >= 239;
  g_ui->st.game->retail_parity240 = !r.present || r.engine >= 240;
  g_ui->st.game->retail_parity241 = !r.present || r.engine >= 241;
  g_ui->st.game->retail_parity242 = !r.present || r.engine >= 242;
  g_ui->st.game->retail_parity243 = !r.present || r.engine >= 243;
  g_ui->st.game->retail_parity244 = !r.present || r.engine >= 244;
  g_ui->st.game->retail_parity245 = !r.present || r.engine >= 245;
  g_ui->st.game->retail_parity246 = !r.present || r.engine >= 246;
  g_ui->st.game->retail_parity247 = !r.present || r.engine >= 247;
  g_ui->st.game->retail_parity248 = !r.present || r.engine >= 248;
  g_ui->st.game->retail_parity249 = !r.present || r.engine >= 249;
  g_ui->st.game->retail_parity251 = !r.present || r.engine >= 251;
  g_ui->st.game->retail_parity253 = !r.present || r.engine >= 253;
  g_ui->st.game->retail_parity254 = !r.present || r.engine >= 254;
  g_ui->st.game->retail_parity255 = !r.present || r.engine >= 255;
  g_ui->st.game->retail_parity256 = !r.present || r.engine >= 256;
  g_ui->st.game->retail_parity257 = !r.present || r.engine >= 257;
  g_ui->st.game->retail_parity258 = !r.present || r.engine >= 258;
  g_ui->st.game->retail_parity222 = !r.present || r.engine >= 222;
  if(g_ui->st.game->retail_parity222)g_ui->st.game->eud_expansion95=p.expansion;
  g_ui->st.game->retail_morph_motion203 = !r.present && p.remastered159;
  g_ui->st.game->pc_commands246 = !r.present;
  g_ui->st.game->tournament247 = p.tournament247;
  // Playback uses the default per-player trigger roster even when a recorded
  // network match enabled shared teams (sc4j ReplayStartup.createTriggers).
  bwgame::replay_functions load(g_ui->st,g_ui->current_action_state,g_ui->current_replay_state);
  load.extended_unit_limits=(r.present&&r.extended)||p.expanded159;
  load.legacy_starting_units195=r.present && r.engine<195;
  load.remastered_replay159=p.remastered159;load.remastered_scv159=p.scv_fix159;load.external_forces159=p.use_map_settings&&!r.present;load.top_bottom159=p.top_bottom159;
  g_ui->observer159=r.observer159;g_ui->observer_view159=-1;g_ui->replay_unit_tags159=p.remastered159?(p.expanded159?2:1):0;
  if(g_campaign)load.eud95_initial_kill=[](bwgame::unit_t* u){g_campaign->on_kill_unit(u);};
  // StarDroid creates all melee starting units as occupied slots, then starts
  // computer scripts. Creating them as computers changes initial order timers.
  // Rewrite only the small header used for loading; the saved file is untouched.
  if(r.present&&r.ai&&!p.use_map_settings){
   auto header=p.header;for(int i=0;i<8;i++)if(r.ai&(1u<<i))header[161+i*36+8]=bwgame::player_t::controller_occupied;
   std::vector<uint8_t> loadBytes(opened.begin(),opened.begin()+p.headerStart);loadBytes.reserve(p.classicSize+1024);auto writer=bwgame::data_loading::make_vector_writer(loadBytes);
   auto replayWriter=bwgame::data_loading::make_replay_file_writer(writer);replayWriter.put_bytes(header.data(),header.size());
   loadBytes.insert(loadBytes.end(),opened.begin()+p.headerEnd,opened.begin()+p.classicSize);load.load_replay_data(loadBytes.data(),loadBytes.size());
   for(int i=0;i<8;i++)if(r.ai&(1u<<i))g_ui->st.players[i].controller=bwgame::player_t::controller_computer_game;
  }else if(p.remastered159||p.zlibClassic245){auto normalized=normalized159(p);load.load_replay_data(normalized.data(),normalized.size());}
  else load.load_replay_data(opened.data(),p.classicSize);
  if(p.tournament247) {
   // Canceled placements in expanded replays have a transient empty type.
   // Keep its own record so it cannot alias a normal type or index units.dat.
   // Counts, strength and training explicitly exclude the empty marker.
   auto& site=g_ui->st.game->canceled_site247;
   site=bwgame::unit_type_t{};
   site.id=bwgame::UnitTypes::None;
   site.flingy=g_ui->get_flingy_type(bwgame::FlingyTypes(0));
   site.computer_ai_idle=site.human_ai_idle=site.return_to_idle=site.attack_unit=site.attack_move=
       g_ui->get_order_type(bwgame::Orders::Die);
   site.armor_upgrade=&g_ui->st.game->upgrade_types.vec.at(0);
   site.flags=bwgame::unit_type_t::flag_flyer;
   site.dimensions={{0,1},{3,5}};
   site.hitpoints=bwgame::fp8::from_raw(67372036);
   site.build_time=2;
  }
  if(g_campaign && g_ui->game_st.retail_parity223)g_campaign->ai_random=u32(p.header.data()+8);
  g_ui->st.updated_opponents196=!r.present || r.engine>=196;
  g_ui->st.normal_waves207=r.present && r.engine>=207;
  g_ui->st.combat_ai217=r.present && r.engine>=217;
  g_ui->st.eud_fields168=!(r.present&&r.engine<168);
  g_ui->st.eud_fields169=!(r.present&&r.engine<169);
  // Only recordings that explicitly declare the new ABI may use it. Older
  // app recordings and external classic replays keep the previous read view.
  g_ui->st.eud_fields171=r.present&&r.engine>=171;
  g_ui->st.eud95.options109=r.options109;g_ui->st.eud95.repulse_layout109=r.repulse_layout109;
  g_ui->st.eud95.timing_profile99=r.timing_profile99;g_ui->st.eud95.provider_rate99=r.provider_rate99;
  // Roster bytes are simulation input for PlayerArray EUD reads. Preserve the
  // recorded names before checking/advancing the initial world on any viewpoint.
  // The second classic roster is the initial replay header, not live players
  // whose controllers can change after a departure or scenario action.
  g_ui->rep.players=g_ui->st.players;
  g_ui->rep.active_player_count=p.header[56];
  g_ui->rep.slot_count=p.header[57];
  g_ui->rep.game_speed=p.header[58];
  g_ui->rep.game_name.assign(reinterpret_cast<const char*>(p.header.data()+24),24);
  std::copy_n(p.header.data()+72,25,g_ui->rep.host_name98.begin());
  g_ui->rep.map_name.assign(reinterpret_cast<const char*>(p.header.data()+97),32);
  for(size_t i=0;i<12;++i) {
   const auto* initial=p.header.data()+161+i*36;
   auto& player=g_ui->rep.players[i];
   player.controller=initial[8];player.race=bwgame::race_t(initial[9]);player.force=initial[10];
   if(i<8)player.color=int(u32(p.header.data()+593+i*4));
   auto& row=g_ui->st.eud95.player_names96[i];
   std::copy_n(p.header.data()+161+i*36+11,24,row.begin());row[24]=0;
   if(p.remastered159 && !p.names[i].empty()) g_ui->current_replay_state.player_name[i].assign(p.names[i].begin(),p.names[i].end());
   g_ui->rep.player_names[i]=g_ui->current_replay_state.player_name[i];
  }
  if(g_campaign)g_campaign->eud105_reset_client_context105();
  const_cast<bwgame::game_state&>(g_ui->game_st).eud_archive95=r.eud_archive;
  const_cast<bwgame::game_state&>(g_ui->game_st).eud_archive_content_hash101=r.original_archive101.empty()?0:eud_archive95::content_hash101(r.original_archive101.data(),r.original_archive101.size());
  const_cast<bwgame::game_state&>(g_ui->game_st).eud_expansion95=p.expansion;
  g_ui->rep_map=p.map;
  // Create Unit With Properties reads UPRP independently of the engine CHK
  // loader. A replay contains the exact CHK but not the source map's audio.
  if(p.use_map_settings)each_map_chunk(p,[&](const uint8_t* tag,const uint8_t* data,size_t size){
   if(!memcmp(tag,"UPRP",4))g_campaign->properties.assign(data,data+size);
  });
  if(!p.expansion){bwgame::game_load_functions rules(g_ui->st);for(int slot=0;slot<12;slot++){
    for(const auto& type:g_ui->game_st.unit_types.vec)if(type.is_broodwar)rules.game_st.unit_type_allowed[slot][type.id]=false;
    for(const auto& type:g_ui->game_st.upgrade_types.vec)if(type.is_broodwar){rules.game_st.max_upgrade_levels[slot][type.id]=0;g_ui->st.upgrade_levels[slot][type.id]=0;}
    for(int i=24;i<44;i++){rules.game_st.tech_available[slot][(bwgame::TechTypes)i]=false;g_ui->st.tech_researched[slot][(bwgame::TechTypes)i]=false;}
  }}
  if(g_campaign){
   const char* names[]={"scripts/aiscript.bin","scripts/bwscript.bin"};for(int i=0;i<2;i++)for(auto& a:g_loader->mpqs)if(a.mpq.file_exists(names[i])){a(g_campaign->scripts[i],names[i]);break;}
   g_campaign->supply_recovery161=!(r.present&&r.engine==160);
   g_campaign->melee_ai=!p.use_map_settings;g_campaign->melee_ai_level=r.difficulty;g_campaign->base_defence_enabled=!p.use_map_settings&&r.defenders;
   if(!p.use_map_settings)for(int i=0;i<8;i++)if(r.ai&(1u<<i))g_campaign->ai_start(i,bwgame::ai_script112(p.races[i],r.difficulty,p.expansion),0,false);
   need(g_campaign->ai_error.empty(),"Replay AI scripts are unavailable.");
  }
  if(r.present){configure_match_options113(r.match_options113);start_worker_harvesting113();configure_hero_mode(r.heroes);bwgame::game_load_functions rules(g_ui->st);rules.game_st.team_game=r.teams;
   for(int i=0;i<12;i++){g_ui->st.shared_vision[i]=r.vision[i];for(int j=0;j<12;j++)g_ui->st.alliances[i][j]=r.alliances[i][j];}
   need(native_save::assets_signature(*g_ui,g_campaign,r.engine<168?25:r.engine<169?26:r.engine<171?27:28)==r.signature,"Replay needs the same game data used to record it.");
   need(uint64_t(bwgame::sim_checksum(g_ui->st))==r.initial,"Replay initial state does not match this build.");
  }
  g_ui->rep_on=false;g_ui->spectator=true;g_ui->paused_replay_inspection=true;g_ui->competitive=false;g_ui->outcome=0;g_ui->wnd.create("StarDroid Replay",0,0,640,480);g_ui->resize(640,480);g_ui->set_image_data();
  g_ui->center_on(g_ui->game_st.start_locations[owner]);g_ui->outgoing.clear();active=true;g_ui->playback100.active=true;g_ui->playback100.controller=true;set_view(-1);openbw_set_external_cursor(1);openbw_mouse_move(-100,-100);remember_checkpoint();
 }catch(...){close_game();throw;}
}
static void advance() {
 if(!active||!g_ui||g_ui->st.current_frame>=playing.frames)return;
 g_ui->outgoing.clear();g_ui->outcome=0;
 // Execute only recorded player input; continue the same local AI simulation.
 g_ui->execute_actions(playing.actions.data(),playing.actions.data()+playing.actions.size());
 if(g_ui->game_st.eud_enabled95)for(auto& pointer:g_ui->st.eud_pointer105)bwgame::eud_mouse105::pump(pointer);
 if(g_ui->game_st.eud_enabled95&&g_ui->st.eud95.game_paused104)throw std::runtime_error("Replay has an unmatched shared pause command.");
 if(g_campaign){g_campaign->eud105_dispatch_command_buffers105();g_campaign->campaign_tick();}g_ui->state_functions::next_frame();g_ui->outgoing.clear();g_ui->outcome=0;
 if(seeking&&g_campaign)g_campaign->events.clear();refresh_scenario_view();
}
// A snapshot operation is bounded by one world, unlike replaying a long match.
// Fixed byte/count caps prevent a long replay from retaining unbounded worlds.
static void remember_checkpoint() {
 if(!active||!g_ui||checkpoint_disabled)return;
 int frame=g_ui->st.current_frame;
 for(auto& c:checkpoints)if(std::abs(c.frame-frame)<CHECKPOINT_INTERVAL)return;
 try {
  // Deferred UI events are disposable, not a checkpoint's scenario state. Keep
  // them available for ordinary playback but never retain/replay stale notices.
  struct EventsGuard {
   bwgame::campaign_ui* campaign;bwgame::a_string events;
   explicit EventsGuard(bwgame::campaign_ui* c):campaign(c){if(campaign)events.swap(campaign->events);}
   ~EventsGuard(){if(campaign)events.swap(campaign->events);}
  } pendingEvents(g_campaign);
  native_save::HostState host;auto bytes=native_save::save(*g_ui,g_campaign,host);
  if(bytes.capacity()>MAX_CHECKPOINT_BYTES){checkpoint_disabled=true;return;}
  // Reserve room before installing the new checkpoint. Always retain frame zero.
  while(checkpoints.size()>=MAX_CHECKPOINTS||cache_bytes()+bytes.capacity()>MAX_CHECKPOINT_BYTES){
   if(checkpoints.size()<=1)return;
   size_t remove=1;int tightest=std::numeric_limits<int>::max();
   for(size_t i=1;i<checkpoints.size();i++){
    int next=i+1<checkpoints.size()?checkpoints[i+1].frame:frame;
    int gap=std::abs(next-checkpoints[i-1].frame);
    if(gap<tightest){tightest=gap;remove=i;}
   }
   checkpoints.erase(checkpoints.begin()+remove);
  }
  checkpoints.push_back({frame,std::move(bytes),g_ui->current_action_state.history247});
  std::sort(checkpoints.begin(),checkpoints.end(),[](const Checkpoint& a,const Checkpoint& b){return a.frame<b.frame;});
 }catch(const std::exception&){
  // A large or unsupported snapshot must not make a valid replay unplayable.
  // Backward seeks can always reload its original, already-validated bytes.
  checkpoint_disabled=true;
 }
}
static void silence_seek_audio(){
 for(int ch=0;ch<naudio::first_frontend_channel224;ch++)naudio::stop(ch);naudio::stop(62);
 if(g_ui)for(auto& c:g_ui->sound_channels)c.playing=false;
}
static void clear_seek_presentation(){
 if(!g_ui)return;
 g_ui->transmission_focus_until224={};g_ui->notice_dot_until224.clear();g_ui->warned_dot225.clear();g_ui->minimap_blinks223.clear();
 g_ui->current_selection_clear();g_ui->clear_fog_memory223();
#ifdef STARDROID_HD2_RUNTIME
 g_ui->hd2_terrain.clear_observations();
#endif
 g_ui->outgoing.clear();g_ui->outcome=0;g_ui->rep_on=false;
 g_ui->events_seeded=false;g_ui->last_life.clear();g_ui->last_stim.clear();g_ui->announced.clear();
 g_ui->alerts.clear();g_ui->advisor_queue.clear();g_ui->ready_notifications=0;g_ui->technology_notifications=0;
 g_ui->rescue_notifications=0;g_ui->msg_log.clear();
 if(g_ui->error_seq==g_ui->nuclear_warning_seq){g_ui->error_text.clear();++g_ui->error_seq;}
 if(g_campaign)g_campaign->events.clear();refresh_scenario_view();
 silence_seek_audio();
}
// Queue only: touch events never run catch-up work or reload the world.
static void seek(int target){
 if(!active||!g_ui)return;
 seek_target=std::max(0,std::min(playing.frames,target));
 seeking=seek_target!=g_ui->st.current_frame;
 replay_seek_audio_muted=seeking;if(seeking)silence_seek_audio();else clear_seek_presentation();
}
static void cancel_seek(){
 if(seeking)clear_seek_presentation();seeking=false;replay_seek_audio_muted=false;
 seek_target=g_ui?g_ui->st.current_frame:0;
}
static void pump_seek(){
 if(!seeking||!active||!g_ui)return;
 int target=seek_target;
 auto deadline=std::chrono::steady_clock::now()+std::chrono::milliseconds(6);
 Checkpoint* best=nullptr;
 for(auto& c:checkpoints)if(c.frame<=target&&(!best||c.frame>best->frame))best=&c;
 bool restore=g_ui->st.current_frame>target||(best&&best->frame>g_ui->st.current_frame);
 if(restore){
  auto camera=g_ui->screen_pos;int owner=viewpoint;bool paused=g_ui->paused;
  auto playback=g_ui->playback100;
  int width=g_ui->screen_width,height=g_ui->screen_height,inset=g_ui->hud_bottom_inset;
  auto scale=g_ui->minimap_scale;int volume=g_ui->global_volume;
  bool terrain=g_ui->minimap_terrain,lines=g_ui->show_order_lines,edge=g_ui->host_controls_edge_scroll;
  bool larvae=g_ui->original_larvae_selection,single=g_ui->single_larva_morph;
  if(best){native_save::restore(*g_ui,g_campaign,best->bytes);g_ui->current_action_state.history247=best->history;}
  else {
   // No retained anchor (for example, an oversized map): reload one world,
   // then resume bounded work next tick. open() owns its input before reset().
   open(opened.data(),opened.size());
   openbw_resize(width,height);openbw_set_view_scale(scale);g_ui->hud_bottom_inset=inset;
   g_ui->global_volume=volume;g_ui->minimap_terrain=terrain;g_ui->show_order_lines=lines;
   g_ui->host_controls_edge_scroll=edge;g_ui->original_larvae_selection=larvae;g_ui->single_larva_morph=single;
  }
  g_ui->transmission_focus_until224={};g_ui->notice_dot_until224.clear();g_ui->warned_dot225.clear();g_ui->minimap_blinks223.clear();
 viewpoint=owner;g_ui->fog_player=owner;if(g_ui->observer159)g_ui->observer_view159=owner;g_ui->screen_pos=camera;g_ui->clamp_viewport();g_ui->paused=paused;g_ui->playback100=playback;
  seeking=true;seek_target=target;replay_seek_audio_muted=true;clear_seek_presentation();
  // Return immediately after the world-sized restore/reload operation.
  if(g_ui->st.current_frame==target)cancel_seek();
  return;
 }
 auto volume=g_ui->global_volume;g_ui->global_volume=0;
 try {
  for(int count=0;count<SEEK_BATCH_FRAMES&&g_ui->st.current_frame<target;count++){
   advance();
   if(std::chrono::steady_clock::now()>=deadline)break;
  }
 }catch(...){g_ui->global_volume=volume;cancel_seek();throw;}
 g_ui->global_volume=volume;
 if(g_ui->st.current_frame==target){remember_checkpoint();cancel_seek();}
 else if(g_ui->st.current_frame%CHECKPOINT_INTERVAL<SEEK_BATCH_FRAMES)remember_checkpoint();
}
static void step(){
 if(!active||!g_ui||g_ui->paused||g_ui->playback100.paused||seeking)return;
 advance();
 if(g_ui->st.current_frame%CHECKPOINT_INTERVAL==0)remember_checkpoint();
}
} // namespace native_replay
