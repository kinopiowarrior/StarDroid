// Actual interpreter and paid native production. No mocked AI implementation.
#define main integration89_main
#include "native_ums_integration89.cpp"
#undef main
#ifndef AI158_BASELINE
#include "native_ai_wait158.h"
#include "native_ai_attack158.h"
#endif

static void match158(int race,bool expansion,int frames,bool attrition=false) {
    close_game();open_archive(3,"app/src/main/assets/native/weave.scx");
    int races[8]={1,race},slots[8]={1,2};configured_init(640,480,0,races,slots,3,expansion,false,false);
    g_ui->competitive=false;
    // An invulnerable human base keeps this bounded AI observation running;
    // AI resource income, prerequisites, spending and production are unmodified.
    for(auto* u:ptr(g_ui->st.player_units[0]))g_ui->u_set_status_flag(u,unit_t::status_flag_invincible);
    int lost=0;const int producer=race==0?135:race==1?111:160;bool destroyed=false,rebuilt=false;int afterLoss=0;
    for(int f=0;f<frames;f++) {
        native_step();
        // Controlled enemy attrition releases existing army/supply caps using
        // real native deaths. It never grants resources or advances the script.
        if(attrition&&f%240==0){a_vector<unit_t*> dead;for(auto* u:ptr(g_ui->st.player_units[1]))
            if(!g_ui->unit_dying(u)&&!g_ui->ut_building(u)&&!g_ui->ut_worker(u)&&!g_ui->ut_turret(u)
                &&(u->unit_type->ground_weapon||u->unit_type->air_weapon||g_ui->unit_is(u,UnitTypes::Zerg_Lurker))
                &&g_ui->xy_length(u->position-g_campaign->towns[1].center)>600)dead.push_back(u);
            for(auto* u:dead){g_ui->kill_unit(u);++lost;}
            // Also model occasional enemy raids after the first launch. A
            // passively invulnerable opponent otherwise leaves the entire new
            // army at200 supply while a stock train waits for another type.
            if(f%2400==0&&g_campaign->towns[1].attacks>0){int raided=0;for(auto* u:ptr(g_ui->st.player_units[1]))
                if(!g_ui->unit_dying(u)&&!g_ui->ut_building(u)&&!g_ui->ut_worker(u)&&!g_ui->ut_turret(u)
                    &&(u->unit_type->ground_weapon||u->unit_type->air_weapon)&&g_ui->xy_length(u->position-g_campaign->towns[1].center)<=600){g_ui->kill_unit(u);++lost;if(++raided==3)break;}}}
        if(attrition&&f==30000){for(auto* u:ptr(g_ui->st.player_units[1]))if(!g_ui->unit_dying(u)&&int(u->unit_type->id)==producer){g_ui->kill_unit(u);destroyed=true;break;}afterLoss=g_campaign->ai_count(1,producer,true);}
        if(destroyed&&f>30000&&g_campaign->ai_count(1,producer,true)>afterLoss)rebuilt=true;
        if(f%5000==4999) {
            std::cout<<"MATCH race="<<race<<" expansion="<<expansion<<" frame="<<f+1<<" attacks="<<g_campaign->towns[1].attacks<<" towns="<<g_campaign->extra_towns[1].size()<<" minerals="<<g_ui->st.current_minerals[1]<<" gas="<<g_ui->st.current_gas[1]<<" units=";
            for(int i=0;i<228;i++)if(g_ui->st.unit_counts[1][UnitTypes(i)])std::cout<<i<<":"<<g_ui->st.unit_counts[1][UnitTypes(i)]<<",";
            std::cout<<" threads=";for(auto& t:g_campaign->threads)if(t.owner==1)std::cout<<t.pc<<":"<<int(g_campaign->scripts[t.file][t.pc])<<",";std::cout<<"\n";
        }
    }
    need89(g_campaign->ai_error.empty(),"Imported Original script errored");
    const int depots=int(g_campaign->ai_depots(1).size());
    if(attrition){need89(lost>0&&g_campaign->towns[1].attacks>=2,"Original did not launch replacement attacks after army losses");need89(depots>=2,"Original never completed an expansion depot");need89(destroyed&&rebuilt,"Original failed to rebuild its destroyed production building");}
    std::cout<<"RESULT {\"race\":"<<race<<",\"expansion\":"<<expansion<<",\"frames\":"<<frames<<",\"attrition\":"<<attrition<<",\"attacks\":"<<g_campaign->towns[1].attacks<<",\"depots\":"<<depots<<",\"lost\":"<<lost<<",\"rebuilt\":"<<rebuilt<<"}\n";
    auto& a=*g_campaign;std::cout<<"POLICY attacks="<<a.region_policy112s[1].attack_phase<<" default="<<a.request_policies112[1].default_build<<" wanted="<<a.request_policies112[1].wanted_unit<<"\n";
    for(auto* u:ptr(a.st.player_units[1]))if(a.ut_building(u)||a.ut_worker(u)){
      std::cout<<"UNIT type="<<int(u->unit_type->id)<<" pos="<<u->position.x<<","<<u->position.y<<" order="<<int(u->order_type->id)<<" secondary="<<int(u->secondary_order_type->id)<<" complete="<<a.u_completed(u)<<" local="<<a.ai_local(1,u)<<" disabled="<<a.unit_is_disabled(u)<<" queue=";
      for(auto* t:u->build_queue)std::cout<<int(t->id)<<",";
      std::cout<<" current="<<(u->current_build_unit?int(u->current_build_unit->unit_type->id):-1)<<" target="<<u->order_target.pos.x<<","<<u->order_target.pos.y<<"\n";
    }
    for(int type:{5,7,30,41,64,160})std::cout<<"COUNT "<<type<<" actual="<<a.ai_owned_count112(1,type)<<" complete="<<a.ai_owned_count112(1,type,true)<<" goal="<<a.ai_build_count(1,type)<<" limit="<<a.towns[1].limits[type]<<" allowed="<<a.game_st.unit_type_allowed[1][UnitTypes(type)]<<"\n";
    for(int i=0;i<int(a.extra_towns[1].size())+1;i++){campaign_ai::town_scope scope(a,1,i);std::cout<<"TOWN "<<i<<" center="<<a.ai_town(1).center.x<<","<<a.ai_town(1).center.y<<" goals=";for(auto r:a.ai_town(1).builds)std::cout<<r.type<<":"<<r.amount<<",";std::cout<<"\n";}

}
int main(int argc,char**argv){try{
    std::cout.setf(std::ios::unitbuf);need89(argc>=2,"CORE_DIR [race expansion frames]");core89(argv[1]);
    #ifndef AI158_BASELINE
    if(argc==2){wait_force158();attack_regressions158();}
#endif
    if(argc>=5)match158(atoi(argv[2]),atoi(argv[3]),atoi(argv[4]),argc>=6);
    close_game();return 0;
}catch(const std::exception&e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
