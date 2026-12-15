// Exercise the native command dispatcher and export each HUD for comparison
// against the original 1.16.1 BUTTONSET records by verify_building_cards215.py.
#define main retained_larva_fixture215
#include "native_larva214.cpp"
#undef main
#include "card_slots215.h"
#include <map>

struct ZergCard215 {
    U type;
    const char* name;
    std::vector<int> enabled;
    std::vector<int> upgrades;
    std::vector<int> research;
};

static const ZergCard215 structures[] = {
    {U::Zerg_Infested_Command_Center,"infested-cc",{50,286,282},{},{}},
    {U::Zerg_Hatchery,"hatchery",{35,286,259,132},{},{11}},
    {U::Zerg_Lair,"lair",{35,286,259,261,262,296,133},{24,25,26},{11}},
    {U::Zerg_Hive,"hive",{35,286,259,261,262,296},{24,25,26},{11}},
    {U::Zerg_Nydus_Canal,"nydus",{134},{},{}},
    {U::Zerg_Hydralisk_Den,"hydralisk-den",{266,268,103},{29,30},{32}},
    {U::Zerg_Defiler_Mound,"defiler-mound",{265,302,295},{32},{15,16}},
    {U::Zerg_Greater_Spire,"greater-spire",{301,298},{12,4},{}},
    {U::Zerg_Queens_Nest,"queens-nest",{40,267,294},{31},{13,17}},
    {U::Zerg_Evolution_Chamber,"evolution-chamber",{299,300,297},{10,11,3},{}},
    {U::Zerg_Ultralisk_Cavern,"ultralisk-cavern",{378,379},{53,52},{}},
    {U::Zerg_Spire,"spire",{301,298,137},{12,4},{}},
    {U::Zerg_Spawning_Pool,"spawning-pool",{263,264},{27,28},{}},
    {U::Zerg_Creep_Colony,"creep-colony",{144,146},{},{}},
    {U::Zerg_Spore_Colony,"spore-colony",{229,230},{},{}},
    {U::Zerg_Sunken_Colony,"sunken-colony",{229,230},{},{}},
    {U::Zerg_Extractor,"extractor",{},{},{}},
    {U::Special_Overmind_With_Shell,"shelled-overmind",{},{},{}},
    {U::Special_Overmind,"overmind",{},{},{}},
    {U::Special_Mature_Chrysalis,"mature-chrysalis",{},{},{}},
    {U::Special_Cerebrate,"cerebrate",{},{},{}},
    {U::Special_Cerebrate_Daggoth,"daggoth",{},{},{}},
    {U::Special_Zerg_Beacon,"beacon",{},{},{}}
};

static void snapshot(unit_t* unit, const std::string& name, const std::vector<int>& on,
                     const std::vector<int>& off = {}, int override_set = -1) {
    selectUnit(unit);
    require(g_ui->current_selection.size()==1,"Unable to select test unit");
    int set = override_set >= 0 ? override_set : int(unit->unit_type->id);
    emit_card215("zerg-" + name, set, on, off);
}

static void check_burrow_cards() {
    for (auto tech : {TechTypes::Burrowing, TechTypes::Lurker_Aspect, TechTypes::Consume, TechTypes::Plague})
        g_ui->st.tech_researched[0][tech] = true;
    int index = 0;
    for (U type : {U::Zerg_Zergling, U::Zerg_Hydralisk, U::Zerg_Drone, U::Zerg_Defiler,
                   U::Zerg_Infested_Terran, U::Hero_Unclean_One, U::Hero_Hunter_Killer,
                   U::Hero_Devouring_One, U::Zerg_Lurker}) {
        auto* unit = spawn(type, 1250 + (index % 4) * 140, 150 + (index / 4) * 150);
        ++index;
        const std::string name = std::to_string(int(type));
        if (g_ui->unit_is_defiler(unit))
            snapshot(unit, "surfaced-" + name, {228, 229, 254, 255, 302, 270, 265, 259});
        g_ui->action_select(0, unit);
        require(g_ui->action_burrow(0, false), "Burrow order rejected");
        tick(50);
        require(g_ui->u_burrowed(unit), "Burrow transition failed");
        std::vector<int> icons{260};
        if (type == U::Zerg_Hydralisk) icons.push_back(103);
        if (type == U::Zerg_Lurker) { icons.push_back(229); icons.push_back(230); }
        snapshot(unit, "burrowed-" + name, icons);
        require(g_ui->card.size() == icons.size(), "Unexpected command on burrowed unit");
        if (g_ui->unit_is_defiler(unit)) {
            auto* surfaced = spawn(type, 1700, 710 + index * 35);
            g_ui->current_selection_add(surfaced);
            g_ui->on_selection(false);
            require(g_ui->primary_selected() == unit, "Wrong active Defiler");
            require(g_ui->card.size() == 1 && g_ui->card.front().eud_icon95 == 259,
                    "Mixed burrow group exposed spells on the burrowed Defiler's card");
        }
        selectUnit(unit);
        tap(button(C::C_UNBURROW));
        tick(60);
        require(!g_ui->u_burrowed(unit), "Unburrow button failed");
    }
    for (U hero : {U::Hero_Infested_Kerrigan, U::Hero_Infested_Duran}) {
        selectUnit(spawn(hero, 1850, hero == U::Hero_Infested_Kerrigan ? 980 : 1090));
        auto consume = std::find_if(g_ui->card.begin(), g_ui->card.end(), [](const auto& cmd) {
            return cmd.tech == TechTypes::Consume && cmd.act == C::C_SPELL;
        });
        require(consume != g_ui->card.end() && consume->key == 'u', "Wrong hero Consume hotkey");
    }
}

