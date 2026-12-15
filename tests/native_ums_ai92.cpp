// Narrow AI opcode regression plus the actual map which exposed the gap.
#define main integration89_main
#include "native_ums_integration89.cpp"
#undef main
static void give_money92(){
    close_game();open_archive(3,"app/src/main/assets/native/weave.scx");
    g_skirmish_expansion=true;mp_slot slot{0,race_t::zerg};init_game(640,480,0,&slot,1,false,1);
    need89(g_campaign!=nullptr,"Missing scenario AI");
    g_campaign->melee_ai=false;g_campaign->threads.clear();g_campaign->towns={};
    g_ui->competitive=false;g_ui->rep_on=false;
    // A synthetic script uses real bytecode: give_money; wait1; give_money; stop.
    auto& script=g_campaign->scripts[0];auto original=script;
    script={10,0,0,0,82,2,1,0,82,36};
    for(int owner:{0,6})for(uint32_t minerals:{0u,499u,500u,501u,2000u,2500u,0x80000000u,0xffffffffu})for(uint32_t gas:{0u,499u,500u,501u,2000u,2500u,0x80000000u,0xffffffffu}){
        g_campaign->ai_error.clear();g_campaign->ai_clock=0;
        g_ui->st.current_minerals.fill(123);g_ui->st.current_gas.fill(321);
        g_ui->st.current_minerals[owner]=minerals;g_ui->st.current_gas[owner]=gas;
        campaign_ai::thread t;t.owner=owner;t.pc=4;t.id=0x32545354;
        g_campaign->ai_run(t);
        need89(g_campaign->ai_error.empty()&&!t.done&&t.pc==8&&t.wake==1,"give_money stopped or misaligned its script");
        need89(uint32_t(g_ui->st.current_minerals[owner])==minerals+(minerals<500?2000:0),"give_money mineral threshold/addition is wrong");
        need89(uint32_t(g_ui->st.current_gas[owner])==gas+(gas<500?2000:0),"give_money gas threshold/addition is wrong");
        int other=owner?0:6;need89(g_ui->st.current_minerals[other]==123&&g_ui->st.current_gas[other]==321,"give_money changed another owner");
        g_campaign->ai_clock=1;g_campaign->ai_run(t);
        need89(t.done&&t.pc==10&&g_campaign->ai_error.empty(),"give_money failed to continue to stop");
        need89(uint32_t(g_ui->st.current_minerals[owner])==minerals+(minerals<500?2000:0)&&uint32_t(g_ui->st.current_gas[owner])==gas+(gas<500?2000:0),"Repeated give_money added resources above threshold");
    }
    g_campaign->ai_clock=0;g_campaign->threads.clear();campaign_ai::thread t;t.owner=6;t.pc=4;t.id=0x32545354;g_campaign->threads.push_back(t);
    g_ui->st.current_minerals[6]=499;g_ui->st.current_gas[6]=500;
    auto before=world_bytes89();auto saved=save_game();g_campaign->ai_run(g_campaign->threads[0]);auto after=world_bytes89();
    restore_game(saved);compare_world89(before,"give_money pending thread changed after save restore");
    g_campaign->ai_run(g_campaign->threads[0]);compare_world89(after,"give_money continuation diverged after save restore");
    script=std::move(original);
    std::cout<<"PASS AI give_money: independent0/499/500/501/2000/2500/high-bit boundaries, owner isolation, repeated calls, bytecode continuation and exact save continuation\n";
}
int main(int argc,char** argv){try{
    std::cout.setf(std::ios::unitbuf);need89(argc>=2,"Usage: native-ums-ai92 CORE_MPQ_DIR [SPECIAL_FORCES_MAP] [FRAMES]");core89(argv[1]);give_money92();
    if(argc>=3)corpus89(argv[2],argc>3?std::stoi(argv[3]):12000);
    close_game();std::cout<<"PASS "<<checks89<<" UMS AI92 checks\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';if(g_campaign)std::cerr<<"AI ERROR: "<<g_campaign->ai_error<<'\n';return 1;}}
