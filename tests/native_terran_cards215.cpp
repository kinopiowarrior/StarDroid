// Every stock Terran multiplayer structure, including each parent/add-on combination.
#define main retained_larva_main215
#include "native_larva214.cpp"
#undef main
#include "card_slots215.h"
#include <vector>

using Icons = std::vector<int>;
static void capture(std::string name, unit_t* unit, int retail, Icons enabled, Icons disabled = {}) {
    selectUnit(unit);
    emit_card215("terran-" + name, retail, enabled, disabled);
}
static void capture(std::string name, unit_t* unit, U retail, Icons enabled, Icons disabled = {}) {
    capture(name,unit,int(retail),enabled,disabled);
}
static void boot() {
    int races[8] = {1,1}, slots[8] = {1,2};
    configured_init(640,480,0,races,slots,2,true,false,false,nullptr,false,false,true);
    g_ui->competitive=false;
    g_ui->st.current_minerals[0]=g_ui->st.current_gas[0]=100000;
    g_ui->st.supply_available[0][int(race_t::terran)]=fp1::integer(200);
    for (auto& allowed : const_cast<game_state&>(g_ui->game_st).unit_type_allowed[0]) allowed=true;
    for (size_t i=0;i<g_ui->game_st.tech_types.vec.size();++i)
        if (g_ui->get_tech_type(TechTypes(i))->research_time) g_ui->st.tech_researched[0][TechTypes(i)]=false;
}
static unit_t* structure(U id, U addon=U::None) {
    auto* type=g_ui->get_unit_type(id);
    for (int y=5;y<int(g_ui->game_st.map_tile_height)-6;++y)
        for (int x=4;x<int(g_ui->game_st.map_tile_width)-8;++x) {
            xy corner(x*32,y*32), center=corner+type->placement_size/2;
            if (!g_ui->can_place_building(nullptr,0,type,center,true,false,true)) continue;
            if (addon!=U::None) {
                const auto* child=g_ui->get_unit_type(addon);
                if (!g_ui->can_place_building(nullptr,0,child,corner+child->addon_position+child->placement_size/2,true,false,true)) continue;
            }
            if (auto* unit=g_ui->create_initial_unit(type,center,0)) return unit;
        }
    throw std::runtime_error("No space for Terran fixture");
}
static unit_t* attached(U parent, U child) {
    auto* host=structure(parent,child);
    auto* t=g_ui->get_unit_type(child);
    auto center=host->position-host->unit_type->placement_size/2+t->addon_position+t->placement_size/2;
    auto* addon=g_ui->create_initial_unit(t,center,0);
    require(addon!=nullptr,"No fixture add-on");
    g_ui->connect_addon(host,addon);
    return addon;
}
static void prerequisites() {
    structure(U::Terran_Academy); structure(U::Terran_Armory);
    attached(U::Terran_Science_Facility,U::Terran_Covert_Ops);
    attached(U::Terran_Science_Facility,U::Terran_Physics_Lab);
}
struct Producer { U type; const char* name; Icons roster, missing_socket, sockets; };
static const Producer producers[]={
    {U::Terran_Command_Center,"command-center",{7},{},{107,108}},
    {U::Terran_Barracks,"barracks",{0,32,1,34},{},{}},
    {U::Terran_Factory,"factory",{2,3},{5},{120}},
    {U::Terran_Starport,"starport",{8},{11,9,12,58},{115}},
    {U::Terran_Science_Facility,"science-facility",{241,242,248},{},{117,118}},
    {U::Terran_Engineering_Bay,"engineering-bay",{288,292},{},{}}
};
static Icons with(Icons base,const Icons& more) {base.insert(base.end(),more.begin(),more.end());return base;}
static Icons normal(const Producer& d,bool has_addon=false) {
    Icons icons=d.roster;
    if (has_addon) icons=with(icons,d.missing_socket);
    else icons=with(icons,d.sockets);
    if (d.type!=U::Terran_Science_Facility && d.type!=U::Terran_Engineering_Bay) icons.push_back(286);
    icons.push_back(282);
    return icons;
}
static void producer_states(const Producer& d) {
    boot();
    auto* host=structure(d.type);
    std::string name=d.name;
    if (d.type==U::Terran_Command_Center) capture(name+"-low-tech",host,d.type,{7,286,282},{107,108});
    if (d.type==U::Terran_Barracks) capture(name+"-low-tech",host,d.type,{0,286,282},{32,1,34});
    if (d.type==U::Terran_Factory) capture(name+"-low-tech",host,d.type,{2,286,120,282},{5,3});
    prerequisites();
    capture(name+"-idle",host,d.type,normal(d),d.missing_socket);
    if (g_ui->unit_is_factory(host)) {
        const U trainee=U(d.roster.front());
        tap(button(C::C_TRAIN,trainee)); tick(10);
        require(host->build_queue.size()==1,"Initial train order failed");
        capture(name+"-one-queued",host,d.type,with(d.roster,{286,236}),d.missing_socket);
        for (int i=1;i<5;++i) {tap(button(C::C_TRAIN,trainee));tick(2);}
        require(host->build_queue.size()==5,"Five train orders did not reach the cap");
        capture(name+"-queue-full",host,d.type,{286,236});
        for (int i=0;i<5;++i) {tap(button(C::C_CANCEL));tick(2);}
        require(host->build_queue.empty(),"ESC failed to clear production queue");
        capture(name+"-queue-cancelled",host,d.type,normal(d),d.missing_socket);
    }
    tap(button(C::C_LIFT)); tick(100);
    require(!g_ui->u_grounded_building(host),"Producer failed to lift off");
    capture(name+"-flying",host,d.type,with({228,229,283},d.sockets));
    tap(button(C::C_LAND)); require(g_ui->pending_land,"Land command ignored");
    emit_card215("terran-"+name+"-landing-preview",230,{236});
    tap(button(C::C_CANCEL_MODE));
    capture(name+"-landing-cancelled",host,d.type,with({228,229,283},d.sockets));
    close_game();
}
struct Lab {U type; const char* name; Icons icons;};
static const Lab terran_labs[]={
    {U::Terran_Academy,"academy",{238,237,366,373,384}},
    {U::Terran_Control_Tower,"control-tower",{252,284}},
    {U::Terran_Science_Facility,"science-facility",{241,242,248}},
    {U::Terran_Covert_Ops,"covert-ops",{240,252,249,256}},
    {U::Terran_Physics_Lab,"physics-lab",{251,285}},
    {U::Terran_Machine_Shop,"machine-shop",{287,243,245,380}},
    {U::Terran_Engineering_Bay,"engineering-bay",{288,292}},
    {U::Terran_Armory,"armory",{289,290,293,291}}
};
static void lab_states(const Lab& lab,unit_t* unit) {
    const auto name=std::string(lab.name);
    Icons enabled=lab.icons;
    if (lab.type==U::Terran_Science_Facility) enabled=with(enabled,{117,118,282});
    if (lab.type==U::Terran_Engineering_Bay) enabled.push_back(282);
    capture(name+"-all-research-ready",unit,lab.type,enabled);
    auto before=g_ui->card;
    for (const auto& entry:before) {
        if (entry.act!=C::C_RESEARCH && entry.act!=C::C_UPGRADE) continue;
        int idx=-1; g_ui->refresh_card();
        for (int i=0;i<int(g_ui->card.size());++i)
            if (g_ui->card[i].act==entry.act && g_ui->card[i].tech==entry.tech && g_ui->card[i].upg==entry.upg) idx=i;
        tap(idx); tick(3);
        require(g_ui->unit_is_researching(unit)||g_ui->unit_is_upgrading(unit),"Lab action did not start");
        const auto suffix=entry.act==C::C_RESEARCH ? "research-"+std::to_string(int(entry.tech)) : "upgrade-"+std::to_string(int(entry.upg));
        capture(name+"-"+suffix,unit,lab.type,{236});
        const int cancel=button(C::C_CANCEL);
        require(cancel>=0 && g_ui->card[cancel].unit==(entry.act==C::C_RESEARCH?49:51),"Wrong research/upgrade cancel");
        tap(cancel);tick(3);
        require(!g_ui->unit_is_researching(unit)&&!g_ui->unit_is_upgrading(unit),"Lab Cancel left work in progress");
    }
    capture(name+"-research-cancelled",unit,lab.type,enabled);
}
static void addon_states(const Producer& d, U child, const char* child_name) {
    boot(); prerequisites();
    auto* host=structure(d.type,child);
    auto name=std::string(child_name);
    selectUnit(host); tap(button(C::C_TRAIN,child));
    require(g_ui->pending_addon,"No add-on preview");
    emit_card215("terran-"+name+"-placement",230,{236});
    g_ui->center_on(host->position);
    auto point=host->position-g_ui->screen_pos;
    g_ui->place_pending(point.x,point.y);
    for(int i=0;i<140 && !g_ui->unit_is_building_addon(host);++i) tick(1);
    require(g_ui->unit_is_building_addon(host),"Add-on did not start");
    auto* addon=host->current_build_unit;
    capture(name+"-parent-adding",host,d.type,g_ui->unit_is_factory(host)?Icons{286,236}:Icons{236});
    capture(name+"-under-construction",addon,231,{236});
    g_ui->st.cheat_operation_cwal=true;
    for(int i=0;i<280 && !host->building.addon;++i) tick(1);
    require(host->building.addon==addon && g_ui->u_completed(addon),"Add-on did not complete");
    g_ui->st.cheat_operation_cwal=false;
    capture(name+"-parent-attached",host,d.type,normal(d,true));
    if (child==U::Terran_Comsat_Station) capture("comsat-ready",addon,child,{250});
    if (child==U::Terran_Nuclear_Silo) {
        capture("nuclear-silo-unarmed",addon,child,{14});
        tap(button(C::C_TRAIN,U::Terran_Nuclear_Missile));tick(12);
        require(!addon->build_queue.empty(),"Nuke did not start");
        capture("nuclear-silo-arming",addon,child,{236});
        tap(button(C::C_CANCEL));tick(12);
        require(addon->build_queue.empty(),"Nuke Cancel failed");
        capture("nuclear-silo-arming-cancelled",addon,child,{14});
        tap(button(C::C_TRAIN,U::Terran_Nuclear_Missile));
        g_ui->st.cheat_operation_cwal=true;
        for(int i=0;i<400 && !addon->building.silo.ready;++i) tick(1);
        require(addon->building.silo.ready,"Nuke did not become ready");
        capture("nuclear-silo-armed",addon,child,{});
    }
    for(const auto& lab:terran_labs) if(lab.type==child) lab_states(lab,addon);
    capture(name+"-parent-before-detach",host,d.type,normal(d,true));
    tap(button(C::C_LIFT));tick(100);
    require(!g_ui->addon_is_attached(addon),"Liftoff did not detach child");
    selectUnit(addon);
    emit_card215("terran-"+name+"-detached",int(child),{});
    close_game();
}
static void other_structures() {
    boot(); prerequisites();
    for(const auto& lab:terran_labs)
        if (!g_ui->ut_addon(g_ui->get_unit_type(lab.type))) lab_states(lab,structure(lab.type));
    for(U id:{U::Terran_Supply_Depot,U::Terran_Refinery}) {
        auto* unit=id==U::Terran_Refinery ? spawn(id,752,1168) : structure(id);
        capture(id==U::Terran_Refinery?"refinery-idle":"supply-depot-idle",unit,id,{});
    }
    auto* tower=structure(U::Terran_Missile_Turret);
    tower->stasis_timer=20; capture("missile-turret-disabled",tower,124,{}); tower->stasis_timer=0;
    capture("missile-turret-armed",tower,124,{229,230});
    tap(button(C::C_ATTACK));
    require(g_ui->targeting&&g_ui->pending_tower_attack97,"Turret Attack used a mobile attack order");
    emit_card215("terran-missile-turret-targeting",229,{236});
    tap(button(C::C_CANCEL_MODE));tap(button(C::C_STOP));
    auto* bunker=structure(U::Terran_Bunker);
    capture("bunker-empty",bunker,125,{309});
    for (int i=0;i<4;++i) {
        auto* marine=spawn(U::Terran_Marine,960+40*i,1224);
        g_ui->unit_load_target(bunker,marine);
        capture("bunker-passengers-"+std::to_string(i+1),bunker,125,i==3?Icons{312}:Icons{309,312});
    }
    tap(button(C::C_UNLOADALL));tick(10);
    require(g_ui->loaded_units(bunker).empty(),"Bunker Unload did not release occupants");
    capture("bunker-unloaded",bunker,125,{309});
    close_game();
}
static void build_shells() {
    boot();
    for(int id:{106,109,110,111,112,113,114,116,122,123,124,125}) {
        auto* shell=g_ui->create_unit(g_ui->get_unit_type(U(id)),{832,1472},0);
        require(shell && !g_ui->u_completed(shell),"Expected construction fixture");
        bool rally=g_ui->unit_is_factory(shell);
        capture("construction-"+std::to_string(id),shell,rally?232:231,rally?Icons{286,236}:Icons{236});
        tap(button(C::C_CANCEL));tick(12);
        require(g_ui->unit_dying(shell) || (id==110 && shell->unit_type->id==U::Resource_Vespene_Geyser && shell->owner==11),
                "Construction Cancel left a player-owned shell");
    }
    close_game();
}
int main(int argc,char** argv) {
    try {
        require(argc==3,"Pass data directory and gameplay113-stopped.scx");
        std::string data=argv[1];
        open_archive(0,data+"/StarDat.mpq"); open_archive(1,data+"/BrooDat.mpq");
        open_archive(2,data+"/patch_rt.mpq"); open_archive(3,argv[2]);
        for(const auto& producer:producers) producer_states(producer);
        addon_states(producers[0],U::Terran_Comsat_Station,"comsat");
        addon_states(producers[0],U::Terran_Nuclear_Silo,"silo");
        addon_states(producers[2],U::Terran_Machine_Shop,"machine-shop");
        addon_states(producers[3],U::Terran_Control_Tower,"control-tower");
        addon_states(producers[4],U::Terran_Covert_Ops,"covert-ops");
        addon_states(producers[4],U::Terran_Physics_Lab,"physics-lab");
        other_structures(); build_shells();
        std::cout<<"PASS Terran buildings, add-on parents/children, live queues, research, upgrades, flight, transports, towers and construction\n";
        return 0;
    } catch(const std::exception& e) {std::cerr<<"FAIL "<<e.what()<<"\n";return 1;}
}
