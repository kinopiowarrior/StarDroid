// Exercise the production spawn and selection code against sc4j-scr's native captures.
#include "../native/runtime.cpp"
#include <fstream>
#include <iostream>
#include <sstream>

using namespace bwgame;
using U = UnitTypes;
static void require(bool ok, const char* message) {
    if (!ok) throw std::runtime_error(message);
}

static void position_cases(const std::string& path) {
    std::ifstream input(path);
    require(input.good(), "Cannot read the larva position fixture");
    auto& game = *g_ui->st.game;
    // The capture uses a 16 x 16 tile map. Spawning only reads the terrain
    // flags and the type dimensions. The initialized tileset supplies those dimensions.
    game.map_tile_width = game.map_tile_height = 16;
    game.map_width = game.map_height = 512;
    unit_t parent{};
    sprite_t sprite{};
    parent.sprite = &sprite;
    int count = 0, retail = 0, failures = 0;
    std::string line;
    while (std::getline(input, line)) {
        if (line.empty() || line.front() == '#') continue;
        std::istringstream row(line);
        int index, type, found;
        xy expected;
        uint32_t seed;
        row >> index >> type >> sprite.position.x >> sprite.position.y;
        // Only the three hatchery classes spawn in ordinary games. The rest
        // of the upstream capture exercises the geometry using other DAT footprints.
        unit_type_t geometry{};
        geometry.id = U::Zerg_Hatchery;
        geometry.dimensions = g_ui->get_unit_type(U(type))->dimensions;
        parent.unit_type = &geometry;
        if (type>=131 && type<=133) {
            parent.unit_type = g_ui->get_unit_type(U(type));
            ++retail;
        }
        for (auto& score : parent.building.hatchery.larva_spawn_side_values) row >> score;
        row >> seed >> found >> expected.x >> expected.y;
        require(bool(row), "Malformed captured larva position");
        constexpr uint16_t C = tile_t::flag_has_creep, W = tile_t::flag_walkable, O = tile_t::flag_occupied;
        constexpr uint16_t palette[] = {0, W, C, W|C, O|C, O|W|C, C, W|C};
        for (int i=0; i<256; ++i) {
            seed = 1664525u*seed + 1013904223u;
            g_ui->st.tiles[i].flags = index%8==0 ? (W|C) : palette[seed>>29];
        }
        xy actual = g_ui->get_spawn_larva_position(&parent);
        if (actual != (found ? expected : xy(-1,-1))) {
            if (failures < 8) std::cerr << "position " << index << " expected " << found << ' ' << expected.x << ',' << expected.y
                << " got " << actual.x << ',' << actual.y << '\n';
            ++failures;
        }
        ++count;
    }
    std::cout << count << " native positions (" << retail << " hatchery-family), mismatches=" << failures << '\n';
    require(count == 8192 && retail == 3072 && failures == 0, "Native hatchery position comparison failed");
}

static std::vector<unit_t*> larvae(unit_t* parent) {
    std::vector<unit_t*> result;
    for (auto* u : ptr(g_ui->st.player_units[parent->owner])) {
        if (g_ui->unit_is(u,U::Zerg_Larva) && u->connected_unit == parent && !g_ui->unit_dying(u))
            result.push_back(u);
    }
    return result;
}

static void setup(const std::string& map) {
    close_game();
    open_archive(3, map);
    int races[8] = {0,0}, controllers[8] = {1,2};
    configured_init(640,480,0,races,controllers,2,true,false,false);
}

