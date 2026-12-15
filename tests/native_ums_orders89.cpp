#define main triggers89_main
#include "native_ums_triggers89.cpp"
#undef main
int main(int argc,char** argv){try{
    std::cout.setf(std::ios::unitbuf);check(argc>=2,"Usage: native-ums-orders89 CORE_MPQS [MAP]");std::string p=argv[1];
    open_archive(0,p+"/STARDAT.MPQ");open_archive(1,p+"/BROODAT.MPQ");open_archive(2,p+"/patch_rt.mpq");
    if(argc>2){close_game();open_archive(3,argv[2]);g_campaign_prefix="";g_campaign_expansion=true;mp_slot slot{0,race_t::terran};init_game(640,480,0,&slot,1,true);
        for(int n=0;n<1000&&!g_ui->outcome;++n){native_step();if(n%120==0)openbw_render(n/24.0);}std::cout<<"PASS original map loaded, rendered and advanced to "<<g_ui->st.current_frame<<"\n";
    } else {
        setup();std::vector<unit_id> ids;
        for(U type:{U::Special_Zerg_Flag_Beacon,U::Special_Terran_Flag_Beacon,U::Special_Protoss_Flag_Beacon}){
            auto* u=make(type,0,home()+xy(200,200));g_ui->set_unit_order(u,g_ui->get_order_type(Orders::CTFCOPInit));ids.push_back(g_ui->get_unit_id(u));
        }
        for(int n=0;n<180;++n)native_step();
        for(auto id:ids){auto* u=g_ui->get_unit(id);check(u&&!g_ui->unit_dying(u),"Flag beacon disappeared");check(u->order_type->id==Orders::Nothing,"Flag beacon did not settle into UMS idle");}
        auto save=save_game();restore_game(save);for(int n=0;n<60;++n)native_step();
        for(auto id:ids)check(g_ui->get_unit(id)&&!g_ui->unit_dying(g_ui->get_unit(id)),"Beacon save/load lost state");
        auto* scout=make(U::Protoss_Scout,0,home()+xy(300,350));auto* image=scout->sprite->main_image;
        auto script=image->iscript_state;check(script.current_script->animation_pc[iscript_anims::Built]==0,"Scout missing-animation fixture changed");
        check(g_ui->iscript_run_anim(image,iscript_anims::Built),"Absent Built animation destroyed image");
        check(image->iscript_state.animation==script.animation&&image->iscript_state.program_counter==script.program_counter&&image->iscript_state.wait==script.wait,"Absent animation changed current script state");
        check(g_ui->iscript_run_anim(image,999),"Out-of-range optional animation destroyed image");
        for(int n=0;n<60;++n)native_step();check(!g_ui->unit_dying(scout),"Sprite with absent animation failed during continuation");
        auto* flag=make(U::Powerup_Flag,0,home()+xy(300,400));image=nullptr;
        for(auto* layer:ptr(flag->sprite->images))if(layer->modifier==14)image=layer;
        check(image,"Flag image lacks expected OverrideColor fixture");flag->sprite->owner=1;g_ui->center_on(flag->sprite->position);openbw_render(0);
        size_t width=g_ui->screen_width,height=g_ui->screen_height;
        std::vector<uint8_t> captured(width*height),original(width*height),carrierColor(width*height);
        g_ui->draw_image(image,captured.data(),width,g_ui->st.players[1].color);
        image->modifier=0;g_ui->draw_image(image,original.data(),width,g_ui->st.players[0].color);g_ui->draw_image(image,carrierColor.data(),width,g_ui->st.players[1].color);image->modifier=14;
        check(captured==original&&captured!=carrierColor,"Flag palette did not preserve original player color");
        std::cout<<"PASS UMS flag beacon initialization, idle persistence, save/load, absent optional animations and carried-flag palette\n";
    }
    close_game();return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<"\n";return 1;}}
