#define EUD_AI96_NO_MAIN
#include "native_eud_ai96.cpp"
#undef EUD_AI96_NO_MAIN

static void arithmetic99() {
    struct Witness {uint32_t rate,faster,fastest;};
    // Published modern consumer pairs, independent from implementation math.
    const Witness modern[]={{24,1000,1000},{20,1042,1190},{16,1302,1488},
        {14,1488,1701},{12,1736,1984},{10,2083,2381},{8,2604,2976}};
    for(const auto& row:modern) {
        check96(eud99_provider_frames99(2,row.rate,48,true,4)==row.faster,"Modern Faster witness differs");
        check96(eud99_provider_frames99(2,row.rate,42,true,4)==row.fastest,"Modern Fastest witness differs");
    }
    const uint32_t intervals[]={167,111,83,67,56,48,42};
    const uint32_t classic8[]={1,1,1,1,2,2,2},classic12[]={1,1,1,1,1,1,1};
    for(unsigned i=0;i<7;++i){
        check96(eud99_provider_frames99(1,8,intervals[i],true,4)==classic8[i],"Retail TR8 integer budget differs");
        check96(eud99_provider_frames99(1,12,intervals[i],true,4)==classic12[i],"Retail TR12 integer budget differs");
        check96(eud99_provider_frames99(1,24,intervals[i],true,4)==1,"Retail LAN24 budget differs");
        check96(eud99_provider_frames99(1,8,intervals[i],false,4)==1,"Classic solo budget differs");
        check96(eud99_provider_frames99(0,24,intervals[i],true,4)==4,"Legacy packet view differs");
        check96(eud99_provider_frames99(0,24,intervals[i],false,4)==1,"Legacy solo view differs");
    }
    for(uint32_t zeroOrOne:{0u,1u}){
        check96(eud99_provider_frames99(1,24,zeroOrOne,true,4)==41,"Classic zero pacing boundary differs");
        check96(eud99_provider_frames99(2,24,zeroOrOne,true,4)==41667,"Modern zero pacing boundary differs");
    }
    check96(eud99_provider_frames99(2,24,7,true,4)==5952,"Authored fast interval ignored");
    check96(eud99_provider_frames99(2,24,0xffffffffu,true,4)==1000,"Raw DWORD interval overflowed");
    check96(eud99_provider_frames99(1,24,0xffffffffu,true,4)==1,"Classic raw DWORD interval overflowed");
    for(uint32_t profile:{0u,1u,2u,3u,0xffffffffu})for(uint32_t rate:{0u,1u,8u,24u,25u,0xffffffffu})
        check96(eud99_valid_timing99(profile,rate)==(profile<3&&rate>=1&&rate<=24&&(profile||rate==24)),"Profile admission differs");
    std::cout<<"PASS timing arithmetic: primary consumer witnesses, retail integer budgets, raw DWORD bounds\n";
}
static void open_timing99(const std::string& map,unsigned profile,bool network,int viewer=0,unsigned rate=24) {
    close_game();open_archive(3,map);
    int races[8]={1,1,1,1,1,1,1,1},controllers[8]={1,network?1:0,0,0,0,0,0,0};
    configured_init(640,480,viewer,races,controllers,0,true,false,network,
                    nullptr,false,false,true,nullptr,nullptr,0,profile,rate);
    check96(g_campaign&&g_ui->game_st.eud_enabled95,"Timing fixture did not launch EUD");
    check96(g_ui->st.eud95.timing_profile99==profile&&g_ui->st.eud95.provider_rate99==rate,"Initial timing profile lost");
}
static void advance_timing99(){
    if(net_active&&!native_replay::is_active())tick96();else native_step();
}
static std::array<uint32_t,7> table99(){
    std::array<uint32_t,7> values{};
    for(unsigned i=0;i<7;++i)values[i]=g_campaign->eud95_read(0x51ce70u+i*4);
    return values;
}
static void session99(const std::string& map,unsigned profile,bool network) {
    open_timing99(map,profile,network);
    const auto initial=sync89();
    g_ui->st.eud95.timing_profile99=profile==1?2:1;
    check96(sync89()!=initial,"Timing version omitted from initial synchronized hash");
    g_ui->st.eud95.timing_profile99=profile;
    g_ui->st.eud95.provider_rate99=20;
    check96(sync89()!=initial,"Provider rate omitted from initial synchronized hash");
    g_ui->st.eud95.provider_rate99=24;
    auto initialTable=table99();
    for(auto value:initialTable)check96(value==(profile==2?1000u:1u),"Initial selected ABI differs");
    g_campaign->eud95_initialize();
    check96(g_ui->st.eud95.timing_profile99==profile&&table99()==initialTable,"First trigger initialization discarded selected timing ABI");
    for(unsigned index=0;index<7;++index){
        const uint32_t at=0x51ce70u+index*4,before=g_campaign->eud95_read(at);
        g_campaign->eud95_write(at,before^0x80000001u);
        check96(g_campaign->eud95_read(at)==(before^0x80000001u),"Destructive timing reader lost temporary bits");
        g_campaign->eud95_write(at,before);
        check96(g_campaign->eud95_read_shadow.empty(),"Timing reader did not restore shared source");
    }
    // Reopen before recording: the test itself must not contribute manual EUD
    // reads/writes to the recorded simulation counters.
    open_timing99(map,profile,network);
    auto* marine=find89(UnitTypes::Terran_Marine,0);check96(marine!=nullptr,"Movement unit missing");
    const auto start=marine->position;const auto id=g_ui->get_unit_id(marine).raw_value;
    g_ui->cmds.select(&id,1);g_ui->cmds.order(Orders::Move,start+xy(128,0),0,false);
    std::vector<uint64_t> hashes;std::vector<std::array<uint32_t,7>> tables;
    std::vector<uint8_t> saved,savedWorld;std::set<uint32_t> intervals;
    for(int frame=0;frame<480;++frame){
        advance_timing99();
        if(g_ui->st.current_frame>=2)
            check96(g_campaign->deaths[0][126]==profile,"First authored timing condition did not consume selected ABI");
        const uint32_t raw=g_ui->st.eud95.speed_intervals97[6];intervals.insert(raw);
        check96(g_campaign->eud97_frame_ms97(6)==(raw==42?0:int(raw)),"Native pacing getter ignores authored interval");
        // Read direct adapter, not EUD VM instrumentation, for view observations.
        std::array<uint32_t,7> row{};for(unsigned i=0;i<7;++i)
            check96(g_campaign->eud97_readonly_session97(0x51ce70u+i*4,row[i]),"Timing table lost an entry");
        const uint32_t expected=profile==2?(raw==21?1984u:raw==7?5952u:1000u):(!network?1u:raw==7?5u:1u);
        check96(row[6]==expected,"Authored speed and selected timing view disagree");
        tables.push_back(row);hashes.push_back(sync89());
        if(frame==39){saved=network?net_save():save_game();savedWorld=world_bytes89();}
    }
    check96(intervals==std::set<uint32_t>{7,21,42},"Original trigger did not exercise all three authored speeds");
    check96(g_ui->get_unit(unit_id(id))->position.x>start.x+64,"Ordinary movement failed during speed changes");
    auto finalWorld=world_bytes89();const auto replay=native_replay::save();
    const auto metadata=native_replay::parse(replay.data(),replay.size());
    check96(metadata.rules.timing_profile99==profile&&metadata.rules.provider_rate99==24,"Replay omitted timing profile");
    // Corrupt the independent footer fields while retaining a valid checksum:
    // admission must reject their meaning, not merely detect changed bytes.
    const size_t timingAt=metadata.classicSize+8+4+8+8+4+5+144+48+2;
    check96(timingAt+8<replay.size(),"Timing footer field layout changed");
    for(auto pair:{std::pair<uint32_t,uint32_t>{3,24},{1,0},{2,25},{0,8}}){
        auto invalid=replay;
        for(unsigned i=0;i<4;++i){invalid[timingAt+i]=uint8_t(pair.first>>(8*i));invalid[timingAt+4+i]=uint8_t(pair.second>>(8*i));}
        const uint64_t checksum=native_save::hash_bytes(invalid.data(),invalid.size()-8);
        for(unsigned i=0;i<8;++i)invalid[invalid.size()-8+i]=uint8_t(checksum>>(8*i));
        reject96([&]{native_replay::parse(invalid.data(),invalid.size());},"Invalid replay timing fields accepted");
    }
    check96(saved[8]==13,"Timing snapshot lacks schema13");
    if(network)net_restore(saved);else restore_game(saved);
    check96(g_ui->st.eud95.timing_profile99==profile&&g_ui->st.eud95.provider_rate99==24,"Save changed selected profile");
    compare_world89(savedWorld,"Timing save rewind changed full world");
    while(g_ui->st.current_frame<480)advance_timing99();
    compare_world89(finalWorld,"Timing save continuation changed full world");
    for(int viewer:{-1,0,1}){
        native_replay::open(replay.data(),replay.size());native_replay::set_view(viewer);
        check96(g_ui->st.eud95.timing_profile99==profile&&g_ui->st.eud95.provider_rate99==24,"Replay initial timing profile differs");
        for(int frame=0;frame<480;++frame){
            advance_timing99();std::array<uint32_t,7> row{};
            for(unsigned i=0;i<7;++i)g_campaign->eud97_readonly_session97(0x51ce70u+i*4,row[i]);
            check96(row==tables[frame],"Replay timing table differs by viewpoint");
            check96(sync89()==hashes[frame],"Replay timing/save/input world differs");
        }
    }
    std::cout<<"PASS profile="<<profile<<" network="<<network<<" authored speed transitions, movement, save and1440 replay frames\n";
}
int main(int argc,char** argv){try{
    std::cout<<std::unitbuf;check96(argc==3,"Usage native-eud-timing99 CORE FIXTURES");
    arithmetic99();core89(argv[1]);const std::string map=std::string(argv[2])+"/eud99-timing.scx";
    for(unsigned profile:{1u,2u})for(bool network:{false,true})session99(map,profile,network);
    open_timing99(map,1,true);const auto before=sync89();
    int races[8]={1,1,1,1,1,1,1,1},controllers[8]={1,1,0,0,0,0,0,0};
    for(auto pair:{std::pair<unsigned,unsigned>{3,24},{1,0},{2,25},{0,8}})
        reject96([&]{configured_init(640,480,0,races,controllers,0,true,false,true,nullptr,false,false,true,nullptr,nullptr,0,pair.first,pair.second);},"Invalid timing session accepted");
    reject96([&]{configured_init(640,480,0,races,controllers,0,true,false,true,nullptr,false,false,false,nullptr,nullptr,0,1,24);},"NonUMS timing profile accepted");
    check96(sync89()==before,"Invalid timing admission replaced the live game");
    close_game();std::cout<<"RESULT {\"checks\":"<<checks96<<",\"profiles\":[1,2],\"sessionModes\":4,\"replayFrames\":5760,\"saveContinuation\":true,\"schema\":12}\n";return 0;
}catch(const std::exception& ex){std::cerr<<"FAIL: "<<ex.what()<<'\n';return 1;}}
