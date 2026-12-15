// Continuation and viewer independence for ordinary game image state.
#define main original_replay81
#include "native_replay81.cpp"
#undef main

static void start249(){
    int races[]={1,2,0,1,1,1,1,1}, controllers[]={1,0,0,0,0,0,0,0};
    configured_init(640,480,0,races,controllers,2,true,false,false);
    g_ui->set_volume(0);
    check(g_ui->stock_rules249(),"Fresh game missing current rules");
}

static void attack249(){
    start249();
    auto& g=*g_ui;
    auto* u=g.create_initial_unit(g.get_unit_type(UnitTypes::Zerg_Infested_Terran),xy(750,1020),0);
    check(u && u->sprite && g.global_st.empty_attack249,"Missing stock attack script");
    auto id=g.get_unit_id(u);
    g.set_unit_order(u,g.get_order_type(Orders::Nothing));
    {
        auto ctx=g.make_thingy_setter(g.iscript_unit,u);
        g.sprite_run_anim(u->sprite,iscript_anims::Walking);
        g.sprite_run_anim(u->sprite,iscript_anims::GndAttkInit);
    }
    auto* im=u->sprite->main_image;
    check(im->pending_base249==0x5300 && im->iscript_state.wait==31,"Attack entry");
    auto bytes=save_game();
    auto advance=[&](){
        std::vector<int> trace;
        unsigned wraps=0;
        for(int i=0;i<720;++i){
            auto& ui=*g_ui;
            auto* v=ui.get_unit(id);
            check(v&&v->sprite,"Missing saved actor");
            auto ctx=ui.make_thingy_setter(ui.iscript_unit,v);
            auto* main=v->sprite->main_image;
            auto last=main->animation_base249();
            ui.iscript_execute_sprite(v->sprite);
            if (last>65000 && main->animation_base249()<255)++wraps;
            if(i==31)check(main->animation_base249()==0x8400,"Attack second pose");
            if(i==63)check(main->animation_base249()==0x7920,"Attack loop entry");
            for(auto* layer:ptr(v->sprite->images)){
                check(layer->grp && layer->grp->has_frame105(layer->frame_index),"Outside drawable table");
                trace.insert(trace.end(),{int(layer->frame_index),int(layer->animation_base249()),
                    int(layer->animation_frame249()),int(layer->iscript_state.wait),int(v->heading.raw_value)});
            }
        }
        check(wraps>0,"16-bit wrap missing");
        return trace;
    };
    auto before=advance();
    restore_game(bytes);
    check(g_ui->stock_rules249() && g_ui->get_unit(id)->sprite->main_image->pending_base249==0x5300,"Lost register");
    check(before==advance(),"Continuation changed a pose, wait or heading");
    auto* v=g_ui->get_unit(id);
    auto ctx=g_ui->make_thingy_setter(g_ui->iscript_unit,v);
    g_ui->sprite_run_anim(v->sprite,iscript_anims::GndAttkToIdle);
    check(v->sprite->main_image->pending_base249==0x5300,"Return to idle did not restart");
    g_ui->sprite_run_anim(v->sprite,iscript_anims::Walking);
    check(v->sprite->main_image->iscript_state.animation==iscript_anims::Walking,"Missed walk transition");
    // The walk entry has a delay before it issues the first ordinary pose.
    for(int tick=0;tick<4;++tick)g_ui->iscript_execute_sprite(v->sprite);
    check(!v->sprite->main_image->pending_base249,"Regular motion retained pending pose");
}

static void vision249(){
    start249();
    auto& g=*g_ui;
    auto* u=g.create_initial_unit(g.get_unit_type(UnitTypes::Terran_Ghost),xy(752,1024),1);
    check(u&&u->sprite,"Missing cloak actor");
    auto* im=u->sprite->main_image;
    auto saved=*im;
    auto flags=u->sprite->flags;
    auto rng=g.st.lcg_rand_state;
    auto detection=u->detected_flags;
    for (int m=2;m<=7;++m){
        im->modifier=m;
        u->sprite->flags=flags&~sprite_t::flag_burrowed;
        check(g.draw_modifier249(im,false,1)==(m>4?m:m+3),"Owner or detector mode");
        check(g.draw_modifier249(im,true,1)==(m>4?m-3:m),"Undetected mode");
        u->sprite->flags|=sprite_t::flag_burrowed;
        check(g.draw_modifier249(im,false,1)==0,"Visible ground mark");
        check(g.draw_modifier249(im,false,g.pending_sight249)==m,"Premature detection");
        g.st.game->retail_parity249=false;
        check(g.draw_modifier249(im,false,1)==m,"Legacy drawing changed");
        g.st.game->retail_parity249=true;
        check(im->modifier==m && rng==g.st.lcg_rand_state && detection==u->detected_flags,"Viewer mutated state");
    }
    u->sprite->flags=flags;
    *im=saved;
}
int main(int argc,char**argv){
    try {
        check(argc==3,"Expected data and Weave");
        std::string d=argv[1];
        open_archive(0,d+"/StarDat.mpq");open_archive(1,d+"/BrooDat.mpq");open_archive(2,d+"/patch_rt.mpq");open_archive(3,argv[2]);
        attack249();vision249();close_game();
        std::cout<<"PASS "<<checks<<" image, viewer and continuation checks\n";
    } catch(const std::exception& ex){std::cerr<<"FAIL "<<ex.what()<<"\n";return 1;}
}
