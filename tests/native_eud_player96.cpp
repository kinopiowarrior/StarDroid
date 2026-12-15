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

int main(int argc,char** argv){try{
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
   check96(c.st.players[p].controller==int(p),"Temporary roster read changed lifecycle controller");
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
