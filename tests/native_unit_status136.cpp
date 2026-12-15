// Original data-driven rank/status captions and allegiance-aware command rings.
#include "../native/runtime.cpp"
#include <filesystem>
#include <iostream>
#include <map>
using namespace bwgame;
namespace fs = std::filesystem;
static unsigned checks = 0;
static void need(bool value, const char* reason) {
    ++checks; if (!value) throw std::runtime_error(reason);
}
static std::string clean(const char* text) {
    std::string out;
    for (const unsigned char* p = (const unsigned char*)text; *p; ++p)
        if (*p >= 32) out += char(*p);
    return out;
}
static std::string rank(UnitTypes type, int kills = 0, int increase = 0) {
    unit_t u{}; u.unit_type = g_ui->get_unit_type(type);
    u.kill_count = kills; u.rank_increase = increase;
    return clean(g_ui->unit_rank_label136(&u));
}
static std::string status(unit_t* u) {
    g_ui->current_selection_clear(); g_ui->current_selection_add(u); g_ui->refresh_card();
    std::string line = g_ui->card_text.c_str(); line = line.substr(0, line.find('\n'));
    size_t at = 0;
    for (int n=0; n<3; ++n) { at=line.find('\t',at); need(at!=std::string::npos,"Missing native title column"); ++at; }
    return line.substr(at, line.find('\t',at)-at);
}
int main(int argc,char**argv) { try {
    need(argc==2,"Usage: native_unit_status136 CLASSIC_DATA");
    const fs::path data = argv[1];
    open_archive(0,(data/"StarDat.mpq").string());
    open_archive(1,(data/"BrooDat.mpq").string());
    open_archive(2,(data/"patch_rt.mpq").string());
    open_archive(3,(data/"StarCraft.mpq").string());
    openbw_init_campaign(640,480,1);
    g_ui->fog_player=-1;
    // Print the actual imported labels so the result records the independent
    // game-data baseline rather than relying on English constants in production.
    for (int i=0;i<106;++i) {
        const std::string label=rank(UnitTypes(i));
        if (!label.empty()) std::cout<<"RANK "<<i<<" "<<label<<'\n';
        for (int kills: {0,4,5,9,10,19,20,254,255})
            need(rank(UnitTypes(i),kills)==label,"SC1 rank incorrectly depends on kill count");
    }
    need(rank(UnitTypes::Terran_Marine)=="Private","Marine original rank");
    need(rank(UnitTypes::Terran_SCV)=="Private","SCV original rank");
    need(rank(UnitTypes::Terran_Firebat)=="Corporal","Firebat original rank");
    need(rank(UnitTypes::Terran_Vulture)=="Sergeant","Vulture original rank");
    need(rank(UnitTypes::Terran_Goliath)=="First Sergeant","Goliath original rank");
    need(rank(UnitTypes::Terran_Siege_Tank_Tank_Mode)=="Master Sergeant","Tank original rank");
    need(rank(UnitTypes::Terran_Wraith)=="Captain","Wraith original rank");
    need(rank(UnitTypes::Terran_Battlecruiser)=="Commodore","Battlecruiser original rank");
    for (auto type:{UnitTypes::Terran_Civilian,UnitTypes::Terran_Vulture_Spider_Mine,
                   UnitTypes::Zerg_Zergling,UnitTypes::Protoss_Zealot,UnitTypes::Terran_Barracks})
        need(rank(type).empty(),"Rank displayed for a unit without a retail rank");
    need(rank(UnitTypes::Hero_Gantrithor)=="Tassadar","Gantrithor pilot caption");
    auto* gantrithor=const_cast<unit_type_t*>(g_ui->get_unit_type(UnitTypes::Hero_Gantrithor));
    const size_t old_name=gantrithor->unit_map_string_index;gantrithor->unit_map_string_index=1;
    need(rank(UnitTypes::Hero_Gantrithor).empty(),"Renamed Gantrithor retained pilot caption");
    gantrithor->unit_map_string_index=old_name;
    for (auto type:{UnitTypes::Hero_Norad_II,UnitTypes::Hero_Hyperion}) {
        auto* t=const_cast<unit_type_t*>(g_ui->get_unit_type(type));const size_t name=t->unit_map_string_index;
        t->unit_map_string_index=1;need(rank(type)=="Admiral","Named Terran capital-ship hero rank");
        t->unit_map_string_index=name;
    }
    // Explicit map-authored rank increments are honored separately from kills.
    need(rank(UnitTypes::Terran_Marine,0,1)==clean(g_ui->stat_name(0x515+g_ui->get_unit_type(UnitTypes::Terran_Marine)->sublabel+1)),"Explicit rank increment ignored");
    unit_t* marine=g_ui->create_completed_unit(g_ui->get_unit_type(UnitTypes::Terran_Marine),{512,512},g_ui->my_player);
    need(marine&&marine->sprite,"Cannot spawn status fixture");
    need(clean(status(marine).c_str())=="Private","Selected marine does not display rank");
    marine->kill_count=47;need(clean(status(marine).c_str())=="Private","Kills changed displayed rank");
    marine->parasite_flags=2;const std::string parasite=status(marine);
    need(clean(parasite.c_str())=="Parasite Detected","Parasite caption mismatch");
    need(!parasite.empty()&&uint8_t(parasite[0])==7,"Parasite is not green");
    need(std::string(g_ui->unit_details()).rfind("47\t",0)==0,"Parasite removed kill count");
    marine->blinded_by=2;need(clean(status(marine).c_str())=="Blind","Blind should take priority over parasite");
    marine->acid_spore_count=3;need(clean(status(marine).c_str())=="Acid Spores (3)","Acid spores should take priority over blind");
    g_ui->u_set_status_flag(marine,unit_t::status_flag_hallucination);
    need(clean(status(marine).c_str())=="Hallucination","Own hallucination should take priority over other statuses");
    g_ui->u_unset_status_flag(marine,unit_t::status_flag_hallucination);
    marine->blinded_by=0;marine->acid_spore_count=0;
    marine->parasite_flags=0;need(clean(status(marine).c_str())=="Private","Rank not restored after parasite removal");
    marine->rank_increase=1;need(clean(status(marine).c_str())==rank(UnitTypes::Terran_Marine,47,1),"Live rank increment omitted");
    marine->rank_increase=0;
    // The same original relations drive selected circles and command feedback.
    const int local=g_ui->my_player,other=(local+1)%8;
    marine->owner=other;g_ui->st.alliances[local][other]=0;
    for (int controller:{player_t::controller_neutral,player_t::controller_rescue_passive,player_t::controller_computer}) {
        g_ui->st.players[other].controller=controller;
        g_ui->flash_target(marine);
        const bool yellow=controller!=player_t::controller_computer;
        need(g_ui->selection_color_offset(marine)==(yellow?8:16),"Persistent ring relation mismatch");
        need(g_ui->selection_flash_unit(marine->sprite)==marine,"Command ring missing");
    }
    g_ui->st.alliances[local][other]=1;
    need(g_ui->selection_color_offset(marine)==8,"Allied target ring not yellow");
    g_ui->st.alliances[local][other]=0;
    need(g_ui->selection_color_offset(marine)==16,"Changed alliance did not refresh target color");
    need(g_ui->selection_owner_offset(11,false)==8,"Remembered neutral building used live owner color");
    marine->owner=11;need(g_ui->selection_color_offset(marine)==8,"Neutral slot target not yellow");
    marine->owner=local;need(g_ui->selection_color_offset(marine)==0,"Own target no longer green");
    // Exercise building and resource types as well as the infantry fixture.
    const auto* original_type=marine->unit_type;
    g_ui->screen_pos=marine->sprite->position-xy(320,200);
    for (auto type:{UnitTypes::Terran_Command_Center,UnitTypes::Protoss_Pylon,
                   UnitTypes::Resource_Vespene_Geyser,UnitTypes::Resource_Mineral_Field}) {
        marine->unit_type=g_ui->get_unit_type(type);marine->owner=other;
        g_ui->st.players[other].controller=player_t::controller_neutral;
        g_ui->st.alliances[local][other]=0;
        need(g_ui->selection_color_offset(marine)==8,"Neutral building/resource selection is not yellow");
        std::vector<uint8_t> pixels(g_ui->screen_width*g_ui->screen_height,0);
        g_ui->draw_selection_circle(marine->sprite,marine,pixels.data(),g_ui->screen_width);
        auto first=g_ui->img.selection_colors.begin()+8;
        size_t painted=0;
        for(auto pixel:pixels)if(pixel){
            ++painted;
            need(std::find(first,first+8,pixel)!=first+8,"Actual target ring raster used the wrong palette row");
        }
        need(painted>=16,"Actual target ring raster missing");
    }
    marine->unit_type=original_type;marine->owner=local;
    need(native_replay::ENGINE==123,"Presentation fix changed simulation compatibility");
    std::cout<<"RESULT {\"passed\":true,\"checks\":"<<checks<<",\"unitTypes\":106,\"killCountsPerType\":9,\"simulationVersion\":123}\n";
    close_game();return 0;
} catch(const std::exception& error) {std::cerr<<"FAIL "<<error.what()<<'\n';return 1;} }
