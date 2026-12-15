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
int main(int argc,char** argv){try{
 check96(argc==3,"Usage native-eud-session97 CORE FIXTURES");core89(argv[1]);const std::string map=std::string(argv[2])+"/eud96-ai-payload.scx";
 native_views97(map);session_replay97(map);close_game();
 std::cout<<"RESULT {\"checks\":"<<checks96<<",\"titleBytes\":24,\"nativeTurnBatch\":4,\"soloTurnBatch\":1,\"virtualClockWrap\":true,\"shadows\":true,\"saveHash\":true,\"networkViewpoints\":2,\"replayViewpoints\":3,\"replayFrames\":360}\n";return 0;
}catch(const std::exception& ex){std::cerr<<"FAIL: "<<ex.what()<<'\n';return 1;}}
