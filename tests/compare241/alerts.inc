// Durations are in 100 ms UI ticks. The sound device is silent. We observe
// warning issuance via the actual cooldown and minimap events.
int alerts241(int argc,char**argv){
#include "compare236/init.inc"
    if(argc==4)g.st.game->eud_enabled95=true;
    g.set_volume(0);
    g.screen_pos={0,0};
    g.view_width=640;g.view_height=480;
    g.events_seeded=true;
    g.st.game->retail_parity241=std::string(argv[2])!="prior";
    check(g.stock_rules241()==(argc==3 && g.st.game->retail_parity241),"stock rules gate");
    int id,transport,phase,before,inside,after;
    fflush(nullptr);
    while(std::cin>>id>>transport>>phase>>before>>inside>>after) {
        auto pid=fork();
        if(pid<0)return 1;
        if(pid){
            int rc;
            if(waitpid(pid,&rc,0)!=pid||rc)return 2;
            continue;
        }
        auto* u=make(U(id),0,{1450,1310});
        auto* other=make(U(0),0,{1344,1310});
        auto* box=transport>=0?make(U(transport),0,{1480,1320}):nullptr;
        g.move_unit(u,{1450,1310});g.move_unit(other,{1344,1310});
        g.alert_cooldown=0;g.my_player=0;g.spectator=false;g.events_seeded=true;
        auto key=g.get_unit_id(u).raw_value,control=g.get_unit_id(other).raw_value;
        g.event_tick=phase;
        g.on_combat_damage(u,1);
        check(g.alert_cooldown==100 && g.regional_warning_until223.count(control) &&
              g.regional_warning_until223.count(key),"initial attack");
        auto advance=[&](int ticks){
            g.advance_alerts225(g.tick_origin225+std::chrono::milliseconds(ticks*100));
        };
        advance(before);
        if(box) check(g.unit_load_target(box,u) && g.us_hidden(u),"load");
        else if(transport==-1)g.hide_unit(u);
        else if(transport==-2)u->sprite->visibility_flags=0;
        advance(inside);
        if(box){box->main_order_timer=0;check(g.unit_unload(u) && !g.us_hidden(u),"unload");}
        else if(transport==-1)g.show_unit(u);
        advance(after);
        int blocked=g.regional_warning_until223.count(key);
        int nearby=g.regional_warning_until223.count(control);
        int global=g.alert_cooldown;
        g.last_event_pos={};g.alerts.clear();
        g.on_combat_damage(u,1);
        int warn=g.alert_cooldown==100 && !g.alerts.empty() && g.last_event_pos==u->sprite->position;
        printf("w %d %d %d %d %d %d %d %d %d %d\n",id,transport,phase,before,inside,after,
            blocked,nearby,global,warn);
        fflush(nullptr);_exit(0);
    }
    return 0;
}
