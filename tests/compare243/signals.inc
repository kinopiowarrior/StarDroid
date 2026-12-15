static int signals243(char** argv) {
#include "compare236/init.inc"
    configure243(g,argv[3]);
    for(unsigned start:{0u,1u,59u,3600u,359998u,359999u})for(int op:{7,8,9})
    for(unsigned amount:{0u,1u,60u,359998u,359999u,360000u,0x7ffffffeu,0x7fffffffu,0x80000000u,0x80000001u,0xfffffffeu,0xffffffffu}) {
        g.countdown_ms=int(start*1000);
        auto timer=act(14,0,0,0,op);timer.time_n=bits(amount);execute(timer);
        printf("D %u %d %u %u",start,op,amount,unsigned(g.countdown_ms/1000));
        for(int cmp:{0,1,10})printf(" %d",int(test(cond(1,0,amount,cmp))));
        puts("");
    }
    for(unsigned i=0;i<256;++i)for(int start:{0,1})for(int op:{4,5,6,11}) {
        const unsigned seed=2654435761u*(1+i+start*256);
        g.st.lcg_rand_state=seed;
        g.switches[i]=start;
        execute(act(13,0,0,i,op));
        printf("V %u %d %d %u %d %u %d %d\n",i,start,op,seed,int(g.switches[i]),unsigned(g.st.lcg_rand_state),
               int(test(cond(11,0,0,2,13,i))),int(test(cond(11,0,0,3,13,i))));
    }
    return 0;
}
