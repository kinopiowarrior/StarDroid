// Unchanged Sniper Sanctuary: safe ordinary controls and expected combat defeat.
#define main ums_integration89_unused_main
#include "native_ums_integration89.cpp"
#undef main
static unsigned timing108=1,checks108=0;
static bool solo108=true;
static uint32_t terminal_node108=0;
static unsigned save_frames108=0,replay_frames108=0;
static void require108(bool v,const char* why){++checks108;need89(v,why);}
static std::array<uint8_t,2400> terminal_record108(const a_vector<uint8_t>& chk){
 std::array<uint8_t,2400> record{};bool found=false;std::set<size_t> seen;
 for(size_t at=0;at+8<=chk.size()&&seen.insert(at).second;){
  const int32_t n=int32_t(native_replay::u32(chk.data()+at+4));const int64_t end=int64_t(at)+8+n;
  if(end<0||uint64_t(end)>chk.size())break;
  if(n>=0&&!std::memcmp(chk.data()+at,"TRIG",4)){
   require108(!found&&n>=243*2400,"Original trigger section changed");found=true;
   std::copy_n(chk.data()+at+8+242*2400,2400,record.begin());
  }at=size_t(end);
 }
 require108(found,"Missing original terminal trigger");
 require108(native_replay::u32(record.data()+4)==18&&native_replay::u32(record.data()+8)==0&&record[12]==1&&record[13]==0&&record[14]==10&&record[15]==2,"Original Force1 exactly-zero Ghost condition changed");
 require108(record[2372+18]==1&&record[320+26]==9&&native_replay::u32(record.data()+324)==8&&record[352+26]==2,"Original terminal owner/text/Defeat actions changed");
 return record;
}
static void load108(const std::string& map){
#ifdef SNIPER108_OBSERVATION
 sniper_capture108=false;sniper_events108.clear();
#endif
 close_game();open_archive(3,map);auto chk=read_asset(3,"staredit/scenario.chk");const auto terminal=terminal_record108(chk);
 auto owners=owner_bytes89(chk,"OWNR"),side=owner_bytes89(chk,"SIDE");int races[8]{},controllers[8]{};
 for(int p=0;p<8;++p){races[p]=side[p]<3?side[p]:1;if(owners[p]==6||owners[p]==2)controllers[p]=(!solo108||p==0)?1:0;else if(owners[p]==5||owners[p]==1)controllers[p]=2;}
 require108(controllers[0]==1&&controllers[6]==2&&controllers[7]==2,"Original human/computer roster changed");
 std::array<std::string,8> names;for(int p=0;p<8;++p)names[p]="Sniper player "+std::to_string(p+1);
 configured_init(640,480,0,races,controllers,2,true,false,!solo108,nullptr,false,false,true,nullptr,&names,0,timing108,24);
 require108(g_campaign&&g_ui->game_st.eud_enabled95&&g_ui->st.eud95.timing_profile99==timing108,"Original EUD profile failed to initialize");
 require108(count89(UnitTypes::Terran_Ghost,0)==1,"Original player-one Ghost absent");
 auto* ghost=find89(UnitTypes::Terran_Ghost,0);require108(ghost->position==xy(952,6051)&&ghost->hp==fp8::integer(11),"Original Ghost position/HP differ");
 terminal_node108=0;size_t i=0;
 for(const auto& rt:g_ui->st.running_triggers[0]){
  if(rt.t->has_raw95&&std::equal(terminal.begin(),terminal.end(),rt.t->raw95.begin())){require108(!terminal_node108,"Ambiguous terminal trigger");terminal_node108=0x10000000u+uint32_t(i*2408);}
  ++i;
 }
 require108(terminal_node108!=0,"Original Force1 terminal node missing from P1 chain");
#ifdef SNIPER108_OBSERVATION
 sniper_capture108=true;
#endif
}
static void command108(int frame,int mode){
 const bool move=(mode==1&&frame==120)||(mode==2&&(frame==120||frame==640||frame==1120));
 if(!move)return;auto* u=find89(UnitTypes::Terran_Ghost,0);require108(u,"Move has no surviving player-one Ghost");
 const xy target=mode==1?xy(888,6051):frame==640?xy(952,6051):xy(952,5987);
 const uint32_t id=g_ui->get_unit_id(u).raw_value;g_ui->cmds.select(&id,1);g_ui->cmds.order(Orders::Move,target,0,false);
}
static void step108(){
 if(!net_active){native_step();return;}
 if(g_ui->st.current_frame%4==0){std::array<std::vector<uint8_t>,8>b;b[0].assign(g_ui->outgoing.begin(),g_ui->outgoing.end());g_ui->outgoing.clear();net_apply_all(b);}net_step();
}
static void advance108(int mode){command108(g_ui->st.current_frame,mode);step108();}
static void safe108(const std::string& map){
 load108(map);std::vector<uint64_t> hashes;std::vector<uint8_t> saved,checkpoint,final;bool up=false,back=false,upAgain=false;
 for(int f=0;f<1800;++f){advance108(2);require108(g_ui->st.current_frame==f+1&&!g_ui->outcome,"Safe ordinary route stopped before its bounded gate");
  auto* u=find89(UnitTypes::Terran_Ghost,0);require108(u&&u->hp==fp8::integer(11),"Safe ordinary route lost Ghost HP");
  if(f+1==240){up=u->position==xy(952,5987);saved=net_active?net_save():save_game();}
  if(f+1==720){back=u->position==xy(952,6051);checkpoint=world_bytes89();}
  if(f+1==1400)upAgain=u->position==xy(952,5987);
  hashes.push_back(sync89());
 }
 require108(up&&back&&upAgain,"Normal up/return/up controls failed");require108(g_ui->st.eud95.reads>0&&g_ui->st.eud95.writes>0,"Original EUD program did not execute");
 final=world_bytes89();auto replay=native_replay::save();require108(!saved.empty()&&!replay.empty(),"Missing original-map save/replay");
 if(net_active)net_restore(saved);else restore_game(saved);
 while(g_ui->st.current_frame<720){advance108(2);require108(sync89()==hashes.at(g_ui->st.current_frame-1),"Safe route saved continuation diverged");++save_frames108;}
 compare_world89(checkpoint,"Safe route restored complete world differs");
 native_replay::open(replay.data(),replay.size());for(int f=0;f<1800;++f){native_step();require108(sync89()==hashes[f],"Safe route replay diverged");++replay_frames108;}compare_world89(final,"Safe route replay complete world differs");
 std::cout<<"RESULT {\"testedBuild\":"<<native_replay::ENGINE<<",\"passed\":true,\"safeControlsPassed\":true,\"timingProfile\":"<<timing108<<",\"solo\":"<<(solo108?"true":"false")<<",\"frames\":1800,\"ordinaryMoves\":3,\"saveContinuationFrames\":"<<save_frames108<<",\"replayFrames\":"<<replay_frames108<<",\"fullPlaythrough\":false,\"checks\":"<<checks108<<"}\n";
}
#ifdef SNIPER108_OBSERVATION
static void events108(const char* phase){std::cout<<"EVENTS {\"phase\":"<<json89(phase)<<",\"events\":[";bool first=true;for(const auto& e:sniper_events108){if(!first)std::cout<<',';first=false;std::cout<<'[';for(unsigned i=0;i<e.size();++i){if(i)std::cout<<',';std::cout<<e[i];}std::cout<<']';}std::cout<<"]}\n";}
static void expected108(){
 require108(sniper_events108.size()==6,"Expected two bullet hits, two HP damage events, one kill and one Defeat");
 const auto& e=sniper_events108;require108(e[0][0]==1&&e[1][0]==2&&e[2][0]==1&&e[3][0]==2&&e[4][0]==3&&e[5][0]==4,"Damage/kill/trigger order changed");
 for(int j:{0,1,2,3}){const auto& v=e[j];require108(v[1]==(j<2?152:174)&&v[3]==(j<2?11*256:4*256),"Bullet/HP chronology changed");require108(v[6]==6&&v[7]==16&&v[8]==602&&v[9]==5753,"Damage source is not original P7 Sarah Kerrigan");require108(v[13]==888&&v[14]==6051,"Historical left move witness changed");}
 require108(e[0][10]==int(WeaponTypes::Parasite)&&e[2][10]==e[0][10],"Map-authored projectile weapon changed");
 require108(e[0][2]>0&&e[0][5]>0,"Missing victim/source identity");
 for(int j:{0,1,2,3})require108(e[j][2]==e[0][2]&&e[j][5]==e[0][5],"Bullet and damage identities disagree");
 require108(e[4][2]==e[0][2],"Killed unit differs from hit victim");
 for(int j:{0,2}){const auto& v=e[j];
  require108(v[18]>=128&&v[18]==(v[15]+v[16]*v[17])*256&&v[19]==(v[28]+v[29])*256,"Current weapon/upgrades/armor witness disagrees");
  require108(v[23]==1&&v[24]==0&&v[25]==0&&v[26]==0&&v[27]==0&&v[32]==0&&v[33]==0,"Unexpected damage modifier on original Ghost");
  require108(v[34]==weapon_type_t::hit_type_normal,"Map-authored projectile is not an ordinary damage hit");
  const int64_t afterArmor=v[20]==weapon_type_t::damage_type_ignore_armor?v[18]:std::max<int64_t>(0,v[18]-v[19]);
  const int64_t dealt=std::max<int64_t>(128,uint32_t(uint32_t(afterArmor)*uint32_t(v[22]))>>8);
  require108(dealt==7*256&&dealt==e[j+1][4],"Current weapon/upgrades/armor/size do not explain actual seven-point damage");
 }
 require108(e[1][4]==7*256&&e[3][4]==7*256&&e[4][1]==174&&e[4][3]==0,"Actual seven-point damage/zero-HP death changed");
 require108(e[5][1]==174&&uint32_t(e[5][11])==terminal_node108&&e[5][12]==1,"Defeat did not come from original TRIG242 action1");
 const auto c=g_campaign->eud95_decode_condition(terminal_node108+8);
 require108(c.type==2&&c.group==18&&c.unit_id==1&&c.num_n==10&&c.count_n==0&&g_campaign->test_trigger_condition(c,0),"Live Force1 zero-Ghost terminal condition differs");
 require108(g_ui->st.players[0].victory_state==2&&g_ui->outcome==(native_replay::active?0:2)&&count89(UnitTypes::Terran_Ghost,0)==0,"Expected combat Defeat missing");
}
static void diagnosis108(const std::string& map){
 solo108=true;load108(map);std::vector<uint64_t> hashes;std::vector<uint8_t> saved;
 while(g_ui->st.current_frame<700&&!g_ui->outcome){advance108(1);hashes.push_back(sync89());if(g_ui->st.current_frame==144)saved=save_game();}
 events108("original-left-loss");expected108();const auto exact=sniper_events108;auto final=world_bytes89();auto replay=native_replay::save();require108(!saved.empty()&&!replay.empty(),"Missing causal save/replay");
 restore_game(saved);sniper_events108.clear();while(!g_ui->outcome&&g_ui->st.current_frame<700){advance108(1);require108(sync89()==hashes.at(g_ui->st.current_frame-1),"Expected defeat saved continuation diverged");++save_frames108;}expected108();require108(sniper_events108==exact,"Restored causal chain differs");compare_world89(final,"Expected defeat saved world differs");
 native_replay::open(replay.data(),replay.size());sniper_events108.clear();for(int f=0;f<174;++f){native_step();require108(sync89()==hashes[f],"Expected defeat replay diverged");++replay_frames108;}expected108();require108(sniper_events108==exact,"Replayed causal chain differs");compare_world89(final,"Expected defeat replay world differs");
 load108(map);for(int f=0;f<700;++f){advance108(0);auto* u=find89(UnitTypes::Terran_Ghost,0);require108(!g_ui->outcome&&u&&u->hp==fp8::integer(11)&&u->position==xy(952,6051),"Omitted-movement counterfactual changed");}require108(sniper_events108.empty(),"Stationary Ghost unexpectedly took damage");
 std::cout<<"RESULT {\"testedBuild\":"<<native_replay::ENGINE<<",\"passed\":true,\"diagnosticOnly\":true,\"timingProfile\":"<<timing108<<",\"solo\":true,\"expectedDefeatFrame\":174,\"omittedInputFrames\":700,\"saveContinuationFrames\":"<<save_frames108<<",\"replayFrames\":"<<replay_frames108<<",\"originalTerminalTrigger\":242,\"terminalNode\":"<<terminal_node108<<",\"fullPlaythrough\":false,\"checks\":"<<checks108<<"}\n";
}
#endif
int main(int argc,char** argv){try{require108(argc==6,"Usage: CORE MAP TIMING SOLO MODE");core89(argv[1]);timing108=std::stoul(argv[3]);solo108=std::stoi(argv[4])!=0;require108(timing108==1||timing108==2,"Expected Classic or Modern");
 const std::string mode=argv[5];if(mode=="safe")safe108(argv[2]);
#ifdef SNIPER108_OBSERVATION
 else if(mode=="diagnostic")diagnosis108(argv[2]);
#endif
 else throw std::runtime_error("Unsupported probe mode");close_game();return 0;}catch(const std::exception&e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
