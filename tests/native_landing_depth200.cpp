// Compare complete production worlds with each overlapping building isolated.
#include "gpu132_egl.h"
#include "../native/gpu_renderer.h"
#define main retained_burrow_main
#include "native_normal197_burrow.cpp"
#undef main
#include "async_fixture159.h"

namespace gpu=stardroid::gpu;
namespace fs=std::filesystem;
static unsigned frames=0, checks200=0;
static size_t failures=0, checked_pixels=0;
static void require(bool ok,const char* message){++checks200;if(!ok)throw std::runtime_error(message);}

static std::vector<uint8_t> frame(bool gpu_mode) {
    auto& c=*g_ui;
    std::vector<uint8_t> pixels(size_t(W)*H*16);
    c.external_minimap=true;c.hd2_output_requested=true;c.hd2_visible_height=H;
    if(gpu_mode){
        hd::SceneScope scope(&gpu::scene());openbw_render(0);gpu::scene().flush();
        require(gpu::valid() && gpu::world_width()>=W && gpu::world_height()>=H,"Missing GLES world");
        pixels=gpu132_read_texture(gpu::world_texture(),gpu::world_width(),gpu::world_height());
    }else render_world_pixels(pixels.data(),W*8,W*2,H*2,0);
    ++frames;return pixels;
}
static std::vector<size_t> order(){
    auto& c=*g_ui;c.prepare_visible_sprites127();std::vector<size_t> ids;
    for(const auto& pair:c.sorted_sprites)ids.push_back(pair.second->index);
    return ids;
}
static size_t slot(const std::vector<size_t>& list,const unit_t* u){
    auto it=std::find(list.begin(),list.end(),u->sprite->index);
    require(it!=list.end(),"Fixture absent from camera");return size_t(it-list.begin());
}
static void hd_body(const unit_t* u,const fs::path& dir,unsigned color){
    const size_t index=hd::slot_for(unsigned(u->sprite->main_image->image_type->id));require(index!=hd::body_count,"No HD mapping for building");
    const auto& body=hd::bodies[index];auto bytes=async_fixture159::animation(body.frames,color);
    // Isolate diffuse mode and render opaque, distinct colours on both sheets.
    std::fill(bytes.begin()+0x158+12,bytes.begin()+0x158+7*12,0);
    const auto put16=[&](size_t off,unsigned value){bytes[off]=uint8_t(value);bytes[off+1]=uint8_t(value>>8);};
    const size_t table=0x158+7*12;
    for(size_t f=0;f<body.frames;++f){
        const size_t row=table+16*f;
        put16(row,0);put16(row+4,8);put16(row+6,4);put16(row+8,16);put16(row+10,16);
        const uint32_t flags=stardroid::remastered::Frame::canvas_placed;
        for(unsigned j=0;j<4;++j)bytes[row+12+j]=uint8_t(flags>>(8*j));
    }
    const size_t d=0x158;unsigned first=unsigned(bytes[d])|(unsigned(bytes[d+1])<<8)|(unsigned(bytes[d+2])<<16)|(unsigned(bytes[d+3])<<24);
    for(size_t p=first+128;p<first+128+64;p+=8)std::fill(bytes.begin()+p+4,bytes.begin()+p+8,0);
    std::ofstream out(dir/body.filename,std::ios::binary);out.write(reinterpret_cast<const char*>(bytes.data()),bytes.size());
}
static void active(unit_t* u,xy here,int state,xy destination){
    auto& c=*g_ui;c.move_unit(u,here);
    c.set_unit_order(u,c.get_order_type(Orders::BuildingLand),destination);
    u->order_state=state;u->building.is_landing=state>=2;
}
static void hide(unit_t* u,bool hidden){if(hidden)u->sprite->flags|=sprite_t::flag_hidden;else u->sprite->flags&=~sprite_t::flag_hidden;}
static bool equal_pixel(const std::vector<uint8_t>& a,const std::vector<uint8_t>& b,size_t i){return std::memcmp(a.data()+i,b.data()+i,3)==0;}
static void check_pixels(unit_t* back,unit_t* front,bool gpu_mode,const char* label,bool baseline){
    auto before=world197();
    auto both=frame(gpu_mode);hide(back,true);auto fore=frame(gpu_mode);
    hide(front,true);auto empty=frame(gpu_mode);hide(back,false);auto rear=frame(gpu_mode);hide(front,false);
    require(before==world197(),"Renderer altered synchronized world state");
    size_t overlap=0,wrong=0,fore_pixels=0,back_pixels=0;
    for(size_t i=0;i<both.size();i+=4){
        fore_pixels+=!equal_pixel(fore,empty,i);back_pixels+=!equal_pixel(rear,empty,i);
        if(equal_pixel(fore,empty,i)||equal_pixel(rear,empty,i)||equal_pixel(rear,fore,i))continue;
        ++overlap;if(!equal_pixel(both,fore,i))++wrong;
    }
    if(!overlap)std::cerr<<label<<" gpu="<<gpu_mode<<" samples="<<fore_pixels<<","<<back_pixels<<" frame="<<front->sprite->main_image->frame_index<<","<<back->sprite->main_image->frame_index<<" offsets="<<front->sprite->main_image->offset.y<<","<<back->sprite->main_image->offset.y<<"\n";
    require(overlap>0,"Test failed to overlap visible building pixels");
    if(!baseline)require(wrong==0,"Nearer landing building painted behind farther building");
    checked_pixels+=overlap;failures+=wrong;
    std::cout<<"PIXELS "<<label<<" gpu="<<gpu_mode<<" overlap="<<overlap<<" wrong="<<wrong<<"\n";
}
int main(int argc,char** argv){try{
    require(argc==4,"Usage: landing-depth200 CLASSIC_DATA FIXTURE_DIR baseline|candidate");
    const bool baseline=std::string(argv[3])=="baseline";
    const fs::path core=argv[1],pack=argv[2];fs::create_directories(pack);
    Gpu132Egl egl;std::cout.setf(std::ios::unitbuf);
    open_archive(0,(core/"StarDat.mpq").string());open_archive(1,(core/"BrooDat.mpq").string());open_archive(2,(core/"patch_rt.mpq").string());
    open_archive(3,"app/src/main/assets/native/weave.scx");int races[8]={0,0},slots[8]={1,2};
    configured_init(W,H,0,races,slots,3,true,false,false);
    auto& c=*g_ui;
    auto* a=create197(UnitTypes::Terran_Barracks);auto* plane=create197(UnitTypes::Terran_Wraith);auto* b=create197(UnitTypes::Terran_Factory);
    require(a&&b&&plane,"Create overlapping fixture");
    c.order_BuildingLiftoff(a);c.order_BuildingLiftoff(b);require(c.u_flying(a)&&c.u_flying(b),"Lift-off failed");
    const xy center{832,752};c.screen_pos=center-xy{320,240};c.fog_player=-1;c.my_player=0;
    c.move_unit(plane,center+xy{190,0});plane->sprite->elevation_level=a->sprite->elevation_level;
    hd_body(a,pack,0xf800);hd_body(b,pack,0x07e0);hd::async_render159=false;hd::enhanced_effects=false;
    // Shadows and overlays can be translucent. Compare exact opaque main-image coverage.
    for(auto* u:{a,b})for(auto* image:ptr(u->sprite->images))if(image!=u->sprite->main_image)image->flags|=image_t::flag_hidden;
    for(bool remastered:{false,true}){
        require(set_hd2_sprites(pack.string(),remastered)==2,"HD fixture not loaded");c.prepare_hd2_palette();
        for(int phase:{1,2,3}){
            for(int flip:{0,1}){
                unit_t* far=flip?a:b;unit_t* near=flip?b:a;
                const xy far_at=center-xy{0,1},near_at=center+xy{0,1};
                const xy far_target=phase==1?center+xy{0,96}:far_at+xy{0,phase==2?40:1};
                const xy near_target=phase==1?center-xy{0,96}:near_at+xy{0,phase==2?40:1};
                active(far,far_at,phase,far_target);active(near,near_at,phase,near_target);
                auto sorted=order();auto old_slot=slot(sorted,plane);if(!baseline)require(slot(sorted,far)<slot(sorted,near),"Visible Y lost to allocation or destination");
                c.set_unit_order(a,c.get_order_type(Orders::Nothing));c.set_unit_order(b,c.get_order_type(Orders::Nothing));
                require(slot(order(),plane)==old_slot,"Non-landing aircraft slot changed");active(far,far_at,phase,far_target);active(near,near_at,phase,near_target);
                for(bool accelerated:{false,true})check_pixels(far,near,accelerated,remastered?"HD":"Classic",baseline);
            }
        }
        active(a,center,3,center);active(b,center,3,center);
        auto equal=order();c.set_unit_order(a,c.get_order_type(Orders::Nothing));c.set_unit_order(b,c.get_order_type(Orders::Nothing));
        require(order()==equal,"Equal-Y landings lost native deterministic order");
    }
    require(baseline?failures>0:failures==0,"Baseline failed to reproduce or candidate regressed");
    gpu::release();std::cout<<"RESULT {\"checks\":"<<checks200<<",\"frames\":"<<frames<<",\"overlapPixels\":"<<checked_pixels<<",\"wrongPixels\":"<<failures<<"}\n";
    return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<"\n";return 1;}}