static void lifecycle() {
    auto& sim = *g_ui;
    auto* first = sim.create_completed_unit(sim.get_unit_type(U::Zerg_Hatchery),{640,640},0);
    auto* second = sim.create_completed_unit(sim.get_unit_type(U::Zerg_Hatchery),{800,640},0);
    auto* enemy = sim.create_completed_unit(sim.get_unit_type(U::Zerg_Hive),{640,800},1);
    require(first && second && enemy, "Missing hatcheries");
    for (auto& tile : sim.st.tiles) tile.flags |= tile_t::flag_has_creep;
    for (auto* parent : {first, second, enemy}) {
        for (auto* other : {first, second, enemy}) require(sim.units_distance(parent,other)<256, "Hatcheries outside shared query");
        require(larvae(parent).empty(), "Unexpected larvae before spawning");
        require(sim.spawn_larva(parent) && sim.spawn_larva(parent), "Could not spawn first two larvae");
        parent->order_process_timer = 0;
        parent->building.larva_timer = 0;
        sim.secondary_order_SpawningLarva(parent);
        require(larvae(parent).size()==3 && parent->building.larva_timer==37, "Did not spawn third linked larva");
        for (auto* u : larvae(parent))
            require(u->owner==parent->owner && sim.u_completed(u), "Wrong newborn owner or completion status");
        for (int i=0; i<50; ++i) sim.secondary_order_SpawningLarva(parent);
        require(larvae(parent).size()==3 && parent->building.larva_timer==37, "Cap changed count or timer");
    }
    sim.original_larvae_selection = true;
    for (U type : {U::Zerg_Hatchery,U::Zerg_Lair,U::Zerg_Hive}) {
        if (first->unit_type->id != type) sim.morph_unit(first,sim.get_unit_type(type));
        require(larvae(first).size()==3, "Parent morph lost a linked larva");
        auto* linked = larvae(first).front();
        sim.morph_unit(linked, sim.get_unit_type(U::Zerg_Egg));
        require(larvae(first).size()==2, "Egg counted as a larva");
        first->order_process_timer = 0;
        first->building.larva_timer=1;
        sim.secondary_order_SpawningLarva(first);
        require(larvae(first).size()==2 && first->building.larva_timer==0, "Spawned before countdown elapsed");
        sim.secondary_order_SpawningLarva(first);
        require(larvae(first).size()==3, "Lost respawn after egg morph");
        first->order_type = sim.get_order_type(Orders::ResearchTech);
        first->building.researching_type=sim.get_tech_type(TechTypes::Burrowing);
        first->building.upgrade_research_time=120;
        sim.current_selection_clear();
        sim.current_selection_add(first);
        sim.on_selection(false);
        require(sim.run_command('s') && sim.current_selection.size()==3, "Cannot select busy parent larvae");
        for (auto id : sim.current_selection) require(sim.get_unit(id)->connected_unit==first, "Selected the adjacent hatchery's larva");
        require(first->building.upgrade_research_time==120 && sim.unit_is_researching(first), "Selecting larvae interrupted research");
        first->building.researching_type=nullptr;
        first->order_type=first->unit_type->return_to_idle;
    }
    std::cout << "PASS parent-specific cap and ownership, egg and building morphs, and selection during research\n";
}

static void retry_when_full() {
    auto& sim=*g_ui;
    unit_t* hatch=sim.create_completed_unit(sim.get_unit_type(U::Zerg_Hatchery),{1024,1024},0);
    require(hatch && sim.get_spawn_larva_position(hatch)!=xy(-1,-1),"Pool test needs a valid spawn site");
    auto& pool=sim.st.units_container;
    const size_t old_limit=pool.allocation_limit;
    pool.allocation_limit=pool.size;
    std::vector<unit_t*> reserved;
    while (unit_t* slot=pool.top()) { reserved.push_back(slot); pool.pop(); }
    hatch->order_process_timer = 0;
    for (bool modern : {false,true}) {
        sim.st.game->updated_rules194=modern;
        hatch->building.larva_timer=0;
        sim.secondary_order_SpawningLarva(hatch);
        require(larvae(hatch).empty() && sim.st.last_error==61, "Full unit pool didn't refuse allocation");
        require(hatch->building.larva_timer==(modern?37:3), "Wrong countdown after pool exhaustion");
    }
    for (auto* slot : reserved) pool.push(slot);
    pool.allocation_limit=old_limit;
    for (auto& tile : sim.st.tiles) tile.flags &= ~tile_t::flag_has_creep;
    hatch->building.larva_timer=0;
    sim.secondary_order_SpawningLarva(hatch);
    require(larvae(hatch).empty() && hatch->building.larva_timer==3, "Blocked terrain lost the short retry");
    std::cout << "PASS full unit pool, legacy playback, blocked terrain retry\n";
}

int main(int argc,char** argv) {
    try {
        require(argc==4,"Usage: larva194 GAME_DATA FLAT_MAP CAPTURE_TSV");
        std::string data=argv[1];
        open_archive(0,data+"/StarDat.mpq");
        open_archive(1,data+"/BrooDat.mpq");
        open_archive(2,data+"/patch_rt.mpq");
        setup(argv[2]);
        position_cases(argv[3]);
        setup(argv[2]);
        lifecycle();
        retry_when_full();
        close_game();
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "FAIL " << e.what() << '\n';
        return 1;
    }
}
