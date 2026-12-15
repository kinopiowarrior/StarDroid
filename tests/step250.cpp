// Exercise newly allocated and recycled one-step routes and old empty lists.
#define main run_replay81
#include "native_replay81.cpp"
#undef main
int main(int argc,char**argv){
    try {
        check(argc==3,"Expected data directory and Weave");
        std::string d=argv[1];
        open_archive(0,d+"/StarDat.mpq");open_archive(1,d+"/BrooDat.mpq");
        open_archive(2,d+"/patch_rt.mpq");open_archive(3,argv[2]);
        int races[]={1,2,0,1,1,1,1,1}, controllers[]={1,0,0,0,0,0,0,0};
        configured_init(640,480,0,races,controllers,2,true,false,false);
        auto& g=*g_ui;
        auto* u=g.create_initial_unit(g.get_unit_type(UnitTypes::Terran_Marine),xy(750,1020),0);
        check(u && u->sprite,"No test actor");
        const auto id=g.get_unit_id(u);
        g.set_unit_order(u,g.get_order_type(Orders::Nothing));
        g.free_path(u);
        const xy from=u->sprite->position,to=from+xy(6,0);
        auto* p=g.create_single_step_path(from,to);
        check(p && p->long_path.size()==1 && p->full_long_path_size==1,"Missing first region");
        check(p->current_long_path_index==0 && p->short_path.size()==1 && p->short_path[0]==to,"Wrong indices");
        check(p->source==from && p->destination==to && p->next==to,"Wrong first step");
        auto* region=g.get_region_at(from);
        check(region,"No terrain region");
        p->long_path.front()=region;
        g.free_path(p);
        auto* again=g.create_single_step_path(from,to);
        check(again==p && again->long_path.size()==1 && again->long_path.front()==region,"Recycled region lost");
        u->path=again;
        u->move_target.pos=from+xy(100,0);
        u->flingy_movement_type=0;
        u->desired_velocity_direction=direction_t::from_raw(96);
        u->next_velocity_direction=direction_t::from_raw(0);
        check(!g.is_moving_along_path(u),"Sharp turn in the same region");
        p->long_path.front()=nullptr;
        check(g.is_moving_along_path(u),"Unknown region shortcut");
        auto valid=save_game();
        p->long_path.clear();
        check(g.is_moving_along_path(u),"Legacy empty list");
        auto legacy=save_game();
        for(int j=0;j<2;j++){
            restore_game(j==0?legacy:valid);
            auto& s=*g_ui;auto* v=s.get_unit(id);
            check(v && v->path && v->path->short_path.size()==1 && v->path->next==to,"Route did not survive save");
            check(v->path->long_path.size()==unsigned(j),"Save changed the stored size");
            check(s.is_moving_along_path(v),"Cannot read restored route");
            auto* old=v->path;
            s.free_path(v);
            v->path=s.create_single_step_path(from,to);
            check(v->path==old && old->long_path.size()==1,"Missing entry after reuse");
        }
        close_game();
        std::cout<<"PASS "<<checks<<" single-step, sharp turn, reuse and save checks\n";
    }catch(const std::exception& ex){std::cerr<<"FAIL "<<ex.what()<<"\n";return 1;}
}
