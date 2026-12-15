// Snapshot26 metadata is independent of the historical world byte encoding.
#define main retained_ums_capability168_main
#include "native_ums_integration89.cpp"
#undef main
#include <functional>

static void reject168(const std::function<void()>& operation,const char* why){bool rejected=false;try{operation();}catch(const std::runtime_error&){rejected=true;}need89(rejected,why);}
static void init_capability168(const std::string& path,bool network,bool eud=true){
 close_game();open_archive(3,path);int races[8]={1,1,1,1,1,1,1,1},controllers[8]={1,network?1:0,0,0,0,0,0,0};
 configured_init(640,480,0,races,controllers,0,true,false,network,nullptr,false,false,true,nullptr,nullptr,0,1,24,0);
 need89(g_campaign&&g_ui->game_st.eud_enabled95==eud&&g_ui->st.eud_fields168,"Fresh match capability differs");
}
static void step_capability168(){
 if(net_active){if(g_ui->st.current_frame%4==0){std::array<std::vector<uint8_t>,8> batch;net_apply_all(batch);}net_step();}
 else native_step();
}
static void checksum_capability168(std::vector<uint8_t>& bytes){uint64_t h=native_save::hash_bytes(bytes.data(),bytes.size()-8);for(unsigned i=0;i<8;++i)bytes[bytes.size()-8+i]=uint8_t(h>>(i*8));}
static void put_capability168(std::vector<uint8_t>& bytes,uint64_t value){for(unsigned i=0;i<8;++i)bytes.at(88+i)=uint8_t(value>>(i*8));checksum_capability168(bytes);}
static void capability_case168(const std::string& map,bool network,bool enabled){
 init_capability168(map,network);g_ui->st.eud_fields168=enabled;
 for(unsigned i=0;i<64;++i)step_capability168();
 if(enabled){auto& c=*g_campaign;c.eud95_write_bytes(0x665880u+113,27,1);c.eud95_write_bytes(0x664E00u+113,44,1);c.eud95_write_bytes(0x664D40u+113,5,1);}
 const auto at_save=world_bytes89();const auto hash=sync89();
 auto saved=network?net_save():save_game();need89(saved.size()>96&&saved[8]==26&&saved[88]==unsigned(enabled),"Schema26 omitted capability metadata");
 // The raw world projection deliberately stays byte-identical to schema25.
 std::vector<uint8_t> projection25,projection26;native_save::Codec old(false,projection25,g_ui->st),now(false,projection26,g_ui->st);old.version=25;old.world();now.world();need89(projection25==projection26,"Schema26 changed historical world serialization");
 const auto old_world=world_bytes89();g_ui->st.eud_fields168=!enabled;need89(world_bytes89()==old_world,"Capability leaked into raw world bytes");need89(sync89()!=hash,"Capability missing from EUD synchronization hash");g_ui->st.eud_fields168=enabled;
 for(unsigned i=0;i<64;++i)step_capability168();const auto final_world=world_bytes89();const auto final_hash=sync89();
 init_capability168(map,network);g_ui->st.eud_fields168=!enabled;
 if(network)net_restore(saved);else restore_game(saved);
 need89(g_ui->st.eud_fields168==enabled,"Restore retained discarded future capability");compare_world89(at_save,"Capability restore changed snapshot world");need89(sync89()==hash,"Capability restore changed snapshot hash");
 if(enabled)need89(g_campaign->game_st.order_weapon168[113]==27&&g_campaign->game_st.order_tech168[113]==44,"Capability restore lost new order overlays");
 else {uint32_t word=0;need89(!g_campaign->eud97_readonly_session97(0x6d0f60u,word),"Legacy capability exposed new session word");}
 while(g_ui->st.current_frame<128)step_capability168();compare_world89(final_world,"Capability continuation changed world");need89(sync89()==final_hash,"Capability continuation changed hash");
 // All malformed snapshots carry a valid whole-file checksum, so they reach
 // the actual metadata/candidate validation instead of stopping at integrity.
 const auto live=world_bytes89();const auto live_hash=sync89();
 for(uint64_t value:std::array<uint64_t,2>{{2,~uint64_t(0)}}){auto bad=saved;put_capability168(bad,value);reject168([&]{native_save::restore(*g_ui,g_campaign,bad,network);},"Invalid capability flag accepted");need89(g_ui->st.eud_fields168==enabled&&sync89()==live_hash,"Rejected flag changed live capability/hash");compare_world89(live,"Rejected flag changed world");}
 auto truncated=saved;truncated.resize(95);truncated.insert(truncated.end(),8,0);checksum_capability168(truncated);reject168([&]{native_save::restore(*g_ui,g_campaign,truncated,network);},"Truncated capability accepted");need89(g_ui->st.eud_fields168==enabled&&sync89()==live_hash,"Truncated metadata changed live capability");
 if(enabled){auto incompatible=saved;put_capability168(incompatible,false);reject168([&]{native_save::restore(*g_ui,g_campaign,incompatible,network);},"Legacy capability admitted new order overlays");need89(g_ui->st.eud_fields168&&sync89()==live_hash,"Incompatible overlay changed live capability/hash");compare_world89(live,"Incompatible overlay changed live world");}
 auto late=saved;put_capability168(late,!enabled);late.insert(late.end()-8,8,0);checksum_capability168(late);reject168([&]{native_save::restore(*g_ui,g_campaign,late,network);},"Trailing snapshot data accepted");need89(g_ui->st.eud_fields168==enabled&&sync89()==live_hash,"Later validation failure committed candidate capability");compare_world89(live,"Later validation failure changed live world");
 std::cout<<"PASS schema26 network="<<network<<" capability="<<enabled<<" continuation=64 invalidFlags=2 truncation=true lateFailure=true\n";
}
int main(int argc,char** argv){try{
 std::cout<<std::unitbuf;need89(argc==3,"Usage CORE ORDERS101_FIXTURES");core89(argv[1]);const std::string dir=argv[2];
 for(bool network:{false,true})for(bool enabled:{false,true})capability_case168(dir+"/orders101-eud.scx",network,enabled);
 init_capability168(dir+"/orders101-ordinary.scx",false,false);auto hash=sync89();g_ui->st.eud_fields168=false;need89(sync89()==hash,"Ordinary game checksum changed for EUD-only metadata");
 close_game();std::cout<<"RESULT {\"passed\":true,\"schema\":26,\"checks\":"<<checks89<<",\"continuationCases\":4,\"continuationFrames\":256,\"invalidFlagCases\":8,\"truncatedCases\":4,\"laterFailureCases\":4,\"legacyOverlayRejections\":2,\"oldWorldBytesUnchanged\":true}\n";return 0;
 }catch(const std::exception&e){std::cerr<<"RESULT {\"passed\":false,\"error\":"<<json89(e.what())<<"}\n";return 1;}}
