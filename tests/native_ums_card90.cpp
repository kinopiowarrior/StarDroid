// Exercise the production command-card wire data during actual interceptor combat.
#define main triggers89_main
#include "native_ums_triggers89.cpp"
#undef main
#include <sstream>
static void select90(unit_t* u) {
    g_ui->current_selection.clear();g_ui->current_selection.push_back(g_ui->get_unit_id(u));
    g_ui->menu=0;g_ui->refresh_card();
}
static bool active90(char key) {
    std::istringstream lines(g_ui->card_text.c_str());std::string line;
    while(std::getline(lines,line)) {
        if(line.size()<2 || line[0]!=key || line[1]!='\t')continue;
        std::istringstream columns(line);std::string value;
        for(int i=0;i<=9;++i)if(!std::getline(columns,value,'\t'))return false;
        return value=="1";
    }
    throw std::runtime_error("Expected command absent from command card");
}
int main(int argc,char** argv){try{
    check(argc==2,"Usage: native-ums-card90 CORE_MPQS");std::string p=argv[1];
    open_archive(0,p+"/StarDat.mpq");open_archive(1,p+"/BrooDat.mpq");open_archive(2,p+"/patch_rt.mpq");
    for(U type:{U::Protoss_Carrier,U::Hero_Gantrithor,U::Protoss_Reaver,U::Hero_Warbringer}) {
        setup();auto* u=make(type,0,home()+xy(240,200));bool carrier=g_ui->unit_is_carrier(u);
        auto* target=make(U::Terran_Command_Center,1,u->position+xy(150,100));
        g_ui->st.alliances[0][1]=g_ui->st.alliances[1][0]=0;
        g_ui->trigger_add_unit_hangar(u,8);
        auto attack=carrier?Orders::CarrierAttack:Orders::ReaverAttack;
        g_ui->set_unit_order(u,g_ui->get_order_type(attack),target);select90(u);
        check(active90('a')&&!active90('h'),"Attack-target order does not highlight Attack");
        bool fired=false;int activeFrames=0;auto before=target->hp;
        for(int i=0;i<240;++i){
            native_step();select90(u);
            auto order=u->order_type->id;
            if(order==Orders::CarrierFight||order==Orders::CarrierAttack||order==Orders::CarrierMoveToAttack||
               order==Orders::ReaverFight||order==Orders::ReaverAttack||order==Orders::ReaverMoveToAttack){
                ++activeFrames;check(active90('a'),"Attack highlight disappears during fighter combat");
            }
            fired|=carrier?u->carrier.outside_count>0:u->reaver.outside_count>0;
        }
        check(fired&&activeFrames>10,"Fighter fixture never entered sustained combat");
        check(target->hp<before,"Fighters failed to damage their target");
        auto id=g_ui->get_unit_id(u);auto saved=save_game();restore_game(saved);u=g_ui->get_unit(id);
        select90(u);check(active90('a'),"Attack highlight lost across save/load");
        // Hold must stay Hold even while the fighters continue to engage.
        g_ui->set_unit_order(u,g_ui->get_order_type(carrier?Orders::CarrierHoldPosition:Orders::ReaverHoldPosition));
        for(int i=0;i<16;++i){native_step();select90(u);check(active90('h')&&!active90('a'),"Hold changed to Attack highlight");}
        g_ui->set_unit_order(u,g_ui->get_order_type(Orders::ReaverCarrierMove),u->position+xy(200,0));select90(u);
        check(active90('m')&&!active90('a'),"Fighter movement lacks Move highlight");
        g_ui->set_unit_order(u,g_ui->get_order_type(carrier?Orders::CarrierStop:Orders::ReaverStop));select90(u);
        check(active90('s')&&!active90('a'),"Stop retains Attack highlight");
        std::cout<<"PASS unit "<<int(type)<<": live fighter damage, sustained Attack, save/load, Hold, Move and Stop\n";
    }
    close_game();std::cout<<"PASS "<<checks<<" carrier/reaver command-card checks\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<"\n";return 1;}}
