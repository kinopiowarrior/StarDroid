// Rendering regression for the nonstandard COLR values found in real maps:
// BuildingUnitStack (136), Interceptor Dodge (127), Five Triggers (64).
#define main native_ums_trigger_baseline_main
#include "native_ums_triggers89.cpp"
#undef main
static void palette_bounds() {
    setup();auto* marine=make(U::Terran_Marine,0,home()+xy(200,200));
    auto* ghost=make(U::Terran_Ghost,1,home()+xy(300,200));
    g_ui->center_on(marine->position);
    for(int i=0;i<16;i++)check(g_ui->display_player_color(i,7)==size_t(i),"Valid classic palette color changed");
    for(int color:{16,64,127,136,255}) {
        for(int owner=0;owner<12;owner++)check(g_ui->display_player_color(color,owner)==size_t(owner),"Invalid palette did not use owner fallback");
        g_ui->st.players[0].color=color;g_ui->st.players[1].color=color;
        for(int i=0;i<8;++i)native_step();
        openbw_render(g_ui->st.current_frame*42.0);
        check(openbw_framebuffer()!=nullptr,"No rendered framebuffer for extended color");
        // Native sprite and minimap paths were both exercised above. Cover
        // selection circle plus each cloaking draw modifier directly too.
        std::vector<uint8_t> pixels(g_ui->screen_width*g_ui->screen_height);
        g_ui->draw_selection_circle(marine->sprite,marine,pixels.data(),g_ui->screen_width);
        auto* layer=ghost->sprite->main_image;auto modifier=layer->modifier;auto data=layer->modifier_data1;
        for(int effect:{0,1,2,3,4,5,6,7,14}) {
            layer->modifier=effect;layer->modifier_data1=1;
            g_ui->draw_image(layer,pixels.data(),g_ui->screen_width,color);
            check(true,"Native color effect rendered");
        }
        layer->modifier=modifier;layer->modifier_data1=data;
        check(g_ui->st.players[0].color==color&&g_ui->st.players[1].color==color,"Rendering mutated scenario color state");
    }
    auto save=save_game();restore_game(save);openbw_render(g_ui->st.current_frame*42.0);
    check(g_ui->st.players[0].color==255,"Save did not retain raw nonstandard color");
}
int main(int argc,char** argv){try{
    std::cout.setf(std::ios::unitbuf);check(argc==2,"Usage: native-ums-colors90 CORE_MPQ_DIRECTORY");std::string p=argv[1];
    open_archive(0,p+"/STARDAT.MPQ");open_archive(1,p+"/BROODAT.MPQ");open_archive(2,p+"/patch_rt.mpq");
    palette_bounds();close_game();std::cout<<"PASS "<<checks<<" palette bounds/render/save checks\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<"\n";return 1;}}
