#define main retained_save95_main
#include "native_eud_save101_base.cpp"
#undef main
#include "eud97_legacy_digest.h"
#include "eud_layout97_checks.h"
#include "eud98_legacy_digest.h"
#include "eud99_legacy_digest.h"
#include "eud99_colors_checks.h"
#include "eud100_legacy_digest.h"
#include "eud101_legacy_digest.h"
#include "eud102_legacy_digest.h"

static void scout96(const std::string& map){
    map95(map);need95(!g_ui->game_st.eud_enabled95,"AI operand fixture unexpectedly enables EUD memory");
    auto program=[&](unsigned file,std::initializer_list<uint8_t> code,uint32_t id){
        a_vector<uint8_t> bytes(4);bytes.insert(bytes.end(),code.begin(),code.end());
        const uint32_t table=uint32_t(bytes.size());for(unsigned i=0;i<4;++i)bytes[i]=uint8_t(table>>(8*i));
        auto word=[&](uint32_t value){for(unsigned i=0;i<4;++i)bytes.push_back(uint8_t(value>>(8*i)));};
        word(id);word(4);if(!file){word(0);word(0);}word(0);g_campaign->scripts[file]=std::move(bytes);
    };
    for(unsigned file=0;file<2;++file){
        g_campaign->scripts={};g_campaign->threads.clear();g_campaign->spawned.clear();g_campaign->ai_error.clear();g_campaign->ai_clock=100;
        g_ui->st.current_minerals[0]=111;g_ui->st.current_gas[0]=222;
        const uint32_t id=0x41363949u+file*0x01000000u;
        // Operand bytes deliberately equal create_unit: treating them as
        // opcodes would mutate the world or desynchronize subsequent reads.
        program(file,{74,108,108,2,5,0,82,36},id);g_campaign->ai_start(0,id,0);
        need95(g_campaign->threads.size()==1,"AI test script did not enter its real index");
        g_campaign->ai_run(g_campaign->threads[0]);auto& t=g_campaign->threads[0];
        need95(!t.done&&t.pc==10&&t.wake==105&&g_campaign->ai_error.empty(),"scout_with did not consume its WORD and reach wait");
        need95(g_ui->st.current_minerals[0]==111&&g_ui->st.current_gas[0]==222,"Inert scout command executed an operand as an opcode");
        auto waiting=save_game();g_campaign->ai_clock=105;g_campaign->ai_run(g_campaign->threads[0]);
        need95(g_campaign->threads[0].done&&g_ui->st.current_minerals[0]==2111&&g_ui->st.current_gas[0]==2222,"Following native AI instruction did not execute");
        auto completed=world95();auto completed_hash=sync95();restore_game(waiting);
        need95(g_campaign->threads.size()==1&&!g_campaign->threads[0].done&&g_campaign->threads[0].wake==105,"AI wait state changed during restore");
        g_campaign->ai_clock=105;g_campaign->ai_run(g_campaign->threads[0]);
        need95(world95()==completed&&sync95()==completed_hash,"AI continuation after scout_with changed across save restore");
        g_campaign->threads.clear();g_campaign->ai_error.clear();program(file,{74,108},id);g_campaign->ai_start(0,id,0);
        g_campaign->ai_run(g_campaign->threads[0]);need95(g_campaign->threads[0].done&&!g_campaign->ai_error.empty(),"Truncated scout WORD operand was silently accepted");
        g_campaign->threads.clear();g_campaign->ai_error.clear();program(file,{255,36},id);g_campaign->ai_start(0,id,0);
        g_campaign->ai_run(g_campaign->threads[0]);need95(g_campaign->threads[0].done&&g_campaign->ai_error.find("unsupported command")!=a_string::npos,"Unknown AI opcode was silently accepted");
    }
    std::cout<<"PASS documented inert AI74 operand decoding, native continuation and saved thread replay\n";
}

static void defence96(const std::string& map){
    map95(map);g_campaign->scripts={};g_campaign->threads.clear();g_campaign->spawned.clear();g_campaign->ai_error.clear();
    g_campaign->extra_towns[0].push_back({});
    auto run=[&](int owner,std::initializer_list<uint8_t> code,int town=0){
        a_vector<uint8_t> bytes(4);bytes.insert(bytes.end(),code.begin(),code.end());const uint32_t table=uint32_t(bytes.size());
        for(unsigned i=0;i<4;++i)bytes[i]=uint8_t(table>>(8*i));
        const uint32_t id=0x41363944u;auto word=[&](uint32_t v){for(unsigned i=0;i<4;++i)bytes.push_back(uint8_t(v>>(8*i)));};
        word(id);word(4);word(0);word(0);word(0);g_campaign->scripts[0]=std::move(bytes);
        g_campaign->threads.clear();g_campaign->ai_error.clear();g_campaign->ai_start(owner,id,0);
        auto& t=g_campaign->threads[0];t.town_index=town;g_campaign->ai_run(t);
        need95(t.done&&g_campaign->ai_error.empty(),"Defence instruction stream did not complete");
        g_campaign->ai_validate_defence97();
    };
    g_campaign->ai_defence_floor96(g_campaign->towns[0],38,1);
    g_campaign->ai_defence_floor96(g_campaign->extra_towns[0][0],38,3);
    run(0,{19,2,37,0,23,3,37,0,20,4,37,0,24,5,38,0,36});
    run(1,{19,6,37,0,36});
    need95(g_campaign->towns[0].defence[37]==0&&g_campaign->extra_towns[0][0].defence[38]==3,"Threat composition incorrectly created permanent town quotas");
    run(0,{19,2,37,0,36},1);
    need95(std::count(g_campaign->defence_lists96[0][0].begin(),g_campaign->defence_lists96[0][0].end(),38)==4,"Repeated defencebuild did not append its composition");
    auto saved=save_game();const auto saved_lists=g_campaign->defence_lists96;const auto saved_hash=sync95();
    g_campaign->defence_lists96[0][0][0]=39;need95(sync95()!=saved_hash,"Defence list identities omitted from hash");
    restore_game(saved);need95(g_campaign->defence_lists96==saved_lists&&sync95()==saved_hash,"Saved defence categories did not rewind exactly");
    g_campaign->towns[0].defence_floor96[37]=1;need95(sync95()!=saved_hash,"Defence floor omitted from hash");restore_game(saved);
    const auto stable=world95();
    auto reject=[&](const char* why){auto bad=save_game();restore_game(saved);auto before=sync95();rejects95([&]{restore_game(bad);},why);need95(sync95()==before&&world95()==stable,"Rejected defence snapshot changed live state");};
    g_campaign->defence_lists96[0][0][0]=229;reject("Invalid defence composition unit accepted");
    g_campaign->defence_lists96[0][0][0]=0;reject("Defence list with a hole accepted");
    g_campaign->towns[0].defence[37]=9;reject("Defence aggregate mismatch accepted");
    g_campaign->extra_towns[0][0].defence_floor96[38]=-1;reject("Negative defence floor accepted");
    run(0,{27,36},1);need95(g_campaign->towns[0].defence[37]==0&&g_campaign->defence_lists96[0][0][0]==0
        &&g_campaign->defence_lists96[0][4][0]==0&&g_campaign->defence_lists96[1][0][0]==38,"ClearGG did not clear both global lists or altered another category/player");
    run(0,{28,36});need95(!g_campaign->towns[0].defence[37]&&g_campaign->towns[0].defence[38]==1
        &&g_campaign->extra_towns[0][0].defence[38]==3,"ClearAG retained category targets or erased explicit town floors");
    run(0,{21,2,39,0,25,3,39,0,22,4,43,0,26,5,43,0,29,36});
    need95(!g_campaign->towns[0].defence[39]&&!g_campaign->towns[0].defence[43]&&g_campaign->defence_lists96[0][7][0]==44,"ClearGA affected the wrong category");
    run(0,{30,36});need95(!g_campaign->towns[0].defence[43],"ClearAA retained its build/use category");
    run(0,{19,10,37,0,19,10,38,0,19,10,39,0,36});
    need95(g_campaign->defence_lists96[0][0][9]==38&&g_campaign->defence_lists96[0][0][10]==39
        &&g_campaign->defence_lists96[0][0][19]==39&&!g_campaign->towns[0].defence[39],"Defence append did not preserve order or capacity20");
    run(0,{27,19,11,37,0,19,1,228,0,19,1,255,255,36});
    need95(!g_campaign->defence_lists96[0][0][0],"Invalid defence quantity/unit was not ignored with operands consumed");
    std::cout<<"PASS global defence build/use compositions, paired clears, capacity, floors and atomic save validation\n";
}

static void dirty_future101(){
    g_ui->st.eud95.repulse_unused_words102[0x7600723cu]=0x12345678u;
    g_ui->st.eud95.presentation_words102[0x513b68u]=0x12345678u;
    auto& st=g_ui->st;for(size_t i=0;i<st.eud_chat_mode101.size();++i)st.eud_chat_mode101[i]=uint8_t(1+i%2);
    st.eud95.archive_changed101=true;st.eud95.archive_links101.fill(0x12345678u);
    st.eud95.minimap_words101[0x581dd4u]=0x12345678u;
    for(size_t i=0;i<st.units_container.size;++i){auto* unit=st.units_container.try_get(st.units_container.index_for(i));
        unit->secondary_order_position101=0xa5a50000u+unsigned(unit->index);}
    for(auto& unit:st.units_container.free_list){
        unit.secondary_order_type=g_ui->get_order_type(Orders::Nothing);
        unit.secondary_order_state=0x7fu;unit.current_build_unit=&unit;
    }
}
static void cleared_future101(){
    need95(g_ui->st.eud95.repulse_unused_words102.empty(),"Old save retained future repulsion backing");
    need95(g_ui->st.eud95.presentation_words102.empty(),"Old save retained future presentation overlay");
    const auto& st=g_ui->st;
    for(auto mode:st.eud_chat_mode101)need95(mode==0,"Old snapshot retained future chat mode");
    need95(!st.eud95.archive_changed101,"Old snapshot retained future archive-chain override");
    for(auto link:st.eud95.archive_links101)need95(link==0,"Old snapshot retained future archive link");
    need95(st.eud95.minimap_words101.empty(),"Old snapshot retained future minimap palette words");
    std::unordered_set<const unit_t*> free;for(auto& unit:st.units_container.free_list)free.insert(&unit);
    for(size_t i=0;i<st.units_container.size;++i){const auto* unit=st.units_container.try_get(st.units_container.index_for(i));
        need95(unit->secondary_order_position101==0,"Old snapshot retained future secondary order position");
        if(free.count(unit)){
            need95(unit->secondary_order_type==nullptr,"Old snapshot retained future free-slot secondary order");
            need95(unit->secondary_order_state==0,"Old snapshot retained future free-slot secondary state");
            need95(unit->current_build_unit==nullptr,"Old snapshot retained future free-slot build target");
        }
    }
}

