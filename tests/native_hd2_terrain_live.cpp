#include "../native/runtime.cpp"
#include <filesystem>
#include <fstream>
#include <iostream>
#include <set>
namespace fs=std::filesystem;
using namespace bwgame;
constexpr int W=640,H=480;
using Pixels=std::vector<uint32_t>;
static void need(bool v,const char* why){if(!v)throw std::runtime_error(why);}
static Pixels frame(){Pixels out(W*H*4);render_world_pixels(reinterpret_cast<uint8_t*>(out.data()),W*8,W*2,H*2,0);return out;}
static std::vector<uint8_t> world_state(){std::vector<uint8_t> out;native_save::Codec codec(false,out,g_ui->st);codec.world();return out;}
static void ppm(const fs::path& path,const Pixels& data){std::ofstream f(path,std::ios::binary);f<<"P6\n1280 960\n255\n";for(auto c:data)f.write(reinterpret_cast<const char*>(&c),3);}
int main(int argc,char** argv){try{
    need(argc==4,"usage: live DATA PACK OUTPUT");const fs::path data=argv[1],pack=argv[2],out=argv[3];
    const char* files[]={"StarDat.mpq","BrooDat.mpq","patch_rt.mpq","StarCraft.mpq","BroodWar.mpq"};
    for(int i=0;i<5;++i)open_archive(i,(data/files[i]).string());
    std::set<unsigned> tilesets;
    for(int mission:{1,4,9,101,306,404,401,307}){
        open_archive(3,(data/(mission>=300?"BroodWar.mpq":"StarCraft.mpq")).string());
        openbw_init_campaign(W,H,mission);need(g_ui!=nullptr,"mission initialization failed");g_ui->fog_player=-1;
        need(set_hd2_sprites("",false)==0,"Classic switch failed");const auto classic=frame();const auto before=world_state();
        need(set_hd2_sprites(pack.string(),true)>0,"HD pack failed");const auto hd=frame();
        need(world_state()==before,"HD terrain rendering changed simulation state");
        stardroid::remastered::live::enhanced_effects.store(false);const auto flat=frame();
        need(world_state()==before,"Disabling lighting/effects changed simulation");
        stardroid::remastered::live::enhanced_effects.store(true);
        need(frame()==hd,"Lighting/effects off/on did not restore paused frame");
        need(g_ui->hd2_terrain.tile_count()>1000,"HD terrain missing for mission");
        need(g_ui->hd2_terrain.resident_bytes()>0,"HD terrain not drawn");
        need(g_ui->hd2_terrain.foliage_enabled(),"Mission foliage metadata not loaded");
        need(g_ui->hd2_terrain.foliage_last_draws()<=256&&g_ui->hd2_terrain.foliage_last_texels()<=(1u<<20),"Mission foliage exceeded work limit");
        size_t changed=0;for(size_t p=0;p<hd.size();++p)changed+=hd[p]!=classic[p];need(changed>10000,"terrain stayed classic");
        const auto scenery_draws=g_ui->hd2_terrain.foliage_last_draws();
        tilesets.insert(unsigned(g_ui->game_st.tileset_index));
        ppm(out/(std::to_string(mission)+"-flat.ppm"),flat);
        ppm(out/(std::to_string(mission)+"-classic.ppm"),classic);ppm(out/(std::to_string(mission)+"-hd2.ppm"),hd);
        // Unexplored tiles cannot retain HD textures through the fog pass.
        g_ui->fog_player=0;for(auto& tile:g_ui->st.tiles){tile.visible=255;tile.explored=255;}
        for(auto& group:g_ui->st.player_units)for(auto* u:ptr(group))if(u->sprite)u->sprite->visibility_flags=0;
        const auto unseen_hd=frame();set_hd2_sprites("",false);const auto unseen_classic=frame();
        need(unseen_hd==unseen_classic,"HD data leaked through unexplored fog");
        std::cout<<"PASS mission "<<mission<<" tileset "<<g_ui->game_st.tileset_index<<" changed "<<changed<<" scenery "<<scenery_draws<<"\n";
        close_game();
    }
    need(tilesets.size()==8,"mission test did not cover all8tilesets");
    std::cout<<"PASS all8authoredmissiontilesets, immutable simulation, fog\n";
    return 0;
}catch(const std::exception&e){std::cerr<<e.what()<<'\n';return 1;}}
