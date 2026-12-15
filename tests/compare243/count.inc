static int census(char**argv){
#include "compare236/init.inc"
    configure243(g, argv[3]);
    g.set_volume(0);
    for(int mode=0;mode<6;++mode){
        auto prepare=[&](){
            int controllers[]={2,1,2,2,3,7,0,8,0,0,0,7};
            for(int p=0;p<12;++p){
                auto& pl=g.st.players[p];
                pl.controller=mode==1&&p<8 ? 2:controllers[p];
                pl.force=p%4+1;
                pl.victory_state=(mode==2&&p==1)?1:(mode==2&&p==2)?2:0;
                for(int q=0;q<12;++q)g.st.alliances[p][q]=(p==q)?2:((p+q)%3);
                int v=mode==3?0:mode==4?(p==0?0x7ffffffe:1):mode==5?(p==0?0:1):(1<<p);
                int x=p<8?v:0;
                g.st.current_minerals[p]=x;g.st.current_gas[p]=x;
                g.st.total_minerals_gathered[p]=x;g.st.total_gas_gathered[p]=x;
                g.st.unit_score[p]=x;g.st.building_score[p]=x;g.score_kills[p]=x;g.score_razings[p]=x;
                g.scores[p]={};g.scores[p][7]=x;
                for(int k:{0,37,106,229,230,231,232}){
                    if(p<8)g.kills[p][k]=x;
                    g.deaths[p][k]=v;
                }
            }
        };
        prepare();
        for(int owner:{0,1,2,3})for(int selector=0;selector<=26;++selector){
            if(selector==12||(selector>=22&&selector<26))continue;
            for(int type:{4,5,14,15,21,8,18,9,19,10,20}){
                if(type>=8&&type!=14&&type!=15&&type!=21&&selector!=13)continue;
                for(int part:{0,1,2,3,4,5,6,7,37,106,229,230,231,232}){
                    int kind=type==5||type==15||type==8||type==18;
                    if(kind?(part>0&&part<=7):part>=(type==14?1:type==21||type==9||type==19?8:3))continue;
                    auto c=cond(type,kind?part:0,0,0,selector,kind?0:part);
                    uint32_t count=0;
                    if(type==8||type==9||type==10||type>=16&&type<=20)count=test(c,owner);
                    else for(unsigned shift=32;shift--;){
                        uint32_t val=count|(1u<<shift);c.count_n=bits(val);
                        if(test(c,owner))count=val;
                    }
                    printf("T %d %d %d %d %d %u\n",mode,owner,selector,type,part,count);
                }
            }
        }
        for(int owner:{0,2})for(int selector=0;selector<=26;++selector){
            if(selector==12||(selector>=22&&selector<26))continue;
            for(int type:{26,27,45})for(int part:{0,1,2,3,4,5,6,7,37,106,229,230,231,232}){
                if(type==45?(part>0&&part<=7):part>=(type==26?3:8))continue;
                for(int op=7;op<=9;++op){
                    prepare();
                    uint32_t n=mode==4?0xffffffffu:13;
                    execute(act(type,selector,part,n,op),owner);
                    printf("A %d %d %d %d %d %d %u",mode,owner,selector,type,part,op,n);
                    for(int p=0;p<12;++p){
                        if(type==45) printf(" %u",unsigned(g.deaths[p][part]));
                        if(type==26)printf(" %u %u %u %u",unsigned(g.st.current_minerals[p]),unsigned(g.st.current_gas[p]),unsigned(g.st.total_minerals_gathered[p]),unsigned(g.st.total_gas_gathered[p]));
                        if(type==27)for(int s:{1,2,4,5,7})printf(" %u",g.scenario_score(p,s));
                    }
                    puts("");
                }
            }
        }
    }
    return 0;
}
