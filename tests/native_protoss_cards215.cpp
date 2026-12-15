// State/dispatch checks for Protoss structure cards. The Android verifier
// resolves each listed icon to its original 1.16.1 buttonset position.
#define main retained_protoss_fixture215
#include "native_larva214.cpp"
#undef main
#include "card_slots215.h"
#include <map>

struct Structure215 {
    U type;
    const char* name;
    std::initializer_list<int> idle;
    int upgrade = -1;
    int research = -1;
};

static const Structure215 stock[] = {
    {U::Protoss_Nexus,"nexus",{64,286}},
    {U::Protoss_Robotics_Facility,"robotics",{69,83,84,286}},
    {U::Protoss_Pylon,"pylon",{}},
    {U::Protoss_Assimilator,"assimilator",{}},
    {U::Protoss_Observatory,"observatory",{276,317},39},
    {U::Protoss_Gateway,"gateway",{65,66,67,61,286}},
    {U::Protoss_Photon_Cannon,"cannon",{229,230}},
    {U::Protoss_Citadel_of_Adun,"citadel",{307},34},
    {U::Protoss_Cybernetics_Core,"core",{306,304,281},14},
    {U::Protoss_Templar_Archives,"archives",{275,277,318,371,381,385},40,19},
    {U::Protoss_Forge,"forge",{305,303,310},13},
    {U::Protoss_Stargate,"stargate",{70,72,71,60,286}},
    {U::Protoss_Fleet_Beacon,"beacon",{319,320,321,368,383},41,25},
    {U::Protoss_Arbiter_Tribunal,"tribunal",{280,278,322},44,21},
    {U::Protoss_Robotics_Support_Bay,"support",{314,315,316},35},
    {U::Protoss_Shield_Battery,"battery",{308}}
};

static void emit(unit_t* u, const std::string& name, std::initializer_list<int> enabled,
                 std::initializer_list<int> disabled = {}, int button_set = -1) {
    selectUnit(u);
    require(g_ui->current_selection.size()==1,"Building was not selected");
    emit_card215("protoss-" + name, button_set < 0 ? int(u->unit_type->id) : button_set, enabled, disabled);
}

