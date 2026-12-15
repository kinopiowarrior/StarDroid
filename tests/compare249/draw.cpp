// Measure how the draw-mode difference affects the Classic indexed renderer.
// This does not capture Windows pixels. The second pass substitutes the PC
// revealed-burrow mode on a temporary test sprite, then restores its layers.
#define SD_FIXTURE_ONLY
#include "field.cpp"
static void sample(int type,int timer) {
    auto& g=*g_ui;
    g.st.game->pc_commands246=true;
    for(int k=0;k<44;k++) {
        g.st.tech_researched[0][TechTypes(k)]=true;
        g.st.game->tech_available[0][TechTypes(k)]=true;
    }
    if (type==13) {
        auto *other=g.create_initial_unit(g.get_unit_type(U(65)),xy(1192,1712),1);
        check(other,"Mine fixture");
        g.set_unit_order(other,g.get_order_type(Orders::Nothing));
    }
    auto* u=g.create_initial_unit(g.get_unit_type(U(type)),xy(1040,1712),0);
    check(u&&u->sprite,"Missing actor");
    if(g.us_hidden(u))g.show_unit(u);
    g.set_unit_order(u,g.get_order_type(Orders::Nothing));
    g.set_unit_order(u,g.get_order_type(type==13?Orders::SpiderMine:Orders::Burrowing));
    g.st.order_timer_counter=10;g.st.secondary_order_timer_counter=150;
    g.st.lcg_rand_state=type==13?322235:28633;g.st.current_frame=0;
    for(int frame=1;frame<=timer;++frame){
        ++g.st.current_frame;
        g.advance_spell_turn240();g.advance_chase_clear223();
        g.update_units();g.update_bullets();
    }
    g.fog_player=0;
    g.screen_pos=u->position-xy(320,200);
    auto* sp=u->sprite;
    check(sp!=nullptr,"Missing sprite");
    std::vector<uint8_t> bg(g.screen_width*g.screen_height);
    for (size_t i=0;i<bg.size();++i) bg[i]=uint8_t((i*13+23)%224);
    auto* capture=std::getenv("SD_TILES");
    if(capture)g.draw_tiles(bg.data(),g.screen_width);
    g.live_unit_sprite115.at(sp->index)=g.unit_sprite_class249(u,false);
    auto a=bg,b=bg;
    const auto rng=g.st.lcg_rand_state;
    const auto flags=u->detected_flags;
    const auto mode=sp->main_image->modifier;
    g.draw_sprite(sp,a.data(),g.screen_width);
    std::vector<std::pair<image_t*,int>> restore;
    check(sp->main_image->modifier==mode && rng==g.st.lcg_rand_state && flags==u->detected_flags,"Drawing changed state");
    for(auto* im:ptr(sp->images)) if (im->modifier==3 && (flags&1)) {
        restore.emplace_back(im,im->modifier);
        im->modifier=0;
    }
    g.draw_sprite(sp,b.data(),g.screen_width);
    for(auto& z:restore)z.first->modifier=z.second;
    size_t diff=0,active=0;
    for(size_t i=0;i<bg.size();++i){if(a[i]!=b[i])++diff;if(a[i]!=bg[i]||b[i]!=bg[i])++active;}
    if(capture && timer==98 && (type==38 || type==103 || type==13)){
        for(int mode:{0,1}) {
            std::ofstream fp(std::string(capture)+"/"+std::to_string(type)+"-"+std::to_string(mode)+".rgb",std::ios::binary);
            for (int y=176;y<224;++y) for(int x=288;x<352;++x) {
                auto idx=(mode?b:a)[y*g.screen_width+x];
                for(int j=0;j<3;++j)fp.put(char(g.tileset_img.wpe[4*idx+j]));
            }
            check(fp.good(),"Image capture");
        }
    }
    check(active>0 && diff==0,"Detected marker pixels");
    printf("draw %d %d %d %d %zu %zu %zu\n",type,timer,int(g.u_burrowed(u)),int(u->detected_flags&1),restore.size(),active,diff);
}
int main(int argc,char** argv){
 try {
    check(argc==3,"Expected data and geometry path");
    std::string core=argv[1];
    open_archive(0,core+"/StarDat.mpq");open_archive(1,core+"/BrooDat.mpq");open_archive(2,core+"/patch_rt.mpq");
    prepare("weave",argv[2]);
    for(int type:{37,38,41,46,50,103,13}) for(int frame:{35,70,73,74,75,76,98}) {
        fflush(nullptr);
        auto pid=fork();check(pid>=0,"fork");
        if(pid==0){sample(type,frame);fflush(nullptr);_exit(0);}
        int code=0;check(waitpid(pid,&code,0)==pid&&code==0,"draw child");
    }
 } catch (const std::exception& e){std::cerr<<"FAIL "<<e.what()<<"\n";return 1;}
}
