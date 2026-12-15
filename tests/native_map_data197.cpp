// Preserve native DAT geometry, match-local mutable fields and authored UNIT routing.
#define main original_ums_test
#include "native_ums_integration89.cpp"
#undef main

static void open_map197(const std::string& path, bool two_humans = false) {
    close_game();
    open_archive(3, path);
    const int races[8] = {1,1,1,1,1,1,1,1};
    const int controllers[8] = {1, two_humans ? 1 : 0,0,0,0,0,0,0};
    std::array<std::string,8> names{};
    names[0] = u8"藍";
    names[1] = u8"샛별";
    configured_init(640,480,0,races,controllers,0,true,false,two_humans,
                    nullptr,false,false,true,nullptr,&names);
}

static void dat_layout197() {
    const std::array<uint8_t,8> pairs = {99,1,11,2,12,3,255,100};
    data_loading::data_reader_le r(pairs.data(), pairs.data()+pairs.size());
    need89(r.get<uint8_t>()==99,"interleaved-byte prefix");
    std::array<xy,3> coords{};
    data_loading::read_array<uint8_t>(r,3,[&](size_t i){return &coords.at(i);});
    need89(coords[0]==xy(1,11) && coords[1]==xy(2,12) && coords[2]==xy(3,255) &&
           r.get<uint8_t>()==100 && !r.left(),"unsigned interleaved byte columns");
    const std::array<uint8_t,12> words = {0x22,0x11,0x40,1,0x80,2,0xff,0xff,0,0x80,0x44,0x33};
    data_loading::data_reader_le wr(words.data(),words.data()+words.size());
    need89(wr.get<uint16_t>()==0x1122,"interleaved-word prefix");
    data_loading::read_array<uint16_t>(wr,2,[&](size_t i){return &coords.at(i);});
    need89(coords[0]==xy(320,640) && coords[1]==xy(65535,32768) &&
           wr.get<uint16_t>()==0x3344 && !wr.left(),"unsigned interleaved word columns");
    auto stock=g_ui->global_st.units_dat;
    auto write_word=[&](size_t off,int value){stock.at(off)=uint8_t(value);stock.at(off+1)=uint8_t(uint16_t(value)>>8);};
    // Independent units.dat offsets: 228 placement pairs, then 96 building-only
    // add-on offsets (base unit 106), then 228 four-word collision rectangles.
    for(int i=0;i<2;++i) {
        write_word(11284+4*i,16+i);write_word(11286+4*i,100+i);
        write_word(12196+4*i,-7-i);write_word(12198+4*i,13+i);
        for(int j=0;j<4;++j)write_word(12580+8*i+2*j,2+4*i+j);
    }
    auto decoded=data_loading::load_units_dat(stock);
    for(int i=0;i<2;++i) {
        const auto& u=decoded.vec.at(i);
        need89(u.placement_size==xy(16+i,100+i) && decoded.vec.at(106+i).addon_position==xy(-7-i,13+i),
               "native placement or signed add-on offsets");
        need89(u.dimensions.from==xy(2+4*i,3+4*i) && u.dimensions.to==xy(4+4*i,5+4*i),
               "native rectangle rows or columns transposed");
    }
    stock.pop_back();
    bool rejected=false;
    try{data_loading::load_units_dat(stock);}catch(const std::exception&){rejected=true;}
    need89(rejected,"truncated DAT admitted");
    std::cout<<"PASS 33 unsigned packed bytes/words, signed add-on offsets, physical DAT pair/quad layout and truncation\n";
}

