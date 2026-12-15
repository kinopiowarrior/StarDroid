// The player96 assertions below are retained verbatim, with only its entry point renamed.
#define EUD_AI96_NO_MAIN
#include "native_eud_ai96.cpp"
#undef EUD_AI96_NO_MAIN

static void roster_roundtrip96(const std::string& map) {
 const std::array<std::string,8> names{{"ActualHost","\xe3\x82\xa4\xe3\x83\xbc\xe3\x83\x96\xe3\x82\xa4","","","","","",""}};
 auto open=[&](int viewer){close_game();open_archive(3,map);int races[8]={1,1,1,1,1,1,1,1},controllers[8]={1,1,0,0,0,0,0,0};
  configured_init(640,480,viewer,races,controllers,0,true,false,true,nullptr,false,false,true,nullptr,&names);};
 open(0);const auto initialNames=g_ui->st.eud95.player_names96;const auto initialHash=sync89();
 for(unsigned p=0;p<2;++p)check96(std::string(reinterpret_cast<const char*>(initialNames[p].data()))==names[p],"Configured init discarded actual participant names");
 open(1);check96(g_ui->st.eud95.player_names96==initialNames&&sync89()==initialHash,"Participant viewpoints disagree on initial roster state");
 open(0);std::vector<uint8_t> saved,atSave;std::vector<uint64_t> hashes;
 for(int i=0;i<120;++i){tick96();hashes.push_back(sync89());if(i==19){saved=net_save();atSave=world_bytes89();}}
 check96(g_ui->st.eud95.player_names96==initialNames,"Trigger bootstrap erased actual roster names");
 auto replay=native_replay::save();auto parsed=native_replay::parse(replay.data(),replay.size());
 for(unsigned p=0;p<12;++p)check96(std::equal(initialNames[p].begin(),initialNames[p].end(),parsed.header.begin()+161+p*36+11),"Replay header roster bytes differ from live EUD names");
 auto final=world_bytes89();net_restore(saved);compare_world89(atSave,"Roster save restore differs");
 while(g_ui->st.current_frame<120)tick96();compare_world89(final,"Roster continuation differs");
 native_replay::open(replay.data(),replay.size());check96(g_ui->st.eud95.player_names96==initialNames,"Replay did not restore canonical player-name bytes");
 for(int i=0;i<120;++i){tick96();check96(sync89()==hashes[i],"Actual-name replay diverges");}
}

