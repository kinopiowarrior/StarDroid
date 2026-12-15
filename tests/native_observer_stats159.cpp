// Statistics read the real engine data types, with caller-owned game data.
#define main observer_stats159_unused_main
#include "native_ums_triggers89.cpp"
#undef main
#include "../native/observer_stats159.h"
#include <sstream>

static std::vector<std::vector<std::string>> rows159(const std::string& text) {
    std::vector<std::vector<std::string>> rows;
    std::istringstream lines(text); std::string line;
    while (std::getline(lines,line)) {
        std::vector<std::string> row; std::istringstream fields(line);std::string field;
        while(std::getline(fields,field,'\t'))row.push_back(field);
        rows.push_back(row);
    }
    return rows;
}
static uint64_t world159() {std::vector<uint8_t>b;native_save::Codec codec(false,b,g_ui->st);codec.world();return native_save::hash(b);}
static std::string stats159() {
    auto before=world159();auto rng=g_ui->st.lcg_rand_state;auto outgoing=g_ui->outgoing;
    auto result=observer_stats159::snapshot(*g_ui,-1,7,[](int p){return p==0?std::string("A\tB\nC"):std::string("Player ")+std::to_string(p+1);});
    check(world159()==before&&g_ui->st.lcg_rand_state==rng&&g_ui->outgoing==outgoing,"Observer statistics altered simulation/input");
    return result;
}
static std::vector<std::string> job159(const std::string& text,int owner,int kind,int id) {
    for(auto& r:rows159(text))if(r.size()==10&&r[0]=="P"&&std::stoi(r[1])==owner&&std::stoi(r[2])==kind&&std::stoi(r[3])==id)return r;
    throw std::runtime_error("Missing production row "+std::to_string(id));
}
static unit_t* unit159(U type,int owner,xy pos) {
    auto* u=g_ui->create_completed_unit(g_ui->get_unit_type(type),pos,owner);
    check(u!=nullptr,"Statistics fixture could not create unit");return u;
}
static void jobs159() {
    setup();
    auto* barracks=unit159(U::Terran_Barracks,0,{1800,1800});
    auto* other=unit159(U::Terran_Barracks,0,{2200,1800});
    const auto* marine=g_ui->get_unit_type(U::Terran_Marine);
    const auto* ghost=g_ui->get_unit_type(U::Terran_Ghost);
    auto* child=g_ui->create_unit(U::Terran_Marine,{1800,1800},0);check(child!=nullptr,"Missing train child");
    barracks->current_build_unit=child;child->remaining_build_time=300;
    barracks->build_queue.push_back(marine);barracks->build_queue.push_back(ghost);barracks->build_queue.push_back(marine);
    other->build_queue.push_back(marine);other->remaining_build_time=120;
    auto* worker=unit159(U::Terran_SCV,0,{1700,1900});worker->build_queue.push_back(g_ui->get_unit_type(U::Terran_Command_Center));
    auto text=stats159();auto row=job159(text,0,1,int(U::Terran_Marine));
    check(std::stoi(row[4])==120&&std::stoi(row[6])==1&&std::stoi(row[7])==2,"Training aggregation duplicated child or lost queued/active units");
    row=job159(text,0,1,int(U::Terran_Ghost));check(row[4]=="0"&&row[5]=="0"&&row[6]=="1"&&row[7]=="0","Mixed queue count/progress wrong");
    for(auto& r:rows159(text))check(!(r.size()==10&&r[0]=="P"&&r[3]==std::to_string(int(U::Terran_Command_Center))),"Worker placement counted as production");
    // Morph queues belong to the unit itself, not the building union.
    auto* egg=unit159(U::Zerg_Egg,1,{1800,2200});egg->build_queue.push_back(g_ui->get_unit_type(U::Zerg_Zergling));egg->remaining_build_time=99;
    auto* lurker=unit159(U::Zerg_Lurker_Egg,1,{1900,2200});lurker->build_queue.push_back(g_ui->get_unit_type(U::Zerg_Lurker));lurker->remaining_build_time=155;
    auto* cocoon=unit159(U::Zerg_Cocoon,1,{2000,2200});cocoon->build_queue.push_back(g_ui->get_unit_type(U::Zerg_Guardian));cocoon->remaining_build_time=155;
    auto* hatchery=unit159(U::Zerg_Hatchery,1,{2300,2200});hatchery->build_queue.push_back(g_ui->get_unit_type(U::Zerg_Lair));hatchery->remaining_build_time=233;
    text=stats159();row=job159(text,1,1,int(U::Zerg_Zergling));check(row[4]=="99"&&row[7]=="2","Two-unit Zerg egg not included");
    check(job159(text,1,1,int(U::Zerg_Lurker))[7]=="1","Lurker morph missing");
    check(job159(text,1,1,int(U::Zerg_Guardian))[7]=="1","Cocoon morph missing");
    check(job159(text,1,1,int(U::Zerg_Lair))[4]=="233","Building morph missing");
    auto* academy=unit159(U::Terran_Academy,2,{2300,2600});auto* tech=g_ui->get_tech_type(TechTypes::Stim_Packs);
    academy->building.researching_type=tech;academy->building.upgrade_research_time=600;
    auto* forge=unit159(U::Protoss_Forge,2,{2600,2600});auto* upgrade=g_ui->get_upgrade_type(UpgradeTypes::Protoss_Ground_Weapons);
    forge->building.upgrading_type=upgrade;forge->building.upgrade_research_time=500;g_ui->st.upgrade_levels[2][upgrade->id]=2;
    text=stats159();row=job159(text,2,2,int(tech->id));check(row[4]=="600"&&row[8]==std::to_string(tech->icon)&&row[9]==std::to_string(tech->label),"Research localization metadata/progress missing");
    row=job159(text,2,3,int(upgrade->id));check(std::stoi(row[5])==upgrade->time_cost_base+2*upgrade->time_cost_factor,"Upgrade progress used viewing player's level");
    check(text.find("A B C")!=std::string::npos,"Names can inject wire rows");
    for(int i=0;i<100;i++)check(stats159()==text,"Read-only repeated query changed snapshot");
    std::cout<<"PASS real engine production data: mixed queues, duplicate child, worker destinations, Zerg eggs/morphs, research, upgrade levels, localization and read-only state\n";
}
static void counts159() {
    setup();auto* normal=unit159(U::Terran_Marine,2,{1700,1700});
    auto* support=unit159(U::Terran_Dropship,2,{1800,1700});
    auto* worker=unit159(U::Terran_SCV,2,{1900,1700});
    auto* larva=unit159(U::Zerg_Larva,2,{2000,1700});
    auto* scarab=unit159(U::Protoss_Scarab,2,{2100,1700});
    auto* clone=unit159(U::Terran_Marine,2,{2200,1700});g_ui->u_set_status_flag(clone,unit_t::status_flag_hallucination,true);
    check(observer_stats159::army_unit(*g_ui,normal)&&observer_stats159::army_unit(*g_ui,support),"Army excludes support units");
    check(!observer_stats159::army_unit(*g_ui,worker)&&!observer_stats159::army_unit(*g_ui,larva)&&!observer_stats159::army_unit(*g_ui,scarab)&&!observer_stats159::army_unit(*g_ui,clone),"Army includes worker/larva/ammo/hallucination");
    std::vector<std::string> player;
    for(auto& r:rows159(stats159()))if(r.size()==11&&r[0]=="R"&&r[1]=="2")player=r;
    check(!player.empty()&&player[8]=="1"&&player[9]=="2","Army/worker roster count wrong");
    auto empty=observer_stats159::snapshot(*g_ui,-1,0,[](int){return std::string();});check(rows159(empty).size()==1,"Inactive players leak into statistics");
    std::string bad(127,'x');bad+="\xe3\x81\x82";check(observer_stats159::safe_name(bad,0).size()==127,"UTF-8 boundary split");
    std::cout<<"PASS army/support counts, exclusions, empty roster and UTF-8 name bound\n";
}
int main(int argc,char**argv) {try {
    check(argc==2,"Expected external game data folder");std::string data=argv[1];
    open_archive(0,data+"/StarDat.mpq");open_archive(1,data+"/BrooDat.mpq");open_archive(2,data+"/patch_rt.mpq");
    jobs159();counts159();close_game();
    std::cout<<"RESULT {\"passed\":true,\"checks\":"<<checks<<",\"build\":159}\n";return 0;
}catch(const std::exception&e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
