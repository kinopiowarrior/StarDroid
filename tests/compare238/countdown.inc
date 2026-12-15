// Take the actual units and technologies from Countdown. For each matchup,
// isolate visibility and move only the Queen next to the chosen subject.
int countdown237(int argc,char**argv) {
 std::string path=argv[1];
 open_archive(0,path+"/StarDat.mpq");open_archive(1,path+"/BrooDat.mpq");open_archive(2,path+"/patch_rt.mpq");
 open_archive(3,path+"/BroodWar.mpq");
 openbw_init_campaign(640,480,308);openbw_set_external_cursor(1);
 for (int n=0;n<600;++n)native_step();
 auto& g=*g_campaign;
 for(int owner:{4,5})for(int id:{64,65,66})for(int full:{1,0}){
    fflush(nullptr);int pid=fork();if(pid<0)return 1;
    if(pid){int rc;waitpid(pid,&rc,0);if(rc)return 2;continue;}
    unit_t *a=nullptr,*t=nullptr;
    for(auto* u:ptr(g.st.player_units[owner]))if(!g.unit_dying(u)&&g.u_completed(u)&&g.unit_is(u,U::Zerg_Queen)){a=u;break;}
    for(auto* u:ptr(g.st.player_units[1]))if(!g.unit_dying(u)&&g.u_completed(u)&&g.unit_is(u,U(id))){t=u;break;}
    check(a && t && g.ai_campaign_flag223(owner) && g.game_st.retail_parity237 && !g.game_st.eud_enabled95,"mission unit");
    check(g.unit_can_use_tech(a,g.get_tech_type(g.order_tech168(g.get_order_type(Orders::CastSpawnBroodlings)))),"tech");
    check(a->energy==g.unit_max_energy(a),"energy");
    auto delta=t->position.x>256?-192:192;
    g.move_unit(a,t->position+xy(delta,0));
    g.set_unit_order(a,g.get_order_type(Orders::Guard));
    for (auto*u:g.find_units(g.map_bounds()))if(u!=t&&u!=a)u->sprite->visibility_flags=0;
    t->sprite->visibility_flags=255;
    check(g.unit_can_see_target(a,t)&&g.spell_enemy236(a,t),"test visibility");
    if(!full)a->energy=fp8::integer(175);
    auto en=a->energy.integer_part();g.st.lcg_rand_state=0;int selected=g.choose_spell236(a);
    printf("countdown 308 600 %d %d %d %d %d %d\n",owner,id,en,selected,int(a->order_type->id),int(a->order_target.unit==t));
    fflush(nullptr);_exit(0);
 }
 return 0;
}
