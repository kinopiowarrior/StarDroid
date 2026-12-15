// Live CUnit/CSprite memory adapters: original fixture and caller-owned assets.
#define main retained_integration89_main
#include "native_ums_integration89.cpp"
#undef main

static uint32_t read95(uint32_t address) {
    uint32_t value = 0xdeadbeefu;
    need89(g_ui->eud95_read_unit_dword(address, value), "Supported unit memory read rejected");
    return value;
}
static void write95(uint32_t address, uint32_t value, uint32_t mask = 0xffffffffu) {
    need89(g_ui->eud95_write_unit_dword(address, value, mask), "Supported unit memory write rejected");
}
static std::vector<uint64_t> image95(state_functions& f) {
    std::vector<uint64_t> result;
    for (uint32_t address = 0x59cca8; address < 0x59cca8 + 1700*336; address += 4) {
        uint32_t v = 0;
        bool known = f.eud95_read_unit_dword(address, v);
        result.push_back((uint64_t(known) << 32) | (known ? v : 0));
    }
    for (uint32_t address : {0x628438u, 0x6283f0u, 0x628430u, 0x6283ecu, 0x6283f4u})
        { uint32_t v = 0; need89(f.eud95_read_unit_dword(address, v), "Pointer root disappeared"); result.push_back(v); }
    return result;
}
static void replay_units95(const std::string& path) {
    map89(path);
    need89(g_ui->game_st.eud_enabled95 && g_ui->st.units_container.allocation_limit==1700
           && g_ui->st.sprites_container.allocation_limit==2500, "Actual EUD map did not retain classic virtual pool limits");
    auto* marine=find89(UnitTypes::Terran_Marine,0);
    need89(marine && marine->index==0, "Authored first CUnit layout changed");
    std::vector<uint64_t> hashes;std::vector<uint8_t> saved;bool checkedMutation=false;
    for(int i=0;i<120;++i) {
        native_step();hashes.push_back(sync89());
        if(!checkedMutation && g_campaign->deaths[0][227] == 1) {
            checkedMutation=true;
            need89(marine->hp.raw_value==400*256+7,"Actual EUD trigger did not write CUnit HP");
            need89(marine->energy.raw_value==250*256+3,"Actual EUDX trigger did not write masked CUnit energy");
            need89(marine->main_order_timer==4&&marine->ground_weapon_cooldown==3&&marine->air_weapon_cooldown==2&&marine->spell_cooldown==1,"Actual EUD trigger did not write cooldown dword");
        }
        if(i==23)saved=save_game();
    }
    need89(checkedMutation&&g_campaign->deaths[0][227]==1&&g_campaign->deaths[0][226]>1,"Actual EUD CUnit condition did not drive preserved trigger progression");
    auto expected=world_bytes89();auto replay=native_replay::save();
    native_replay::open(replay.data(),replay.size());
    for(int i=0;i<120;++i){native_step();need89(sync89()==hashes[i],"EUD CUnit replay differs from recorded trigger mutations");}
    compare_world89(expected,"EUD CUnit replay final world differs");
    map89(path);restore_game(saved);for(int i=24;i<120;++i)native_step();
    compare_world89(expected,"EUD CUnit trigger save continuation differs");
    std::cout<<"PASS actual EUD/EUDX CUnit triggers, memory conditions, classic pool layout,120-frame exact replay and96-frame saved continuation\n";
}
static uint32_t counter95(uint32_t address) {
    if(address>=0x58a364u&&address<0x58a364u+228*48u){unsigned i=(address-0x58a364u)/4;return uint32_t(g_campaign->deaths[i%12][i/12]);}
    uint32_t value=0;need89(g_ui->eud95_read_dword(address,value),"Extended-owner projection target is not mapped");return value;
}
static void owners95(const std::string& base,const std::string& path) {
    // Independent1.16.1 counter addresses. These expectations do not call the
    // production projection helpers and cover every admitted owner, not only
    // the24records in the community Kerrigan map.
    std::map<uint32_t,uint32_t> birth,removal,loss,initial;
    std::vector<unsigned> owners;
    for(unsigned first:{96u,132u,168u})for(unsigned p=first;p<first+12;++p)owners.push_back(p);
    auto add=[](auto& values,uint32_t address,uint32_t amount){values[address]+=amount;};
    for(unsigned p:owners){
        for(auto field:std::vector<std::pair<uint32_t,uint32_t>>{
                {0x582324u+106u*48u,1},{0x582084u,1},{0x581f34u,1},
                {0x584de4u+106u*48u,1},{0x5821d4u,20},{0x5820b4u,1},{0x581f64u,1}}){
            add(birth,field.first+p*4,field.second);add(removal,field.first+p*4,0u-field.second);
        }
        add(birth,0x581f94u+p*4,1);add(birth,0x582024u+p*4,400);
        add(loss,0x581fc4u+p*4,1);add(loss,0x5820e4u+p*4,1);
        add(loss,0x58a364u+106u*48u+p*4,1);
    }
    map89(base);
    auto* cc=g_ui->get_unit_type(UnitTypes::Terran_Command_Center);
    need89(cc->supply_provided.raw_value==20&&cc->build_score==400&&(cc->group_flags&GroupFlags::Factory),"Original Command Center counter constants changed");
    for(const auto* values:{&birth,&removal,&loss})for(auto v:*values)initial[v.first]=counter95(v.first);
    auto neutralCounts=g_ui->st.unit_counts[11][UnitTypes::Terran_Command_Center];
    auto neutralCompleted=g_ui->st.completed_unit_counts[11][UnitTypes::Terran_Command_Center];
    auto neutralBuildings=g_ui->st.building_counts[11];auto neutralFactories=g_ui->st.factory_counts[11];
    auto assert_counters=[&](bool dead){for(auto v:initial){uint32_t expected=v.second+birth[v.first];if(dead)expected+=removal[v.first]+loss[v.first];
        if(counter95(v.first)!=expected){std::cerr<<"Owner counter mismatch 0x"<<std::hex<<v.first<<std::dec<<" expected="<<expected<<" actual="<<counter95(v.first)<<" dead="<<dead<<"\n";}
        need89(counter95(v.first)==expected,"Extended-owner counter projection differs from independent virtual table arithmetic");}};
    // Inspect authored creation before the loader's two setup updates. The
    // public game path intentionally performs those updates before frame zero.
    open_archive(3,path);auto chk=read_asset(3,"staredit/scenario.chk");
    game_load_functions initialLoad(g_ui->st);
    initialLoad.eud95_initial_kill=[](unit_t* u){g_campaign->on_kill_unit(u);};
    initialLoad.load_map_data(chk.data(),chk.size(),{},false);
    assert_counters(false);
    unsigned live=0;for(auto* u:ptr(g_ui->st.visible_units))if(u->map_owner){++live;need89(u->owner==11&&u->hp.raw_value==1&&g_ui->u_completed(u),"Extended owner leaked into native player index or HP-zero setup");
        need89((read95(g_ui->eud95_unit_pointer(u)+0x4c)&255u)==u->map_owner,"CUnit owner byte lost extended CHK owner");}
    need89(live==36,"Authored extended-owner fixture lost records");
    for(unsigned p=0;p<12;++p)for(unsigned r=0;r<3;++r){auto address=0x5821a4u+r*144+p*4;
        need89(uint32_t(g_ui->st.eud_supply_max95[p][r].raw_value)==400u+birth[address],"Supply-owner completion did not raise the matching race/player cap");}
    auto savedBirth=save_game();restore_game(savedBirth);assert_counters(false);
    for(unsigned i=0;i<120;++i)native_step();
    assert_counters(true);
    auto bornExpected=world_bytes89();restore_game(savedBirth);for(unsigned i=0;i<120;++i)native_step();
    compare_world89(bornExpected,"Extended-owner birth save continuation differs");
    map89(path);assert_counters(true);auto savedZero=save_game();
    std::vector<uint64_t> hashes;
    for(unsigned i=0;i<120;++i){native_step();hashes.push_back(sync89());}
    // Projection aliases can intentionally affect P12 aggregate counters, but
    // physical neutral unit and completed-unit counts must not leak36CCs.
    need89(g_ui->st.unit_counts[11][UnitTypes::Terran_Command_Center]==neutralCounts&&g_ui->st.completed_unit_counts[11][UnitTypes::Terran_Command_Center]==neutralCompleted,"Extended units polluted neutral Command Center counters");
    need89(g_ui->st.building_counts[11]==neutralBuildings&&g_ui->st.factory_counts[11]==neutralFactories,"Extended units polluted neutral aggregate counters");
    live=0;for(auto* u:ptr(g_ui->st.visible_units))if(u->map_owner)++live;need89(!live,"Zero-HP supply records did not finish native burning death");
    auto expected=world_bytes89();auto replay=native_replay::save();native_replay::open(replay.data(),replay.size());
    for(unsigned i=0;i<120;++i){native_step();need89(sync89()==hashes[i],"Extended-owner replay diverged during natural destruction");}
    compare_world89(expected,"Extended-owner replay world differs");
    map89(path);restore_game(savedZero);for(unsigned i=0;i<120;++i)native_step();compare_world89(expected,"Extended-owner frame-zero save continuation differs");
    need89(!g_ui->eud95_supply_record95(UnitTypes::Terran_Command_Center,95,28,3,0,0,0,0,0,0),"Unmapped extended owner admitted");
    need89(!g_ui->eud95_supply_record95(UnitTypes::Terran_Command_Center,96,28,3,1,0,0,0,0,0),"Active extended-owner Command Center admitted");
    need89(!g_ui->eud95_supply_record95(UnitTypes::Terran_Command_Center,96,28,3,0,16,0,0,0,0),"Invincible extended-owner Command Center admitted");
    need89(!g_ui->eud95_supply_record95(UnitTypes::Terran_Barracks,96,28,3,0,0,0,0,0,0),"Different extended-owner building admitted");
    std::cout<<"PASS36authored extended owners: exact birth/removal/death table projection, all race/player caps, no native-owner indexing,120-frame replay and birth-save continuation\n";
}
int main(int argc, char** argv) {
    try {
        need89(argc == 6, "usage native_eud_unit95 CORE SETTINGS_MAP EUD_MAP OWNER_BASE OWNER_MAP");
        core89(argv[1]); map89(argv[2]);
        // Direct adapter tests retain the normal fixture and isolate classic
        // address-space capacity without making a non-EUD map into an EUD map.
        g_ui->st.units_container.allocation_limit = 1700;
        g_ui->st.sprites_container.allocation_limit = 2500;
        g_ui->st.images_container.allocation_limit = 5000;
        g_ui->st.orders_container.allocation_limit = 2000;
        auto* marine = find89(UnitTypes::Terran_Marine, 0);
        auto* probe = find89(UnitTypes::Protoss_Probe, 0);
        need89(marine && probe, "Fixture units missing");
        auto marineId = g_ui->get_unit_id(marine), probeId = g_ui->get_unit_id(probe);
        const uint32_t p = g_ui->eud95_unit_pointer(marine);
        const uint32_t target = g_ui->eud95_unit_pointer(probe);
        need89(p == 0x59cca8 + 336 * marine->index, "CUnit address uses allocation order instead of physical slot");
        need89(g_ui->eud95_unit_from_pointer(p) == marine && !g_ui->eud95_unit_from_pointer(p+1), "CUnit pointer validation");
        need89(!g_ui->eud95_unit_from_pointer(0x6283e8), "Unit table end aliases another table");
        need89(read95(p+8) == uint32_t(marine->hp.raw_value), "HP fixed-point read");
        need89(read95(p+0x64) == 0, "Unit type read");
        need89((read95(p+0x4c)&255) == 0, "Owner byte read");
        const int savedCloak=marine->cloak_counter,savedMovement=marine->movement_state;
        marine->cloak_counter=3;marine->movement_state=movement_states::UM_TerrainSlide;
        need89(read95(p+0x94)==(0x23030000u|unsigned(UnitTypes::Terran_Marine)),"CUnit button set/cloak counter/movement byte packing");
        need89(!g_ui->eud95_write_unit_dword(p+0x94,228,65535),"Read-only unit button set accepted persistent mutation");
        uint32_t structural=0;need89(g_campaign->eud95_readonly_dword(p+0x94,structural)&&structural==read95(p+0x94),"CUnit94 missing from restored-read projection");
        auto priorWrites=g_ui->st.eud95.writes,priorReads=g_ui->st.eud95.reads;
        g_campaign->eud95_write(p+0x94,0);need89(g_campaign->eud95_read(p+0x94)==0&&read95(p+0x94)==structural,"Legacy button/movement read mutated native state");
        g_campaign->eud95_write(p+0x94,structural);need89(g_campaign->eud95_read_shadow.empty(),"Legacy button/movement reader did not restore exact dword");
        g_ui->st.eud95.writes=priorWrites;g_ui->st.eud95.reads=priorReads;marine->cloak_counter=savedCloak;marine->movement_state=savedMovement;

        auto before = world_bytes89(); auto hash = sync89(); auto poolSize = g_ui->st.units_container.size;
        auto memory = image95(*g_ui);
        need89(world_bytes89() == before && sync89() == hash && g_ui->st.units_container.size == poolSize, "Reading EUD memory mutates deterministic state");
        auto copy = copy_state(g_ui->st); state_functions copied(copy);
        need89(image95(copied) == memory, "Virtual unit pointers or fields differ in state copy");
        // Every free node, including not-yet-allocated native chunks, forms a
        // bounded retail-style list ending in null without sentinel leakage.
        uint32_t free = read95(0x628438), previous = 0; std::set<uint32_t> freeSeen;
        while (free) {
            need89(freeSeen.insert(free).second && freeSeen.size() <= 1700, "Free unit virtual list cycles");
            need89(read95(free) == previous, "Virtual free previous link mismatch");
            need89(!read95(free+0xc) && !read95(free+0x4c), "Inactive unit exposes stale native fields");
            previous = free; free = read95(free+4);
        }
        need89(freeSeen.size() + read95(0x6283f0) == 1700, "Virtual free and active pools do not cover1700slots");
        auto next = read95(0x628438);
        auto* created = g_ui->create_initial_unit(g_ui->get_unit_type(UnitTypes::Terran_Wraith), {700,700}, 0);
        need89(created && g_ui->eud95_unit_pointer(created) == next, "Next-unit pointer did not predict native allocation");
        need89(read95(0x628438) != next, "Next free unit root did not advance");

        // Fixed-point counters deliberately allow values above DAT maxima.
        write95(p+8, 400*256+7); need89(marine->hp.raw_value == 400*256+7, "EUD HP was clamped");
        write95(p+0x60, 600*256+17); need89(marine->shield_points.raw_value == 600*256+17, "EUD shield value was clamped");
        auto low = read95(p+0xa0)&0xffffu;
        write95(p+0xa0, (250*256+3u)<<16, 0xffff0000u);
        need89(marine->energy.raw_value == 250*256+3 && (read95(p+0xa0)&0xffffu)==low, "Energy byte packing touched build queue");
        write95(p+0x54, 0x01020304u); need89(marine->main_order_timer==4 && marine->ground_weapon_cooldown==3 && marine->air_weapon_cooldown==2 && marine->spell_cooldown==1, "Cooldown byte order");
        write95(p+0x54, 255u<<8, 0x0000ff00u); need89(read95(p+0x54)==0x0102ff04u, "Masked cooldown write touched adjacent bytes");
        write95(p+0x5c, target); need89(marine->order_target.unit==probe, "Target virtual pointer not resolved");
        auto unchanged = world_bytes89();
        need89(!g_ui->eud95_write_unit_dword(p+0x5c,target+4,0xffffffffu), "Misaligned unit pointer accepted");
        need89(world_bytes89()==unchanged, "Rejected target write partially changed state");
        auto oldColor=marine->sprite->owner;
        auto oldCount=g_ui->st.unit_counts[0][UnitTypes::Terran_Marine];
        write95(p+0x4c,6,0xffu);
        need89(marine->owner==6 && marine->sprite->owner==oldColor && g_ui->st.unit_counts[0][UnitTypes::Terran_Marine]==oldCount-1, "Typed owner mutation broke counts or changed sprite color");
        unchanged=world_bytes89();
        need89(!g_ui->eud95_write_unit_dword(p+0x4c,0xffff00ffu,0xffffffffu), "Invalid owner/order accepted");
        need89(world_bytes89()==unchanged, "Invalid owner/order write was not atomic");
        write95(p+0x4c,0,0xffu);
        uint32_t sprite=read95(p+0xc);
        write95(sprite+8,7u<<16,0x00ff0000u);
        need89(marine->owner==0 && marine->sprite->owner==7, "Sprite color changed gameplay owner");
        need89(read95(sprite+20)==read95(p+0x28), "CUnit/CSprite positions disagree");
        write95(p+0x28,720u|(736u<<16));
        need89(marine->position==xy(720,736) && marine->sprite->position==xy(720,736), "Position write did not update sprite and spatial lookup");
        { auto spatial=g_ui->find_units({{719,735},{721,737}}); bool found=false;
          for (auto* n:spatial) if(n==marine)found=true;
          need89(found,"Position write lost spatial index"); }
        write95(p+0xdc,0x04000000u,0x04000000u); need89(g_ui->u_invincible(marine),"Invincibility bit write");
        unchanged=world_bytes89();
        need89(!g_ui->eud95_write_unit_dword(p+0xdc,0x40u,0x40u),"Structural loaded flag accepted without cargo linkage");
        need89(world_bytes89()==unchanged,"Rejected structural write changed state");
        uint32_t dummy=0;
        need89(!g_ui->eud95_read_unit_dword(0x11111110u,dummy),"Unknown address fabricated");
        need89(!g_ui->eud95_write_unit_dword(read95(0x628438)+8,99,0xffffffffu),"Inactive slot write silently accepted");
        auto modified=image95(*g_ui); auto saved=save_game(); restore_game(saved);
        marine=g_ui->get_unit(marineId);probe=g_ui->get_unit(probeId);
        need89(marine&&probe&&image95(*g_ui)==modified,"CUnit memory changed after save restore");
        need89(marine->order_target.unit==probe,"Saved virtual target became dangling");
        auto resumed=save_game(); for(int i=0;i<90;i++)native_step(); auto expected=world_bytes89();
        restore_game(resumed);for(int i=0;i<90;i++)native_step();compare_world89(expected,"CUnit EUD mutations diverged after save continuation");
        // Recycled objects cannot expose stale prior occupant HP/color/targets.
        auto* wraith=g_ui->get_unit(g_ui->eud95_unit_from_pointer(next)?g_ui->get_unit_id(g_ui->eud95_unit_from_pointer(next)):unit_id{});
        if(wraith){g_ui->kill_unit(wraith);for(int i=0;i<120;i++)native_step();}
        auto deadSnapshot=image95(*g_ui);auto afterDeath=save_game();restore_game(afterDeath);
        need89(image95(*g_ui)==deadSnapshot,"Recycled/free unit memory depends on unsaved stale fields");
        replay_units95(argv[3]);
        owners95(argv[4],argv[5]);
        close_game();std::cout<<"PASS EUD95 CUnit/CSprite reads, masks, safe mutations, classic pointers/free-list, rejected writes, statecopy and exact save continuation; checks="<<checks89<<"\n";return 0;
    } catch(const std::exception& e) {std::cerr<<"FAIL "<<e.what()<<"\n";return 1;}
}
