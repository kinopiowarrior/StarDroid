// PC 1.16.1 campaign opcodes 32, 33, 42, 61 and 94. Run with retail archives.
#include "retail_ai_fixture.h"

static void alliances222() {
    start222();
    g_ui->st.game->retail_parity223=false; // These fixtures exercise build 222's synchronous built-ins.
    const int owner=2,other=5;
    auto* marine=place222(UnitTypes::Terran_Marine,other);
    const rect near=g_ui->square_at(marine->position,4);
    auto& st=g_ui->st;
    st.locations.resize(std::max<size_t>(st.locations.size(),1));
    st.locations[0].area=near;
    auto& alliances=st.alliances;
    alliances[owner][other]=0;alliances[other][owner]=1;
    g_campaign->ai_start(owner,0x796c6c41,1);
    need89(alliances[owner][other]==2 && alliances[other][owner]==1,"stock Ally changed opposite stance or lost allied victory");
    g_campaign->ai_start(owner,0x796d6e45,1);
    need89(alliances[owner][other]==0 && alliances[other][owner]==1,"stock Enmy changed opposite stance");
    place222(UnitTypes::Terran_Firebat,4);
    alliances[owner][4]=1;
    g_campaign->melee_ai=true;
    run222(owner,{33},near);
    need89(alliances[owner][other]==2 && alliances[owner][4]==1,"embedded alliance ignored rectangle");
    g_ui->st.game->retail_parity222=false;
    g_campaign->ai_start(owner,0x796d6e45,1);
    need89(alliances[other][owner]==0,"legacy reciprocal stance changed");
}

static void resources222() {
    start222();
    const int owner=2;
    auto& st=g_ui->st;
    auto* a=place222(UnitTypes::Terran_Marine,4);
    auto* b=place222(UnitTypes::Terran_Firebat,5);
    for (auto& stance:st.alliances[owner]) stance=1;
    st.alliances[owner][4]=st.alliances[owner][5]=st.alliances[owner][7]=0;
    unit_t* first=nullptr;
    for(auto* u:ptr(st.visible_units))if(u==a || u==b){first=u;break;}
    const int first_owner=first->owner, second_owner=9-first_owner;
    auto branch=[&] {
        auto& bytes=g_campaign->scripts[0];
        bytes={14,0,0,0,94,0xd0,0x07,100,0,12,0,36,82,36};
        st.current_minerals[owner]=0;
        campaign_ai::thread t;t.owner=owner;t.pc=4;g_campaign->ai_run(t);
        return st.current_minerals[owner]==2000;
    };
    st.current_minerals[7]=4000;st.current_gas[7]=999;
    st.current_minerals[second_owner]=2000;st.current_gas[second_owner]=110;
    st.current_minerals[first_owner]=1999;st.current_gas[first_owner]=100;
    need89(!branch(),"opcode searched beyond its first enemy");
    st.current_minerals[first_owner]=2000;st.current_gas[first_owner]=99;
    need89(!branch(),"opcode ignored gas");
    st.current_gas[first_owner]=100;
    need89(branch(),"opcode failed at exact thresholds");
    st.alliances[owner][4]=st.alliances[owner][5]=1;
    need89(!branch(),"empty hostile slot supplied resources");
    g_ui->st.game->retail_parity222=false;
    need89(branch(),"legacy bank scan changed");
}

