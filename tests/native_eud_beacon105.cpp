#define EUD_AI96_NO_MAIN
#include "native_eud_ai96.cpp"
#undef EUD_AI96_NO_MAIN
static unsigned saveFrames105=0,replayFrames105=0,reused105=0;
static void open105(const std::string& map,unsigned timing){
 close_game();open_archive(3,map);int races[8]={2,2,1,1,1,1,1,1},controllers[8]={1,1,0,0,0,0,0,0};
 configured_init(640,480,0,races,controllers,0,true,false,true,nullptr,false,false,true,nullptr,nullptr,0,timing,24);
 check96(g_campaign&&g_ui->game_st.eud_enabled95,"Beacon scene failed EUD admission");
}
static void authored105(const std::string& map,unsigned beacon,unsigned timing){
 open105(map,timing);auto* donor=find89(UnitTypes::Protoss_Carrier,0);check96(donor&&donor->index==0,"Carrier fixture slot changed");const auto slot=donor->index;
 // Real empty carrier lists contain native sentinel links; they must never
 // become the new beacon's serialized integer payload after this slot is freed.
 std::vector<uint64_t> hashes;std::vector<uint8_t> checkpoint,checkpointWorld;bool created=false;
 for(unsigned frame=0;frame<120;++frame){tick96();hashes.push_back(sync89());
  if(frame==31){check96(!find89(UnitTypes::Protoss_Carrier,0),"Authored carrier removal did not execute");checkpoint=net_save();checkpointWorld=world_bytes89();}
  if(auto* b=find89(static_cast<UnitTypes>(beacon),0)){check96(b->index==slot,"Authored beacon did not reuse carrier slot");check96(b->beacon.unknown_00==0&&b->beacon.unknown_04==0&&b->beacon.flag_spawn_frame==0,"New beacon inherited another native union variant");created=true;}
 }
 check96(created,"Authored beacon creation did not execute");++reused105;const auto final=world_bytes89(),replay=native_replay::save();
 net_restore(checkpoint);compare_world89(checkpointWorld,"Beacon checkpoint changed immediately");
 for(unsigned frame=32;frame<120;++frame){tick96();check96(sync89()==hashes[frame],"Recycled beacon saved continuation hash diverged");++saveFrames105;}
 compare_world89(final,"Recycled beacon exact saved world differs");
 for(int viewer:{-1,1}){open105(map,timing);native_replay::open(replay.data(),replay.size());native_replay::set_view(viewer);for(unsigned frame=0;frame<120;++frame){native_step();check96(sync89()==hashes[frame],"Authored recycled beacon replay diverged");++replayFrames105;}compare_world89(final,"Replayed beacon exact world differs");}
 // Restore must preserve existing logical values, including nonzero ones.
 open105(map,timing);for(unsigned frame=0;frame<60;++frame)tick96();auto* b=find89(static_cast<UnitTypes>(beacon),0);check96(b,"Live beacon missing");b->beacon.unknown_00=0x12345678;b->beacon.unknown_04=-19;b->beacon.flag_spawn_frame=12345;
 auto active=net_save();const auto activeWorld=world_bytes89();b->beacon={};net_restore(active);b=find89(static_cast<UnitTypes>(beacon),0);check96(b&&b->beacon.unknown_00==0x12345678&&b->beacon.unknown_04==-19&&b->beacon.flag_spawn_frame==12345,"Saved active beacon values were reset");compare_world89(activeWorld,"Active beacon union did not round-trip exactly");
}
int main(int argc,char** argv){try{std::cout<<std::unitbuf;check96(argc==3,"Usage native-eud-beacon105 CORE FIXTURES");core89(argv[1]);for(unsigned timing:{1u,2u})for(unsigned beacon=194;beacon<=199;++beacon)authored105(std::string(argv[2])+"/eud-beacon-reuse105-"+std::to_string(beacon)+".scx",beacon,timing);close_game();std::cout<<"RESULT {\"checks\":"<<checks96<<",\"engineVersion\":"<<native_replay::ENGINE<<",\"beaconTypes\":6,\"carrierSlotReuses\":"<<reused105<<",\"activePayloadPreserved\":true,\"savedContinuationFrames\":"<<saveFrames105<<",\"replayFrames\":"<<replayFrames105<<"}\n";return 0;}catch(const std::exception& e){std::cerr<<"FAIL after "<<checks96<<" checks: "<<e.what()<<'\n';return 1;}}
