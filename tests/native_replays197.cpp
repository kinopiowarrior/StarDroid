// Host tests use the production reader, game setup, save codec and simulation.
#define main historical_replay81_main
#include "native_replay81.cpp"
#undef main
#include "replay159_cases.h"
#include <chrono>
#include <filesystem>
#include <ctime>

using Bytes197 = std::vector<uint8_t>;
namespace fs = std::filesystem;

static Bytes197 read_file197(const std::string& path) {
    const auto size=fs::file_size(path);
    check(size <= native_replay::MAX_FILE,"Replay exceeds bounded corpus size");
    std::ifstream f(path,std::ios::binary);
    check(bool(f),"Cannot read corpus input");
    return {std::istreambuf_iterator<char>(f),std::istreambuf_iterator<char>()};
}

static int failure_frame=0;
static void open_replay197(const Bytes197& bytes) {
    failure_frame=0;
    native_replay::open(bytes.data(),bytes.size());
}
static native_replay::Parsed parse197(const Bytes197& bytes) {return native_replay::parse(bytes.data(),bytes.size());}
static void check_progress197() {
    check(g_ui->st.current_frame==failure_frame,"Simulation did not advance");
    check(!g_campaign||g_campaign->ai_error.empty(),"New simulation script error");
    check(g_ui->st.eud95.recovered109==0,"New recovered EUD operation in corpus run");
}

static void step197() {
    failure_frame=g_ui->st.current_frame+1;
    native_replay::advance();
    check_progress197();
}

// Uses a simple state trace, independent of format version markers in net_hash.
static uint64_t observation197() {
    auto& st=g_ui->st;
    uint64_t h=sim_checksum(st);
    auto mix=[&](uint64_t v){h=(h^v)*1099511628211ull;};
    mix(st.lcg_rand_state);
    for(int p=0;p<8;++p) {
        mix(st.current_minerals[p]);mix(st.current_gas[p]);mix(st.players[p].victory_state);
        for(auto u:ptr(st.player_units[p])) {
            mix(u->index);mix(int(u->unit_type->id));mix(u->position.x);mix(u->position.y);
            mix(int(u->order_type->id));mix(u->order_state);mix(u->hp.raw_value);mix(u->order_queue_count);
        }
        if(g_campaign)mix(g_campaign->deaths[p][227]);
    }
    if(g_campaign){mix(g_campaign->ai_random);mix(g_campaign->ai_clock);mix(g_campaign->threads.size());}
    return h;
}

static void open_melee197() {
    open_archive(3,"app/src/main/assets/native/weave.scx");
    int race[8]={1,0},control[8]={1,2};
    configured_init(640,480,0,race,control,2,true,false,false);
}
static void save_resume197() {
    open_melee197();
    auto w=unit(workerTypes[1]);check(w,"Missing SCV");
    const auto id=g_ui->get_unit_id(w);
    const auto pos=w->position;
    std::map<int,Bytes197> snapshots;
    std::map<int,uint64_t> worlds;
    std::vector<uint64_t> trace;
    for(int tick=0;tick<288;++tick){
        if(tick==11||tick==79||tick==193){
            auto before=world_hash();
            snapshots[tick]=save_game();
            check(before==world_hash(),"Saving changed simulation state");
        }
        inputs(tick,1,id,pos);native_step();
        trace.push_back(observation197());if(tick==191||tick==287)worlds[tick]=world_hash();
    }
    for(auto& snap:snapshots){
        restore_game(snap.second);
        for(int tick=snap.first;tick<288;++tick){
            if(tick==snap.first+17){
                auto before=world_hash();auto again=save_game();restore_game(again);
                check(before==world_hash(),"Resave/reload changed units, orders, triggers or AI");
            }
            failure_frame=tick+1;inputs(tick,1,id,pos);native_step();
            check(observation197()==trace[tick],"Save continuation trace differed");
            if(worlds.count(tick))check(world_hash()==worlds[tick],"Full world hash differed");
        }
    }
    std::cout<<"CHECK multi-save 11,79,193 resave +17 uninterrupted through frame 288\n";
    close_game();
}

