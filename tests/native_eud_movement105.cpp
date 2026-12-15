// Raw DAT storage, actual native consumers, authored capture, saved and replayed movement.
#define main movement105_retained_integration_main
#include "native_ums_integration89.cpp"
#undef main
static unsigned checks105=0,savedFrames105=0,replayFrames105=0;
static void need105(bool yes,const char* why){++checks105;need89(yes,why);}
template<class F> static void reject105(F f,const char* why){bool no=false;try{f();}catch(const std::exception&){no=true;}need105(no,why);}
static void load105(const std::string& path,int viewer=0,unsigned timing=1){
 close_game();open_archive(3,path);int races[8]={1,1,1,1,1,1,1,1},controllers[8]={1,1,0,0,0,0,0,0};
 configured_init(640,480,viewer,races,controllers,0,true,false,true,nullptr,false,false,true,nullptr,nullptr,0,timing,24);
 need105(g_campaign&&g_ui->game_st.eud_enabled95,"Movement fixture did not enable EUD");
}
static void turn105(std::vector<uint64_t>* hashes=nullptr){std::array<std::vector<uint8_t>,8> cmds;net_apply_all(cmds);for(int i=0;i<4;i++){net_step();if(hashes)hashes->push_back(sync89());}}
static void raw105(const std::string& map){
 load105(map);g_campaign->eud95_initialize();auto& c=*g_campaign;
 for(unsigned id=0;id<209;id++){
  const auto at=0x6c9858u+id,word=at&~3u,shift=(at&3u)*8;const auto initial=c.eud95_read(word);
  for(unsigned value=0;value<256;value++){
   c.eud95_write_bytes(at,value,1);need105(c.eud95_read_bytes(at,1)==value,"Raw movement byte was normalized or rejected");
   need105(c.game_st.flingy_types.vec[id].movement_type==int(value),"Raw byte did not reach native DAT");
   need105((c.eud95_read(word)&~(255u<<shift))==(initial&~(255u<<shift)),"Movement byte write changed its neighbor");
  }
  c.eud95_write(word,initial);
 }
 c.eud95_write(0x6c9884,0x02020100);c.eud95_write(0x6c9884,c.eud95_read(0x6c9884)-0x200);
 need105(c.eud95_read(0x6c9884)==0x0201ff00,"Original Bounce subtraction lost its borrow");
 auto saved=net_save();c.eud95_write(0x6c9884,0x02020100);net_restore(saved);
 need105(g_campaign->game_st.flingy_types.vec[45].movement_type==255,"Raw movement overlay did not survive save restore");
 g_campaign->eud95_write(0x6c9884,g_campaign->eud95_read(0x6c9884)+0x200);need105(g_campaign->eud95_read(0x6c9884)==0x02020100,"Raw subtraction did not restore");
 uint32_t ignored=0;need105(!g_campaign->eud95_read_dword(0x6c992c,ignored),"Movement support swallowed inter-table gap");
 need105(!g_campaign->eud95_write_dword(0x6c9928,0x100),"Movement support made alignment padding writable");
 std::cout<<"PASS all209 movement bytes/all256 values, packed neighbors, original subtract/restore and raw saved overlay\n";
}
static void consumers105(const std::string& map){
 load105(map);auto& c=*g_campaign;c.eud95_initialize();
 const auto* base=c.get_flingy_type(FlingyTypes(0));
 for(unsigned raw=0;raw<256;raw++)for(bool atTarget:{false,true}){
  sprite_t sprite{};sprite.position=xy(512,512);flingy_t f{};f.sprite=&sprite;f.flingy_type=base;f.flingy_movement_type=int(raw);f.position=xy(512,512);f.exact_position=c.to_xy_fp8(f.position);
  f.move_target.pos=f.next_movement_waypoint=atTarget?f.position:xy(768,512);f.flingy_top_speed=fp8::integer(8);f.flingy_acceleration=fp8::integer(1);f.flingy_turn_rate=8_fp8;
  f.next_speed=fp8::from_raw(atTarget?128:256);f.current_velocity_direction=f.desired_velocity_direction=f.heading=0_dir;
  c.update_current_speed_towards_waypoint(&f);
  const int expected=atTarget?(raw<=2?0:384):(raw==2?256:512);
  if(f.current_speed.raw_value!=expected)std::cerr<<"BRANCH raw="<<raw<<" target="<<atTarget<<" actual="<<f.current_speed.raw_value<<" expected="<<expected<<"\n";need105(f.current_speed.raw_value==expected,"Movement control branch differs from retail 0/1/2/default dispatch");
 }
 auto* marine=find89(UnitTypes::Terran_Marine,0);need105(marine!=nullptr,"No Marine for live DAT refresh");
 auto& g=const_cast<game_state&>(c.game_st);const unsigned id=unsigned(marine->unit_type->flingy->id);auto& type=g.flingy_types.vec[id];
 const auto original=type;type.top_speed=7_fp8;type.acceleration=2_fp8;type.turn_rate=16_fp8;
 for(unsigned dat=0;dat<256;dat++)for(int cached:{0,1,3,128,255}){
  type.movement_type=int(dat);marine->flingy_movement_type=cached;marine->flingy_top_speed=3_fp8;marine->flingy_acceleration=1_fp8;marine->flingy_turn_rate=8_fp8;
  c.update_unit_speed(marine);
  need105(marine->flingy_top_speed==(dat<=1?7_fp8:3_fp8),"Speed refresh selected cached byte instead of current DAT");
  need105(marine->flingy_acceleration==(dat<=1?2_fp8:1_fp8)&&marine->flingy_turn_rate==(dat<=1?16_fp8:8_fp8),"Non0/1 DAT refresh changed dormant cached movement");
 }
 marine->flingy_movement_type=2;
 for(int dat:{0,1,2,3,255}){type.movement_type=dat;marine->flingy_top_speed=99_fp8;c.update_unit_speed(marine);need105(dat<=1?marine->flingy_top_speed==7_fp8:marine->flingy_top_speed!=99_fp8,"Cached iscript mode did not use proper DAT-selected refresh path");}
 // Changing units.dat's Flingy reference changes the refresh source without
 // rewriting the live object's captured Flingy pointer/movement mode.
 const auto* cached=marine->flingy_type;auto& unitType=g.unit_types.vec[unsigned(UnitTypes::Terran_Marine)];auto ref=unitType.flingy;
 auto& other=g.flingy_types.vec[id==0?1:0];auto savedOther=other;other.movement_type=0;other.top_speed=9_fp8;other.acceleration=3_fp8;other.turn_rate=32_fp8;unitType.flingy=&other;
 c.update_unit_speed(marine);need105(marine->flingy_top_speed==9_fp8&&marine->flingy_acceleration==3_fp8&&marine->flingy_turn_rate==32_fp8&&marine->flingy_type==cached,"Speed refresh ignored live units.dat Flingy selection or rewrote captured pointer");
 unitType.flingy=ref;other=savedOther;type=original;
 std::cout<<"PASS raw movement default branch and current-DAT/cached-byte speed refresh, including changed units.dat Flingy reference\n";
}
static std::vector<uint64_t> authored105(const std::string& map,int viewer,unsigned timing){
 load105(map,viewer,timing);std::vector<uint64_t> hashes;turn105(&hashes);
 need105(g_campaign->deaths[0][127]==105&&g_campaign->game_st.flingy_types.vec[45].movement_type==1,"Authored packed borrow/restore trigger did not complete");
 std::vector<unit_id> ids;std::vector<xy> from;std::set<int> captures;
 for(auto* u:ptr(g_ui->st.player_units[0]))if(u->position.y>=600&&g_ui->unit_is(u,UnitTypes::Terran_Marine)){
  ids.push_back(g_ui->get_unit_id(u));from.push_back(u->position);captures.insert(u->flingy_movement_type);
 }
 need105(ids.size()==6&&captures==std::set<int>({0,1,2,3,128,255}),"Authored creation did not capture all six raw movement values");
 auto saved=net_save();
 for(unsigned frame=4;frame<160;frame+=4){
  std::array<std::vector<uint8_t>,8> commands;
  if(frame==4){a_vector<uint8_t> bytes;bw_cmd cmd(bytes);for(size_t i=0;i<ids.size();i++){uint32_t id=ids[i].raw_value;cmd.select(&id,1);cmd.order(Orders::Move,from[i]+xy(0,256),0,false);}commands[0].assign(bytes.begin(),bytes.end());}
  net_apply_all(commands);for(int i=0;i<4;i++){net_step();hashes.push_back(sync89());}
 }
 for(size_t i=0;i<ids.size();i++){auto* u=g_ui->get_unit(ids[i]);if(!u||u->position==from[i])std::cerr<<"MOTION mode="<<(u?u->flingy_movement_type:-1)<<" index="<<i<<" from="<<from[i].x<<","<<from[i].y<<" top="<<(u?u->flingy_top_speed.raw_value:-1)<<"\n";need105(u&&u->position!=from[i],"Authored raw movement unit did not move under ordinary Move order");}
 auto exact=world_bytes89(),replay=native_replay::save();net_restore(saved);
 for(unsigned frame=4;frame<160;frame+=4){
  std::array<std::vector<uint8_t>,8> commands;
  if(frame==4){a_vector<uint8_t> bytes;bw_cmd cmd(bytes);for(size_t i=0;i<ids.size();i++){uint32_t id=ids[i].raw_value;cmd.select(&id,1);cmd.order(Orders::Move,from[i]+xy(0,256),0,false);}commands[0].assign(bytes.begin(),bytes.end());}
  net_apply_all(commands);for(int i=0;i<4;i++){net_step();need105(sync89()==hashes[frame+i],"Raw movement save continuation diverged");++savedFrames105;}
 }
 compare_world89(exact,"Raw movement final save world differs");native_replay::open(replay.data(),replay.size());
 for(unsigned frame=0;frame<160;frame++){native_step();need105(sync89()==hashes[frame],"Raw movement replay hash differs");++replayFrames105;}
 compare_world89(exact,"Raw movement final replay world differs");return hashes;
}
static void standalone105(const std::string& map){
 load105(map);auto& c=*g_campaign;c.eud95_initialize();const auto id=c.get_unit_type(UnitTypes::Terran_Wraith)->flingy->id;const unsigned at=0x6c9858u+unsigned(id);
 c.eud95_write_bytes(at,255,1);auto* f=c.create_independent_flingy100(id,xy(512,512));need105(f&&f->flingy_movement_type==255,"Standalone creation normalized raw movement byte");
 auto saved=net_save();const auto hash=sync89();f->flingy_movement_type=254;need105(sync89()!=hash,"Standalone captured mode missing from hash");net_restore(saved);
 need105(g_ui->st.independent_flingy100.flingy_movement_type==255,"Standalone raw mode lost on restore");
 auto before=world_bytes89();std::vector<uint64_t> hashes;for(int i=0;i<20;i++)turn105(&hashes);auto exact=world_bytes89();net_restore(saved);
 for(int i=0;i<20;i++)for(int j=0;j<4;j++){if(!j){std::array<std::vector<uint8_t>,8> cmd;net_apply_all(cmd);}net_step();need105(sync89()==hashes[i*4+j],"Standalone raw movement save continuation differs");++savedFrames105;}
 compare_world89(exact,"Standalone raw movement final world differs");
 std::cout<<"PASS raw standalone creation, saved slot, movement and synchronization\n";
}
static int original105(const std::string& map,unsigned timing){
 close_game();open_archive(3,map);auto chk=read_asset(3,"staredit/scenario.chk");auto owners=owner_bytes89(chk,"OWNR"),side=owner_bytes89(chk,"SIDE");int races[8]{},controllers[8]{},viewer=-1;
 for(int p=0;p<8;p++){races[p]=side[p]<3?side[p]:1;if(owners[p]==6||owners[p]==2){controllers[p]=1;if(viewer<0)viewer=p;}else if(owners[p]==5||owners[p]==1)controllers[p]=2;}
 need105(viewer>=0,"Original map lacks human slot");configured_init(640,480,viewer,races,controllers,2,true,false,true,nullptr,false,false,true,nullptr,nullptr,viewer,timing,24);
 try{for(unsigned turn=0;turn<60&&!g_ui->outcome;++turn)turn105();}
 catch(const std::exception& ex){
  for(const auto& entry:g_campaign->eud95_read_shadow)std::cout<<"SHADOW address="<<std::hex<<entry.first<<" original="<<entry.second.first<<" next="<<entry.second.second<<std::dec<<"\n";
  const std::string message=ex.what();const auto faultAt=message.find(" at 0x");
  if(faultAt!=std::string::npos){const uint32_t address=uint32_t(std::stoul(message.substr(faultAt+4),nullptr,16));try{const uint32_t old=g_campaign->eud95_read(address);std::cout<<"FAULT_WORD address="<<std::hex<<address<<" before="<<old<<std::dec<<"\n";
   if(const auto* node=g_campaign->eud95_blob(g_ui->st.eud95.current,2408))for(unsigned index=0;index<64;++index){const auto* action=node+328+index*32;const uint32_t owner=g_campaign->eud95_le(action+16),amount=g_campaign->eud95_le(action+20),unit=action[24]|uint32_t(action[25])<<8,at=0x58a364u+owner*4+unit*48;
    if(action[26]==45&&at==address){const unsigned op=action[27];const uint32_t next=op==7?amount:op==8?old+amount:old>amount?old-amount:0;std::cout<<"FAULT_ACTION index="<<index<<" op="<<op<<" amount="<<std::hex<<amount<<" candidate="<<next<<std::dec<<"\n";}
   }
  }catch(const std::exception&) {}}
  std::cout<<"BOUNDARY {\"frame\":"<<g_ui->st.current_frame<<",\"timingProfile\":"<<timing<<",\"trigger\":"<<g_ui->st.eud95.current<<",\"pauseTableWritten\":"<<(g_ui->st.eud95.pause_remaining104!=eud_pause104::defaults?"true":"false")<<",\"message\":"<<json89(ex.what())<<"}\n";return 3;}
 std::cout<<"PROBE {\"frames\":"<<g_ui->st.current_frame<<",\"pauseTableWritten\":"<<(g_ui->st.eud95.pause_remaining104!=eud_pause104::defaults?"true":"false")<<",\"fullPlaythrough\":false}\n";return 0;
}
int main(int argc,char** argv){try{
 std::cout.setf(std::ios::unitbuf);need105(argc>=3,"Usage: native-eud-movement105 DATA FIXTURES [probe TIMING]");core89(argv[1]);if(argc>=4&&std::string(argv[3])=="probe")return original105(argv[2],argc>=5?std::stoul(argv[4]):1);const std::string path=argv[2],inert=path+"/eud105-movement-inert.scx",authored=path+"/eud105-movement-authored.scx";
 raw105(inert);consumers105(inert);standalone105(inert);
 for(unsigned timing:{1u,2u}){auto a=authored105(authored,0,timing),b=authored105(authored,1,timing);need105(a==b,"Viewpoint changed raw authored movement");}
 std::cout<<"RESULT {\"engineVersion\":"<<native_replay::ENGINE<<",\"checks\":"<<checks105<<",\"savedFrames\":"<<savedFrames105<<",\"replayFrames\":"<<replayFrames105<<",\"passed\":true}\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<"\n";return 1;}}
