// Drive the gameplay completion callback through retail advisor WAVs and the Android PCM mixer.
#include "../native/runtime.cpp"
#include <iostream>

using namespace bwgame;
static void require(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}

int main(int argc, char** argv) {
    try {
        require(argc == 2, "Pass the core MPQ directory");
        const std::string directory = argv[1];
        open_archive(0, directory + "/StarDat.mpq");
        open_archive(1, directory + "/BrooDat.mpq");
        open_archive(2, directory + "/patch_rt.mpq");
        open_archive(3, "app/src/main/assets/native/weave.scx");
        int races[8] = {1, 2}, controllers[8] = {1, 2};
        configured_init(640, 480, 0, races, controllers, 3, true, false, false);
        auto& ui = *g_ui;
        ui.set_volume(100);
        unit_t producer{};
        producer.owner = ui.my_player;
        const UnitTypes types[] = {UnitTypes::Zerg_Evolution_Chamber, UnitTypes::Terran_Armory, UnitTypes::Protoss_Forge};
        const int zerg=ui.find_sound("ZAdUpd02"), terran=ui.find_sound("TAdUpd06"), protoss=ui.find_sound("PAdUpd06");
        require(zerg>=0 && terran>=0 && protoss>=0,"Missing retail advisor recordings");
        auto complete = [&](int race, bool upgrade) {
            producer.unit_type = ui.get_unit_type(types[race]);
            ui.on_technology_complete(&producer, upgrade);
        };
        auto heard=[&](int id){
            for(size_t i=0;i<ui.sound_channels.size();++i)
                if(native_sound::is_playing(i) && ui.sound_channels[i].sound_type && int(ui.sound_channels[i].sound_type->id)==id)return true;
            return false;
        };
        complete(0,false);complete(0,true);complete(1,true);complete(2,true);
        require(heard(123) && heard(131) && heard(132) && heard(133),"Distinct technology entries did not start independently");
        require(ui.advisor_queue.empty(),"New completions should not wait behind a playing announcement");
        auto count=ui.technology_notifications;producer.owner=1;complete(2,true);producer.owner=ui.my_player;
        require(ui.technology_notifications==count,"Enemy upgrade announced");
        ui.restore_advisor_queue200({terran,protoss,zerg,zerg,~protoss});
        require(ui.advisor_queue.size()==5,"Pre-223 saves lost pending notices");
        const auto pending = ui.advisor_queue;
        ui.alert_cooldown=45;ui.regional_warning_until223[1]=ui.event_tick+125;
        auto saved = save_game();
        ui.advisor_queue.clear();
        restore_game(saved);
        require(g_ui->advisor_queue == pending, "Save/load did not retain upgrade and shared research lines");
        require(g_ui->alert_cooldown==45 && g_ui->regional_warning_until223.at(1)==g_ui->event_tick+125,"Attack cooldowns lost in new save");
        g_ui->advisor_queue.clear();
        const UpgradeTypes upgrades[] = {UpgradeTypes::Zerg_Melee_Attacks, UpgradeTypes::Terran_Vehicle_Weapons,
                                        UpgradeTypes::Protoss_Ground_Weapons};
        for (int race=0; race<3; ++race) {
            auto* building = g_ui->create_completed_unit(g_ui->get_unit_type(types[race]), {1024+race*160,1024}, g_ui->my_player);
            require(building, "Could not create the upgrade producer");
            auto id=upgrades[race];
            require(g_ui->player_max_upgrade_level(g_ui->my_player,id)>=1,"Upgrade disabled by map fixture");
            g_ui->st.upgrade_levels[g_ui->my_player][id]=0;
            building->building.upgrading_type=g_ui->get_upgrade_type(id);
            building->building.upgrading_level=1;
            building->building.upgrade_research_time=0;
            g_ui->order_Upgrade(building);
            require(g_ui->player_upgrade_level(g_ui->my_player,id)==1, "Suppressing speech changed gameplay completion");
        }
        require(g_ui->advisor_queue.empty(),"Completed upgrade left an announcement waiting");
        std::cout << "PASS mixed-race upgrade bursts before and during real mixer playback; research, enemy filtering, subsequent completion and save recovery\n";
        close_game();
        return 0;
    } catch(const std::exception& error) {std::cerr << error.what()<<'\n'; return 1;}
}
