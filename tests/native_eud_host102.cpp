#define EUD_AI96_NO_MAIN
#include "native_eud_ai96.cpp"
#undef EUD_AI96_NO_MAIN
static const std::string title97="A synchronized room title beyond twenty-four bytes";
static void open_session97(const std::string& map,int viewer=0,bool network=true){
 close_game();open_archive(3,map);int races[8]={1,1,1,1,1,1,1,1},controllers[8]={1,network?1:0,0,0,0,0,0,0};
 const std::array<std::string,8> names{{"Host","Different Guest","","","","","",""}};
 configured_init(640,480,viewer,races,controllers,0,true,false,network,nullptr,false,false,true,nullptr,&names);
 g_ui->rep.game_name.assign(title97.begin(),title97.end());
}
static std::array<uint32_t,8> session_words97(bool routed=false){
 std::array<uint32_t,8> words{};const std::array<uint32_t,8> addresses{{0x6d0f48,0x6d0f4c,0x6d0f50,0x6d0f54,0x6d0f58,0x6d0f5c,0x51ce84,0x51ce8c}};
 for(size_t i=0;i<words.size();++i){if(routed)words[i]=g_campaign->eud95_read(addresses[i]);else check96(g_campaign->eud97_readonly_session97(addresses[i],words[i]),"Session view is unmapped");}
 return words;
}
static std::array<uint8_t,633> session_header97(){
 const auto* p=openbw_save_replay();check96(p!=nullptr,"Native replay writer unavailable");
 auto base=bwgame::data_loading::data_reader_le(p,p+openbw_replay_len());auto reader=bwgame::data_loading::make_replay_file_reader(base);
 check96(reader.get<uint32_t>()==0x53526572,"Invalid native replay magic");std::array<uint8_t,633> h{};reader.get_bytes(h.data(),h.size());return h;
}
static void native_views97(const std::string& map){
 open_session97(map);auto& c=*g_campaign;c.eud95_initialize();const auto header=session_header97();
 for(unsigned i=0;i<24;++i)check96(header[24+i]==uint8_t(title97[i]),"Replay +24 contains local recorder instead of room title");
 for(unsigned i=0;i<6;++i)check96(c.eud95_read(0x6d0f48+4*i)==c.eud95_le(header.data()+24+4*i),"Room title differs from recorded native header");
 auto longTitle=c.rep.game_name;c.rep.game_name="Hi";
 check96(c.eud95_read(0x6d0f48)==0x6948&&c.eud95_read(0x6d0f4c)==0&&c.eud95_read(0x6d0f5c)==0,"Short room title was not padded");c.rep.game_name=longTitle;
 c.rep.game_name.resize(24);for(unsigned i=0;i<24;++i)c.rep.game_name[i]=char(0x80u+i);
 const auto rawHeader=session_header97();for(unsigned i=0;i<24;++i)check96(rawHeader[24+i]==0x80u+i,"Replay title dropped a raw nonASCII byte");
 for(unsigned i=0;i<6;++i)check96(c.eud95_read(0x6d0f48+4*i)==c.eud95_le(rawHeader.data()+24+4*i),"Raw 24-byte title view differs from native writer");c.rep.game_name=longTitle;
 const auto baseline=session_words97();const auto beforeHash=sync89();c.rep.game_name[0]^=1;check96(sync89()!=beforeHash,"Visible room title is absent from canonical hash");c.rep.game_name[0]^=1;
 c.rep.game_name[30]^=1;check96(sync89()==beforeHash,"Nonvisible room title suffix changed EUD canonical identity");c.rep.game_name[30]^=1;
 for(uint32_t at=0x51ce70;at<0x51ce8c;at+=4)check96(c.eud95_read(at)==native_network_turn_frames97,"Turn view differs from native scheduler batch");
 std::array<std::vector<uint8_t>,8> empty;net_apply_all(empty);check96(net_remaining==int(native_network_turn_frames97),"Shared EUD turn constant is not used by native scheduling");
 for(unsigned i=0;i<native_network_turn_frames97;++i)net_step();check96(net_remaining==0&&c.st.current_frame==int(native_network_turn_frames97),"Native batch consumed a different frame count");
 for(uint32_t at:{0x6d0f48u,0x6d0f5cu,0x51ce70u,0x51ce84u,0x51ce88u,0x51ce8cu}){
  const uint32_t original=c.eud95_read(at);c.eud95_write(at,original^0xa55a0ff0u);check96(c.eud95_read(at)==(original^0xa55a0ff0u),"Session destructive reader lost its temporary value");
  c.eud95_write(at,original);check96(c.eud95_read_shadow.empty(),"Restored session reader retained a shadow");
 }
 const int originalFrame=c.st.current_frame;
 for(int frame:{0,1,438,102261126,102261127,2147483647}){c.st.current_frame=frame;check96(c.eud95_read(0x51ce8c)==0u-uint32_t(frame)*42u,"Virtual clock sign, epoch or uint32 wrap differs");}
 c.st.current_frame=438;auto clock=c.eud95_read(0x51ce8c);c.my_player=1;c.st.eud95.owner=1;c.st.eud95.speed_intervals97[6]=1;
 check96(c.eud95_read(0x51ce8c)==clock,"Virtual clock depends on viewpoint or wall pacing");c.my_player=0;c.st.eud95.owner=0;c.st.eud95.speed_intervals97[6]=42;c.st.current_frame=originalFrame;
 uint32_t ignored=0;for(uint32_t at:{0x6d0f44u,0x6d0f60u,0x6d0f49u,0x51ce6cu,0x51ce90u})check96(!c.eud97_readonly_session97(at,ignored),"Session view escaped its proven boundary");
 const auto expected=session_words97();const auto savedWorld=world_bytes89();auto saved=net_save();const auto savedHash=sync89();c.rep.game_name="Discarded future";net_restore(saved);
 check96(session_words97()==expected&&sync89()==savedHash,"Session save rewind lost room/turn/clock data");compare_world89(savedWorld,"Session save rewind changed canonical world");
 open_session97(map,0,false);g_campaign->eud95_initialize();for(uint32_t at=0x51ce70;at<0x51ce8c;at+=4)check96(g_campaign->eud95_read(at)==1,"Solo session reports network turn batching");
}
static void session_replay97(const std::string& map){
 open_session97(map,0);const auto initial=session_words97();const auto initialHash=sync89();
 open_session97(map,1);check96(session_words97()==initial&&sync89()==initialHash,"Local recorder name leaked into synchronized session views");
 open_session97(map,0);std::vector<std::array<uint32_t,8>> words;std::vector<uint64_t> hashes;
 for(int i=0;i<120;++i){tick96();words.push_back(session_words97(true));hashes.push_back(sync89());}
 const auto replay=native_replay::save();const auto parsed=native_replay::parse(replay.data(),replay.size());
 for(unsigned i=0;i<24;++i)check96(parsed.header[24+i]==uint8_t(title97[i]),"Recorded session title differs");
 for(int viewer:{-1,0,1}){native_replay::open(replay.data(),replay.size());native_replay::set_view(viewer);
  for(int i=0;i<120;++i){tick96();check96(session_words97(true)==words[i],"Replay session data or virtual clock differs by viewpoint");check96(sync89()==hashes[i],"Replay session data desynchronized canonical hash");}}
}