static std::string snapshot_path197(const std::string& row) {
    const auto pos=row.rfind("\ts");
    need89(pos!=std::string::npos,"Play WAV queued a mutable ID without its action-time path");
    const auto hex=row.substr(pos+2);
    need89(!(hex.size()%2) && hex.size()<=518,"invalid captured path length");
    std::string out;
    for(size_t i=0;i<hex.size();i+=2)out+=char(std::stoi(hex.substr(i,2),nullptr,16));
    return out;
}
static void mutable_data197(const std::string& path) {
    auto& c=*g_campaign;
    c.eud95_initialize();
    const auto immutable=c.global_st.units_dat;
    const unsigned hp_address=0x662350, art_address=0x6644f8;
    const unsigned stock_hp=c.eud95_read(hp_address);
    const unsigned stock_art=c.eud95_read(art_address);
    need89(stock_hp==40u*256 && count89(UnitTypes::Terran_Marine,0)==1,"bad stock control");
    const uint8_t firebat=immutable.at(size_t(UnitTypes::Terran_Firebat));
    need89(firebat!=(stock_art&255),"independent graphics case");
    c.eud95_write(art_address,firebat,255);
    auto* preexisting=find89(UnitTypes::Terran_Marine,0);
    c.events.clear();
    for(int i=0;i<64 && count89(UnitTypes::Terran_Marine,0)<2;++i)native_step();
    need89(c.eud95_read(hp_address)==99u*256 && count89(UnitTypes::Terran_Marine,0)==2,"authored DAT write/create");
    unit_t* created=nullptr;
    for(auto* u:ptr(c.st.player_units[0]))
        if(u!=preexisting && c.unit_is(u,UnitTypes::Terran_Marine))created=u;
    need89(created && created->hp.integer_part()==99 && unsigned(created->flingy_type->id)==firebat &&
           created->sprite->sprite_type==created->flingy_type->sprite,"spawn did not use modified HP and graphics");
    need89(preexisting->hp.integer_part()==40 && unsigned(preexisting->flingy_type->id)==(stock_art&255),
           "DAT edit changed existing unit HP or graphics");
    need89(c.global_st.units_dat==immutable && c.eud95_read(art_address)==((stock_art&~255u)|firebat),
           "DAT writes contaminated imported bytes or adjacent graphics IDs");
    auto saved=save_game();const auto hash=sync89();
    c.eud95_write(hp_address,33*256);
    restore_game(saved);
    need89(sync89()==hash && g_campaign->eud95_read(hp_address)==99*256,"save lost DAT and spawn state");
    std::cout<<"PASS 42 authored Create Unit uses edited HP and graphics; existing unit, neighbor bytes, installed DAT and saved state verified\n";

    std::vector<std::string> paths;
    std::istringstream rows(openbw_campaign_events());
    for(std::string row;std::getline(rows,row);)
        if(row.rfind("8\t",0)==0)paths.push_back(snapshot_path197(row));
    need89(paths==std::vector<std::string>{"staredit/wav/b.wav","staredit/wav/c.wav",std::string(259,'x')},
           "Play WAV did not preserve each action's filename across STR rewrites");
    for(size_t i=0;i<2;++i) {
        a_string name(paths[i].begin(),paths[i].end());
        optional_audio102::effect(0x10003,&name);
        const auto& voice=naudio::voices.at(48+i);
        const float expected=i?.5f:.25f;
        need89(voice.effect_id==3 && voice.clip && !voice.clip->pcm.empty() &&
               std::abs(voice.clip->pcm[0]-expected)<0.001f,"captured event played wrong PCM");
    }
    g_campaign->st.updated_rules197=false;
    trigger::action a{};a.type=8;a.sound_index=3;
    g_campaign->on_scenario_action(0,a);
    need89(g_campaign->events=="8\t0\t3\t0\t0\n","old saved game changed event format");
    open_map197(path);
    g_campaign->eud95_initialize();
    need89(g_campaign->eud95_read(hp_address)==stock_hp && g_campaign->eud95_read(art_address)==stock_art,
           "next match inherited previous DAT mutations");
    std::cout<<"PASS 42 new match isolated; 43 same-frame audio mutations, padded STR id, 259-byte path and two played PCM clips\n";
}

