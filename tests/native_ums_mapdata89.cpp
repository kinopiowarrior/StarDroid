// CHK loader regressions using generated scenario sections and caller-supplied
// original MPQs. No game assets are embedded in this test.
// g++ -std=c++17 -O1 -pthread -I native-engine tests/native_ums_mapdata89.cpp -o mapdata-test
// mapdata-test /path/to/MPQs app/src/main/assets/native/weave.scx [CORPUS_MAP ...]
#include "bwgame.h"
#include <iostream>
#include <string>
#include <vector>
#include <stdexcept>
using namespace bwgame;
using Bytes = std::vector<uint8_t>;
using U = UnitTypes;
static int checks = 0;
static void check(bool value, const char* message) { ++checks; if (!value) throw std::runtime_error(message); }
static void put(Bytes& b, size_t at, uint32_t n, size_t width = 4) {
    if (b.size() < at + width) b.resize(at + width);
    for (size_t i = 0; i < width; ++i) b[at+i] = uint8_t(n >> (8*i));
}
static uint32_t get(const Bytes& b, size_t at) {
    uint32_t n=0; for (size_t i=0;i<4;++i) n |= uint32_t(b.at(at+i)) << (8*i); return n;
}
static void append(Bytes& out, const Bytes& b) { out.insert(out.end(),b.begin(),b.end()); }
static Bytes string_table(const std::vector<std::string>& strings, bool wide=false) {
    const size_t width=wide?4:2; Bytes out(width*(strings.size()+1)); put(out,0,uint32_t(strings.size()),width);
    for(size_t i=0;i<strings.size();++i) {
        put(out,width*(i+1),uint32_t(out.size()),width);
        out.insert(out.end(),strings[i].begin(),strings[i].end()); out.push_back(0);
    }
    return out;
}
static Bytes unit_settings(bool bw=true) {
    Bytes b(bw?4168:4048); std::fill(b.begin(),b.begin()+228,1); return b;
}
static Bytes upgrade_settings(bool bw=true) {
    const size_t n=bw?61:46; Bytes b(n*13+(bw?1:0)); std::fill(b.begin(),b.begin()+n,1); return b;
}
static Bytes tech_settings(bool bw=true) {
    const size_t n=bw?44:24; Bytes b(n*9); std::fill(b.begin(),b.begin()+n,1); return b;
}
static Bytes limits(size_t n) {
    Bytes b(n*38); std::fill(b.begin()+24*n,b.begin()+25*n,1);
    std::fill(b.begin()+26*n,b.end(),1); return b;
}
struct Fixture {
    std::vector<std::pair<std::string,Bytes>> sections;
    explicit Fixture(const char* map) {
        a_vector<uint8_t> chk; data_loading::mpq_file<> archive{a_string(map)}; archive(chk,"staredit/scenario.chk");
        Bytes bytes(chk.begin(),chk.end());
        for(size_t i=0;i+8<=bytes.size();) {
            auto n=get(bytes,i+4); if(n>bytes.size()-i-8)break;
            sections.push_back({std::string((const char*)bytes.data()+i,4),Bytes(bytes.begin()+i+8,bytes.begin()+i+8+n)}); i+=8+n;
        }
        set("VER ",Bytes{205,0}); set("STR ",string_table({"Loader fixture","Description","Custom name"}));
        set("SPRP",Bytes{1,0,2,0});set("FORC",Bytes(20));set("VCOD",Bytes());
        Bytes owners(12,player_t::controller_inactive); owners[0]=player_t::controller_open;
        owners[1]=player_t::controller_computer; owners[11]=player_t::controller_neutral;set("OWNR",owners);
        Bytes sides(12,4);sides[0]=2;sides[1]=1;set("SIDE",sides);
        set("UNIx",unit_settings());set("UPGx",upgrade_settings());set("TECx",tech_settings());
        set("PUNI",Bytes(228*25,1));set("PUPx",limits(61));set("PTEx",limits(44));
        set("UNIT",Bytes());set("THG2",Bytes());set("UPRP",Bytes(1280));
        set("TRIG",Bytes());set("MRGN",Bytes(5120));set("COLR",Bytes{0,1,2,3,4,5,6,7});
    }
    void erase(const std::string& tag) {
        sections.erase(std::remove_if(sections.begin(),sections.end(),[&](const auto& s){return s.first==tag;}),sections.end());
    }
    void set(const std::string& tag,Bytes bytes) { erase(tag); add(tag,std::move(bytes)); }
    void add(const std::string& tag,Bytes bytes) { sections.emplace_back(tag,std::move(bytes)); }
    Bytes& at(const std::string& tag) {
        for(auto& s:sections)if(s.first==tag)return s.second;
        throw std::runtime_error("Fixture tag missing: "+tag);
    }
    Bytes bytes() const {
        Bytes out;
        for(const auto& s:sections) { out.insert(out.end(),s.first.begin(),s.first.end());put(out,out.size(),uint32_t(s.second.size()));append(out,s.second); }
        return out;
    }
};
static void load(game_player& player,Bytes bytes,bool melee=false) {
    // The production runtime creates a fresh simulation per match. Reuse only
    // immutable game files here, not spatial indexes from the preceding fixture.
    auto* global=player.st().global;auto* game=player.st().game;
    player.st()={};*game={};player.st().global=global;player.st().game=game;
    game_load_functions loader(player.st());
    if(melee) {loader.setup_info.starting_units=1;loader.setup_info.create_no_units=true;}
    loader.load_map_data(bytes.data(),bytes.size(),{},false);
}
static void load(game_player& player,const Fixture& f,bool melee=false) {load(player,f.bytes(),melee);}
static void rejects(game_player& player,const Fixture& f,const char* what) {
    bool caught=false;try{load(player,f);}catch(const std::exception&){caught=true;}check(caught,what);
}
static Bytes unit(U type,int owner,xy position,int props=0,uint32_t resources=0,int hangar=0) {
    Bytes b(36);put(b,0,1);put(b,4,position.x,2);put(b,6,position.y,2);put(b,8,uint32_t(type),2);
    put(b,14,props,2);b[16]=uint8_t(owner);b[17]=b[18]=b[19]=100;put(b,20,resources);put(b,24,hangar,2);return b;
}
static Bytes trig(int owner=0) {
    Bytes b(2400); b[15]=22; // Always
    b[320+26]=45;b[320+27]=8;put(b,320+16,13);put(b,320+20,1);put(b,320+24,0,2); // Add 1 Marine death
    if(owner>=0)b[2372+owner]=1;return b;
}
static void map_tables(game_player& player,const Fixture& base) {
    auto f=base;auto& u=f.at("UNIx");u[0]=0;put(u,228,777*256);put(u,1140,42,2);u[1596]=7;
    put(u,1824,1234,2);put(u,2280,13,2);put(u,2736,17,2);put(u,3192,3,2);put(u,3648,91,2);put(u,3908,9,2);
    auto& upgrades=f.at("UPGx");upgrades[0]=0;
    for(int i=0;i<6;++i)put(upgrades,62+i*122,20+i,2);
    auto& tech=f.at("TECx");tech[0]=0;for(int i=0;i<4;++i)put(tech,44+i*88,30+i,2);
    auto& pu=f.at("PUNI");pu[0]=0;pu[13*228]=0; // Player 1 override disallows Marine
    auto& ul=f.at("PUPx");ul[0]=9;ul[12*61]=4;ul[26*61]=0;
    auto& tl=f.at("PTEx");tl[0]=0;tl[12*44]=1;tl[26*44]=0;
    load(player,f);game_load_functions g(player.st());const auto* marine=g.get_unit_type(U::Terran_Marine);
    check(marine->hitpoints==fp8::integer(777)&&marine->shield_points==42&&marine->armor==7,"Custom unit durability lost");
    check(marine->build_time==1234&&marine->mineral_cost==13&&marine->gas_cost==17,"Custom unit price/time lost");
    check(marine->unit_map_string_index==3&&marine->ground_weapon->damage_amount==91&&marine->ground_weapon->damage_bonus==9,"Custom unit name/weapon lost");
    const auto* up=g.get_upgrade_type(UpgradeTypes(0));check(up->mineral_cost_base==20&&up->mineral_cost_factor==21&&up->gas_cost_base==22&&up->gas_cost_factor==23&&up->time_cost_base==24&&up->time_cost_factor==25,"Custom upgrade cost lost");
    const auto* te=g.get_tech_type(TechTypes(0));check(te->mineral_cost==30&&te->gas_cost==31&&te->research_time==32&&te->energy_cost==33,"Custom technology cost lost");
    check(!g.game_st.unit_type_allowed[0][U::Terran_Marine]&&g.game_st.unit_type_allowed[1][U::Terran_Marine],"PUNI global/player precedence wrong");
    check(g.game_st.max_upgrade_levels[0][UpgradeTypes(0)]==9&&player.st().upgrade_levels[0][UpgradeTypes(0)]==4&&g.game_st.max_upgrade_levels[1][UpgradeTypes(0)]==1,"PUPx global/player levels wrong");
    check(!g.game_st.tech_available[0][TechTypes(0)]&&player.st().tech_researched[0][TechTypes(0)]&&g.game_st.tech_available[1][TechTypes(0)],"PTEx global/player technology wrong");
    f.add("UNIx",unit_settings());load(player,f);check(player.funcs().get_unit_type(U::Terran_Marine)->hitpoints==fp8::integer(777),"Duplicate default table erased earlier custom values");
    load(player,f,true);check(player.funcs().get_unit_type(U::Terran_Marine)->hitpoints!=fp8::integer(777),"Melee incorrectly applied UMS custom stats");
    std::cout<<"PASS unit/weapon/upgrade/technology tables, availability, duplicate overrides and melee isolation\n";
}
static void strings_and_sections(game_player& player,const Fixture& base) {
    auto f=base;f.set("VER ",Bytes{206,0});f.add("STRx",string_table({"Extended","Extended description"},true));
    f.add("STR ",string_table({"Last legacy"}));f.add("STRx",Bytes{0,0});load(player,f);
    check(player.funcs().game_st.map_strings.at(0)=="Extended","STRx precedence or short-copy handling wrong");
    auto bytes=f.bytes();bytes.insert(bytes.end(),{1,2,3,4,5,6,7});load(player,bytes);
    check(player.funcs().game_st.map_strings.at(0)=="Extended","Trailing short header changed text");
    f.set("STRx",Bytes{255,255,255,255,8,0,0,0,'A','B','C'});load(player,f);
    check(player.funcs().game_st.map_strings.size()==1&&player.funcs().game_st.map_strings[0]=="ABC","String count or missing terminator was not bounded");
    f.set("STRx",Bytes{1,0,0,0,255,255,255,255});load(player,f);check(player.funcs().game_st.map_strings[0]=="<invalid string offset>","Invalid string offset was dereferenced");
    f=base;f.set("VER ",Bytes{64,0});f.set("UNIS",unit_settings(false));f.set("UPGS",upgrade_settings(false));f.set("TECS",tech_settings(false));f.set("UPGR",limits(46));f.set("PTEC",limits(24));f.add("STRx",string_table({"Hybrid remastered"},true));load(player,f);
    check(player.funcs().game_st.map_strings[0]=="Hybrid remastered","Remastered hybrid version 64 failed");
    // A hidden section is entered by a signed backwards jump after the normal map.
    f=base;Bytes hidden;hidden.insert(hidden.end(),{'S','T','R',' '});auto text=string_table({"Protected text"});put(hidden,hidden.size(),uint32_t(text.size()));append(hidden,text);
    f.add("JUNK",hidden);bytes=f.bytes();size_t target=bytes.size()-hidden.size();bytes.insert(bytes.end(),{'J','U','M','P'});put(bytes,bytes.size(),uint32_t(int64_t(target)-int64_t(bytes.size())-4));
    load(player,bytes);check(player.funcs().game_st.map_strings[0]=="Protected text","Signed backwards CHK section seek was ignored");
    // Re-entering the same headers must terminate, retaining all valid sections.
    bytes=f.bytes();bytes.insert(bytes.end(),{'L','O','O','P'});put(bytes,bytes.size(),uint32_t(-int64_t(bytes.size()+4)));load(player,bytes);
    check(!player.funcs().game_st.map_strings.empty(),"Cyclic protected section damaged map");
    std::cout<<"PASS STR/STRx, version 64, truncated strings/headers and protected signed/cyclic section seeks\n";
}
static void force_locations_triggers(game_player& player,const Fixture& base) {
    auto f=base;f.set("FORC",Bytes{2});f.set("TRIG",trig());f.add("TRIG",trig());
    auto unused=trig(-1);unused[2399]=1;f.add("TRIG",unused);
    Bytes locations(5120);put(locations,0,17);put(locations,4,23);put(locations,8,100);put(locations,12,200);f.add("MRGN",locations);
    load(player,f);auto& st=player.st();const auto& gs=player.funcs().game_st;
    check(st.players[0].force==3&&st.players[1].force==1&&gs.forces[0].name=="Force 1","Short FORC not zero-padded/default-named");
    check(st.locations.size()==256&&st.locations[0].area.from==xy(17,23),"Duplicate MRGN did not replace locations");
    check(gs.triggers.size()==2&&st.running_triggers[0].size()==2,"Duplicate TRIG registered extra/dangling triggers or action byte became owner");
    size_t i=0;for(auto& rt:st.running_triggers[0])check(rt.t==&gs.triggers[i++],"TRIG pointer invalid after section vector growth");
    f.set("FORC",Bytes{255});f.set("TRIG",trig(17));load(player,f);check(player.st().players[0].force==0&&player.st().running_triggers[0].size()==1,"Invalid force broke All Players trigger ownership");
    f.set("FORC",Bytes(20));auto overlapping=trig(0);overlapping[2372+17]=overlapping[2372+18]=1;f.set("TRIG",overlapping);load(player,f);
    check(player.st().running_triggers[0].size()==3&&player.st().running_triggers[1].size()==2,"Overlapping direct/force/all trigger owners were deduplicated");
    std::cout<<"PASS short/invalid forces, last location table, duplicate trigger registration/stable pointers and overlapping owners\n";
}
static void placed_units(game_player& player,const Fixture& base) {
    load(player,base);const auto& g=player.funcs();xy position{};
    for(int y=128;y<g.game_st.map_height-128&&!position.x;y+=32)for(int x=128;x<g.game_st.map_width-128;++x) {
        if(g.unit_type_can_fit_at(g.get_unit_type(U::Protoss_Reaver),xy(x,y))) {position=xy(x,y);break;}
    }
    check(position.x!=0,"No clear fixture terrain");auto f=base;
    Bytes records=unit(U::Protoss_Carrier,0,position,0x20,0,300);
    append(records,unit(U::Protoss_Reaver,1,position,0x20,0,300));
    append(records,unit(U::Special_Start_Location,0,xy(128,128)));
    append(records,unit(U::Special_Start_Location,11,xy(384,384)));
    f.set("UNIT",records);load(player,f);
    unit_t* carrier=nullptr;unit_t* reaver=nullptr;
    for(auto* u:ptr(player.st().player_units[0]))if(u->unit_type->id==U::Protoss_Carrier)carrier=u;
    for(auto* u:ptr(player.st().player_units[1]))if(u->unit_type->id==U::Protoss_Reaver)reaver=u;
    check(carrier&&carrier->carrier.inside_count==4,"Placed Carrier hangar not capped/created");
    check(reaver&&reaver->reaver.inside_count==5,"Placed Reaver hangar not capped/created");
    check(player.funcs().game_st.start_locations[0]==xy(128,128),"Neutral-owned start corrupted ordinary start");
    f.add("UNIT",unit(U::Special_Start_Location,1,xy(256,256)));load(player,f);
    check(player.funcs().game_st.start_locations[0]==xy(0,0)&&player.funcs().game_st.start_locations[1]==xy(256,256),"Duplicate UNIT did not replace start locations");
    f.set("UNIT",unit(U::Resource_Mineral_Field,11,position,0x10,70000));load(player,f);unit_t* mineral=nullptr;
    for(auto* u:ptr(player.st().player_units[11]))if(player.funcs().unit_is_mineral_field(u))mineral=u;
    check(mineral&&mineral->building.resource.resource_count==4464,"Placed resources do not use classic low 16 bits");
    std::cout<<"PASS initial hangars/capacities, neutral start bounds, duplicate starts and resource quantities\n";
}
static void malformed_and_tiny(game_player& player,const Fixture& base) {
    for(const auto& tag:{"UNIT","THG2","TRIG","MRGN"}) {auto f=base;f.add(tag,Bytes{1});rejects(player,f,"Partial fixed-size record accepted");}
    auto f=base;f.set("DIM ",Bytes{0,0,64,0});rejects(player,f,"Zero map width accepted");
    f=base;f.set("DIM ",Bytes{1,1,64,0});rejects(player,f,"Oversize map width accepted");
    f=base;f.set("FORC",Bytes(21));rejects(player,f,"Oversize FORC accepted");
    f=base;auto actual_dimensions=f.at("DIM ");f.set("DIM ",Bytes(4));f.add("DIM ",actual_dimensions);load(player,f);
    check(player.funcs().game_st.map_width>0,"Discarded zero-sized DIM copy rejected a protected map");
    f=base;f.set("DIM ",Bytes{1,0,1,0});f.set("MTXM",Bytes{0,0,1});load(player,f);
    check(player.funcs().game_st.gfx_tiles.size()==1,"Tiny map/odd surplus terrain accessed out of bounds");
    f.set("UNIT",unit(U::Terran_Marine,0,xy(16,16)));load(player,f);
    check(player.st().completed_unit_counts[0][U::Terran_Marine]==0,"Unplaceable editor unit was completed");
    // Distinct headers can reference the same large payload repeatedly without
    // revisiting a header. Bound the total referenced work, not just file size.
    Bytes amplified=base.bytes();const size_t start=amplified.size()+8, span=1024*1024, copies=130;
    amplified.insert(amplified.end(),{'J','U','N','K'});put(amplified,amplified.size(),uint32_t(span+copies*8));
    amplified.resize(start+span+copies*8);
    for(size_t i=0;i<copies;++i) {
        size_t at=start+i*8,end=start+span+i*8;
        memcpy(amplified.data()+at,"VCOD",4);put(amplified,at+4,uint32_t(end-at-8));
        memcpy(amplified.data()+end,"JUMP",4);put(amplified,end+4,uint32_t(int64_t(start+(i+1)%copies*8)-int64_t(end+8)));
    }
    amplified.insert(amplified.end(),{'J','U','M','P'});put(amplified,amplified.size(),uint32_t(int64_t(start)-int64_t(amplified.size()+4)));
    bool bounded=false;try{load(player,amplified);}catch(const std::exception& e){bounded=std::string(e.what()).find("section payload limit")!=std::string::npos;}
    check(bounded,"Overlapping protected payload amplification was not bounded");
    std::cout<<"PASS malformed records/dimensions and tiny-map terrain boundaries\n";
}
int main(int argc,char** argv) {try {
    if(argc<3)throw std::runtime_error("Usage: native_ums_mapdata89 MPQ_DIRECTORY BASE_MAP.scx [CORPUS_MAP ...]");
    game_player player((const char*)argv[1]);Fixture base(argv[2]);
    map_tables(player,base);strings_and_sections(player,base);force_locations_triggers(player,base);placed_units(player,base);malformed_and_tiny(player,base);
    for(int i=3;i<argc;++i) {
        data_loading::mpq_file<> archive{a_string(argv[i])};a_vector<uint8_t> data;archive(data,"staredit/scenario.chk");
        load(player,Bytes(data.begin(),data.end()));check(player.funcs().game_st.map_width>0,"Corpus map has no dimensions");
        std::cout<<"PASS native loader corpus "<<argv[i]<<" ("<<player.funcs().game_st.triggers.size()<<" triggers)\n";
    }
    std::cout<<"PASS "<<checks<<" UMS map data checks\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}}
