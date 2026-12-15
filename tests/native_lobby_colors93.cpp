// Production setup/save/replay/lockstep colors with caller-owned classic archives.
#include "../native/runtime.cpp"
#include <iostream>
using namespace bwgame;
static int checks93;
static void require93(bool ok,const char* message){++checks93;if(!ok)throw std::runtime_error(message);}
static int races93[8]={1,0,2,1,0,2,1,0},controllers93[8]={1,2,0,0,0,0,0,0};
static int colors93[8]={11,10,9,8,0,1,2,3};
static void setup93(bool network=false,bool ums=false,const int* colors=colors93){configured_init(640,480,0,races93,controllers93,1,true,false,network,nullptr,false,false,ums,colors);}
static void colorsMatch93(const int* colors){for(int i=0;i<8;i++)require93(g_ui->st.players[i].color==colors[i],"Live player color changed");}
int main(int argc,char** argv){try{
 require93(argc==4,"Usage: native_lobby_colors93 CORE_DIR MELEE_MAP UMS_MAP");std::string core=argv[1];
 open_archive(0,core+"/STARDAT.MPQ");open_archive(1,core+"/BROODAT.MPQ");open_archive(2,core+"/patch_rt.mpq");open_archive(3,argv[2]);
 setup93();colorsMatch93(colors93);for(int i=0;i<8;i++)require93(g_ui->rep.players[i].color==colors93[i],"Replay header has old player color");
 for(int i=0;i<40;i++)native_step();auto bytes=native_replay::save();require93(!bytes.empty(),"Colored game did not record");auto parsed=native_replay::parse(bytes.data(),bytes.size());
 for(int i=0;i<8;i++)require93(native_replay::u32(parsed.header.data()+593+i*4)==unsigned(colors93[i]),"Classic replay header lost color");
 auto saved=save_game();for(int i=0;i<8;i++)g_ui->st.players[i].color=i;restore_game(saved);colorsMatch93(colors93);
 native_replay::open(bytes.data(),bytes.size());colorsMatch93(colors93);for(int i=0;i<40;i++)native_step();colorsMatch93(colors93);
 native_replay::seek(0);while(native_replay::seeking)native_replay::pump_seek();colorsMatch93(colors93);close_game();
 setup93(true);colorsMatch93(colors93);auto hash=net_hash();g_ui->st.players[0].color=4;require93(net_hash()!=hash,"Network hash ignores color");g_ui->st.players[0].color=colors93[0];auto net=net_save();g_ui->st.players[0].color=4;net_restore(net);colorsMatch93(colors93);require93(net_hash()==hash,"Network save color restore differs");
 int invalid[8]={11,11,9,8,0,1,2,3};bool rejected=false;try{setup93(false,false,invalid);}catch(const std::exception&){rejected=true;}require93(rejected,"Duplicate color setup accepted");invalid[1]=12;rejected=false;try{setup93(false,false,invalid);}catch(const std::exception&){rejected=true;}require93(rejected,"Out-of-range color accepted");close_game();
 // Let authored owners/races run; supplying colors to this exact UMS map must
 // leave its original COLR assignments unchanged, including duplicates if any.
 open_archive(3,argv[3]);auto chk=read_asset(3,"staredit/scenario.chk");int owners[8]={},sides[8]={};
 for(size_t at=0;at+8<=chk.size();){size_t n=native_replay::u32(chk.data()+at+4);require93(n<=chk.size()-at-8,"Invalid UMS fixture");if(n>=8){if(!memcmp(chk.data()+at,"OWNR",4))for(int i=0;i<8;i++)owners[i]=chk[at+8+i];if(!memcmp(chk.data()+at,"SIDE",4))for(int i=0;i<8;i++)sides[i]=chk[at+8+i];}at+=8+n;}
 int local=-1;for(int i=0;i<8;i++){races93[i]=sides[i]<3?sides[i]:1;controllers93[i]=owners[i]==1||owners[i]==5?2:0;if((owners[i]==2||owners[i]==6)&&local<0){local=i;controllers93[i]=1;}}
 require93(local>=0,"UMS map has no human");configured_init(640,480,local,races93,controllers93,1,true,false,false,nullptr,false,false,true);int authored[8];for(int i=0;i<8;i++)authored[i]=g_ui->st.players[i].color;
 configured_init(640,480,local,races93,controllers93,1,true,false,false,nullptr,false,false,true,invalid);colorsMatch93(authored);
 close_game();std::cout<<"PASS "<<checks93<<" native lobby color checks: configured live/header palette, classic replay/save/open/seek, game and network save/restore, lockstep color hash, invalid palette rejection, authored UMS colors preserved\n";return 0;
 }catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<"\n";return 1;}}
