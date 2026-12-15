// Real simulation timelines and complete production CPU/GLES world frames.
// Original artwork is supplied externally and is never distributed with this test.
#include "gpu132_egl.h"
#include "../native/gpu_renderer.h"
#define main retained_normal197_burrow_main
#include "native_normal197_burrow.cpp"
#undef main

namespace gpu=stardroid::gpu;
static unsigned compared198=0,misplaced198=0,shadow_samples198=0,held198=0;
static std::filesystem::path captures198;
static bool baseline198=false;
static std::vector<uint8_t> render198(bool accelerated) {
    const auto before=world197();const auto commands=g_ui->outgoing;const int tick=g_ui->st.current_frame;
    std::vector<uint8_t> pixels(size_t(W)*H*16);
    g_ui->external_minimap=true;g_ui->hd2_output_requested=true;g_ui->hd2_visible_height=H;
    if(accelerated) {
        gpu::use_automatic_optimizations166(1.f,hd::enhanced_effects.load());
        hd::SceneScope scene(&gpu::scene());openbw_render(0);gpu::scene().flush();
        need(gpu::valid()&&gpu::world_width()==W*2&&gpu::world_height()==H*2,"Wrong GLES world target");
        pixels=gpu132_read_texture(gpu::world_texture(),W*2,H*2);
    } else render_world_pixels(pixels.data(),W*8,W*2,H*2,0);
    need(world197()==before&&g_ui->outgoing==commands&&g_ui->st.current_frame==tick,"Render changed simulation or pending commands");
    return pixels;
}
static std::vector<uint8_t> compare198(const std::string& name) {
    const auto cpu=render198(false),actual=render198(true);
    need(cpu.size()==actual.size(),"CPU/GLES sizes differ");
    unsigned max=0;size_t changed=0;
    for(size_t i=0;i<cpu.size();++i){const unsigned delta=std::abs(int(cpu[i])-int(actual[i]));max=std::max(max,delta);changed+=delta!=0;}
    std::cout<<"CASE "<<name<<" max="<<max<<" changed="<<changed<<'\n';
    need(max<=3,"CPU/GLES timeline pixels differ beyond rounding tolerance");
    ++compared198;return actual;
}
static void save198(const std::string& name,const std::vector<uint8_t>& bytes) {
    std::ofstream out(captures198/(name+".rgba"),std::ios::binary);
    out.write(reinterpret_cast<const char*>(bytes.data()),bytes.size());need(bool(out),"Capture write failed");
}
static std::vector<uint8_t> crop198(const std::vector<uint8_t>& pixels,xy center,int radius=38) {
    std::vector<uint8_t> crop;
    for(int y=(center.y-radius)*2;y<(center.y+radius)*2;++y)
        for(int x=(center.x-radius)*2;x<(center.x+radius)*2;++x) {
            need(x>=0&&y>=0&&x<W*2&&y<H*2,"Unit crop escaped viewport");
            const auto at=(size_t(y)*W*2+x)*4;crop.insert(crop.end(),pixels.begin()+at,pixels.begin()+at+4);
        }
    return crop;
}
static void shadow198(unit_t* unit,const std::vector<uint8_t>& with) {
    for(auto* image:ptr(unit->sprite->images)) {
        if(image->modifier!=10||g_ui->i_flag(image,image_t::flag_hidden))continue;
        const auto pack=std::atomic_load(&hd::active_pack);const unsigned id=unsigned(image->image_type->id);
        if(pack->source[id]<0)continue;
        const auto& anim=*pack->animations[pack->source[id]];
        if(anim.frames()[image->frame_index].flags!=8)continue;
        const auto flags=image->flags;image->flags|=image_t::flag_hidden;
        const auto without=render198(true);image->flags=flags;
        const auto center=g_ui->get_image_center_map_position(image)-g_ui->screen_pos;
        size_t different=0,far=0;
        for(int y=0;y<H*2;++y)for(int x=0;x<W*2;++x) {
            const size_t at=(size_t(y)*W*2+x)*4;
            if(std::memcmp(with.data()+at,without.data()+at,3)) {
                ++different;if(std::abs(x-center.x*2)>70||std::abs(y-center.y*2)>70)++far;
            }
        }
        ++shadow_samples198;misplaced198+=far!=0;
        std::cout<<"SHADOW {\"tick\":"<<g_ui->st.current_frame<<",\"image\":"<<id<<",\"frame\":"<<image->frame_index
                 <<",\"pixels\":"<<different<<",\"farPixels\":"<<far<<"}\n";
        if(!baseline198)need(far==0,"Transition shadow still draws far from its unit");
    }
}
int main(int argc,char** argv) {try {
    need(argc==5,"Usage: normal198-render CLASSIC_DATA HD_PACK OUTPUT baseline|candidate");
    const std::filesystem::path data=argv[1];captures198=argv[3];std::filesystem::create_directories(captures198);
    baseline198=std::string(argv[4])=="baseline";need(baseline198||std::string(argv[4])=="candidate","Unknown variant");
    Gpu132Egl context;
    open_archive(0,(data/"StarDat.mpq").string());open_archive(1,(data/"BrooDat.mpq").string());open_archive(2,(data/"patch_rt.mpq").string());
    open_archive(3,"app/src/main/assets/native/weave.scx");int races[8]={0,0},slots[8]={1,2};
    configured_init(W,H,0,races,slots,3,true,false,false);
    auto pack=hd::read_pack(argv[2]);need(pack->count>=13,"Actual shadow/body/dust pack incomplete");
    std::atomic_store(&hd::active_pack,std::shared_ptr<const hd::Pack>(pack));hd::async_render159=false;
    hd::enhanced_effects=true;g_ui->prepare_hd2_palette();g_ui->fog_player=-1;g_ui->my_player=0;
    g_ui->draw_ui_elements=false;g_ui->hud_bottom_inset=0;g_ui->host_controls_edge_scroll=true;
    std::vector<unit_t*> units;
    for(auto type:{UnitTypes::Zerg_Drone,UnitTypes::Zerg_Zergling,UnitTypes::Zerg_Hydralisk,UnitTypes::Zerg_Defiler,UnitTypes::Zerg_Infested_Terran,UnitTypes::Zerg_Lurker}){
        auto* unit=create197(type);need(unit,"Could not create burrowing unit");units.push_back(unit);
        g_ui->issue_order(unit,false,g_ui->get_order_type(Orders::Burrowing),{});
    }
    g_ui->screen_pos={192,0};
    std::vector<std::vector<uint8_t>> held_pixels;
    for(unsigned tick=0;tick<=156;++tick) {
        if(tick==120)for(auto* unit:units)g_ui->unburrow_unit(unit);
        const bool sample=tick<=40||tick==60||tick==80||tick==100||tick>=120;
        if(sample) {
            const auto pixels=compare198("timeline-"+std::to_string(tick));
            if(tick<=40||tick>=120)for(auto* unit:units)shadow198(unit,pixels);
            if(tick==13||tick==16||tick==19||tick==22||tick==60||tick==124||tick==128||tick==136)
                save198("timeline-"+std::to_string(tick),pixels);
            if(tick==60||tick==80||tick==100) {
                size_t index=0;
                for(auto* unit:units) {
                    need(g_ui->u_burrowed(unit),"Held unit unexpectedly surfaced");
                    const auto center=unit->position-g_ui->screen_pos;
                    auto crop=crop198(pixels,center);
                    if(tick==60)held_pixels.push_back(crop);
                    else need(crop==held_pixels[index],"Held marker changed over time");
                    ++index;++held198;
                }
            }
        }
        native_step();
    }
    need(shadow_samples198>0,"Timeline never exercised a visible legacy shadow crop");
    need(baseline198?misplaced198>0:misplaced198==0,"Unexpected displacement reproduction/fix result");
    for(auto* unit:units)need(!g_ui->u_burrowed(unit),"Real unburrow did not complete");
    // The persistent target is reused while the viewport moves away and back;
    // fresh frames must not retain the old transition's shadow pixels.
    const auto camera=g_ui->screen_pos;
    const auto before=compare198("camera-before");g_ui->screen_pos={1000,1000};compare198("camera-away");
    g_ui->screen_pos=camera;need(compare198("camera-return")==before,"Previous frames left stale shadow pixels");
    gpu::release();close_game();
    std::cout<<"RESULT {\"passed\":true,\"baseline\":"<<(baseline198?"true":"false")<<",\"checks\":"<<checks
             <<",\"comparedFrames\":"<<compared198<<",\"shadowSamples\":"<<shadow_samples198<<",\"misplacedSamples\":"<<misplaced198
             <<",\"heldSamples\":"<<held198<<",\"realGLES\":true,\"realBurrowOrders\":true,\"physicalAndroidTested\":false}\n";
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';gpu::release();return 1;}}
