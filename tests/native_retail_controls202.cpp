#include "../native/runtime.cpp"
#include <iostream>
using namespace retail_lan200;
static void check(bool condition,const char* name){if(!condition)throw std::runtime_error(name);}
template<class F> static void reject(F f,const char* name){
 try{f();}catch(const std::runtime_error&){return;}throw std::runtime_error(name);
}
struct room {
 std::array<bytes_t,8> packets;
 streams_t streams{};
 int turn=0;
 void prepare(){
  int received=turn?std::max(1,turn-1):0;
  streams={};
  for(int slot:peer_slots){
   packets[slot]={5};
   if(received){
    const auto& r=history[received&15];int row=22+slot;
    packets[slot]={55,uint8_t(((received&15)<<4)|(received%2?2:1)),uint8_t(r.word),uint8_t(r.word>>8),
                   fold(r,row,slot),uint8_t(row),r.counts[slot]};
   }
   streams[slot]=&packets[slot];
  }
 }
 void append(int slot,std::initializer_list<uint8_t> commands){packets[slot].insert(packets[slot].end(),commands);}
 bytes_t send_local(){
  auto data=local(turn+1,32);
  check(local(turn+1,16)==data,"Duplicate local packet changed");
  packets[g_ui->my_player].insert(packets[g_ui->my_player].end(),data.begin()+7,data.end());return data;
 }
 void apply(const std::vector<departure>& departures={}){
  int seq=(65509+turn)&65535;apply_room(seq,streams,departures);auto f=g_ui->st.current_frame;
  apply_room(seq,streams,departures);check(f==g_ui->st.current_frame,"Duplicate advanced the world");
  ++turn;
 }
};
static void start_map(int slot,int rate){
 const slots_t races={2,1,0,1},controllers={1,1,1,1},teams={1,2,1,2};
 start_room(slot,{2,0,3,1},races,controllers,teams,nullptr,15,6,rate,0x12345678);
}
static void exercise(int rate){
 start_map(2,rate);room game;
 for(int i=0;i<6;++i){game.prepare();game.send_local();game.apply();}
 int before=g_ui->st.current_frame;uint32_t rng=g_ui->st.lcg_rand_state;
 auto digest=units(g_ui->st);auto money=g_ui->st.current_minerals[2];
 game.prepare();request_pause(true);
 check(!paused&&pauses_left[2]==3,"Local pause affected world before echo");
 auto sent=game.send_local();check(sent.size()==8&&sent.back()==16,"Local request did not go into SCGP turn");
 game.apply();check(paused&&pauses_left[2]==2,"Accepted local pause");
 for(int t=0;t<45;++t){
  game.prepare();request_pause(true);
  auto local=game.send_local();check(local.size()==7,"Duplicate key queued another pause");
  if(t==4)game.append(0,{16});
  if(t==7){ // A queued unit selection still executes at the paused frame.
   auto* unit=*bwgame::ptr(g_ui->st.player_units[1]).begin();game.append(1,{99,1});
   append32(game.packets[1],retail_tag(g_ui->get_unit_id(unit).raw_value));
  }
  game.apply();check(paused&&g_ui->st.current_frame==before&&g_ui->st.lcg_rand_state==rng&&
                     units(g_ui->st)==digest&&g_ui->st.current_minerals[2]==money,"Paused turns changed simulation");
 }
 check(g_ui->current_action_state.selection[1].size()==1,"Queued selection lost while paused");
 check(pauses_left[0]==3,"Already-paused peer consumed allowance");
 game.prepare();game.append(1,{17});game.send_local();game.apply();
 check(!paused&&g_ui->st.current_frame>before,"Different peer did not resume");
 for(int i=0;i<2;++i){
  game.prepare();request_pause(true);game.send_local();game.apply();check(paused,"Local allowance refused early");
  game.prepare();request_pause(false);game.send_local();game.apply();check(!paused,"Local resume failed");
 }
 check(pauses_left[2]==0,"Local pause quota");
 game.prepare();request_pause(true);check(game.send_local().size()==7,"Exhausted pause entered turn");game.append(2,{16});game.apply();
 check(!paused&&pauses_left[2]==0,"Remote duplicate exhausted pause");
 game.prepare();game.append(0,{16});game.send_local();game.apply();check(paused&&pauses_left[0]==2,"Peer pause quota not independent");
 game.prepare();request_pause(false);auto resume=game.send_local();check(resume.back()==17,"Out of pauses could not resume");
 game.apply();check(!paused,"Out of pauses could not resume the match");
 // In a simultaneous turn higher provider ID runs first. Peer 0 = engine 2, peer 1 = engine 0.
 game.prepare();game.append(0,{16});game.append(2,{17});game.send_local();game.apply();
 check(!paused&&pauses_left[0]==1,"Provider order of simultaneous pause/resume");
 game.prepare();game.append(0,{16});game.append(3,{99,13});int f=g_ui->st.current_frame;
 reject([&]{apply_room((65509+game.turn)&65535,game.streams);},"Malformed turn accepted");
 check(!paused&&pauses_left[0]==1&&g_ui->st.current_frame==f,"Partial turn applied pause");
 game.prepare();auto oldAlerts=g_ui->alerts.size();
 game.append(0,{88,100,0,200,0});game.append(1,{88,140,0,200,0});
 game.send_local();game.apply();check(g_ui->alerts.size()==oldAlerts+1,"Allied/enemy map ping visibility");
 // Classic selection add/remove, Carrier Stop, Reaver Stop and Order Nothing are all valid PC commands.
 game.prepare();game.append(2,{10,0,11,0,27,28,29});game.send_local();game.apply();
 for(unsigned op:{10,11,27,28,29,88}){
  bytes_t frame=op==10||op==11?bytes_t{2,0,uint8_t(op),0}:op==88?bytes_t{5,0,88,1,0,1,0}:bytes_t{1,0,uint8_t(op)};
  reject([&]{net_validate(frame.data(),frame.size());},"Private protocol unexpectedly accepts new opcode");
 }
 // Test a departure alongside a valid ordinary turn, and another with no ordinary turn.
 game.prepare();auto beforeSlots=peer_slots;
 reject([&]{apply_room((65509+game.turn)&65535,game.streams,{{3,3},{3,3}});},"Repeated departure accepted");
 check(peer_slots==beforeSlots,"Invalid departure retired a player");
 game.send_local();game.apply({{3,3}});check(peer_slots==std::vector<int>({2,0,1}),"Voluntary departure");
 game.prepare();game.streams[1]=nullptr;game.send_local();game.apply({{1,6}});
 check(peer_slots==std::vector<int>({2,0}),"Dropped peer still participates");
 for(int i=0;i<35;++i){game.prepare();game.send_local();game.apply();}
 std::cout<<"rate="<<rate<<" turns="<<game.turn<<" frame="<<g_ui->st.current_frame<<" pausedTurns=46 remainingPeers="<<peer_slots.size()<<"\n";
 close_game();
}
int main(int argc,char** argv){try{
 if(argc!=3)return 2;std::string core=argv[1];
 open_archive(0,core+"/StarDat.mpq");open_archive(1,core+"/BrooDat.mpq");open_archive(2,core+"/patch_rt.mpq");open_archive(3,argv[2]);
 exercise(24);exercise(12);return 0;
}catch(const std::exception& error){std::cerr<<"FAIL "<<error.what()<<"\n";return 1;}}
