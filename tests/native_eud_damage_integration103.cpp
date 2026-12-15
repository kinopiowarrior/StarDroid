#define EUD_AI96_NO_MAIN
#include "native_eud_ai96.cpp"
#undef EUD_AI96_NO_MAIN
int main(int argc,char** argv){try{
 std::cout.setf(std::ios::unitbuf);check96(argc==3,"Usage native-eud-damage103 CORE FIXTURE_DIR");core89(argv[1]);
 const std::string map=std::string(argv[2])+"/eud-damage103.scx";load96(map);g_campaign->eud95_initialize();auto& c=*g_campaign;
 auto initial=net_save();const auto hash=sync89();c.eud95_write(0x515ba4,384);check96(sync89()!=hash,"Damage table absent from synchronization hash");
 auto changed=net_save();c.eud95_write(0x515ba4,128);net_restore(changed);check96(c.eud95_read(0x515ba4)==384,"Damage table failed save restore");
 // Decode the old EUD state projection into dirty new state. Schema15 has no
 // damage table, and must reset it rather than inheriting the previous map.
 std::vector<uint8_t> bytes;native_save::Codec oldWriter(false,bytes,c.st);oldWriter.version=15;oldWriter.io(c.st.eud95);
 c.eud95_write(0x515ba4,768);native_save::Codec oldReader(true,bytes,c.st);oldReader.version=15;oldReader.io(c.st.eud95);
 check96(c.st.eud95.damage_factors103==eud_damage_defaults103,"Old save did not restore default damage table");
 net_restore(initial);check96(sync89()==hash,"Initial damage state did not rewind");
 // Snapshot restoration invalidates replay recording. Start a fresh recorded
 // session for the authored progression/replay check.
 load96(map);
 std::vector<uint64_t> hashes;std::vector<uint8_t> saved,atSave;
 for(int i=0;i<120;++i){tick96();hashes.push_back(sync89());if(i==19){saved=net_save();atSave=world_bytes89();}}
 check96(g_campaign->st.eud95.damage_factors103[8]==512&&g_campaign->st.eud95.damage_factors103[0]==0x12345678,"Authored damage-table actions did not execute");
 const auto final=world_bytes89(),replay=native_replay::save();net_restore(saved);compare_world89(atSave,"Damage save immediate restore differs");
 while(g_ui->st.current_frame<120)tick96();compare_world89(final,"Damage save continuation differs");
 native_replay::open(replay.data(),replay.size());for(int i=0;i<120;++i){tick96();check96(sync89()==hashes[i],"Damage replay diverged");}
 close_game();std::cout<<"RESULT {\"checks\":"<<checks96<<",\"authoredTableWrites\":true,\"saveContinuation\":true,\"schema15Migration\":true,\"hashChanges\":true,\"replayFrames\":120}\n";return 0;
 }catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}}