static void legacy96(const std::string& map,const std::string& path){
    map95(map);auto bytes=file95(path);need95(bytes.size()>16&&bytes[8]==8,"Independent fixture is not schema8");
    g_ui->st.eud95.text_bytes96[0][0]='X';g_ui->st.eud95.text_index96[0]=4;
    g_ui->st.eud95.graphics_words96[0x71000008]=0;
    g_ui->st.eud95.stat_text_pointer96=0x12345678;
    g_ui->st.eud95.stat_text_words96[0x73000000]=0;
    g_ui->st.eud95.stat_text_extent96=65536;
    g_ui->st.eud95.ai_script_pointers96[0]=0x12345678;
    g_ui->st.eud95.ai_script_words96[0x12345678]=1;
    std::copy_n("Future name",11,g_ui->st.eud95.player_names96[0].begin());
    g_ui->st.eud95.legacy_locations96.fill(0xa5);
    g_ui->st.eud95.text_deadlines96[7][12]=123456;
    dirty_future101();restore_game(bytes);cleared_future101();
    need95(g_campaign->towns[0].defence[37]==4&&g_campaign->towns[0].defence_floor96[37]==4,"Schema8 migration lost its unclassified defence target");
    g_campaign->ai_defence_clear96(0,0);need95(g_campaign->towns[0].defence[37]==4,"Category clear erased an unclassified legacy target");
    for(const auto& owner:g_campaign->defence_lists96)for(const auto& list:owner)for(auto unit:list)need95(!unit,"Schema8 migration invented defence composition history");
    need95(g_ui->st.eud95.graphics_words96.empty(),"Schema8 migration retained future graphics edits");
    need95(g_ui->st.eud95.stat_text_words96.empty()&&g_ui->st.eud95.stat_text_pointer96==0x73000000u&&!g_ui->st.eud95.stat_text_extent96,"Schema8 migration retained future stat text");
    need95(g_ui->st.eud95.ai_script_words96.empty()&&g_ui->st.eud95.ai_script_pointers96[0]==0x74000000u&&g_ui->st.eud95.ai_script_pointers96[1]==0x74100000u,"Schema8 migration retained future AI scripts");
    for(auto byte:g_ui->st.eud95.legacy_locations96)need95(!byte,"Schema8 migration retained future legacy location bytes");
    for(unsigned player=0;player<12;++player){const auto& name=g_ui->rep.player_names[player];const auto& row=g_ui->st.eud95.player_names96[player];
        need95(!row.back()&&a_string(reinterpret_cast<const char*>(row.data()))==name,"Schema8 migration did not use its saved player roster");}
    for(const auto& row:g_ui->st.eud95.text_bytes96)for(auto byte:row)need95(!byte,"Schema8 migration retained future text");
    for(auto index:g_ui->st.eud95.text_index96)need95(!index,"Schema8 migration retained future text index");
    for(const auto& row:g_ui->st.eud95.text_deadlines96)for(auto deadline:row)need95(!deadline,"Schema8 migration retained future text deadlines");
    std::ifstream expected(path+".continuation");need95(bool(expected),"Missing independent95 continuation");
    for(int i=0;i<241;++i){int frame,minerals,gas,countdown;uint64_t checksum,cp,memory,reads,writes,executed,payload;
        need95(bool(expected>>frame>>checksum>>minerals>>gas>>countdown>>cp>>memory>>reads>>writes>>executed>>payload),"Truncated independent95 continuation");
        const auto& e=g_ui->st.eud95;
        need95(g_ui->st.current_frame==frame&&sim_checksum(g_ui->st)==checksum&&g_ui->st.current_minerals[0]==minerals
            &&g_ui->st.current_gas[0]==gas&&g_campaign->countdown_ms==countdown&&e.cp==cp&&e.memory_hash==memory
            &&e.reads==reads&&e.writes==writes&&e.executed==executed&&e.payload_executed==payload,"Schema8 continuation differs from unchanged95");
        if(i<240)native_step();
    }
    auto upgraded=save_game();need95(upgraded[8]==15,"New save did not use schema15");
    const auto before=world95();restore_game(upgraded);need95(world95()==before,"Schema9 upgrade changed world");
    std::cout<<"PASS independent95 schema8 migration and240-frame ordinary/EUD continuation\n";
}

static void legacy97(const std::string& map,const std::string& path) {
    map95(map);auto bytes=file95(path);need95(bytes.size()>16&&bytes[8]==9,"Independent fixture is not schema9");
    auto& c=*g_campaign;auto& e=c.st.eud95;
    std::array<int,44> original_flags{};std::ifstream flag_file(path+".techflags");
    for(auto& flags:original_flags)need95(bool(flag_file>>flags),"Missing independent96 flag defaults");
    if(c.game_st.eud_enabled95) {
        auto fresh=save_game();const auto fresh_techs=c.game_st.tech_types.vec;auto zero=file95(path+".framezero");restore_game(zero);
        need95(!e.initialized&&e.legacy_tech_flags97,"Old framezero did not preserve legacy flag ABI");
        for(unsigned i=0;i<44;++i)need95(c.game_st.tech_types.vec[i].flags==original_flags[i],"Old framezero flags differ from unchanged96");
        auto migrated=save_game();c.eud95_initialize();need95(e.legacy_tech_flags97,"VM initialization lost migrated flag ABI");
        restore_game(migrated);need95(!e.initialized&&e.legacy_tech_flags97,"Schema10 rewind lost old preinit flag ABI");
        restore_game(fresh);need95(!e.legacy_tech_flags97,"New97 snapshot inherited an old flag ABI");
        for(unsigned i=0;i<44;++i)need95(c.game_st.tech_types.vec[i].flags==fresh_techs[i].flags,"Fresh97 flag defaults did not rewind");
    }
    e.player_names96[0].fill(0);std::copy_n("Future",6,e.player_names96[0].begin());
    e.text_bytes96[0][7*218]='X';e.text_deadlines96[0][7]=1;
    e.legacy_locations96.fill(0xee);c.defence_lists96={};e.terrain_words97[0x12345678u]=1;e.speed_intervals97.fill(0xffffffffu);e.portrait_init_words97.fill(0xffffffffu);e.game_brightness97=0;
    c.defence_scripted97.fill(true);c.defence_regions97[1].push_back({});c.panic_blocks97.fill(1234);c.resource_guards97[2].push_back({});
    dirty_future101();restore_game(bytes);cleared_future101();
    need95(e.terrain_words97.empty(),"Schema9 migration retained future terrain overlays");
    need95(e.game_brightness97==31,"Schema9 migration retained future brightness");
    for(const auto& guards:c.resource_guards97)need95(guards.empty(),"Schema9 migration retained future resource guards");
    need95(e.portrait_init_words97==std::array<uint32_t,2>{{0x00110026u,0x3cu}},"Schema9 migration retained future portrait identities");
    need95(e.speed_intervals97==std::array<uint32_t,7>{{167,111,83,67,56,48,42}},"Schema9 migration retained future speed overrides");
    for(auto destination:c.panic_blocks97)need95(destination==0,"Schema9 migration retained future panic callbacks");
    for(const auto& regions:c.defence_regions97)need95(regions.empty(),"Schema9 migration retained future region reservations");
    need95(c.defence_scripted97[0]&&!c.defence_scripted97[1],"Schema9 scripted state was not derived from recorded lists");
    need95(c.towns[0].defence_floor96[38]==3&&c.defence_lists96[0][0][0]==38
        &&c.defence_lists96[0][0][1]==38&&c.defence_lists96[0][4][0]==38,"Schema9 migration lost defence composition/floor identity");
    if(c.game_st.eud_enabled95) {
        need95(e.legacy_tech_flags97,"Schema9 did not preserve its original DAT baseline ABI");
        for(unsigned i=0;i<44;++i)need95(c.game_st.tech_types.vec[i].flags==original_flags[i],"Schema9 flags differ from unchanged96");
        need95(a_string(reinterpret_cast<const char*>(e.player_names96[0].data()))=="Independent96","Schema9 migration used a future player roster");
        need95(e.text_bytes96[0][7*218]=='T'&&e.text_deadlines96[0][7]==100000&&e.text_index96[0]==7,"Schema9 migration lost canonical text or deadline");
        need95(c.eud95_read(0x58d740u)==0x1234abcdu&&c.eud95_read(0x58dc3cu)==0xabcd1234u,"Schema9 migration lost legacy bytes");
        need95(!e.graphics_words96.empty()&&!e.stat_text_words96.empty()&&!e.ai_script_words96.empty(),"Schema9 migration discarded valid overlays");
        // Inspection above uses the virtual API, whose counters are canonical.
        restore_game(bytes);
    }
    std::ifstream expected(path+".continuation");need95(bool(expected),"Missing independent96 continuation");
    for(int i=0;i<241;++i) {
        int frame;uint64_t digest,checksum;need95(bool(expected>>frame>>digest>>checksum),"Truncated independent96 continuation");
        need95(c.st.current_frame==frame&&legacy_digest97()==digest&&sim_checksum(c.st)==checksum,
            "Schema9 continuation differs from unchanged96 canonical world");
        if(i<240)native_step();
    }
    auto upgraded=save_game();need95(upgraded[8]==15,"Schema9 save was not upgraded to15");
    const auto before=world95();const auto hash=sync95();restore_game(upgraded);
    need95(world95()==before&&sync95()==hash,"Schema10 roundtrip changed imported schema9 state");
    std::cout<<"PASS independent96 schema9 ordinary/EUD migration and240-frame canonical continuation\n";
}