static std::array<uint32_t,7> host_words98(bool routed=false){
 std::array<uint32_t,7> words{};
 for(unsigned i=0;i<7;++i){if(routed)words[i]=g_campaign->eud95_read(0x6d0f78u+i*4);else check96(g_campaign->eud97_readonly_session97(0x6d0f78u+i*4,words[i]),"Host identity view unmapped");}
 return words;
}
static const std::array<std::string,8> host_names98{{"Guest","HOST-\xe4\xb8\xbb\xe5\x82\xac\xe8\x80\x85","","","","","",""}};
static void open_host98(const std::string& map,int viewer=0,bool network=true,int host=1){
 close_game();open_archive(3,map);int races[8]={1,1,1,1,1,1,1,1},controllers[8]={1,1,0,0,0,0,0,0};
 if(!network)controllers[1-viewer]=0;
 configured_init(640,480,viewer,races,controllers,0,true,false,network,nullptr,false,false,true,nullptr,&host_names98,host);
}
static void host_identity98(const std::string& map){
 open_host98(map);auto& c=*g_campaign;
 check96(std::string(reinterpret_cast<const char*>(c.rep.host_name98.data()))==host_names98[1],"Host identity used local viewer rather than authoritative slot");
 check96(c.rep.player_name=="Guest","Host identity changed local recorder label");
 auto header=session_header97();for(unsigned i=0;i<25;++i)check96(header[72+i]==c.rep.host_name98[i],"Replay host field differs from canonical host");
 for(unsigned i=0;i<7;++i)check96(host_words98()[i]==c.eud95_le(header.data()+72+i*4),"Packed host DWORD differs from actual replay header");
 const auto initial=host_words98();const auto initialHash=sync89();
 c.rep.player_name="Different viewer";check96(host_words98()==initial&&sync89()==initialHash,"Viewer-local name changes shared host identity");
 c.rep.host_name98[24]=0xa5;check96(sync89()!=initialHash,"Host buffer final byte missing from hash");
 c.rep.map_name="XYZmap";check96(host_words98().back()==0x5a5958a5u,"Final host DWORD did not include adjacent map bytes");
 auto raw=host_words98();const auto savedHash=sync89();const auto saved=net_save();check96(saved[8]==15,"Host snapshot not schema15");
 c.rep.host_name98.fill('F');c.rep.map_name="Future";auto copy=saved;net_restore(copy);
 check96(host_words98()==raw&&sync89()==savedHash,"Host and adjacent map bytes lost on saved rewind");
 c.rep.map_name[3]='Q';check96(sync89()==savedHash,"Unexposed map suffix entered host identity hash");
 c.rep.map_name[2]^=1;check96(sync89()!=savedHash,"Exposed adjacent map byte absent from hash");
 net_restore(copy);for(unsigned i=0;i<7;++i){const uint32_t address=0x6d0f78+i*4,old=c.eud95_read(address);
  c.eud95_write(address,old^0x55aa00ffu);check96(c.eud95_read(address)==(old^0x55aa00ffu),"Destructive host reader lost temporary bits");
  reject96([&]{net_save();},"Incomplete readonly host shadow was saved");
  c.eud95_write(address,old);check96(c.eud95_read_shadow.empty(),"Host reader shadow did not restore");}
 uint32_t ignored=0;for(uint32_t at:{0x6d0f74u,0x6d0f79u,0x6d0f94u})check96(!c.eud97_readonly_session97(at,ignored),"Host adapter escaped proven memory field");
 auto corrupt=copy;corrupt.pop_back();const auto before=sync89();reject96([&]{net_restore(corrupt);},"Truncated host snapshot accepted");check96(sync89()==before,"Rejected host snapshot mutated live world");
 open_host98(map,1);check96(host_words98()==initial&&sync89()==initialHash,"Peer viewpoint changes authoritative host metadata");
 open_host98(map,1,false,1);check96(std::string(reinterpret_cast<const char*>(g_ui->rep.host_name98.data()))==host_names98[1],"Solo host uses wrong occupied slot");
 int races[8]={1,1,1,1,1,1,1,1},controllers[8]={1,1,0,0,0,0,0,0};
 for(int bad:{-2,2,8})reject96([&]{configured_init(640,480,0,races,controllers,0,true,false,true,nullptr,false,false,true,nullptr,&host_names98,bad);},"Invalid shared host slot accepted");
 std::cout<<"PASS host field, exact replay header, moved host, UTF8, readonly shadows, schema15, hash and atomic rejection\n";
}
static void host_replay98(const std::string& map){
 open_host98(map);std::vector<std::array<uint32_t,7>> words;std::vector<uint64_t> hashes;std::vector<uint8_t> saved;
 for(int i=0;i<240;++i){tick96();words.push_back(host_words98(true));hashes.push_back(sync89());if(i==79)saved=net_save();}
 const auto replay=native_replay::save();const auto metadata=native_replay::parse(replay.data(),replay.size());
 check96(metadata.title==native_replay::clean(metadata.header.data()+24,24),"Replay browser title read the host-name field");
 check96(metadata.title!=host_names98[1],"Replay browser replaced room title with host identity");
 auto expected=world_bytes89();net_restore(saved);
 for(int i=80;i<240;++i){tick96();check96(host_words98(true)==words[i],"Saved host continuation reads changed");check96(sync89()==hashes[i],"Saved host continuation hash changed");}
 compare_world89(expected,"Host save continuation changed world");
 for(int view:{-1,0,1}){native_replay::open(replay.data(),replay.size());native_replay::set_view(view);
  for(int i=0;i<240;++i){tick96();check96(host_words98(true)==words[i],"Replay host field changed by viewpoint");check96(sync89()==hashes[i],"Replay host field desynchronized world");}}
 std::cout<<"PASS host240-frame saved continuation and720 replay-viewpoint frames\n";
}
static void replay_sections98(){
 auto append=[](native_replay::Parsed& p,const char* tag,const std::vector<uint8_t>& data){
  p.map.insert(p.map.end(),tag,tag+4);uint32_t size=uint32_t(data.size());
  for(unsigned i=0;i<4;++i)p.map.push_back(uint8_t(size>>(8*i)));
  p.map.insert(p.map.end(),data.begin(),data.end());
 };
 auto accept=[&](const native_replay::Parsed& p){native_replay::validate_map(p);check96(true,"Replay admission rejected valid overlaid CHK");};
 for(unsigned stride:{2u,4u})for(unsigned size=0;size<stride;++size){
  std::vector<uint8_t> shortTable(size,0xff);
  native_replay::validate_strings(shortTable.data(),shortTable.size(),stride,true);
  check96(true,"Protected short string copy rejected before loader could ignore it");
  reject96([&]{native_replay::validate_strings(shortTable.data(),shortTable.size(),stride,false);},
   "Ordinary replay malformed string table admitted");
 }
 native_replay::Parsed protectedMap;protectedMap.use_map_settings=true;
 append(protectedMap,"DIM ",{4,0,4,0});append(protectedMap,"MTXM",{});
 std::vector<uint8_t> marker(2400);marker[6]=16;marker[15]=15;marker[2372]=1;
 append(protectedMap,"TRIG",marker);
 check96(ums_map_uses_eud95(protectedMap.map.data(),protectedMap.map.size()),"Regression lacks EUD detection");
 append(protectedMap,"STR ",{1,0,4,0,'T',0});append(protectedMap,"STR ",{0xff});accept(protectedMap);
 auto truncatedStrings=protectedMap;append(truncatedStrings,"STR ",{0,0});truncatedStrings.map.pop_back();
 reject96([&]{native_replay::validate_map(truncatedStrings);},"Protected STR declared past archive bounds admitted");
 // Effective dimensions determine allocation. Discarded values do not, but
 // every prefix still has to contain both uint16 fields the loader reads.
 for(bool ums:{false,true}){
  native_replay::Parsed p;p.use_map_settings=ums;
  append(p,"DIM ",{0,0,0,0});append(p,"DIM ",{255,255,255,255});
  append(p,"DIM ",{0,1,0,1,0xaa,0xbb});append(p,"MTXM",std::vector<uint8_t>(256*256*2));accept(p);
  append(p,"MTXM",{0x12,0x34,0x56});accept(p);append(p,"MTXM",{});accept(p);
  auto invalid=p;append(invalid,"DIM ",{0,0,0,1});reject96([&]{native_replay::validate_map(invalid);},"Replay accepted final zero dimension");
  invalid=p;append(invalid,"DIM ",{1,1,0,1});reject96([&]{native_replay::validate_map(invalid);},"Replay accepted final dimension above256");
  for(unsigned size=0;size<4;++size){native_replay::Parsed shortDim;shortDim.use_map_settings=ums;
   append(shortDim,"DIM ",std::vector<uint8_t>(size));append(shortDim,"DIM ",{1,0,1,0});append(shortDim,"MTXM",{0,0});
   reject96([&]{native_replay::validate_map(shortDim);},"Replay skipped truncated discarded DIM fields");}
  native_replay::Parsed missing;missing.use_map_settings=ums;append(missing,"MTXM",{0,0});
  reject96([&]{native_replay::validate_map(missing);},"Replay accepted missing dimensions");
  missing.map.clear();append(missing,"DIM ",{4,0,4,0});
  reject96([&]{native_replay::validate_map(missing);},"Replay accepted missing terrain section");
  // Native first MTXM resize supplies zeros for every unwritten tile byte.
  for(const std::vector<uint8_t>& initial:{std::vector<uint8_t>{},std::vector<uint8_t>{0x12},std::vector<uint8_t>{0x12,0x34}}){
   auto partial=missing;append(partial,"MTXM",initial);accept(partial);
  }
  auto truncated=missing;append(truncated,"MTXM",{0,0});truncated.map.pop_back();
  reject96([&]{native_replay::validate_map(truncated);},"Replay accepted declared MTXM beyond file bounds");
  truncated=missing;append(truncated,"DIM ",{1,0,1,0});truncated.map.pop_back();
  reject96([&]{native_replay::validate_map(truncated);},"Replay accepted declared DIM beyond file bounds");
 }
 std::cout<<"PASS replay effective DIM, padded fields, bounded MTXM overlays and malformed section rejection\n";
}
int main(int argc,char** argv){try{
 std::cout<<std::unitbuf;check96(argc==3,"Usage native-eud-host98 CORE FIXTURES");core89(argv[1]);const std::string map=std::string(argv[2])+"/eud96-ai-payload.scx";
 replay_sections98();native_views97(map);session_replay97(map);host_identity98(map);host_replay98(map);close_game();
 std::cout<<"RESULT {\"checks\":"<<checks96<<",\"hostBytes\":25,\"adjacentMapBytes\":3,\"schema\":15,\"replayFrames\":1080,\"saveContinuation\":true}\n";return 0;
}catch(const std::exception& ex){std::cerr<<"FAIL: "<<ex.what()<<'\n';return 1;}}
