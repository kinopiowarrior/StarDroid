static int flows243(char** argv) {
#include "compare236/init.inc"
    configure243(g, argv[3]);
    g.set_volume(0);
    auto* attacker=make(U::Terran_Marine,0,{960,960});
    int i=0, points=0;
    for(auto type:{U::Terran_Refinery,U::Zerg_Extractor,U::Protoss_Assimilator}) {
        auto* building=make(type,1,{1120+i*256,1088});
        g.unit_deal_damage(building,building->hp,attacker,0);
        points+=type==U::Zerg_Extractor?75:150;
        ++i;
        check(g.score_razings[0]==points,"Missing gas razing points");
        check(g.score_razed[0]==i,"Missing gas razing");
        check(g.score_buildings_lost[1]==i,"Missing gas building loss");
        check(test(cond(5,int(type),1)), "Missing specific kill");
        check(test(cond(5,229,i)), "Missing Any Unit kill");
        check(test(cond(15,int(type),1,10,1)), "Missing death");
        check(test(cond(21,0,points,10,0,5)), "Razing score trigger failed");
    }
    auto* excluded=make(U::Zerg_Cocoon,1,{1344,1408});
    g.unit_deal_damage(excluded,excluded->hp,attacker,0);
    check(test(cond(5,int(U::Zerg_Cocoon),1)), "Missing individual cocoon kill");
    check(test(cond(5,229,i)), "Cocoon counted as Men or Buildings");
    auto board=act(20,0,229); board.string_index=1; execute(board);
    check(g.scenario_board_value(g.scenario_boards[0],0)==i,"Unexpected kill leaderboard");
    board.type=36;board.group2_n=9;execute(board);
    check(g.scenario_board_value(g.scenario_boards[0],0)==9-i,"Unexpected kill goal");
    auto* neutral=make(U::Terran_Marine,11,{1248,1520});
    g.unit_deal_damage(neutral,neutral->hp,attacker,0);
    check(test(cond(15,0,1,10,17)), "All Players missed a neutral death");
    for(int m:{7,8,9}) {
        execute(act(45,11,0,9,m));
        check(test(cond(15,0,1,10,11)), "Extra death row was written");
    }
    execute(act(45,17,0,0));
    check(test(cond(15,0,1,10,17)), "Group write changed extra death row");
    execute(act(57,17,0));
    check(g.st.alliances[0][0]==1 && !g.st.alliances[0][2],"All Players made owner hostile");
    execute(act(57,13,2));
    check(g.st.alliances[0][0]==1, "Current Player changed own alliance");
    execute(act(57,1,2));
    check(g.st.alliances[0][0]==2 && g.st.alliances[0][1]==2,"Victory mode did not change");
    auto save=save_game();
    restore_game(save);
    check(g_campaign && g_campaign->stock_rules243(),"Rule lost on restore");
    check(g_campaign->score_razings[0]==375 && g_campaign->score_razed[0]==3
       && g_campaign->score_buildings_lost[1]==3,"Gas score not preserved");
    check(test(cond(15,0,1,10,17)) && test(cond(5,229,4)), "Counters lost on restore");
    check(g_campaign->st.alliances[0][0]==2 && !g_campaign->st.alliances[0][2], "Alliances not preserved");
    for(int frame=0;frame<150;++frame)native_step();
    check(g_campaign && g_campaign->score_razings[0]==375 && g_campaign->score_razed[0]==3
       && g_campaign->score_buildings_lost[1]==3,"Deferred cleanup duplicated gas losses");
    check(test(cond(15,0,1,10,17)) && test(cond(5,229,4)), "Delayed animations affected counters");
    auto before=totals243(*g_campaign);
    execute(act(27,0,1,320));
    execute(act(27,0,4,200));
    execute(act(27,0,2,600));
    execute(act(27,0,5,90,8));
    execute(act(27,0,7,3900));
    auto after=totals243(*g_campaign);
    check(after.first==520 && after.second==before.second+690-unsigned(g_campaign->st.building_score[0]),
          "End-of-game totals ignored score edits or included custom points");
    check(g_campaign->score_razed[0]==3 && g_campaign->score_buildings_lost[1]==3,
          "Map points modified actual building counts");
    auto snapshot=save_game();
    restore_game(snapshot);
    check(totals243(*g_campaign)==after,"Result points changed after restore");
    counters();
    setup();
    auto& game=*g_campaign;
    auto* marine=make(U::Terran_Marine,1,{1104,960});
    auto original=game.st.supply_used;
    check(game.trigger_give_unit_to(marine,0) && marine->owner==0,"Transfer failed");
    check(game.st.supply_used[1][1].raw_value==original[1][1].raw_value-2 &&
          game.st.supply_used[0][1].raw_value==original[0][1].raw_value+2, "Transfer gave wrong supply");
    check(game.trigger_give_unit_to(marine,1) && game.st.supply_used==original,
          "Returning unit changed supply");
    printf("PASS %d flow checks\n",checks);
    return 0;
}
