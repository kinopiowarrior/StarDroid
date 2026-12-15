#define main integration89_main
#include "native_ums_integration89.cpp"
#undef main
#include "../native/diagnostics_game159.h"
int main(int argc,char**argv){try{
    need89(argc==2,"CORE_DIR");core89(argv[1]);
    open_archive(3,"app/src/main/assets/native/weave.scx");
    int races[8]={1,2},slots[8]={1,2};
    configured_init(640,480,0,races,slots,3,true,false,false);
    g_ui->competitive=false;
    g_ui->rep_on=false;
    native_diagnostics159::recorder().set_enabled(true);
    auto world_before_render=world_bytes89();
    render_world_pixels(nullptr,0,0,0,0);
    need89(world_bytes89()==world_before_render,"Instrumented world rendering changed simulation");
    auto rendered=native_diagnostics159::recorder().report();
    for(const char* stage:{"world","terrain","sprites","fog"})
        need89(rendered.find(std::string("Stage ")+stage+": calls=1")!=std::string::npos,"Actual world stage timing hook missing");
    native_diagnostics159::recorder().set_enabled(false);
    auto initial=save_game();const auto hash=sync89();
    native_diagnostics159::recorder().set_enabled(true);
    native_diagnostics159::poll(g_ui,g_campaign);
    need89(sync89()==hash&&save_game()==initial,"Observation changed live or serialized state");
    for(int f=0;f<1440;++f){native_step();native_diagnostics159::poll(g_ui,g_campaign);}
    const auto observed_hash=sync89();const auto observed=save_game();
    auto report=native_diagnostics159::recorder().report();
    need89(report.find("Stage simulation: calls=1440")!=std::string::npos,"Actual native simulation timing hook not installed");
    restore_game(initial);native_diagnostics159::reset_game();native_diagnostics159::recorder().set_enabled(false);
    for(int f=0;f<1440;++f)native_step();
    need89(sync89()==observed_hash,"Diagnostics changed deterministic simulation hash");
    need89(save_game()==observed,"Diagnostics changed complete save snapshot");
    command(50,1,0,0,0);need89(native_diagnostics159::enabled(),"Diagnostic command enable");
    need89(std::string(text_query(20)).find("recording: ON")!=std::string::npos,"Native diagnostic report query");
    command(50,0,0,0,0);need89(!native_diagnostics159::enabled(),"Diagnostic command disable");
    close_game();
    std::cout<<"RESULT {\"passed\":true,\"framesPerVariant\":1440,\"identicalSnapshot\":true,\"identicalHash\":true,\"worldStagesVerified\":true}\n";
    return 0;
}catch(const std::exception&e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
