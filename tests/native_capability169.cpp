// New capability and per-unit data persist atomically across portable snapshots.
#define main retained_ums_capability169_main
#include "native_ums_integration89.cpp"
#undef main
#include <functional>

static void reject169(const std::function<void()>& op,const char* why){bool rejected=false;try{op();}catch(const std::runtime_error&){rejected=true;}need89(rejected,why);}
static void init169(const std::string& map,bool network){
 close_game();open_archive(3,map);int races[8]={1,1,1,1,1,1,1,1},controllers[8]={1,network?1:0,0,0,0,0,0,0};
 configured_init(640,480,0,races,controllers,0,true,false,network,nullptr,false,false,true,nullptr,nullptr,0,1,24,0);
 need89(g_campaign&&g_ui->game_st.eud_enabled95&&g_ui->st.eud_fields168&&g_ui->st.eud_fields169,"Fresh EUD capability differs");
}
static void step169(){if(net_active){if(g_ui->st.current_frame%4==0){std::array<std::vector<uint8_t>,8> batch;net_apply_all(batch);}net_step();}else native_step();}
static void checksum169(std::vector<uint8_t>& b){uint64_t h=native_save::hash_bytes(b.data(),b.size()-8);for(unsigned i=0;i<8;++i)b[b.size()-8+i]=uint8_t(h>>(i*8));}
static void put169(std::vector<uint8_t>& b,size_t offset,uint64_t value){for(unsigned i=0;i<8;++i)b.at(offset+i)=uint8_t(value>>(i*8));checksum169(b);}
static void run169(const std::string& map,bool network,bool enabled){
 init169(map,network);g_ui->st.eud_fields169=enabled;
 for(unsigned i=0;i<64;++i)step169();
 auto* unit=find89(UnitTypes::Terran_Marine,0);need89(unit&&unit->eud_buttonset169==0xffff,"Initial override is not sentinel");
 const auto cap_hash=sync89();g_ui->st.eud_fields169=!enabled;need89(sync89()!=cap_hash,"Capability missing from EUD hash");g_ui->st.eud_fields169=enabled;
 const uint32_t address=g_campaign->eud95_unit_pointer(unit)+0x94;
 size_t override_offset=0,unused_offset=0;
 if(enabled){
  g_campaign->eud95_write_bytes(address,37,2);need89(unit->eud_buttonset169==37,"Supported EUD override did not apply");
  // Controlled diagnostic mutation locates this one serialized field without
  // changing the EUD VM's write accounting, unrelated to gameplay-input tests.
  const auto a=network?net_save():save_game();unit->eud_buttonset169=38;
  const auto b=network?net_save():save_game();need89(a.size()==b.size(),"Override changed snapshot size");
  size_t differences=0;for(size_t i=0;i+8<a.size();++i)if(a[i]!=b[i]){++differences;override_offset=i;}
  need89(differences==1&&override_offset>104&&a[override_offset]==37&&b[override_offset]==38,"Cannot identify serialized override independently");
  unit->eud_buttonset169=37;
  g_campaign->eud95_write_bytes(address-0x94+0x106,77,1);
  need89(unit->unused_0x106==77,"Supported unused-byte write did not apply");
  const auto c=network?net_save():save_game();const auto hash=sync89();unit->unused_0x106=78;
  need89(sync89()!=hash,"Per-unit unused byte missing from synchronization hash");
  const auto d=network?net_save():save_game();need89(c.size()==d.size(),"Unused byte changed snapshot size");
  differences=0;for(size_t i=0;i+8<c.size();++i)if(c[i]!=d[i]){++differences;unused_offset=i;}
  need89(differences==1&&unused_offset>104&&c[unused_offset]==77&&d[unused_offset]==78,"Cannot locate serialized unused byte");
  unit->unused_0x106=77;
 }
 auto saved=network?net_save():save_game();need89(saved.size()>104&&saved[8]==27&&saved[88]==1&&saved[96]==unsigned(enabled),"Schema27 omitted capabilities");
 const auto at_save=world_bytes89();const auto initial_hash=sync89();
 for(unsigned i=0;i<64;++i)step169();const auto future=world_bytes89();const auto future_hash=sync89();
 init169(map,network);g_ui->st.eud_fields169=!enabled;
 if(network)net_restore(saved);else restore_game(saved);
 need89(g_ui->st.eud_fields168&&g_ui->st.eud_fields169==enabled,"Restore lost capabilities");
 unit=find89(UnitTypes::Terran_Marine,0);need89(unit&&unit->eud_buttonset169==(enabled?37:0xffff),"Restore lost per-unit override");
 need89(unit->unused_0x106==(enabled?77:0),"Restore lost unused-byte state");
 compare_world89(at_save,"Restored world differs");need89(sync89()==initial_hash,"Restored hash differs");
 while(g_ui->st.current_frame<128)step169();compare_world89(future,"Continuation differs");need89(sync89()==future_hash,"Continuation hash differs");
 const auto live=world_bytes89();const auto live_hash=sync89();
 auto rejection=[&](std::vector<uint8_t> bad,const char* why){
  reject169([&]{native_save::restore(*g_ui,g_campaign,bad,network);},why);
  need89(g_ui->st.eud_fields168&&g_ui->st.eud_fields169==enabled&&sync89()==live_hash,"Failed restore changed live capabilities/hash");
  compare_world89(live,"Failed restore changed live world");
 };
 for(uint64_t flag:{uint64_t(2),~uint64_t(0)}){auto bad=saved;put169(bad,96,flag);rejection(bad,"Invalid boolean accepted");}
 auto mixed=saved;put169(mixed,88,0);put169(mixed,96,1);rejection(mixed,"169 enabled with168 disabled");
 auto truncated=saved;truncated.resize(103);truncated.insert(truncated.end(),8,0);checksum169(truncated);rejection(truncated,"Truncated capability accepted");
 auto late=saved;late.insert(late.end()-8,8,0);checksum169(late);rejection(late,"Trailing snapshot bytes accepted");
 if(enabled){
  for(uint64_t value:{uint64_t(250),uint64_t(65534),uint64_t(65536)}){auto bad=saved;put169(bad,override_offset,value);rejection(bad,"Invalid button set accepted");}
  for(uint64_t value:{uint64_t(256),~uint64_t(0)}){auto bad=saved;put169(bad,unused_offset,value);rejection(bad,"Invalid unused byte accepted");}
  auto disabled=saved;put169(disabled,96,0);rejection(disabled,"Legacy capability admitted per-unit override");
 }
 std::cout<<"PASS schema27 network="<<network<<" capability="<<enabled<<" continuation64=exact failedRestore=atomic\n";
}
static void replay169(const std::string& map){
 init169(map,false);std::vector<uint64_t> hashes;std::vector<std::vector<uint8_t>> worlds;
 hashes.push_back(sync89());worlds.push_back(world_bytes89());std::vector<uint8_t> checkpoint;
 for(int frame=1;frame<=256;++frame){native_step();hashes.push_back(sync89());worlds.push_back(world_bytes89());if(frame==128)checkpoint=save_game();}
 auto* unit=find89(UnitTypes::Terran_Marine,0);need89(unit&&unit->eud_buttonset169==37&&unit->unused_0x106==77,"Trigger-authored169 writes did not execute");
 need89(g_ui->st.eud95.recovered109==0,"Current replay fixture recovered an unsupported operation");
 auto replay=native_replay::save();auto parsed=native_replay::parse(replay.data(),replay.size());need89(parsed.rules.engine==169&&parsed.frames==256,"Wrong current replay metadata");
 native_replay::open(replay.data(),replay.size());
 for(int frame=0;frame<=256;++frame){need89(g_ui->st.eud_fields168&&g_ui->st.eud_fields169,"Current replay lost169 capability");need89(sync89()==hashes[frame],"Current replay hash differs");compare_world89(worlds[frame],"Current replay world differs");if(frame<256)native_step();}
 native_replay::seek(48);while(native_replay::seeking)native_replay::pump_seek();need89(g_ui->st.current_frame==48&&sync89()==hashes[48],"Current replay seek differs");compare_world89(worlds[48],"Current replay seek world differs");
 init169(map,false);restore_game(checkpoint);
 for(int frame=128;frame<=256;++frame){need89(g_ui->st.eud_fields168&&g_ui->st.eud_fields169,"Current save lost169 capability");need89(sync89()==hashes[frame],"Current save continuation hash differs");compare_world89(worlds[frame],"Current save continuation world differs");if(frame<256)native_step();}
 std::cout<<"PASS trigger-authored169 fields replay256=exact save128=exact seek48=exact strictErrors=true\n";
}
int main(int argc,char**argv){try{
 std::cout<<std::unitbuf;need89(argc==3,"Usage CORE ORDERS101_FIXTURES");core89(argv[1]);
 for(bool network:{false,true})for(bool enabled:{false,true})run169(std::string(argv[2])+"/orders101-eud.scx",network,enabled);
 replay169(std::string(argv[2])+"/capability169.scx");
 close_game();std::cout<<"RESULT {\"passed\":true,\"schema\":27,\"checks\":"<<checks89<<",\"continuationCases\":4,\"continuationFrames\":256,\"invalidSnapshots\":32,\"currentReplayFrames\":256,\"currentReplaySeek\":true,\"currentSaveContinuationFrames\":128,\"physicalDeviceTested\":false}\n";return 0;
 }catch(const std::exception&e){std::cerr<<"RESULT {\"passed\":false,\"error\":"<<json89(e.what())<<"}\n";return 1;}}
