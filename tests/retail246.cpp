// Reuse a free unit slot, save at the point of reuse, and continue twice.
// Optional stdin accepts pairs of unit type and slot condition for the x86 test.
#define main replay81_original
#include "native_replay81.cpp"
#undef main

static void start246() {
    int races[]={1,2,0,1,1,1,1,1},controllers[]={1,0,0,0,0,0,0,0};
    configured_init(640,480,0,races,controllers,2,true,false,false);
    g_ui->set_volume(0);
}
static void seed246(int mode) {
    unit_t* f=g_ui->st.units_container.top();
    f->repulse_flags=mode?(mode==3?11:83):0;
    f->repulse_direction=direction_t::from_raw(mode?71:0);
    f->repulse_index=mode?12+13*g_ui->game_st.repulse_field_width:0;
    f->next_hit_near_target_position_index=mode?7:0;
    f->air_strength=mode?381:0;
    f->ground_strength=mode?291:0;
    f->current_speed=fp8::from_raw(mode?1400:0);
    f->next_speed=fp8::from_raw(mode?600:0);
    f->velocity={fp8::from_raw(mode?789:0),fp8::from_raw(mode?-834:0)};
    f->current_velocity_direction=direction_t::from_raw(mode?91:0);
    f->desired_velocity_direction=direction_t::from_raw(mode?173:0);
    f->heading=direction_t::from_raw(mode?250:0);
    f->next_velocity_direction=direction_t::from_raw(mode?102:0);
    f->move_target.pos=mode==2?xy{900,900}:xy{};
    f->next_movement_waypoint=mode?xy{444,333}:xy{};
    f->next_target_waypoint=mode?xy{444,333}:xy{};
}
static std::vector<int> sample246(int id) {
    auto* f=g_ui->st.units_container.top();
    auto* u=g_ui->create_unit(UnitTypes(id),{900,900},0);
    check(u && u==f,"Wrong unit allocation");
    int width=int(g_ui->game_st.repulse_field_width);
    std::vector<int> values={u->current_speed.raw_value,u->next_speed.raw_value,u->velocity.x.raw_value,u->velocity.y.raw_value,
            uint8_t(u->current_velocity_direction.raw_value),uint8_t(u->desired_velocity_direction.raw_value),
            uint8_t(u->heading.raw_value),uint8_t(u->next_velocity_direction.raw_value),u->movement_flags,
            u->move_target.pos.x,u->move_target.pos.y,u->next_movement_waypoint.x,u->next_movement_waypoint.y,
            u->next_target_waypoint.x,u->next_target_waypoint.y,u->next_hit_near_target_position_index,u->air_strength,u->ground_strength};
    auto repulse=[&](){
        values.insert(values.end(),{u->repulse_flags,uint8_t(u->repulse_direction.raw_value),
                       int(u->repulse_index)%width,int(u->repulse_index)/width});
    };
    repulse();
    g_ui->st.lcg_rand_state=42;
    if(g_ui->u_flying(u))g_ui->increment_repulse_field(u);
    repulse();
    values.push_back(int(g_ui->st.lcg_rand_state));
    return values;
}
static void detonation246(){
    start246();auto& g=*g_ui;
    auto* actor=g.create_initial_unit(g.get_unit_type(UnitTypes::Terran_Goliath),xy(563,912),0);
    auto* mine=g.create_initial_unit(g.get_unit_type(UnitTypes::Terran_Vulture_Spider_Mine),xy(512,880),1);
    check(actor&&mine,"Mine setup");
    g.kill_unit(mine,false);mine->order_signal|=1;
    auto hit=[&](){g.unit_deal_damage(mine,fp8::integer(12),actor,0);};
    g.st.game->retail_parity246=false;hit();
    check(mine->hp==fp8::integer(20),"Older mine damage changed");
    g.st.game->retail_parity246=true;hit();
    check(mine->hp==fp8::integer(8),"Hit during mine detonation ignored");
    mine->order_state=1;hit();
    check(mine->hp==fp8::integer(8),"Damage after death");
    mine->order_state=0;hit();hit();
    check(!mine->hp.raw_value&&actor->kill_count==1,"Lethal mine hit or duplicate credit");
}
static void command246(){
    start246();auto& g=*g_ui;
    auto* u=g.create_completed_unit(g.get_unit_type(UnitTypes::Zerg_Lurker),xy(900,900),0);
    check(bool(u),"Lurker setup");
    g.set_unit_order(u,g.get_order_type(Orders::Unburrowing));
    g.u_set_status_flag(u,unit_t::status_flag_burrowed);
    u->order_state=1;u->order_process_timer=6;
    action_functions a(g.st,g.current_action_state);
    a.action_select(0,u);
    check(a.action_unburrow(0)&&u->order_state==1&&u->order_process_timer==6,"Repeated phone input");
    g.st.game->pc_commands246=true;
    check(a.action_unburrow(0)&&u->order_state==0&&u->order_process_timer==0,"Repeated PC input");
}
int main(int argc,char** argv) {
 try {
    check(argc==3||argc==4,"Expected data and Weave");std::string d=argv[1];
    open_archive(0,d+"/StarDat.mpq");open_archive(1,d+"/BrooDat.mpq");open_archive(2,d+"/patch_rt.mpq");open_archive(3,argv[2]);
    start246();
    if(argc==4) {
        auto baseline=save_game();
        int kind,mode;
        while(std::cin>>kind>>mode) {
            restore_game(baseline);
            seed246(mode);
            auto s=sample246(kind);
            std::cout<<kind<<" "<<mode;
            for(int v:s)std::cout<<" "<<v;
            std::cout<<"\n"<<std::flush;
        }
        close_game();return 0;
    }
    for(int mode=0;mode<=3;mode++) {
        start246();
        check(g_ui->st.units_container.top()->current_speed==0_fp8,"Motion leaked across maps");
        auto before=sync_hash();
        seed246(mode);
        auto hash=sync_hash();
        if(mode)check(hash!=before,"Dormant motion missing from multiplayer hash");
        auto bytes=save_game();
        auto state=sample246(8);
        check(state[0]==(mode?1400:0)&&state[1]==0,"Previous speed or new next speed");
        check(state[2]==(mode?789:0)&&state[3]==(mode?-834:0),"Velocity");
        check(state[4]==(mode?91:0)&&state[5]==(mode?173:0)&&!state[6]&&!state[7],"Directions");
        check(state[8]==(mode==2?0:1)&&state[11]==(mode==2?444:900)&&state[12]==(mode==2?333:900),"Waypoint");
        check(state[15]==(mode?7:0)&&state[16]==(mode?381:0)&&state[17]==(mode?291:0),"Strength and offset");
        check(state[22]==(mode==3?56:mode?80:48)&&state[23]==(mode==1||mode==2?71:208),"Flight direction");
        check(state.back()==(mode==1||mode==2?42:953210035),"Unexpected flight random call");
        restore_game(bytes);
        check(hash==sync_hash(),"Dormant state not restored");
        check(state==sample246(8),"Slot allocation changed on restore");
    }
    start246();g_ui->st.game->retail_parity246=false;
    seed246(2);
    auto legacy=sample246(35);
    check(!legacy[0]&&!legacy[2]&&!legacy[4]&&legacy[8]==1&&legacy[11]==900,"Legacy rules changed");
    detonation246();command246();close_game();
    std::cout<<"PASS "<<checks<<" motion, commands, detonation and save checks\n";
 }catch(const std::exception& ex){std::cerr<<"FAIL "<<ex.what()<<"\n";return 1;}
}
