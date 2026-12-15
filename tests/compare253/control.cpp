// Build this file against each tree. No game data or saved worlds are distributed.
#include "../native/runtime.cpp"
#include <iostream>
#include <fstream>
using namespace bwgame;
int main(int argc,char** argv)try {
    if(argc!=4)throw std::runtime_error("control DATA MAP OUTPUT");
    std::string data=argv[1];
    open_archive(0,data+"/StarDat.mpq");open_archive(1,data+"/BrooDat.mpq");open_archive(2,data+"/patch_rt.mpq");
    std::ofstream out(argv[3]);
    out<<"difficulty,first,second,frame,hash\n";
    for(int level=0;level<4;++level)for(int a=0;a<3;++a) {
        close_game();open_archive(3,argv[2]);
        int races[8]={a,(a+1)%3},slots[8]={2,2};
        configured_init(640,480,0,races,slots,level,true,false,false,nullptr,false,false,false,nullptr,nullptr,0,0,24,0,0,true);
        if(!g_campaign||!g_campaign->melee_ai||g_campaign->melee_ai_level!=level||!g_ui->observer159)
            throw std::runtime_error("unexpected skirmish configuration");
        for(int step=1;step<=18000&&!g_ui->outcome;++step) {
            native_step();
            if(!g_campaign->ai_error.empty())throw std::runtime_error(g_campaign->ai_error.c_str());
            if(step%120==0||g_ui->outcome)
                out<<level<<','<<a<<','<<(a+1)%3<<','<<g_ui->st.current_frame<<','<<([]{bool was=net_active;net_active=true;auto hash=net_hash();net_active=was;return hash;})()<<'\n';
        }
        out.flush();
    }
    out.close();if(!out.good())throw std::runtime_error("control write failed");
    close_game();return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<"\n";return 1;}