int main(int argc,char** argv) {
    try {
        require(argc==3,"Pass Classic data directory and gameplay113-stopped.scx");
        std::string data=argv[1];
        open_archive(0,data+"/StarDat.mpq"); open_archive(1,data+"/BrooDat.mpq");
        open_archive(2,data+"/patch_rt.mpq"); open_archive(3,argv[2]);
        int races[8]={0,1}, slots[8]={1,2};
        configured_init(640,480,0,races,slots,2,true,false,false,nullptr,false,false,true);
        g_ui->competitive=false;
        tick(10);
        g_ui->st.current_minerals[0]=g_ui->st.current_gas[0]=100000;
        g_ui->st.supply_available[0][size_t(race_t::zerg)]=fp1::integer(200);
        for (int tech : {11,13,15,16,17,32}) {
            g_ui->st.tech_researched[0][TechTypes(tech)]=false;
            g_ui->st.game->tech_available[0][TechTypes(tech)]=true;
        }

        auto* larva=spawn(U::Zerg_Larva,1820,1570);
        snapshot(larva,"larva-initial",{41,42},{37,38,43,47,45,39,46});
        std::map<U,unit_t*> units;
        int index=0;
        for (const auto& entry : structures) {
            units[entry.type]=spawn(entry.type,360+(index%5)*245,320+(index/5)*227);
            ++index;
        }
        snapshot(larva,"larva-all",{41,37,42,38,43,47,45,39,46});
        for (const auto& entry : structures) {
            auto* u=units.at(entry.type);
            std::string name=entry.name;
            snapshot(u,name+"-idle",entry.enabled);
            const bool factory=g_ui->unit_is_factory(u);
            g_ui->u_unset_status_flag(u,unit_t::status_flag_completed);
            snapshot(u,name+"-under-construction",factory?std::vector<int>{286,236}:std::vector<int>{236},{},factory?234:233);
            g_ui->u_set_status_flag(u,unit_t::status_flag_completed);
            std::vector<int> busy=g_ui->unit_is_hatchery(u)?std::vector<int>{35,286,236}:std::vector<int>{236};
            for (int research : entry.research) {
                g_ui->action_select(0,u);
                require(g_ui->action_research(0,g_ui->get_tech_type(TechTypes(research))),"Research did not start");
                snapshot(u,name+"-research-"+std::to_string(research),busy);
                require(g_ui->card.at(button(C::C_CANCEL)).unit==49,"Wrong Cancel Research packet");
                require(g_ui->action_cancel_research(0),"Cancel Research failed");
            }
            for (int upgrade : entry.upgrades) {
                g_ui->action_select(0,u);
                require(g_ui->action_upgrade(0,g_ui->get_upgrade_type(UpgradeTypes(upgrade))),"Upgrade did not start");
                snapshot(u,name+"-upgrade-"+std::to_string(upgrade),busy);
                require(g_ui->card.at(button(C::C_CANCEL)).unit==51,"Wrong Cancel Upgrade packet");
                require(g_ui->action_cancel_upgrade(0),"Cancel Upgrade failed");
            }
            if (!entry.research.empty() || !entry.upgrades.empty()) snapshot(u,name+"-cancelled",entry.enabled);
        }
        for (U tower : {U::Zerg_Sunken_Colony,U::Zerg_Spore_Colony}) {
            auto* u=units.at(tower);
            u->lockdown_timer=1;
            snapshot(u,"disabled-tower-"+std::to_string(int(tower)),{});
            u->lockdown_timer=0;
        }
        auto* cc=units.at(U::Zerg_Infested_Command_Center);
        g_ui->action_select(0,cc);
        for (int length=1;length<=5;++length) {
            require(g_ui->action_train(0,g_ui->get_unit_type(U::Zerg_Infested_Terran)),"Infested CC queue failed");
            snapshot(cc,"infested-cc-queue-"+std::to_string(length),
                     length==5?std::vector<int>{286,236}:std::vector<int>{50,286,236});
        }
        while (!cc->build_queue.empty()) require(g_ui->action_cancel_build_queue(0,254),"Cancel Last failed");
        require(g_ui->action_liftoff(0,cc->sprite->position),"Infested CC liftoff failed");
        tick(72);
        require(!g_ui->u_grounded_building(cc),"Infested CC never lifted off");
        snapshot(cc,"infested-cc-airborne",{228,229,283});

        auto& counts=g_ui->st.completed_unit_counts[0];
        int lairs=counts[U::Zerg_Lair], hives=counts[U::Zerg_Hive];
        counts[U::Zerg_Lair]=counts[U::Zerg_Hive]=0;
        auto* den=units.at(U::Zerg_Hydralisk_Den);
        snapshot(den,"hydralisk-den-no-lair",{266,268},{103});
        require(g_ui->card.back().req==U::Zerg_Lair,"Missing Lair requirement in Lurker Aspect tooltip");
        g_ui->st.game->tech_available[0][TechTypes::Lurker_Aspect]=false;
        snapshot(den,"hydralisk-den-tech-forbidden",{266,268});
        g_ui->st.game->tech_available[0][TechTypes::Lurker_Aspect]=true;
        snapshot(units.at(U::Zerg_Spawning_Pool),"spawning-pool-no-hive",{263},{264});
        snapshot(units.at(U::Zerg_Spire),"spire-no-hive",{301,298},{137});
        counts[U::Zerg_Lair]=lairs; counts[U::Zerg_Hive]=hives;
        auto* colony=units.at(U::Zerg_Creep_Colony);
        auto pool=counts[U::Zerg_Spawning_Pool], evo=counts[U::Zerg_Evolution_Chamber];
        counts[U::Zerg_Spawning_Pool]=counts[U::Zerg_Evolution_Chamber]=0;
        snapshot(colony,"colony-no-prereqs",{},{144,146});
        counts[U::Zerg_Spawning_Pool]=pool; counts[U::Zerg_Evolution_Chamber]=evo;
        for (U target : {U::Zerg_Sunken_Colony,U::Zerg_Spore_Colony,U::Zerg_Greater_Spire,U::Zerg_Lair,U::Zerg_Hive}) {
            auto* parent=target==U::Zerg_Lair?units.at(U::Zerg_Hatchery):target==U::Zerg_Hive?units.at(U::Zerg_Lair):
                         target==U::Zerg_Greater_Spire?units.at(U::Zerg_Spire):colony;
            g_ui->action_select(0,parent);
            require(g_ui->action_morph_building(0,g_ui->get_unit_type(target)),"Structure morph failed");
            tick(9);
            require(g_ui->unit_is_morphing_building(parent),"No pending building morph");
            const bool hatch=g_ui->unit_is_hatchery(parent);
            require(g_ui->eud95_native_buttonset95(parent, true) == 236, "Incorrect morphing building button set");
            snapshot(parent,"morphing-to-"+std::to_string(int(target)),hatch?std::vector<int>{35,286,236}:std::vector<int>{236},{},236);
            require(g_ui->action_cancel_morph(0),"Cancel structure morph failed");
        }
        for (U egg : {U::Zerg_Egg,U::Zerg_Cocoon,U::Zerg_Lurker_Egg}) {
            auto* placed=spawn(egg,1480+int(egg),1120);
            snapshot(placed,"scenario-egg-"+std::to_string(int(egg)),{236});
            g_ui->action_select(0,placed);
            require(!g_ui->action_cancel_morph(0) && g_ui->u_completed(placed),"Cancel altered completed map egg");
        }
        g_ui->st.tech_researched[0][TechTypes::Lurker_Aspect]=true;
        snapshot(den,"den-already-researched",{266,268});
        auto* hatch=units.at(U::Zerg_Hatchery);
        g_ui->spawn_larva(hatch);
        unit_t* live_larva=nullptr;
        for (auto* u : ptr(g_ui->st.player_units[0])) {
            if (g_ui->unit_is(u,U::Zerg_Larva) && u->connected_unit==hatch && !g_ui->unit_dying(u)) {
                live_larva=u; break;
            }
        }
        require(live_larva!=nullptr,"No larvae at the Hatchery");
        for (auto pair : {std::make_pair(U::Zerg_Larva,U::Zerg_Drone),std::make_pair(U::Zerg_Mutalisk,U::Zerg_Guardian),std::make_pair(U::Zerg_Hydralisk,U::Zerg_Lurker)}) {
            auto* source=pair.first==U::Zerg_Larva?live_larva:spawn(pair.first,1380+int(pair.first)*5,950);
            g_ui->action_select(0,source);
            if (!g_ui->action_morph(0,g_ui->get_unit_type(pair.second)))
                throw std::runtime_error("Live egg morph failed for unit " + std::to_string(int(pair.second)));
            tick(10);
            require(g_ui->unit_is_egg(source) && !source->build_queue.empty(),"Missing live egg");
            snapshot(source,"egg-to-"+std::to_string(int(pair.second)),{236});
            require(g_ui->action_cancel_morph(0),"Cancel live egg failed");
        }
        check_burrow_cards();
        close_game();
        std::cout<<"PASS Zerg buildings, research/upgrades, tiers, larvae, eggs and Infested Command Center queues\n";
        return 0;
    } catch(const std::exception& ex) {
        std::cerr<<"FAIL "<<ex.what()<<'\n'; return 1;
    }
}
