#define main retained_save95_main
#include "native_eud_save95.cpp"
#undef main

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
        g_campaign->ai_validate_defence96();
    };
    g_campaign->ai_defence_floor96(g_campaign->towns[0],38,1);
    g_campaign->ai_defence_floor96(g_campaign->extra_towns[0][0],38,3);
    run(0,{19,2,37,0,23,3,37,0,20,4,37,0,24,5,38,0,36});
    run(1,{19,6,37,0,36});
    need95(g_campaign->towns[0].defence[37]==4&&g_campaign->extra_towns[0][0].defence[38]==5,"Defence list counts were not projected to every owner town");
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
    run(0,{27,36},1);need95(g_campaign->towns[0].defence[37]==4&&g_campaign->defence_lists96[0][0][0]==0
        &&g_campaign->defence_lists96[0][4][0]==0&&g_campaign->towns[1].defence[37]==6,"ClearGG did not clear both global lists or altered another category/player");
    run(0,{28,36});need95(!g_campaign->towns[0].defence[37]&&g_campaign->towns[0].defence[38]==1
        &&g_campaign->extra_towns[0][0].defence[38]==3,"ClearAG retained category targets or erased explicit town floors");
    run(0,{21,2,39,0,25,3,39,0,22,4,43,0,26,5,43,0,29,36});
    need95(!g_campaign->towns[0].defence[39]&&g_campaign->towns[0].defence[43]==5,"ClearGA affected the wrong category");
    run(0,{30,36});need95(!g_campaign->towns[0].defence[43],"ClearAA retained its build/use category");
    run(0,{19,10,37,0,19,10,38,0,19,10,39,0,36});
    need95(g_campaign->defence_lists96[0][0][9]==38&&g_campaign->defence_lists96[0][0][10]==39
        &&g_campaign->defence_lists96[0][0][19]==39&&!g_campaign->towns[0].defence[39],"Defence append did not preserve order or capacity20");
    run(0,{27,19,11,37,0,19,1,228,0,19,1,255,255,36});
    need95(!g_campaign->defence_lists96[0][0][0],"Invalid defence quantity/unit was not ignored with operands consumed");
    std::cout<<"PASS global defence build/use compositions, paired clears, capacity, floors and atomic save validation\n";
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
    restore_game(bytes);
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
    auto upgraded=save_game();need95(upgraded[8]==9,"New save did not use schema9");
    const auto before=world95();restore_game(upgraded);need95(world95()==before,"Schema9 upgrade changed world");
    std::cout<<"PASS independent95 schema8 migration and240-frame ordinary/EUD continuation\n";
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
        rejects95([&]{g_campaign->eud95_validate_restore();},"Non-expansion state admitted legacy location memory");expansion=true;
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

int main(int argc,char** argv){try{
    std::cout<<std::unitbuf;if(argc!=6)return 2;const std::string d=argv[1];
    open_archive(0,d+"/StarDat.mpq");open_archive(1,d+"/BrooDat.mpq");open_archive(2,d+"/patch_rt.mpq");
    admission95();scout96(argv[2]);defence96(argv[2]);legacy96(argv[2],argv[4]);legacy96(argv[3],argv[5]);snapshot95(argv[3]);extension96(argv[3]);replay95(argv[3]);close_game();
    std::cout<<"PASS "<<checks95<<" EUD96 save/replay/admission checks\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}}
