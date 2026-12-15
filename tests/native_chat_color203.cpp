#include "../native/runtime.cpp"
#include <iostream>

static void check(bool ok,const char* label){if(!ok)throw std::runtime_error(label);}
int main(int argc,char** argv){try{
 if(argc!=4)return 2;
 std::string core=argv[1];
 open_archive(0,core+"/StarDat.mpq");open_archive(1,core+"/BrooDat.mpq");open_archive(2,core+"/patch_rt.mpq");open_archive(3,argv[2]);
 int races[8]={1,1,1},controllers[8]={1,1,1};
 configured_init(640,480,0,races,controllers,0,true,false,true,nullptr,false,false,true);
 auto& c=*g_campaign;c.eud95_initialize();
 check(c.game_st.eud_enabled95,"fixture must enable canonical text");
 c.st.eud_chat_mode101[1]=3;c.st.alliances[1][0]=true;c.st.alliances[1][1]=true;c.st.alliances[1][2]=false;
 const int index=c.st.eud95.text_index96[0];c.on_eud_chat96(1,"ally");
 check(std::string(text_query(22))=="00000000002","allied sender has the correct displayed slot");
 check(c.eud_chat_senders203[1][index]==2&&c.eud_chat_senders203[2][index]==0,"private recipient mask");
 std::string canonical=text_query(16);const auto colon=canonical.find("3a0220616c6c79");
 check(colon!=std::string::npos,"canonical bytes of chat body unchanged");
 auto copy=net_save();net_restore(copy);
 check(std::string(text_query(16))==canonical&&std::string(text_query(22))=="00000000000","restored bytes retain text without stale attribution");
 c.on_eud_chat96(1,"ally");int row=(int(c.st.eud95.text_index96[0])+10)%11;
 c.st.eud95.owner=0;
 unsigned address=c.eud96_text_base+218*row;
 check(c.eud96_write_text(address,'!',255),"map write accepted");
 check(std::string(text_query(22))=="00000000000","map-overwritten row loses sender");
 c.eud96_store_text(0,row,"Player 1:\x02 ally");
 check(std::string(text_query(22))=="00000000000","map-authored rows stay neutral");
 c.on_eud_chat96(1,"ally");row=(int(c.st.eud95.text_index96[0])+10)%11;
 c.st.eud95.text_deadlines96[0][row]=c.eud96_text_now96();c.scenario_text_tick96();
 check(std::string(text_query(22))=="00000000000","expired row loses sender");
 close_game();open_archive(3,argv[3]);
 using namespace retail_lan200;
 slots_t seats={1,1},race={1,1},teams={},colors={7,19};
 start_room(1,{0,1},race,seats,teams,&colors,2,6,24,0x12345678);
 unsigned ix=4*g_ui->minimap_player_color101(0);const auto& pal=g_ui->tileset_img.wpe;
 int yellow=int(0xff000000u|(uint32_t(pal[ix])<<16)|(uint32_t(pal[ix+1])<<8)|pal[ix+2]);
 check(value_query(74,0)==yellow,"assigned classic color differs from unit minimap color");
 check(uint32_t(value_query(74,1))==0xfff032e6u,"resolved extended room color");
 check(value_query(74,-1)==0&&value_query(74,8)==0,"invalid roster slot");
 close_game();std::cout<<"PASS actual runtime colors, scenario sender direction, allies, overwrite, expiry and save/restore\n";return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<"\n";return 1;}}
