// Integration regression using a caller's installed Brood War campaign archive.
#include "../native/runtime.cpp"
#include <fstream>
#include <iostream>
#include <sstream>
using namespace bwgame;

static void check208(bool ok, const char* message) {
    if (!ok) throw std::runtime_error(message);
}

static bool contains208(size_t location, xy point) {
    const rect& bounds = g_ui->st.locations.at(location - 1).area;
    return point.x >= bounds.from.x && point.x <= bounds.to.x && point.y >= bounds.from.y && point.y <= bounds.to.y;
}

static std::vector<unit_t*> scientists208() {
    std::vector<unit_t*> list;
    for (auto* unit : ptr(g_ui->st.player_units[6])) {
        if (!g_ui->unit_dying(unit) && g_ui->unit_is(unit, UnitTypes::Terran_Civilian)) list.push_back(unit);
    }
    return list;
}

struct Outposts208 {
    int hostile = 0;
    unsigned sites = 0;
};

static Outposts208 outposts208() {
    Outposts208 result;
    for (int owner : {4, 5}) for (auto* unit : ptr(g_ui->st.player_units[owner])) {
        if (g_ui->unit_dying(unit) || !g_ui->ut_building(unit) || !contains208(9, unit->position)) continue;
        ++result.hostile;
        for (int site = 32; site <= 35; ++site) {
            if (contains208(site, unit->position)) result.sites |= 1u << (site - 32);
        }
    }
    return result;
}

static void run208(const std::string& data, const char* campaign, const char* export_path, bool abandon) {
    for (auto item : {std::pair<int, const char*>{0,"StarDat.mpq"}, {1,"BrooDat.mpq"}, {2,"patch_rt.mpq"}})
        open_archive(item.first, data + "/" + item.second);
    open_archive(3, campaign);
    openbw_init_campaign(640,480,506);
    std::cout << (abandon ? "Controlled outpost loss" : "Unmodified opening") << ": resource areas";
    for (const auto& site : g_campaign->game_st.resource_area_positions208)
        std::cout << " (" << site.x << ',' << site.y << ')';
    std::cout << std::endl;
    check208(g_ui->my_player == 3 && scientists208().size() == 30, "Unexpected starting mission or player slot");
    check208(outposts208().hostile == 0, "Hostile buildings already at outpost locations on start");
    int initial_objective = 0, first_building = -1, second_building = -1, goal_frame = -1;
    std::vector<int> dialogue, speech;
    unsigned sites = 0;
    for (int step = 0; step < 30000 && !g_ui->outcome; ++step) {
        if (abandon && step == 64) {
            // Exercise the reported state with all four outposts lost while keeping the main hive alive.
            std::vector<unit_t*> lost;
            for (auto* unit : ptr(g_ui->st.player_units[g_ui->my_player])) {
                if (!g_ui->ut_building(unit) || g_ui->unit_dying(unit)) continue;
                for (int site=32; site<=35; ++site) if (contains208(site, unit->position)) {
                    lost.push_back(unit);
                    break;
                }
            }
            check208(lost.size()>=4, "No starting outpost buildings to clear");
            for (auto* unit : lost) g_ui->kill_unit(unit);
        }
        native_step();
        const int frame = g_ui->st.current_frame;
        std::istringstream events(openbw_campaign_events());
        std::string line;
        while (std::getline(events,line)) {
            std::istringstream fields(line);
            int type = 0, text = 0, wav = 0, duration = 0, speaker = 0;
            if (!(fields >> type >> text >> wav >> duration >> speaker) || type != 7) continue;
            if (text != 107 && text != 108 && text != 110) continue;
            check208(outposts208().hostile >= 2 || !dialogue.empty(), "Objective transmission played before the takeover");
            check208(wav > 0 && duration > 0, "Authored transmission voice or duration missing");
            std::cout << "Transmission at frame " << frame << " text=" << text << " wav=" << wav << " portrait=" << speaker << '\n';
            dialogue.push_back(text); speech.push_back(speaker);
        }
        if (!initial_objective && g_campaign->objectives) initial_objective = g_campaign->objectives;
        Outposts208 occupied = outposts208();
        sites |= occupied.sites;
        const bool just_started = occupied.hostile && first_building < 0;
        if (just_started) first_building = frame;
        const bool just_ready = occupied.hostile >= 2 && second_building < 0;
        if (just_ready) second_building = frame;
        if (export_path && (just_started || just_ready) && dialogue.empty()) {
            auto bytes = save_game();
            std::ofstream out(export_path,std::ios::binary);
            out.write(reinterpret_cast<const char*>(bytes.data()), bytes.size());
            check208(bool(out), "Failed to export the pre-dialogue diagnostic save");
        }
        if (frame % 2000 == 0)
            std::cout << "frame=" << frame << " hostileBuildings=" << occupied.hostile << " sites=" << sites
                      << " ai=" << g_campaign->ai_error << std::endl;
        if (g_campaign->switches[8] && initial_objective && g_campaign->objectives != initial_objective) {
            goal_frame=frame;break;
        }
    }
    check208(first_building > 0 && second_building >= first_building && sites != 0, "Enemy did not build at the abandoned outposts");
    check208(dialogue == std::vector<int>({107,108,110}) && speech == std::vector<int>({104,51,104}),
             "Duran and Kerrigan transmissions arrived in the wrong order");
    check208(goal_frame > second_building && !g_ui->outcome, "The mission did not update the human player's objective");
    const auto& board = g_campaign->scenario_boards[g_ui->my_player];
    check208(board.type == 21 || board.type == 36, "Scientist leaderboard missing");
    auto civilians = scientists208();
    check208(civilians.size() == 30, "Unexpected scientist count before victory test");
    for (size_t i=1; i<civilians.size(); ++i) g_ui->kill_unit(civilians[i]);
    for (int i=0;i<160;++i) native_step();
    check208(!g_ui->outcome && scientists208().size()==1, "Mission ended while one scientist was alive");
    g_ui->kill_unit(scientists208().front());
    for (int i=0;i<600 && !g_ui->outcome;++i) native_step();
    check208(g_ui->outcome==1, "Destroying all scientists did not trigger victory");
    std::cout << "PASS first building="<<first_building<<" second building="<<second_building
              <<" scientist objective="<<goal_frame<<" victory="<<g_ui->st.current_frame<<" sites="<<sites<<std::endl;
}

int main(int argc, char** argv) {
    try {
        check208(argc==3 || argc==4, "Pass the core MPQ directory, BroodWar.mpq and optional diagnostic save path");
        run208(argv[1], argv[2], argc==4 ? argv[3] : nullptr, false);
        close_game();
        run208(argv[1], argv[2], nullptr, true);
        return 0;
    } catch (const std::exception& error) { std::cerr << error.what() << '\n'; return 1; }
}
