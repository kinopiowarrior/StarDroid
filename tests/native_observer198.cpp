#include "../native/runtime.cpp"
#include <fstream>
#include <iostream>
#include <iomanip>
static void expect198(bool condition,const char* message){if(!condition)throw std::runtime_error(message);}
static void word198(std::ostream& out,unsigned value,int bytes){
    for(int n=0;n<bytes;++n){out.put(char(value&255));value>>=8;}
}
static void capture198(std::ostream& out){
    auto& state=g_ui->st;
    word198(out,state.current_frame,4);
    word198(out,state.lcg_rand_state,4);word198(out,state.total_random_counts,4);word198(out,0,4); // Between simulation steps.
    for(auto count:state.random_counts)word198(out,count,4);
    word198(out,255,4);
    for(unsigned i=0;i<255;++i){
        bwgame::location location{};
        if(i<state.locations.size())location=state.locations[i];
        word198(out,i+1,1);
        word198(out,location.area.from.x,4);word198(out,location.area.from.y,4);
        word198(out,location.area.to.x,4);word198(out,location.area.to.y,4);
        word198(out,location.string_index,2);word198(out,location.elevation_flags,2);
    }
}
static void apmChecks198(const native_replay::Parsed& original) {
    auto p=original; p.actions.clear();p.header[58]=6;
    unsigned owner=native_replay::u32(p.header.data()+165);
    auto block=[&](int frame,unsigned opcode){
        for(int n=0;n<4;++n)p.actions.push_back(uint8_t(unsigned(frame)>>(8*n)));
        p.actions.push_back(2);p.actions.push_back(uint8_t(owner));p.actions.push_back(uint8_t(opcode));
    };
    block(0,90);block(1,16);block(2,24);block(2,24); // Counted, pause, two simultaneous actions.
    native_replay::Apm198 tracker;tracker.prepare(p);
    expect198(tracker.value(0,0)==0 && tracker.value(0,1)==133 && tracker.value(0,3)==399 &&
              tracker.value(0,100)==40 && tracker.value(0,1080)==2 && tracker.value(0,3)==399 &&
              tracker.value(1,3)==0,"Replay APM action mix, decay, warm-up or rewind differs");
    tracker.clear();p.recorded_actions198=p.actions;p.actions.clear();tracker.prepare(p);
    expect198(tracker.value(0,3)==399,"APM counted a normalized dispatch stream instead of represented inputs");
    tracker.clear();p.recorded_actions198.clear();tracker.prepare(p);expect198(tracker.value(0,3)==0,"APM survived recording replacement");
}
int main(int argc,char** argv){
    try{
        expect198(argc>=4,"Usage: native-observer198 CORE MODE REPLAY [OUTPUT]");
        std::string core=argv[1],mode=argv[2];open_archive(0,core+"/StarDat.mpq");open_archive(1,core+"/BrooDat.mpq");open_archive(2,core+"/patch_rt.mpq");
        std::ifstream src(argv[3],std::ios::binary|std::ios::ate);
        auto size=src.tellg();expect198(size>0&&size<=native_replay::MAX_FILE,"Replay size invalid");
        src.seekg(0);std::vector<uint8_t> bytes(size_t(size),0);src.read(reinterpret_cast<char*>(bytes.data()),size);expect198(bool(src),"Short replay read");
        auto p=native_replay::parse(bytes.data(),bytes.size());
        if(mode=="apm"){
            action_rate198::Local live;uint8_t input[]={1,0,90,1,0,16,1,0,24};
            live.advance(input,sizeof(input));expect198(live.value()==266 && live.frames()==1,"Personal action classification");
            live.reset();expect198(live.value()==0 && live.frames()==0,"Personal session reset");
            apmChecks198(p);std::cout<<"PASS\n";return 0;}
        native_replay::open(bytes.data(),bytes.size());
        if(mode=="capture"){
            expect198(argc>=5,"Missing capture output");
            int last=std::min(p.frames,argc>5?std::stoi(argv[5]):256);expect198(last>=0&&last<=8192,"Comparison window out of bounds");std::ofstream out(argv[4],std::ios::binary);
            for(int n=0;n<=last;++n){capture198(out);if(n<last)native_replay::advance();}
            expect198(bool(out),"Capture output failed");
        }else if(mode=="pacing"){
            // Same commands, steps and final world; only world presentation frequency differs.
            int frames=std::min(256,p.frames);
            for(int stride:{1,2,2,1}){
                native_replay::open(bytes.data(),bytes.size());
                auto start=std::chrono::steady_clock::now();int draws=0;
                for(int n=1;n<=frames;++n){native_replay::advance();if(n%stride==0){openbw_render(n*42.0);++draws;}}
                auto duration=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start);
                std::cout<<"PACE "<<frames<<" "<<draws<<" "<<duration.count()<<" "<<bwgame::sim_checksum(g_ui->st)<<" "<<g_ui->st.lcg_rand_state<<"\n";
            }
        }else throw std::runtime_error("Unknown mode");
        std::cout<<"PASS\n";return 0;
    }catch(const std::exception& ex){std::cerr<<"FAIL "<<ex.what()<<"\n";return 1;}
}