static void push_block197(native_replay::Parsed& p,uint32_t frame,const Bytes197& block) {
    check(!block.empty() && block.size()<=255,"Invalid fixture block size");
    for(int n=0;n<4;++n)p.actions.push_back(uint8_t(frame>>(8*n)));
    p.actions.push_back(uint8_t(block.size()));p.actions.insert(p.actions.end(),block.begin(),block.end());
}
static void chats197(native_replay::Parsed& p,int frame,uint8_t owner,int count) {
    Bytes197 block;
    for(int i=0;i<count;++i){
        block.push_back(owner);block.push_back(92);block.push_back(0);
        block.resize(block.size()+80,0);
    }
    push_block197(p,frame,block);
}
static std::vector<Command159> at197(const native_replay::Parsed& p,unsigned frame) {
    auto commands=commands159(p);
    commands.erase(std::remove_if(commands.begin(),commands.end(),[&](const auto& c){return c.frame!=frame;}),commands.end());
    return commands;
}
static void commands197(native_replay::Parsed p) {
    uint8_t a=native_replay::u32(p.header.data()+165),b=native_replay::u32(p.header.data()+201);
    p.actions.clear();
    chats197(p,1,a,3);chats197(p,1,a,3);
    auto fit=parse197(modern159(p));
    check(at197(fit,1).size()==6,"Deferred fitting frame lost commands");
    push_block197(p,1,{b,14,2,0,0,0,b,14,1,0,0,0});
    chats197(p,10,a,3);chats197(p,10,a,3);chats197(p,10,b,3);
    auto historical=parse197(classic(p));
    check(at197(historical,10).size()==9,"Classic replay unexpectedly received SCR scheduling policy");
    auto retained=at197(parse197(modern159(p)),10);
    check(retained.size()==8 && retained[6].owner==b && retained[7].owner==b &&
          retained[6].op==14 && retained[7].op==14 && retained[6].payload[0]==2 &&
          retained[7].payload[0]==1,"Wrong deferred SCR command or issuer");
    auto playable=modern159(p);open_replay197(playable);
    while(g_ui->st.current_frame<11)step197();
    check(g_ui->st.alliances[1][0]==1,"Retained alliance was not applied to its new issuer");
    close_game();
    p.actions.clear();
    chats197(p,10,a,3);chats197(p,10,a,3);chats197(p,10,b,3);
    check(at197(parse197(modern159(p)),10).size()==6,"Uninitialized deferred entries executed");
    p.actions.clear();
    chats197(p,0,a,3);chats197(p,0,a,3);chats197(p,0,b,3);
    check(at197(parse197(modern159(p)),0).size()==9,"Immediate overflow dropped commands");
    std::cout<<"CHECK SCR command scheduling, in-game alliance issuer, Classic gate\n";
}

