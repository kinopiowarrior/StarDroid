// Exercises the stock card and dispatch independently of the Android renderer.
#define main retained_larva214
#include "native_larva214.cpp"
#undef main
#include <set>
#include "card_slots215.h"

static void expect(std::initializer_list<std::string> enabled,
                   std::initializer_list<std::string> disabled = {}) {
    g_ui->refresh_card();
    std::multiset<std::string> actual, expected(enabled);
    for (const auto& c : g_ui->card)
        actual.insert(std::string(c.enabled ? "" : "-") + c.label);
    for (const auto& name : disabled) expected.insert("-" + name);
    if (actual != expected) {
        std::string msg = "Card mismatch. Got";
        for (const auto& name : actual) msg += " [" + name + "]";
        msg += " expected";
        for (const auto& name : expected) msg += " [" + name + "]";
        throw std::runtime_error(msg);
    }
}

static void addon(unit_t* parent, U child, unit_t* idleFacility) {
    selectUnit(parent);
    tap(button(C::C_TRAIN, child));
    require(g_ui->pending_addon != nullptr, "no placement preview");
    emit_card215(child == U::Terran_Machine_Shop ? "screen-factory-placement" : "screen-facility-placement",230,{236});
    expect({"Cancel"});
    int cancel = button(C::C_CANCEL_MODE);
    int oldToken = g_ui->command_token(g_ui->card.at(cancel));
    tap(cancel);
    require(!g_ui->pending_build && !g_ui->unit_is_building_addon(parent), "placement Cancel failed");

    tap(button(C::C_TRAIN, child));
    g_ui->center_on(parent->sprite->position);
    auto point = parent->sprite->position - g_ui->screen_pos;
    g_ui->place_pending(point.x, point.y);
    for (int i=0; i<180 && !g_ui->unit_is_building_addon(parent); ++i) tick(1);
    require(g_ui->unit_is_building_addon(parent), "real add-on did not start");
    bool producer = g_ui->unit_is_factory(parent);
    emit_card215(producer ? "screen-factory-adding" : "screen-facility-adding",int(parent->unit_type->id),
                 producer ? std::vector<int>{286,236} : std::vector<int>{236});
    if (producer) expect({"Cancel", "Set Rally Point"});
    else expect({"Cancel"});
    require(g_ui->card.at(button(C::C_CANCEL)).unit == 52, "add-on Cancel has wrong opcode");
    command(35, cancel, oldToken, 0, 0);
    tick(2);
    require(g_ui->unit_is_building_addon(parent), "stale placement Cancel removed live add-on");
    if (idleFacility) {
        selectUnit(idleFacility);
        emit_card215("screen-other-facility",116,{241,242,248,117,118,282});
        require(button(C::C_RESEARCH) >= 0, "peer facility lost idle research");
        selectUnit(parent);
    }
    tap(button(C::C_CANCEL));
    tick(10);
    require(!g_ui->unit_is_building_addon(parent), "add-on Cancel failed");
}

int main(int argc, char** argv) {
    try {
        require(argc == 3, "pass Classic data directory and gameplay113-stopped.scx");
        std::string data = argv[1];
        open_archive(0, data + "/StarDat.mpq"); open_archive(1, data + "/BrooDat.mpq");
        open_archive(2, data + "/patch_rt.mpq"); open_archive(3, argv[2]);
        int races[8] = {1,1}, slots[8] = {1,2};
        configured_init(640, 480, 0, races, slots, 2, true, false, false, nullptr, false, false, true);
        g_ui->competitive=false;
        tick(16);
        auto* nexus=spawn(U::Protoss_Nexus, 320, 1200);
        selectUnit(nexus); emit_card215("screen-nexus-idle",154,{64,286});
        expect({g_ui->unit_name(U::Protoss_Probe), "Set Rally Point"});
        tap(button(C::C_TRAIN,U::Protoss_Probe));
        tick(10);
        emit_card215("screen-nexus-training",154,{64,286,236});
        expect({g_ui->unit_name(U::Protoss_Probe), "Set Rally Point", "Cancel"});
        require(g_ui->card.at(button(C::C_CANCEL)).eud_cancel_slot96 == 254, "wrong queue slot");
        tap(button(C::C_CANCEL)); tick(6);
        expect({g_ui->unit_name(U::Protoss_Probe), "Set Rally Point"});
        emit_card215("screen-nexus-queue-cancelled",154,{64,286});
        g_ui->current_selection_clear(); expect({}); emit_card215("screen-none",-1,{});

        auto* factory=spawn(U::Terran_Factory, 768, 1456);
        auto* facility=spawn(U::Terran_Science_Facility, 1216, 1456);
        auto* idle=spawn(U::Terran_Science_Facility, 1600, 1136);
        g_ui->st.tech_researched[0][TechTypes::EMP_Shockwave]=false;
        g_ui->st.tech_researched[0][TechTypes::Irradiate]=false;
        addon(factory,U::Terran_Machine_Shop,nullptr);
        addon(facility,U::Terran_Physics_Lab,idle);
        selectUnit(idle);
        tap(button(C::C_LIFT)); tick(96);
        require(!g_ui->u_grounded_building(idle), "facility did not lift");
        emit_card215("screen-facility-airborne",116,{228,229,117,118,283});
        expect({"Move","Stop","Land",g_ui->unit_name(U::Terran_Physics_Lab),g_ui->unit_name(U::Terran_Covert_Ops)});
        tap(button(C::C_MOVE)); emit_card215("screen-facility-targeting",229,{236}); expect({"Cancel"}); tap(button(C::C_CANCEL_MODE));
        require(!g_ui->targeting && !g_ui->u_grounded_building(idle), "target cancel landed facility");

        auto* canal=spawn(U::Zerg_Nydus_Canal, 1280, 400);
        selectUnit(canal); expect({"Build Nydus Exit"}); emit_card215("screen-nydus-unlinked",134,{134});
        auto* exit=spawn(U::Zerg_Nydus_Canal, 1504, 400);
        canal->building.nydus.exit=exit; exit->building.nydus.exit=canal;
        expect({}); emit_card215("screen-nydus-linked-entrance",134,{}); selectUnit(exit); expect({}); emit_card215("screen-nydus-linked-exit",134,{});

        auto* reaver=spawn(U::Protoss_Reaver, 768, 1184);
        g_ui->st.upgrade_levels[0][UpgradeTypes::Reaver_Capacity]=1;
        selectUnit(reaver);
        reaver->reaver.inside_count=7; emit_card215("screen-reaver-seven-scarabs",83,{228,229,230,254,255,85});
        expect({"Move","Stop","Attack","Patrol","Hold","Build Scarab"});
        reaver->reaver.inside_count=0; emit_card215("screen-reaver-empty",83,{228,229,254,255,85},{230});
        expect({"Move","Stop","Patrol","Hold","Build Scarab"},{"Attack"});
        close_game();
        std::cout << "PASS Nexus, Factory placement/construction, Science Facility, Nydus, Reaver, empty card and stale Cancel\n";
        return retained_larva214(argc,argv);
    } catch (const std::exception& e) { std::cerr << "FAIL " << e.what() << '\n'; return 1; }
}
