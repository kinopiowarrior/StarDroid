// Effective names for all classic unit types, and live research/upgrade cards.
#define main triggers92_unused_main
#include "native_ums_triggers89.cpp"
#undef main
#define main mapdata92_unused_main
#define checks mapdata92_checks
#define check mapdata92_check
#include "native_ums_mapdata89.cpp"
#undef check
#undef checks
#undef main

static void select92(unit_t* u) {
    g_ui->current_selection_clear();g_ui->current_selection_add(u);g_ui->on_selection(false);g_ui->refresh_card();
}
static bool upgrade_button92(unit_t* u,UpgradeTypes id) {
    select92(u);for(const auto& c:g_ui->card)if(c.act==play_ui::C_UPGRADE&&c.upg==id)return true;return false;
}
static bool research_button92(unit_t* u,TechTypes id) {
    select92(u);for(const auto& c:g_ui->card)if(c.act==play_ui::C_RESEARCH&&c.tech==id)return true;return false;
}
static void apply92() {
    auto out=std::move(g_ui->outgoing);g_ui->outgoing.clear();
    check(!out.empty(),"Command card emitted no command");g_ui->apply_commands(g_ui->my_player,out.data(),out.size());
}
static void names92(const char* data) {
    game_player loader(data);Fixture base("app/src/main/assets/native/weave.scx");
    for(bool bw:{false,true}) {
        auto f=base;f.set("VER ",bw?Bytes{205,0}:Bytes{64,0});
        if(!bw){f.erase("UNIx");f.set("UNIS",unit_settings(false));f.set("UPGS",upgrade_settings(false));f.set("TECS",tech_settings(false));f.set("UPGR",limits(46));f.set("PTEC",limits(24));}
        auto& settings=f.at(bw?"UNIx":"UNIS");std::vector<std::string> strings={"All names","Every classic type"};
        for(int id=0;id<228;++id){strings.push_back("Custom type "+std::to_string(id));settings[id]=0;put(settings,3192+id*2,id+3,2);}
        f.set("STR ",string_table(strings));load(loader,f);setup();
        auto& game=const_cast<game_state&>(g_ui->game_st);game.map_strings=loader.funcs().game_st.map_strings;
        for(int id=0;id<228;++id) {
            auto type=U(id);auto index=loader.funcs().get_unit_type(type)->unit_map_string_index;
            check(index==id+3,"UNIS/UNIx dropped a custom name entry");
            const_cast<unit_type_t*>(g_ui->get_unit_type(type))->unit_map_string_index=index;
            check(value_query(34,id)==id+3,"Native Android name bridge dropped an entry");
            check(g_ui->unit_name(type)==strings[id+2],"Effective native custom name was replaced");
        }
        // A displayed name is independent of whether its type is a normal army unit.
        for(int id:{176,177,178,188,194,195,196,197,198,199,215,216,217,218,219,220,221,222,223,224,225,226,227}) {
            auto* u=make(U(id),0,home()+xy(300,250));select92(u);
            check(g_ui->card_text.find(strings[id+2].c_str())==0,"Resource/beacon/powerup selected title ignored its custom name");
            g_ui->kill_unit(u);for(int frame=0;frame<8;++frame)native_step();
        }
        // Names are gated by each type's use-default flag, just like its stats.
        for(int id=0;id<228;++id)f.at(bw?"UNIx":"UNIS")[id]=1;load(loader,f);
        for(int id=0;id<228;++id)check(loader.funcs().get_unit_type(U(id))->unit_map_string_index==0,"Default settings incorrectly applied a custom name");
        std::cout<<"PASS "<<(bw?"UNIx":"UNIS")<<": all228 name entries, effective JNI indices, native labels and selected resources/beacons/powerups\n";
    }
}
static void powered92(unit_t* u) {
    if(g_ui->unit_race(u)==race_t::protoss){auto* pylon=make(U::Protoss_Pylon,u->owner,u->position+xy(120,0));g_ui->order_InitializePsiProvider(pylon);g_ui->update_psionic_matrix();check(g_ui->is_in_psionic_matrix(u->owner,u->position),"Fixture Pylon did not power producer");}
}
static void busy92(unit_t* u,int op) {
    select92(u);check(g_ui->card.size()==1&&g_ui->card[0].act==play_ui::C_CANCEL&&g_ui->card[0].unit==op,"Busy building does not have a Cancel-only command card");
    check(!std::string(g_ui->build_status()).empty(),"Busy building lost its progress panel");
}
static void research92() {
    struct Case {U producer;TechTypes tech;UpgradeTypes upgrade;};
    const Case cases[]={
        {U::Terran_Academy,TechTypes::Stim_Packs,UpgradeTypes::U_238_Shells},
        {U::Zerg_Hatchery,TechTypes::Burrowing,UpgradeTypes::Ventral_Sacs},
        {U::Protoss_Templar_Archives,TechTypes::Psionic_Storm,UpgradeTypes::Khaydarin_Amulet}};
    for(auto entry:cases) {
        setup();g_ui->st.current_minerals[0]=g_ui->st.current_gas[0]=100000;
        auto* first=make(entry.producer,0,home()+xy(300,300));auto* second=make(entry.producer,0,home()+xy(650,300));
        powered92(first);powered92(second);
        auto& game=const_cast<game_state&>(g_ui->game_st);game.tech_available[0][entry.tech]=true;g_ui->st.tech_researched[0][entry.tech]=false;
        check(research_button92(first,entry.tech)&&research_button92(second,entry.tech),"Research absent before it starts");
        select92(first);for(auto c:g_ui->card)if(c.tech==entry.tech&&c.act==play_ui::C_RESEARCH){g_ui->run_command(c.key);break;}apply92();
        check(g_ui->player_is_researching(0,entry.tech),"Research command did not start");
        busy92(first,49);check(!research_button92(second,entry.tech),"Active tech remains on another building");
        if(entry.producer==U::Zerg_Hatchery)for(auto type:{U::Zerg_Lair,U::Zerg_Hive}) {
            auto* alternate=make(type,0,home()+xy(700,600));check(!research_button92(alternate,entry.tech),"Burrowing remained visible on another Hatchery morph");
        }
        auto* foreign=make(entry.producer,1,home()+xy(500,650));powered92(foreign);
        game.tech_available[1][entry.tech]=true;g_ui->st.tech_researched[1][entry.tech]=false;g_ui->my_player=1;
        check(research_button92(foreign,entry.tech),"One player's research hid another player's choice");g_ui->my_player=0;
        auto firstId=g_ui->get_unit_id(first),secondId=g_ui->get_unit_id(second);auto saved=save_game();restore_game(saved);first=g_ui->get_unit(firstId);second=g_ui->get_unit(secondId);
        busy92(first,49);check(!research_button92(second,entry.tech),"Research icon reappeared after restore");
        select92(first);g_ui->run_command('\x1b');apply92();
        check(!g_ui->player_is_researching(0,entry.tech)&&research_button92(first,entry.tech)&&research_button92(second,entry.tech),"Cancel did not restore research choices");
        select92(first);for(auto c:g_ui->card)if(c.tech==entry.tech&&c.act==play_ui::C_RESEARCH){g_ui->run_command(c.key);break;}apply92();
        first->building.upgrade_research_time=0;for(int n=0;n<32&&!g_ui->player_has_researched(0,entry.tech);++n)native_step();
        check(g_ui->player_has_researched(0,entry.tech)&&!research_button92(first,entry.tech)&&!research_button92(second,entry.tech),"Completed technology reappeared");
        std::cout<<"PASS tech "<<int(entry.tech)<<": two buildings, start, Cancel-only card, progress, save/load, Escape cancellation and completion\n";
    }
    struct UpgradeCase92 {U producer;UpgradeTypes upgrade;};
    const UpgradeCase92 upgrades[]={
        {U::Terran_Engineering_Bay,UpgradeTypes::Terran_Infantry_Weapons},
        {U::Zerg_Hydralisk_Den,UpgradeTypes::Muscular_Augments},
        {U::Protoss_Forge,UpgradeTypes::Protoss_Ground_Weapons}};
    for(auto entry:upgrades) {
        setup();g_ui->st.current_minerals[0]=g_ui->st.current_gas[0]=100000;
        auto* first=make(entry.producer,0,home()+xy(300,300));auto* second=make(entry.producer,0,home()+xy(650,300));powered92(first);powered92(second);
        check(upgrade_button92(first,entry.upgrade)&&upgrade_button92(second,entry.upgrade),"Upgrade absent before start");
        select92(first);for(auto c:g_ui->card)if(c.upg==entry.upgrade&&c.act==play_ui::C_UPGRADE){g_ui->run_command(c.key);break;}apply92();
        check(g_ui->player_is_upgrading(0,entry.upgrade),"Upgrade command did not start");busy92(first,51);check(!upgrade_button92(second,entry.upgrade),"Active upgrade remains on another building");
        auto* foreign=make(entry.producer,1,home()+xy(500,650));powered92(foreign);g_ui->my_player=1;
        check(upgrade_button92(foreign,entry.upgrade),"One player's upgrade hid another player's choice");g_ui->my_player=0;
        auto firstId=g_ui->get_unit_id(first),secondId=g_ui->get_unit_id(second);auto saved=save_game();restore_game(saved);first=g_ui->get_unit(firstId);second=g_ui->get_unit(secondId);
        busy92(first,51);check(!upgrade_button92(second,entry.upgrade),"Upgrade icon reappeared after restore");
        select92(first);g_ui->cancel_queue_slot(0);apply92();check(!g_ui->player_is_upgrading(0,entry.upgrade)&&upgrade_button92(first,entry.upgrade)&&upgrade_button92(second,entry.upgrade),"Progress-chip cancellation did not restore upgrade choices");
        select92(first);for(auto c:g_ui->card)if(c.upg==entry.upgrade&&c.act==play_ui::C_UPGRADE){g_ui->run_command(c.key);break;}apply92();
        select92(first);g_ui->run_command('\x1b');apply92();check(!g_ui->player_is_upgrading(0,entry.upgrade),"Escape did not cancel upgrade");
        select92(first);for(auto c:g_ui->card)if(c.upg==entry.upgrade&&c.act==play_ui::C_UPGRADE){g_ui->run_command(c.key);break;}apply92();
        first->building.upgrade_research_time=0;for(int n=0;n<32&&!g_ui->player_upgrade_level(0,entry.upgrade);++n)native_step();
        check(g_ui->player_upgrade_level(0,entry.upgrade)==1&&!g_ui->player_is_upgrading(0,entry.upgrade),"Upgrade did not complete");
        bool multi=g_ui->get_upgrade_type(entry.upgrade)->max_level>1;check(upgrade_button92(second,entry.upgrade)==multi,"Next-level upgrade visibility is incorrect");
        std::cout<<"PASS upgrade "<<int(entry.upgrade)<<": two buildings, global hiding, progress, save/load, both cancel routes and completion\n";
    }
}
int main(int argc,char** argv){try{
    check(argc==2,"Usage: native_ums_units92 CORE_MPQS");std::string data=argv[1];
    open_archive(0,data+"/StarDat.mpq");open_archive(1,data+"/BrooDat.mpq");open_archive(2,data+"/Patch_rt.mpq");
    names92(argv[1]);research92();close_game();std::cout<<"PASS "<<checks<<" unit-name/research-card92 checks\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
