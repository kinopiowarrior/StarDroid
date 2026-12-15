#include "../native/diagnostics_observer159.h"
#include <iostream>
#include <thread>
#include <vector>
#include <stdexcept>
#include <fstream>
using namespace native_diagnostics159;
static int checks;
static void check(bool value, const char* why) { ++checks; if (!value) throw std::runtime_error(why); }
static size_t count(const std::string& s, const std::string& word) { size_t n=0,p=0; while((p=s.find(word,p))!=std::string::npos){++n;p+=word.size();}return n; }
static void restart() { recorder().set_enabled(false); recorder().set_enabled(true); }
int main(int argc, char** argv) { try {
    check(!enabled(), "off by default");
    auto& r=recorder(); r.duration(Stage::World,0,90000,r.generation());
    check(r.report().find("calls=")==std::string::npos,"disabled duration ignored");
    Observations o; check(!o.due(0),"disabled sampler bypassed");
    restart(); const auto old=r.generation(); restart();
    r.duration(Stage::World,0,90000,old); check(r.report().find("calls=")==std::string::npos,"late worker rejected across recording generations");
    const uint64_t now=clock_ns();
    for(unsigned i=0;i<200;++i)r.duration(Stage::World,i,90000,r.generation(),now+uint64_t(i)*1000000000);
    auto report=r.report();
    if(argc>1){std::ofstream out(argv[1]);out<<report;check(bool(out),"report fixture written");}
    check(count(report,"\"event\"")==128,"native ring bounded");
    check(report.find("overwritten: 72")!=std::string::npos,"native overflow disclosed");
    check(report.find("\"frame\":199")!=std::string::npos&&report.find("\"frame\":0,")==std::string::npos,"ring keeps newest events");
    check(report.size()<50000,"native report bounded");
    r.set_enabled(false); check(r.report().find("\"frame\":199")!=std::string::npos,"stop keeps evidence");
    restart(); r.duration(Stage::Terrain,0,90000,r.generation(),now);
    for(int i=1;i<30;++i)r.duration(Stage::Terrain,i,90000+i,r.generation(),now+i);
    report=r.report(); check(count(report,"\"event\"")==1,"stage event throttled");
    check(report.find("calls=30")!=std::string::npos&&report.find("max_us=90029")!=std::string::npos,"throttling preserves maximum and counts");
    restart(); o.reset();
    for(int f=0;f<=720;f+=48){check(o.due(f),"sampler due");o.unit(f,17,0,6,100,100,500,100,true);}
    check(count(r.report(),"unit_no_progress_hint")==1,"stationary Move hint");
    for(int f=768;f<=1440;f+=48){o.due(f);o.unit(f,17,0,6,100,100,500,100,true);}
    check(count(r.report(),"unit_no_progress_hint")==1,"per-unit cooldown");
    restart(); o.reset();
    for(int f=0;f<=1200;f+=48){o.due(f);o.unit(f,17,0,6,100+f,100,5000,100,true);}
    check(count(r.report(),"unit_no_progress_hint")==0,"moving unit not stalled");
    restart(); o.reset();
    for(int f=0;f<=1200;f+=48){o.due(f);o.unit(f,17,0,14,100,100,500,100,true,false);}
    check(count(r.report(),"unit_no_progress_hint")==0,"attack-move fighting excluded from stationary hint");
    restart(); o.reset();
    for(int f=0;f<=1200;f+=48){o.due(f);o.unit(f,17,0,6,100,100,110,110,true);}
    check(count(r.report(),"unit_no_progress_hint")==0,"already at destination excluded");
    restart(); o.reset();
    for(int f=0;f<=960;f+=48){o.due(f);o.unit(f,f<480?17:4113,0,6,100,100,500,100,true);}
    check(count(r.report(),"unit_no_progress_hint")==0,"reused slot generation resets history");
    restart(); o.reset();
    for(int i=0;i<11;++i){o.due(i*48);o.unit(i*48,18,1,i%2?6:14,100,100,500,100,true,i%2);}
    check(count(r.report(),"order_switches_hint")==1,"alternating stationary orders hint");
    restart(); o.reset();
    for(int f=0;f<=3600;f+=48){o.due(f);o.script(f,123,1,0,2,55,62);}
    check(count(r.report(),"ai_wait_hint")==1,"long AI wait hint");
    check(r.report().find("\"c\":3600")!=std::string::npos,"age is simulation frames, not guessed seconds");
    restart(); o.reset();
    for(int f=0;f<=7200;f+=48){o.due(f);o.script(f,123,1,0,2,f/240,62);}
    check(count(r.report(),"ai_wait_hint")==0,"progressing script not flagged");
    restart(); o.reset();
    check(o.due(10000)&&!o.due(10001)&&o.due(10),"seek resets and sampling cadence bounded");
    restart(); std::vector<std::thread> threads;
    for(int t=0;t<8;++t)threads.emplace_back([&,t]{for(int i=0;i<10000;++i){r.duration(Stage(t%6),i,2,r.generation());if(i%100==0)(void)r.report();}});
    for(int i=0;i<1000;++i){r.set_enabled(i%2);(void)r.report();}
    for(auto& t:threads)t.join(); check(r.report().size()<50000,"concurrent toggles, asset workers and reports bounded");
    restart(); for(int i=0;i<100;++i)r.hint(Code::AiWait,i,0,unsigned(i),1,2);
    check(count(r.report(),"\"event\"")==8,"global hint burst capped");
    check(r.report().find("AI=92 suppressed")!=std::string::npos,"hint suppression disclosed");
    std::cout<<"RESULT {\"passed\":true,\"checks\":"<<checks<<",\"recorderBytes\":"<<sizeof(Recorder)<<",\"observerBytes\":"<<sizeof(Observations)<<"}\n";
    return 0;
}catch(const std::exception&e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
