// Read-only winner presentation metadata against the complete production engine.
#include "../native/runtime.cpp"
#include <iostream>
#include <sstream>
using namespace bwgame;
static int checks=0,cases=0;
static std::string maps;
static void check(bool good,const char* why){++checks;if(!good)throw std::runtime_error(why);}
static std::vector<uint8_t> world(){std::vector<uint8_t> bytes;native_save::Codec codec(false,bytes,g_ui->st);codec.world();return bytes;}
static unsigned header_mask(const std::string& raw){
    std::string line=raw.substr(0,raw.find('\n'));std::istringstream fields(line);std::string field;
    std::getline(fields,field,'\t');std::getline(fields,field,'\t');
    check(bool(std::getline(fields,field,'\t')),"Observer result header lacks living-side mask");return unsigned(std::stoul(field));
}
static void expect(unsigned mask){
    ++cases;auto before=world();auto rng=g_ui->st.lcg_rand_state;auto outgoing=g_ui->outgoing;
    auto outcome=g_ui->outcome;auto frame=g_ui->st.current_frame;
    auto raw=std::string(g_ui->stats_text());check(header_mask(raw)==mask,"Observer result header has wrong winner mask");
    check(g_ui->observer_result_mask163()==mask,"Observer method disagrees with header");
    for(int i=0;i<10;++i)check(raw==g_ui->stats_text(),"Repeated read changed score metadata");
    check(world()==before,"Results query changed synchronized world");
    check(g_ui->st.lcg_rand_state==rng,"Results query advanced RNG");
    check(g_ui->outgoing==outgoing,"Results query changed command queue");
    check(g_ui->outcome==outcome&&g_ui->st.current_frame==frame,"Results query changed match state");
}
static void init(int count,int first,int second){
    close_game();open_archive(3,maps+"/observer159-"+std::to_string(count)+".scx");
    int races[8],controllers[8]{},teams[8];
    for(int p=0;p<8;++p){races[p]=p?second:first;controllers[p]=p<count?2:0;teams[p]=p+1;}
    configured_init(640,480,0,races,controllers,3,true,false,false,teams,false,false,false,nullptr,nullptr,0,0,24,0,0,true);
    check(g_ui&&g_ui->observer159,"Fixture did not create observer match");
    g_ui->events_seeded=true;
    for(int p=0;p<count;++p)check(g_ui->st.players[p].victory_state==0,"Fixture began with terminal player state");
}
static void kill_owner(int owner){
    a_vector<unit_t*> units;for(auto* u:ptr(g_ui->st.player_units[owner]))units.push_back(u);
    for(auto* u:units)if(!g_ui->unit_dying(u))g_ui->kill_unit(u);
}
int main(int argc,char**argv){try{
    check(argc==3,"Need private data and generated maps");std::string data=argv[1];maps=argv[2];
    open_archive(0,data+"/StarDat.mpq");open_archive(1,data+"/BrooDat.mpq");open_archive(2,data+"/patch_rt.mpq");
    for(int a=0;a<3;++a)for(int b=0;b<3;++b)for(int winner=0;winner<2;++winner){
        init(2,a,b);expect(0);g_ui->check_observer_end159();check(g_ui->outcome==0,"Live enemies ended prematurely");
        kill_owner(1-winner);g_ui->check_observer_end159();check(g_ui->outcome==4,"Observer failed to end after elimination");
        check(g_ui->st.players[winner].victory_state==0,"Regression no longer covers inferred winner state zero");expect(1u<<winner);
        auto rows=std::string(g_ui->stats_text());std::istringstream lines(rows);std::string line;std::getline(lines,line);
        int count=0;while(std::getline(lines,line)){check(line.rfind("0\t",0)==0,"Observer AI row marked local human");++count;}
        check(count==2,"Result roster omitted losing participant");
    }
    init(8,1,2);for(int p=0;p<7;++p)kill_owner(p);g_ui->check_observer_end159();expect(128);
    init(2,1,2);g_ui->outcome=4;expect(0); // Forced display while enemies live has no winner.
    g_ui->st.alliances[0][1]=1;expect(0); // One-way alliance is insufficient.
    g_ui->st.alliances[1][0]=1;expect(3); // Both surviving allies are valid winning races.
    g_ui->events_seeded=false;expect(0);g_ui->events_seeded=true;
    g_ui->st.players[0].victory_state=2;expect(2); // Defeated owners with surviving units excluded.
    g_ui->st.players[1].victory_state=1;expect(0); // Left/defeated-only roster has no winning side.
    init(2,1,1);kill_owner(0);kill_owner(1);g_ui->check_observer_end159();expect(0);
    init(2,1,2);g_ui->observer159=false;g_ui->outcome=1;
    auto before=world();auto ordinary=std::string(g_ui->stats_text());
    check(ordinary.substr(0,ordinary.find('\n'))==std::string("1\t")+std::to_string(g_ui->st.current_frame),"Ordinary result header changed");
    check(g_ui->observer_result_mask163()==0&&world()==before,"Ordinary query changed simulation");
    close_game();std::cout<<"RESULT {\"passed\":true,\"build\":163,\"checks\":"<<checks<<",\"cases\":"<<cases<<",\"racePairings\":9,\"eliminationWinners\":18,\"worldUnchanged\":true,\"rngUnchanged\":true,\"outgoingUnchanged\":true,\"nonObserverHeaderUnchanged\":true}\n";return 0;
}catch(const std::exception&e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