static void compressed_segment197() {
    // An independent zlib encoder produced this segment from 600 zero bytes.
    Bytes197 encoded = {120,156,99,96,24,5,163,128,250,0,0,2,88,0,1};
    Bytes197 segment(12), expected(600), output(600,1);
    data_loading::crc32_t crc;
    put32(segment,0,crc(expected.data(),expected.size()));
    put32(segment,4,1); put32(segment,8,encoded.size());
    segment.insert(segment.end(),encoded.begin(),encoded.end());
    auto decode = [&](){
        auto base = data_loading::data_reader_le(segment.data(),segment.data()+segment.size());
        auto reader = data_loading::make_replay_file_reader(base);
        reader.remastered159 = true;
        reader.get_bytes(output.data(),output.size());
        check(base.left()==0,"Unexpected bytes after SCR zlib segment");
    };
    decode(); check(output==expected,"SCR zlib produced different bytes");
    segment.back() ^= 1;
    rejected(decode,"Damaged SCR zlib checksum was accepted");
}
static void container197(native_replay::Parsed p){
    compressed_segment197();
    p.actions.clear();
    const uint8_t owner=native_replay::u32(p.header.data()+165);
    Bytes197 selection={owner,99,12};selection.resize(3+12*4,0);
    push_block197(p,1,selection);
    auto good=modern159(p);
    check(at197(parse197(good),1).size()==1,"Twelve-unit selection rejected");
    auto malformed=[&](Bytes197 v,const std::string& needle){
        try{parse197(v);}catch(const std::exception& e){
            if(std::string(e.what()).find(needle)!=std::string::npos)return;
            throw std::runtime_error("Unexpected rejection: "+std::string(e.what())+" (expected "+needle+")");
        }
        throw std::runtime_error("Expected rejection: "+needle);
    };
    p.actions.clear();selection[2]=13;selection.resize(3+13*4,0);push_block197(p,1,selection);
    malformed(modern159(p),"selection size");
    p.actions.clear();push_block197(p,2,{owner,9,1,0});malformed(classic(p),"Truncated replay command");
    p.actions.clear();push_block197(p,3,{owner,90});push_block197(p,2,{owner,90});
    malformed(classic(p),"timeline");
    p.actions.clear();push_block197(p,1,{owner,99,0});malformed(classic(p),"Remastered commands require");
    p.actions.clear();auto bytes=modern159(p);auto ext=native_replay::u32(bytes.data()+16);
    const size_t names=ext-1152;
    const std::string localized=u8"별빛";
    std::copy(localized.begin(),localized.end(),bytes.begin()+names);
    data_loading::crc32_t crc;put32(bytes,names-12,crc(bytes.data()+names,1152));
    auto decoded=parse197(bytes);check(decoded.names[0]==localized,"SCR display name was discarded");
    open_replay197(bytes);check(std::string(g_ui->rep.player_names[0].c_str())==localized,"Roster lost SCR name");close_game();
    bytes[names]^=1;check(parse197(bytes).names[0]==p.names[0],"Damaged display names did not return to header name");
    auto invalid=good;invalid[212]^=1;malformed(invalid,"crc32 mismatch"); // segment/header integrity
    invalid=good;put32(invalid,16,good.size()+1);malformed(invalid,"offset");
    std::cout<<"CHECK zlib decoding, container checksums, action bounds, profile selection, UTF-8 roster and optional fallback\n";
}

