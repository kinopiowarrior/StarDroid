// Authored COLR bytes survive save and replay; malformed replay DWORD colors
// reject before replacing the live world. Independent block CRCs ensure these
// tests reach semantic validation rather than checksum rejection.
static void color_put99(std::vector<uint8_t>& bytes,size_t at,uint32_t value) {
    for(unsigned i=0;i<4;++i)bytes[at+i]=uint8_t(value>>(8*i));
}
static std::vector<uint8_t> color_classic99(const native_replay::Parsed& p) {
    std::vector<uint8_t> out;
    auto push=[&](uint32_t value){size_t at=out.size();out.resize(at+4);color_put99(out,at,value);};
    auto block=[&](const uint8_t* bytes,size_t size){data_loading::crc32_t crc;push(crc(bytes,size));push((size+8191)/8192);
        for(size_t at=0;at<size;at+=8192){size_t n=std::min(size_t(8192),size-at);push(n);out.insert(out.end(),bytes+at,bytes+at+n);}};
    auto number=[&](uint32_t value){uint8_t bytes[]={uint8_t(value),uint8_t(value>>8),uint8_t(value>>16),uint8_t(value>>24)};block(bytes,4);};
    number(0x53526572);block(p.header.data(),p.header.size());number(p.actions.size());block(p.actions.data(),p.actions.size());
    number(p.map.size());block(p.map.data(),p.map.size());return out;
}
static void color_tick99() {
    if(native_replay::is_active()){native_step();return;}
    if(g_ui->st.current_frame%native_network_turn_frames97==0){collect_eud_camera95();std::array<std::vector<uint8_t>,8> batch;
        batch[0].assign(g_ui->outgoing.begin(),g_ui->outgoing.end());g_ui->outgoing.clear();net_apply_all(batch);}
    net_step();
}
static void colors99(const std::string& map) {
    for(unsigned profile:{1u,2u}) {
        close_game();open_archive(3,map);int races[8]={1,1,1,1,1,1,1,1},controllers[8]={1,1,0,0,0,0,2,0};
        configured_init(640,480,0,races,controllers,0,true,false,true,nullptr,false,false,true,nullptr,nullptr,-1,profile,24);
        const std::array<unsigned,8> colors{{22,1,2,3,4,22,22,22}};
        auto check_colors=[&]{for(unsigned i=0;i<8;++i)need95(g_ui->st.players[i].color==colors[i],"Authored COLR byte changed");};
        check_colors();need95(g_ui->game_st.eud_enabled95&&g_ui->st.eud95.timing_profile99==profile,"Color fixture did not use selected EUD profile");
        unit_t* marine=nullptr;for(auto* u:ptr(g_ui->st.player_units[0]))if(u->unit_type->id==UnitTypes::Terran_Marine){marine=u;break;}
        need95(marine&&marine->sprite,"Color fixture lacks moving Marine");const xy origin=marine->sprite->position;
        uint32_t id=g_ui->get_unit_id(marine).raw_value;g_ui->cmds.select(&id,1);g_ui->cmds.order(Orders::Move,origin+xy(192,0),0,false);
        std::vector<uint64_t> hashes;std::vector<uint8_t> checkpoint;
        for(int frame=0;frame<240;++frame){color_tick99();need95(g_ui->st.current_frame==frame+1,"Color fixture failed to advance");hashes.push_back(sync95());if(frame==79)checkpoint=net_save();}
        need95(marine->sprite->position.x>origin.x+100,"Authored color fixture did not move normally");check_colors();
        const auto expected=world95(),replay=native_replay::save();const auto parsed=native_replay::parse(replay.data(),replay.size());
        for(unsigned i=0;i<8;++i)need95(native_replay::u32(parsed.header.data()+593+i*4)==colors[i],"Replay header changed authored COLR");
        net_restore(checkpoint);check_colors();
        for(int frame=80;frame<240;++frame){color_tick99();need95(sync95()==hashes[frame],"Authored COLR save continuation diverged");}
        need95(world95()==expected,"Authored COLR save changed world");check_colors();
        auto repack=[&](const native_replay::Parsed& changed){auto out=color_classic99(changed);out.insert(out.end(),replay.begin()+parsed.classicSize,replay.end());
            uint64_t hash=native_save::hash_bytes(out.data(),out.size()-8);for(unsigned i=0;i<8;++i)out[out.size()-8+i]=uint8_t(hash>>(8*i));return out;};
        auto header_color=[&](native_replay::Parsed& p,unsigned slot,uint32_t value){for(unsigned i=0;i<4;++i)p.header[593+slot*4+i]=uint8_t(value>>(8*i));};
        auto baseline=repack(parsed);need95(native_replay::parse(baseline.data(),baseline.size()).header==parsed.header,"Independent replay packer changed valid header");
        auto max_color=parsed;header_color(max_color,0,255);auto valid=repack(max_color);
        need95(native_replay::u32(native_replay::parse(valid.data(),valid.size()).header.data()+593)==255,"UMS byte color255 rejected");
        auto reject_color=[&](native_replay::Parsed bad){const auto bytes=repack(bad),world=world95();auto* live=g_ui;auto shared=sync95();
            for(bool open:{false,true}){bool rejected=false;std::string message;
                try{if(open)native_replay::open(bytes.data(),bytes.size());else native_replay::parse(bytes.data(),bytes.size());}
                catch(const std::exception& error){rejected=true;message=error.what();}
                need95(rejected&&message.find("player colors")!=std::string::npos,"Malformed color did not reach color-bound rejection");
                need95(g_ui==live&&!native_replay::active&&world95()==world&&sync95()==shared,"Rejected replay color changed live state");}};
        for(uint32_t value:{256u,0xffffffffu}){auto bad=parsed;header_color(bad,0,value);reject_color(bad);}
        for(uint32_t value:{16u,22u}){auto bad=parsed;bad.header[60]=2;bad.header[61]=0;
            for(unsigned i=8;i<12;++i){bad.header[161+i*36+8]=0;bad.header[161+i*36+9]=1;}
            for(unsigned i=0;i<8;++i)header_color(bad,i,i);header_color(bad,0,value);reject_color(bad);}
        for(int viewer:{-1,0,1}){native_replay::open(replay.data(),replay.size());native_replay::set_view(viewer);check_colors();
            for(int frame=0;frame<240;++frame){color_tick99();need95(sync95()==hashes[frame],"Authored COLR replay differs by viewpoint");}
            need95(world95()==expected,"Authored COLR replay final world differs");check_colors();}
    }
    std::cout<<"PASS authored COLR22 on both timing profiles,480 live movement frames,320 save continuation frames,1440 exact replay-viewpoint frames; UMS255 admission, UMS256/max and ordinary16/22 atomic rejection\n";
}