static void extension96(const std::string& map){
    map95(map);
    // Native placement errors may arrive before the first virtual trigger pass.
    need95(!g_ui->st.eud95.initialized,"Framezero extension fixture already initialized");
    g_ui->st.eud95.text_bytes96[0][12*218]='E';
    g_ui->st.eud95.text_deadlines96[0][12]=7000;
    auto framezero=save_game();g_ui->st.eud95.text_bytes96={};restore_game(framezero);
    need95(g_ui->st.eud95.text_bytes96[0][12*218]=='E',"Framezero native error text was lost while restoring");
    need95(g_ui->st.eud95.text_deadlines96[0][12]==7000,"Framezero native error deadline was lost while restoring");
    g_campaign->eud95_initialize();
    need95(g_ui->st.eud95.text_bytes96[0][12*218]=='E',"VM initialization erased prior native error text");
    need95(g_ui->st.eud95.text_deadlines96[0][12]==7000,"VM initialization erased prior native error deadline");
    for(int i=0;i<4;++i)native_step();
    auto& e=g_ui->st.eud95;need95(e.initialized,"Extension save fixture did not initialize");
    auto baseline=save_game();auto baselineHash=sync95();
    e.text_bytes96[0][0]='A';need95(sync95()!=baselineHash,"Text bytes omitted from lockstep hash");
    e.text_bytes96[7][2833]='Z';e.text_index96[0]=2;e.text_index96[7]=12;
    const auto textHash=sync95();e.text_index96[3]=1;need95(sync95()!=textHash,"Text index omitted from lockstep hash");
    const auto indexHash=sync95();e.text_deadlines96[7][12]=0xffffffffu;need95(sync95()!=indexHash,"Text deadline omitted from lockstep hash");
    auto changed=save_game();auto expected=world95();e.text_bytes96={};e.text_index96={};restore_game(changed);
    need95(expected==world95()&&e.text_bytes96[0][0]=='A'&&e.text_bytes96[7][2833]=='Z'
        &&e.text_index96[0]==2&&e.text_index96[7]==12&&e.text_index96[3]==1&&e.text_deadlines96[7][12]==0xffffffffu,"Text save lost byte/index/deadline/player identity");
    restore_game(baseline);need95(sync95()==baselineHash,"Text rewind retained discarded future state");
    auto rejectSaved=[&](const char* why){auto malformed=save_game();restore_game(baseline);const auto stable=world95();
        rejects95([&]{restore_game(malformed);},why);need95(world95()==stable,"Malformed extension snapshot changed live state");};
    e.text_index96[0]=13;rejectSaved("Out-of-range text ring index accepted");
    e.player_names96[11][24]=1;rejectSaved("Unterminated saved player name accepted");
    e.text_bytes96[7][2834]=1;rejectSaved("Text padding bytes accepted");
    e.graphics_words96[0x12345678]=1;rejectSaved("Unknown virtual graphics address accepted");
    e.graphics_words96[0x71000000]=0xffffffff;rejectSaved("Immutable GRP file header write accepted");
    e.stat_text_words96[0x12345678]=1;rejectSaved("Unknown saved stat text address accepted");
    e.stat_text_pointer96=0x12345678;rejectSaved("Unknown saved stat text table pointer accepted");
    e.stat_text_extent96=0x100004;rejectSaved("Oversized stat text allocation accepted");
    e.stat_text_extent96=1;rejectSaved("Stat text allocation smaller than original accepted");
    e.stat_text_words96[0x73000000]=0xffffffff;rejectSaved("Malformed saved stat text offset table accepted");
    {
        const uint32_t tail=0x191943c8u+uint32_t(e.strings.size())-1024;
        for(unsigned i=0;i<1024;i+=4)g_campaign->eud95_write(tail+i,0x01010101u);
        e.stat_text_pointer96=tail;
        rejectSaved("Relocated stat table with no NUL terminator accepted");
    }
    {
        const uint32_t tail=0x191943c8u+uint32_t(e.strings.size())-131072;
        g_campaign->eud95_write(tail,0x00040001u);
        for(unsigned i=4;i<70004;i+=4)g_campaign->eud95_write(tail+i,0x41414141u);
        g_campaign->eud95_write(tail+70004,0);e.stat_text_pointer96=tail;
        rejectSaved("Overlong relocated stat label accepted before renderer");
    }
    e.ai_script_words96[0x12345678]=1;rejectSaved("Unknown saved AI script address accepted");
    e.ai_script_pointers96[0]=0x12345678;rejectSaved("Unknown saved AI script pointer accepted");
    {
        const auto before=sync95();g_campaign->eud95_write(0x58d740u,0x78563412u);
        g_campaign->eud95_write(0x58dc3cu,0xaabbccddu);
        need95(sync95()!=before,"Legacy location memory omitted from hash");auto edited=save_game();
        restore_game(baseline);need95(!g_campaign->eud95_read(0x58d740u)&&!g_campaign->eud95_read(0x58dc3cu),"Legacy location rewind retained future bytes");
        restore_game(edited);need95(g_campaign->eud95_read(0x58d740u)==0x78563412u&&g_campaign->eud95_read(0x58dc3cu)==0xaabbccddu,"Legacy location boundary bytes were lost while restoring");
        auto& expansion=const_cast<game_state&>(g_ui->game_st).eud_expansion95;expansion=false;
        g_campaign->eud95_validate_restore();expansion=true;
        restore_game(baseline);
    }
    {
        const uint32_t base=g_campaign->eud95_read(0x68c204u);
        const uint32_t first=g_campaign->eud95_read_bytes(base+14,4),second=g_campaign->eud95_read_bytes(base+18,4);
        g_campaign->eud95_write_bytes(base+6,first,4);g_campaign->eud95_write_bytes(base+10,second,4);
        g_campaign->eud96_finish_graphics96();
        need95(!e.graphics_words96.empty(),"Real wireframe frame-copy fixture did not modify headers");
        const auto overlays=e.graphics_words96;const auto overlayHash=sync95();
        auto edited=save_game();e.graphics_words96.clear();need95(sync95()!=overlayHash,"Graphics overlay omitted from lockstep hash");
        restore_game(edited);need95(e.graphics_words96==overlays&&sync95()==overlayHash,"Saved wireframe overlay lost edited headers");
        const auto& assets=g_campaign->eud96_graphics_assets96();auto& raw=const_cast<a_vector<uint8_t>&>(assets[0]);
        const auto last=raw.back();raw.back()^=1;const auto unchanged=world95();
        rejects95([&]{restore_game(edited);},"Changed imported GRP baseline accepted by schema9 identity");
        need95(unchanged==world95(),"Rejected GRP identity changed the world");raw.back()=last;
        restore_game(baseline);need95(e.graphics_words96.empty(),"Rewind retained discarded wireframe edits");
    }
    {
        const uint32_t pointer=g_campaign->eud95_read(0x6d5a30u);
        need95(pointer==0x73000000u,"Stat text pointer is not canonical virtual memory");
        const auto raw=g_campaign->eud96_stat_assets96();
        g_campaign->eud96_stat_raw96.assign(1,0);
        for(unsigned attempt=0;attempt<2;++attempt)rejects95([&]{(void)g_campaign->eud96_stat_assets96();},"Malformed stat text cache accepted after a failed load");
        g_campaign->eud96_stat_raw96=raw;
        const uint32_t ghost=g_campaign->eud95_read_bytes(pointer+4,2);
        const a_string old_name=g_campaign->unit_name(UnitTypes::Terran_Ghost);
        g_campaign->eud95_write_bytes(pointer+ghost,0x616e6552u,4);
        g_campaign->eud95_write_bytes(pointer+ghost+4,0x0064656du,4);
        g_campaign->eud96_finish_stattext96();
        need95(a_string(g_campaign->unit_name(UnitTypes::Terran_Ghost))=="Renamed","Live unit name retained cached stat text");
        need95(g_campaign->eud96_stat_assets96()==raw,"Stat text edit mutated imported baseline bytes");
        const auto altered=e.stat_text_words96;auto edited=save_game();const auto editedHash=sync95();
        e.stat_text_words96.clear();need95(sync95()!=editedHash,"Stat text overlay omitted from hash");
        restore_game(edited);need95(e.stat_text_words96==altered&&a_string(g_campaign->unit_name(UnitTypes::Terran_Ghost))=="Renamed","Stat text save lost live unit name");
        restore_game(baseline);need95(a_string(g_campaign->unit_name(UnitTypes::Terran_Ghost))==old_name,"Stat text rewind retained future label cache");
        const uint32_t extra=uint32_t((raw.size()+3)&~size_t(3));
        need95(extra<65520,"Imported stat table lacks room for bounded extension test");
        const std::string extended="Extended native";
        for(unsigned i=0;i<=extended.size();++i)g_campaign->eud95_write_bytes(pointer+extra+i,i<extended.size()?uint8_t(extended[i]):0,1);
        g_campaign->eud95_write_bytes(pointer+4,extra,2);g_campaign->eud96_finish_stattext96();
        need95(a_string(g_campaign->unit_name(UnitTypes::Terran_Ghost))==extended.c_str()&&e.stat_text_extent96>raw.size(),"Larger custom TBL did not grow owned virtual backing");
        auto expanded=save_game();const auto extent=e.stat_text_extent96;
        restore_game(baseline);restore_game(expanded);
        need95(e.stat_text_extent96==extent&&a_string(g_campaign->unit_name(UnitTypes::Terran_Ghost))==extended.c_str(),"Extended TBL backing was lost while restoring");
        restore_game(baseline);
        // dataDumper can redirect the complete table into compiled STR storage.
        const uint32_t relocated=0x191943c8u+uint32_t(e.strings.size())-128;
        const std::array<uint8_t,32> table{{3,0,8,0,14,0,19,0,'A','l','p','h','a',0,'B','e','t','a',0,'G','a','m','m','a',0}};
        for(unsigned i=0;i<table.size();++i)g_campaign->eud95_write_bytes(relocated+i,table[i],1);
        const auto previous=sync95();g_campaign->eud95_write(0x6d5a30u,relocated);
        need95(sync95()!=previous,"Stat text pointer omitted from hash");g_campaign->eud96_finish_stattext96();
        need95(a_string(g_campaign->stat_name(0))=="Alpha"&&a_string(g_campaign->unit_name(UnitTypes::Terran_Ghost))=="Beta","Relocated STR table did not refresh native labels");
        auto relocated_save=save_game();g_campaign->eud95_write(0x6d5a30u,pointer);restore_game(relocated_save);
        need95(e.stat_text_pointer96==relocated&&a_string(g_campaign->stat_name(2))=="Gamma","Relocated table save lost its pointer or payload");
        restore_game(baseline);
    }
    {
        const auto before=sync95();e.player_names96[0].fill(0);std::copy_n("EUD Name",8,e.player_names96[0].begin());
        need95(sync95()!=before,"Canonical player name omitted from hash");auto named=save_game();
        e.player_names96[0].fill('X');e.player_names96[0].back()=0;restore_game(named);
        need95(a_string(reinterpret_cast<const char*>(e.player_names96[0].data()))=="EUD Name","Saved player name lost canonical bytes");
        restore_game(baseline);
    }
    {
        const unsigned sprite_index=302,image_index=0;
        const auto* sprite=&g_ui->game_st.sprite_types.vec[sprite_index];
        const auto* image=&g_ui->game_st.image_types.vec[image_index];
        const auto original_image=ImageTypes(sprite->image);const auto original_palette=image->color_shift;
        const auto signature=native_save::assets_signature(*g_ui,g_campaign);
        const auto before=sync95();g_campaign->eud95_write_bytes(0x666160u+2*sprite_index,image_index,2);
        g_campaign->eud95_write_bytes(0x669a40u+image_index,original_palette==1?2:1,1);
        need95(sync95()!=before,"Sprite/image DAT changes omitted from hash");
        need95(native_save::assets_signature(*g_ui,g_campaign)==signature,"Mutable sprite/image DAT changed original asset identity");
        auto edited=save_game();restore_game(baseline);
        need95(sprite==&g_ui->game_st.sprite_types.vec[sprite_index]&&image==&g_ui->game_st.image_types.vec[image_index]
            &&ImageTypes(sprite->image)==original_image&&image->color_shift==original_palette,"Sprite/image rewind moved tables or retained discarded edits");
        restore_game(edited);need95(sprite->image==image&&image->color_shift==(original_palette==1?2:1),"Sprite/image restore lost per-map pointer or palette edit");
        auto& global=const_cast<global_state&>(g_ui->global_st);const auto stable=world95();
        const auto original_global_sprite=global.sprite_types.vec[sprite_index].health_bar_size;
        global.sprite_types.vec[sprite_index].health_bar_size^=1;
        rejects95([&]{restore_game(edited);},"Changed original sprite DAT admitted by schema9");
        global.sprite_types.vec[sprite_index].health_bar_size=original_global_sprite;
        const auto original_global_image=global.image_types.vec[image_index].color_shift;
        global.image_types.vec[image_index].color_shift^=1;
        rejects95([&]{restore_game(edited);},"Changed original image DAT admitted by schema9");
        global.image_types.vec[image_index].color_shift=original_global_image;
        need95(world95()==stable&&sprite->image==image,"Rejected sprite/image baseline mismatch changed live state");
        restore_game(baseline);
    }
    {
        const auto before=sync95();
        g_campaign->eud95_write(0x58ce24u,0x5au,0xffu);g_campaign->eud95_write(0x58cf44u,0xa5u,0xffu);
        need95(g_ui->game_st.tech_available[0][TechTypes(0)]==0x5a&&g_ui->st.tech_researched[0][TechTypes(0)]==0xa5,"Technology bytes were normalized before save");
        need95(sync95()!=before,"Raw researched technology byte omitted from hash");
        auto edited=save_game();g_campaign->eud95_write(0x58ce24u,1u,0xffu);g_campaign->eud95_write(0x58cf44u,1u,0xffu);restore_game(edited);
        need95(g_ui->game_st.tech_available[0][TechTypes(0)]==0x5a&&g_ui->st.tech_researched[0][TechTypes(0)]==0xa5,"Technology bytes were normalized by save/restore");
        restore_game(baseline);
    }
    {
        e.text_bytes96[0][12*218]='S';e.text_bytes96[0][12*218+1]=0;
        e.text_deadlines96[0][12]=uint32_t(g_ui->st.current_frame)*42u+7000u;
        auto status=save_game();g_ui->error_text="Discarded future status";const auto sequence=g_ui->error_seq;g_campaign->eud96_status_seq=sequence;
        restore_game(status);need95(g_ui->error_text.empty()&&g_ui->error_seq!=sequence&&g_campaign->eud96_status_seq==-1,"Restore retained a discarded future status message");
        native_step();need95(g_ui->error_text=="S","Restored canonical status was not projected for the current viewer");
        restore_game(baseline);
    }
    {
        e.text_bytes96[7][12*218]='X';e.text_deadlines96[7][12]=uint32_t(g_ui->st.current_frame)*42u+84u;
        auto expiring=save_game();for(unsigned frame=0;frame<8;++frame)native_step();
        need95(!e.text_bytes96[7][12*218],"Canonical text timer did not expire during simulation");
        auto future=world95();auto future_hash=sync95();restore_game(expiring);
        for(unsigned frame=0;frame<8;++frame)native_step();
        need95(world95()==future&&sync95()==future_hash,"Restored text deadline changed simulation continuation");
        restore_game(baseline);
    }
    std::cout<<"PASS schema9 text/hash/rewind and atomic malformed extension rejection\n";
}

