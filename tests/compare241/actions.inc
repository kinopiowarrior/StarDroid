// Two same-type candidates in increasing X order. A trigger may run between
// issuing Die and the first order update which unlinks the candidate.
int actions241(int argc,char**argv){
#include "compare236/init.inc"
    if(argc==4)g.st.game->eud_enabled95=true;
    g.st.game->retail_parity241=std::string(argv[2])!="old-actions";
    check(g.stock_rules241()==(argc==3 && g.st.game->retail_parity241),"stock rules gate");
    g.set_volume(0);
    g.st.locations[0].area={{800,800},{1200,1200}};
    for (auto id:{U(73),U(85)}) g.st.game->unit_type_allowed[0][id]=true;
    int action,id,stage,modifier,all;
    fflush(nullptr);
    while(std::cin>>action>>id>>stage>>modifier>>all) {
        auto pid=fork();
        if(pid<0)return 1;
        if(pid){
            int rc;
            if(waitpid(pid,&rc,0)!=pid||rc){
                fprintf(stderr,"action %d type %d stage %d mode %d all %d\n",action,id,stage,modifier,all);
                return 2;
            }
            continue;
        }
        int player=(id>=176 && id<=178)||id==188?11:0;
        auto spawn=[&](int x) {
            auto*u=make(U(id),player,{x,926});
            g.move_unit(u,{x,926});
            check(u->position==xy(x,926) && g.u_completed(u) && u->owner==player,"initial unit");
            if(action==43)g.u_set_status_flag(u,unit_t::status_flag_invincible,modifier==5);
            if(action==42)g.u_set_status_flag(u,unit_t::status_flag_disabled,modifier==4);
            if(action==52)g.set_unit_resources(u,1234);
            return u;
        };
        auto*a=spawn(910);
        auto*b=spawn(1096);
        if(stage==2)g.hide_unit(a);
        if(stage)g.kill_unit(a);
        if(stage==3)a->hp=fp8::integer(0);
        auto fa=unsigned(a->status_flags),fb=unsigned(b->status_flags);
        if(stage)check(g.unit_dying(a)&&!a->order_state,"pending");
        execute(act(action,player,all?229:id,action==52?275:1,modifier));
        auto result=[&](unit_t* u) {
            switch(action){
            case 23:return int(g.unit_dying(u) && !(u==a && stage));
            case 25:return int(g.us_hidden(u) && !(u==a && stage==2));
            case 42:return int(g.u_disabled(u)!=(modifier==4));
            case 43:return int(g.u_invincible(u)!=(modifier==5));
            case 48:return int(u->owner==1);
            case 52:return int(u->building.resource.resource_count==275);
            case 53:return int(g.unit_interceptor_count(u)+g.unit_scarab_count(u));
            default:return -1;
            }
        };
        check(!stage || (g.unit_dying(a)&&!a->order_state),"pending death interrupted");
        printf("a %d %d %d %d %d %d %u %u %d %d\n",action,id,stage,modifier,all,player,fa,fb,result(a),result(b));
        if(stage && action==53){
            g.destroy_unit_impl(a);
            check(!g.unit_interceptor_count(a) && !g.unit_scarab_count(a),"hangar leak");
        }
        fflush(nullptr);_exit(0);
    }
    return 0;
}