static int retained_player96_main(int argc,char** argv){try{
 check96(argc==3,"Usage native-eud-player96 CORE FIXTURE_DIR");core89(argv[1]);load96(std::string(argv[2])+"/eud96-ai-payload.scx");
 auto& c=*g_campaign;auto& e=c.st.eud95;
 // These are actual synchronized roster bytes supplied to the engine, with a
 // short name, a full24byte name, and multibyte UTF-8 names among twelve slots.
 const std::array<std::string,12> names{{"Alice","abcdefghijklmnopqrstuvwx","\xe3\x82\xa4\xe3\x83\xbc\xe3\x83\x96\xe3\x82\xa4","Computer", "Host", "Guest", "P7", "P8", "Neutral9", "Neutral10", "Neutral11", "Neutral12"}};
 for(unsigned p=0;p<12;++p){e.player_names96[p].fill(0);std::copy(names[p].begin(),names[p].end(),e.player_names96[p].begin());c.current_action_state.player_id[p]=int(11-p);}
 const auto expectedNames=e.player_names96;c.eud95_initialize();check96(e.player_names96==expectedNames,"First trigger erased the synchronized roster");
 const auto nativePlayers=c.st.players;
 for(unsigned p=0;p<12;++p){c.st.players[p].controller=int(p);c.st.players[p].race=race_t(p%3);c.st.players[p].force=int(p%5);}
 for(unsigned p=0;p<12;++p){std::array<uint8_t,36> expected{};expected[0]=uint8_t(p);expected[4]=uint8_t(11-p);expected[8]=uint8_t(p);expected[9]=uint8_t(p%3);expected[10]=uint8_t(p%5);std::copy(expectedNames[p].begin(),expectedNames[p].end(),expected.begin()+11);
  for(unsigned at=0;at<36;at+=4){uint32_t word=0;for(unsigned b=0;b<4;++b)word|=uint32_t(expected[at+b])<<(8*b);uint32_t address=0x57eee0u+p*36+at;
   check96(c.eud95_read(address)==word,"PlayerArray word differs from the native roster");
   c.eud95_write(address,0);check96(c.eud95_read(address)==0,"Destructive roster reader missed its shadow");
   check96(e.player_names96==expectedNames&&c.st.players[p].controller==int(p),"Temporary roster read changed native state");
   c.eud95_write(address,word);check96(c.eud95_read_shadow.empty(),"Restored roster read retained a shadow");
  }
 }
 const auto mixed=c.eud95_read(0x57eee8u);c.my_player=1;e.owner=1;check96(c.eud95_read(0x57eee8u)==mixed,"Roster read depends on local viewer");c.my_player=0;e.owner=0;
 c.st.players=nativePlayers;
 reject96([&]{c.eud95_read(0x57eedcu);},"Roster reads leaked before PlayerArray");
 reject96([&]{c.eud95_read(0x57f090u);},"Roster reads leaked after PlayerArray");
 auto saved=net_save();auto hash=sync89();e.player_names96[0][0]='Z';check96(sync89()!=hash,"Roster name bytes are missing from lockstep hash");net_restore(saved);check96(g_ui->st.eud95.player_names96==expectedNames,"Save restore lost canonical player names");
 auto good=world_bytes89();g_ui->st.eud95.player_names96[0][24]='X';auto bad=net_save();net_restore(saved);reject96([&]{net_restore(bad);},"Unterminated saved roster name was accepted");compare_world89(good,"Rejected roster snapshot changed live state");
 roster_roundtrip96(std::string(argv[2])+"/eud96-ai-payload.scx");
 close_game();std::cout<<"RESULT {\"checks\":"<<checks96<<",\"players\":12,\"nativeMetadata\":true,\"canonicalNames\":true,\"destructiveReads\":true,\"saveAndHash\":true,\"configuredViewpoints\":2,\"replayFrames\":120}\n";return 0;
}catch(const std::exception& ex){std::cerr<<"FAIL: "<<ex.what()<<'\n';return 1;}}