static void raw_state97(const std::string& map) {
    map95(map);g_campaign->eud95_initialize();auto& c=*g_campaign;auto& e=c.st.eud95;auto pristine=save_game();
    c.rep.game_name=a_string(30,'A');auto title_hash=sync95();c.rep.game_name[24]='B';
    need95(sync95()==title_hash,"Unexposed room-title suffix changed EUD synchronization hash");c.rep.game_name[23]='C';
    need95(sync95()!=title_hash,"Final exposed room-title byte omitted from EUD hash");
    auto title_save=save_game();c.rep.game_name="Future title";restore_game(title_save);
    need95(c.rep.game_name.size()==30&&c.rep.game_name[23]=='C'&&c.rep.game_name[24]=='B',"Saved initial room title changed on rewind");restore_game(pristine);
    c.rep.game_name="A";title_hash=sync95();c.rep.game_name.resize(24,'\0');
    need95(sync95()==title_hash,"Room-title padding differs between live and replay representations");restore_game(pristine);
    auto brightness_hash=sync95();e.game_brightness97=0xabcdef00u;need95(sync95()!=brightness_hash,"Raw brightness omitted from hash");
    auto dark=save_game();restore_game(pristine);restore_game(dark);need95(e.game_brightness97==0xabcdef00u,"Saved brightness normalized its padding");restore_game(pristine);
    for(unsigned field=0;field<4;++field) {
        auto before=sync95();auto& player=c.rep.players[0];
        if(field==0)player.controller^=1;if(field==1)player.race=race_t(int(player.race)^1);
        if(field==2)player.force^=1;if(field==3)player.color^=1;
        need95(sync95()!=before,"Initial replay roster field omitted from EUD hash");restore_game(pristine);
    }
    c.rep.players[11].controller=255;c.rep.players[11].race=race_t(255);c.rep.players[11].force=255;c.rep.players[11].color=255;
    auto extended_roster=save_game();restore_game(pristine);restore_game(extended_roster);
    need95(c.rep.players[11].controller==255&&int(c.rep.players[11].race)==255&&c.rep.players[11].force==255&&c.rep.players[11].color==255,"Raw extra-owner initial roster was normalized");restore_game(pristine);
    c.rep.players[0].controller=256;auto bad_roster=save_game();restore_game(pristine);auto roster_hash=sync95();
    rejects95([&]{restore_game(bad_roster);},"Out-of-byte initial roster accepted");need95(sync95()==roster_hash,"Rejected initial roster changed live state");
    auto portrait_hash=sync95();e.portrait_init_words97[0]=0x00220027u;need95(sync95()!=portrait_hash,"First portrait initialization word omitted from hash");
    portrait_hash=sync95();e.portrait_init_words97[1]=0x3du;need95(sync95()!=portrait_hash,"Second portrait initialization word omitted from hash");
    auto portraits=save_game();restore_game(pristine);restore_game(portraits);
    need95(e.portrait_init_words97==std::array<uint32_t,2>{{0x00220027u,0x3du}},"Portrait identities changed on restore");
    e.portrait_init_words97[1]|=0x10000u;auto bad_portrait=save_game();restore_game(pristine);portrait_hash=sync95();
    rejects95([&]{restore_game(bad_portrait);},"Nonzero portrait alignment padding accepted");need95(sync95()==portrait_hash,"Rejected portrait metadata changed live state");
    const std::array<uint32_t,7> speeds{{0,1,21,1001,0x7fffffffu,0x80000000u,0xffffffffu}};
    for(unsigned i=0;i<7;++i){auto before=sync95();e.speed_intervals97[i]=speeds[i];need95(sync95()!=before,"Raw speed interval missing from hash");}
    auto speed_save=save_game();restore_game(pristine);restore_game(speed_save);
    need95(e.speed_intervals97==speeds&&c.eud97_frame_ms97()==0x7fffffff,"Raw speed intervals lost precision during save");
    restore_game(pristine);auto before=sync95();e.legacy_tech_flags97=true;need95(sync95()!=before,"Legacy DAT ABI marker missing from hash");
    auto legacy=save_game();restore_game(pristine);restore_game(legacy);
    need95(e.legacy_tech_flags97,"Legacy DAT ABI marker did not persist");restore_game(pristine);
    c.eud95_write_bytes(0x663238u,255,1);c.eud95_write(0x66ec48u,0xffffffffu);
    auto encoded=save_game();restore_game(pristine);restore_game(encoded);
    need95(c.get_unit_type(UnitTypes::Terran_Marine)->sight_range==255&&uint32_t(c.game_st.image_types.vec[0].iscript_id)==0xffffffffu,
        "Raw EUD startup DAT values were normalized during save");
    const auto stable=world95();rejects95([&]{c.reveal_sight_at({128,128},255,1,false);},"Unsupported sight range consumed without validation");
    image_t image{};rejects95([&]{c.iscript_set_script(&image,-1);},"Unknown encoded iscript executed without validation");
    need95(world95()==stable,"Rejected raw DAT consumption changed the saved world");restore_game(pristine);
    std::cout<<"PASS schema10 raw speed/DAT persistence, ABI marker hashing and validation on consumption\n";
}

