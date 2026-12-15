// Exercise both directions without executing a unit with a temporary DAT layout.
static void layout97(const std::string& map,bool expect_failure=false) {
    unsigned failures=0;
    const std::array<unit_type_t::flags_t,4> flags{{unit_type_t::flag_worker,unit_type_t::flag_building,unit_type_t::flag_resource,unit_type_t::flag_powerup}};
    for(auto flag:flags) {
        map95(map);g_campaign->eud95_initialize();auto& c=*g_campaign;
        const uint32_t address=0x664080u,original=c.eud95_read(address);auto saved=save_game();auto world=world95();auto hash=sync95();
        c.eud95_write(address,original^uint32_t(flag));
        if(!expect_failure&&flag==unit_type_t::flag_resource) {
            const auto overlays=c.st.eud95.dat_overrides;const auto writes=c.st.eud95.writes;
            rejects95([&]{save_game();},"Uninitialized resource union list was serialized");
            need95(c.st.eud95.dat_overrides==overlays&&c.st.eud95.writes==writes,"Rejected live list changed canonical EUD state");
        }
        try{restore_game(saved);}catch(const std::exception& error){
            if(!expect_failure)throw;std::cout<<"REPRO flag "<<uint32_t(flag)<<": "<<error.what()<<'\n';++failures;continue;
        }
        need95(world95()==world&&sync95()==hash&&uint32_t(c.get_unit_type(UnitTypes::Terran_Marine)->flags)==original,
            "Restoring before a DAT layout edit changed the original world");
    }
    if(expect_failure){need95(failures>0,"Candidate-DAT layout hazard did not reproduce");return;}
    // Real native initialization matters for union members such as a resource's
    // intrusive gather-list sentinel. Never invent those by retagging a Marine.
    const std::array<UnitTypes,4> types{{UnitTypes::Protoss_Probe,UnitTypes::Terran_Supply_Depot,UnitTypes::Resource_Mineral_Field,UnitTypes::Powerup_Flag}};
    for(unsigned i=0;i<types.size();++i) {
        map95(map);g_campaign->eud95_initialize();auto& c=*g_campaign;
        auto* unit=c.create_completed_unit(c.get_unit_type(types[i]),{512,768},i>=2?11:0);
        need95(unit!=nullptr,"Cannot initialize native DAT layout fixture");
        const uint32_t address=0x664080u+unsigned(types[i])*4u,original=c.eud95_read(address);
        need95((original&uint32_t(flags[i]))!=0,"Native layout fixture lacks its expected DAT flag");
        auto saved=save_game();auto world=world95();auto hash=sync95();
        c.eud95_write(address,original&~uint32_t(flags[i]));auto edited=save_game();auto edited_world=world95();auto edited_hash=sync95();
        restore_game(saved);need95(world95()==world&&sync95()==hash,"Native DAT layout failed to restore before an edit");
        restore_game(edited);need95(world95()==edited_world&&sync95()==edited_hash,"Saved DAT layout payload decoded using current future flags");
        restore_game(saved);need95(world95()==world&&sync95()==hash,"Repeated DAT layout rewind changed the original world");
    }
    map95(map);g_campaign->eud95_initialize();auto& c=*g_campaign;
    auto* resource=c.create_completed_unit(c.get_unit_type(UnitTypes::Resource_Mineral_Field),{512,768},11);
    unit_t* worker=nullptr;for(auto* unit:ptr(c.st.player_units[0]))if(c.ut_worker(unit)){worker=unit;break;}
    need95(resource&&worker,"Missing native intrusive-list fixture");auto clean=save_game();const auto stable=world95();
    resource->building.resource.gather_queue.push_back(*worker);worker->worker.gather_link.second=worker;
    rejects95([&]{save_game();},"Cyclic live resource list was serialized");restore_game(clean);
    need95(world95()==stable,"Rejected cyclic list prevented clean snapshot restore");
    std::cout<<"PASS candidate DAT layout rewind and bounded invalid/cyclic list rejection\n";
}