static void chat197(const std::string& path) {
    open_map197(path,true);
    auto& c=*g_campaign;
    c.eud95_initialize();
    for(int owner=0;owner<2;++owner){c.st.eud95.owner=owner;c.eud95_write(0x640b58,10);}
    const std::array<std::string,2> names={u8"藍",u8"샛별"};
    const std::string answer=u8"日本語";
    const int senders[]={0,1,0},lines[]={10,0,1};
    for(int turn=0;turn<3;++turn) {
        const int sender=senders[turn];
        const std::string body=turn==0?"x":answer;
        a_vector<uint8_t> command;
        bw_cmd(command).eud_chat96(reinterpret_cast<const uint8_t*>(body.data()),body.size());
        std::array<std::vector<uint8_t>,8> batch;
        batch[sender].assign(command.begin(),command.end());
        net_apply_all(batch);
        for(int viewer=0;viewer<2;++viewer) {
            c.st.eud95.owner=viewer;
            const unsigned line=lines[turn],next=(line+1)%11;
            need89(c.eud95_read(0x640b58)==next,"message cursor failed to wrap");
            std::string expected=names[sender]+":";expected+=char(viewer==sender?7:2);expected+=" "+body;
            for(size_t i=0;i<=expected.size();++i) {
                const auto byte=c.eud95_read_bytes(0x640b60+line*218+i,1);
                need89(byte==(i==expected.size()?0:uint8_t(expected[i])),"recipient chat bytes differ");
            }
        }
        while(net_remaining)net_step();
    }
    for(int turn=0;turn<40 && c.deaths[0][112]!=1;++turn) {
        std::array<std::vector<uint8_t>,8> empty;
        net_apply_all(empty);
        while(net_remaining)net_step();
    }
    need89(c.deaths[0][110]==0 && c.deaths[0][111]==1 && c.deaths[0][112]==1,
           "map failed to distinguish wrong, remote and local answers by player name");
    c.st.eud95.owner=0;
    const unsigned where=0x640b60+2*218+4;
    const auto before=c.eud95_read(where-4),after=c.eud95_read(where+4);
    c.eud95_write(where,0x44434241);
    c.eud95_write(where,0x00800000,0x00ff0000);
    need89(c.eud95_read(where)==0x44804241 && c.eud95_read(where-4)==before && c.eud95_read(where+4)==after,
           "masked message-line write affected neighboring bytes");
    c.eud95_write(0x640b58,7);
    auto save=net_save();
    c.eud95_write(where,0);
    net_restore(save);
    need89(c.eud95_read(where)==0x44804241 && c.eud95_read(0x640b58)==7,"chat-line save/cursor");
    std::cout<<"PASS 43 player-table/chat trigger matches UTF-8 name, local and remote recipient bytes, ring wrap, masked line writes and save\n";
}

static void placement197(const std::string& folder) {
    for(const auto file:{"routing","closed"}) {
        open_map197(folder+"/"+file+".scx");
        need89(count89(UnitTypes::Terran_Marine,0)==0 && count89(UnitTypes::Terran_Ghost,1)==0,
               "non-neutral or closed placement passed melee slot");
        need89(count89(UnitTypes::Resource_Mineral_Field,0)==1 &&
               count89(UnitTypes::Resource_Mineral_Field_Type_3,11)==1,"neutral resource routing");
        need89(g_ui->game_st.start_locations[0]==xy(384,384) && g_ui->game_st.start_locations[1]==xy(896,896) &&
               count89(UnitTypes::Special_Start_Location,0)==0,"start marker routed as a unit");
        if (std::string(file)=="closed") {
            native_step();
            auto replay=native_replay::save();
            const auto parsed=native_replay::parse(replay.data(),replay.size());
            need89(parsed.rules.present && parsed.classicSize+9<replay.size(),"missing StarDroid replay footer");
            replay[parsed.classicSize+8]=196;
            const auto checksum=native_save::hash_bytes(replay.data(),replay.size()-8);
            for(unsigned i=0;i<8;++i)replay[replay.size()-8+i]=uint8_t(checksum>>(i*8));
            bool old_rules=false;
            try {native_replay::open(replay.data(),replay.size());}
            catch (const std::exception& e){old_rules=std::string(e.what()).find("invalid unit type")!=std::string::npos;}
            need89(old_rules,"legacy replay changed its UNIT validation order");
        }
    }
    bool rejected=false;
    try {open_map197(folder+"/active.scx");}
    catch(const std::exception& e){rejected=std::string(e.what()).find("invalid unit type")!=std::string::npos;}
    need89(rejected,"active invalid unit type admitted");
    std::cout<<"PASS 52 stock neutral resources, start metadata, melee creation flag and closed slots before invalid type validation; live invalid ID rejected\n";
}

int main(int argc,char** argv) {
    try {
        need89(argc==3,"pass core and map directories");
        core89(argv[1]);const std::string folder=argv[2];
        open_map197(folder+"/data.scx");
        dat_layout197();mutable_data197(folder+"/data.scx");
        chat197(folder+"/chat.scx");placement197(folder);close_game();
        return 0;
    } catch(const std::exception& e) {std::cerr<<e.what()<<'\n';return 1;}
}
