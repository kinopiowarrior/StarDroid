#define EUD_AI96_NO_MAIN
#include "native_eud_ai96.cpp"
#undef EUD_AI96_NO_MAIN
static void open109(const std::string& map,unsigned layout=1,unsigned profile=1,bool network=true){
 close_game();open_archive(3,map);int races[8]={1,1,1,1,1,1,1,1},controllers[8]={1,network?1:0,0,0,0,0,0,0};
 configured_init(640,480,0,races,controllers,0,true,false,network,nullptr,false,false,true,nullptr,nullptr,0,profile,24,0);
 check96(g_campaign&&g_ui->game_st.eud_enabled95&&g_ui->st.eud95.repulse_layout109==1,"Fresh session lacks low repulsion ABI");
 g_ui->st.eud95.repulse_layout109=layout;native_replay::begin();
}
static void tick109(){if(net_active)tick96();else native_step();}
static void pass109(){state_functions::execute_trigger_struct ets{};check96(g_campaign->scenario_eud_triggers95(0,ets),"EUD pass not handled");}
static void guards109(const std::string& folder){
 const auto control=folder+"/eud-repulse109-control.scx";
 for(unsigned layout:{0u,1u}){
  open109(control,layout);auto& c=*g_campaign;c.eud95_initialize();auto& e=c.st.eud95;const uint32_t base=layout?0x15000000u:0x76000000u,other=layout?0x76000000u:0x15000000u;uint32_t value=0;
  check96(e.repulse_layout109==layout&&c.eud95_read(0x6d5cd8)==base,"Initialization lost selected ABI");
  check96(c.eud101_read_repulse101(base,value)&&!c.eud101_read_repulse101(other,value),"Repulsion ABI accidentally aliases both arenas");
  for(uint32_t address:{base-4,base+1,base+0x7240,base+0x7244})check96(!c.eud101_read_repulse101(address,value),"Out-of-allocation repulsion read admitted");
  auto* flyer=find89(UnitTypes::Terran_Wraith,0);check96(flyer,"Repulsion flyer missing");auto index=flyer->repulse_index;const uint32_t at=base+(index/c.game_st.repulse_field_width)*171+index%c.game_st.repulse_field_width,word=at&~3u,shift=(at&3)*8;
  auto before=c.eud95_read(word);c.eud95_write(word,3u<<shift,255u<<shift);check96(c.st.repulse_field[index]==3,"Repulsion write did not change native grid");c.decrement_repulse_field(flyer);check96(((c.eud95_read(word)>>shift)&255u)==2,"Native decrement did not affect EUD view");c.increment_repulse_field(flyer);c.eud95_write(word,before);
  c.eud95_write(base+0x7000,0x12345678);check96(c.eud95_read(base+0x7000)==0x12345678,"Unused allocation bytes missing");const auto hash=sync89();e.repulse_layout109^=1;check96(sync89()!=hash&&!c.eud102_validate_repulse102(),"ABI tag omitted from hash/unused-key validation");e.repulse_layout109^=1;
  auto saved=net_save();auto world=world_bytes89();e.repulse_unused_words102.clear();e.repulse_layout109^=1;net_restore(saved);compare_world89(world,"Repulsion ABI roundtrip changed world");check96(e.repulse_layout109==layout&&c.eud95_read(base+0x7000)==0x12345678,"Saved repulsion ABI/unused bytes lost");
 }
 // Malformed serialized tag is rejected before replacing the current world.
 open109(control);g_campaign->eud95_initialize();auto low=net_save();g_ui->st.eud95.repulse_layout109=0;auto high=net_save();std::vector<size_t> changed;for(size_t i=0;i+8<low.size();++i)if(low[i]!=high[i])changed.push_back(i);check96(changed.size()==1,"Single ABI change affected unrelated saved bytes");auto invalid=low;invalid[changed[0]]=2;auto checksum=native_save::hash_bytes(invalid.data(),invalid.size()-8);for(unsigned i=0;i<8;++i)invalid[invalid.size()-8+i]=uint8_t(checksum>>(8*i));const auto world=world_bytes89();reject96([&]{net_restore(invalid);},"Malformed repulsion tag restored");compare_world89(world,"Malformed repulsion restore mutated live state");g_ui->st.eud95.repulse_layout109=2;reject96([]{net_save();},"Malformed repulsion tag saved");
 // Actual bounded House algorithm, including pointer restoration, runs strict.
 open109(folder+"/eud-repulse109-reader.scx",1);pass109();check96(g_campaign->deaths[0][120]==1&&g_campaign->eud95_read(0x6d5cd8)==0x15000000&&g_campaign->eud95_read_shadow.empty()&&!g_ui->st.eud95.recovered109,"27-bit pointer reader failed low ABI/restore");
 open109(folder+"/eud-repulse109-reader.scx",0);bool failed=false;try{pass109();}catch(const std::runtime_error& e){failed=std::string(e.what()).find("0x2058A360")!=std::string::npos;}check96(failed&&g_ui->st.eud95.cp==0x07ffffff&&g_campaign->eud95_read_shadow.empty(),"High ABI did not reproduce original reader saturation");
}
static void recorded109(const std::string& map,unsigned layout,unsigned profile,bool network){
 open109(map,layout,profile,network);std::vector<uint64_t> hashes;std::vector<uint8_t> saved,at_save;
 for(int frame=0;frame<160;++frame){tick109();hashes.push_back(sync89());if(frame==63){saved=network?net_save():save_game();at_save=world_bytes89();}}
 check96(g_campaign->deaths[0][120]>1,"Authored ABI writes did not repeat");const auto final=world_bytes89(),replay=native_replay::save();const auto metadata=native_replay::parse(replay.data(),replay.size());check96(metadata.rules.repulse_layout109==layout,"Replay omitted repulsion ABI");
 auto invalid=replay;const size_t at=metadata.classicSize+8+4+8+8+4+5+144+48+2+12;invalid[at]=2;const auto checksum=native_save::hash_bytes(invalid.data(),invalid.size()-8);for(unsigned i=0;i<8;++i)invalid[invalid.size()-8+i]=uint8_t(checksum>>(8*i));reject96([&]{native_replay::parse(invalid.data(),invalid.size());},"Malformed replay ABI admitted");
 if(network)net_restore(saved);else restore_game(saved);compare_world89(at_save,"ABI save changed world");while(g_ui->st.current_frame<160){int f=g_ui->st.current_frame;tick109();check96(sync89()==hashes[f],"ABI save continuation diverged");}compare_world89(final,"ABI continuation final differs");
 for(int viewer:{-1,0,1}){if(!network&&viewer==1)continue;open109(map,layout^1,profile,network);native_replay::open(replay.data(),replay.size());native_replay::set_view(viewer);check96(g_ui->st.eud95.repulse_layout109==layout,"Replay did not restore selected ABI");for(int frame=0;frame<160;++frame){tick109();check96(sync89()==hashes[frame],"ABI replay diverged by viewpoint");}compare_world89(final,"ABI replay final differs");}
}
int main(int argc,char** argv){try{
 std::cout.setf(std::ios::unitbuf);check96(argc==3,"Usage native-eud-repulse109 CORE FIXTURE_DIR");core89(argv[1]);std::string folder=argv[2];guards109(folder);std::cout<<"layout/pointer/atomic restore guards PASS\n";
 for(unsigned layout:{0u,1u})for(unsigned profile:{1u,2u})for(bool network:{false,true}){recorded109(folder+(layout?"/eud-repulse109-low.scx":"/eud-repulse109-high.scx"),layout,profile,network);std::cout<<"layout="<<layout<<" profile="<<profile<<" network="<<network<<" PASS\n";}
 close_game();std::cout<<"RESULT {\"engineVersion\":"<<native_replay::ENGINE<<",\"checks\":"<<checks96<<",\"layouts\":2,\"strict27bitReader\":true,\"oldHighCounterfactual\":true,\"singleCanonicalGrid\":true,\"malformedTagRejected\":true,\"saveContinuation\":true,\"timingProfiles\":2,\"singleAndMultiplayer\":true,\"recordedFrames\":1280,\"replayFrames\":3200}\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}}
