// Native save, AI continuation and virtual map-trigger diagnostic regressions.
#define main historical_ai_regression
#include "native_hard_ai193.cpp"
#undef main
#include <fstream>
using Bytes=std::vector<uint8_t>;

static void insist(bool ok,const std::string& why) { if(!ok) throw std::runtime_error(why); }

static void test_save_validation(const std::string& data, const char* map, const char* old_save, const char* save195, const char* save196, const char* save197, const char* save199) {
    open_archive(0,data+"/StarDat.mpq");
    open_archive(1,data+"/BrooDat.mpq");
    open_archive(2,data+"/patch_rt.mpq");
    open_archive(3,map);
    int races[8]={1,2},controllers[8]={1};
    configured_init(640,480,0,races,controllers,2,true,false,false);
    for(int i=0;i<24;++i) native_step();
    const int frame=g_ui->st.current_frame;
    const Bytes good=save_game();
    insist(good.size()>512 && good.at(8)==33 && g_ui->st.updated_rules200 && g_ui->st.updated_rules198 && g_ui->st.updated_opponents196 && g_ui->st.updated_rules197,"Expected a schema 33 fixture");
    Bytes roundtrip=good;
    restore_game(roundtrip);
    insist(g_ui->st.current_frame==frame,"Clean restore lost frame");
    if (old_save) {
        std::ifstream file(old_save, std::ios::binary);
        insist(bool(file), "Missing genuine 1.9.13 save");
        Bytes previous{std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>()};
        insist(previous.size() > 512 && previous[8] == 28, "Expected 1.9.13 schema 28");
        restore_game(previous);
        insist(g_ui->st.current_frame == frame && g_ui->st.eud95.first_recovery_frame195 == -1 && !g_ui->st.updated_opponents196,
            "Prior save lost its frame or invented a fault");
        restore_game(roundtrip);
        std::cout << "PASS 1.9.13 schema 28 loaded with legacy opponent rules and returned to 33\n";
    }
    if (save195) {
        std::ifstream input(save195,std::ios::binary);
        Bytes previous{std::istreambuf_iterator<char>(input),std::istreambuf_iterator<char>()};
        insist(previous.size()>512 && previous[8]==29,"Expected a genuine schema 29 save");
        restore_game(previous);
        insist(!g_ui->st.updated_opponents196,"Schema 29 selected newer trigger rules");
        auto migrated=save_game();
        insist(migrated[8]==33,"Migrated save version");
        restore_game(roundtrip);
        insist(g_ui->st.updated_opponents196,"Fresh game did not restore modern trigger rules");
        restore_game(migrated);
        insist(!g_ui->st.updated_opponents196,"Resaving a schema 29 game changed its trigger rules");
        restore_game(roundtrip);
        std::cout<<"PASS schema 29 continued with legacy rules through schema 33 resave and restore\n";
    }
    if (save196) {
        std::ifstream file(save196, std::ios::binary);
        Bytes old{std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>()};
        insist(old.size() > 512 && old[8] == 30, "Expected a genuine 1.9.15 save");
        restore_game(old);
        insist(g_ui->st.updated_opponents196 && !g_ui->st.updated_rules197, "Schema 30 lost its simulation rules");
        Bytes migrated = save_game();
        restore_game(roundtrip);
        insist(g_ui->st.updated_rules197, "Fresh save lost the build 197 rules");
        restore_game(migrated);
        insist(migrated[8] == 33 && !g_ui->st.updated_rules197, "Resaving changed the older simulation rules");
        restore_game(roundtrip);
        std::cout << "PASS genuine 1.9.15 save retained its simulation rules across a schema 33 resave\n";
    }
    if (save197) {
        std::ifstream file(save197,std::ios::binary);
        Bytes previous{std::istreambuf_iterator<char>(file),std::istreambuf_iterator<char>()};
        insist(previous.size()>512 && previous[8]==31,"Expected a genuine 1.9.16 save");
        restore_game(previous);
        insist(g_ui->st.updated_rules197 && !g_ui->st.updated_rules198,"1.9.16 save lost its original rules");
        Bytes migrated=save_game(); restore_game(roundtrip);
        insist(g_ui->st.updated_rules198,"Fresh save lost build 198 rules");
        restore_game(migrated);
        insist(migrated[8]==33 && !g_ui->st.updated_rules198,"Older rules changed after a resave");
        restore_game(roundtrip);
        std::cout<<"PASS genuine 1.9.16 save retained its rules after a schema 33 resave\n";
    }
    if (save199) {
        std::ifstream input(save199, std::ios::binary);
        Bytes previous{std::istreambuf_iterator<char>(input), std::istreambuf_iterator<char>()};
        insist(previous.size() > 512 && previous[8] == 32, "Expected a genuine 1.9.18 schema 32 save");
        g_ui->st.updated_rules200 = false;
        restore_game(previous);
        insist(g_ui->st.current_frame == frame && g_ui->st.updated_opponents196 && g_ui->st.updated_rules197 &&
            g_ui->st.updated_rules198 && g_ui->st.updated_rules200, "1.9.18 continuation lost its rules or failed to enable the new Land rule");
        native_step();
        Bytes migrated = save_game();
        insist(migrated[8] == 33 && g_ui->st.current_frame == frame + 1, "1.9.18 save failed to advance and migrate");
        g_ui->st.updated_rules200 = false;
        restore_game(migrated);
        insist(g_ui->st.current_frame == frame + 1 && g_ui->st.updated_rules200 && save_game() == migrated,
            "Schema 33 resave changed the continued game");
        restore_game(roundtrip);
        std::cout << "PASS genuine 1.9.18 schema 32 save adopted the new Land rule, advanced and restored byte-identically under schema 33\n";
    }
    g_ui->st.updated_rules200 = false;
    Bytes legacy_land = save_game();
    restore_game(roundtrip);
    insist(g_ui->st.updated_rules200, "Fresh save lost its Land rule");
    restore_game(legacy_land);
    insist(!g_ui->st.updated_rules200, "Schema 33 restore failed to retain a saved false Land rule");
    native_step();
    Bytes continued = save_game();
    restore_game(roundtrip);
    restore_game(continued);
    insist(!g_ui->st.updated_rules200 && g_ui->st.current_frame == frame + 1 && save_game() == continued,
        "False Land rule did not survive a second save and restore");
    restore_game(roundtrip);
    std::cout << "PASS schema 33 preserved the explicitly disabled Land rule through continued play and resave\n";
    const Bytes baseline=save_game();
    int cases=0;
    auto rejected=[&](std::string label,Bytes bytes,bool envelope){
      if(envelope){
        auto h=native_save::hash_bytes(bytes.data(),bytes.size()-8);
        for(int j=0;j<8;++j)bytes.at(bytes.size()-8+j)=uint8_t(h>>(8*j));
      }
      std::string message;
      try {restore_game(bytes);}catch(const std::exception& e){message=e.what();}
      insist(!message.empty(),"Accepted "+label);
      insist(g_ui->st.current_frame==frame && baseline==save_game(),"Changed running match on "+label);
      std::cout<<"PASS "<<label<<" | "<<message<<"\n";++cases;
    };
    rejected("empty file",{},false);
    rejected("short envelope",Bytes(good.begin(),good.begin()+39),false);
    rejected("truncated checksum",Bytes(good.begin(),good.end()-1),false);
    rejected("truncated header",Bytes(good.begin(),good.begin()+40),true);
    rejected("truncated world",Bytes(good.begin(),good.begin()+512),true);
    for(auto version:{0,34}){
      auto b=good;b[8]=version;rejected("unsupported schema "+std::to_string(version),std::move(b),true);
    }
    auto b=good;b[0]^=1;rejected("wrong magic",std::move(b),true);
    b=good;b[16]^=1;rejected("asset identity",std::move(b),true);
    b=good;b[24]=2;rejected("invalid campaign boolean",std::move(b),true);
    b=good;b[40]=2;rejected("invalid teams boolean",std::move(b),true);
    b=good;b[112]=2;rejected("invalid opponents boolean",std::move(b),true);
    b=good;b[120]=2;rejected("invalid rules boolean",std::move(b),true);
    b=good;b[128]=2;rejected("invalid build 198 rules boolean",std::move(b),true);
    insist(good.at(136) == 1 && legacy_land.at(136) == 0, "Expected the serialized Land flag at offset 136");
    b=good;b[136]=2;rejected("invalid build 200 Land boolean",std::move(b),true);
    b=good;b.insert(b.end()-8,8,0);rejected("trailing body",std::move(b),true);
    native_step();insist(g_ui->st.current_frame>frame,"Live match failed to continue");
    std::cout<<"PASS clean schema 33 restore, "<<cases<<" isolated rejections and continued simulation\n";
}
static uint64_t world_hash() {
    bool prev=net_active;net_active=true;const auto h=net_hash();net_active=prev;return h;
}
static void save_audit(const std::string& map) {
    setup(map,1);
    auto& ai=*g_campaign;ai.melee_ai_level=3;
    add(U::Terran_Command_Center,0,{1600,1200});add(U::Terran_Command_Center,1,{256,256});
    auto* marine=add(U::Terran_Marine,1,{352,320});
    auto* scv=add(U::Terran_SCV,1,{320,320});
    auto* field=add(U(176),11,{448,320});ai.set_unit_resources(field,841);
    ai.st.current_minerals[1]=313;ai.st.current_gas[1]=127;
    ai.st.tiles[ai.tile_index(field->position)].explored &= ~2u;
    ai.ai_mine(1);
    ai.towns[1].nuke_rate=5;
    auto* enemy=add(U::Terran_Marine,0,{1200,1200});
    campaign_ai::assault158 group;
    group.target=enemy->position;group.target_unit=ai.get_unit_id(enemy);group.units.push_back(ai.get_unit_id(marine));
    group.last_progress=ai.ai_clock;ai.assaults158[1].push_back(group);
    const auto field_id=ai.get_unit_id(field),scv_id=ai.get_unit_id(scv),enemy_id=ai.get_unit_id(enemy);
    for (int number:{0,1,63}){
        auto& pending=ai.pending_spending112[1];pending.clear();
        for (int i=0;i<number;++i) pending.push_back({i,1,255-i});
        const auto h=world_hash();const auto rng=ai.st.lcg_rand_state;
        auto bytes=save_game();
        bool same=world_hash()==h && rng==ai.st.lcg_rand_state && bytes==save_game();
        // Codec restore mutates in place; keep references/IDs outside this loop.
        restore_game(bytes);
        auto& got=g_campaign->pending_spending112[1];
        int records=0;for(int i=0;i<int(got.size());++i)
            if(got[i].type==i&&got[i].amount==1&&got[i].priority==255-i)++records;
        require(records==number && int(got.size())==number && same && h==world_hash(),
            "Save altered AI state or failed to restore spending queue");
    }
    ai.pending_spending112[1]={{0,1,70},{1,1,62},{5,1,155}};
    auto before=world_hash();
    const auto rng=ai.st.lcg_rand_state;
    auto snap=save_game();auto next=save_game();
    require(world_hash()==before && snap==next && ai.st.lcg_rand_state==rng, "Save mutated world");
    std::vector<uint64_t> trace;
    for(int i=0;i<120;++i){native_step();trace.push_back(world_hash());}
    restore_game(snap);auto& restored=*g_campaign;
    require(restored.pending_spending112[1].size()==3 &&
        restored.pending_spending112[1][2].priority==155 &&
        restored.st.current_minerals[1]==313 && restored.st.current_gas[1]==127 &&
        restored.get_unit(field_id)->building.resource.resource_count==841 &&
        restored.get_unit(scv_id)->order_target.unit==restored.get_unit(field_id) &&
        restored.assaults158[1][0].target_unit==enemy_id && restored.towns[1].nuke_rate==5 &&
        world_hash()==before, "Restored AI targets, funds or priority differ");
    int count=0;for(int i=0;i<120;++i){native_step();if(trace[i]==world_hash())++count;}
    require(count==120,"AI continuation differs");
    std::cout<<"AI continuation "<<count<<"/120 frame hashes\n";
}