static std::vector<uint8_t> defence_bytes97() {
    std::vector<uint8_t> bytes;native_save::Codec codec(false,bytes,g_ui->st);
    codec.fields(g_campaign->defence_scripted97,g_campaign->defence_regions97,g_campaign->panic_blocks97);return bytes;
}
static void region_save97(const std::string& map) {
    map95(map);auto& c=*g_campaign;need95(c.game_st.regions.regions.size()>1,"Region fixture has no pathing regions");
    c.defence_scripted97[0]=true;c.panic_blocks97[0]=65535;
    campaign_ai::defence_region97 region;region.region=0;region.source=unit_id(3397,7);region.victim=unit_id(3396,7);
    region.wake=123;region.until=456;region.defenders.push_back(unit_id(3398,7));
    region.training.push_back({unit_id(3399,7),unit_id(3400,7),0});region.requests.push_back({37,2});
    c.defence_regions97[0].push_back(region);c.ai_validate_defence97();
    const auto expected=defence_bytes97();auto saved=save_game();auto hash=sync95();
    auto hash_change=[&](auto& value){auto old=value;value=decltype(old)(old^1);need95(sync95()!=hash,"AI region field missing from hash");value=old;};
    hash_change(c.defence_scripted97[0]);hash_change(c.panic_blocks97[0]);auto& r=c.defence_regions97[0][0];
    hash_change(r.region);hash_change(r.source.raw_value);hash_change(r.victim.raw_value);hash_change(r.wake);hash_change(r.until);
    hash_change(r.defenders[0].raw_value);hash_change(r.training[0].producer.raw_value);hash_change(r.training[0].unit.raw_value);hash_change(r.training[0].type);
    hash_change(r.requests[0].type);hash_change(r.requests[0].category);
    c.defence_regions97={};c.defence_scripted97={};restore_game(saved);
    need95(defence_bytes97()==expected&&sync95()==hash,"AI region snapshot lost reservations/requests or stale identities");
    auto reject=[&](const char* reason){auto bad=save_game();restore_game(saved);auto stable=world95();auto before=sync95();
        rejects95([&]{restore_game(bad);},reason);need95(world95()==stable&&sync95()==before&&defence_bytes97()==expected,"Malformed AI region snapshot changed live state");};
    c.defence_scripted97[0]=false;reject("Unscripted saved defence region accepted");
    c.defence_regions97[0][0].region=-1;reject("Negative saved defence region accepted");
    c.defence_regions97[0][0].region=int(c.game_st.regions.regions.size());reject("Out-of-map defence region accepted");
    c.defence_regions97[0][0].wake=-1;reject("Negative defence wake accepted");
    c.defence_regions97[0][0].until=-1;reject("Negative defence expiry accepted");
    c.defence_regions97[0][0].defenders[0]={};reject("Null defender reservation accepted");
    c.defence_regions97[0][0].training[0].producer={};reject("Null producer reservation accepted");
    c.defence_regions97[0][0].training[0].type=228;reject("Invalid training type accepted");
    c.defence_regions97[0][0].requests[0].type=228;reject("Invalid defence request unit accepted");
    c.defence_regions97[0][0].requests[0].category=4;reject("Invalid defence request category accepted");
    c.defence_regions97[0][0].defenders.push_back(c.defence_regions97[0][0].defenders[0]);reject("Duplicate defender reservation accepted");
    c.defence_regions97[0].push_back(c.defence_regions97[0][0]);reject("Duplicate region accepted");
    c.defence_regions97[0].push_back(c.defence_regions97[0][0]);c.defence_regions97[0].back().region=1;
    reject("Duplicate reservations across regions accepted");
    c.defence_regions97[0][0].requests.resize(41);rejects95([&]{save_game();},"Unbounded region request collection serialized");restore_game(saved);
    for(int i=0;i<32;++i)native_step();auto future=world95();auto future_regions=defence_bytes97();auto future_hash=sync95();restore_game(saved);
    for(int i=0;i<32;++i)native_step();need95(world95()==future&&defence_bytes97()==future_regions&&sync95()==future_hash,"AI region continuation changed after rewind");
    std::cout<<"PASS schema10 AI region persistence, every-field hashing, stale identity, continuation and atomic malformed rejection\n";
}

static std::vector<uint8_t> guard_bytes97() {
    std::vector<uint8_t> bytes;native_save::Codec codec(false,bytes,g_ui->st);codec.fields(g_campaign->resource_guards97);return bytes;
}
static void guard_save97(const std::string& map) {
    map95(map);auto& c=*g_campaign;
    c.resource_guards97[0].push_back({0,{128,128},unit_id(3400,7),unit_id(3399,7),123,2});
    c.resource_guards97[0].push_back({37,{256,256},unit_id(3398,7),unit_id(3398,7),456,0});
    c.ai_validate_guards97();auto saved=save_game();auto expected=guard_bytes97();auto hash=sync95();
    auto hash_change=[&](auto& value){auto old=value;value=decltype(old)(old^1);need95(sync95()!=hash,"Resource guard field omitted from hash");value=old;};
    auto& guard=c.resource_guards97[0][0];hash_change(guard.type);hash_change(guard.home.x);hash_change(guard.home.y);
    hash_change(guard.unit.raw_value);hash_change(guard.producer.raw_value);hash_change(guard.wake);hash_change(guard.deaths);
    c.resource_guards97={};restore_game(saved);need95(guard_bytes97()==expected&&sync95()==hash,"Guard snapshot lost target/reservation/backoff state");
    auto reject=[&](const char* reason){auto malformed=save_game();restore_game(saved);auto stable=world95();auto before=sync95();
        rejects95([&]{restore_game(malformed);},reason);need95(world95()==stable&&sync95()==before&&guard_bytes97()==expected,"Rejected resource guard changed live state");};
    c.resource_guards97[0][0].type=228;reject("Invalid guard type accepted");
    c.resource_guards97[0][0].home.x=-1;reject("Negative guard home accepted");
    c.resource_guards97[0][0].home.y=int(c.game_st.map_tile_height)*32;reject("Out-of-map guard home accepted");
    c.resource_guards97[0][0].wake=-1;reject("Negative guard wake accepted");
    c.resource_guards97[0][0].deaths=101;reject("Unbounded guard loss count accepted");
    c.resource_guards97[0][0].unit=unit_id(0,7);reject("Generation-only guard unit identity accepted");
    c.resource_guards97[0][0].unit=c.resource_guards97[0][1].unit;reject("Duplicate guard unit accepted");
    c.resource_guards97[0][0].producer=c.resource_guards97[0][1].producer;reject("Duplicate guard producer accepted");
    c.resource_guards97[0][1].unit=unit_id(3397,7);c.resource_guards97[0][0].unit=c.resource_guards97[0][1].producer;
    reject("Overlapping guard producer/child accepted");
    c.defence_scripted97[0]=true;campaign_ai::defence_region97 region;region.defenders.push_back(c.resource_guards97[0][0].unit);
    c.defence_regions97[0].push_back(region);reject("Unit reserved by defence and resource guard simultaneously accepted");
    c.resource_guards97[0].resize(250);rejects95([&]{save_game();},"Unbounded resource guard collection serialized");restore_game(saved);
    for(int i=0;i<32;++i)native_step();auto future=world95();auto future_guards=guard_bytes97();auto future_hash=sync95();restore_game(saved);
    for(int i=0;i<32;++i)native_step();need95(world95()==future&&guard_bytes97()==future_guards&&sync95()==future_hash,"Resource guard continuation changed after rewind");
    std::cout<<"PASS schema10 resource-guard persistence, highest unit identity, every-field hashing and atomic validation\n";
}

static std::vector<uint8_t> old_schema97(unsigned version) {
    std::vector<uint8_t> bytes;native_save::Codec c(false,bytes,g_ui->st);c.version=version;
    native_save::header(c,*g_ui,g_campaign);native_save::HostState host;c.io(host);c.world();c.presentation(*g_ui,g_campaign);
    auto checksum=native_save::hash(bytes);c.io(checksum);return bytes;
}
static void terrain_buttons97(const std::string& map) {
    map95(map);g_campaign->eud95_initialize();auto& c=*g_campaign;auto& e=c.st.eud95;
    auto pristine=save_game();const auto original_hash=sync95();
    const uint32_t pixel=0x72400000u,mini=0x72100000u,cv5=0x72000000u;
    uint32_t original_pixel=c.eud95_read(pixel),original_mini=c.eud95_read(mini),original_cv5=c.eud95_read(cv5);
    c.eud95_write(pixel,original_pixel^0x10204080u);c.eud95_write(mini,original_mini^1u);c.eud95_write(cv5,original_cv5^0x00010000u);
    c.eud97_finish_terrain97();need95(e.terrain_words97.size()==3&&sync95()!=original_hash,"Terrain overlays missing from canonical hash");
    auto altered=save_game();auto values=e.terrain_words97;auto altered_hash=sync95();
    e.terrain_words97.at(pixel)^=1u;need95(sync95()!=altered_hash,"Terrain word omitted from lockstep hash");e.terrain_words97.at(pixel)^=1u;
    restore_game(pristine);need95(e.terrain_words97.empty(),"Terrain rewind retained future overlays");
    restore_game(altered);need95(e.terrain_words97==values&&sync95()==altered_hash,"Terrain snapshot lost authored bytes");
    need95(c.terrain_images_dirty97&&!c.eud97_terrain_pending97,"Terrain restore retained stale derived render state");
    auto rejected=[&](const char* reason){auto bad=save_game();restore_game(altered);auto before=sync95();auto world=world95();
        rejects95([&]{restore_game(bad);},reason);need95(sync95()==before&&world95()==world,"Malformed terrain changed live state");};
    e.terrain_words97[0x12345678u]=1;rejected("Unknown terrain address accepted");
    e.terrain_words97[mini]=0xffffffffu;rejected("Invalid VX4 minitile reference accepted");
    e.terrain_words97[cv5+20]=0xffffffffu;rejected("Invalid CV5 megatile reference accepted");
    e.terrain_words97[cv5]=original_cv5^1u;rejected("CV5 editor metadata changed by saved overlay");
    restore_game(pristine);
    const uint32_t body=c.eud95_button_identity95(unsigned(UnitTypes::Terran_Marine));
    need95(body>=0x515be8u&&body<0x5187e8u,"Marine stock button data missing");
    const uint32_t original_button=c.eud95_read(body);
    c.eud95_write(body,(original_button&0xffffu)|(((original_button>>16)^1u)<<16));
    c.eud95_validate_buttons95(e);auto button_save=save_game();auto button_hash=sync95();
    const auto* authored=c.eud95_button_blob95(e,body,20);need95(authored&&c.eud95_decode_button95(authored).icon==((original_button>>16)^1u),"Stock button cache did not read authored icon");
    restore_game(pristine);const auto* original=c.eud95_button_blob95(e,body,20);
    need95(original&&c.eud95_decode_button95(original).icon==(original_button>>16),"Stock button cache retained future bytes after rewind");
    restore_game(button_save);need95(sync95()==button_hash&&c.eud95_decode_button95(c.eud95_button_blob95(e,body,20)).icon==((original_button>>16)^1u),"Stock body snapshot lost its overlay/cache");
    auto invalid_old=old_schema97(9);restore_game(pristine);const auto stable=world95();
    rejects95([&]{restore_game(invalid_old);},"Schema9 admitted new stock-body address");need95(world95()==stable,"Legacy button rejection changed live state");
    for(uint32_t at=0x515be8u;at<0x5193a0u;at+=4)e.button_words[at]=c.eud96_original_button_word96(at);
    need95(e.button_words.size()==3566,"Original button domain bound changed");
    auto complete_table=save_game();restore_game(pristine);restore_game(complete_table);
    need95(e.button_words.size()==3566,"Schema10 retained historical750-word button cap");
    restore_game(pristine);std::cout<<"PASS schema10 terrain/stock-button persistence, cache rewind, bounds and atomic rejection\n";
}


