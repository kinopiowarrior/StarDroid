#define main retained_graphics140_main
#include "native_graphics_switch140.cpp"
#undef main

int main(int argc, char** argv) {
    try {
        need(argc==2,"Expected stock MPQ directory");
        const fs::path data=argv[1]; Gpu132Egl egl;
        open_archive(0,(data/"StarDat.mpq").string());
        open_archive(1,(data/"BrooDat.mpq").string());
        open_archive(2,(data/"patch_rt.mpq").string());
        open_archive(3,"app/src/main/assets/native/weave.scx");
        int races[8]={1,2}, controls[8]={1,1};
        configured_init(640,480,0,races,controls,2,true,false,true);
        set_graphics_memory_profile133(hd::CLASSIC133);
        g_ui->external_minimap=true;g_ui->hd2_output_requested=true;
        g_ui->hd2_visible_height=hd::hud_visible_rows(480,true);
        stardroid::gpu::use_automatic_optimizations166(1.f,true);
        native_diagnostics159::recorder().set_enabled(true);
        for(int i=0;i<16;++i){
            auto hash=net_hash();
            {hd::SceneScope scene(&stardroid::gpu::scene()); stardroid::gpu::DiagnosticFrame198 sample;
             native_diagnostics159::Scope world(native_diagnostics159::Stage::World,g_ui->st.current_frame);
             openbw_render(0);stardroid::gpu::scene().flush();}
            need(stardroid::gpu::valid() && net_hash()==hash,"GPU diagnostics changed stock simulation");
            glFinish();native_step();
        }
        auto report=native_diagnostics159::recorder().report();
        for(auto stage:{"world","terrain","sprites","fog"})need(report.find(std::string("GPU ")+stage+": samples=")!=std::string::npos,"Missing stock GPU phase");
        std::cout<<report.substr(report.find("GPU phase"),report.find("Hint rate")-report.find("GPU phase"));
        std::cout<<"PASS 16 stock core-data frames, Weave, unchanged simulation hashes\n";
        close_game();stardroid::gpu::release();
    } catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}
