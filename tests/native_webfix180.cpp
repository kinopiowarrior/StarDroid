// Focused live-render regression. The reference composites authored baked RGBA
// over the same renderer's lit background without consulting material layers.
#define main retained_effect_capture_main192
#include "native_final_effects192.cpp"
#undef main

struct Reference180 {
    std::vector<uint8_t> pixels, mask;
    size_t bright = 0;
};

static Reference180 authored_web180(unit_t* unit, const std::vector<uint8_t>& background) {
    Reference180 result{background, std::vector<uint8_t>(W*H*4, 0), 0};
    auto pack=std::atomic_load(&hd::active_pack);
    need(unit&&unit->sprite&&pack, "Missing authored Web reference");
    unsigned visible=0;
    for (auto* image:ptr(unit->sprite->images)) {
        if(image->flags&image_t::flag_hidden)continue;
        need(unsigned(image->image_type->id)==951&&image->modifier==9&&image->remap_palette104==3,
             "Unexpected live Web image contract");
        ++visible;
        const auto sprite=pack->get(951,image->frame_index,false);
        need(sprite&&!sprite->poses.empty(), "Missing authored Web pose");
        const auto& pose=sprite->poses[0];
        const auto center=g_ui->get_image_center_map_position(image)-g_ui->screen_pos;
        const bool flip=image->flags&image_t::flag_horizontally_flipped;
        const int left=center.x*2+(flip?-pose.left-pose.width:pose.left), top=center.y*2+pose.top;
        for(int y=0;y<pose.height;++y)for(int x=0;x<pose.width;++x){
            int dx=left+x,dy=top+y;if(dx<0||dy<0||dx>=W*2||dy>=H*2)continue;
            const auto& texel=pose.first[size_t(y)*pose.stride+(flip?pose.width-1-x:x)];
            need(texel.team==0,"Web reference unexpectedly needs a player tint");
            if(!texel.a)continue;
            size_t pixel=size_t(dy)*W*2+dx,at=pixel*4;
            const unsigned rgb[3]={texel.r,texel.g,texel.b};
            result.mask[pixel]=1;
            for(int channel=0;channel<3;++channel)
                result.pixels[at+channel]=uint8_t((rgb[channel]*texel.a+background[at+channel]*(255-texel.a)+127)/255);
            if(texel.a>=200&&(unsigned(texel.r)+texel.g+texel.b)/3>=140){
                result.mask[pixel]=2;++result.bright;
            }
        }
    }
    need(visible==1,"Web reference requires one visible authored image");
    return result;
}

