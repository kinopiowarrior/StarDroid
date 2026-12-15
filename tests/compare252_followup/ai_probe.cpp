// Compare script dispatch on the ordinary campaign interpreter. No game ticks
// between dispatches, so the fixture can release exactly one wait at a time.
#include <iostream>
#include <fstream>
#include "../native/runtime.cpp"
using namespace bwgame;
static void check(bool ok,const char* s){if(!ok)throw std::runtime_error(s);}
int main(int argc,char**argv)try {
    check(argc==3,"ai_probe DATA OUT.tsv");
    std::string root=argv[1];
    open_archive(0,root+"/StarDat.mpq");open_archive(1,root+"/BrooDat.mpq");
    open_archive(2,root+"/patch_rt.mpq");open_archive(3,root+"/BroodWar.mpq");
    openbw_init_campaign(640,480,510);
    auto& g=*g_campaign;
    check(g.ai_campaign_session137() && !g.melee_ai && g.retail_ai225() && !g.hard_campaign_ai217,"default campaign required");
    std::ofstream out(argv[2]);
    out<<"op\tcondition\tnative_delay\n";
    const int p=2;
    g.st.players[p].controller=player_t::controller_computer_game;
    for(auto& v:g.st.alliances[p])v=1;
    auto probe=[&](int op,int condition){
        g.towns={};g.extra_towns={};g.region_policy112s={};g.regions112={};
        g.threads.clear();g.spawned.clear();g.readiness224={};g.ai_clock=1;
        auto& r=g.ai_region112(p,1);
        if(op==14){
            if(condition==1)g.readiness224[p]=g.accepted224;
            if(condition>=2){g.region_policy112s[p].target_region=1;r.state=condition;}
        }
        if(op==15&&condition)g.readiness224[p]=g.secure224;
        if(op==71&&condition)g.readiness224[p]=g.upgrades224;
        if(op==18||op==53)r.flags=condition;
        if(op==99)r.state=condition;
        g.scripts[0]={9,0,0,0,uint8_t(op),2,120,0,36};
        campaign_ai::thread t;t.owner=p;t.pc=4;t.has_town197=true;t.pos={320,320};
        t.script_area197=g.square_at(t.pos,1);
        int i=0;
        for(;i<64;++i){
            g.ai_run(t);
            check(g.ai_error.empty(),g.ai_error.c_str());
            if(t.pc!=4)break;
            g.readiness224[p]=g.secure224|g.upgrades224|g.accepted224;
            g.ai_region112(p,1).flags=0;g.ai_region112(p,1).state=0;
            ++g.ai_clock;
        }
        check(t.pc==8 && !t.done,"wait did not advance");
        out<<op<<"\t"<<condition<<"\t"<<i<<"\n";
    };
    for(int condition:{0,1,7,8,9})probe(14,condition);
    for(int op:{15,71})for(int condition:{0,1})probe(op,condition);
    for(int op:{18,53})for(int flag:{0,1,2,4,8,16,18,32,64})probe(op,flag);
    for(int state=0;state<=12;++state)probe(99,state);
    out.close();check(out.good(),"write failed");close_game();return 0;
}catch(const std::exception& ex){std::cerr<<ex.what()<<"\n";return 1;}
