// This exporter is compiled against unchanged build101, never the candidate.
#include STARDROID_BASELINE_RUNTIME
#include "eud102_legacy_digest.h"
#include <fstream>
#include <iostream>
#include <unordered_set>
int main(int argc,char** argv){try{
    if(argc!=5&&argc!=6)return 2;
    const std::string data=argv[1]; const unsigned profile=unsigned(std::stoul(argv[4]));
    if(profile>2)throw std::runtime_error("Invalid fixture timing profile");
    open_archive(0,data+"/StarDat.mpq");open_archive(1,data+"/BrooDat.mpq");open_archive(2,data+"/patch_rt.mpq");
    open_archive(3,argv[2]);int races[8]={1,1,1,1,1,1,1,1},controllers[8]={1,0,0,0,0,0,0,0};
    auto chk=read_asset(3,"staredit/scenario.chk");
    for(size_t at=0;at+8<=chk.size();){uint32_t n=native_replay::u32(chk.data()+at+4);if(n>chk.size()-at-8)break;
        if(n>=8&&!memcmp(chk.data()+at,"OWNR",4))for(int p=1;p<8;++p)if(chk[at+8+p]==1||chk[at+8+p]==5)controllers[p]=2;
        at+=8+n;
    }
    configured_init(640,480,0,races,controllers,2,true,false,false,nullptr,false,false,true,nullptr,nullptr,0,profile,24);
    // Ordinary migration must advance a real match, not repeat an already
    // ended single-player UMS world with no opponent.
    if(!g_ui->game_st.eud_enabled95){
        for(auto& controller:controllers)controller=0;controllers[0]=1;controllers[1]=2;
        configured_init(640,480,0,races,controllers,2,true,false,false,nullptr,false,false,false);
    }
    if(argc==6){
        if(std::string(argv[5])!="replay")throw std::runtime_error("Unknown exporter mode");
        bwgame::unit_t* mover=nullptr;
        for(auto* u:bwgame::ptr(g_ui->st.player_units[0]))if(u->sprite&&!g_ui->ut_building(u)&&g_ui->u_completed(u)&&!g_ui->unit_dying(u)){mover=u;break;}
        if(!mover)throw std::runtime_error("No replay movement fixture");
        const auto origin=mover->position;const auto id=g_ui->get_unit_id(mover);
        std::vector<uint64_t> hashes;hashes.reserve(720);
        for(int frame=0;frame<720;++frame){
            if(frame==0){const uint32_t raw=id.raw_value;g_ui->cmds.select(&raw,1);g_ui->cmds.order(bwgame::Orders::Move,origin+bwgame::xy(96,32),0,false);}
            if(g_ui->game_st.eud_enabled95&&frame==8){const uint8_t op[]={3,0,206,90,1};g_ui->outgoing.insert(g_ui->outgoing.end(),op,op+sizeof(op));}
            if(g_ui->game_st.eud_enabled95&&frame==48){const uint8_t op[]={3,0,206,90,0};g_ui->outgoing.insert(g_ui->outgoing.end(),op,op+sizeof(op));}
            if(g_ui->game_st.eud_enabled95&&(frame==8||frame==48)){const uint8_t op[]={2,0,212,uint8_t(frame==8?1:0)};g_ui->outgoing.insert(g_ui->outgoing.end(),op,op+sizeof(op));}
            native_step();hashes.push_back(legacy_replay_digest102());
        }
        mover=g_ui->get_unit(id);if(!mover||mover->position==origin)throw std::runtime_error("Recorded input did not move unit");
        auto replay=native_replay::save();if(replay.empty())throw std::runtime_error("Replay export empty");
        auto parsed=native_replay::parse(replay.data(),replay.size());
        if(native_replay::u32(replay.data()+parsed.classicSize+8)!=101)throw std::runtime_error("Exporter is not immutable101");
        std::ofstream file(argv[3],std::ios::binary);file.write(reinterpret_cast<const char*>(replay.data()),replay.size());
        if(!file)throw std::runtime_error("Cannot write original101 replay");
        std::ofstream proof(std::string(argv[3])+".frames");
        for(size_t frame=0;frame<hashes.size();++frame)proof<<frame+1<<' '<<hashes[frame]<<'\n';
        if(!proof)throw std::runtime_error("Cannot write original101 replay evidence");
        native_replay::open(replay.data(),replay.size());
        for(auto expected:hashes){native_step();if(legacy_replay_digest102()!=expected)throw std::runtime_error("Original101 self-replay diverged");}
        close_game();std::cout<<"PASS genuine101 replay with720-frame original self-parity and actual movement\n";return 0;
    }
    {
        auto zero=save_game();std::ofstream out(std::string(argv[3])+".framezero",std::ios::binary);
        out.write(reinterpret_cast<const char*>(zero.data()),zero.size());if(!out)throw std::runtime_error("Cannot write schema14 framezero fixture");
    }
    for(int i=0;i<120;++i)native_step();
    auto& c=*g_campaign;auto& e=c.st.eud95;
    c.ai_defence_floor96(c.towns[0],38,3);c.ai_defence_add96(0,0,2,37);c.ai_defence_add96(0,4,1,37);
    if(c.game_st.eud_enabled95) {
        std::copy_n("Independent96",13,e.player_names96[0].begin());e.player_names96[0][13]=0;
        e.text_bytes96[0][7*218]='T';e.text_index96[0]=7;e.text_deadlines96[0][7]=100000;
        c.eud95_write(0x58d740u,0x1234abcd);c.eud95_write(0x58dc3cu,0xabcd1234);
        // Valid authored overlays against actual imported assets, including a
        // raw PTEx byte which must not be normalized into bool during decode.
        c.eud95_write_bytes(0x58ce24u,0x5a,1);
        const uint32_t wire=c.eud95_read(0x68c204u);
        c.eud95_write_bytes(wire+6,c.eud95_read_bytes(wire+14,4),4);
        c.eud95_write_bytes(wire+10,c.eud95_read_bytes(wire+18,4),4);c.eud96_finish_graphics96();
        const uint32_t first_text=c.eud95_read_bytes(0x73000002u,2);
        c.eud95_write_bytes(0x73000000u+first_text,'Z',1);
        const uint32_t ai_index=c.eud95_read(0x74000000u);
        c.eud95_write_bytes(0x74000000u+ai_index+12,c.eud95_read_bytes(0x74000000u+ai_index+12,4)^1u,4);
        c.eud95_validate_restore();
    }
    std::ofstream flags(std::string(argv[3])+".techflags");
    for(const auto& tech:c.game_st.tech_types.vec)flags<<tech.flags<<'\n';
    if(!flags)throw std::runtime_error("Cannot export original96 technology flag baseline");
    g_ui->rep.player_name="Old local recorder, not a shared host";
    if(c.game_st.eud_enabled95){e.speed_intervals97[6]=21;e.game_brightness97=0xabcde01fu;}
    // Exercise fields first persisted by98, using the immutable101 engine.
    g_ui->rep.host_name98.fill(0);
    static const char host[]="Independent101 saved host";
    static_assert(sizeof(host)-1==25,"Expected full25-byte host fixture");
    std::copy_n(host,25,g_ui->rep.host_name98.begin());
    if(c.game_st.eud_enabled95){
        const uint32_t tail=uint32_t((g_ui->global_st.iscript.raw_data98.size()+3)&~size_t(3));
        c.eud95_write(0x75000000u+tail+64,0);
        std::unordered_set<bwgame::image_t*> free;
        auto& pool=g_ui->st.images_container;
        for(auto& image:pool.free_list)free.insert(&image);
        for(size_t at=0;at<pool.size;++at){auto* image=pool.get(pool.index_for(at));
            if(!free.count(image))g_ui->iscript_prepare_raw98(image->iscript_state);
        }
    }
    if(c.game_st.eud_enabled95){
        // Schema12 added live terrain adapters and an opaque bounded BWGame tail.
        // Preserve a harmless high-bit megatile marker and both tail endpoints.
        c.eud95_write(0x58f44cu,0x12345678u);c.eud95_write(0x5967ecu,0xfedcba98u);
        const uint32_t cache=c.eud95_read(0x628494u);
        const uint32_t last=cache+uint32_t((c.st.tiles_mega_tile_index.size()-1)*2);
        c.eud95_write_bytes(last,c.eud95_read_bytes(last,2)|0x8000u,2);
        c.eud97_finish_terrain97();
    }
    if(c.game_st.eud_enabled95){
        // Exercise genuine schema14 state, including motion retained by the
        // retail one-slot allocator. This fixture is harness-driven, not an
        // alteration to the original map or to the immutable101 engine.
        auto& f=c.st.independent_flingy100;
        if(c.st.independent_flingy_active100||f.sprite)throw std::runtime_error("Unexpected occupied old101 flingy slot");
        f.current_speed=bwgame::fp8::integer(3);
        f.velocity=bwgame::xy_fp8(bwgame::fp8::integer(1),bwgame::fp8::integer(-2));
        f.current_velocity_direction=bwgame::direction_t::from_raw(23);
        f.desired_velocity_direction=bwgame::direction_t::from_raw(uint8_t(-19));
        const auto id=c.get_unit_type(bwgame::UnitTypes::Terran_Wraith)->flingy->id;
        if(!c.create_independent_flingy100(id,bwgame::xy(500,500)))throw std::runtime_error("Old101 independent flingy allocation failed");
        if(f.current_speed!=bwgame::fp8::integer(3)||f.velocity.y!=bwgame::fp8::integer(-2))
            throw std::runtime_error("Old101 allocator did not retain dormant motion");
    }
    int live_index=-1,dormant_index=-1;
    if(c.game_st.eud_enabled95){
        // Exercise actual schema14 fields from immutable101. These are fixture
        // inputs, not modifications to the old engine or original map archive.
        c.st.eud_chat_mode101[0]=1;
        c.eud95_write_bytes(0x581d76u,0x35,1);
        c.eud95_write_bytes(0x581dd6u,0x63,1);
        e.archive_links101=eud_archive_list101::make_links({{eud_archive_list101::map_id,eud_archive_list101::patch_id,eud_archive_list101::brood_id,eud_archive_list101::star_id}});
        e.archive_changed101=true;
        bwgame::unit_t* live=nullptr;for(auto* unit:bwgame::ptr(c.st.player_units[0]))if(unit->sprite&&!c.unit_dying(unit)&&c.u_completed(unit)){live=unit;break;}
        if(!live||c.st.units_container.free_list.empty())throw std::runtime_error("Missing101 secondary-order fixture slots");
        live_index=int(live->index);auto& dormant=c.st.units_container.free_list.front();dormant_index=int(dormant.index);
        c.set_secondary_order(live,c.get_order_type(bwgame::Orders::Nothing));
        live->secondary_order_position101=0x12345678u;live->secondary_order_state=0x5a;live->current_build_unit=live;
        dormant.secondary_order_type=c.get_order_type(bwgame::Orders::Nothing);
        dormant.secondary_order_position101=0x87654321u;dormant.secondary_order_state=0x6b;dormant.current_build_unit=live;
        c.eud95_validate_restore();
    }
    std::ofstream extra(std::string(argv[3])+".state101");extra<<live_index<<' '<<dormant_index<<'\n';
    if(!extra)throw std::runtime_error("Cannot write independent101 field proof");
    auto bytes=save_game();if(bytes.size()<16||bytes[8]!=14)throw std::runtime_error("Baseline did not export schema14");
    std::ofstream save(argv[3],std::ios::binary);save.write(reinterpret_cast<const char*>(bytes.data()),bytes.size());
    if(!save)throw std::runtime_error("Cannot write independent schema14 fixture");
    std::ofstream next(std::string(argv[3])+".continuation");
    unsigned active=0,dormant=0;bool moved=false;const auto start=c.st.independent_flingy100.position;
    for(int i=0;i<241;++i){const auto& f=c.st.independent_flingy100;
        next<<c.st.current_frame<<' '<<legacy_digest102()<<' '<<bwgame::sim_checksum(c.st)<<' '
            <<int(c.st.independent_flingy_active100)<<' '<<f.position.x<<' '<<f.position.y<<'\n';
        if(c.st.independent_flingy_active100){++active;if(f.position!=start)moved=true;}else ++dormant;
        if(i<240)native_step();
    }
    if(c.game_st.eud_enabled95&&(!active||!dormant||!moved))throw std::runtime_error("Old101 fixture did not exercise active motion and dormant lifetime");
    std::ofstream lifecycle(std::string(argv[3])+".lifecycle");lifecycle<<active<<' '<<dormant<<' '<<moved<<'\n';
    if(!lifecycle)throw std::runtime_error("Cannot write old101 lifecycle proof");
    if(!next)throw std::runtime_error("Cannot write schema14 continuation proof");
    close_game();std::cout<<"PASS independent unchanged101 schema14 save and240-frame canonical continuation\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}}
