// Pass the retail archives and the fixture from create_eud_text_refresh96.py.
#define EUD_AI96_NO_MAIN
#include "native_eud_ai96.cpp"

int main(int argc,char** argv) {
    try {
        check96(argc==3,"Usage: retail_briefing222 CORE_DIR FIXTURE");
        core89(argv[1]);
        load96(argv[2]);
        auto& ui=*g_campaign;
        ui.eud95_initialize();
        trigger::action action{};
        action.type=9;
        action.string_index=1;
        const std::string before="4265666f7265";
        command(55,0,0,0,0);
        ui.on_scenario_action(0,action);
        check96(ui.events.find("\th\n")!=a_string::npos,"Optional text was not marked hidden");
        check96(std::string(text_query(16)).find(before)==std::string::npos,"Optional EUD caption shown");
        check96(std::string(ui.eud96_text_view96()).find(before)!=std::string::npos,"Local option changed map memory");
        action.flags=4;
        ui.events.clear();
        ui.on_scenario_action(0,action);
        check96(ui.events.find("\th\n")==a_string::npos,"Always Display text hidden");
        check96(std::string(text_query(16)).find(before)!=std::string::npos,"Forced EUD caption missing");
        ui.st.current_frame=2000;
        ui.scenario_text_tick96();
        check96(std::string(ui.eud96_text_view96()).find(before)==std::string::npos,"Canonical clock modified");
        check96(std::string(text_query(16)).find(before)!=std::string::npos,"Fast sim expired caption before real time");
        ui.captions222[0][2].until=std::chrono::steady_clock::now();
        check96(std::string(text_query(16)).find(before)==std::string::npos,"Real-time expiry ignored");
        command(55,1,0,0,0);
        action.flags=0;
        ui.on_scenario_action(0,action);
        check96(std::string(text_query(16)).find(before)!=std::string::npos,"Enabled optional EUD caption missing");
        auto saved=ui.save_caption_rows222();
        ui.captions222={};
        ui.restore_caption_rows222(saved.data(),saved.size());
        check96(std::string(text_query(16)).find(before)!=std::string::npos,"Saved display deadline lost");
        check96(ui.captions222[0][0].scripted && ui.captions222[0][0].text.empty(),"Saved hidden caption made visible");
        ui.eud95_write_bytes(0x640b60+4*218,0,1);
        check96(std::string(text_query(16)).find(before)==std::string::npos,"Map clearing text did not clear HUD override");
        std::cout<<"PASS "<<checks96<<" caption checks\n";
        return 0;
    } catch(const std::exception& e) {
        std::cerr<<e.what()<<'\n';return 1;
    }
}
