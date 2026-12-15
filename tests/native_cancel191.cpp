// Exercise unchanged production native Escape semantics and export actual cards
// for the Android HUD/dispatch regression. Core game data remain caller supplied.
#include "cancel92-production.inc"
#include <fstream>
#include <filesystem>
static void card191(const std::string& dir, const std::string& name) {
    std::ofstream(dir+"/"+name+".card",std::ios::binary)<<g_ui->card_text.c_str();
}
static void escape191() {
    native_window::event_t e{};e.type=native_window::event_t::type_key_down;e.sym=27;e.scancode=41;
    check(g_ui->handle_game_input(e),"Escape not handled");
}
static void worker191(U type, const std::string& dir) {
    reset92();auto* w=make(type,0,home()+xy(200,150));select92(w);
    const std::string prefix=std::to_string(int(type));
    card191(dir,prefix+"-root");
    for(int mode:{0,1})for(int menu:{1,2})for(int repeat=0;repeat<3;++repeat){
        select92(w);
        if(mode){g_ui->sync_selection();g_ui->cmd_order(Orders::Move,w->position+xy(100,0),nullptr,false);flush92();}
        const auto order=w->order_type;const xy position=w->position;
        const auto wanted=menu==1?play_ui::C_BUILDMENU:play_ui::C_ADVMENU;
        int index=-1;for(int i=0;i<int(g_ui->card.size());++i)if(g_ui->card[i].act==wanted)index=i;
        check(index>=0,"Worker build submenu not available");
        check(g_ui->run_command(0,index),"Open submenu failed");
        check(g_ui->menu==menu,"Wrong submenu");
        card191(dir,prefix+"-"+std::to_string(menu));
        g_ui->outgoing.clear();escape191();
        check(g_ui->menu==0&&!g_ui->pending_build&&!g_ui->targeting,"Escape failed to return to root");
        check(g_ui->outgoing.empty(),"Local cancel emitted simulation order");
        check(w->position==position&&w->order_type==order,"Local cancel changed worker order/position");
        bool build=false;for(auto c:g_ui->card)build|=c.act==play_ui::C_BUILDMENU;
        check(build,"Root worker commands not immediately restored");
        escape191();check(g_ui->outgoing.empty(),"Repeated idle Escape emitted simulation order");
    }
    select92(w);g_ui->menu=1;g_ui->refresh_card();
    int index=-1;
    U building=type==U::Terran_SCV?U::Terran_Supply_Depot:type==U::Protoss_Probe?U::Protoss_Pylon:U::Zerg_Hatchery;
    for(int i=0;i<int(g_ui->card.size());++i)if(g_ui->card[i].act==play_ui::C_BUILD&&g_ui->card[i].ut==building)index=i;
    check(index>=0&&g_ui->run_command(0,index)&&g_ui->pending_build,"Real build command did not enter placement");
    card191(dir,prefix+"-placement");
    g_ui->outgoing.clear();const auto pos=w->position;escape191();
    check(!g_ui->pending_build&&!g_ui->menu&&g_ui->outgoing.empty()&&w->position==pos,"Placement cancel moved worker or issued build");
    g_ui->start_target(play_ui::T_ATTACK);escape191();check(!g_ui->targeting,"Target cancel failed");
    std::cout<<"PASS worker "<<int(type)<<": repeated basic/advanced cancel idle and moving, placement and targeting; no movement required\n";
}
int main(int argc,char** argv){try{
    check(argc==3,"Usage: native_cancel191 DATA CARD_DIR");std::string data=argv[1],dir=argv[2];
    std::filesystem::create_directories(dir);
    open_archive(0,data+"/StarDat.mpq");open_archive(1,data+"/BrooDat.mpq");open_archive(2,data+"/patch_rt.mpq");
    for(U type:{U::Terran_SCV,U::Zerg_Drone,U::Protoss_Probe})worker191(type,dir);
    construction92();boundaries92();close_game();
    std::cout<<"PASS "<<checks<<" native cancellation checks\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
