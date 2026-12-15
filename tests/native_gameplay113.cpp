// Actual Android-tap, desktop right-click, command stream and animation regressions.
#define main integration89_main
#include "native_ums_integration89.cpp"
#undef main
static_assert(native_replay::ENGINE==113,"Requires current engine113");

static std::string fixture113;
static uint32_t builder113=0,replacement113=0,depot113=0,lurker113=0;
static unit_t* get113(uint32_t id){return g_ui->get_unit(unit_id{id});}
static void select113(unit_t* u){need89(u!=nullptr,"Selection unit missing");g_ui->current_selection_clear();g_ui->current_selection_add(u);g_ui->menu=0;g_ui->refresh_card();g_ui->sync_selection();}
static void render_input113(){openbw_render(double(g_ui->st.current_frame)*42.0);}
static xy pixel113(unit_t* u){
    g_ui->screen_pos=u->sprite->position-xy(320,180);g_ui->clamp_viewport();
    auto pos=u->sprite->position-g_ui->screen_pos;
    return xy((fp16::integer(pos.x)*g_ui->view_scale).integer_part(),(fp16::integer(pos.y)*g_ui->view_scale).integer_part());
}
static void context113(unit_t* worker,unit_t* target,bool tap){
    select113(worker);auto p=pixel113(target);render_input113();
    need89(g_ui->select_get_unit_at(g_ui->screen_to_map(p.x,p.y))==target,"Context target is not hit-testable");
    auto before=world_bytes89();int action=openbw_touch_action(p.x,p.y);compare_world89(before,"Touch classification mutated simulation");
    need89(action==1,"SCV owned-target tap selects instead of contextual construction/repair");
    if(tap)command(4,p.x,p.y,0,0);
    else{openbw_mouse_move(p.x,p.y);openbw_mouse_button(1,3,p.x,p.y,1);openbw_mouse_button(0,3,p.x,p.y,1);}
    render_input113();need89(g_ui->primary_selected()==worker,"Context tap replaced the worker selection");
}
static void init113(const std::string& path,int local=0,bool network=false){
    close_game();open_archive(3,path);int races[8]={1,1},controllers[8]={1,network?1:2};
    configured_init(640,480,local,races,controllers,2,true,false,network,nullptr,false,false,true);
    std::vector<unit_t*> workers;for(auto* u:ptr(g_ui->st.player_units[0]))if(g_ui->unit_is(u,UnitTypes::Terran_SCV))workers.push_back(u);
    std::sort(workers.begin(),workers.end(),[](auto* a,auto* b){return a->position.y<b->position.y;});
    need89(workers.size()==2,"Fixture worker count differs");builder113=g_ui->get_unit_id(workers[0]).raw_value;replacement113=g_ui->get_unit_id(workers[1]).raw_value;
    lurker113=g_ui->get_unit_id(find89(UnitTypes::Zerg_Lurker,0)).raw_value;depot113=0;
}
static void input113(int mode,bool tap,bool spam){
    int f=g_ui->st.current_frame;
    if(f==12){select113(get113(builder113));g_ui->cmds.build(Orders::PlaceBuilding,UnitTypes::Terran_Supply_Depot,24,16);}
    if(f==220){
        auto* depot=find89(UnitTypes::Terran_Supply_Depot,0);need89(depot&&!g_ui->u_completed(depot),"Paid construction never started");
        depot113=g_ui->get_unit_id(depot).raw_value;need89(g_ui->st.current_minerals[0]==1900,"Initial construction did not charge its100minerals exactly once");
        if(mode!=0){select113(get113(replacement113));need89(!g_ui->touch_worker_context113(depot),"Active builder lost its construction reservation");select113(get113(builder113));g_ui->cmds.queued(26,false);}
    }
    if(f==260&&mode==2){
        // Reassign to Follow on the same unfinished building. The old connected
        // pointer is deliberately retained by the native Stop lifecycle.
        select113(get113(builder113));g_ui->cmds.order(Orders::Follow,get113(depot113)->position,depot113,false);
    }
    if(f==340){
        auto* depot=get113(depot113);need89(depot&&!g_ui->u_completed(depot),"Interrupted building completed without a builder");
        if(mode==0)need89(!get113(builder113)||g_ui->unit_dying(get113(builder113)),"Fixture did not destroy original builder");
        else need89(get113(builder113)->order_type->id!=Orders::ConstructingBuilding,"Stop/reassignment left builder constructing");
    }
    if(f==360)context113(get113(replacement113),get113(depot113),tap);
    if(f==650){
        auto* replacement=get113(replacement113);need89(replacement->order_type->id==Orders::ConstructingBuilding,"Context click failed to attach replacement builder");
        need89(get113(depot113)->connected_unit==replacement,"Replacement did not own construction");
    }
    if(f==1100){
        need89(g_ui->u_completed(get113(depot113)),"Replacement SCV did not finish construction");
        need89(g_ui->st.current_minerals[0]==1900,"Resuming charged for the building twice");
        context113(get113(replacement113),find89(UnitTypes::Terran_Wraith,0),tap);
    }
    if(f==1150){select113(get113(lurker113));g_ui->cmds.burrow(false);}
    if(f==1260){need89(g_ui->u_burrowed(get113(lurker113)),"Lurker never completed burrowing");select113(get113(lurker113));g_ui->cmds.unburrow();}
    if(spam&&f>1260&&f<1440)g_ui->cmds.unburrow();
    if(f==1440){
        auto* u=get113(lurker113);need89(!g_ui->u_burrowed(u)&&u->order_type->id!=Orders::Unburrowing,"Unburrow spam left Lurker in transition");
        need89(!(u->sprite->flags&sprite_t::flag_burrowed)&&!g_ui->u_no_collide(u),"Unburrow left burrow visuals/collision flags");
        g_ui->cmds.order(Orders::Move,u->position+xy(192,0),0,false);
    }
}
static void timeline113(int mode,bool tap,bool spam){
    init113(fixture113);std::vector<uint64_t> hashes;std::vector<uint8_t> saved;xy lurkerStart;
    for(int f=0;f<1900;++f){input113(mode,tap,spam);native_step();hashes.push_back(sync89());if(f==339)saved=save_game();if(f==1439)lurkerStart=get113(lurker113)->position;}
    auto* wraith=find89(UnitTypes::Terran_Wraith,0);need89(wraith->hp==wraith->unit_type->hitpoints,"Context repair did not restore HP");
    need89(g_ui->st.current_minerals[0]<1900&&g_ui->st.current_gas[0]<2000,"Repair did not spend minerals and gas");
    need89(get113(lurker113)->position.x>lurkerStart.x+64,"Unburrowed Lurker could not move");
    auto expected=world_bytes89();auto replay=native_replay::save();need89(!replay.empty(),"Gameplay replay missing");
    restore_game(saved);while(g_ui->st.current_frame<1900){input113(mode,tap,spam);native_step();}compare_world89(expected,"Gameplay save continuation diverged");
    native_replay::open(replay.data(),replay.size());for(auto h:hashes){native_step();need89(sync89()==h,"Gameplay replay frame hash diverged");}compare_world89(expected,"Gameplay replay final world differs");
    std::cout<<"PASS context lifecycle mode="<<mode<<" tap="<<tap<<" spam="<<spam<<" paid construction,completion,repair,1900frame save/replay parity\n";
}
static void restrictions113(){
    init113(fixture113);for(int i=0;i<12;++i)native_step();auto* worker=get113(replacement113);select113(worker);
    auto check=[&](unit_t* target,bool should){auto p=pixel113(target);render_input113();need89(g_ui->touch_worker_context113(target)==should,"Worker contextual eligibility incorrect");if(target->owner==0)need89((openbw_touch_action(p.x,p.y)==1)==should,"Owned target tap eligibility incorrect");};
    check(find89(UnitTypes::Terran_Marine,0),false);check(find89(UnitTypes::Terran_Vulture,0),false);check(find89(UnitTypes::Terran_Wraith,1),false);
    g_ui->st.alliances[0][1]=true;check(find89(UnitTypes::Terran_Wraith,1),true);g_ui->st.alliances[0][1]=false;
    auto* wraith=find89(UnitTypes::Terran_Wraith,0);check(wraith,true);
    g_ui->st.current_minerals[0]=g_ui->st.current_gas[0]=0;auto hp=wraith->hp;context113(worker,wraith,true);
    for(int f=0;f<600;++f)native_step();need89(wraith->hp==hp&&g_ui->st.current_minerals[0]==0&&g_ui->st.current_gas[0]==0,"Context repair bypassed resource costs");
    select113(get113(lurker113));auto u=get113(lurker113);action_functions af(g_ui->st,g_ui->current_action_state);af.action_select(0,u);auto before=world_bytes89();af.action_unburrow(0);compare_world89(before,"Surfaced Lurker unburrow mutated simulation");
    std::cout<<"PASS restrictions:organic/fullhealth/enemy targets,zero-resource repair,surfaced Lurker no-op\n";
}
static void unburrow113(){
    init113(fixture113);for(int i=0;i<12;++i)native_step();select113(get113(lurker113));g_ui->cmds.burrow(false);
    for(int i=0;i<4;++i)native_step();g_ui->cmds.unburrow();
    for(int i=0;i<240;++i){g_ui->cmds.unburrow();native_step();}
    auto* u=get113(lurker113);need89(!g_ui->u_burrowed(u)&&u->order_type->id!=Orders::Unburrowing&&u->order_type->id!=Orders::Burrowing,"Repeated unburrow during initial burrow failed");
    g_ui->cmds.burrow(false);for(int i=0;i<120;++i)native_step();need89(g_ui->u_burrowed(u),"Second burrow failed");g_ui->cmds.unburrow();native_step();
    auto before=world_bytes89();action_functions af(g_ui->st,g_ui->current_action_state);for(int i=0;i<20;++i)af.action_unburrow(0);compare_world89(before,"Duplicate unburrow changed current transition/queue");
    for(int i=0;i<240;++i)native_step();need89(!g_ui->u_burrowed(u),"Idempotent transition did not complete");
    std::cout<<"PASS unburrow transitions:initial burrow cancellation,repeated transition no-op,second cycle\n";
}
static std::vector<uint64_t> network113(int local,bool spam){
    init113(fixture113,local,true);std::vector<uint64_t> hashes;
    for(int f=0;f<1900;f+=4){
        a_vector<uint8_t> bytes;bw_cmd cmd(bytes);auto select=[&](uint32_t id){cmd.select(&id,1);};
        if(f==12){select(builder113);cmd.build(Orders::PlaceBuilding,UnitTypes::Terran_Supply_Depot,24,16);}
        if(f==220){auto* d=find89(UnitTypes::Terran_Supply_Depot,0);need89(d&&!g_ui->u_completed(d),"Network construction never started");depot113=g_ui->get_unit_id(d).raw_value;select(builder113);cmd.queued(26,false);}
        if(f==260){select(builder113);cmd.order(Orders::Follow,get113(depot113)->position,depot113,false);}
        if(f==360){select(replacement113);cmd.default_order(get113(depot113)->position,depot113,false);}
        if(f==1100){need89(g_ui->u_completed(get113(depot113)),"Network replacement never completed");select(replacement113);auto* w=find89(UnitTypes::Terran_Wraith,0);cmd.default_order(w->position,g_ui->get_unit_id(w).raw_value,false);}
        if(f==1152){select(lurker113);cmd.burrow(false);}
        if(f==1260)cmd.unburrow();
        if(spam&&f>1260&&f<1440)for(int i=0;i<4;++i)cmd.unburrow();
        if(f==1440)cmd.order(Orders::Move,get113(lurker113)->position+xy(192,0),0,false);
        std::array<std::vector<uint8_t>,8> batch;batch[0].assign(bytes.begin(),bytes.end());
        if(f==100){a_vector<uint8_t> other;bw_cmd cmd2(other);auto* worker=find89(UnitTypes::Terran_SCV,1);uint32_t id=g_ui->get_unit_id(worker).raw_value;cmd2.select(&id,1);cmd2.order(Orders::Move,worker->position+xy(-128,0),0,false);batch[1].assign(other.begin(),other.end());}
        net_apply_all(batch);for(int i=0;i<4;++i){net_step();hashes.push_back(sync89());}
        if(f==800||f==1264){auto before=sync89();auto saved=net_save();net_restore(saved);need89(sync89()==before,"Network construction/unburrow checkpoint changed state");}
    }
    auto* u=get113(lurker113);need89(!g_ui->u_burrowed(u)&&u->position.x>1088,"Network unburrow/movement failed");
    return hashes;
}
static void lockstep113(){auto first=network113(0,false);auto second=network113(1,true);need89(first==second,"Unburrow spam or local viewpoint changed synchronized world");std::cout<<"PASS network:1900frames,two owners,local viewpoint0/1,single vs176duplicate unburrows,construction/transition checkpoints\n";}
int main(int argc,char**argv){try{std::cout<<std::unitbuf;need89(argc==4,"DATA FIXTURE_DIR MODE");core89(argv[1]);int mode=std::atoi(argv[3]);fixture113=std::string(argv[2])+"/gameplay113-"+(mode==6?"network":mode==0?"destroyed":"stopped")+".scx";
    if(mode<3)timeline113(mode,true,true);else if(mode==3)timeline113(1,false,false);else if(mode==4)restrictions113();else if(mode==5)unburrow113();else lockstep113();
    std::cout<<"RESULT {\"build\":113,\"passed\":true,\"mode\":"<<mode<<",\"checks\":"<<checks89<<"}\n";return 0;
}catch(const std::exception& e){std::cerr<<"RESULT {\"build\":113,\"passed\":false,\"error\":"<<json89(e.what())<<"}\n";return 1;}}