static void legacy98(const std::string& map,const std::string& path){
    map95(map);auto bytes=file95(path);need95(bytes.size()>16&&bytes[8]==10,"Independent fixture is not schema10");
    if(!g_ui->game_st.eud_enabled95){int races[8]={1,1,1,1,1,1,1,1},controllers[8]={1,2,0,0,0,0,0,0};
        configured_init(640,480,0,races,controllers,2,true,false,false,nullptr,false,false,false);}

    const std::string current_host="Canonical lobby host";
    g_ui->rep.host_name98.fill(0);std::copy(current_host.begin(),current_host.end(),g_ui->rep.host_name98.begin());
    const auto host=g_ui->rep.host_name98;
    dirty_future101();restore_game(bytes);cleared_future101();
    need95(g_ui->rep.host_name98==host,"Pre11 migration ignored current canonical lobby host");
    need95(g_ui->rep.player_name=="Old local recorder, not a shared host","Legacy recorder fixture was not retained");
    need95(a_string(reinterpret_cast<const char*>(g_ui->rep.host_name98.data()))!=g_ui->rep.player_name,"Old local recorder became shared host");
    const auto initial_hash=sync95();
    if(g_ui->game_st.eud_enabled95){
        need95(g_ui->st.eud95.speed_intervals97[6]==21&&g_ui->st.eud95.game_brightness97==0xabcde01fu,"Schema10 raw pacing/brightness lost on migration");
    }
    std::ifstream expected(path+".continuation");need95(bool(expected),"Missing independent97 continuation");
    for(int i=0;i<241;++i){int frame;uint64_t digest,checksum;
        need95(bool(expected>>frame>>digest>>checksum),"Truncated independent97 continuation");
        if(g_ui->st.current_frame!=frame||legacy_digest98()!=digest||sim_checksum(g_ui->st)!=checksum){
            std::cerr<<"legacy98 frame "<<frame<<" actual "<<g_ui->st.current_frame<<" digest "<<legacy_digest98()<<" expected "<<digest<<" checksum "<<sim_checksum(g_ui->st)<<" expected "<<checksum<<'\n';
            need95(false,"Schema10 continuation differs from unchanged97 full native snapshot");
        }else ++checks95;
        if(i<240)native_step();
    }
    auto upgraded=save_game();need95(upgraded[8]==15,"Schema10 migration did not upgrade to15");
    g_ui->rep.host_name98.fill('F');restore_game(upgraded);need95(g_ui->rep.host_name98==host,"Schema14 forgot migrated shared host");
    // A legacy save has no old host identity. Each peer begins with the same
    // new lobby identity, even when its local recorder/viewpoint differs.
    g_ui->rep.player_name="Different recorder";restore_game(bytes);
    need95(sync95()==initial_hash&&g_ui->rep.host_name98==host,"Legacy host migration depends on local recorder");
    std::cout<<"PASS independent unchanged97 schema10 ordinary/EUD migration, full saved-state projection and240-frame continuation\n";
}


static void legacy99(const std::string& map,const std::string& path){
    map95(map);auto bytes=file95(path);need95(bytes.size()>16&&bytes[8]==11,"Independent fixture is not schema11");
    if(!g_ui->game_st.eud_enabled95){int races[8]={1,1,1,1,1,1,1,1},controllers[8]={1,2,0,0,0,0,0,0};
        configured_init(640,480,0,races,controllers,2,true,false,false,nullptr,false,false,false);}
    auto& e=g_ui->st.eud95;e.timing_profile99=2;e.provider_rate99=24;
    g_ui->rep.host_name98.fill('F');dirty_future101();restore_game(bytes);cleared_future101();
    need95(e.timing_profile99==0&&e.provider_rate99==24,"Schema11 migration retained future timing contract");
    need95(std::string(g_ui->rep.host_name98.begin(),g_ui->rep.host_name98.end())=="Independent98 saved host!","Schema11 migration lost exact25-byte host");
    if(g_ui->game_st.eud_enabled95){
        need95(e.iscript_extent98>g_ui->global_st.iscript.raw_data98.size(),"Schema11 migration lost raw animation extent");
        bool live_raw=false;for(auto* unit:bwgame::ptr(g_ui->st.player_units[0]))
            if(unit->sprite&&unit->sprite->main_image&&unit->sprite->main_image->iscript_state.raw_mode98)live_raw=true;
        need95(live_raw,"Schema11 migration lost live raw animation cursor");
    }
    std::ifstream expected(path+".continuation");need95(bool(expected),"Missing independent98 continuation");
    int first=-1,last=-1;
    for(int i=0;i<241;++i){int frame;uint64_t digest,checksum;
        need95(bool(expected>>frame>>digest>>checksum),"Truncated independent98 continuation");
        if(first<0)first=frame;last=frame;
        if(g_ui->st.current_frame!=frame||legacy_digest99()!=digest||sim_checksum(g_ui->st)!=checksum){
            std::cerr<<"legacy99 frame "<<frame<<" actual "<<g_ui->st.current_frame<<" digest "<<legacy_digest99()<<" expected "<<digest<<" checksum "<<sim_checksum(g_ui->st)<<" expected "<<checksum<<'\n';
            need95(false,"Schema11 continuation differs from unchanged98 full native snapshot");
        }else ++checks95;
        need95(e.timing_profile99==0&&e.provider_rate99==24,"Legacy timing contract changed during continuation");
        if(i<240)native_step();
    }
    need95(last-first==240,"Independent98 fixture did not advance240 actual frames");
    auto upgraded=save_game();need95(upgraded[8]==15,"Schema11 migration did not upgrade to15");
    const auto before=world95();const auto hash=sync95();e.timing_profile99=1;e.provider_rate99=24;
    restore_game(upgraded);need95(world95()==before&&sync95()==hash&&e.timing_profile99==0,"Schema14 lost migrated timing state");
    auto zero=file95(path+".framezero");e.timing_profile99=2;restore_game(zero);
    need95(e.timing_profile99==0&&e.provider_rate99==24,"Schema11 framezero migration invented a timing contract");
    std::cout<<"PASS independent unchanged98 schema11 ordinary/EUD migration, raw animation state, host and240-frame full-world continuation\n";
}


static void old_replay99(const std::string& path){
    // This original is exported and self-replayed by the unchanged98 binary.
    // Verify its actual footer marker/version without asking the99 parser to
    // admit an obsolete engine. No footer relabeling is used in this test.
    const auto bytes=file95(path);size_t footer=bytes.size(),matches=0;
    for(size_t at=0;at+12<=bytes.size();++at){
        uint64_t magic=0;for(unsigned n=0;n<8;++n)magic|=uint64_t(bytes[at+n])<<(8*n);
        if(magic==native_replay::MAGIC){footer=at;++matches;}
    }
    need95(matches==1&&native_replay::u32(bytes.data()+footer+8)==98,"Replay fixture was not genuinely exported by98");
    std::ifstream proof(path+".frames");int frame=0,count=0;uint64_t hash;
    while(proof>>frame>>hash){need95(frame==++count,"Old replay proof frame is not contiguous");}
    need95(count==720,"Original98 fixture lacked its720-frame self-replay proof");
    need95(g_ui&&g_campaign&&!native_replay::active,"Version rejection fixture needs a live game");
    const auto before=world95();const auto shared=sync95();auto* live=g_ui;
    auto reject_version=[&](bool open){
        bool rejected=false;std::string message;
        try{if(open)native_replay::open(bytes.data(),bytes.size());else native_replay::parse(bytes.data(),bytes.size());}
        catch(const std::exception& error){rejected=true;message=error.what();}
        need95(rejected&&message.find("different version")!=std::string::npos,"Old replay did not explain its engine-version incompatibility");
        need95(g_ui==live&&!native_replay::active&&world95()==before&&sync95()==shared,"Rejected98 replay mutated live101 game");
    };
    reject_version(false);reject_version(true);
    std::cout<<"PASS genuine98 replay rejected with clear version error and unchanged live101 world\n";
}

