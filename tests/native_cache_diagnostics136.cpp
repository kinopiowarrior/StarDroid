// Real engine/HD assets/GLES accounting. Sampling must not render or change a game.
#include "gpu132_egl.h"
#include "../native/gpu_renderer.h"
#define STARDROID_GPU_DIAGNOSTICS136 1
#define main retained_toggle136_main
#include "native_hd2_toggle127.cpp"
#undef main

static void gpu_frame136() {
    g_ui->external_minimap=true;g_ui->hd2_output_requested=true;
    g_ui->hd2_visible_height=hd::hud_visible_rows(openbw_framebuffer_height(),true);
    hd::SceneScope scope(&stardroid::gpu::scene());openbw_render(0);stardroid::gpu::scene().flush();
    need(stardroid::gpu::valid(),"GPU frame failed");
}
static std::array<uint64_t,32> sample136() {
    const auto before=world(),saved=save_game();const auto pending=g_ui->outgoing;
    const auto gpuBefore=stardroid::gpu::statistics();int frame=g_ui->st.current_frame;
    auto n=graphics_memory_stats136();
    need(n[0]==136,"Snapshot schema mismatch");
    need(world()==before&&save_game()==saved&&g_ui->outgoing==pending&&frame==g_ui->st.current_frame,
        "Cache sample changed simulation, save, frame or commands");
    const auto gpuAfter=stardroid::gpu::statistics();
    need(gpuBefore.uploads==gpuAfter.uploads&&gpuBefore.draws==gpuAfter.draws&&
        gpuBefore.readback_pixels==gpuAfter.readback_pixels,"Cache sample did GPU work");
    auto sprites=std::atomic_load(&hd::prepared_pack)->memory_stats133();
    auto terrain=g_ui->hd2_terrain.memory_stats133();auto composition=g_ui->hd2_details.memory_stats133();
    need(n[3]==sprites.decoded_bytes&&n[5]==sprites.decoded_entries&&n[6]==sprites.mapped_bytes&&n[28]==sprites.mapped_count,
        "Snapshot does not describe actual sprite ownership");
    need(n[12]==terrain.tile_bytes&&n[14]==terrain.water_bytes+terrain.stars_bytes&&n[15]==terrain.foliage_bytes&&
        n[17]==composition.total_bytes,"Snapshot does not describe actual terrain/composition ownership");
    need(n[18]==gpuAfter.hd_asset_bytes&&n[20]==gpuAfter.hd_cached_poses&&n[21]==gpuAfter.hd_transient_bytes&&
        n[22]==gpuAfter.hd_staging_bytes&&n[23]==gpuAfter.world_target_bytes&&n[24]==gpuAfter.uploads&&
        n[25]==gpuAfter.uploaded_bytes&&n[26]==gpuAfter.hd_resource_bytes&&n[31]==n[18]-n[21],
        "Snapshot does not describe actual GPU ownership");
    return n;
}
int main(int argc,char**argv) {try {
    std::cout.setf(std::ios::unitbuf);need(argc==4,"Usage: cache_diagnostics136 DATA PACK MAP");
    Gpu132Egl egl;fs::path data=argv[1];pack_path=argv[2];
    open_archive(0,(data/"StarDat.mpq").string());open_archive(1,(data/"BrooDat.mpq").string());open_archive(2,(data/"patch_rt.mpq").string());
    local_setup(argv[3]);g_ui->my_player=0;g_ui->fog_player=-1;g_ui->competitive=false;g_ui->hud_bottom_inset=104;
    const xy center{1032,761};g_ui->screen_pos=center-xy(W/2,H/2);g_ui->clamp_viewport();
    for(auto type:{UnitTypes::Protoss_Dragoon,UnitTypes::Terran_Battlecruiser})
        need(g_ui->create_completed_unit(g_ui->get_unit_type(type),center,0)!=nullptr,"Unit fixture failed");
    for(int i=0;i<8;++i)native_step();
    auto busy_snapshot=[](std::mutex& lock) {
        std::atomic<bool> held{false};
        std::thread holder([&]{std::lock_guard<std::mutex> guard(lock);held=true;
            std::this_thread::sleep_for(std::chrono::milliseconds(100));});
        while(!held.load())std::this_thread::yield();
        const auto result=graphics_memory_stats136();holder.join();
        need(result[0]==0,"Busy importer/decoder blocked sampling instead of reporting unavailable");
    };
    busy_snapshot(hd::loader_mutex);
    for(int profile:{hd::BASE133,hd::EXPANDED133}) {
        set_graphics_memory_profile133(profile);need(set_hd2_sprites(pack_path,true)==999,"HD catalog missing");
        busy_snapshot(std::atomic_load(&hd::active_pack)->mutex);
        render();auto cpu=sample136();
        need(cpu[17]>0&&cpu[12]>0,"CPU fixture did not populate composition/terrain accounting");
        gpu_frame136();auto warm=sample136();
        auto limits=hd::memory_limits133(profile);
        need(warm[1]==uint64_t(profile)&&warm[2]==1&&warm[4]==limits.sprite_bytes&&warm[13]==limits.terrain_bytes&&
            warm[16]==limits.foliage_bytes&&warm[19]==limits.gpu_bytes,"Applied budget snapshot incorrect");
        std::cout<<"CACHE profile="<<profile<<" sprites="<<warm[3]<<" mapped="<<warm[6]
            <<" terrain="<<warm[12]<<" composition="<<warm[17]<<" GPU="<<warm[18]<<" poses="<<warm[20]<<'\n';
        need(warm[3]>0&&warm[5]>0&&warm[6]>0&&warm[12]>0&&warm[18]>0&&warm[20]>0,
            "Real assets did not populate reported caches");
        render();gpu_frame136();auto hot=sample136();need(hot[7]>warm[7],"Reused sprite hits not reported");
        need(hot[3]<=hot[4]&&hot[12]<=hot[13]&&hot[15]<=hot[16]&&hot[31]<=hot[19],"Actual cache exceeded reported cap");
        // Account reads must also work when the renderer owns no current EGL context.
        need(eglMakeCurrent(egl.display,EGL_NO_SURFACE,EGL_NO_SURFACE,EGL_NO_CONTEXT),"Detach context failed");
        for(int i=0;i<10;++i)need(graphics_memory_stats136()==hot,"Context-free sample changed counters");
        need(eglMakeCurrent(egl.display,egl.surface,egl.surface,egl.context),"Restore context failed");
        uint64_t oldTrims=hot[29];trim_graphics_memory133();stardroid::gpu::trim_hd_resources();auto cleared=sample136();
        need(cleared[29]==oldTrims+1&&cleared[3]==0&&cleared[6]==0&&cleared[12]==0&&cleared[14]==0&&
            cleared[15]==0&&cleared[17]==0&&cleared[18]==0&&cleared[22]==0&&cleared[26]==0&&cleared[27]==0,
            "Trimmed caches not reported as empty");
        render();gpu_frame136();need(sample136()[3]>0,"Reload after trim missing from counters");
    }
    set_graphics_memory_profile133(hd::CLASSIC133);need(set_hd2_sprites(pack_path,false)==999,"Classic mode failed");
    stardroid::gpu::trim_hd_resources();auto classic=sample136();
    for(int i:{1,2,3,4,5,6,12,13,14,15,16,17,18,19,20,21,22,26,27,28,31})
        need(classic[i]==0,"Classic retained HD accounting in field "+std::to_string(i));
    need(classic[30]>=2,"Profile change accounting missing");
    std::cout<<"RESULT {\"passed\":true,\"checks\":"<<checks<<",\"profiles\":3,\"nativeTrims\":"<<classic[29]
        <<",\"gpuUploads\":"<<classic[24]<<",\"classicHdBytes\":0}\n";
    stardroid::gpu::release();close_game();return 0;
} catch(const std::exception&e) {std::cerr<<"FAIL "<<e.what()<<'\n';return 1;} }
