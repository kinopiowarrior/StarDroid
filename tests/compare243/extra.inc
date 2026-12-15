static int secondary243(char**argv){
#include "compare236/init.inc"
    configure243(g, argv[3]);
    g.set_volume(0);
    for(int mode=0;mode<8;++mode)for(int owner:{0,2,3,5})for(int selector=0;selector<=26;++selector){
        if(selector==12||(selector>=22&&selector<26))continue;
        for(int status=0;status<3;++status){
            int ctrl[]={2,1,2,2,3,7,0,8,0,0,0,7};
            for(int p=0;p<12;++p){
                auto& pl=g.st.players[p];pl.controller=mode>=4&&p<8?2:ctrl[p];pl.force=p%4+1;
                pl.victory_state=(mode==1&&p==1)?1:0;
                for(int q=0;q<12;++q)g.st.alliances[p][q]=(p==q?1+mode%2:(mode&2)?(p+q)%3:((p+q)%3?1+mode%2:0));
            }
            execute(act(57,selector,status),owner);
            printf("L %d %d %d %d ",mode,owner,selector,status);
            for(int p=0;p<12;++p)putchar('0'+int(g.st.alliances[owner][p]));puts("");
        }
    }
    for(int p=0;p<12;++p)g.st.alliances[0][p]=(p==1?0:1);
    auto* u=make(U::Terran_Marine,0,{960,960});
    for(int mode=0;mode<4;++mode)for(int i=0;i<228;++i){
        u->unit_type=g.get_unit_type(U(i));
        u->status_flags=1u | (g.ut_building(u)?2u:0u) | (g.ut_flyer(u)?4u:0u) | (g.ut_can_move(u)?0x20000u:0u);
        if(mode==1){if(!g.ut_flying_building(u))continue;u->status_flags=0x20005u;}
        if(mode==2){if(i!=7&&i!=41&&i!=64)continue;u->status_flags|=0x40000000u;}
        if(mode==3){if(i!=103&&(i<35||i>56))continue;u->status_flags|=16;}
        auto ac=g.default_action(u);
        for(int j:{228,0,106,131,154,176,177,178,188,203}){
            auto* choice=g.get_default_order(ac,u,{1056,960},nullptr,j==228?nullptr:g.get_unit_type(U(j)));
            printf("F %d %d %d %u %d %d\n",mode,i,j,unsigned(u->status_flags),int(ac),choice?int(choice->id):23);
        }
    }
    return 0;
}
