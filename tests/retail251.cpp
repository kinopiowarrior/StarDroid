// Compile once against 250 with SD_PRE251 to make a real schema 64 save,
// then against the new project to load that file and test schema 65.
#define main old_replay81
#include "native_replay81.cpp"
#undef main
#include <fstream>

static void start251() {
    int races[]={1,2,0,1,1,1,1,1}, controllers[]={1,0,0,0,0,0,0,0};
    configured_init(640,480,0,races,controllers,2,true,false,false);
    g_ui->set_volume(0);
}

int main(int argc,char**argv) {
    try {
        check(argc==4,"Expected archives, Weave and legacy save path");
        std::string d=argv[1];
        open_archive(0,d+"/StarDat.mpq");open_archive(1,d+"/BrooDat.mpq");
        open_archive(2,d+"/patch_rt.mpq");open_archive(3,argv[2]);
        start251();
        for(int i=0;i<24;++i)native_step();
#ifdef SD_PRE251
        std::ofstream dst(argv[3],std::ios::binary);
        auto bytes=save_game();
        dst.write((const char*)bytes.data(),bytes.size());
        check(dst.good(),"Could not write 250 game");
        std::cout<<"Legacy state "<<sync_hash()<<"\n";
#else
        std::ifstream src(argv[3],std::ios::binary);
        check(src.good(),"Missing build 250 game");
        std::vector<uint8_t> legacy{std::istreambuf_iterator<char>(src),{}};
        check(legacy.size()>16 && legacy[8]==64,"Expected schema 64 game");
        auto hash=sync_hash();
        restore_game(legacy);
        check(g_ui->st.current_frame>=24 && hash==sync_hash(),"Build 250 save did not restore");
        check(!g_ui->stock_rules251() && g_ui->stock_rules249(),"Legacy rules changed");
        auto migrated=save_game();
        check(migrated.at(8)==65,"Wrong schema");
        restore_game(migrated);
        check(!g_ui->stock_rules251() && hash==sync_hash(),"Lost legacy behavior on re-save");
        close_game();
        start251();
        auto& g=*g_ui;
        check(g.stock_rules251(),"Missing new rules");
        auto* u=g.create_initial_unit(g.get_unit_type(UnitTypes::Terran_Marine),xy(750,1020),0);
        check(u && u->sprite && range_size(u->sprite->images)>1,"Missing live layers");
        const auto id=g.get_unit_id(u);
        g.set_unit_order(u,g.get_order_type(Orders::Nothing));
        // Recycle an invalid 16-bit data word. It must never be dereferenced.
        g.free_path(u);
        auto pos=u->sprite->position;
        auto* route=g.create_single_step_path(pos,pos+xy(6,0));
        route->short_path.push_back(xy(65530,0));
        route->retained_word251=65530;
        g.free_path(route);
        u->path=g.create_single_step_path(pos,pos+xy(3,0));
        check(!u->path->long_path.front() && u->path->region_id251(0)==65530,"Unsafe raw index");
        for (int k=0;k<9;++k){
            u->build_queue.push_back(g.get_unit_type(UnitTypes::Terran_Marine));
            g.finish_production251(u);
            check(u->production_head251==(k+1)%5,"Production ring wrap");
        }
        u->build_queue.push_back(g.get_unit_type(UnitTypes::Terran_Marine));
        u->build_queue.push_back(g.get_unit_type(UnitTypes::Terran_Ghost));
        auto* sp=u->sprite;
        auto* main=sp->main_image;
        const auto slot=main->index;
        const auto cursor=main->iscript_state.program_counter;
        g.destroy_image(main);
        sp->retired_primary251=slot+1;
        sp->main_image=&sp->images.front();
        check(!sp->primary251(sp->main_image),"Overlay took the primary role");
        auto* freeShot=g.st.bullets_container.top();
        check(freeShot,"Missing projectile storage");
        const auto sid=freeShot->index;
        freeShot->current_speed=fp8::from_raw(7650);
        freeShot->velocity.x=fp8::from_raw(-425);
        freeShot->velocity.y=fp8::from_raw(5802);
        freeShot->current_velocity_direction=direction_t::from_raw(23);
        freeShot->desired_velocity_direction=direction_t::from_raw(-17);
        freeShot->move_target.pos=xy(432,610);
        freeShot->next_movement_waypoint=xy(415,598);
        auto bytes=save_game();
        for(int pass=0;pass<2;pass++){
            restore_game(bytes);
            auto& ui=*g_ui;
            auto* v=ui.get_unit(id);
            check(v && v->production_head251==4 && v->build_queue.size()==2,"Lost queue");
            check(v->build_queue[0]->id==UnitTypes::Terran_Marine && v->build_queue[1]->id==UnitTypes::Terran_Ghost,"Reordered queue");
            check(v->path && v->path->region_id251(0)==65530 && !v->path->long_path.front(),"Lost raw word");
            auto* primary=ui.primary_record251(v->sprite);
            check(primary && primary->index==slot && primary->iscript_state.program_counter==cursor && !primary->grp,"Lost retired primary");
            check(v->sprite->main_image->grp && !v->sprite->primary251(v->sprite->main_image),"Overlay draw safety");
            auto* shot=ui.st.bullets_container.top();
            check(shot && shot->index==sid && shot->current_speed.raw_value==7650,"Lost projectile speed");
            check(shot->velocity.x.raw_value==-425 && shot->velocity.y.raw_value==5802,"Lost projectile velocity");
            check(shot->current_velocity_direction.raw_value==23 && shot->desired_velocity_direction.raw_value==-17,"Lost projectile direction");
            check(shot->move_target.pos==xy(432,610) && shot->next_movement_waypoint==xy(415,598),"Lost projectile goal");
            bytes=save_game();
        }
        close_game();
        start251();
        auto& end=*g_ui;
        auto* attacker=end.create_initial_unit(end.get_unit_type(UnitTypes::Terran_Marine),xy(910,920),0);
        auto* removed=end.create_initial_unit(end.get_unit_type(UnitTypes::Protoss_Probe),xy(780,1020),0);
        check(removed && attacker,"Shield test setup");
        end.set_unit_order(removed,end.get_order_type(Orders::Nothing));
        end.set_remove_timer(removed,1);
        for (int step=0;step<150 && removed->sprite;++step)native_step();
        check(!removed->sprite && removed->hp.raw_value>0 && removed->shield_points.raw_value>=256,"Expected expired Probe with resident shield data");
        auto* hit=end.get_weapon_type(WeaponTypes::Gauss_Rifle);
        const auto hp=removed->hp, shields=removed->shield_points;
        const auto rng=end.st.lcg_rand_state;
        // Hit to exactly zero shields avoids requesting an overlay on
        // the baseline. No weapon path may change a released slot.
        end.weapon_deal_damage(hit,shields,1,removed,0_dir,attacker,0);
        check(removed->hp==hp && removed->shield_points==shields,"Expired Probe lost shields");
        end.hallucinated_weapon_hit(hit,removed,0_dir,attacker);
        check(removed->shield_points==shields && end.st.lcg_rand_state==rng,"Removed shield received a visual hit");
        auto* live=end.create_initial_unit(end.get_unit_type(UnitTypes::Protoss_Probe),xy(768,1040),0);
        check(live && live->sprite,"Recreated shield target");
        const auto before=live->shield_points;
        end.weapon_deal_damage(hit,fp8::integer(3),1,live,0_dir,attacker,0);
        check(live->shield_points==before-fp8::integer(3),"Live Probe did not lose shields");
        std::cout<<"PASS "<<checks<<" queue, path, image, shield and legacy save checks\n";
#endif
        close_game();
    }catch(const std::exception& ex){std::cerr<<"FAIL "<<ex.what()<<"\n";return 1;}
}
