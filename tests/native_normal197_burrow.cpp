// Real burrow orders and production sprite rendering. Original game archives
// and Remastered artwork are supplied by the caller and never bundled.
#include "runtime.cpp"
#include <iostream>
#include <fstream>
#include <filesystem>

using namespace bwgame;
namespace hd=stardroid::remastered::live;
static constexpr int W=640,H=480;
#ifndef NORMAL197_EXPECT_FIXED
#define NORMAL197_EXPECT_FIXED 1
#endif
static unsigned checks=0;
static void need(bool ok,const char* message){++checks;if(!ok)throw std::runtime_error(message);}
static std::vector<uint8_t> sprites197(bool remastered,bool lighting) {
    auto& c=*g_ui;
    std::vector<uint8_t> indexed(W*H,64),classic(W*H*4),output(W*H*16);
    c.hd2_palette.prepare(c.tileset_img.wpe.data());
    c.hd2_palette.ready=remastered;
    hd::LightingFrame lights;lights.reset(W*2,H*2);lights.enabled=lighting;
    hd::LightingScope lighting_scope(lighting?&lights:nullptr);
    c.hd2_details.begin(remastered,indexed.data(),W,W,H,H,c.tileset_img.wpe.data());
    {hd::ObserveFrame observe(&c.hd2_details);c.draw_sprites(indexed.data(),W);}
    for(size_t i=0;i<indexed.size();++i)std::memcpy(classic.data()+i*4,c.tileset_img.wpe.data()+size_t(indexed[i])*4,4);
    c.hd2_details.present(output.data(),W*8,classic.data(),W*4,W,H,2);
    return output;
}
static std::vector<uint8_t> world197(){
    std::vector<uint8_t> bytes;native_save::Codec codec(false,bytes,g_ui->st);codec.world();return bytes;
}
static size_t marker197(unit_t* u,bool hd_mode,bool lighting) {
    auto* image=u->sprite->main_image;
    const auto before=world197();
    const auto with=sprites197(hd_mode,lighting);
    const auto flags=image->flags;
    image->flags|=image_t::flag_hidden;
    const auto without=sprites197(hd_mode,lighting);
    image->flags=flags;
    need(world197()==before,"Rendering changed the simulation state");
    size_t changed=0;
    for(size_t i=0;i<with.size();i+=4)changed+=std::memcmp(with.data()+i,without.data()+i,3)!=0;
    return changed;
}
static unit_t* create197(UnitTypes type) {
    auto& c=*g_ui;
    for(int y=128;y<2000;y+=128)for(int x=128;x<2000;x+=128){
        xy pos{x,y};if(!c.unit_type_can_fit_at(c.get_unit_type(type),pos))continue;
        bool empty=true;for(auto* other:c.find_units({pos-xy{80,80},pos+xy{80,80}})){(void)other;empty=false;}
        if(empty)return c.create_initial_unit(c.get_unit_type(type),pos,0);
    }
    throw std::runtime_error("No safe location for burrow fixture");
}
int main(int argc,char** argv){try {
    need(argc==4,"Usage: normal197_burrow CLASSIC_DATA NORMALIZED_HD_PACK OUTPUT_DIR");
    const std::filesystem::path data=argv[1],output=argv[3];std::filesystem::create_directories(output);
    open_archive(0,(data/"StarDat.mpq").string());open_archive(1,(data/"BrooDat.mpq").string());open_archive(2,(data/"patch_rt.mpq").string());
    open_archive(3,"app/src/main/assets/native/weave.scx");int races[8]={0,0},slots[8]={1,2};
    configured_init(W,H,0,races,slots,3,true,false,false);
    auto pack=hd::read_pack(argv[2]);need(pack->count>=6,"Targeted authored sprite pack missing");
    std::atomic_store(&hd::active_pack,std::shared_ptr<const hd::Pack>(pack));
    hd::async_render159=false;
    auto& c=*g_ui;std::vector<unit_t*> units;
    for(auto type:{UnitTypes::Zerg_Drone,UnitTypes::Zerg_Zergling,UnitTypes::Zerg_Hydralisk,UnitTypes::Zerg_Defiler,UnitTypes::Zerg_Infested_Terran,UnitTypes::Zerg_Lurker}){
        auto* u=create197(type);need(u,"Create unit failed");units.push_back(u);
        c.issue_order(u,false,c.get_order_type(Orders::Burrowing),{});
    }
    for(int frame=0;frame<130;++frame)native_step();
    for(auto* u:units){
        need(c.u_burrowed(u)&&u->order_type->id!=Orders::Burrowing,"Real burrow order did not settle");
        need(!c.i_flag(u->sprite->main_image,image_t::flag_hidden),"Engine hid own burrow marker");
        c.screen_pos=u->position-xy{W/2,H/2};
        // Isolate the renderer's visibility gates from the map's layout. These
        // masks represent owner, detector, and fog observations at one frame.
        const auto visibility=u->sprite->visibility_flags;const auto detected=u->detected_flags;
        for(auto& tile:c.st.tiles){tile.visible&=~3u;tile.explored&=~3u;}
        u->sprite->visibility_flags|=3u;u->detected_flags|=3u;
        c.fog_player=0;c.my_player=0;
        const auto classic=sprites197(false,false);
        // A partial import or cold/unavailable HD body must retain the exact
        // Classic frame. This exercises the complete draw_sprites fallback.
        const auto active=std::atomic_exchange(&hd::active_pack,std::shared_ptr<const hd::Pack>(hd::read_pack("")));
        const auto missing=sprites197(true,true);
        std::atomic_store(&hd::active_pack,active);
        need(missing==classic,"Unavailable HD artwork changed Classic fallback pixels");
        const size_t sd=marker197(u,false,false),baked=marker197(u,true,false),lit=marker197(u,true,true);
        need(sd>0,"Classic owner burrow marker is absent");
        need(baked>0,"Remastered owner burrow marker is absent with effects off");
        need(NORMAL197_EXPECT_FIXED?lit>0:lit==0,"Unexpected Remastered owner marker with effects on");
        need(sprites197(false,false)==classic,"Returning to Classic changed its frame");
        c.fog_player=1;c.my_player=1;
        need(!c.unit_hidden_by_fog(u),"Detected enemy was hidden");
        const auto enemy=marker197(u,true,true);need(NORMAL197_EXPECT_FIXED?enemy>0:enemy==0,"Unexpected detected enemy marker");
        u->detected_flags&=~2u;
        need(c.unit_hidden_by_fog(u)&&!c.unit_has_cloak_shimmer(u),"Undetected burrow became visible");
        need(marker197(u,true,false)==0&&marker197(u,true,true)==0,"Undetected enemy leaked a burrow marker");
        u->detected_flags|=2u;u->sprite->visibility_flags&=~2u;
        need(marker197(u,true,true)==0,"Enemy in explored fog leaked a marker");
        u->sprite->visibility_flags=visibility;u->detected_flags=detected;c.fog_player=0;c.my_player=0;
        std::cout<<"CASE {\"unit\":"<<unsigned(u->unit_type->id)<<",\"image\":"<<unsigned(u->sprite->main_image->image_type->id)
                 <<",\"frame\":"<<u->sprite->main_image->frame_index<<",\"classicPixels\":"<<sd<<",\"bakedPixels\":"<<baked
                 <<",\"litPixels\":"<<lit<<",\"detectedEnemyPixels\":"<<enemy<<",\"undetectedEnemyPixels\":0,\"fogEnemyPixels\":0,\"missingHdClassicExact\":true}\n";
        // Preserve Classic bytes for exact comparison with the published source.
        std::ofstream file(output/("classic-"+std::to_string(unsigned(u->unit_type->id))+".rgba"),std::ios::binary);
        file.write(reinterpret_cast<const char*>(classic.data()),classic.size());need(bool(file),"Classic capture write failed");
    }
    for(auto* u:units)c.unburrow_unit(u);
    for(int frame=0;frame<80;++frame)native_step();
    for(auto* u:units)need(!c.u_burrowed(u),"Unburrow order did not complete");
    std::cout<<"RESULT {\"passed\":true,\"checks\":"<<checks<<",\"units\":6,\"realBurrowOrders\":true,\"hiddenEnemyMarkers\":0}\n";
    return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
