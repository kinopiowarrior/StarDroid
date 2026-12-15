// Export local inputs at Omega's first simultaneous attack_do. No app edits.
#include <iostream>
#include <fstream>
#include <set>
#include "../native/runtime.cpp"
using namespace bwgame;
static void check(bool ok,const char* s){if(!ok)throw std::runtime_error(s);}
#include "compare246/terrain.h"
int main(int argc,char**argv)try{
    check(argc==3,"omega DATA PREFIX");
    std::string root=argv[1],prefix=argv[2];
    open_archive(0,root+"/StarDat.mpq");open_archive(1,root+"/BrooDat.mpq");
    open_archive(2,root+"/patch_rt.mpq");open_archive(3,root+"/BroodWar.mpq");
    openbw_init_campaign(640,480,510);openbw_set_external_cursor(1);
    auto& g=*g_campaign;g.set_volume(0);
    check(g.ai_campaign_session137() && !g.melee_ai && g.retail_ai225() && !g.hard_campaign_ai217,"expected default campaign");
    while(g.ai_clock<1807&&g.st.current_frame<2000)native_step();
    check(g.ai_clock==1807 && g.ai_error.empty(),"unexpected campaign state");
    write_terrain(g,(prefix+".map").c_str());
    std::ofstream out(prefix+".inputs");
    int count=0;
    for(const auto& t:g.threads)if(t.wake==1808 && g.scripts[t.file][t.pc]==14){
        int p=t.owner;auto& plan=g.region_policy112s[p];
        for(int n:g.towns[p].wave)check(n==0,"nonempty attack");
        check(plan.target_region<0 && !plan.attack_phase && !(g.readiness224[p]&g.accepted224),"prior target");
        out<<"player "<<p<<" "<<t.pc<<" "<<t.pos.x<<" "<<t.pos.y<<" "<<g.ai_campaign_flag223(p);
        for(int a=0;a<12;++a)out<<" "<<int(g.st.alliances[p][a]);
        out<<"\n";
        for(const auto& r:g.regions112[p])out<<"region "<<p<<" "<<r.region<<" "<<int(r.state)<<" "<<r.flags<<"\n";
        ++count;
    }
    check(count==3,"missing dispatch");
    std::set<const unit_t*> seen;
    auto write_unit=[&](const unit_t* u,bool listed){
        if(!u->sprite || !seen.insert(u).second)return;
        out<<"unit "<<listed<<" "<<int(u->owner)<<" "<<int(u->sprite->owner)<<" "<<int(u->unit_type->id)
           <<" "<<int(u->order_type->id)<<" "<<u->sprite->position.x<<" "<<u->sprite->position.y
           <<" "<<uint32_t(u->status_flags)<<" "<<uint32_t(u->detected_flags)<<"\n";
    };
    for(auto* u:ptr(g.st.visible_units))write_unit(u,true);
    for(int p=0;p<12;++p)for(auto* u:ptr(g.st.player_units[p]))write_unit(u,false);
    native_step();
    for(auto& t:g.threads)if(t.wake==1839 && g.scripts[t.file][t.pc]==14){
        out<<"retry "<<t.owner<<" "<<t.pc<<" "<<t.wake<<" "<<g.region_policy112s[t.owner].target_region<<"\n";
        --count;
    }
    check(count==0 && g.ai_clock==1808,"unexpected native retry");
    out.close();check(out.good(),"snapshot write failed");close_game();return 0;
}catch(const std::exception& ex){std::cerr<<ex.what()<<"\n";return 1;}
