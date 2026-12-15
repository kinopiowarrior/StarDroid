// Run campaign missions without player input and branch at fixed save points.
// Each save is restored on a freshly loaded map, then compared frame by frame.
#include "runtime.cpp"
#include <iostream>
#include <iomanip>
#include <stdexcept>
#include <string>
#include <vector>
#include <cstdlib>

struct State226 {
    uint32_t hash;
    int frame, ai, outcome;
    State226():hash(bwgame::sim_checksum(g_ui->st)),frame(g_ui->st.current_frame),ai(g_campaign->ai_clock),outcome(g_ui->outcome){}
    bool operator==(const State226& r) const {return hash==r.hash&&frame==r.frame&&ai==r.ai&&outcome==r.outcome;}
};

int main(int argc,char** argv) {
    if(argc!=6&&argc!=7)return 2;
    bool hard=argc==7&&std::string(argv[6])=="--hard";
    if(argc==7&&!hard)return 2;
    std::string root=argv[1];
    int limit=std::stoi(argv[2]),stride=std::stoi(argv[3]),shard=std::stoi(argv[4]),count=std::stoi(argv[5]);
    int index=0,failed=0;
    open_archive(0,root+"/StarDat.mpq");open_archive(1,root+"/BrooDat.mpq");open_archive(2,root+"/patch_rt.mpq");
    for(const auto& entry:web_campaigns){
        const int code=entry.code;
        if(index++%count!=shard) continue;
        int at=0,comparisons=0,requests=0,drops=0,passengers=0;
        auto boot=[&](){
            close_game();
            open_archive(3,root+(entry.expansion?"/BroodWar.mpq":"/StarCraft.mpq"));
            openbw_init_campaign(640,480,code);
            openbw_set_external_cursor(1);
            if(!g_campaign||g_campaign->presentation_mission!=code) throw std::runtime_error("load");
        };
        auto step=[&](){
            int prior=g_ui->st.current_frame;native_step();
            if(!g_campaign->ai_error.empty())throw std::runtime_error(g_campaign->ai_error);
            if(g_ui->st.current_frame!=prior+1 && !g_ui->outcome)throw std::runtime_error("frame stalled");
        };
        std::cout<<"BEGIN "<<code<<std::endl;
        try{
            boot();
            g_campaign->hard_campaign_ai217=hard;
            for(int frame=1;frame<=limit&&!g_ui->outcome;frame++) {
                at=frame;
                step();
                if(!(frame%100)){
                    for(auto* u:bwgame::ptr(g_ui->st.visible_units)){
                        if(g_ui->unit_dying(u))continue;
                        auto order=u->order_type->id;
                        if(order==bwgame::Orders::Pickup4)++requests;
                        if(order==bwgame::Orders::MoveUnload||order==bwgame::Orders::Unload)++drops;
                        if(g_ui->unit_provides_space(u)){
                            for(auto* n:g_ui->loaded_units(u)){
                                if(g_ui->unit_dying(n))continue;
                                if(!g_ui->u_loaded(n)||n->connected_unit!=u)throw std::runtime_error("mismatched cargo slot");
                                ++passengers;
                            }
                        }
                    }
                }
                if(frame%stride||g_ui->outcome)continue;
                if (frame==limit) break;
                auto saved=save_game();
                std::vector<State226> expected;
                expected.emplace_back();
                for(int i=0;i<128 && frame+i<limit && !g_ui->outcome;i++){
                    step();expected.emplace_back();
                }
                boot();restore_game(saved);
                if(g_campaign->hard_campaign_ai217!=hard)throw std::runtime_error("difficulty changed after restore");
                for(size_t n=0;n<expected.size();n++){
                    if (n)step();
                    State226 current;
                    if (!(current==expected[n])) {
                        std::cout<<"DIVERGE "<<code<<" "<<frame<<" +"<<n<<" expected "<<expected[n].hash<<" "<<expected[n].ai<<" got "<<current.hash<<" "<<current.ai<<std::endl;
                        throw std::runtime_error("after restore");
                    }
                    comparisons++;
                }
                std::cout<<"CHECK "<<code<<" "<<frame<<" "<<expected.back().frame<<" "<<expected.back().hash<<" "<<comparisons<<std::endl;
                frame+=int(expected.size())-1;
            }
            std::cout<<"END "<<code<<" "<<g_ui->st.current_frame<<" "<<g_ui->outcome<<" "<<comparisons<<" "<<requests<<" "<<drops<<" "<<passengers<<std::endl;
        }catch(const std::exception& e){
            std::cout<<"FAIL "<<code<<" "<<at<<" "<<e.what()<<std::endl;failed++;
        }
    }
    close_game();return failed?1:0;
}
