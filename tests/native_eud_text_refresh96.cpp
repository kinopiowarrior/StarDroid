#define EUD_AI96_NO_MAIN
#include "native_eud_ai96.cpp"
#undef EUD_AI96_NO_MAIN
static std::string row96(const campaign_ui& c,unsigned owner,unsigned line){const auto& b=c.st.eud95.text_bytes96[owner];auto begin=b.begin()+line*218;return std::string(begin,std::find(begin,begin+218,uint8_t(0)));}
static std::vector<std::string> snapshot96(campaign_ui& c){
 std::string wire=c.eud96_text_view96();std::vector<std::string> result;size_t begin=wire.find('\n');
 while(begin!=std::string::npos){++begin;size_t end=wire.find('\n',begin);if(end==std::string::npos)end=wire.size();std::string decoded;
  for(size_t i=begin;i<end;i+=2)decoded+=char(std::stoul(wire.substr(i,2),nullptr,16));result.push_back(decoded);
  begin=end==wire.size()?std::string::npos:end;
 }return result;
}
static void chat96(const std::string& map){
 const std::array<std::string,8> names{{"ActualHost","\xe3\x82\xa4\xe3\x83\xbc\xe3\x83\x96\xe3\x82\xa4","","","","","",""}};
 auto open=[&](int viewer,bool ordinary=false){close_game();open_archive(3,ordinary?map.substr(0,map.size()-4)+"-ordinary.scx":map);int races[8]={1,1,1,1,1,1,1,1},controllers[8]={1,1,0,0,0,0,0,0};configured_init(640,480,viewer,races,controllers,0,true,false,true,nullptr,false,false,true,nullptr,&names);};
 open(0);auto& c=*g_campaign;const auto before=sync89();const std::string body="/level 2";
 c.cmd_eud_chat96(reinterpret_cast<const uint8_t*>(body.data()),body.size());
 check96(sync89()==before&&c.st.eud95.text_bytes96[0][0]==0,"Local chat enqueue mutated canonical text before framed execution");
 std::array<std::vector<uint8_t>,8> batch;batch[0].assign(c.outgoing.begin(),c.outgoing.end());c.outgoing.clear();
 check96(batch[0].size()==body.size()+4&&batch[0][2]==211,"Chat did not enqueue exactly one bounded framed command");
 const auto apm=c.apm[0].history;net_apply_all(batch);check96(c.apm[0].history==apm,"Chat counted as a gameplay action");
 for(unsigned recipient=0;recipient<8;++recipient){const std::string expected=names[0]+":"+char(recipient==0?7:2)+" "+body;
  check96(row96(c,recipient,0)==expected&&c.st.eud95.text_index96[recipient]==1&&c.st.eud95.text_deadlines96[recipient][0]==7000,"Canonical chat prefix/color/lifetime differs by recipient");}
 const auto after=sync89();const auto rows=c.st.eud95.text_bytes96;
 open(1);net_apply_all(batch);check96(sync89()==after&&g_campaign->st.eud95.text_bytes96==rows,"Chat depends on the local recipient viewpoint");
 for(const auto& bad:std::vector<std::vector<uint8_t>>{{2,0,211,0},{3,0,211,2,'x'},{3,0,211,1,0},{3,0,211,1,10},{3,0,211,1,0x80},{4,0,211,2,0xc0,0x80},{5,0,211,3,0xed,0xa0,0x80},{1,0,210}}){
  auto hash=sync89();reject96([&]{net_validate(bad.data(),bad.size());},"Malformed chat or cheat command accepted by framed validator");check96(hash==sync89(),"Malformed chat changed canonical state");}
 g_ui->outgoing.clear();const std::string longText=std::string(179,'a')+"\xf0\x9f\x90\xb1";
 g_ui->cmd_eud_chat96(reinterpret_cast<const uint8_t*>(longText.data()),longText.size());
 check96(g_ui->outgoing.size()==183&&g_ui->outgoing[3]==179,"Chat limit cut inside a UTF8 character");
 g_ui->outgoing.clear();g_ui->spectator=true;g_ui->cmd_eud_chat96(reinterpret_cast<const uint8_t*>(body.data()),body.size());check96(g_ui->outgoing.empty(),"Spectator could enqueue canonical chat");g_ui->spectator=false;
 g_campaign->remove_player(0);const auto leftHash=sync89();g_campaign->read_action(0,batch[0].data()+2,batch[0].size()-2);check96(sync89()==leftHash,"Late valid chat after sender departure changed state");
 open(0,true);check96(!g_ui->game_st.eud_enabled95,"Ordinary chat fixture unexpectedly EUD");g_ui->cmd_eud_chat96(reinterpret_cast<const uint8_t*>(body.data()),body.size());check96(g_ui->outgoing.empty(),"Ordinary map gained canonical EUD chat");
 open(0);std::vector<uint64_t> hashes;std::vector<uint8_t> saved,atSave;
 for(int frame=0;frame<120;++frame){
  if(frame%4==0){std::array<std::vector<uint8_t>,8> commands;
   collect_eud_camera95();commands[0].assign(g_ui->outgoing.begin(),g_ui->outgoing.end());g_ui->outgoing.clear();
   if(frame==0||frame==40){const unsigned sender=frame==0?0:1;bwgame::a_vector<uint8_t> raw;bwgame::bw_cmd cmd(raw);cmd.eud_chat96(reinterpret_cast<const uint8_t*>(body.data()),body.size());commands[sender].insert(commands[sender].end(),raw.begin(),raw.end());}
   net_apply_all(commands);}
  net_step();hashes.push_back(sync89());if(frame==59){saved=net_save();atSave=world_bytes89();}
 }
 check96(row96(*g_campaign,0,1)==names[1]+":\002 "+body&&row96(*g_campaign,1,1)==names[1]+":\007 "+body,"Second sender's actual Unicode name was lost");
 auto final=world_bytes89(),replay=native_replay::save();auto parsed=native_replay::parse(replay.data(),replay.size());
 native_replay::validate_actions(parsed);auto invalid=parsed;invalid.rules.present=false;reject96([&]{native_replay::validate_actions(invalid);},"Extended chat replay accepted without footer");
 invalid=parsed;invalid.use_map_settings=false;reject96([&]{native_replay::validate_actions(invalid);},"Extended chat replay accepted outside UMS");
 invalid=parsed;invalid.actions={0,0,0,0,2,0,210};reject96([&]{native_replay::validate_actions(invalid);},"New chat opcode weakened replay cheat rejection");
 net_restore(saved);compare_world89(atSave,"Chat save restore differs");while(g_ui->st.current_frame<120)tick96();compare_world89(final,"Chat save continuation differs");
 native_replay::open(replay.data(),replay.size());for(int i=0;i<120;++i){tick96();check96(sync89()==hashes[i],"Recorded chat replay diverges");}
}
int main(int argc,char** argv){try{
 std::cout.setf(std::ios::unitbuf);check96(argc==3,"Usage native-eud-text-refresh96 CORE FIXTURE_DIR");core89(argv[1]);
 const std::string map=std::string(argv[2])+"/eud96-text-refresh.scx";load96(map);auto& c=*g_campaign;c.eud95_initialize();auto& e=c.st.eud95;e.owner=0;
 check96(c.eud96_live_text96(1)=="Before\nOld","Original fixture string differs");
 c.eud95_write(0x191943c8+256,0x6576694cu); // Live
 check96(c.game_st.map_strings[0]=="Before\nOld","Fixture cache unexpectedly changed before end of pass");
 trigger::action a{};a.type=9;a.string_index=1;c.on_scenario_action(0,a);
 check96(row96(c,0,0)=="Livere"&&row96(c,0,1)=="Old","Same-pass DisplayText ignored changed STR bytes");
 check96(e.text_deadlines96[0][0]==4000&&e.text_deadlines96[0][1]==4000,"Default encoded text duration differs");
 a.type=7;a.location=1;a.time_n=1000;a.group2_n=9000;a.num_n=7;
 check96(c.on_scenario_action(0,a)==9000,"Transmission native wait duration changed");
 check96(row96(c,0,2)=="Livere"&&e.text_deadlines96[0][2]==9000,"Transmission ignored same-pass text or minimum duration");
 e.text_bytes96={};e.text_deadlines96={};e.text_index96={};c.eud96_status_dirty.fill(false);c.st.current_frame=100;
 e.text_index96[0]=10;c.eud96_display_text96(0,"\003First\r\n\nLast\fEnd");
 check96(e.text_index96[0]==3&&row96(c,0,10)=="\003First\r"&&row96(c,0,0).empty()&&row96(c,0,1)=="Last"&&row96(c,0,2)=="End","CR/control/blank/FF ring routing differs");
 auto visible=snapshot96(c);check96(visible.size()>=11&&visible[7]=="\003First\r"&&visible[8].empty()&&visible[9]=="Last"&&visible[10]=="End","Snapshot lost fixed blank rows/ring order");
 const auto digest=sync89();const auto deadline=e.text_deadlines96[0][2];snapshot96(c);snapshot96(c);check96(sync89()==digest,"Text query changed canonical state");
 c.eud95_write_bytes(0x640b60+2*218,'N',1);check96(snapshot96(c)[10]=="Nnd"&&e.text_deadlines96[0][2]==deadline,"Direct row edit did not refresh or reset lifetime");
 c.eud95_write_bytes(0x640b60+2*218,0,1);check96(snapshot96(c)[10].empty(),"Direct first-byte clear left visible text");
 c.eud95_write(0x640b24+10*4,0x12345678);c.eud95_write(0x640b24+10*4,0xab00,0xff00);check96(c.eud95_read(0x640b24+10*4)==0x1234ab78,"Masked deadline write differs");
 e.text_bytes96={};e.text_deadlines96={};e.text_index96={};
 for(unsigned owner=0;owner<8;++owner)for(unsigned line=0;line<13;++line){c.eud96_store_text(owner,line,"Expire");e.text_deadlines96[owner][line]=4284;}
 c.st.current_frame=101;c.scenario_text_tick96();for(unsigned owner=0;owner<8;++owner)for(unsigned line=0;line<13;++line)check96(row96(c,owner,line)=="Expire","Text expired before exact deadline");
 c.st.current_frame=102;c.scenario_text_tick96();for(unsigned owner=0;owner<8;++owner)for(unsigned line=0;line<13;++line)check96(row96(c,owner,line).empty()&&e.text_bytes96[owner][line*218+1]=='x',"Exact deadline did not clear only first byte for every owner");
 check96(c.error_text.empty(),"Expired status remained presented");
 c.st.current_frame=102;c.eud96_display_text96(0,a_string(100,'x'));check96(e.text_deadlines96[0][0]==4284+5000,"Duration did not count encoded source bytes");
 c.on_display_last_error(0,61);check96(e.text_deadlines96[0][12]==4284+7000,"Imported status timeout differs");
 c.eud96_finish_text(0);c.error_text="Newer local placement error";++c.error_seq;const int localSeq=c.error_seq;e.text_deadlines96[0][12]=4284;c.scenario_text_tick96();
 check96(c.error_text=="Newer local placement error"&&c.error_seq==localSeq&&row96(c,0,12).empty(),"Old canonical expiry cancelled newer local-only error");
 // uint32 clock wrap: the modular signed comparison must not expire early.
 c.st.current_frame=int(0xffffffffu/42u);c.eud96_store_text(7,11,"Wrap");e.text_deadlines96[7][11]=c.eud96_text_now96()+84u;
 c.scenario_text_tick96();check96(row96(c,7,11)=="Wrap","Wrapped deadline expired early");c.st.current_frame+=2;c.scenario_text_tick96();check96(row96(c,7,11).empty(),"Wrapped deadline did not expire");
 // Real trigger execution, native transmission event, save and deterministic replay.
 load96(map);std::vector<uint64_t> hashes;std::vector<uint8_t> saved,atSave;
 for(int i=0;i<120;++i){tick96();hashes.push_back(sync89());if(i==19){saved=net_save();atSave=world_bytes89();}}
 check96(row96(*g_campaign,0,0).empty()&&row96(*g_campaign,0,2)=="\x03Live\r","DisplayText and Transmission did not retain distinct lifetimes");
 check96(g_campaign->st.eud95.text_deadlines96[0][2]>g_campaign->eud96_text_now96(),"Transmission deadline lost during trigger execution");
 const auto final=world_bytes89(),replay=native_replay::save();net_restore(saved);compare_world89(atSave,"Text save restore differs");
 while(g_ui->st.current_frame<120)tick96();compare_world89(final,"Text save continuation differs");
 native_replay::open(replay.data(),replay.size());for(int i=0;i<120;++i){tick96();check96(sync89()==hashes[i],"Text replay differs");}
 chat96(std::string(argv[2])+"/eud96-chat.scx");
 close_game();std::cout<<"RESULT {\"checks\":"<<checks96<<",\"liveStrSamePass\":true,\"fixedRows\":13,\"deadlineBoundary\":true,\"directWriteRefresh\":true,\"canonicalChat\":true,\"chatReplayFrames\":120,\"saveContinuation\":true,\"replayFrames\":120}\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}}