// Packed replay roster coverage added in test97.
static constexpr uint32_t replayRoster97=0x6d0fd1u;
static constexpr size_t rosterBytes97=12*36;
using RosterWords97=std::array<uint32_t,(rosterBytes97+4)/4>;
static uint32_t le97(const uint8_t* p){return uint32_t(p[0])|uint32_t(p[1])<<8|uint32_t(p[2])<<16|uint32_t(p[3])<<24;}
static std::array<uint8_t,633> emitted_header97(){
 const auto* bytes=openbw_save_replay();check96(bytes!=nullptr,"Native replay writer is unavailable");
 auto base=bwgame::data_loading::data_reader_le(bytes,bytes+openbw_replay_len());
 auto reader=bwgame::data_loading::make_replay_file_reader(base);
 check96(reader.get<uint32_t>()==0x53526572u,"Native replay magic differs");
 std::array<uint8_t,633> header{};reader.get_bytes(header.data(),header.size());return header;
}
static RosterWords97 roster_words97(bool routed=false){
 RosterWords97 result{};
 for(size_t i=0;i<result.size();++i){uint32_t address=replayRoster97-1+uint32_t(i*4);
  if(routed)result[i]=g_campaign->eud95_read(address);
  else check96(g_campaign->eud97_readonly_replay_roster97(address,result[i]),"Packed replay roster word is unmapped");
 }
 return result;
}
static void compare_header97(const std::array<uint8_t,633>& header,bool routed=false){
 const auto words=roster_words97(routed);
 for(size_t i=0;i<words.size();++i)check96(words[i]==le97(header.data()+160+i*4),"Packed EUD roster differs from native replay header bytes");
}
static void packed_roster97(const std::string& map){
 load96(map);auto& c=*g_campaign;c.eud95_initialize();const auto livePlayers=c.st.players;
 const std::array<std::string,12> names{{"Alice","abcdefghijklmnopqrstuvwx","\xe3\x82\xa4\xe3\x83\xbc\xe3\x83\x96\xe3\x82\xa4","Computer","Host","Guest","P7","P8","Neutral9","Neutral10","Neutral11","Neutral12"}};
 for(unsigned p=0;p<12;++p){
  auto& row=c.st.eud95.player_names96[p];row.fill(0);std::copy(names[p].begin(),names[p].end(),row.begin());
  c.rep.player_names[p].assign(names[p].begin(),names[p].end());
  c.rep.players[p].controller=int(p%9);c.rep.players[p].race=race_t(p%4);c.rep.players[p].force=int(p%5);c.rep.players[p].color=int(p%12);
  c.st.players[p].controller=player_t::controller_user_left;c.st.players[p].race=race_t((p+1)%3);c.st.players[p].force=int((p+1)%5);
  c.current_action_state.player_id[p]=int(11-p);
 }
 // Use all three adjacent color bytes in this isolated packing check. Restore
 // a legal color before exercising saved-world admission below.
 c.rep.players[0].color=0x332211;
 const auto namesBefore=c.st.eud95.player_names96;const auto header=emitted_header97();
 compare_header97(header,true);check96(header[160]==0,"Replay prefix byte changed");
 check96(c.eud95_read(replayRoster97-1)==le97(header.data()+160),"Packed prefix/first-slot edge differs");
 check96(c.eud95_read((replayRoster97+rosterBytes97)&~3u)==0x33221100u,"Packed final-name/color edge differs");
 for(unsigned p=0;p<12;++p){
  check96(c.eud95_read_bytes(replayRoster97+p*36+8,1)==uint32_t(p%9),"Replay roster used a departed live controller");
  check96(c.eud95_read_bytes(0x57eee0u+p*36+8,1)==player_t::controller_user_left,"Active PlayerArray stopped exposing live controllers");
  check96(c.eud95_read_bytes(replayRoster97+p*36+4,4)==p,"Replay roster used live action IDs instead of native header IDs");
  for(unsigned b=0;b<25;++b)check96(c.eud95_read_bytes(replayRoster97+p*36+11+b,1)==namesBefore[p][b],"Replay canonical name or row terminator differs");
 }
 for(size_t i=0;i<(rosterBytes97+4)/4;++i){
  const uint32_t at=replayRoster97-1+uint32_t(i*4),word=le97(header.data()+160+i*4),mask=0xa55a0ff0u;
  c.eud95_write(at,word^mask,mask);check96(c.eud95_read(at)==(word^mask),"Masked destructive replay-roster read lost its shadow");
  check96(c.st.eud95.player_names96==namesBefore&&c.rep.players[0].color==0x332211,"Readonly shadow changed native replay metadata");
  c.eud95_write(at,word);check96(c.eud95_read_shadow.empty(),"Restored replay-roster shadow remains");
 }
 uint32_t ignored=0;
 check96(!c.eud97_readonly_replay_roster97(replayRoster97-5,ignored),"Replay roster leaked before prefix");
 check96(!c.eud97_readonly_replay_roster97((replayRoster97+rosterBytes97+3)&~3u,ignored),"Replay roster leaked beyond shared color word");
 check96(!c.eud97_readonly_replay_roster97(replayRoster97,ignored),"Replay roster admitted an unaligned raw access");
 const auto beforeView=roster_words97();c.my_player=1;c.st.eud95.owner=1;
 check96(roster_words97()==beforeView,"Replay roster depends on local player or trigger owner");c.my_player=0;c.st.eud95.owner=0;
 c.st.players=livePlayers;c.rep.players[0].color=6;
 const auto expected=roster_words97();const auto saved=net_save();const auto hash=sync89();
 c.rep.players[0].force^=1;check96(sync89()!=hash,"Initial replay roster metadata is absent from sync hash");
 auto mutableSave=saved;net_restore(mutableSave);check96(roster_words97()==expected&&sync89()==hash,"Save restore lost initial replay roster metadata");
 const uint32_t address=replayRoster97-1,word=c.eud95_read(address);c.eud95_write(address,word^1u);
 reject96([&]{net_save();},"Snapshot accepted an incomplete replay-roster bit read");c.eud95_write(address,word);
}
static void replay_roster_roundtrip97(const std::string& map){
 const std::array<std::string,8> names{{"ActualHost","abcdefghijklmnopqrstuvwx","","","","","",""}};
 auto open=[&](int viewer){close_game();open_archive(3,map);int races[8]={1,1,1,1,1,1,1,1},controllers[8]={1,1,0,0,0,0,0,0};
  configured_init(640,480,viewer,races,controllers,0,true,false,true,nullptr,false,false,true,nullptr,&names);};
 open(0);const auto initial=roster_words97();const auto initialHash=sync89();
 open(1);check96(roster_words97()==initial&&sync89()==initialHash,"Network viewpoints disagree on packed replay roster");
 open(0);std::vector<uint64_t> hashes;std::vector<uint8_t> saved,atSave;RosterWords97 savedRoster{};
 for(int i=0;i<120;++i){tick96();
  // Exercise the real VM read path equally during recording and playback;
  // its read counter is canonical and therefore part of the compared hash.
  g_campaign->eud95_read(replayRoster97-1+uint32_t((i%initial.size())*4));
  check96(roster_words97()==initial,"Simulation changed the immutable initial roster");hashes.push_back(sync89());
  if(i==19){saved=net_save();atSave=world_bytes89();savedRoster=roster_words97();}
 }
 const auto replay=native_replay::save();const auto parsed=native_replay::parse(replay.data(),replay.size());compare_header97(parsed.header);
 const auto final=world_bytes89();net_restore(saved);compare_world89(atSave,"Packed roster checkpoint changed world");check96(roster_words97()==savedRoster,"Packed roster checkpoint changed initial metadata");
 while(g_ui->st.current_frame<120){const int frame=g_ui->st.current_frame;tick96();g_campaign->eud95_read(replayRoster97-1+uint32_t((frame%initial.size())*4));}
 compare_world89(final,"Packed roster save continuation differs");
 for(int viewer:{-1,0,1}){
  native_replay::open(replay.data(),replay.size());native_replay::set_view(viewer);compare_header97(parsed.header);
  check96(g_ui->rep.slot_count==parsed.header[57]&&g_ui->rep.active_player_count==parsed.header[56],"Playback lost initial roster counts");
  for(int i=0;i<120;++i){tick96();g_campaign->eud95_read(replayRoster97-1+uint32_t((i%initial.size())*4));
   check96(roster_words97()==initial,"Replay viewpoint changed packed roster bytes");check96(sync89()==hashes[i],"Packed replay-roster playback diverges");}
 }
}
int main(int argc,char** argv){
 if(retained_player96_main(argc,argv))return 1;
 try{const std::string map=std::string(argv[2])+"/eud96-ai-payload.scx";
  packed_roster97(map);replay_roster_roundtrip97(map);close_game();
  std::cout<<"RESULT {\"checks\":"<<checks96<<",\"players\":12,\"packedReplayWords\":109,\"nativeHeaderIdentity\":true,\"initialVsLive\":true,\"destructiveReads\":true,\"saveAndHash\":true,\"configuredViewpoints\":2,\"replayViewpoints\":3,\"replayFrames\":360}\n";return 0;
 }catch(const std::exception& ex){std::cerr<<"FAIL: "<<ex.what()<<'\n';return 1;}
}
