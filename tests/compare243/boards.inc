// Compare the full ranked scoreboard text, including ties, computer eligibility,
// high-bit values and per-category deficits. Keep the player number and amount.
static int boards243(char** argv) {
#include "compare236/init.inc"
    configure243(g,argv[3]);
    g.set_volume(0);
    for (int m=0;m<24;++m) {
        auto val=[&](unsigned p,unsigned key) -> uint32_t {
            unsigned r=(p+3)*(key+7)*(m+19);
            switch(m%6) {
              case 0:return 0;
              case 1:return r%4;
              case 2:return r%127;
              case 3:return p==1?0xffffffffu:r%128;
              case 4:return r*2654435761u;
              default:return p%2?0x80000000u:0x7fffffffu;
            }
        };
        for (int p=0;p<8;++p) {
            int ctrls[]={2,1,2,2,3,7,0,8};
            auto& pl=g.st.players[p];
            pl.controller=m/6==1?2:ctrls[p];
            pl.victory_state=m/6==2 && (p==1||p==2)?p:0;
            if(m/6==3)pl.controller=p==1?1:p==3?2:0;
            g.st.current_minerals[p]=bits(val(p,0));g.st.current_gas[p]=bits(val(p,1));
            g.st.unit_score[p]=bits(val(p,2));g.st.building_score[p]=bits(val(p,3));
            g.score_kills[p]=bits(val(p,4));g.score_razings[p]=bits(val(p,5));g.scores[p][7]=bits(val(p,6));
            for(int k:{0,37,106,229,230,231,232}) {
                g.kills[p][k]=bits(val(p,k+7));
                if(k<228)g.st.completed_unit_counts[p][U(k)]=val(p,k+14)%128;
            }
            g.st.completed_non_building_counts[p]=val(p,244)%128;
            g.st.completed_building_counts[p]=val(p,245)%128;
            g.st.completed_factory_counts[p]=val(p,246)%128;
        }
        for(int cpu:{0,1}) {
            execute(act(32,0,0,0,cpu?4:5));
            for(int type:{17,19,20,21,33,35,36,37,40})for(int k:{0,1,2,3,4,5,6,7,37,106,229,230,231,232}){
                int base=type>=33?type-16:type;
                if (type==40 ? k!=0 : (base==17||base==20) ? k>0&&k<=7 : k>=(base==19?3:8))continue;
                unsigned goal=type>=33?(m%6<3?50u:m%6==3?0x80000000u:0xffffffffu):0u;
                auto board=act(type,0,k,goal);board.string_index=1;execute(board);
                auto text=g.scenario_leaderboard_text(0);
                const char* s=text.c_str();
                printf("B %d %d %d %d %u",m,cpu,type,k,goal);
                int p,color;unsigned value;
                while((s=strchr(s,'\n'))) {
                    ++s;
                    check(sscanf(s,"%d\t%d\t%u",&p,&color,&value)==3,"Malformed ranking row");
                    printf(" %d %u",p,value);
                }
                puts("");
            }
        }
    }
    return 0;
}
