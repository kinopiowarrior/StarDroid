// This exporter is compiled against unchanged build97, never the candidate.
#include STARDROID_BASELINE_RUNTIME
#include "eud98_legacy_digest.h"
#include <fstream>
#include <iostream>
int main(int argc,char** argv){try{
    if(argc!=4)return 2;
    const std::string data=argv[1];
    open_archive(0,data+"/StarDat.mpq");open_archive(1,data+"/BrooDat.mpq");open_archive(2,data+"/patch_rt.mpq");
    open_archive(3,argv[2]);int races[8]={1,1,1,1,1,1,1,1},controllers[8]={1,0,0,0,0,0,0,0};
    auto chk=read_asset(3,"staredit/scenario.chk");
    for(size_t at=0;at+8<=chk.size();){uint32_t n=native_replay::u32(chk.data()+at+4);if(n>chk.size()-at-8)break;
        if(n>=8&&!memcmp(chk.data()+at,"OWNR",4))for(int p=1;p<8;++p)if(chk[at+8+p]==1||chk[at+8+p]==5)controllers[p]=2;
        at+=8+n;
    }
    configured_init(640,480,0,races,controllers,2,true,false,false,nullptr,false,false,true);
    // Ordinary migration must advance a real match, not repeat an already
    // ended single-player UMS world with no opponent.
    if(!g_ui->game_st.eud_enabled95){
        for(auto& controller:controllers)controller=0;controllers[0]=1;controllers[1]=2;
        configured_init(640,480,0,races,controllers,2,true,false,false,nullptr,false,false,false);
    }
    {
        auto zero=save_game();std::ofstream out(std::string(argv[3])+".framezero",std::ios::binary);
        out.write(reinterpret_cast<const char*>(zero.data()),zero.size());if(!out)throw std::runtime_error("Cannot write schema10 framezero fixture");
    }
    for(int i=0;i<120;++i)native_step();
    auto& c=*g_campaign;auto& e=c.st.eud95;
    c.ai_defence_floor96(c.towns[0],38,3);c.ai_defence_add96(0,0,2,37);c.ai_defence_add96(0,4,1,37);
    if(c.game_st.eud_enabled95) {
        std::copy_n("Independent96",13,e.player_names96[0].begin());e.player_names96[0][13]=0;
        e.text_bytes96[0][7*218]='T';e.text_index96[0]=7;e.text_deadlines96[0][7]=100000;
        c.eud95_write(0x58d740u,0x1234abcd);c.eud95_write(0x58dc3cu,0xabcd1234);
        // Valid authored overlays against actual imported assets, including a
        // raw PTEx byte which must not be normalized into bool during decode.
        c.eud95_write_bytes(0x58ce24u,0x5a,1);
        const uint32_t wire=c.eud95_read(0x68c204u);
        c.eud95_write_bytes(wire+6,c.eud95_read_bytes(wire+14,4),4);
        c.eud95_write_bytes(wire+10,c.eud95_read_bytes(wire+18,4),4);c.eud96_finish_graphics96();
        const uint32_t first_text=c.eud95_read_bytes(0x73000002u,2);
        c.eud95_write_bytes(0x73000000u+first_text,'Z',1);
        const uint32_t ai_index=c.eud95_read(0x74000000u);
        c.eud95_write_bytes(0x74000000u+ai_index+12,c.eud95_read_bytes(0x74000000u+ai_index+12,4)^1u,4);
        c.eud95_validate_restore();
    }
    std::ofstream flags(std::string(argv[3])+".techflags");
    for(const auto& tech:c.game_st.tech_types.vec)flags<<tech.flags<<'\n';
    if(!flags)throw std::runtime_error("Cannot export original96 technology flag baseline");
    g_ui->rep.player_name="Old local recorder, not a shared host";
    if(c.game_st.eud_enabled95){e.speed_intervals97[6]=21;e.game_brightness97=0xabcde01fu;}
    auto bytes=save_game();if(bytes.size()<16||bytes[8]!=10)throw std::runtime_error("Baseline did not export schema10");
    std::ofstream save(argv[3],std::ios::binary);save.write(reinterpret_cast<const char*>(bytes.data()),bytes.size());
    if(!save)throw std::runtime_error("Cannot write independent schema10 fixture");
    std::ofstream next(std::string(argv[3])+".continuation");
    for(int i=0;i<241;++i){next<<c.st.current_frame<<' '<<legacy_digest98()<<' '<<bwgame::sim_checksum(c.st)<<'\n';if(i<240)native_step();}
    if(!next)throw std::runtime_error("Cannot write schema10 continuation proof");
    close_game();std::cout<<"PASS independent unchanged97 schema10 save and240-frame canonical continuation\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}}
