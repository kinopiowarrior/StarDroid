#define main drop105_retained_integration_main
#include "native_ums_integration89.cpp"
#undef main
static_assert(native_replay::ENGINE==105,"Require actual ENGINE105");
static unsigned checks105=0,saveFrames105=0,replayFrames105=0;
static void check105(bool b,const char* why){++checks105;need89(b,why);}
template<class F>static void reject105(F f,const char* why){bool caught=false;try{f();}catch(const std::exception&){caught=true;}check105(caught,why);}
static void load105(const std::string& map,int local=0,unsigned timing=1){
 close_game();open_archive(3,map);int races[]={1,1,1,1,1,1,1,1},controllers[]={1,1,1,0,0,0,2,0};
 configured_init(640,480,local,races,controllers,0,true,false,true,nullptr,false,false,true,nullptr,nullptr,0,timing,24);
 check105(g_ui->game_st.eud_enabled95,"Fixture not EUD");
}
static void turn105(int left=-1,bool drop=false,std::vector<uint64_t>* hashes=nullptr){
 std::array<std::vector<uint8_t>,8> cmd;if(left>=0){uint32_t stamp=uint32_t(g_ui->st.current_frame)*42u;cmd[0]={6,0,215,uint8_t(stamp),uint8_t(stamp>>8),uint8_t(stamp>>16),uint8_t(stamp>>24),uint8_t(left)};}if(drop)cmd[1]={2,0,87,6};
 net_apply_all(cmd);for(int i=0;i<4;i++){net_step();if(hashes)hashes->push_back(sync89());}
}
static void raw105(const std::string& map){
 load105(map);g_campaign->eud95_initialize();auto& e=g_ui->st.eud95;
 check105(g_campaign->eud95_read(0x59cc78)==eud_drop105::initial_last,"Initial timestamp");
 check105(g_campaign->eud95_read(0x59cc80)==45,"Initial allowance");
 check105(g_campaign->eud105_drop_seconds105()==43,"Frame-zero strict unsigned default policy");
 for(uint32_t at:{0x59cc78u,0x59cc80u})for(uint32_t mask:{0u,~0u,0x00ff00ffu,0x55aa5555u}){
  const uint32_t old=g_campaign->eud95_read(at);g_campaign->eud95_write(at,0x12345678,mask);
  check105(g_campaign->eud95_read(at)==((old&~mask)|(0x12345678&mask)),"Masked timer write");
 }
 uint32_t out=0;for(uint32_t at:{0x59cc74u,0x59cc79u,0x59cc7cu,0x59cc84u}){
  check105(!g_campaign->eud105_read_drop105(at,out),"Neighbor projected");
  check105(!g_campaign->eud105_write_drop105(at,1,~0u),"Neighbor writable");
 }
 for(uint32_t now:{0u,1u,120000u,120001u,0xfffffff0u})for(uint32_t last:{0u,0xfff00000u,0xffff0000u,eud_drop105::initial_last})for(uint32_t n:{0u,1u,2u,3u,45u,46u,47u,48u,~0u}){
  e.drop_last_closed105=last;e.drop_remaining105=n;
  const auto expected=now>uint32_t(last+120000u)?45u:n<2?0u:std::min(n-2,45u);
  check105(eud_drop105::seconds(now,last,n)==expected,"Unsigned policy differs");
 }
 e.drop_last_closed105=0xfff00000u;e.drop_remaining105=2;
 check105(g_campaign->eud105_drop_seconds105()==0,"Authored instant-drop not consumed");
 auto before=world_bytes89();std::array<std::vector<uint8_t>,8> bad;bad[0]={6,0,215,0,0,0,0,46};
 reject105([&]{net_apply_all(bad);},"Bad countdown accepted");compare_world89(before,"Bad packet changed world");
 turn105(7);check105(e.drop_remaining105==7&&e.drop_last_closed105==0,"Ordered closing receipt");
 auto saved=net_save();for(int i=0;i<30;i++){turn105();saveFrames105+=4;}auto final=world_bytes89();
 net_restore(saved);for(int i=0;i<30;i++)turn105();compare_world89(final,"Drop fields changed save continuation");
 game_load_functions rules(g_ui->st);rules.game_st.eud_enabled95=false;
 reject105([&]{net_save();},"Ordinary hidden drop state accepted");
 auto& ordinary=g_ui->st.eud95;ordinary.drop_last_closed105=eud_drop105::initial_last;ordinary.drop_remaining105=eud_drop105::initial_remaining;
 check105(g_campaign->eud105_drop_seconds105()==-1,"Ordinary game started EUD window");
 turn105(0);check105(g_ui->st.eud95.drop_remaining105==45,"Ordinary action mutated EUD state");
 std::cout<<"PASS actual memory masks/bounds, unsigned retail policy, ordered consumer, atomic rejection and save continuation\n";
}
static void scenario105(const std::string& map,int viewer){
 load105(map,viewer);std::vector<uint64_t> hashes;std::vector<uint8_t> saved,at80;
 for(int i=0;i<80;i+=4){turn105(i==16?0:-1,i==32,&hashes);if(i==0)check105(g_campaign->eud105_drop_seconds105()==0,"Original authored timer pair not executed");if(i==36)saved=net_save();}
 check105(g_ui->st.players[1].victory_state==1,"Dropped player did not get dropped result");
 check105(g_ui->st.players[0].victory_state==0&&g_ui->st.current_frame==80,"Survivor did not continue");
 check105(g_ui->st.eud95.drop_remaining105==0&&g_ui->st.eud95.drop_last_closed105==16*42,"Recorded close wrong");
 at80=world_bytes89();auto replay=native_replay::save();check105(!replay.empty(),"Missing replay");
 net_restore(saved);for(int i=40;i<80;i+=4){turn105();saveFrames105+=4;}compare_world89(at80,"Drop continuation lost live survivor state");
 native_replay::open(replay.data(),replay.size());for(unsigned i=0;i<hashes.size();i++){native_step();++replayFrames105;check105(sync89()==hashes[i],"Drop replay hash differs");}
 compare_world89(at80,"Drop replay final world differs");
 std::cout<<"PASS authored pair, actual player drop/survivor continuation, save and exact replay viewer="<<viewer<<"\n";
}
static int probe105(const std::string& map,unsigned timing){
 try{close_game();open_archive(3,map);auto chk=read_asset(3,"staredit/scenario.chk");auto owners=owner_bytes89(chk,"OWNR"),side=owner_bytes89(chk,"SIDE");int races[8]{},controllers[8]{},first=-1;for(int p=0;p<8;p++){races[p]=side[p]<3?side[p]:1;if(owners[p]==6||owners[p]==2){controllers[p]=1;if(first<0)first=p;}else if(owners[p]==5||owners[p]==1)controllers[p]=2;}if(first<0)throw std::runtime_error("No authored human");configured_init(640,480,first,races,controllers,0,true,false,true,nullptr,false,false,true,nullptr,nullptr,first,timing,24);for(int i=0;i<600;i+=4)turn105();std::cout<<"BOUNDARY {\"compatibilityPass\":true,\"frames\":"<<g_ui->st.current_frame<<"}\n";return 0;}
 catch(const std::exception& e){std::cout<<"BOUNDARY {\"compatibilityPass\":false,\"frames\":"<<(g_ui?g_ui->st.current_frame:0)<<",\"error\":"<<json89(e.what())<<"}\n";return 3;}
}
int main(int argc,char** argv){try{
 if(argc<3)throw std::runtime_error("data fixture-dir [probe timing]");core89(argv[1]);
 if(argc>3&&std::string(argv[3])=="probe")return probe105(argv[2],argc>4?std::atoi(argv[4]):1);
 std::string fixtures=argv[2];raw105(fixtures+"/eud105-drop-inert.scx");scenario105(fixtures+"/eud105-drop-authored.scx",0);scenario105(fixtures+"/eud105-drop-authored.scx",2);
 std::cout<<"RESULT {\"passed\":true,\"engineVersion\":105,\"checks\":"<<checks105<<",\"saveFrames\":"<<saveFrames105<<",\"replayFrames\":"<<replayFrames105<<"}\n";return 0;
 }catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<"\n";return 1;}}
