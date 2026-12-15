#include "../../native/runtime.cpp"
#include <iomanip>
#include <iostream>
#include <sstream>

using retail_lan200::bytes_t;
using retail_lan200::slots_t;

static void readTable(slots_t& table) {
    for(int& value:table) if (!(std::cin>>value)) throw std::runtime_error("Missing player table");
}
static bytes_t decode(const std::string& text) {
    bytes_t out;
    if(text=="-") return out;
    if(text.size()%2 || text.size()>1024) throw std::runtime_error("Invalid test turn length");
    for(size_t i=0;i<text.size();i+=2) out.push_back(std::stoul(text.substr(i,2),nullptr,16));
    return out;
}

int main(int argc,char** argv) {
    try {
        if(argc!=4) return 2;
        const bool economy=std::string(argv[3])=="economy";
        const std::string data=argv[1];
        open_archive(0,data+"/StarDat.mpq");
        open_archive(1,data+"/BrooDat.mpq");
        open_archive(2,data+"/patch_rt.mpq");
        open_archive(3,argv[2]);
        std::string op;
        while (std::cin>>op) {
            if(op=="start") {
                int me,peerCount,mode,speed,rate;
                uint32_t seed;
                std::cin>>me>>mode>>speed>>rate>>seed>>peerCount;
                if(peerCount<2 || peerCount>8) throw std::runtime_error("Bad test peer count");
                std::vector<int> peers(peerCount);
                for (int& peer:peers) std::cin>>peer;
                slots_t races{},controllers{},teams{},colors{};
                readTable(races);readTable(controllers);readTable(teams);readTable(colors);
                retail_lan200::start_room(me,peers,races,controllers,teams,&colors,mode,speed,rate,seed);
                std::cout<<"OK "<<g_ui->st.current_frame<<std::endl;
            } else if(op=="local") {
                int update;std::cin>>update;
                if(update==18) {
                    bool ordered=false;
                    for(auto* u:ptr(g_ui->st.player_units[g_ui->my_player])) {
                        if(!g_ui->ut_worker(u)) continue;
                        const uint32_t id=g_ui->get_unit_id(u).raw_value;
                        g_ui->cmds.select(&id,1);
                        g_ui->cmds.default_order(u->position+bwgame::xy(32,16),0,false);
                        ordered=true;
                        break;
                    }
                    if(!ordered) throw std::runtime_error("No local worker for gameplay input");
                }
                if(economy && update==48) {
                    bwgame::unit_t* worker=nullptr;
                    for(auto* u:ptr(g_ui->st.player_units[g_ui->my_player])) {
                        if(g_ui->ut_worker(u)){worker=u;break;}
                    }
                    if(!worker)throw std::runtime_error("Missing gathering worker");
                    bwgame::unit_t* mineral=nullptr;
                    int closest=1000000;
                    for(auto* target:ptr(g_ui->st.player_units[11])) {
                        if(!g_ui->unit_is_mineral_field(target)) continue;
                        const int distance=std::abs(target->position.x-worker->position.x)+std::abs(target->position.y-worker->position.y);
                        if(distance<closest){mineral=target;closest=distance;}
                    }
                    if(!mineral)throw std::runtime_error("Missing mineral patch");
                    uint32_t id=g_ui->get_unit_id(worker).raw_value;
                    g_ui->cmds.select(&id,1);
                    g_ui->cmds.default_order(mineral->position,g_ui->get_unit_id(mineral).raw_value,false);
                }
                if(economy && update==120) {
                    const int race=int(g_ui->st.players[g_ui->my_player].race);
                    auto worker=race==0?bwgame::UnitTypes::Zerg_Drone:race==1?bwgame::UnitTypes::Terran_SCV:bwgame::UnitTypes::Protoss_Probe;
                    auto producer=race==0?bwgame::UnitTypes::Zerg_Larva:race==1?bwgame::UnitTypes::Terran_Command_Center:bwgame::UnitTypes::Protoss_Nexus;
                    bool found=false;
                    for(auto* u:ptr(g_ui->st.player_units[g_ui->my_player])) {
                        if(u->unit_type->id!=producer)continue;
                        auto id=g_ui->get_unit_id(u).raw_value;
                        g_ui->cmds.select(&id,1);
                        g_ui->cmds.type(race==0?35:31,worker);
                        found=true;break;
                    }
                    if(!found)throw std::runtime_error("Missing local production unit");
                }
                auto bytes=retail_lan200::local(update,0);
                std::ostringstream hex;
                for(unsigned value:bytes) hex<<std::hex<<std::setw(2)<<std::setfill('0')<<value;
                std::cout<<"OK "<<hex.str()<<std::endl;
            } else if(op=="pause") {
                int enabled;std::cin>>enabled;
                command(43,enabled,0,0,0);
                std::cout<<"OK requested"<<std::endl;
            } else if(op=="rally") {
                int slot;std::cin>>slot;bool found=false;
                for(auto* unit:ptr(g_ui->st.player_units.at(slot))){
                    if(unit->unit_type->id!=bwgame::UnitTypes::Protoss_Nexus) continue;
                    auto point=unit->building.rally.pos;
                    std::cout<<"OK "<<point.x<<" "<<point.y<<std::endl;
                    found=true;break;
                }
                if(!found)throw std::runtime_error("Remote host Nexus missing");
            } else if(op=="view") {
                auto& st=g_ui->st;
                std::cout<<"OK "<<st.current_frame<<" "<<value_query(54,0)<<" "<<value_query(55,0)
                         <<" "<<retail_lan200::units(st)<<" "<<st.lcg_rand_state
                         <<" "<<st.current_minerals[g_ui->my_player]<<std::endl;
            } else if(op=="apply" || op=="depart") {
                int sequence;std::cin>>sequence;
                std::vector<retail_lan200::departure> departures;
                if(op=="depart"){
                    int count; std::cin>>count;
                    if(count<1 || count>7)throw std::runtime_error("Invalid test leave count");
                    for(int i=0;i<count;++i){int slot,reason;std::cin>>slot>>reason;departures.push_back({slot,reason});}
                }
                std::array<bytes_t,8> bytes{};
                retail_lan200::streams_t streams{};
                for(size_t i=0;i<8;++i) {
                    std::string token;std::cin>>token;
                    if(token=="null") continue;
                    bytes[i]=decode(token);
                    streams[i]=&bytes[i];
                }
                retail_lan200::apply_room(sequence,streams,departures);
                std::cout<<"OK "<<g_ui->st.current_frame<<std::endl;
            } else throw std::runtime_error("Unknown test command");
        }
    } catch(const std::exception& e) {
        std::cout<<"ERR "<<e.what()<<std::endl;
        return 1;
    }
}
