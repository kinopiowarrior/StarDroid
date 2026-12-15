#define main retained105_integration_main
#include "native_ums_integration89.cpp"
#undef main
static unsigned checks105=0,saveFrames105=0,replayFrames105=0;
static void need105(bool b,const char* why){++checks105;need89(b,why);}
template<class List>static bool listed105(const List& list,const unit_t* u){for(const auto& n:list)if(&n==u)return true;return false;}
static void open105(const std::string& map,int viewer=0,unsigned timing=1){close_game();open_archive(3,map);int races[8]={1,1,1,1,1,1,1,1},controllers[8]={1,1,0,0,0,0,0,0};configured_init(640,480,viewer,races,controllers,0,true,false,true,nullptr,false,false,true,nullptr,nullptr,0,timing,24);}
static void tick105(){if(g_ui->st.current_frame%4==0){std::array<std::vector<uint8_t>,8> commands;net_apply_all(commands);}net_step();}
static void fields105(const std::string& map){
 open105(map);auto& c=*g_campaign;c.eud95_initialize();auto* u=find89(UnitTypes::Terran_Ghost,0);need105(u,"Missing Ghost");const auto p=c.eud95_unit_pointer(u);const auto index=u->index;
 uint32_t word=0;need105(c.eud95_read_unit_dword(p+0x94,word)&&uint16_t(word)==1&&c.eud95_native_buttonset95(u)==1,"Live stock card projection changed");
 need105(!c.eud95_write_unit_dword(p+0x94,((word>>24)^1u)<<24,0xff000000u),"Live movement-state mutation admitted");
 c.kill_unit(u);c.order_Die(u);need105(c.unit_dead(u)&&listed105(c.st.dead_units,u),"Missing retained Ghost");
 need105(c.eud95_read_unit_dword(p+0x94,word)&&uint16_t(word)==1,"Retained canonical card changed to HUD blank");need105(c.eud95_native_buttonset95(u)==228,"Dead HUD policy no longer blank");
 const uint32_t low=word&0xffffffu;
 for(unsigned state=0;state<256;++state){bool accepted=c.eud95_write_unit_dword(p+0x94,state<<24,0xff000000u);need105(accepted==(state<=35),"Retained movement enum range differs");need105(c.eud95_read_unit_dword(p+0x94,word)&&(word&0xffffffu)==low,"Movement write changed card/cloak bytes");if(accepted)need105(u->movement_state==int(state),"Movement write missed native byte");need105(c.unit_dead(u)&&listed105(c.st.dead_units,u)&&!listed105(c.st.player_units[0],u),"Movement byte altered death lifecycle");}
 need105(!c.eud95_write_unit_dword(p+0x94,2,0xffffu),"Per-unit raw buttonset mutation admitted");need105(!c.eud95_write_unit_dword(p+0x94,0x10000,0xff0000u),"Retained cloak mutation admitted");
 c.eud95_write(p+0x94,10u<<24,0xff000000u);need105(u->movement_state==10&&c.eud95_read_shadow.empty(),"Routed movement edit was hidden in shadow");
 const auto hash=sync89();u->movement_state=12;need105(sync89()!=hash,"Retained movement missing from hash");u->movement_state=10;need105(sync89()==hash,"Retained movement hash did not restore");
 const auto original=c.eud95_read(p+0x94);uint32_t bits=0;for(int bit=31;bit>=0;--bit){uint32_t amount=uint32_t(1)<<bit,value=c.eud95_read(p+0x94);if(value>=amount){c.eud95_write(p+0x94,value-amount);bits+=amount;}need105(c.unit_dead(u),"Mixed movement reader resurrected unit");}c.eud95_write(p+0x94,bits);need105(bits==original&&c.eud95_read_shadow.empty()&&u->movement_state==10,"Mapped reader did not restore changed raw byte");
 auto saved=net_save();const auto atSave=world_bytes89();net_restore(saved);compare_world89(atSave,"Retained movement save roundtrip differs");
 for(int i=0;i<80;++i)tick105();const auto final=world_bytes89();u=c.st.units_container.try_get(index);need105(listed105(c.st.units_container.free_list,u),"Movement edit prevented death recycling");need105(!c.eud95_write_unit_dword(p+0x94,10u<<24,0xff000000u),"Free-slot movement write admitted");
 net_restore(saved);for(int i=0;i<80;++i){tick105();++saveFrames105;}compare_world89(final,"Retained movement save continuation differs");
 bool reused=false;for(int i=0;i<3;++i){auto* next=c.create_unit(UnitTypes::Terran_Ghost,xy(256+i*48,256),0);need105(next,"Create for reuse failed");if(next->index==index){reused=true;need105(next->movement_state==movement_states::UM_Init,"Recycled movement byte was not initialized");break;}}need105(reused,"Retained movement slot not reused");
 std::cout<<"PASS 256 movement bytes, retained memory/live/dead-HUD projections, native lifecycle, reader/save/hash/reuse, neighbor/free rejection\n";
}
static void authored105(const std::string& map,int viewer,unsigned timing){
 open105(map,viewer,timing);std::vector<uint64_t> hashes;std::vector<uint8_t> saved;
 for(int f=0;f<96;++f){tick105();hashes.push_back(sync89());if(f==3)saved=net_save();if(f==9){auto* u=g_ui->st.units_container.try_get(0);need105(u&&g_ui->unit_dead(u)&&u->movement_state==10,"Authored edit did not reach retained state");}}
 const auto final=world_bytes89(),replay=native_replay::save();auto marker=g_ui->st.eud95.scratch.find(0x58f524);need105(marker!=g_ui->st.eud95.scratch.end()&&marker->second==107,"Authored retained movement trigger did not finish");
 net_restore(saved);while(g_ui->st.current_frame<96){tick105();++saveFrames105;}compare_world89(final,"Authored movement save differs");
 native_replay::open(replay.data(),replay.size());for(auto expected:hashes){native_step();++replayFrames105;need105(sync89()==expected,"Authored movement replay differs");}compare_world89(final,"Final movement replay world differs");
}
static int probe105(const std::string& map,unsigned timing){
 try{close_game();open_archive(3,map);auto chk=read_asset(3,"staredit/scenario.chk");auto owners=owner_bytes89(chk,"OWNR"),side=owner_bytes89(chk,"SIDE");int races[8]{},controllers[8]{},viewer=-1;for(int p=0;p<8;p++){races[p]=side[p]<3?side[p]:1;if(owners[p]==6||owners[p]==2){controllers[p]=1;if(viewer<0)viewer=p;}else if(owners[p]==5||owners[p]==1)controllers[p]=2;}need105(viewer>=0,"No authored human");configured_init(640,480,viewer,races,controllers,0,true,false,true,nullptr,false,false,true,nullptr,nullptr,viewer,timing,24);for(int f=0;f<600&&!g_ui->outcome;++f)tick105();std::cout<<"PROBE {\"frames\":"<<g_ui->st.current_frame<<",\"outcome\":"<<g_ui->outcome<<",\"fullPlaythrough\":false}\n";return 0;
 }catch(const std::exception& e){if(g_campaign)for(const auto& item:g_campaign->eud95_read_shadow)std::cout<<"SHADOW address="<<std::hex<<item.first<<" original="<<item.second.first<<" next="<<item.second.second<<std::dec<<"\n";std::cout<<"BOUNDARY {\"frames\":"<<(g_ui?g_ui->st.current_frame:0)<<",\"error\":"<<json89(e.what())<<"}\n";return 3;}
}
int main(int argc,char** argv){try{std::cout<<std::unitbuf;need105(argc>=3,"Usage DATA FIXTURES [probe TIMING]");core89(argv[1]);if(argc>3&&std::string(argv[3])=="probe")return probe105(argv[2],argc>4?std::atoi(argv[4]):1);const std::string dir=argv[2];fields105(dir+"/eud105-deadmovement-inert.scx");for(unsigned timing:{1u,2u})for(int viewer:{0,1})authored105(dir+"/eud105-deadmovement-authored.scx",viewer,timing);std::cout<<"RESULT {\"passed\":true,\"engineVersion\":"<<native_replay::ENGINE<<",\"checks\":"<<checks105<<",\"saveFrames\":"<<saveFrames105<<",\"replayFrames\":"<<replayFrames105<<"}\n";return 0;}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<"\n";return 1;}}
