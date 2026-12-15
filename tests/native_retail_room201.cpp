#include "../native/runtime.cpp"
#include <iostream>
#include <sstream>
#include <tuple>

using namespace retail_lan200;
static void expect(bool ok,const char* what){
 if(!ok)throw std::runtime_error(what);
}
template<class F> static void expect_rejection(F f,const char* what){
 try{f();}catch(const std::runtime_error&){return;}
 throw std::runtime_error(what);
}
struct profile{
 const char* name;std::vector<int> peers;slots_t races,teams,colors;int mode,speed,rate,timeout;
};
using sample=std::tuple<int,uint32_t,uint32_t,uint32_t,uint16_t>;
static std::vector<sample> run(const profile& room,int viewer){
 slots_t roster{};for(int peer:room.peers)roster[peer]=1;
 start_room(viewer,room.peers,room.races,roster,room.teams,&room.colors,room.mode,room.speed,room.rate,0x12345678);
 expect(g_ui->game_st.map_tile_width==128&&g_ui->game_st.map_tile_height==128,"Stock four-player map dimensions");
 expect(int(g_ui->my_race)==room.races[viewer]&&g_ui->my_player==viewer,"Local race/slot");
 expect(!g_ui->rep_on&&!g_ui->st.updated_rules200,"Restricted PC-only rules");
 expect(room.timeout==turn_timeout,"Provider timeout");
 for(int slot=0;slot<8;++slot){
  expect(room_colors[slot]==room.colors[slot],"Resolved wire color");
  if(roster[slot]){
   int row=g_ui->st.players[slot].color;expect(row>=0&&row<16,"Render color row");
   if(room.colors[slot]<12)expect(row==room.colors[slot],"Original classic color row");
   const auto& ramp=g_ui->img.player_unit_colors[row];
   expect(*std::min_element(ramp.begin(),ramp.end())!=*std::max_element(ramp.begin(),ramp.end()),"Visible color ramp");
  }
  if(roster[slot]){
   expect(int(g_ui->st.players[slot].race)==room.races[slot],"Resolved race");
   expect(g_ui->st.current_minerals[slot]==50,"Melee starting minerals");
   expect(g_ui->st.players[slot].controller==bwgame::player_t::controller_occupied,"Human assignment");
   bool worker=false;
   for(auto* unit:bwgame::ptr(g_ui->st.player_units[slot]))if(g_ui->ut_worker(unit)){
    worker=true; const auto delta=unit->position-g_ui->game_st.start_locations[slot];
    expect(std::abs(delta.x)<256 && std::abs(delta.y)<256,"Worker starting location");
   }
   expect(worker,"Starting workers");
  }else expect(g_ui->st.player_units[slot].empty(),"Unclaimed map seat spawned units");
  for(int other:room.peers)if(roster[slot]){
   bool allies=slot==other||(room.mode==15&&room.teams[slot]==room.teams[other]);
   expect(bool(g_ui->st.alliances[slot][other])==allies,"Mode diplomacy");
   expect(bool(g_ui->st.shared_vision[slot]&(1<<other))==allies,"Team vision");
  }
 }
 std::vector<sample> result;
 for(int k=0;k<64;++k){
  const int received=k?std::max(1,k-1):0,send=k+1;
  bytes_t sync={5};
  if(received){
   const auto& h=history[received%16];
   sync={55,uint8_t((received&15)*16+(received%2?2:1)),uint8_t(h.word),uint8_t(h.word>>8),0,0,0};
  }
  int sequence=(65532+k)&65535;
  const auto& before=history[(k+3)%16];
  result.emplace_back(g_ui->st.current_frame,resources(g_ui->st),units(g_ui->st),tile_row(g_ui->st,k+2),before.word);
  std::array<bytes_t,8> packets;streams_t streams{};
  for(int peer:room.peers){
   packets[peer]=sync;
   if(received){
    const auto& sample=history[received%16];int row=19+peer;
    packets[peer][4]=fold(sample,row,peer);packets[peer][5]=uint8_t(row);packets[peer][6]=sample.counts[peer];
   }
   if(k==5){
    auto* first=*bwgame::ptr(g_ui->st.player_units[peer]).begin();
    packets[peer].push_back(99);packets[peer].push_back(1);
    append32(packets[peer],retail_tag(g_ui->get_unit_id(first).raw_value));
   }
   streams[peer]=&packets[peer];
  }
  auto local_payload=local(send,55);
  expect(local_payload==local(send,79),"Retransmitted local turn changed");
  if(k==12){
   int f=g_ui->st.current_frame;
   auto bad=streams;bad[room.peers.back()]=nullptr;
   expect_rejection([&]{apply_room(sequence,bad);},"Missing active peer accepted");
   bad=streams;bad[7]=&sync;
   expect_rejection([&]{apply_room(sequence,bad);},"Unclaimed seat accepted");
   packets[room.peers.back()][2]^=1;
   expect_rejection([&]{apply_room(sequence,streams);},"Divergent checksum accepted");
   packets[room.peers.back()][2]^=1;
   for(int field:{4,6}){
    packets[room.peers.back()][field]^=1;
    expect_rejection([&]{apply_room(sequence,streams);},"Divergent visibility accepted");
    packets[room.peers.back()][field]^=1;
   }
   expect(g_ui->st.current_frame==f,"Invalid peer advanced world");
  }
  apply_room(sequence,streams);
  int frame=g_ui->st.current_frame;
  apply_room(sequence,streams);
  expect(frame==g_ui->st.current_frame,"Duplicate provider turn");
  expect(frame==((k+1)*room.timeout+999)/1000,"Simulation frame at turn boundary");
  if(k==5)for(int peer:room.peers){
   auto& selected=g_ui->current_action_state.selection[peer];
   expect(selected.size()==1&&selected.front()->owner==unsigned(peer),"Actions dispatched to wrong resolved game slot");
  }
 }
 std::cout<<room.name<<" viewer="<<viewer<<" turns=64 frames="<<g_ui->st.current_frame<<" word="<<history[(turns_applied+3)%16].word<<"\n";
 close_game();return result;
}
int main(int argc,char** argv){try{
 if(argc!=3)return 2;
 std::string core=argv[1];open_archive(0,core+"/StarDat.mpq");open_archive(1,core+"/BrooDat.mpq");
 open_archive(2,core+"/patch_rt.mpq");open_archive(3,argv[2]);
 const slots_t races={2,0,1,0,0,0,0,0},teams={1,2,1,2},colors={5,7,12,7,0,19,15,20};
 std::vector<profile> rooms={
  {"melee-sparse",{2,0},races,teams,colors,2,6,24,1000},
  {"ffa-four",{3,2,0,1},races,teams,colors,3,3,0,1000},
  {"tvb-four",{2,1,0,3},races,teams,colors,15,4,24,1000},
  {"melee-twelve-tps",{3,1},races,teams,colors,2,6,12,1984},
  {"melee-eight-tps",{1,3},races,teams,colors,2,3,8,1866}
 };
 for(const auto& room:rooms){
  auto expected=run(room,room.peers.front());
  for(size_t i=0;i<expected.size();++i){
   auto [f,r,u,t,w]=expected[i];
   std::cout<<"DATA "<<room.name<<" "<<i<<" "<<f<<" "<<std::hex<<r<<" "<<u<<" "<<t<<" "<<w<<std::dec<<"\n";
  }
  for(auto it=room.peers.begin()+1;it!=room.peers.end();++it)
   expect(run(room,*it)==expected,"Different local views advanced different simulation states");
 }
 const slots_t seats={1,1},computers={1,1,2};
 auto invalid=[&](const std::vector<int>& p,int mode,const slots_t& c){
  start_room(0,p,races,c,teams,&colors,mode,6,24,0);
 };
 expect_rejection([&]{invalid({0,0},2,seats);},"Duplicate peer accepted");
 expect_rejection([&]{invalid({0,3},2,seats);},"Wrong peer accepted");
 expect_rejection([&]{invalid({0,1},10,seats);},"UMS accepted");
 expect_rejection([&]{invalid({0,1},2,computers);},"Unverified AI accepted");
 std::cout<<"All room profiles and negative controls passed.\n";
 return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<"\n";return 1;}}
