#pragma once
#define main integration89_main
#include "native_ums_integration89.cpp"
#undef main

static void start222() {
    close_game();
    open_archive(3,"app/src/main/assets/native/weave.scx");
    g_skirmish_expansion=true;
    mp_slot slot{0,race_t::zerg};
    init_game(640,480,0,&slot,1,false,1);
    need89(g_campaign!=nullptr,"scenario runtime missing");
    g_campaign->melee_ai=false;
    g_campaign->threads.clear();
    g_ui->rep_on=false;
    g_ui->competitive=false;
}

static unit_t* place222(UnitTypes type,int owner) {
    const auto* ut=g_ui->get_unit_type(type);
    for (int y=128;y<int(g_ui->game_st.map_height)-128;y+=96) {
        for (int x=128;x<int(g_ui->game_st.map_width)-128;x+=96) {
            const xy pos{x,y};
            if (!g_ui->unit_type_can_fit_at(ut,pos)) continue;
            bool occupied=false;
            for (auto* u:g_ui->find_units(g_ui->square_at(pos,64))) occupied|=!g_ui->unit_dying(u);
            if (!occupied) if (auto* u=g_ui->create_initial_unit(ut,pos,owner)) return u;
        }
    }
    throw std::runtime_error("could not place fixture unit");
}
static void run222(int owner,std::initializer_list<uint8_t> bytes,rect area,int town=0) {
    auto& script=g_campaign->scripts[0];
    script={uint8_t(5+bytes.size()),0,0,0};
    script.insert(script.end(),bytes.begin(),bytes.end());
    script.push_back(36);
    campaign_ai::thread thread{};
    thread.owner=owner; thread.pc=4; thread.script_area197=area; thread.pos=(area.from+area.to)/2;
    thread.town_index=town;thread.has_town197=true;
    g_campaign->ai_run(thread);
    need89(thread.done && g_campaign->ai_error.empty(),"script did not complete");
}
