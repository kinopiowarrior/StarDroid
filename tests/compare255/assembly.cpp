// Run in the test-only observer tree from observe.py.
#define main batch_main
#include "play.cpp"
#undef main
using namespace bwgame;
int main(int argc,char**argv)try {
    check(argc==2,"assembly DATA");
    const std::string data=argv[1];
    recording=false;
    open_archive(0,data+"/StarDat.mpq");open_archive(1,data+"/BrooDat.mpq");
    open_archive(2,data+"/patch_rt.mpq");open_archive(3,data+"/BroodWar.mpq");
    openbw_init_campaign(640,480,401);openbw_set_external_cursor(1);
    auto& g=*g_campaign;
    g.set_volume(0);
    // Optional isolated check. Remove one trainee at a time from the
    // selection scan, without advancing the simulation. Restore the
    // pointers before closing this test world.
    if(std::getenv("SD_PROJECT_TRAINEES")){
        for(int t=0;t<1883;++t)native_step();
        auto& plan=g.region_policy112s[0];
        auto& group=g.ai_town(0,plan.attack_town).attackers;
        check(plan.attack_phase==1 && g.towns[0].wave[0]==4 && group.empty(),"changed first wave");
        std::vector<std::pair<unit_t*,sprite_t*>> pending;
        for(auto* u:ptr(g.st.player_units[0]))if(u->sprite && !g.unit_dying(u) &&
            g.unit_is(u,UnitTypes::Terran_Marine) && !g.u_completed(u))pending.push_back({u,u->sprite});
        check(pending.size()==4,"unexpected trainee count");
        std::cout<<"training,assigned,ready\n";
        for(int n=4;n>=0;--n) {
            for(int k=n;k<4;++k)pending[k].first->sprite=nullptr;
            const bool filled=g.campaign_gather253(0,true);
            for(auto& v:pending)v.first->sprite=v.second;
            const bool ready=g.campaign_gather253(0,false);
            check(int(group.size())==4-n && filled==ready && ready==(n==0),"incorrect military headcount");
            std::cout<<n<<","<<group.size()<<","<<ready<<"\n";
        }
        close_game();return 0;
    }
    auto& policy=g.region_policy112s[0];
    auto& main=g.towns[0];
    int previous_phase=0,previous_count=0;
    bool gathering=false;
    std::cout<<"frame,phase,stage,requested,training_before,assigned,player_visit\n";
    for(int tick=1;tick<=3800;++tick){
        const bool visit=g.ai_clock+1>=g.next_town_update223 && g.town_update_owner223==7;
        // The guard manager can start new trainees later in this tick.
        // Take the production sample before the attack manager visits.
        int training=0;
        for(auto* u:ptr(g.st.player_units[0]))if(u->sprite && !g.unit_dying(u) &&
            g.unit_is(u,UnitTypes::Terran_Marine) && !g.u_completed(u))++training;
        native_step();
        check(!g.outcome && g.ai_error.empty(),"mission ended unexpectedly");
        const int phase=policy.attack_phase;
        const auto& group=g.ai_town(0,policy.attack_town).attackers;
        int count=int(group.size());
        if(!phase&&!gathering)continue;
        gathering=true;
        if(phase!=previous_phase||count!=previous_count||visit){
            std::cout<<tick<<","<<phase<<","<<policy.staging_region<<","<<main.wave[0]<<","
                     <<training<<","<<count<<","<<visit<<"\n";
            if(phase==1 && count>previous_count){
                check(visit,"called up outside owner visit");
                check(count<=std::max(previous_count,main.wave[0]-training),"counted unfinished recruit twice");
            }
        }
        previous_phase=phase;previous_count=count;
        if(!phase)break;
    }
    check(gathering&&!previous_phase,"first wave did not clear");
    close_game();return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<"\n";return 1;}
