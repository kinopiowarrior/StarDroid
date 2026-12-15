#include "../native/runtime.cpp"
#include <fstream>
#include <iostream>
#include <map>
#include <sstream>
#include <iomanip>
using retail_lan200::bytes_t;
static void require200(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
static std::string hex200(const bytes_t& b){std::ostringstream s;for(unsigned v:b)s<<std::hex<<std::setw(2)<<std::setfill('0')<<v;return s.str();}
int main(int argc,char** argv){try{
 if(argc!=5&&argc!=10)return 2;
 std::string core=argv[1];open_archive(0,core+"/StarDat.mpq");open_archive(1,core+"/BrooDat.mpq");open_archive(2,core+"/patch_rt.mpq");
 open_archive(3,argv[2]);
 if(argc==10){
  // Replay frame numbers identify the two players' simulation commands. 0x5c text records
  // are omitted by the runner because they carry no world action.
  std::ifstream in(argv[3]);std::map<std::pair<int,int>,bytes_t> actions;
  int frame,owner;std::string hex;
  while(in>>frame>>owner>>hex){
   auto& data=actions[{frame,owner}];
   for(size_t i=0;i<hex.size();i+=2)data.push_back(uint8_t(std::stoul(hex.substr(i,2),nullptr,16)));
  }
  const int slot=std::stoi(argv[4]),frames=std::stoi(argv[5]),first=std::stoi(argv[6]);
  const uint32_t seed=uint32_t(std::stoul(argv[7],nullptr,0));
  retail_lan200::start(slot,first,1,seed);std::ofstream out(argv[8]);
  out<<"frame\trng\tresources\tunits\trow\tword\n";
  size_t commands=0;
  for(frame=0;frame<=frames;++frame){
   int sample=frame+3;const auto& rec=retail_lan200::history[sample&15];
   out<<frame<<'\t'<<std::hex<<g_ui->st.lcg_rand_state<<'\t'<<retail_lan200::resources(g_ui->st)<<'\t'<<retail_lan200::units(g_ui->st)
      <<'\t'<<retail_lan200::tile_row(g_ui->st,sample-1)<<'\t'<<rec.word<<std::dec<<'\n';
   if(frame==frames)break;
   int sending=std::max(1,frame+1),received=frame?std::max(1,frame-1):0;
   retail_lan200::local(sending,slot?0x45:0x44);
   bytes_t streams[2];
   for(int player=0;player<2;++player){
    if(received){
     const auto& r=retail_lan200::history[received&15];streams[player]={55,uint8_t(((received&15)<<4)|(received&1?2:1)),uint8_t(r.word),uint8_t(r.word>>8),retail_lan200::fold(r,0,player),0,r.counts[player]};
    }else streams[player]={5};
    auto pos=actions.find({frame,player});if(pos!=actions.end()){
     streams[player].insert(streams[player].end(),pos->second.begin(),pos->second.end());++commands;
    }
   }
   retail_lan200::apply((321+frame)&65535,streams[0],streams[1]);
  }
  require200(commands>0&&g_ui->st.current_frame==frames,"full replay action horizon");
  std::cout<<"release replay "<<argv[9]<<" slot "<<slot<<" frames "<<frames<<" command-bearing turns "<<commands<<"\n";
  close_game();return 0;
 }
 std::ifstream capture(argv[3]);std::map<std::pair<int,int>,bytes_t> turns;
 std::string hex,side;int turn;
 while(capture>>turn>>side>>hex){bytes_t b;for(size_t at=0;at<hex.size();at+=2)b.push_back(uint8_t(std::stoul(hex.substr(at,2),nullptr,16)));turns[{turn,side=="H"?0:1}]=b;}
 int slot=std::stoi(argv[4]);
 retail_lan200::start(slot,0,1,0x6abcbee2);
 require200(g_ui->game_st.map_tile_width==128&&g_ui->game_st.map_tile_height==128,"wrong map dimensions");
 require200(!g_ui->st.updated_rules200&&!g_ui->game_st.initial_rules200,"expected retail landing behavior");
 unsigned checks=0,words=0,compared=0;
 for(int sequence=322;sequence<=356;++sequence){
  int update=std::max(1,sequence-322);
  if(slot==0&&sequence==341){
    uint32_t ids[7];size_t k=0;
    for(unsigned field:{3333,3334,3335,3332,3339,3338,3336}){
      auto* u=g_ui->st.units_container.try_get(field-1701);
      require200(u&&u->sprite&&u->owner==0&&u->unit_id_generation==1,"recorded selection is not a live host unit");
      ids[k++]=g_ui->get_unit_id(u).raw_value;
    }
    g_ui->cmds.select(ids,k);
  }
  auto expected=turns.find({sequence,slot});
  const auto actual=retail_lan200::local(update,slot?0x45:0x44);
  if(expected!=turns.end()){
   ++compared;
   if(actual.size()>=4&&expected->second.size()>=4&&std::equal(actual.begin(),actual.begin()+4,expected->second.begin()))++words;
   if(actual==expected->second)++checks;
   else std::cout<<"DIFF "<<slot<<" "<<sequence<<" "<<hex200(actual)<<" "<<hex200(expected->second)<<"\n";
  }
  if(sequence==322)continue;
  const int consume=sequence-2;
  auto h=turns.at({consume,0}),j=turns.at({consume,1});
  if(sequence==328){
   int frame=g_ui->st.current_frame;
   j[2]^=1;bool rejected=false;
   try{retail_lan200::apply(consume,h,j);}catch(const std::exception&){rejected=true;}
   require200(rejected&&g_ui->st.current_frame==frame,"a divergent peer advanced simulation");
   j[2]^=1;
  }
  retail_lan200::apply(consume,h,j);
  const int frame=g_ui->st.current_frame;
  retail_lan200::apply(consume,h,j);require200(frame==g_ui->st.current_frame,"duplicate turn advanced twice");
 }
 std::cout<<"slot "<<slot<<" exact_wire "<<checks<<"/"<<compared<<" wire_words "<<words<<"/"<<compared<<" final_frame "<<g_ui->st.current_frame<<"\n";
 const auto& selected=g_ui->current_action_state.selection[0];
 require200(selected.size()==7,"peer selection was not applied");
 require200(!g_ui->rep_on,"PC session was incorrectly marked as Android-saveable");
 int original_frame=g_ui->st.current_frame;
 auto first=turns.at({355,0}),second=turns.at({355,1});
 for(int invalid:{-1,65536,356}){
  bool rejected=false;try{retail_lan200::apply(invalid,first,second);}catch(const std::exception&){rejected=true;}
  require200(rejected&&g_ui->st.current_frame==original_frame,"invalid turn advanced game");
 }
 bytes_t cut=second;cut.resize(3);bool rejected=false;
 try{retail_lan200::apply(355,first,cut);}catch(const std::exception&){rejected=true;}
 require200(rejected&&g_ui->st.current_frame==original_frame,"partial packet advanced game");
 uint32_t ids[12]={};for(size_t i=0;i<12;i++)ids[i]=g_ui->get_unit_id(selected[i%selected.size()]).raw_value;
 for(int i=0;i<10;i++)g_ui->cmds.select(ids,12);
 const auto batch=retail_lan200::local(35,0);
 require200(batch.size()==457&&g_ui->outgoing.size()==52,"burst did not retain the 10th selection");
 require200(retail_lan200::local(35,0)==batch&&g_ui->outgoing.size()==52,"local retransmission drained new input");
 require200(retail_lan200::local(36,0).size()==57&&g_ui->outgoing.empty(),"queued selection missing from next turn");
 close_game();
 require200(!retail_active200,"PC session leaked after closing");
 return checks==compared?0:1;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<"\n";return 1;}}