int main(int argc, char** argv) {
    try {
        require(argc == 3, "Expected core directory and stock melee map");
        std::string data = argv[1];
        open_archive(0, data + "/StarDat.mpq");
        open_archive(1, data + "/BrooDat.mpq");
        open_archive(2, data + "/patch_rt.mpq");
        open_archive(3, argv[2]);
        int races[8] = {2,1}, slots[8] = {1,2};
        configured_init(640,480,0,races,slots,2,true,false,false);
        g_ui->competitive = false;
        tick(8);
        g_ui->st.current_minerals[0] = g_ui->st.current_gas[0] = 50000;
        g_ui->st.supply_available[0][size_t(race_t::protoss)] = fp1::integer(200);
        std::map<U,unit_t*> units;
        int placed = 0;
        for (const auto& s : stock) {
            auto* u = spawn(s.type, 192 + 224 * (placed % 6), 1000 + 192 * (placed / 6));
            units[s.type] = u;
            ++placed;
        }
        for (const auto& s : stock) {
            auto* u = units.at(s.type);
            g_ui->u_unset_status_flag(u,unit_t::status_flag_disabled);
            std::string name = s.name;
            emit(u, name + "-idle", s.idle);
            if (g_ui->ut_requires_psionic_matrix(u)) {
                g_ui->u_set_status_flag(u,unit_t::status_flag_disabled);
                emit(u, name + "-unpowered", {}, {}, 228);
                g_ui->u_unset_status_flag(u,unit_t::status_flag_disabled);
            }
            g_ui->u_unset_status_flag(u,unit_t::status_flag_completed);
            if (g_ui->unit_is_factory(u)) emit(u,name + "-warping",{286,236},{},232);
            else emit(u,name + "-warping",{236},{},231);
            g_ui->u_set_status_flag(u,unit_t::status_flag_completed);
            if (s.research >= 0) {
                g_ui->action_select(0,u);
                require(g_ui->action_research(0,g_ui->get_tech_type(TechTypes(s.research))),"Failed to begin research");
                emit(u,name + "-researching",{236});
                require(g_ui->action_cancel_research(0),"Research cancel failed");
                emit(u,name + "-research-cancelled",s.idle);
            }
            if (s.upgrade >= 0) {
                g_ui->action_select(0,u);
                require(g_ui->action_upgrade(0,g_ui->get_upgrade_type(UpgradeTypes(s.upgrade))),"Failed to begin upgrade");
                emit(u,name + "-upgrading",{236});
                require(g_ui->action_cancel_upgrade(0),"Upgrade cancel failed");
                emit(u,name + "-upgrade-cancelled",s.idle);
            }
        }
        struct Producer {
            U type, product;
            const char* name;
            std::initializer_list<int> partial;
        };
        const Producer production[] = {
            {U::Protoss_Nexus,U::Protoss_Probe,"nexus",{64,286,236}},
            {U::Protoss_Robotics_Facility,U::Protoss_Shuttle,"robotics",{69,83,84,286,236}},
            {U::Protoss_Gateway,U::Protoss_Zealot,"gateway",{65,66,67,61,286,236}},
            {U::Protoss_Stargate,U::Protoss_Scout,"stargate",{70,72,71,60,286,236}}
        };
        for (const auto& item : production) {
            auto* u = units.at(item.type);
            std::string name=item.name;
            g_ui->action_select(0,u);
            for (int count=1; count<=5; ++count) {
                require(g_ui->action_train(0,g_ui->get_unit_type(item.product)),"Could not queue unit");
                if (count==1 || count==4) emit(u,name + "-queue-" + std::to_string(count),item.partial);
            }
            emit(u,name + "-queue-full",{286,236});
            require(g_ui->card.at(button(C::C_CANCEL)).eud_cancel_slot96==254,"Wrong queue cancel selection");
            require(g_ui->action_cancel_build_queue(0,254),"Cancel Last failed");
            emit(u,name + "-queue-cancelled",item.partial);
            while (!u->build_queue.empty()) require(g_ui->action_cancel_build_queue(0,254),"Queue cleanup failed");
        }
        auto* gateway=units.at(U::Protoss_Gateway);
        g_ui->st.completed_unit_counts[0][U::Protoss_Cybernetics_Core]=0;
        g_ui->st.completed_unit_counts[0][U::Protoss_Templar_Archives]=0;
        emit(gateway,"gateway-prereqs",{65,286},{66,67,61});
        g_ui->st.completed_unit_counts[0][U::Protoss_Fleet_Beacon]=0;
        g_ui->st.completed_unit_counts[0][U::Protoss_Arbiter_Tribunal]=0;
        emit(units.at(U::Protoss_Stargate),"stargate-prereqs",{70,60,286},{72,71});
        g_ui->st.completed_unit_counts[0][U::Protoss_Observatory]=0;
        g_ui->st.completed_unit_counts[0][U::Protoss_Robotics_Support_Bay]=0;
        emit(units.at(U::Protoss_Robotics_Facility),"robotics-prereqs",{69,286},{83,84});
        auto* forge=units.at(U::Protoss_Forge);
        for (auto id : {UpgradeTypes::Protoss_Ground_Weapons,UpgradeTypes::Protoss_Ground_Armor,UpgradeTypes::Protoss_Plasma_Shields})
            g_ui->st.upgrade_levels[0][id]=1;
        emit(forge,"forge-level-two-prereqs",{},{305,303,310});
        auto* battery=units.at(U::Protoss_Shield_Battery);
        battery->lockdown_timer=1; // Script-disabled building, without losing Pylon power.
        emit(battery,"battery-disabled",{});
        battery->lockdown_timer=0;
        battery->energy=0_fp8;
        emit(battery,"battery-empty-energy",{308});
        g_ui->st.tech_researched[0][TechTypes::Psionic_Storm]=true;
        g_ui->st.tech_researching[0][TechTypes::Maelstrom]=true;
        const_cast<game_state&>(g_ui->game_st).tech_available[0][TechTypes::Hallucination]=false;
        g_ui->st.upgrade_levels[0][UpgradeTypes::Argus_Talisman]=1;
        emit(units.at(U::Protoss_Templar_Archives),"archives-prior-research",{318,371});
        for (U type : {U::Special_Stasis_Cell_Prison,U::Special_Khaydarin_Crystal_Form,
                       U::Special_Protoss_Temple,U::Special_XelNaga_Temple,U::Special_Warp_Gate,
                       U::Special_Protoss_Beacon}) {
            auto* landmark=spawn(type,320 + (int(type)%8)*192,480);
            emit(landmark,"landmark-" + std::to_string(int(type)),{});
        }
        for (U type : {U::Special_Zerg_Flag_Beacon,U::Special_Terran_Flag_Beacon,U::Special_Protoss_Flag_Beacon}) {
            auto* flag=spawn(type,320 + (int(type)%4)*160,720);
            auto name="ctf-" + std::to_string(int(type));
            flag->ctf_placed105=false;
            emit(flag,name,{283});
            require(g_ui->card.size()==1 && g_ui->card.front().eud_build_order96==int(Orders::CTFCOP2),"Place COP dispatch");
            flag->ctf_placed105=true;
            emit(flag,name + "-placed",{}, {}, 228);
        }
        close_game();
        std::cout<<"PASS Protoss buildings, power, warp-in, tech, prerequisites and production queues\n";
    } catch (const std::exception& e) {
        std::cerr<<"FAIL "<<e.what()<<'\n'; return 1;
    }
}
