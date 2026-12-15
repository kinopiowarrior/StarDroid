// Build 248. Controlled command, death-phase and retained replay input tests.
#define main original_replay81
#include "native_replay81.cpp"
#undef main

static void start248() {
    int races[]={1,2,0,1,1,1,1,1}, controllers[]={1,0,0,0,0,0,0,0};
    configured_init(640,480,0,races,controllers,2,true,false,false);
    g_ui->set_volume(0);
    check(g_ui->stock_rules248(),"Fresh game lost latest rules");
}
static void commands248() {
    start248();
    auto& g=*g_ui;
    action_functions cmd(g.st,g.current_action_state);
    for (int high : {0,0x300}) for (int slot=0;slot<8;++slot) for (int mask=0;mask<256;++mask) {
        g.st.shared_vision[slot]=high|(1<<slot);
        cmd.action_set_shared_vision(slot,mask);
        check(g.st.shared_vision[slot]==(high|mask|(1<<slot)),"Vision mask mismatch");
    }
    for (int id : {7,41,64}) {
        auto* u=g.create_initial_unit(g.get_unit_type(UnitTypes(id)),xy(id==7?1088:id==41?1160:1232,1700),0);
        check(u!=nullptr,"Missing worker");
        std::array<unit_t*,1> selection{u};
        check(cmd.action_select(0,selection),"Worker selection");
        for (int target : {176,177,178,id==7?110:id==41?149:157}) {
            for (bool queued : {false,true}) {
                g.set_unit_order(u,g.get_order_type(Orders::Nothing));
                check(!cmd.action_order(0,g.get_order_type(Orders::Harvest2),xy(140,1115),nullptr,
                    g.get_unit_type(UnitTypes(target)),queued),"Accepted explicit remembered gather");
                check(u->order_type->id==Orders::Nothing && u->order_queue.empty(),"Changed active or queued order");
            }
        }
        check(cmd.action_order(0,g.get_order_type(Orders::Move),xy(140,1115),nullptr,nullptr,false),"Move control");
    }
}
static void damage248() {
    start248();
    auto& g=*g_ui;
    auto* actor=g.create_initial_unit(g.get_unit_type(UnitTypes::Terran_Wraith),xy(608,820),0);
    auto* victim=g.create_initial_unit(g.get_unit_type(UnitTypes::Zerg_Infested_Terran),xy(1040,1712),1);
    check(actor&&victim,"Missing damage fixture");
    g.kill_unit(victim,false);
    check(g.unit_dying(victim)&&!g.unit_dead(victim),"Death phase");
    auto old=victim->hp;
    g.st.game->retail_parity248=false;
    g.unit_deal_damage(victim,fp8::integer(1),actor,0);
    check(victim->hp==old&&!actor->kill_count,"Legacy damage changed");
    g.st.game->retail_parity248=true;
    g.unit_deal_damage(victim,fp8::integer(1),actor,0);
    check(victim->hp==old-fp8::integer(1)&&!actor->kill_count,"Nonlethal hit");
    g.unit_deal_damage(victim,old,actor,0);
    check(!victim->hp.raw_value && actor->kill_count==1 && (victim->user_action_flags&1),"Missed kill");
    g.unit_deal_damage(victim,old,actor,0);
    check(actor->kill_count==1,"Duplicate credit");
}
static void persistence248() {
    start248();
    auto current=save_game();
    g_ui->st.game->retail_parity248=false;
    auto old=save_game();
    restore_game(current);check(g_ui->stock_rules248(),"New save lost rules");
    restore_game(old);check(!g_ui->stock_rules248()&&g_ui->stock_rules247(),"Old save gained rules");
    action_functions cmd(g_ui->st,g_ui->current_action_state);
    cmd.action_set_shared_vision(0,0);
    check(!(g_ui->st.shared_vision[0]&1),"Legacy sight changed");
}
// Populate a previous command image. On frame 2 the sixth replacement
// is shorter by 81 bytes, so the next retained entry starts one byte
// inside the sixth payload. Its stored command length is exactly 11.
static std::vector<int> retained248(std::vector<uint8_t> embedded) {
    native_replay::Parsed p;
    p.frames=3; p.remastered159=p.tournament247=true;
    p.controllers[0]=player_t::controller_occupied;
    auto block=[&](int frame,int messages,int tail) {
        auto& a=p.actions;
        a.insert(a.end(),{uint8_t(frame),0,0,0,0});
        size_t size=a.size()-1;
        for (int i=0;i<messages;++i) {
            a.insert(a.end(),{0,92});
            size_t start=a.size();
            a.resize(start+81);
            if (!frame && i==2 && tail==0 && start>300)
                std::copy(embedded.begin(),embedded.end(),a.begin()+start);
        }
        if (tail==1) a.insert(a.end(),{0,28});
        if (tail==11) a.insert(a.end(),{0,21,0,0,0,0,0,0,228,0,6,0});
        a[size]=uint8_t(a.size()-size-1);
    };
    block(0,3,0);block(0,3,0);block(0,0,11);
    block(2,3,0);block(2,2,1);block(2,2,0);
    auto original=p.actions;
    native_replay::normalize_scr_schedule197(p);
    check(p.recorded_actions198==original,"Source recording changed");
    std::vector<int> events;
    bool last=false;
    native_replay::walk_validated_actions197(p,[&](size_t offset){
        last=p.actions[offset]==2;
    },[&](size_t begin,size_t){
        if (last) events.push_back(p.actions[begin+1]);
    });
    return events;
}
static void schedule248() {
    const std::vector<int> base{92,92,92,92,92,28};
    auto expected=base;expected.push_back(28);
    check(retained248({20,0,0,0,0,0,0,255,255,0,28})==expected,"Invalid target swallowed following action");
    check(retained248({20,0,0,0,0,0,0,228,0,2,28})==expected,"Invalid queue flag");
    expected.back()=87;
    check(retained248({87,1})==expected,"Lost replay departure");
    expected.back()=21;
    check(retained248({21,0,0,0,0,0,0,228,0,6,0})==expected,"Complete order");
    check(retained248({21,0,0,0,0,0,0,228,0,255,0})==base,"Invalid order dispatched");
    check(retained248({20,0,0,0,0,0,0,255,255,0,87})==base,"Truncated departure");
    for (int op : {16,17,92}) check(retained248({uint8_t(op),87,1})==base,"Interpreted control payload");
}
int main(int argc,char** argv) {
    try {
        check(argc==3,"Expected data directory and Weave");
        std::string d=argv[1];
        open_archive(0,d+"/StarDat.mpq");open_archive(1,d+"/BrooDat.mpq");
        open_archive(2,d+"/patch_rt.mpq");open_archive(3,argv[2]);
        schedule248();commands248();damage248();persistence248();close_game();
        std::cout<<"PASS "<<checks<<" checks\n";
    } catch (const std::exception& ex) {std::cerr<<"FAIL "<<ex.what()<<"\n";return 1;}
}
