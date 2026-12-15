#define EUD_CAMERA95_NO_MAIN
#include "native_eud_camera95.cpp"
#undef EUD_CAMERA95_NO_MAIN
#include <fstream>

template<class F>static void reject102(F fn,const char* why){bool rejected=false;try{fn();}catch(const std::exception&){rejected=true;}require95(rejected,why);}
static void load102(const std::string& map,int viewer,bool network,unsigned timing){
 close_game();open_archive(3,map);int races[8]{},controllers[8]{1,network?1:0};
 configured_init(640,480,viewer,races,controllers,2,true,false,network,nullptr,false,false,true,nullptr,nullptr,0,timing,24);
 require95(g_campaign&&g_ui->game_st.eud_enabled95,"Repulsion fixture did not enter the EUD runtime");
}
static uint32_t read102(uint32_t address){uint32_t value=0;require95(g_campaign->eud101_read_repulse101(address,value),"Repulsion read rejected valid allocation word");return value;}
static void write102(uint32_t address,uint32_t value,uint32_t mask=0xffffffffu){require95(g_campaign->eud102_write_repulse102(address,value,mask),"Repulsion write rejected valid allocation word");}
static void advance102(){
 if(!net_active||native_replay::is_active()){native_step();return;}
 if(g_ui->st.current_frame%4==0){
  std::array<std::vector<uint8_t>,8> batches;
  // Both views receive the identical initial camera commands, then idle peers.
  if(g_ui->st.current_frame==0)for(unsigned player:{0u,1u}){a_vector<uint8_t> out;bw_cmd command(out);command.eud_camera95({0,0});batches[player].assign(out.begin(),out.end());}
  g_ui->outgoing.clear();net_apply_all(batches);
 }
 net_step();
}
static void boundary102(const std::string& map){
 load102(map,0,false,1);native_step();native_step();auto& c=*g_campaign;native_save::HostState host;
 auto initial=native_save::save(c,&c,host);const auto initialHash=sync89();
 require95(c.eud102_validate_repulse102(),"Authored grid state is not canonical");
 require95(read102(0x76007238)==0x55443322&&read102(0x7600723c)==0x99887766,"Authored tail padding was discarded");
 require95(read102(0x760001b8)==0x13579bdf,"Authored unused grid bytes were discarded");
 for(uint32_t at=0;at<0x7240;at+=4){
  uint32_t pattern=0x9e3779b9u*(at/4+1);write102(0x76000000+at,pattern);
  require95(read102(0x76000000+at)==pattern,"Full allocation write/read differs");
 }
 require95(c.eud102_validate_repulse102(),"Full allocation writes produced noncanonical backing");
 require95(sync89()!=initialHash,"Native and unused grid values are missing from synchronization hash");
 const auto afterWrites=sync89();auto saved=native_save::save(c,&c,host);
 for(uint32_t at=0;at<0x7240;at+=4)write102(0x76000000+at,0);
 require95(c.st.eud95.repulse_unused_words102.empty(),"Clearing unused bytes retained redundant sparse entries");
 require95(std::all_of(c.st.repulse_field.begin(),c.st.repulse_field.end(),[](uint8_t v){return v==0;}),"Full clear did not clear actual native collision cells");
 native_save::restore(c,&c,saved);require95(sync89()==afterWrites,"Saved native/unused grid did not restore exactly");
 // Exercise every byte value and a mixed active/unused DWORD at the map edge.
 const size_t width=c.game_st.repulse_field_width;const uint32_t edge=0x76000000+uint32_t(width&~size_t(3));
 for(unsigned byte=0;byte<4;++byte)for(unsigned value=0;value<256;++value){
  const uint32_t before=read102(edge),mask=0xffu<<(8*byte),bits=value<<(8*byte);
  write102(edge,bits,mask);require95(read102(edge)==((before&~mask)|bits),"Masked grid write changed neighboring bytes");
  require95(c.eud102_validate_repulse102(),"Mixed native/unused write duplicated active backing");
 }
 const auto before=c.st.repulse_field;const auto backing=c.st.eud95.repulse_unused_words102;
 for(uint32_t address:{0x75fffffcu,0x76000001u,0x76007240u,0xfffffffcu,0x6d5cd8u}){
  require95(!c.eud102_write_repulse102(address,0xffffffffu,0xffffffffu),"Out-of-allocation or pointer write admitted");
  require95(c.st.repulse_field==before&&c.st.eud95.repulse_unused_words102==backing,"Rejected grid write changed state");
 }
 auto invalid=[&](uint32_t address,uint32_t value){c.st.eud95.repulse_unused_words102[address]=value;require95(!c.eud102_validate_repulse102(),"Noncanonical saved backing accepted");reject102([&]{native_save::save(c,&c,host);},"Noncanonical grid saved");c.st.eud95.repulse_unused_words102=backing;};
 invalid(0x76007240,1);invalid(0x7600723d,1);invalid(0x76000000,1);invalid(0x7600723c,0);
 native_save::restore(c,&c,initial);require95(sync89()==initialHash,"Initial grid snapshot failed to restore");
 auto* flyer=c.create_initial_unit(c.get_unit_type(UnitTypes::Terran_Wraith),xy(288,288),0);require95(flyer,"Cannot create pressure test Wraith");
 const size_t nativeIndex=flyer->repulse_index,x=nativeIndex%width,y=nativeIndex/width;
 const uint32_t address=0x76000000+uint32_t(y*171+x),aligned=address&~3u,shift=8*(address&3u),mask=0xffu<<shift;
 for(unsigned value:{0u,1u,2u,16u,255u}){
  write102(aligned,value<<shift,mask);require95(c.st.repulse_field[nativeIndex]==value,"Grid write did not update native movement input");
  c.increment_repulse_field(flyer);require95(c.st.repulse_field[nativeIndex]==std::min(255u,value+1),"Native grid increment did not saturate");
  write102(aligned,value<<shift,mask);c.decrement_repulse_field(flyer);require95(c.st.repulse_field[nativeIndex]==(value?value-1:0),"Native grid decrement did not saturate");
 }
 write102(aligned,0,mask);state_functions::execute_movement_struct still{};still.exact_position=flyer->exact_position;still.position=flyer->position;
 require95(!c.apply_repulse_field(flyer,still)&&still.exact_position==flyer->exact_position,"Zero grid still repelled the unit");
 write102(aligned,16u<<shift,mask);state_functions::execute_movement_struct pushed{};pushed.exact_position=flyer->exact_position;pushed.position=flyer->position;
 require95(c.apply_repulse_field(flyer,pushed)&&pushed.exact_position!=flyer->exact_position,"Authored grid strength did not change native flying movement");
 const auto hashWithPressure=sync89();c.st.repulse_field[nativeIndex]^=1;require95(sync89()!=hashWithPressure,"Native grid-only mutation is absent from hash");c.st.repulse_field[nativeIndex]^=1;
 // Cached per-unit pressure state also changes the next native movement step.
 const auto flags=flyer->repulse_flags;flyer->repulse_flags^=1;require95(sync89()!=hashWithPressure,"Repulse unit flags are absent from hash");flyer->repulse_flags=flags;
 const auto direction=flyer->repulse_direction.raw_value;flyer->repulse_direction.raw_value^=1;require95(sync89()!=hashWithPressure,"Repulse unit direction is absent from hash");flyer->repulse_direction.raw_value=direction;
 const auto index=flyer->repulse_index;flyer->repulse_index^=1;require95(sync89()!=hashWithPressure,"Repulse unit cell is absent from hash");flyer->repulse_index=index;
 require95(sync89()==hashWithPressure,"Restoring pressure metadata changed the hash");
 // Real dispatcher writes use immediate native bytes, including uint32 add carry.
 c.eud95_write(aligned,0xffffffffu);trigger::action add{};add.group_n=int((aligned-0x58a364)/4);add.type=45;add.num_n=8;add.group2_n=1;c.eud95_action(add,0);
 require95(read102(aligned)==0&&c.eud95_read_shadow.empty(),"DWORD arithmetic or transient write routing differs");
}
static std::vector<uint64_t> run102(const std::string& map,int viewer,bool network,unsigned timing){
 load102(map,viewer,network,timing);std::vector<uint64_t> hashes{sync89()};native_save::HostState host;std::vector<uint8_t> save;
 for(unsigned frame=1;frame<=240;++frame){advance102();require95(g_ui->st.current_frame==int(frame),"Repulsion scenario stopped advancing");hashes.push_back(sync89());if(frame==32)save=native_save::save(*g_ui,g_campaign,host);if(frame==2){require95(read102(0x76007238)==0x55443322&&read102(0x7600723c)==0x99887766,"Authored allocator bytes differ");require95(g_ui->st.eud95.repulse_unused_words102.size()==3,"Authored grid did not canonicalize unused bytes");}}
 const auto replay=native_replay::save();native_save::restore(*g_ui,g_campaign,save);require95(sync89()==hashes[32],"Saved grid snapshot differs");
 for(unsigned frame=33;frame<=160;++frame){advance102();require95(sync89()==hashes[frame],"Saved repulsion continuation diverged");}
 open_archive(3,"");native_replay::open(replay.data(),replay.size());
 for(unsigned frame=1;frame<=240;++frame){advance102();require95(sync89()==hashes[frame],"Repulsion replay diverged");}
 return hashes;
}
int main(int argc,char** argv){try{
 require95(argc==3,"Usage: native-eud-repulse102 CORE SCX");core89(argv[1]);boundary102(argv[2]);
 for(unsigned timing:{1u,2u}){run102(argv[2],0,false,timing);auto a=run102(argv[2],0,true,timing),b=run102(argv[2],1,true,timing);require95(a==b,"Repulsion mutation differed across network viewpoints");}
 close_game();std::cout<<"PASS "<<checks95<<" repulsion102 checks; 768 save-continuation frames, 1440 exact replay frames, Classic/Modern solo and two network viewpoints\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