static void test_eud_trace() {
        int races[8]={1,1},controllers[8]={1};
        configured_init(640,480,0,races,controllers,0,true,false,false,nullptr,false,false,true);
        if (!g_campaign || !g_ui->game_st.eud_enabled95) throw std::runtime_error("Control map did not enter EUD mode");
        auto& sim=*g_campaign;
        sim.eud95_initialize();
        for (int i=0;i<9;i++) native_step();
        if(sim.st.current_frame != 9) throw std::runtime_error("Fixture failed to advance nine frames");
        sim.eud95_write(0x58a364,7);
        if(sim.eud95_read(0x58a364)!=7) throw std::runtime_error("Represented death counter failed");
        for (const auto address : {0x629c90u, 0x12345678u}) {
            for (bool write : {false,true}) {
                try {
                    if(write)sim.eud95_write(address,0);
                    else (void)sim.eud95_read(address);
                    throw std::runtime_error("Unexpectedly accepted unknown game address");
                } catch(const bwgame::campaign_ui::eud109_unsupported_memory& fault) {
                    if(fault.address!=address||fault.write!=write) throw std::runtime_error("Incorrect access details");
                    const char* reason = address==0x629c90u ? "Unimplemented classic table: draw-order buckets" : "Unmapped address";
                    require(std::string(fault.what()).find(reason)!=std::string::npos, "Incorrect EUD region classification");
                    std::cout<<fault.what()<<"\n";
                }
            }
        }
        auto& e=sim.st.eud95;e.options109=1;
        sim.eud109_recover(5,0x629c90);
        for (int i=0;i<3;i++) native_step();
        sim.eud109_recover(7,0x12345678);
        if(e.recovered109!=2 || e.last_recovery_address109!=0x12345678u || e.last_recovery_kind109!=7)
            throw std::runtime_error("Unexpected recovery bookkeeping");
        auto checkpoint = save_game();
        restore_game(checkpoint);
        const auto& state = g_ui->st.eud95;
        require(state.first_recovery_frame195==9 && state.first_recovery_kind195==5 &&
            state.first_recovery_address195==0x629c90u && state.recovered109==2,
            "First recovered map error did not survive save/load");
        std::cout << "PASS first EUD fault retained through schema 33 save/load\n";
}

int main(int argc, char** argv) {
    try {
        require(argc >= 5 && argc <= 10, "Pass core data, Weave, gameplay113-stopped.scx, EUD control, and optionally schema-28, schema-29, schema-30, schema-31 and schema-32 Weave saves");
        test_save_validation(argv[1], argv[2], argc >= 6 ? argv[5] : nullptr, argc >= 7 ? argv[6] : nullptr, argc >= 8 ? argv[7] : nullptr, argc >= 9 ? argv[8] : nullptr, argc >= 10 ? argv[9] : nullptr);
        close_game();
        save_audit(argv[3]);
        close_game();
        open_archive(3, argv[4]);
        test_eud_trace();
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "FAIL " << e.what() << "\n";
        return 1;
    }
}