static void legacy100(const std::string& map,const std::string& path,unsigned profile){
    map95(map);auto bytes=file95(path);need95(bytes.size()>16&&bytes[8]==12,"Independent99 fixture is not schema12");
    if(!g_ui->game_st.eud_enabled95){int races[8]={1,1,1,1,1,1,1,1},controllers[8]={1,2,0,0,0,0,0,0};
        configured_init(640,480,0,races,controllers,2,true,false,false,nullptr,false,false,false);}
    auto& e=g_ui->st.eud95;e.timing_profile99=profile==1?2:1;e.provider_rate99=7;
    g_ui->rep.host_name98.fill('F');dirty_future101();restore_game(bytes);cleared_future101();
    need95(e.timing_profile99==profile&&e.provider_rate99==24,"Schema12 did not restore timing profile/provider");
    need95(!g_ui->st.independent_flingy_active100&&!g_ui->st.independent_flingy100.sprite,"Schema12 invented an independent flingy");
    need95(std::string(g_ui->rep.host_name98.begin(),g_ui->rep.host_name98.end())=="Independent99 saved host!","Schema12 lost exact25-byte host");
    if(g_ui->game_st.eud_enabled95){
        need95(e.scratch.at(0x58f44cu)==0x12345678u&&e.scratch.at(0x5967ecu)==0xfedcba98u,"Schema12 lost bounded BWGame tail storage");
        need95((g_ui->st.tiles_mega_tile_index.back()&0x8000u)!=0,"Schema12 lost packed live-terrain marker");
    }
    std::ifstream expected(path+".continuation");need95(bool(expected),"Missing independent99 continuation");
    int first=-1,last=-1;
    for(int i=0;i<241;++i){int frame;uint64_t digest,checksum;
        need95(bool(expected>>frame>>digest>>checksum),"Truncated independent99 continuation");
        if(first<0)first=frame;last=frame;
        if(g_ui->st.current_frame!=frame||legacy_digest100()!=digest||sim_checksum(g_ui->st)!=checksum){
            std::cerr<<"legacy100 frame "<<frame<<" actual "<<g_ui->st.current_frame<<" digest "<<legacy_digest100()<<" expected "<<digest<<" checksum "<<sim_checksum(g_ui->st)<<" expected "<<checksum<<'\n';
            need95(false,"Schema12 continuation differs from unchanged99 full native snapshot");
        }else ++checks95;
        need95(e.timing_profile99==profile&&e.provider_rate99==24,"Saved timing profile changed during continuation");
        if(i<240)native_step();
    }
    need95(last-first==240,"Independent99 fixture did not advance240 actual frames");
    auto upgraded=save_game();need95(upgraded[8]==15,"Schema12 did not upgrade to15");
    const auto before=world95();const auto hash=sync95();e.timing_profile99=profile==1?2:1;e.provider_rate99=1;
    restore_game(upgraded);need95(world95()==before&&sync95()==hash&&e.timing_profile99==profile,"Schema14 lost migrated99 world/timing");
    auto zero=file95(path+".framezero");e.timing_profile99=profile==1?2:1;restore_game(zero);
    need95(e.timing_profile99==profile&&e.provider_rate99==24,"Schema12 framezero lost timing contract");
    need95(!g_ui->st.independent_flingy_active100&&!g_ui->st.independent_flingy100.sprite,"Schema12 framezero invented a flingy");
    std::cout<<"PASS independent unchanged99 schema12 profile"<<profile<<" migration, terrain/tail state and240-frame full-world continuation\n";
}

static void old_replay100(const std::string& path){
    const auto bytes=file95(path);size_t footer=bytes.size(),matches=0;
    for(size_t at=0;at+12<=bytes.size();++at){uint64_t magic=0;for(unsigned n=0;n<8;++n)magic|=uint64_t(bytes[at+n])<<(8*n);
        if(magic==native_replay::MAGIC){footer=at;++matches;}}
    need95(matches==1&&native_replay::u32(bytes.data()+footer+8)==99,"Replay fixture was not genuinely exported by99");
    std::ifstream proof(path+".frames");int frame=0,count=0;uint64_t hash;
    while(proof>>frame>>hash)need95(frame==++count,"Old99 replay proof is not contiguous");
    need95(count==720,"Original99 fixture lacked720-frame self-replay proof");
    need95(g_ui&&g_campaign&&!native_replay::active,"Version rejection needs a live game");
    const auto before=world95();const auto shared=sync95();auto* live=g_ui;
    for(bool open:{false,true}){bool rejected=false;std::string message;
        try{if(open)native_replay::open(bytes.data(),bytes.size());else native_replay::parse(bytes.data(),bytes.size());}
        catch(const std::exception& error){rejected=true;message=error.what();}
        need95(rejected&&message.find("different version")!=std::string::npos,"Old99 replay did not explain engine-version incompatibility");
        need95(g_ui==live&&!native_replay::active&&world95()==before&&sync95()==shared,"Rejected99 replay mutated live101 game");
    }
    std::cout<<"PASS genuine99 replay rejected with clear version error and unchanged live101 world\n";
}

static void legacy101(const std::string& map,const std::string& path,unsigned profile){
    map95(map);auto bytes=file95(path);need95(bytes.size()>16&&bytes[8]==13,"Independent100 fixture is not schema13");
    if(!g_ui->game_st.eud_enabled95){int races[8]={1,1,1,1,1,1,1,1},controllers[8]={1,2,0,0,0,0,0,0};
        configured_init(640,480,0,races,controllers,2,true,false,false,nullptr,false,false,false);}
    auto& e=g_ui->st.eud95;e.timing_profile99=profile==1?2:1;e.provider_rate99=7;
    g_ui->rep.host_name98.fill('F');dirty_future101();restore_game(bytes);cleared_future101();
    need95(e.timing_profile99==profile&&e.provider_rate99==24,"Schema13 did not restore timing profile/provider");
    need95(std::string(g_ui->rep.host_name98.begin(),g_ui->rep.host_name98.end())=="Independent100 saved host","Schema13 lost exact25-byte host");
    if(g_ui->game_st.eud_enabled95){
        need95(e.scratch.at(0x58f44cu)==0x12345678u&&e.scratch.at(0x5967ecu)==0xfedcba98u,"Schema13 lost bounded BWGame tail storage");
        need95((g_ui->st.tiles_mega_tile_index.back()&0x8000u)!=0,"Schema13 lost packed live-terrain marker");
        const auto& f=g_ui->st.independent_flingy100;
        need95(g_ui->st.independent_flingy_active100&&f.sprite&&f.flingy_type,"Schema13 lost active independent flingy");
        need95(f.current_speed==fp8::integer(3)&&f.velocity.y==fp8::integer(-2),"Schema13 lost retained dormant motion in active slot");
    }else need95(!g_ui->st.independent_flingy_active100&&!g_ui->st.independent_flingy100.sprite,"Schema13 ordinary migration invented a flingy");
    std::ifstream expected(path+".continuation");need95(bool(expected),"Missing independent100 continuation");
    int first=-1,last=-1;unsigned active=0,dormant=0;bool moved=false;const xy origin=g_ui->st.independent_flingy100.position;
    for(int i=0;i<241;++i){int frame,old_active,x,y;uint64_t digest,checksum;
        need95(bool(expected>>frame>>digest>>checksum>>old_active>>x>>y),"Truncated independent100 continuation");
        if(first<0)first=frame;last=frame;
        if(g_ui->st.current_frame!=frame||legacy_digest101()!=digest||sim_checksum(g_ui->st)!=checksum){
            std::cerr<<"legacy101 frame "<<frame<<" actual "<<g_ui->st.current_frame<<" digest "<<legacy_digest101()<<" expected "<<digest<<" checksum "<<sim_checksum(g_ui->st)<<" expected "<<checksum<<'\n';
            need95(false,"Schema13 continuation differs from unchanged100 full native snapshot");
        }else ++checks95;
        const auto& f=g_ui->st.independent_flingy100;
        need95(int(g_ui->st.independent_flingy_active100)==old_active&&f.position==xy(x,y),"Migrated independent lifecycle or motion differs");
        if(g_ui->st.independent_flingy_active100){++active;if(f.position!=origin)moved=true;}else ++dormant;
        need95(e.timing_profile99==profile&&e.provider_rate99==24,"Saved100 timing profile changed during continuation");
        if(i<240)native_step();
    }
    need95(last-first==240,"Independent100 fixture did not advance240 actual frames");
    unsigned old_active=0,old_dormant=0;bool old_moved=false;std::ifstream lifecycle(path+".lifecycle");
    need95(bool(lifecycle>>old_active>>old_dormant>>old_moved),"Missing independent100 lifecycle proof");
    need95(active==old_active&&dormant==old_dormant&&moved==old_moved,"Migrated100 lifecycle summary differs");
    if(g_ui->game_st.eud_enabled95)need95(active&&dormant&&moved,"Migrated100 fixture did not exercise active/dormant lifetime");
    auto upgraded=save_game();need95(upgraded[8]==15,"Schema13 did not upgrade to15");
    const auto before=world95();const auto hash=sync95();e.timing_profile99=profile==1?2:1;e.provider_rate99=1;
    restore_game(upgraded);need95(world95()==before&&sync95()==hash&&e.timing_profile99==profile,"Schema14 lost migrated100 world/timing");
    auto zero=file95(path+".framezero");e.timing_profile99=profile==1?2:1;dirty_future101();restore_game(zero);cleared_future101();
    need95(e.timing_profile99==profile&&e.provider_rate99==24,"Schema13 framezero lost timing contract");
    need95(!g_ui->st.independent_flingy_active100&&!g_ui->st.independent_flingy100.sprite,"Schema13 framezero retained future flingy");
    std::cout<<"PASS independent unchanged100 schema13 profile"<<profile<<" migration, active/dormant flingy state and240-frame full-world continuation\n";
}

static void old_replay101(const std::string& path){
    const auto bytes=file95(path);size_t footer=bytes.size(),matches=0;
    for(size_t at=0;at+12<=bytes.size();++at){uint64_t magic=0;for(unsigned n=0;n<8;++n)magic|=uint64_t(bytes[at+n])<<(8*n);
        if(magic==native_replay::MAGIC){footer=at;++matches;}}
    need95(matches==1&&native_replay::u32(bytes.data()+footer+8)==100,"Replay fixture was not genuinely exported by100");
    std::ifstream proof(path+".frames");int frame=0,count=0;uint64_t hash;
    while(proof>>frame>>hash)need95(frame==++count,"Old100 replay proof is not contiguous");
    need95(count==720,"Original100 fixture lacked720-frame self-replay proof");
    need95(g_ui&&g_campaign&&!native_replay::active,"Version rejection needs a live game");
    const auto before=world95();const auto shared=sync95();auto* live=g_ui;
    for(bool open:{false,true}){bool rejected=false;std::string message;
        try{if(open)native_replay::open(bytes.data(),bytes.size());else native_replay::parse(bytes.data(),bytes.size());}
        catch(const std::exception& error){rejected=true;message=error.what();}
        need95(rejected&&message.find("different version")!=std::string::npos,"Old100 replay did not explain engine-version incompatibility");
        need95(g_ui==live&&!native_replay::active&&world95()==before&&sync95()==shared,"Rejected100 replay mutated live101 game");
    }
    std::cout<<"PASS genuine100 replay rejected with clear version error and unchanged live101 world\n";
}

