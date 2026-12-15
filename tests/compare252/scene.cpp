// Render original units at camera cuts, uncloaking transitions and playfield edges.
// The software pass, GLES pass and a repeat software pass share a simulation tick.
#include "classic_review252.h"
int main(int argc,char**argv) {try{
    if(argc==4)return retained_classic169(3,argv);
    need(argc==3,"Pass data and map");
    const fs::path root=argv[1];
    Gpu132Egl context;
    std::cout<<context.renderer()<<" "<<context.version()<<std::endl;
    open_archive(0,(root/"StarDat.mpq").string());open_archive(1,(root/"BrooDat.mpq").string());open_archive(2,(root/"patch_rt.mpq").string());
    local_setup(argv[2]);g_ui->my_player=0;g_ui->fog_player=-1;g_ui->competitive=false;g_ui->hud_bottom_inset=104;g_ui->host_controls_edge_scroll=true;
    openbw_set_external_cursor(1);
    const xy center{1032,761};g_ui->screen_pos=center-xy(W/2,H/2);g_ui->clamp_viewport();
    const UnitTypes types[]={UnitTypes::Terran_Wraith,UnitTypes::Protoss_Dark_Templar,UnitTypes::Terran_Ghost,UnitTypes::Zerg_Hydralisk,UnitTypes::Protoss_Zealot,UnitTypes::Protoss_Observer,UnitTypes::Zerg_Mutalisk,UnitTypes::Zerg_Lurker};
    std::vector<unit_t*> units;
    for(int i=0;i<8;++i){auto*u=g_ui->create_completed_unit(g_ui->get_unit_type(types[i]),center+xy((i%4-2)*73,(i/4-1)*93),i%2);need(u&&u->sprite,"spawn failed");units.push_back(u);}
    for(int i=0;i<8;++i)native_step();hd::enhanced_effects.store(false);
    unsigned failures=0;size_t bytes=0;int n=0;
    auto test=[&](std::string label){
      auto cpu=render_review169(false),gpu=render_review169(true),again=render_review169(false);
      need(cpu.size()==gpu.size(),"frame geometry");
      int count=0,stale=0;size_t first=0;
      for(size_t j=0;j<cpu.size();j+=4){
        if(std::memcmp(&cpu[j],&gpu[j],4)){if(!count)first=j/4;++count;}
        if(std::memcmp(&cpu[j],&again[j],4))++stale;
      }
      if(count||stale){std::cout<<"DIFF "<<label<<" pixels "<<count<<" cpu-repeat "<<stale<<" at "<<first%openbw_framebuffer_width()<<","<<first/openbw_framebuffer_width()<<std::endl;failures++;}
      bytes+=cpu.size();n++;
    };
    auto* ship=units[0]; auto* image=ship->sprite->main_image;
    const auto saved=*image;
    for(int mode:{0,2,3,5,7,8,9,10,13,14,16,17}) for(bool flip:{false,true}){
      *image=saved;image->modifier=mode;image->modifier_data1=mode==16?0:mode==13?1:4;image->modifier_data2=0;
      if(mode==9)image->remap_palette104=2;
      if(flip)image->flags^=image_t::flag_horizontally_flipped;
      for(auto loc:{xy{6,3},xy{639,4},xy{0,373},xy{630,371},xy{365,211}}) {
        g_ui->screen_pos=ship->sprite->position-loc; g_ui->clamp_viewport();
        test(std::to_string(mode)+"-"+std::to_string(flip)+"-"+std::to_string(loc.x)+"-"+std::to_string(loc.y));
      }
    }
    *image=saved;
    // Use each distortion image referenced by the installed images.dat.
    // Reuse the host sprite so the same map background is available for every cut.
    int stock=0;
    for(const auto& t:g_ui->game_st.image_types.vec){
      if(t.modifier!=8)continue;
      auto* grp=g_ui->eud109_current_grp109(unsigned(t.id));
      if(!grp||grp->frames.empty())continue;
      ++stock;
      *image=saved; image->image_type=&t; image->modifier=8; image->grp=grp;
      for(auto idx:{0u,unsigned(grp->frames.size()/2)})for(int dx:{2,9,31}) {
        image->frame_index=idx;
        g_ui->screen_pos=ship->sprite->position-xy(640-dx,366);
        g_ui->clamp_viewport();
        test("effect-"+std::to_string(unsigned(t.id))+"-"+std::to_string(idx)+"-"+std::to_string(dx));
      }
    }
    std::cout<<"STOCK "<<stock<<" distortion images"<<std::endl;
    *image=saved;
    for(auto res:{xy{640,480},xy{852,480},xy{1040,624},xy{912,512},xy{640,480}}){
      openbw_resize(res.x,res.y);
      g_ui->screen_pos=center-xy(res.x/2,res.y/2);g_ui->clamp_viewport();
      for(auto view:{-1,0,1,0}) {
        g_ui->fog_player=view;
        for(int rad:{0,1,3}){
          g_ui->fog_blur_radius=rad;
          test("fog-"+std::to_string(res.x)+"-"+std::to_string(view)+"-"+std::to_string(rad));
        }
      }
    }
    auto stats=stardroid::gpu::statistics();need(stats.classic_draws>0,"Missing real draws");
    std::cout<<"RESULT "<<n<<" frames "<<bytes/4<<" pixels "<<failures<<" failures "<<stats.classic_draws<<" GPU draws"<<std::endl;
    close_game();stardroid::gpu::release();
    return failures?2:0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<std::endl;return 1;}}
