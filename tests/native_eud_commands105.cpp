#define main command105_retained_main
#include "native_ums_integration89.cpp"
#undef main
static_assert(native_replay::ENGINE==105,"Command-buffer evidence requires ENGINE105");
static unsigned checks105=0,saveFrames105=0,replayFrames105=0;
static void need105(bool value,const char* why){++checks105;need89(value,why);}
template<class F>static void bad105(F f,const char* why){bool rejected=false;try{f();}catch(const std::exception&){rejected=true;}need105(rejected,why);}
static void load105(const std::string& map,int viewer=0,unsigned timing=1,bool network=true){
 close_game();open_archive(3,map);int races[8]={1,1,1,1,1,1,1,1},controllers[8]={1,network?1:0,0,0,0,0,0,0};
 configured_init(640,480,viewer,races,controllers,0,true,false,network,nullptr,false,false,true,nullptr,nullptr,0,timing,24);
 need105(g_campaign&&g_ui->game_st.eud_enabled95,"Missing EUD command fixture");
}
static unit_t* unit105(int owner){auto* u=find89(owner?UnitTypes::Terran_SCV:UnitTypes::Terran_Ghost,owner);need105(u!=nullptr,"Missing command fixture unit");return u;}
static unsigned classic105(unit_t* u){return classic_unit_id(u->index+1,u->unit_id_generation%32).raw_value;}
static void word105(std::vector<uint8_t>& out,unsigned word){out.push_back(word);out.push_back(word>>8);}
static std::vector<uint8_t> select105(unsigned id,unsigned op=9){std::vector<uint8_t> p{uint8_t(op),1};word105(p,id);return p;}
static std::vector<uint8_t> move105(unsigned id,int x=768,int y=768,bool def=false){auto p=select105(id);p.push_back(def?20:21);word105(p,x);word105(p,y);word105(p,0);word105(p,228);if(!def)p.push_back(6);p.push_back(0);return p;}
static void stage105(int owner,const std::vector<uint8_t>& p){auto& q=g_ui->st.eud_command_buffers105[owner];need105(p.size()<=q.bytes.size(),"Test packet overflow");std::copy(p.begin(),p.end(),q.bytes.begin());q.used=p.size();}
static void dispatch105(){g_campaign->eud105_dispatch_command_buffers105();}
static std::vector<uint8_t> pointer105(unsigned event){a_vector<uint8_t> out;bw_cmd cmd(out);cmd.eud_pointer105(event,{320,200});return {out.begin(),out.end()};}
static std::vector<uint8_t> bare105(unsigned op){a_vector<uint8_t> out;bw_cmd cmd(out);cmd.bare(op);return {out.begin(),out.end()};}
static void apply105(int owner,const std::vector<uint8_t>& bytes){g_ui->apply_commands(owner,bytes.data(),bytes.size());}
static void turn105(const std::array<std::vector<uint8_t>,8>& commands={},std::vector<uint64_t>* hashes=nullptr){net_apply_all(commands);for(int i=0;i<4;i++){net_step();if(hashes)hashes->push_back(sync89());}}
static void parser105(){
 using namespace eud_commands105;command_buffer q;decoded d;
 for(unsigned op:{9u,10u,11u})for(unsigned count=0;count<=13;count++){
  q={};q.bytes[0]=op;q.bytes[1]=count;q.used=2+count*2;need105(decode(q,d)==(count<=12),"Selection count grammar differs");
  if(count){--q.used;need105(!decode(q,d),"Truncated selection accepted");}
 }
 for(unsigned i=0;i<512;i+=2){q.bytes[i]=43;q.bytes[i+1]=255;}q.used=512;need105(decode(q,d)&&d.records.size()==256,"Full advertised provider buffer rejected");q.used=511;need105(!decode(q,d),"Truncated full buffer accepted");q.used=513;need105(!decode(q,d),"Oversized length accepted");
 for(unsigned op=0;op<256;op++)if(op!=9&&op!=10&&op!=11&&op!=17&&op!=19&&op!=20&&op!=21&&op!=26&&op!=43){q={};q.bytes[0]=op;q.used=1;need105(!decode(q,d),"Unlisted command accepted");}
 q.bytes.fill(17);q.used=512;need105(decode(q,d)&&d.records.size()==512,"Full single-byte Resume stream rejected");
 std::cout<<"PASS bounded classic grammar and actual 512-byte provider capacity\n";
}
static void storage105(const std::string& map){
 load105(map);auto& c=*g_campaign;auto& st=g_ui->st;
 for(int p=0;p<8;p++){st.players[p].controller=player_t::controller_occupied;st.eud95.owner=p;
  uint32_t cap=0;need105(c.eud95_readonly_dword(0x57f0d8,cap)&&cap==512,"Advertised capacity differs from storage");
  for(unsigned offset=0;offset<512;offset+=4){const uint32_t value=0x10203040u+offset+unsigned(p)*0x1010101u;need105(c.eud105_write_command_buffer105(0x654880+offset,value,~0u),"Buffer write refused");uint32_t got=0;need105(c.eud105_read_command_buffer105(0x654880+offset,got)&&got==value,"Buffer owner or exact bytes differ");}
  need105(c.eud105_write_command_buffer105(0x654880,0xaabbccddu,0x00ff00ffu),"Masked buffer write refused");uint32_t got=0;c.eud105_read_command_buffer105(0x654880,got);need105(got==((0x10203040u+unsigned(p)*0x1010101u)&0xff00ff00u|0x00bb00ddu),"Masked write clobbered adjacent byte");
  need105(c.eud105_write_command_buffer105(0x654aa0,512,~0u),"Exact capacity publish refused");need105(!c.eud105_write_command_buffer105(0x654aa0,513,~0u)&&st.eud_command_buffers105[p].used==512,"Overcapacity publication mutated count");
  need105(!c.eud105_write_command_buffer105(0x654aa0,0x10000,~0u),"DWORD count truncated to16 bits");st.eud_command_buffers105[p].used=0;
 }
 for(unsigned address:{0x65487cu,0x654a80u,0x654a9cu,0x654aa4u}){uint32_t value=0;need105(!c.eud105_read_command_buffer105(address,value),"Adjacent buffer memory was claimed");}
 const auto hash=sync89();st.eud_command_buffers105[7].bytes[511]^=1;need105(sync89()!=hash,"Stale backing byte omitted from hash");st.eud_command_buffers105[7].bytes[511]^=1;
 const auto world=world_bytes89();auto saved=net_save();net_restore(saved);compare_world89(world,"Retained bytes changed during checkpoint");
 st.eud95.owner=7;st.players[7].controller=player_t::controller_computer;need105(!c.eud105_write_command_buffer105(0x654aa0,1,~0u),"Computer published player commands");
 st.players[7].controller=player_t::controller_occupied;st.players[7].victory_state=1;need105(!c.eud105_write_command_buffer105(0x654aa0,1,~0u),"Settled owner published commands");st.players[7].victory_state=0;
 st.eud_command_buffers105[7].used=513;bad105([&]{net_save();},"Oversized buffer saved");st.eud_command_buffers105[7].used=0;
 // Incomplete bytes can be saved between network boundaries; dispatch is the validation boundary.
 stage105(0,{21});auto intermediate=net_save();st.eud_command_buffers105[0]={};net_restore(intermediate);need105(st.eud_command_buffers105[0].used==1,"Bounded intermediate staging state lost");bad105(dispatch105,"Incomplete restored packet executed");st.eud_command_buffers105[0]={};
 stage105(0,{9,0});g_ui->clear_player_triggers(0);need105(st.eud_command_buffers105[0].used==0&&st.eud_command_buffers105[0].bytes[0]==9,"Settled buffer retained pending command or erased backing bytes");
 load105(map);game_load_functions rules(g_ui->st);rules.game_st.eud_enabled95=false;stage105(0,{9,0});dispatch105();need105(g_ui->st.eud_command_buffers105[0].used==2,"Ordinary map consumed hidden command storage");bad105([&]{net_save();},"Ordinary map saved hidden command bytes");
 std::cout<<"PASS per-owner memory, masked writes, full DWORD count, stale-byte hash, structural save validation and settlement\n";
}
static void native105(const std::string& map){
 load105(map);auto* u=unit105(0);const auto id=classic105(u);need105(id==0x801&&classic105(unit105(1))==0xea4,"Fixture classic unit generations differ");
 const auto start=u->position;stage105(0,move105(id));const auto bytes=g_ui->st.eud_command_buffers105[0].bytes;dispatch105();
 need105(g_ui->current_action_state.selection[0].size()==1&&g_ui->current_action_state.selection[0][0]==u,"Native classic select failed");need105(u->order_type->id==Orders::Move&&u->order_target.pos==xy(768,768),"Native authored Move did not set actual order target");need105(!g_ui->st.eud_command_buffers105[0].used&&g_ui->st.eud_command_buffers105[0].bytes==bytes,"Flush erased stale bytes or kept used count");
 for(int i=0;i<32;i++)turn105();need105(u->position!=start,"Native authored Move did not cause displacement");
 // Selection and groups are future command state even after the queue backing is zero.
 g_ui->st.eud_command_buffers105={};const auto selected=sync89();stage105(0,{9,0});dispatch105();g_ui->st.eud_command_buffers105={};const auto empty=sync89();need105(selected!=empty,"Canonical selection missing from checksum");
 stage105(0,select105(id,10));dispatch105();stage105(0,{19,0,3});dispatch105();need105(g_ui->current_action_state.control_groups[0][3].size()==1,"Native control group set failed");g_ui->st.eud_command_buffers105={};const auto grouped=sync89();auto group=g_ui->current_action_state.control_groups[0][3];g_ui->current_action_state.control_groups[0][3].clear();need105(sync89()!=grouped,"Canonical group missing from checksum");g_ui->current_action_state.control_groups[0][3]=group;
 auto stale=group[0];stale.raw_value^=1u<<unit_id::index_bits;g_ui->current_action_state.control_groups[0][3][0]=stale;need105(sync89()!=grouped,"Generation-bearing stale group ID missing from checksum");g_ui->current_action_state.control_groups[0][3]=group;
 stage105(0,select105(id,11));dispatch105();need105(g_ui->current_action_state.selection[0].empty(),"Native deselect failed");stage105(0,{19,1,3});dispatch105();need105(g_ui->current_action_state.selection[0].size()==1,"Native group recall failed");stage105(0,{19,2,3});dispatch105();need105(g_ui->current_action_state.control_groups[0][3].size()==1,"Native group add duplicated selection");
 stage105(0,{43,255});dispatch105();need105(u->order_type->id==Orders::HoldPosition||!u->order_queue.empty(),"Native Hold queued flag refused");stage105(0,{26,0});dispatch105();stage105(0,move105(id,800,800,true));dispatch105();need105(u->order_target.pos==xy(800,800),"Native default order did not target position");
 stage105(0,select105(0xffff));dispatch105();need105(g_ui->current_action_state.selection[0].empty(),"Stale classic ID selected an unrelated unit");
 const auto beforeViewer=sync89();g_ui->my_player=1;g_ui->current_selection_clear();need105(sync89()==beforeViewer,"View-local selection changed canonical checksum");
 std::cout<<"PASS real Select/ShiftSelect/Deselect/Group/Default/Move/Stop/Hold consumers, movement and future-command hashes\n";
}
static void invalid105(const std::string& map){
 load105(map);const auto id=classic105(unit105(0));std::vector<std::vector<uint8_t>> bads={{9},{9,13},{19,3,0},{19,0,10},{16},{5},{200},{213},{21},{43}};
 auto badType=move105(id);badType[11]=229;bads.push_back(badType);auto badOrder=move105(id);badOrder[13]=189;bads.push_back(badOrder);
 for(const auto& malformed:bads){stage105(0,move105(id));stage105(1,malformed);auto before=world_bytes89();bad105(dispatch105,"Malformed later owner executed");compare_world89(before,"Malformed later owner partially mutated earlier owner");}
 g_ui->st.eud_command_buffers105={};stage105(0,move105(id));stage105(1,{9,0});g_ui->st.players[1].controller=player_t::controller_computer;const auto selection=g_ui->current_action_state.selection[0];bad105(dispatch105,"Inactive later owner executed");need105(std::equal(selection.begin(),selection.end(),g_ui->current_action_state.selection[0].begin(),g_ui->current_action_state.selection[0].end())&&g_ui->st.eud_command_buffers105[0].used==15,"Inactive later owner mutated earlier owner");g_ui->st.players[1].controller=player_t::controller_occupied;
 g_ui->st.eud_command_buffers105={};auto& q=g_ui->st.eud_command_buffers105[0];for(unsigned i=0;i<512;i+=2){q.bytes[i]=43;q.bytes[i+1]=0;}q.used=512;dispatch105();need105(!q.used&&q.bytes[510]==43,"Full command batch failed native dispatch");
 const auto budget=g_ui->st.eud95.pause_remaining104;q.bytes.fill(17);q.used=512;dispatch105();need105(!q.used&&!g_ui->st.eud95.game_paused104&&g_ui->st.eud95.pause_remaining104==budget,"Native Resume batch changed pause budget or remained pending");
 std::cout<<"PASS all-owner atomic validation, invalid enums and unsupported client/provider/host operations\n";
}
static std::array<std::vector<uint8_t>,8> scheduled105(int frame){std::array<std::vector<uint8_t>,8> commands;if(frame==4)commands[0]=commands[1]=pointer105(3);if(frame==16)commands[0]=commands[1]=pointer105(4);return commands;}
static std::vector<uint64_t> authored105(const std::string& map,int viewer,unsigned timing,bool network,bool resume=false){
 load105(map,viewer,timing,network);std::vector<uint64_t> hashes;std::vector<uint8_t> checkpoint,turnSave;constexpr int frames=128;const unsigned packetSize=resume?18:15;const xy starts[2]={unit105(0)->position,network?unit105(1)->position:xy{}};
 for(int frame=0;frame<frames;frame++){
  if(network){if(frame%4==0)net_apply_all(scheduled105(frame));net_step();}else{apply105(0,scheduled105(frame)[0]);openbw_step();}
  hashes.push_back(sync89());
  if(frame==4){need105(g_ui->st.eud_command_buffers105[0].used==packetSize&&(!network||g_ui->st.eud_command_buffers105[1].used==packetSize),"Map pointer trigger did not publish both authored packets");need105(g_ui->current_action_state.selection[0].empty(),"Authored packet executed in publishing trigger pass");native_save::HostState host;checkpoint=native_save::save(*g_ui,g_campaign,host);}
  if(frame==7&&network){need105(g_ui->st.eud_command_buffers105[0].used==packetSize,"Network packet flushed before next turn");turnSave=net_save();}
  if(frame==(network?8:5)){need105(g_ui->current_action_state.selection[0].size()==1&&(!network||g_ui->current_action_state.selection[1].size()==1),"Authored selection did not execute at mode boundary");need105(unit105(0)->order_target.pos==xy(768,768)&&(!network||unit105(1)->order_target.pos==xy(1024,768)),"Authored unit targets differ");}
 }
 need105(unit105(0)->position!=starts[0]&&(!network||unit105(1)->position!=starts[1]),"Authored pointer did not move both units");const auto final=world_bytes89(),recording=native_replay::save();
 native_save::restore(*g_ui,g_campaign,checkpoint);need105(g_ui->st.current_frame==5&&g_ui->st.eud_command_buffers105[0].used==packetSize,"Arbitrary-frame pending checkpoint lost queue");if(network)net_remaining=3;
 for(int frame=5;frame<frames;frame++){if(network){if(frame%4==0)net_apply_all(scheduled105(frame));net_step();}else{apply105(0,scheduled105(frame)[0]);openbw_step();}++saveFrames105;}compare_world89(final,"Pending staged checkpoint continuation differs");
 if(network){net_restore(turnSave);for(int frame=8;frame<frames;frame+=4){turn105(scheduled105(frame));saveFrames105+=4;}compare_world89(final,"Pending turn checkpoint continuation differs");}
 auto parsed=native_replay::parse(recording.data(),recording.size());unsigned actions=0;for(size_t at=0;at<parsed.actions.size();){data_loading::data_reader_le r(parsed.actions.data()+at,parsed.actions.data()+parsed.actions.size());r.get<int32_t>();unsigned n=r.get<uint8_t>();need105(n%7==0,"Unexpected recorded derived command block");for(unsigned used=0;used<n;used+=7){r.get<uint8_t>();need105(r.get<uint8_t>()==213,"Derived Select/Order was replay-recorded");for(unsigned b=0;b<5;b++)r.get<uint8_t>();++actions;}at+=5+n;}need105(actions==(network?4u:2u),"Pointer-only recording action count differs");
 native_replay::open(recording.data(),recording.size());for(int frame=0;frame<frames;frame++){native_step();need105(sync89()==hashes[frame],"Authored command replay exact frame differs");++replayFrames105;}compare_world89(final,"Authored command replay final world differs");return hashes;
}
static void pause105(const std::string& map,bool resume=false){
 const unsigned packetSize=resume?18:15;
 load105(map);std::vector<uint64_t> hashes;turn105(scheduled105(0),&hashes);turn105(scheduled105(4),&hashes);need105(g_ui->st.eud_command_buffers105[0].used==packetSize,"Pause test lacks pending map batch");
 std::array<std::vector<uint8_t>,8> commands;commands[0]=bare105(16);turn105(commands);const auto held=world_bytes89();for(int i=0;i<3;i++)turn105();compare_world89(held,"Paused provider turns changed pending authored commands");need105(g_ui->st.current_frame==8,"Paused transport advanced world");
 a_vector<uint8_t> selection;bw_cmd cmd(selection);cmd.select(static_cast<const uint16_t*>(nullptr),0);commands={};commands[0].assign(selection.begin(),selection.end());turn105(commands);need105(g_ui->current_action_state.selection[0].empty()&&g_ui->st.eud_command_buffers105[0].used==packetSize,"Paused external selection flushed authored batch");
 commands={};commands[0]=bare105(17);turn105(commands,&hashes);need105(g_ui->current_action_state.selection[0].size()==1&&!g_ui->st.eud_command_buffers105[0].used,"Resume did not flush authored selection after external commands");for(int frame=12;frame<64;frame+=4)turn105(scheduled105(frame),&hashes);
 const auto final=world_bytes89(),recording=native_replay::save();native_replay::open(recording.data(),recording.size());for(size_t frame=0;frame<hashes.size();frame++){native_step();need105(sync89()==hashes[frame],"Pause/resume command order differs in replay");++replayFrames105;}compare_world89(final,"Paused authored batch replay world differs");
 std::cout<<"PASS pending authored queue across repeated paused turns, same-frame external selection/resume, exact replay ordering\n";
}
int main(int argc,char** argv){try{std::cout.setf(std::ios::unitbuf);need105(argc==3,"Usage commands105 DATA FIXTURES");core89(argv[1]);std::string dir=argv[2],inert=dir+"/eud105-commands-inert.scx",authored=dir+"/eud105-commands-authored.scx";parser105();storage105(inert);native105(inert);invalid105(inert);for(unsigned timing:{1u,2u})for(bool network:{true,false}){auto a=authored105(authored,0,timing,network);if(network){auto b=authored105(authored,1,timing,network);need105(a==b,"Viewer changed authored owner command stream");}}pause105(authored);const auto resumeMap=dir+"/eud105-commands-resume.scx";for(unsigned timing:{1u,2u}){auto a=authored105(resumeMap,0,timing,true,true),b=authored105(resumeMap,1,timing,true,true);need105(a==b,"Resume bytes changed viewer-dependent command behavior");authored105(resumeMap,0,timing,false,true);}pause105(resumeMap,true);std::cout<<"RESULT {\"engineVersion\":105,\"checks\":"<<checks105<<",\"savedFrames\":"<<saveFrames105<<",\"replayFrames\":"<<replayFrames105<<",\"passed\":true}\n";}catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<"\n";return 1;}}