static void dirty_future102(){g_ui->st.eud95.repulse_unused_words102[0x7600723cu]=0x12345678u;g_ui->st.eud95.presentation_words102[0x513b68u]=0x12345678u;}
static void cleared_future102(){need95(g_ui->st.eud95.repulse_unused_words102.empty(),"Schema14 retained future repulsion backing");need95(g_ui->st.eud95.presentation_words102.empty(),"Schema14 retained future presentation overlay");}
static void legacy102(const std::string& map,const std::string& path,unsigned profile){
    map95(map);auto bytes=file95(path);need95(bytes.size()>16&&bytes[8]==14,"Independent101 fixture is not schema14");
    if(!g_ui->game_st.eud_enabled95){int races[8]={1,1,1,1,1,1,1,1},controllers[8]={1,2,0,0,0,0,0,0};
        configured_init(640,480,0,races,controllers,2,true,false,false,nullptr,false,false,false);}
    auto& e=g_ui->st.eud95;e.timing_profile99=profile==1?2:1;e.provider_rate99=7;
    g_ui->rep.host_name98.fill('F');dirty_future102();restore_game(bytes);cleared_future102();
    need95(e.timing_profile99==profile&&e.provider_rate99==24,"Schema14 did not restore timing profile/provider");
    need95(std::string(g_ui->rep.host_name98.begin(),g_ui->rep.host_name98.end())=="Independent101 saved host","Schema14 lost exact25-byte host");
    if(g_ui->game_st.eud_enabled95){
        need95(e.scratch.at(0x58f44cu)==0x12345678u&&e.scratch.at(0x5967ecu)==0xfedcba98u,"Schema14 lost bounded BWGame tail storage");
        need95((g_ui->st.tiles_mega_tile_index.back()&0x8000u)!=0,"Schema14 lost packed live-terrain marker");
        const auto& f=g_ui->st.independent_flingy100;
        need95(g_ui->st.independent_flingy_active100&&f.sprite&&f.flingy_type,"Schema14 lost active independent flingy");
        need95(f.current_speed==fp8::integer(3)&&f.velocity.y==fp8::integer(-2),"Schema14 lost retained dormant motion in active slot");
    }else need95(!g_ui->st.independent_flingy_active100&&!g_ui->st.independent_flingy100.sprite,"Schema14 ordinary migration invented a flingy");
    std::ifstream field_proof(path+".state101");int live_index=-1,dormant_index=-1;
    need95(bool(field_proof>>live_index>>dormant_index),"Missing original101 field proof");
    if(g_ui->game_st.eud_enabled95){
        need95(g_ui->st.eud_chat_mode101[0]==1,"Schema14 lost chat mode");
        need95(e.archive_changed101&&eud_archive_list101::search_order(e.archive_links101)[0]==eud_archive_list101::map_id,"Schema14 lost committed archive order");
        need95(!e.minimap_words101.empty(),"Schema14 lost unit/minimap palette overlay");
        auto* live=g_ui->st.units_container.try_get(live_index);auto* dormant=g_ui->st.units_container.try_get(dormant_index);
        need95(live&&dormant,"Schema14 lost secondary-order fixture slots");
        need95(live->secondary_order_position101==0x12345678u&&live->secondary_order_state==0x5a&&live->current_build_unit==live,"Schema14 lost live secondary-order fields");
        need95(dormant->secondary_order_type&&dormant->secondary_order_type->id==Orders::Nothing&&dormant->secondary_order_position101==0x87654321u&&dormant->secondary_order_state==0x6b&&dormant->current_build_unit==live,"Schema14 lost dormant secondary-order fields");
    }else need95(live_index==-1&&dormant_index==-1,"Ordinary101 fixture invented EUD metadata");
    std::ifstream expected(path+".continuation");need95(bool(expected),"Missing independent101 continuation");
    int first=-1,last=-1;unsigned active=0,dormant=0;bool moved=false;const xy origin=g_ui->st.independent_flingy100.position;
    for(int i=0;i<241;++i){int frame,old_active,x,y;uint64_t digest,checksum;
        need95(bool(expected>>frame>>digest>>checksum>>old_active>>x>>y),"Truncated independent101 continuation");
        if(first<0)first=frame;last=frame;
        if(g_ui->st.current_frame!=frame||legacy_digest102()!=digest||sim_checksum(g_ui->st)!=checksum){
            std::cerr<<"legacy101 frame "<<frame<<" actual "<<g_ui->st.current_frame<<" digest "<<legacy_digest102()<<" expected "<<digest<<" checksum "<<sim_checksum(g_ui->st)<<" expected "<<checksum<<'\n';
            need95(false,"Schema14 continuation differs from unchanged101 full native snapshot");
        }else ++checks95;
        const auto& f=g_ui->st.independent_flingy100;
        need95(int(g_ui->st.independent_flingy_active100)==old_active&&f.position==xy(x,y),"Migrated independent lifecycle or motion differs");
        if(g_ui->st.independent_flingy_active100){++active;if(f.position!=origin)moved=true;}else ++dormant;
        need95(e.timing_profile99==profile&&e.provider_rate99==24,"Saved101 timing profile changed during continuation");
        if(i<240)native_step();
    }
    need95(last-first==240,"Independent101 fixture did not advance240 actual frames");
    unsigned old_active=0,old_dormant=0;bool old_moved=false;std::ifstream lifecycle(path+".lifecycle");
    need95(bool(lifecycle>>old_active>>old_dormant>>old_moved),"Missing independent101 lifecycle proof");
    need95(active==old_active&&dormant==old_dormant&&moved==old_moved,"Migrated101 lifecycle summary differs");
    if(g_ui->game_st.eud_enabled95)need95(active&&dormant&&moved,"Migrated101 fixture did not exercise active/dormant lifetime");
    auto upgraded=save_game();need95(upgraded[8]==15,"Schema14 did not upgrade to15");
    const auto before=world95();const auto hash=sync95();e.timing_profile99=profile==1?2:1;e.provider_rate99=1;
    restore_game(upgraded);need95(world95()==before&&sync95()==hash&&e.timing_profile99==profile,"Schema14 lost migrated101 world/timing");
    auto zero=file95(path+".framezero");e.timing_profile99=profile==1?2:1;dirty_future102();restore_game(zero);cleared_future102();
    need95(e.timing_profile99==profile&&e.provider_rate99==24,"Schema14 framezero lost timing contract");
    need95(!g_ui->st.independent_flingy_active100&&!g_ui->st.independent_flingy100.sprite,"Schema14 framezero retained future flingy");
    need95(!e.archive_changed101&&e.minimap_words101.empty()&&g_ui->st.eud_chat_mode101[0]==0,"Schema14 framezero retained future archive/palette/chat state");
    std::cout<<"PASS independent unchanged101 schema14 profile"<<profile<<" migration, active/dormant flingy state and240-frame full-world continuation\n";
}

static void old_replay102(const std::string& path){
    const auto bytes=file95(path);size_t footer=bytes.size(),matches=0;
    for(size_t at=0;at+12<=bytes.size();++at){uint64_t magic=0;for(unsigned n=0;n<8;++n)magic|=uint64_t(bytes[at+n])<<(8*n);
        if(magic==native_replay::MAGIC){footer=at;++matches;}}
    need95(matches==1&&native_replay::u32(bytes.data()+footer+8)==101,"Replay fixture was not genuinely exported by101");
    std::ifstream proof(path+".frames");int frame=0,count=0;uint64_t hash;
    while(proof>>frame>>hash)need95(frame==++count,"Old101 replay proof is not contiguous");
    need95(count==720,"Original101 fixture lacked720-frame self-replay proof");
    need95(g_ui&&g_campaign&&!native_replay::active,"Version rejection needs a live game");
    const auto before=world95();const auto shared=sync95();auto* live=g_ui;
    for(bool open:{false,true}){bool rejected=false;std::string message;
        try{if(open)native_replay::open(bytes.data(),bytes.size());else native_replay::parse(bytes.data(),bytes.size());}
        catch(const std::exception& error){rejected=true;message=error.what();}
        need95(rejected&&message.find("different version")!=std::string::npos,"Old101 replay did not explain engine-version incompatibility");
        need95(g_ui==live&&!native_replay::active&&world95()==before&&sync95()==shared,"Rejected100 replay mutated live102 game");
    }
    std::cout<<"PASS genuine101 replay rejected with clear version error and unchanged live102 world\n";
}


int main(int argc,char** argv){try{
    std::cout<<std::unitbuf;if(argc!=33)return 2;const std::string d=argv[1];
    open_archive(0,d+"/StarDat.mpq");open_archive(1,d+"/BrooDat.mpq");open_archive(2,d+"/patch_rt.mpq");
    legacy102(argv[2],argv[27],0);legacy102(argv[3],argv[28],1);legacy102(argv[3],argv[29],2);old_replay102(argv[30]);old_replay102(argv[31]);old_replay102(argv[32]);
    colors99(argv[14]);legacy101(argv[2],argv[21],0);legacy101(argv[3],argv[22],1);legacy101(argv[3],argv[23],2);old_replay101(argv[24]);old_replay101(argv[25]);old_replay101(argv[26]);legacy100(argv[2],argv[15],0);legacy100(argv[3],argv[16],1);legacy100(argv[3],argv[17],2);old_replay100(argv[18]);old_replay100(argv[19]);old_replay100(argv[20]);admission95();scout96(argv[2]);defence96(argv[2]);legacy96(argv[2],argv[4]);legacy96(argv[3],argv[5]);legacy97(argv[2],argv[6]);legacy97(argv[3],argv[7]);legacy98(argv[2],argv[8]);legacy98(argv[3],argv[9]);legacy99(argv[2],argv[10]);legacy99(argv[3],argv[11]);old_replay99(argv[12]);old_replay99(argv[13]);snapshot95(argv[3]);extension96(argv[3]);terrain_buttons97(argv[3]);raw_state97(argv[3]);layout97(argv[3]);region_save97(argv[2]);guard_save97(argv[2]);replay95(argv[3]);close_game();
    std::cout<<"PASS "<<checks95<<" EUD102 save/replay/admission checks\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}}
