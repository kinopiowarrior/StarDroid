// New read-view capability persists without enabling itself in old continuations.
#define main retained_ums_capability171_main
#include "native_ums_integration89.cpp"
#undef main
#include <functional>

static void init171(const std::string& map,bool network){
 close_game();open_archive(3,map);int races[8]={1,1,1,1,1,1,1,1},controllers[8]={1,network?1:0,0,0,0,0,0,0};
 configured_init(640,480,0,races,controllers,0,true,false,network,nullptr,false,false,true,nullptr,nullptr,0,1,24,0);
 need89(g_campaign&&g_ui->game_st.eud_enabled95&&g_ui->st.eud_fields168&&g_ui->st.eud_fields169&&g_ui->st.eud_fields171,"Fresh game omitted EUD capability");
}
static void step171(){if(net_active){if(g_ui->st.current_frame%4==0){std::array<std::vector<uint8_t>,8> batch;net_apply_all(batch);}net_step();}else native_step();}
static void checksum171(std::vector<uint8_t>& b){uint64_t h=native_save::hash_bytes(b.data(),b.size()-8);for(unsigned i=0;i<8;++i)b[b.size()-8+i]=uint8_t(h>>(i*8));}
static void put171(std::vector<uint8_t>& b,size_t offset,uint64_t value){for(unsigned i=0;i<8;++i)b.at(offset+i)=uint8_t(value>>(i*8));checksum171(b);}
static void run171(const std::string& map,bool network,bool enabled){
 init171(map,network);g_ui->st.eud_fields171=enabled;
 for(unsigned i=0;i<64;++i)step171();
 const auto cap_hash=sync89();g_ui->st.eud_fields171=!enabled;
 need89(sync89()!=cap_hash,"171 capability missing from EUD hash");g_ui->st.eud_fields171=enabled;
 for(auto* values:{&g_campaign->score_kills,&g_campaign->score_razings})for(auto& value:*values){
  const auto previous=value;const auto before=sync89();value^=1;
  need89((sync89()!=before)==enabled,"Score read-view base missing from171 hash or changed legacy hash");
  value=previous;need89(sync89()==before,"Score hash perturbation did not restore");
 }
 auto saved=network?net_save():save_game();
 need89(saved.size()>112&&saved[8]==28&&saved[88]==1&&saved[96]==1&&saved[104]==unsigned(enabled),"Schema28 omitted capability metadata");
 const auto at_save=world_bytes89();const auto initial_hash=sync89();
 for(unsigned i=0;i<64;++i)step171();const auto future=world_bytes89();const auto future_hash=sync89();
 init171(map,network);g_ui->st.eud_fields171=!enabled;
 if(network)net_restore(saved);else restore_game(saved);
 need89(g_ui->st.eud_fields168&&g_ui->st.eud_fields169&&g_ui->st.eud_fields171==enabled,"Restore lost EUD capabilities");
 compare_world89(at_save,"Restored world differs");need89(sync89()==initial_hash,"Restored hash differs");
 while(g_ui->st.current_frame<128)step171();compare_world89(future,"Continuation differs");need89(sync89()==future_hash,"Continuation hash differs");
 const auto live=world_bytes89();const auto live_hash=sync89();
 auto rejection=[&](std::vector<uint8_t> bad,const char* why){
  bool rejected=false;try{native_save::restore(*g_ui,g_campaign,bad,network);}catch(const std::runtime_error&){rejected=true;}
  need89(rejected,why);
  need89(g_ui->st.eud_fields168&&g_ui->st.eud_fields169&&g_ui->st.eud_fields171==enabled&&sync89()==live_hash,"Failed restore changed live capabilities/hash");
  compare_world89(live,"Failed restore changed live world");
 };
 for(uint64_t flag:{uint64_t(2),~uint64_t(0)}){auto bad=saved;put171(bad,104,flag);rejection(bad,"Invalid171 boolean accepted");}
 for(size_t prerequisite:{size_t(88),size_t(96)}){auto mixed=saved;put171(mixed,prerequisite,0);put171(mixed,104,1);rejection(mixed,"171 enabled without prerequisite");}
 auto truncated=saved;truncated.resize(111);truncated.insert(truncated.end(),8,0);checksum171(truncated);rejection(truncated,"Truncated capability accepted");
 auto late=saved;late.insert(late.end()-8,8,0);checksum171(late);rejection(late,"Trailing snapshot bytes accepted");
 std::cout<<"PASS schema28 network="<<network<<" capability171="<<enabled<<" continuation64=exact failedRestore=atomic\n";
}
static void replay171(const std::string& map){
 init171(map,false);std::vector<uint64_t> hashes{sync89()};std::vector<std::vector<uint8_t>> worlds{world_bytes89()};std::vector<uint8_t> checkpoint;
 for(int frame=1;frame<=256;++frame){native_step();hashes.push_back(sync89());worlds.push_back(world_bytes89());if(frame==128)checkpoint=save_game();}
 auto* unit=find89(UnitTypes::Terran_Marine,0);
 need89(unit&&unit->eud_buttonset169==37&&unit->unused_0x106==77,"171 trigger read did not unlock authored writes");
 need89(g_ui->st.eud95.recovered109==0,"Current fixture recovered an unsupported operation");
 auto replay=native_replay::save();auto parsed=native_replay::parse(replay.data(),replay.size());
 need89(parsed.rules.engine==171&&parsed.frames==256,"Wrong current replay metadata");
 native_replay::open(replay.data(),replay.size());
 for(int frame=0;frame<=256;++frame){need89(g_ui->st.eud_fields168&&g_ui->st.eud_fields169&&g_ui->st.eud_fields171,"Current replay lost171 capability");need89(sync89()==hashes[frame],"Current replay hash differs");compare_world89(worlds[frame],"Current replay world differs");if(frame<256)native_step();}
 native_replay::seek(48);while(native_replay::seeking)native_replay::pump_seek();need89(g_ui->st.current_frame==48&&sync89()==hashes[48],"Current replay seek differs");compare_world89(worlds[48],"Current replay seek world differs");
 init171(map,false);restore_game(checkpoint);
 for(int frame=128;frame<=256;++frame){need89(g_ui->st.eud_fields168&&g_ui->st.eud_fields169&&g_ui->st.eud_fields171,"Current save lost171 capability");need89(sync89()==hashes[frame],"Current save continuation hash differs");compare_world89(worlds[frame],"Current save continuation world differs");if(frame<256)native_step();}
 std::cout<<"PASS trigger-authored171 read replay256=exact save128=exact seek48=exact strictErrors=true\n";
}
int main(int argc,char**argv){try{
 std::cout<<std::unitbuf;need89(argc==3,"Usage CORE FIXTURES");core89(argv[1]);
 for(bool network:{false,true})for(bool enabled:{false,true})run171(std::string(argv[2])+"/orders101-eud.scx",network,enabled);
 replay171(std::string(argv[2])+"/capability171.scx");
 close_game();std::cout<<"RESULT {\"passed\":true,\"schema\":28,\"checks\":"<<checks89<<",\"continuationCases\":4,\"continuationFrames\":256,\"invalidSnapshots\":24,\"currentReplayFrames\":256,\"currentReplaySeek\":true,\"currentSaveContinuationFrames\":128,\"physicalDeviceTested\":false}\n";return 0;
 }catch(const std::exception&e){std::cerr<<"RESULT {\"passed\":false,\"error\":"<<json89(e.what())<<"}\n";return 1;}}
