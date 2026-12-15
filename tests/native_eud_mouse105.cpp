#define main mouse105_retained_main
#include "native_ums_integration89.cpp"
#undef main
static_assert(native_replay::ENGINE==105,"Mouse evidence requires ENGINE105");
static unsigned checks105=0,saveFrames105=0,replayFrames105=0;
static void need105(bool v,const char* why){++checks105;need89(v,why);}
template<class F>static void bad105(F f,const char* why){bool bad=false;try{f();}catch(const std::exception&){bad=true;}need105(bad,why);}
static void load105(const std::string& map,int viewer=0,unsigned timing=1,bool network=true){
 close_game();open_archive(3,map);int races[8]={1,1,1,1,1,1,1,1},controllers[8]={1,network?1:0,0,0,0,0,0,0};
 configured_init(640,480,viewer,races,controllers,0,true,false,network,nullptr,false,false,true,nullptr,nullptr,0,timing,24);
 need105(g_campaign&&g_ui->game_st.eud_enabled95,"No EUD pointer fixture");
}
static std::vector<uint8_t> pointer105(unsigned event,unsigned x,unsigned y){a_vector<uint8_t> out;bw_cmd cmd(out);cmd.eud_pointer105(event,{int(x),int(y)});return {out.begin(),out.end()};}
static void event105(int owner,unsigned event,unsigned x,unsigned y){auto bytes=pointer105(event,x,y);g_ui->apply_commands(owner,bytes.data(),bytes.size());}
static uint32_t read105(unsigned address,int owner=0){g_ui->st.eud95.owner=owner;uint32_t value=0;need105(g_campaign->eud95_readonly_dword(address,value),"Pointer memory not mapped");return value;}
static void turn105(const std::array<std::vector<uint8_t>,8>& commands={},std::vector<uint64_t>* hashes=nullptr){net_apply_all(commands);for(int i=0;i<4;i++){net_step();if(hashes)hashes->push_back(sync89());}}
static void raw105(const std::string& map){
 load105(map);g_campaign->eud95_initialize();
 for(int p=0;p<8;p++){g_ui->st.players[p].controller=player_t::controller_occupied;for(unsigned button=1;button<=5;button+=2){
  event105(p,7,0,0);event105(p,0,200+p,100+p);need105(read105(0x6cddc0,p)==1,"Move did not set pending bit");
  const unsigned bit=button==1?2:button==3?8:32;event105(p,button,639,479);need105(read105(0x6cddc0,p)==(bit|1),"Button did not preserve pending motion");need105(read105(0x6cddc4,p)==639&&read105(0x6cddc8,p)==479,"Pointer bounds changed");
  for(unsigned other=1;other<=5;other+=2)if(other!=button){event105(p,other,10,20);need105(read105(0x6cddc0,p)==(bit|1)&&read105(0x6cddc4,p)==639,"Competing button admitted");event105(p,other+1,10,20);need105(read105(0x6cddc0,p)==(bit|1)&&read105(0x6cddc8,p)==479,"Uncaptured release changed capture");}
  event105(p,button,638,478);need105(read105(0x6cddc0,p)==(bit|1)&&read105(0x6cddc4,p)==638,"Repeated/double press changed capture");
  eud_mouse105::pump(g_ui->st.eud_pointer105[p]);need105(read105(0x6cddc0,p)==bit,"Pump cleared held button");
  event105(p,button+1,25,30);need105(read105(0x6cddc0,p)==0&&read105(0x6cddc8,p)==30,"Matching release not applied");
 }}
 event105(0,3,320,200);event105(1,1,123,234);need105(read105(0x6cddc0,0)==8&&read105(0x6cddc0,1)==2,"Pointer owners share input");
 auto before=sync89();event105(1,0,321,201);need105(sync89()!=before,"Pointer state missing from simulation hash");
 state_base_copyable copy=g_ui->st;need105(copy.eud_pointer105[1].x==321&&copy.eud_pointer105[1].flags==3,"World copy lost pointer");
 // Legacy subtract-and-restore is the existing readonly shadow, not input mutation.
 g_ui->st.eud95.owner=0;g_campaign->eud95_write(0x6cddc0,0,~0u);need105(g_campaign->eud95_read(0x6cddc0)==0&&g_ui->st.eud_pointer105[0].flags==8,"Destructive read changed real capture");g_campaign->eud95_write(0x6cddc0,8,~0u);need105(g_campaign->eud95_read_shadow.empty(),"Readonly pointer shadow did not restore");
 for(auto addr:{0x6cddbcu,0x6cddccu}){uint32_t v=0;need105(!g_campaign->eud95_readonly_dword(addr,v),"Pointer adapter swallowed adjacent field");}
 const auto world=world_bytes89();std::array<std::vector<uint8_t>,8> invalid;
 for(auto cmd:{pointer105(8,0,0),pointer105(0,640,0),pointer105(0,0,480),std::vector<uint8_t>{5,0,213,0,1,0,2}}){invalid={};invalid[0]=cmd;bad105([&]{net_apply_all(invalid);},"Malformed pointer command accepted");compare_world89(world,"Malformed pointer record partially mutated world");}
 auto bytes=pointer105(3,100,200);bad105([&]{g_ui->read_action(-1,bytes.data()+2,bytes.size()-2);},"Negative pointer owner accepted");bad105([&]{g_ui->read_action(8,bytes.data()+2,bytes.size()-2);},"Owner8 pointer accepted");
 event105(0,0,333,222);g_ui->cmds.bare(16);auto out=g_ui->outgoing;g_ui->outgoing.clear();g_ui->apply_commands(0,out.data(),out.size());const auto frame=g_ui->st.current_frame;openbw_step();need105(g_ui->st.current_frame==frame&&read105(0x6cddc0,0)==8,"Paused input pump changed simulation or kept pending motion");
 event105(0,7,0,0);need105(read105(0x6cddc0,0)==0&&read105(0x6cddc4,0)==333,"Capture loss changed coordinates");
 event105(1,3,1,2);g_ui->clear_player_triggers(1);need105(read105(0x6cddc0,1)==0,"Settled player kept capture");
 load105(map);auto& state=g_ui->st;game_load_functions mutableRules(state);mutableRules.game_st.eud_enabled95=false;event105(0,3,320,200);need105(eud_mouse105::empty(state.eud_pointer105[0]),"Ordinary map mutated pointer");
 state.eud_pointer105[0].flags=8;bad105([&]{net_save();},"Ordinary map saved hidden pointer input");state.eud_pointer105[0]={};mutableRules.game_st.eud_enabled95=true;
 state.eud_pointer105[0].flags=10;bad105([&]{net_save();},"Multiple captured buttons saved");state.eud_pointer105[0]={};state.eud_pointer105[0].x=640;bad105([&]{net_save();},"Out-of-bounds pointer saved");
 std::cout<<"PASS pointer memory, all owners/buttons, exclusive capture, motion pump, readonly staging, inactive/ordinary isolation, invalid commands/save bounds\n";
}
static void authored105(const std::string& map){
 load105(map);std::array<std::vector<uint8_t>,8> cmd;cmd[0]=pointer105(3,320,200);cmd[1]=pointer105(1,123,234);turn105(cmd);for(int i=0;i<16;i++)turn105();
 need105(g_ui->st.current_minerals[0]==111&&g_ui->st.current_gas[0]==0,"Right capture/position did not drive authored resources");need105(g_ui->st.current_gas[1]==222&&g_ui->st.current_minerals[1]==0,"Left capture did not isolate authored owner");
 cmd={};cmd[0]=pointer105(4,320,200);cmd[1]=pointer105(2,123,234);turn105(cmd);need105(g_ui->st.eud_pointer105[0].flags==0&&g_ui->st.eud_pointer105[1].flags==0,"Real releases stuck");
 std::cout<<"PASS original CC0 map conditions observe real captured input and coordinates\n";
}
static std::array<std::vector<uint8_t>,8> scheduled105(int frame){
 std::array<std::vector<uint8_t>,8> cmds;for(int p=0;p<2;p++){
  if(frame%64==0)cmds[p]=pointer105(p?1:3,320,200);
  else if(frame%64==16)cmds[p]=pointer105(0,100+p*40+frame%300,80+frame%200);
  else if(frame%64==32)cmds[p]=pointer105(p?2:4,400,300);
  else if(frame%64==48)cmds[p]=pointer105(7,0,0);
 }return cmds;
}
static std::vector<uint64_t> playback105(const std::string& map,int viewer,unsigned timing){
 load105(map,viewer,timing);std::vector<uint64_t> hashes;std::vector<uint8_t> saved;constexpr int count=256;
 for(int frame=0;frame<count;frame+=4){turn105(scheduled105(frame),&hashes);if(frame==64)saved=net_save();}
 const auto final=world_bytes89(),recording=native_replay::save();need105(hashes.size()==count,"Pointer replay frame count differs");
 auto parsed=native_replay::parse(recording.data(),recording.size());need105(parsed.actions.size()>12&&parsed.actions[6]==213,"Recorded first pointer action missing");parsed.actions[7]=8;bad105([&]{native_replay::validate_actions(parsed);},"Malformed replay pointer event accepted");
 net_restore(saved);need105(g_ui->st.current_frame==68&&g_ui->st.eud_pointer105[0].flags==8,"Held-pointer checkpoint differs");
 for(int frame=68;frame<count;frame+=4){turn105(scheduled105(frame));saveFrames105+=4;}compare_world89(final,"Pointer checkpoint continuation differs");
 native_replay::open(recording.data(),recording.size());for(int f=0;f<count;f++){native_step();need105(sync89()==hashes[f],"Pointer replay exact frame hash differs");++replayFrames105;}compare_world89(final,"Pointer replay final world differs");
 const auto outgoing=g_ui->outgoing;command(44,3,320,200,0);need105(outgoing==g_ui->outgoing,"Replay UI emitted pointer event");
 return hashes;
}
static void projection105(const std::string& map){
 load105(map,0,1,false);g_ui->outgoing.clear();g_ui->screen_pos={800,700};g_campaign->eud95_camera_baseline_valid=false;
 command(44,3,320,200,1);auto bytes=g_ui->outgoing;need105(!bytes.empty(),"Pointer UI did not emit event");native_step();
 const auto camera=g_ui->st.eud_cameras95[0];need105(g_ui->st.eud_pointer105[0].x==std::min(639,800+320-camera.x)&&g_ui->st.eud_pointer105[0].y==std::min(479,700+200-camera.y),"Pointer world projection ignored pending camera");
 command(44,4,-100,9999,0);native_step();need105(g_ui->st.eud_pointer105[0].x==0&&g_ui->st.eud_pointer105[0].y==479&&!g_ui->st.eud_pointer105[0].flags,"Screen pointer did not clamp/release");
 std::cout<<"PASS actual native collector orders camera before projected pointer and isolates replay\n";
}
static int original105(const std::string& map,unsigned timing){
 close_game();open_archive(3,map);auto chk=read_asset(3,"staredit/scenario.chk");auto owners=owner_bytes89(chk,"OWNR"),side=owner_bytes89(chk,"SIDE");int races[8]{},controllers[8]{},viewer=-1;
 for(int p=0;p<8;p++){races[p]=side[p]<3?side[p]:1;if(owners[p]==6||owners[p]==2){controllers[p]=1;if(viewer<0)viewer=p;}else if(owners[p]==5||owners[p]==1)controllers[p]=2;}
 configured_init(640,480,viewer,races,controllers,2,true,false,true,nullptr,false,false,true,nullptr,nullptr,viewer,timing,24);
 try{for(int f=0;f<1200&&!g_ui->outcome;f+=4){std::array<std::vector<uint8_t>,8> cmds;if(f%128==64)cmds[viewer]=pointer105(3,320,200);else if(f%128==112)cmds[viewer]=pointer105(4,320,200);turn105(cmds);}}
 catch(const std::exception& e){
  try{const std::string message=e.what();const auto pos=message.find(" at 0x");const uint32_t address=pos==std::string::npos?0:uint32_t(std::stoul(message.substr(pos+4),nullptr,16));
    std::cout<<"FAULT address="<<std::hex<<address<<" cp="<<g_ui->st.eud95.cp<<" owner="<<g_ui->st.eud95.owner<<std::dec<<"\n";
    try{const auto old=g_campaign->eud95_read(address);std::cout<<"FAULT_WORD before="<<std::hex<<old<<std::dec<<"\n";}catch(const std::exception&){}
    const auto* node=g_campaign->eud95_blob(g_ui->st.eud95.current,2408);if(node)for(unsigned i=0;i<64;i++){const auto* a=node+328+i*32;
      const auto at=g_campaign->eud95_address(int(g_campaign->eud95_le(a+16)),unsigned(a[24]|unsigned(a[25])<<8),g_ui->st.eud95.owner);
      if(a[26]==45&&at==address)std::cout<<"FAULT_ACTION index="<<i<<" modifier="<<unsigned(a[27])<<" value="<<std::hex<<g_campaign->eud95_le(a+20)<<" mask="<<g_campaign->eud95_le(a)<<std::dec<<"\n";}
    if(address>=0x59cca8&&address<0x59cca8+1700*336){const auto index=(address-0x59cca8)/336,offset=(address-0x59cca8)%336;const auto* u=g_ui->st.units_container.try_get(index);std::cout<<"FAULT_UNIT index="<<index<<" offset="<<std::hex<<offset<<std::dec<<" order="<<(u&&u->order_type?int(u->order_type->id):-1)<<" orderState="<<(u?int(u->order_state):-1)<<" sprite="<<bool(u&&u->sprite)<<" type="<<(u&&u->unit_type?int(u->unit_type->id):-1)<<"\n";}
  }catch(const std::exception&){}
  std::cout<<"BOUNDARY {\"frame\":"<<g_ui->st.current_frame<<",\"timingProfile\":"<<timing<<",\"trigger\":"<<g_ui->st.eud95.current<<",\"message\":"<<json89(e.what())<<"}\n";return 3;}
 std::cout<<"PROBE {\"frames\":"<<g_ui->st.current_frame<<",\"outcome\":"<<g_ui->outcome<<",\"timingProfile\":"<<timing<<",\"fullPlaythrough\":false}\n";return 0;
}
int main(int argc,char**argv){try{
 std::cout.setf(std::ios::unitbuf);need105(argc>=3,"Usage mouse105 DATA FIXTURES [probe TIMING]");core89(argv[1]);if(argc>=4&&std::string(argv[3])=="probe")return original105(argv[2],argc>=5?std::stoul(argv[4]):2);
 const std::string dir=argv[2],inert=dir+"/eud105-mouse-inert.scx",authored=dir+"/eud105-mouse-authored.scx";
 raw105(inert);authored105(authored);projection105(inert);for(unsigned timing:{1u,2u}){auto a=playback105(authored,0,timing),b=playback105(authored,1,timing);need105(a==b,"Pointer viewpoint altered shared state");}
 std::cout<<"RESULT {\"engineVersion\":105,\"checks\":"<<checks105<<",\"savedFrames\":"<<saveFrames105<<",\"replayFrames\":"<<replayFrames105<<",\"passed\":true}\n";
}catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<"\n";return 1;}}
