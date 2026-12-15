static int awards243(char**argv){
#include "compare236/init.inc"
    configure243(g, argv[3]);
    g.set_volume(0);
    auto* v=make(U::Terran_Marine,1,{1104,960});
    int slot=1;
    for(int state=0;state<8;++state)for(int i=0;i<228;++i){
        g.st.players[0].controller=state==3?10:state==4?11:2;
        g.st.players[0].victory_state=state==2?1:0;
        int attacker=state==5?1:state==6?-1:0;
        v->unit_type=g.get_unit_type(U(i));
        v->status_flags=1u|(state==1?0x40000000u:0u);
        v->hp=v->unit_type->hitpoints;
        g.kills={};g.deaths={};g.counted_deaths.clear();g.scored_losses.clear();
        g.score_killed={};g.score_razed={};g.score_kills={};g.score_razings={};g.score_lost={};g.score_buildings_lost={};
        g.st.players[slot].controller=2;
        v->owner=(state==7?11:slot);
        g.on_scenario_kill(attacker,v);
        g.on_kill_unit(v);
        printf("K %d %d %u",state,i,unsigned(v->status_flags));
        for(int k:{i,229,230,231,232}){
            printf(" %u %u",g.scenario_kill_count95(0,k),k==229?unsigned(g.deaths[v->owner][230]+g.deaths[v->owner][231]):unsigned(g.deaths[v->owner][k]));
        }
        printf(" %u %u",unsigned(g.score_kills[0]),unsigned(g.score_razings[0]));
        auto score=act(20,0,229);score.string_index=1;execute(score);
        unsigned board=g.scenario_board_value(g.scenario_boards[0],0);
        score.type=36;score.group2_n=3;execute(score);
        printf(" %u %u %d %d %d %d %d",board,unsigned(g.scenario_board_value(g.scenario_boards[0],0)),
            int(test(cond(5,229,1,10,0))),int(test(cond(8,229),2)),int(test(cond(18,229),0)),
            int(test(cond(15,i,1,10,17))),int(test(cond(15,229,1,10,17))));
        printf(" %u %u %u %u\n",unsigned(g.score_razed[0]),unsigned(g.score_buildings_lost[v->owner]),
               unsigned(g.score_killed[0]),unsigned(g.score_lost[v->owner]));
    }
    return 0;
}
