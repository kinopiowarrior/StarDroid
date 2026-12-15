// Probe real Omega geometry and compare with the local 1.16.1 calls in pc_manager.py.
#include "../native/runtime.cpp"
#ifndef COMBINED253
#include "checkpoint.h"
#endif
#include <fstream>
#include <iostream>
using namespace bwgame;
static void ensure(bool ok,const char* what){if(!ok)throw std::runtime_error(what);}
int main(int argc,char** argv)try{
    ensure(argc==3,"manager DATA CSV");
    std::string data=argv[1];std::ofstream out(argv[2]);
    open_archive(0,data+"/StarDat.mpq");open_archive(1,data+"/BrooDat.mpq");
    open_archive(2,data+"/patch_rt.mpq");open_archive(3,data+"/BroodWar.mpq");
    openbw_init_campaign(640,480,510);openbw_set_external_cursor(1);
    auto& g=*g_campaign;g.set_volume(0);
    while(g.ai_clock<1807&&g.st.current_frame<2000)native_step();
    ensure(g.campaign_attacks253()&&g.ai_clock==1807&&g.ai_error.empty(),"unexpected mission state");
    std::ofstream sweep(std::string(argv[2])+".sweep");
    sweep<<"owner,stage,goal,release,resume\n";
    auto start=save_game();
    const auto classic=g.scripts[0];
    std::vector<campaign_ai::thread> checks;
    for(auto t:g.threads)if(t.wake==1808&&g.scripts[t.file][t.pc]==14)checks.push_back(t);
    ensure(checks.size()==3,"missing opening calls");
    out<<"owner,seed,wave,elapsed,opcode,stage,goal,start,after,goalState,resumed,delay\n";
    for(const auto& script:checks) {
        int p=script.owner;
        auto trial=[&](uint32_t seed,int wave,int elapsed,int op) {
            restore_game(start);
            g.st.lcg_rand_state=seed;g.ai_clock=1808;
            if(wave)g.towns[p].wave[wave-1]=1;
            g.scripts[0]={9,0,0,0,uint8_t(op),2,120,0,36};
            auto t=script;t.file=0;t.pc=4;
            g.ai_run(t);
            auto& plan=g.region_policy112s[p];
            ensure(plan.staging_region>0&&plan.target_region>0,"selection failed");
            int stage=plan.staging_region,goal=plan.target_region;
            int before=g.ai_drop_region_state223(p,stage);
            ensure(t.pc==(op==14?4:8),"wrong first dispatch");
            ensure(g.ai_town(p,plan.attack_town).attackers.empty(),"expected an unfilled party");
            // Exercise a single region visit at the specified timer value, independent of sweep cadence.
            // Keep ordinary starts positive. Quick attacks backdate by 175 game seconds.
            const int expectedAge=elapsed+(op==100?175:0);
            ensure(plan.started==1808-(op==100?175*16:0),"wrong dispatch timer");
            if(op!=100)g.ai_clock+=elapsed*16;
            while(!g.campaign_region_due253(p,stage))++g.ai_clock;
            plan.started=g.ai_clock-expectedAge*16;
            g.campaign_attack_tick253(p);
            int after=g.ai_drop_region_state223(p,stage),goal_state=g.ai_drop_region_state223(p,goal);
            int delay=0;
            for(g.ai_clock=1808;delay<31&&t.pc==4;) {
                ++g.ai_clock;++delay;g.ai_run(t);
            }
            ensure(g.ai_error.empty(),"dispatch error");
            out<<p<<','<<seed<<','<<wave<<','<<elapsed<<','<<op<<','<<stage<<','<<goal<<','<<before<<','
               <<after<<','<<goal_state<<','<<int(t.pc==8)<<','<<delay<<'\n';
            g.scripts[0]=classic;
        };
        for(uint32_t seed:{0u,1u,123456789u,0xdeadbeefu})trial(seed,0,0,14);
        // Type 10 is absent on both sides. Stored wave slots in the PC are one-based.
        for(int elapsed:{0,179,180})trial(0,11,elapsed,14);
        trial(0,0,0,13);
        trial(0,11,0,13);
        for(int elapsed:{4,5})trial(0,11,elapsed,100);
        restore_game(start);
        g.st.lcg_rand_state=0;
        g.scripts[0]={9,0,0,0,14,2,120,0,36};
        auto timed=script;timed.file=0;timed.pc=4;
        int release=0,resume=0;
        for(int tick=1808;tick<=1900;++tick) {
            g.ai_clock=tick;
            if(timed.wake<=tick)g.ai_run(timed);
            if(timed.pc==8){resume=tick;break;}
            g.campaign_attack_tick253(p);
            if(!release&&g.region_policy112s[p].attack_phase==2)release=tick;
        }
        const auto plan=g.region_policy112s[p];
        ensure(release&&resume&&!g.ai_error.size(),"missed scheduled region sweep");
        sweep<<p<<','<<plan.staging_region<<','<<plan.target_region<<','<<release<<','<<resume<<'\n';
        g.scripts[0]=classic;
        restore_game(start);
        for(auto& a:g.st.alliances[p])a=1;
        auto no_enemy=script;g.ai_clock=1808;
        g.scripts[0]={9,0,0,0,14,2,120,0,36};no_enemy.pc=4;no_enemy.file=0;
        g.ai_run(no_enemy);g.scripts[0]=classic;
        ensure(no_enemy.pc==8&&g.region_policy112s[p].staging_region==-1,"no-enemy case stalled");
    }
    sweep.close();ensure(sweep.good(),"sweep write failed");
    out.close();ensure(out.good(),"write failed");
    restore_game(start);native_step();
    auto pending=stable_save253();restore_game(pending);ensure(save_game()==pending,"changed pending snapshot");
    auto run=[&](){
        for(int i=0;i<3200&&!g_ui->outcome;++i)native_step();
        ensure(g.ai_error.empty(),"interpreter failed");
        for(auto t:checks) {
            int waves=0;
            for(size_t k=0;k<=g.extra_towns[t.owner].size();++k)waves+=g.ai_town(t.owner,int(k)).attacks;
            ensure(waves>0,"opening wave failed to launch");
        }
        return ([]{bool was=net_active;net_active=true;auto hash=net_hash();net_active=was;return hash;})();
    };
    auto first=run();restore_game(pending);
    ensure(run()==first,"pending wave diverged after reload");
    std::cout<<"PASS three launchers, all-allied controls and mid-gather restore "<<first<<"\n";
    close_game();return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<"\n";return 1;}