static void guards222() {
    start222();
    const int owner=2;
    auto& st=g_ui->st;
    st.players[owner].race=race_t::terran;
    auto* mine=place222(UnitTypes::Resource_Mineral_Field,11);
    auto* gas=place222(UnitTypes::Terran_Refinery,owner);
    mine->building.resource.resource_count=100;
    gas->building.resource.resource_count=40;
    auto& town=g_campaign->towns[owner];
    town.active=true;town.center=mine->position+xy{0,32};
    const rect near=g_ui->square_at(town.center,10);
    run222(owner,{61,37,0,0,61,37,0,1,61,37,0,2,61,38,0,0,61,38,0,1,61,38,0,2},near);
    auto& guards=g_campaign->resource_guards97[owner];
    need89(guards.size()==6,"dropped guard sites");
    for(size_t i=0;i<guards.size();++i){
        xy site=i%3==0?town.center:i%3==1?mine->position:gas->position;
        need89(guards[i].type==(i<3?37:38) && guards[i].home==site,"wrong guard type/home");
    }
    auto* recruit=place222(UnitTypes::Zerg_Zergling,owner);
    g_ui->set_unit_order(recruit,g_ui->get_order_type(Orders::Guard));
    g_campaign->ai_guard_tick97(owner);
    need89(guards.front().unit==g_ui->get_unit_id(recruit),"guard was not assigned");
    g_campaign->ai_validate_guards97();
    g_ui->st.game->retail_parity222=false;
    run222(owner,{61,37,0,1},near);
    need89(town.defence[37]==1 && guards.size()==6,"legacy defence floor changed");
}

static void areas222() {
    start222();
    const int owner=2;
    auto& st=g_ui->st;
    auto* enemy=place222(UnitTypes::Terran_Marine,5);
    auto* defender=place222(UnitTypes::Terran_Marine,owner);
    g_ui->set_unit_order(defender,g_ui->get_order_type(Orders::Guard));
    const xy pos=enemy->position;
    const rect near=g_ui->square_at(pos,4);
    const int id=int(g_ui->get_region_at(pos)->index);
    auto& town=g_campaign->towns[owner]; town.center={1024,1024};
    auto& r=g_campaign->ai_region112(owner,id);
    r.state=8;run222(owner,{42},near);
    need89(r.state==8 && !g_campaign->ai_valued_region222(owner,id),"overwrote an active attack region");
    r.state=0;run222(owner,{42},near);
    need89(town.center==xy{1024,1024} && r.state==5,"town moved or area did not gain value");
    for(auto& stance:st.alliances[owner])stance=1;
    st.alliances[owner][5]=0;
    g_campaign->ai_refresh_regions112(owner);
    need89(g_campaign->ai_region112(owner,id).state==5,"region refresh erased value");
    g_campaign->ai_defend(owner);
    g_campaign->ai_clock+=48;
    g_campaign->ai_defend(owner);
    auto& alerts=g_campaign->defence_regions97[owner];
    need89(!alerts.empty() && !alerts.front().defenders.empty(),"valued outpost drew no defence");
    g_campaign->ai_validate_defence97();g_campaign->ai_validate_regions112();
    auto save=save_game();restore_game(save);
    need89(g_campaign->ai_valued_region222(owner,id) && !g_campaign->defence_regions97[owner].empty(),"lost defending outpost in save");
    g_ui->st.alliances[owner][5]=1;
    g_campaign->ai_defend(owner);
    need89(!g_campaign->ai_valued_region222(owner,id),"empty outpost kept requesting defenders after first incursion");
    run222(owner,{42},near);
    const xy region_center=g_campaign->ai_region_center112(id);
    run222(owner,{47},g_ui->square_at(region_center,1));
    g_campaign->ai_refresh_regions112(owner);
    need89(!g_campaign->ai_valued_region222(owner,id),"clear_combatdata revived a cleared outpost");
    g_ui->st.game->retail_parity222=false;run222(owner,{42},near);
    need89(g_campaign->towns[owner].center==pos,"legacy town-center behavior changed");
}
int main(int argc,char** argv) {
    try {
        if(argc!=2)throw std::runtime_error("Usage: retail_ai222 <PC data directory>");
        core89(argv[1]);alliances222();resources222();guards222();areas222();close_game();
        std::cout<<"PASS: campaign location alliances, first-enemy resources, six guard posts, outpost defence, save/restore and legacy rules\n";
        return 0;
    }catch(const std::exception& e){std::cerr<<e.what()<<"\n";return 1;}
}