int main(int argc,char**argv){try{
    need(argc==6,"Usage: CORE HD CARBOT MAP OUT");Gpu132Egl egl;
    fs::path core=argv[1],map=argv[4],out=argv[5];fs::create_directories(out);
    open_archive(0,(core/"STARDAT.MPQ").string());open_archive(1,(core/"BROODAT.MPQ").string());
    open_archive(2,(core/"patch_rt.mpq").string());
    std::ofstream table(out/"samples.tsv");
    table<<"style\tcase\ttick\tlighting\trenderer\toracle_max\toracle_mean\toracle_pixels\tbright_pixels\tactual_bright_mean\texpected_bright_mean\tmaterial_prewarmed\n";
    unsigned parityMax=0;double parityMean=0;size_t samples=0,materialPrewarms=0,fieldSettings=0;
    for(int style=0;style<2;++style)for(int kind=0;kind<3;++kind){
        const char* label=style?"Carbot":"HD";
        const char* name=kind==0?"disruption-web":kind==1?"nexus-warp":"dark-swarm";
        setup(map);need(set_hd2_sprites(argv[style?3:2],true)>0,"Missing imported sprite pack");
        unit_t* unit=nullptr;xy point{1032,761};
        if(kind==0){g_ui->disruption_web(point,0);unit=find(UnitTypes::Spell_Disruption_Web);}
        else if(kind==2){g_ui->dark_swarm(point,0);unit=find(UnitTypes::Spell_Dark_Swarm);}
        else {unit=g_ui->create_unit(g_ui->get_unit_type(UnitTypes::Protoss_Nexus),point,0);
            need(unit&&unit->sprite,"Missing Nexus");
            g_ui->replace_sprite_images(unit->sprite,g_ui->get_image_type(ImageTypes::IMAGEID_Warp_Anchor),0_dir);
            g_ui->set_unit_order(unit,g_ui->get_order_type(Orders::IncompleteWarping));unit->remaining_build_time=8;}
        need(unit&&unit->sprite,"Missing live effect");
        const std::vector<int> ticks=kind==0?std::vector<int>{4,8,12,16,24,96}:kind==1?std::vector<int>{24,48}:std::vector<int>{24};
        for(int tick:ticks){
            while(g_ui->st.current_frame<tick)native_step();
            std::shared_ptr<const hd::Sprite> warmed;
            bool material=false;
            if(kind==0){auto pack=std::atomic_load(&hd::active_pack);
                warmed=pack->get(951,unit->sprite->main_image->frame_index,true);
                need(warmed&&!warmed->poses.empty(),"Unable to prewarm Web material");
                material=warmed->poses[0].material!=nullptr;
                if(!style)need(material,"HD Web material cache must be populated before rendering");
                materialPrewarms+=material;}
            for(int lighting=0;lighting<2;++lighting){
                hd::enhanced_effects.store(lighting);stardroid::gpu::set_lighting_test163(false);
                auto cpu=render(false,true),gpu=render(true,true);
                unsigned maximum=0;uint64_t sum=0;
                for(size_t i=0;i<cpu.size();++i){unsigned d=std::abs(int(cpu[i])-int(gpu[i]));maximum=std::max(maximum,d);sum+=d;}
                double mean=double(sum)/cpu.size();parityMax=std::max(parityMax,maximum);parityMean=std::max(parityMean,mean);
                need(maximum<=3&&mean<.05,"CPU/GLES mismatch in focused scene");
                auto record=[&](const std::string& renderer,const std::vector<uint8_t>& actual,bool gpuBackground){
                    std::vector<uint8_t> background;
                    if(kind==0){
                        // Suppress the pixels only. Hiding the actor would also
                        // remove its emitted light and invalidate the reference
                        // background (Cartooned Web has an authored emitter).
                        auto pack=std::atomic_load(&hd::active_pack);
                        auto sprite=pack->get(951,unit->sprite->main_image->frame_index,false);
                        auto& pose=const_cast<hd::Pose&>(sprite->poses[0]);const auto saved=pose;
                        pose.first=nullptr;
                        try{background=render(gpuBackground,true);}catch(...){pose=saved;throw;}
                        pose=saved;
                    }else{
                        auto flags=unit->sprite->flags;unit->sprite->flags|=sprite_t::flag_hidden;
                        background=render(gpuBackground,true);unit->sprite->flags=flags;
                    }
                    unsigned error=0;uint64_t total=0,actualLight=0,expectedLight=0;size_t covered=0,bright=0;
                    Reference180 reference;
                    if(kind==0){reference=authored_web180(unit,background);bright=reference.bright;
                        for(size_t pixel=0;pixel<reference.mask.size();++pixel)if(reference.mask[pixel]){
                            ++covered;for(int c=0;c<3;++c){size_t at=pixel*4+c;
                                unsigned d=std::abs(int(actual[at])-int(reference.pixels[at]));error=std::max(error,d);total+=d;
                                if(reference.mask[pixel]==2){actualLight+=actual[at];expectedLight+=reference.pixels[at];}}}
                        need(covered>100,"Authored Web reference is empty");}
                    table<<label<<'\t'<<name<<'\t'<<tick<<'\t'<<lighting<<'\t'<<renderer<<'\t'<<error<<'\t'
                         <<(covered?double(total)/(covered*3):0)<<'\t'<<covered<<'\t'<<bright<<'\t'
                         <<(bright?double(actualLight)/(bright*3):0)<<'\t'<<(bright?double(expectedLight)/(bright*3):0)<<'\t'<<material<<'\n';table.flush();
                    std::string stem=std::string(label)+"-"+name+"-"+std::to_string(tick)+"-light"+std::to_string(lighting)+"-"+renderer;
                    ppm(out/(stem+".ppm"),crop(actual,true));
                    if(kind==0&&tick==24){ppm(out/(stem+"-authored.ppm"),crop(reference.pixels,true));ppm(out/(stem+"-background.ppm"),crop(background,true));}
                    ++samples;
                };
                record("cpu",cpu,false);record("gpu",gpu,true);
                // The optimized lighting-field shader is a distinct production path.
                if(lighting&&tick==24){stardroid::gpu::set_lighting_test163(true);
                    record("gpu-field",render(true,true),true);
                    auto stats=stardroid::gpu::statistics();
                    need(stats.lighting_test&&!stats.lighting_fallback,"Optimized lighting setting fell back unexpectedly");
                    ++fieldSettings;stardroid::gpu::set_lighting_test163(false);}
            }
        }
        std::cout<<"PASS "<<label<<' '<<name<<std::endl;
    }
    close_game();stardroid::gpu::release();
    std::cout<<"RESULT {\"passed\":true,\"checks\":"<<checks<<",\"renderedFrames\":"<<frames
             <<",\"samples\":"<<samples<<",\"materialPrewarms\":"<<materialPrewarms
             <<",\"optimizedLightingSettingsVerified\":"<<fieldSettings
             <<",\"maximumCpuGpuDifference\":"<<parityMax<<",\"maximumCpuGpuMeanDifference\":"<<parityMean
             <<",\"realGLES\":true,\"renderer\":\""<<egl.renderer()<<"\"}"<<std::endl;
    return 0;
}catch(const std::exception&e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