static void open_ums197(const std::string& map) {
    open_archive(3,map);
    int races[8]={1,2}, controllers[8]={1,1};
    configured_init(640,480,0,races,controllers,0,true,false,true,nullptr,false,false,true);
}
static void corpus197(const std::string& file,int frame_limit){
    failure_frame=0;
    auto b=read_file197(file);open_replay197(b);
    int frames=std::min(frame_limit,native_replay::playing.frames);
    std::vector<uint64_t> trace;
    for(int n=0;n<frames;++n){step197();trace.push_back(observation197());}
    open_replay197(b);
    for(int n=0;n<frames;++n){
        step197();check(observation197()==trace[n],"Repeated playback diverged");
        std::cout<<"TRACE "<<n+1<<" "<<std::hex<<trace[n]<<std::dec<<'\n';
    }
    std::cout<<"CHECK replay repeated for "<<frames<<" frames\n";close_game();
}
static void ums_corpus197(const std::string& map) {
    failure_frame=0;open_ums197(map);std::vector<uint64_t> live;
    for(int n=0;n<256;++n){
        failure_frame=n+1;
        if(n%4==0) net_apply_all({});
        net_step();check_progress197();live.push_back(observation197());
    }
    auto recorded=native_replay::save();open_replay197(recorded);
    for(int n=0;n<256;++n){
        step197();check(observation197()==live[n],"Live UMS versus recorded game diverged");
        std::cout<<"TRACE "<<n+1<<" "<<std::hex<<live[n]<<std::dec<<'\n';
    }
    check(g_campaign->deaths[0][227]==10 && g_campaign->deaths[1][227]==10,"Allied trigger control differed");
    std::cout<<"CHECK UMS live/recorded through frame 256, both owners rewarded\n";close_game();
}
static void trigger_save197(const std::string& path) {
    open_archive(3,path);
    int races[8] = {2,0,1,1,1,1,2,1}, players[8] = {1,0,0,0,0,0,2,0};
    configured_init(640,480,0,races,players,0,true,false,false,nullptr,false,false,true);
    Bytes197 saved;
    int frame = -1;
    std::vector<std::array<int,3>> trace;
    auto state = []() -> std::array<int,3> {
        return {int(g_ui->st.trigger_wait_timers[0]),int(g_campaign->deaths[0][226]),int(g_campaign->deaths[0][225])};
    };
    for(int tick=0;tick<240;++tick){
        native_step();
        if(frame<0 && g_ui->st.trigger_wait_timers[0]>0){ saved=save_game();frame=tick+1; }
        trace.push_back(state());
    }
    check(frame>0 && frame<200 && trace.back()[1]>1 && trace.back()[2]>0,"Preserved UMS Wait did not run");
    auto expected=world_hash();
    restore_game(saved);
    for(int tick=frame;tick<240;++tick){
        if(tick==frame+7){auto again=save_game();restore_game(again);}
        failure_frame=tick+1;native_step();
        check(state()==trace[tick],"Preserved trigger Wait timer or death counter diverged");
    }
    check(world_hash()==expected,"Reloaded UMS units or trigger world differed at frame 240");
    std::cout<<"CHECK active trigger Wait saved at "<<frame<<", resaved at "<<frame+7<<" and continued through frame 240\n";
    close_game();
}
static double cpu_milliseconds197() {
    timespec t{};
    check(clock_gettime(CLOCK_PROCESS_CPUTIME_ID,&t)==0,"Process CPU clock unavailable");
    return 1000.0*t.tv_sec+double(t.tv_nsec)/1000000.0;
}
static void bench197(const std::string& path) {
    auto b=read_file197(path);auto p=parse197(b);
    check(p.frames>=1000,"Benchmark needs a recording of at least 1000 frames");
    open_replay197(b);
    auto run=[](){for(int n=0;n<1000;++n)native_replay::advance();};
    run(); const uint64_t expected=observation197();
    for(int retry=0;retry<5;++retry){
        open_replay197(b);
        const double cpu_start=cpu_milliseconds197();
        auto start=std::chrono::steady_clock::now();run();auto end=std::chrono::steady_clock::now();
        const double cpu_elapsed=cpu_milliseconds197()-cpu_start;
        std::cout<<"CPU_WINDOW "<<cpu_elapsed<<"\n";
        check(g_ui->st.current_frame==1000&&observation197()==expected,"Benchmark changed state");
        std::cout<<"WINDOW "<<std::chrono::duration<double,std::milli>(end-start).count()<<"\n";
    }
    close_game();
}
int main(int argc,char** argv){
    try{
        check(argc>=4,"Usage: native-replays197 core mode file [frame limit]");
        std::string core=argv[1],mode=argv[2],file=argv[3];
        open_archive(0,core+"/StarDat.mpq");open_archive(1,core+"/BrooDat.mpq");open_archive(2,core+"/patch_rt.mpq");
        if(mode=="conformance"){auto fixture=parse197(read_file197(file));commands197(fixture);container197(fixture);save_resume197();}
        else if(mode=="trigger-save")trigger_save197(file);
        else if(mode=="unsupported-mode"){auto p=parse197(read_file197(file));p.header[60]=11;p.header[61]=0;open_replay197(classic(p));}
        else if(mode=="container"){container197(parse197(read_file197(file)));}
        else if(mode=="corpus")corpus197(file,argc>4?std::stoi(argv[4]):256);
        else if(mode=="ums")ums_corpus197(file);
        else if(mode=="benchmark")bench197(file);
        else if(mode=="previous" || mode=="previous197"){
            const unsigned recorded=mode=="previous"?196:197;
            auto bytes=read_file197(file);open_replay197(bytes);
            check(native_replay::playing.rules.engine==recorded &&
                  g_ui->st.updated_rules197==(recorded>=197) && !g_ui->st.updated_rules198,
                  "Prior StarDroid recording selected the wrong simulation rules");
            int stop=std::min(256,native_replay::playing.frames);
            while(g_ui->st.current_frame<stop)step197();
            std::cout<<"CHECK original "<<recorded<<" recording played "<<stop<<" frames under its recorded rules\n";
        }
        else if(mode=="make-benchmark"){open_melee197();for(int n=0;n<1100;++n)native_step();auto b=native_replay::save();std::ofstream out(file,std::ios::binary);out.write((const char*)b.data(),b.size());check(bool(out),"Cannot save benchmark input");}
        else throw std::runtime_error("Unknown suite");
        std::cout<<"PASS\n";return 0;
    }catch(const std::exception& e){std::cerr<<"CASE_FAILURE "<<failure_frame<<" "<<e.what()<<"\n";return 1;}
}
