// Builds against a private copy of the prepared engine with the logging call
// inserted by instrument.py. The APK has no access to this observer.
#include <iostream>
#include <fstream>
#include <cstring>
#include <array>
#include <set>
#include <tuple>
#include <map>
#include <string>
#include <cstdlib>
using OpKey=std::tuple<unsigned,int,int,int,int,int,int>;
struct Visit {int count=0,first=0,last=0;};
static std::map<OpKey,Visit> seen;
static bool try_empty=false;
static std::ofstream attempts;
static void record_instruction(int frame,unsigned id,int p,int file,int pc,int op,int town,int param) {
    auto& row=seen[OpKey{id,p,file,pc,op,town,param}];
    if(!row.count) row.first=frame;
    row.last=frame; ++row.count;
}
static void record_attack(int tick,unsigned id,int player,int file,int pc,int town,int count,int region,bool accepted,bool candidate,bool skipped){
    attempts<<tick<<"\t"<<std::string((const char*)&id,4)<<"\t"<<player<<"\t"<<file<<"\t"<<pc<<"\t"<<town<<"\t"<<count<<"\t"<<region<<"\t"<<accepted<<"\t"<<candidate<<"\t"<<skipped<<"\n";
}
#include "../native/runtime.cpp"
using namespace bwgame;
static void require_ok(bool ok,const char *text){if(!ok)throw std::runtime_error(text);}
int main(int argc,char**argv)try{
    if(argc!=6)throw std::runtime_error("campaign_trace DATA ARCHIVE MISSION FRAMES OUTPUT_PREFIX");
    std::string root=argv[1],prefix=argv[5];
    try_empty=std::getenv("SD_TRIAL_EMPTY") && std::string(std::getenv("SD_TRIAL_EMPTY"))=="1";
    attempts.open(prefix+".attacks");
    attempts<<"tick\tscript\towner\tfile\tpc\ttown\trequested\tregion\taccepted\tcandidate\ttrial_advance\n";
    int code=std::stoi(argv[3]),limit=std::stoi(argv[4]);
    open_archive(0,root+"/StarDat.mpq");open_archive(1,root+"/BrooDat.mpq");
    open_archive(2,root+"/patch_rt.mpq");open_archive(3,argv[2]);
    openbw_init_campaign(640,480,code);openbw_set_external_cursor(1);
    auto& g=*g_campaign;g.set_volume(0);
    require_ok(g.ai_campaign_session137() && !g.melee_ai && g.retail_ai223() && !g.hard_campaign_ai217,"expected default campaign");
    for(int i=0;i<limit&&!g_ui->outcome&&g.ai_error.empty();++i)native_step();
    std::ofstream out(prefix+".tsv");
    out<<"script\towner\tfile\tpc\top\ttown\targument\tfirst\tlast\tvisits\n";
    for(const auto& [k,v]:seen){
        auto [id,owner,file,pc,op,town,arg]=k;
        std::string name((const char*)&id,4);
        for(char& c:name)if(c<' '||c>'~')c='?';
        out<<name<<"\t"<<owner<<"\t"<<file<<"\t"<<pc<<"\t"<<op<<"\t"<<town<<"\t"<<arg<<"\t"<<v.first<<"\t"<<v.last<<"\t"<<v.count<<"\n";
    }
    out.close();attempts.close();
    require_ok(out.good() && attempts.good(),"trace write failed");
    std::ofstream summary(prefix+".result");
    summary<<code<<" "<<g.st.current_frame<<" "<<g.ai_clock<<" "<<int(g_ui->outcome)<<" "<<g.threads.size()<<" "<<seen.size()<<"\n";
    for(int p=0;p<8;++p)for(size_t q=0;q<=g.extra_towns[p].size();++q){
        const auto &a=g.ai_town(p,int(q));
        if(a.opcodes||a.active)summary<<"town "<<p<<" "<<q<<" "<<a.built<<" "<<a.trained<<" "<<a.attacks<<"\n";
    }
    if(!g.ai_error.empty())summary<<"error "<<g.ai_error.c_str()<<"\n";
    require_ok(g.ai_error.empty(),g.ai_error.c_str());
    close_game();return 0;
}catch(const std::exception& ex){std::cerr<<ex.what()<<"\n";return 1;}
