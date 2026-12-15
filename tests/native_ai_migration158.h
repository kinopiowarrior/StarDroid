// Shared typed-state witness compiled against genuine157 and candidate158.
static void migration_init158() {
    close_game();open_archive(3,"app/src/main/assets/native/weave.scx");
    int races[8]={1,1},slots[8]={1,2};
    configured_init(640,480,0,races,slots,3,true,false,false);
    g_ui->competitive=false;g_ui->rep_on=false;
}
static std::string migration_state158() {
    std::ostringstream s;auto& a=*g_campaign;
    s<<a.st.current_frame<<' '<<a.ai_clock<<' '<<a.melee_ai<<' '<<a.melee_ai_level<<' '<<g_ui->paused<<'\n';
    for(int owner=0;owner<8;++owner) {
        s<<a.st.current_minerals[owner]<<' '<<a.st.current_gas[owner]<<'\n';
        for(int type=0;type<228;++type)s<<a.st.unit_counts[owner][UnitTypes(type)]<<' '
            <<a.st.completed_unit_counts[owner][UnitTypes(type)]<<' ';
        s<<'\n';const auto& p=a.region_policy112s[owner];
        s<<p.attack_phase<<' '<<p.attack_town<<' '<<p.target_region<<' '<<p.staging_region<<' '
            <<p.started<<' '<<p.last_progress<<' '<<p.target.x<<' '<<p.target.y<<' '
            <<p.staging.x<<' '<<p.staging.y<<' '<<p.target_unit.raw_value<<'\n';
        for(size_t town=0;town<=a.extra_towns[owner].size();++town) {
            const auto& t=a.ai_town(owner,int(town));
            s<<t.active<<' '<<t.center.x<<' '<<t.center.y<<' '<<t.attackers.size()<<' ';
            for(auto id:t.attackers)s<<id.raw_value<<' ';s<<'\n';
            for(int n:t.wave)s<<n<<' ';s<<'\n';
        }
    }
    s<<a.threads.size()<<'\n';
    for(const auto& t:a.threads)s<<t.owner<<' '<<t.pc<<' '<<t.wake<<' '<<t.file<<' '
        <<t.town_index<<' '<<t.done<<'\n';
    return s.str();
}
#ifndef AI158_LEGACY_WRITER
static void migration_regressions158(const std::string& directory) {
    for(const std::string label:{"original157","active-wave157"}) {
        migration_init158();
        std::ifstream in(directory+"/"+label+".sav",std::ios::binary);
        need89(bool(in),"Missing genuine157 migration save");
        std::vector<uint8_t> old((std::istreambuf_iterator<char>(in)),{});
        uint64_t schema=0;for(unsigned i=0;i<8;++i)schema|=uint64_t(old.at(8+i))<<(8*i);
        need89(schema==22,"Migration fixture is not genuine schema22");
        std::ifstream state(directory+"/"+label+".txt");
        need89(bool(state),"Missing genuine157 typed-state witness");
        const std::string expected((std::istreambuf_iterator<char>(state)),{});
        // Host pause is not a serialized simulation field. Load while paused,
        // matching the genuine writer's capture, then unpause each replay.
        g_ui->paused=true;restore_game(old);
        need89(migration_state158()==expected,"Schema22 import changed recorded typed game/AI state");
        for(const auto& owner:g_campaign->assaults158)need89(owner.empty(),"Schema22 imported fabricated retired assaults");
        if(label=="active-wave157")need89(g_campaign->region_policy112s[1].attack_phase==1
            &&!g_campaign->towns[1].attackers.empty(),"Schema22 import discarded its existing active wave");
        auto upgraded=save_game();schema=0;
        for(unsigned i=0;i<8;++i)schema|=uint64_t(upgraded.at(8+i))<<(8*i);
        need89(schema==23,"Imported schema22 save did not upgrade to schema23");
        g_ui->paused=false;std::vector<uint64_t> hashes;
        for(int i=0;i<240;++i){native_step();hashes.push_back(sync89());}
        for(auto* bytes:{&old,&upgraded}) {
            g_ui->paused=true;restore_game(*bytes);need89(migration_state158()==expected,"Repeated legacy/current import changed typed state");
            g_ui->paused=false;
            for(int i=0;i<240;++i){native_step();need89(sync89()==hashes[i],"Legacy/current continuation hashes diverged");}
        }
        std::cout<<"PASS genuine157 schema22 "<<label<<": typed state preserved, empty new groups, "
            "schema23 upgrade and3x240 deterministic continuation frames\n";
    }
}
#endif
