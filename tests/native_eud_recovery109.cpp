#define EUD_AI96_NO_MAIN
#include "native_eud_ai96.cpp"
#undef EUD_AI96_NO_MAIN

static void open109(const std::string& map,unsigned options=1,unsigned profile=1,bool network=true){
 close_game();open_archive(3,map);int races[8]={1,1,1,1,1,1,1,1},controllers[8]={1,network?1:0,0,0,0,0,0,0};
 configured_init(640,480,0,races,controllers,0,true,false,network,nullptr,false,false,true,nullptr,nullptr,0,profile,24,options);
 check96(g_campaign&&g_ui->game_st.eud_enabled95,"Recovery fixture not admitted as EUD");
 check96(g_ui->st.eud95.options109==options&&!g_ui->st.eud95.recovered109,"Session did not start with clean selected options");
}
static void tick109(){if(net_active)tick96();else native_step();}
static void pass109(){state_functions::execute_trigger_struct ets{};check96(g_campaign->scenario_eud_triggers95(0,ets),"EUD trigger pass not handled");}
static void fault109(const std::function<void()>& fn,const char* expected){bool failed=false;try{fn();}catch(const std::runtime_error& e){failed=std::string(e.what()).find(expected)!=std::string::npos;if(!failed)std::cerr<<"Unexpected error: "<<e.what()<<"\n";}check96(failed,expected);}
static void guards109(const std::string& folder){
 const auto control=folder+"/eud-recovery109-control.scx",positive=folder+"/eud-recovery109-recover.scx";
 open109(positive,0);fault109([]{pass109();},"memory read");check96(!g_ui->st.eud95.recovered109&&!g_campaign->deaths[0][120],"Strict default skipped unsupported condition");
 open109(control);auto& c=*g_campaign;c.eud95_initialize();
 fault109([&]{c.eud95_read(0x12345678);},"memory read");fault109([&]{c.eud95_write(0x12345678,1);},"memory write");check96(!c.st.eud95.recovered109,"Observer/direct access recovered outside trigger loop");
 fault109([&]{c.eud95_read(0x10000001);},"unaligned memory read");
 for(auto head:{0x10000001u,0x12345678u}){open109(control);g_campaign->eud95_initialize();g_ui->st.eud95.heads[0]=head;fault109([]{pass109();},head&3?"unaligned trigger pointer":"memory read");check96(!g_ui->st.eud95.recovered109,"Malformed trigger decode was swallowed");}
 open109(control);g_campaign->eud95_initialize();g_ui->st.current_frame=3;g_campaign->eud95_write(0x10000004,0x10000000);g_campaign->eud95_write(0x10000000+2376,8);fault109([]{pass109();},"trigger execution budget");check96(!g_ui->st.eud95.recovered109,"Loop budget was swallowed");
 open109(folder+"/eud-recovery109-shadow.scx");fault109([]{pass109();},"persistent write to read-only data");check96(!g_ui->st.eud95.recovered109,"Deferred read shadow recovered");
 open109(folder+"/eud-recovery109-graphics.scx");fault109([]{pass109();},"EUD compatibility:");check96(!g_ui->st.eud95.recovered109,"Deferred graphics error recovered");
 open109(folder+"/eud-recovery109-packed.scx");auto original=g_ui->game_st.image_types.vec;pass109();for(unsigned i=0;i<4;++i)check96(g_ui->game_st.image_types.vec[i].modifier==original[i].modifier,"Invalid packed setter partially committed");check96(g_ui->st.eud95.recovered109==1&&g_ui->st.eud95.last_recovery_kind109==7&&g_campaign->deaths[0][120]==1,"Rejected packed DWORD did not skip atomically then continue");
 open109(positive);pass109();auto& e=g_ui->st.eud95;
 check96(e.recovered109==8&&e.last_recovery_kind109==3&&e.last_recovery_address109==0xffff1571,"Recovery categories/count do not match authored operations");
 for(unsigned i=120;i<=123;++i)check96(g_campaign->deaths[0][i]==1,"Working action after skipped operation did not run");for(unsigned i=130;i<=132;++i)check96(!g_campaign->deaths[0][i],"False unsupported condition ran its actions");
 for(auto member:{&eud_state95::options109,&eud_state95::recovered109,&eud_state95::last_recovery_kind109,&eud_state95::last_recovery_address109}){auto old=e.*member;auto hash=sync89();e.*member^=1;check96(sync89()!=hash,"Recovery field omitted from synchronized hash");e.*member=old;}
 e.recovered109=0x7ffffffe;pass109();check96(e.recovered109==0x7fffffff&&e.last_recovery_kind109==3,"Bounded recovery diagnostic overflowed");pass109();check96(e.recovered109==0x7fffffff,"Saturated diagnostic wrapped");
 const auto valid=e;for(unsigned invalid:{4u,0xffffffffu}){e.options109=invalid;reject96([]{net_save();},"Bad option mask saved");}e=valid;e.recovered109=0;e.last_recovery_kind109=7;reject96([]{net_save();},"Inconsistent diagnostic saved");e=valid;e.initialized=false;reject96([]{net_save();},"Uninitialized recovery diagnostic saved");e=valid;
 open109(control);g_ui->st.eud95.recovered109=1;g_ui->st.eud95.last_recovery_kind109=1;reject96([]{g_campaign->eud95_validate_restore();},"Uninitialized candidate recovery diagnostic restored");
 open109(control);g_campaign->use_map_settings=false;reject96([]{net_save();},"NonUMS options saved");reject96([]{g_campaign->eud95_validate_restore();},"NonUMS options candidate restored");
}
static void recorded109(const std::string& map,unsigned options,unsigned profile,bool network){
 open109(map,options,profile,network);std::vector<uint64_t> hashes;std::vector<uint8_t> saved,at_save;
 for(int frame=0;frame<240;++frame){tick109();hashes.push_back(sync89());if(frame==95){saved=network?net_save():save_game();at_save=world_bytes89();}}
 check96(g_ui->st.eud95.recovered109>=8&&g_campaign->deaths[0][120]>1,"Repeated recovery fixture did not keep running");
 check96(saved[8]==19,"Recovery save lacks schema19");const auto final=world_bytes89(),replay=native_replay::save();const auto metadata=native_replay::parse(replay.data(),replay.size());check96(metadata.rules.options109==options,"Replay lost EUD options");
 const size_t at=metadata.classicSize+8+4+8+8+4+5+144+48+2+8;auto invalid=replay;for(unsigned i=0;i<4;++i)invalid[at+i]=uint8_t(4u>>(8*i));const auto checksum=native_save::hash_bytes(invalid.data(),invalid.size()-8);for(unsigned i=0;i<8;++i)invalid[invalid.size()-8+i]=uint8_t(checksum>>(8*i));reject96([&]{native_replay::parse(invalid.data(),invalid.size());},"Bad replay option mask admitted");
 if(network)net_restore(saved);else restore_game(saved);compare_world89(at_save,"Recovery save changed canonical world");check96(sync89()==hashes[95],"Recovery saved hash differs");while(g_ui->st.current_frame<240){int f=g_ui->st.current_frame;tick109();check96(sync89()==hashes[f],"Recovery continuation diverged");}compare_world89(final,"Recovery continuation final state differs");
 for(int viewer:{-1,0,1}){if(!network&&viewer==1)continue;open109(map,0,profile,network);native_replay::open(replay.data(),replay.size());native_replay::set_view(viewer);check96(g_ui->st.eud95.options109==options&&!g_ui->st.eud95.recovered109,"Replay did not restore options/reset diagnostics");for(int frame=0;frame<240;++frame){tick109();check96(sync89()==hashes[frame],"Recovery replay diverged by viewpoint");}compare_world89(final,"Recovery replay final state differs");}
}
int main(int argc,char** argv){try{
 std::cout.setf(std::ios::unitbuf);check96(argc==3,"Usage native-eud-recovery109 CORE FIXTURE_DIR");core89(argv[1]);const std::string folder=argv[2];guards109(folder);std::cout<<"strict/recovery/atomicity/fatal guards PASS\n";
 for(unsigned options:{1u,3u})for(unsigned profile:{1u,2u})for(bool network:{false,true}){recorded109(folder+"/eud-recovery109-recover.scx",options,profile,network);std::cout<<"recorded options="<<options<<" profile="<<profile<<" network="<<network<<" PASS\n";}
 close_game();std::cout<<"RESULT {\"engineVersion\":"<<native_replay::ENGINE<<",\"checks\":"<<checks96<<",\"strictDefault\":true,\"allSevenRecoverableKinds\":true,\"fatalStructuralAndDeferredErrors\":true,\"packedWriteAtomicity\":true,\"boundedDiagnostics\":true,\"saveContinuation\":true,\"timingProfiles\":2,\"singleAndMultiplayer\":true,\"recordedFrames\":1920,\"replayFrames\":4800}\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}}
