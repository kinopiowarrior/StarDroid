// Independent ground and air searches on the actual maps and unit lists of all sixteen flagged entries.
#include "../native/runtime.cpp"
#include <filesystem>
#include <fstream>
#include <iostream>
#include <set>
using namespace bwgame;
static void check(bool ok,const char* what){if(!ok)throw std::runtime_error(what);}
#include "compare246/terrain.h"
int main(int argc,char** argv)try{
    check(argc==4,"fronts DATA SAVES OUTPUT");
    std::string root=argv[1],dir=argv[3];std::filesystem::create_directories(dir);
    open_archive(0,root+"/StarDat.mpq");open_archive(1,root+"/BrooDat.mpq");open_archive(2,root+"/patch_rt.mpq");
    std::ofstream csv(dir+"/choices.csv");
    csv<<"mission,owner,seed,wave,stage,goal\n";
    for(int mission:{9,101,102,109,110,205,208,306,307,401,506,508,509,510,514,524}) {
        close_game();open_archive(3,root+(mission>=300?"/BroodWar.mpq":"/StarCraft.mpq"));
        openbw_init_campaign(640,480,mission);
        std::ifstream in(std::string(argv[2])+"/"+std::to_string(mission)+".bin",std::ios::binary);
        std::vector<uint8_t> bytes((std::istreambuf_iterator<char>(in)),{});
        restore_game(bytes);
        auto& g=*g_campaign;
        auto prefix=dir+"/"+std::to_string(mission);
        write_terrain(g,(prefix+".map").c_str());
        std::ofstream out(prefix+".inputs");
        std::set<const unit_t*> seen;
        auto dump=[&](const unit_t* u,bool listed){
            if(!u->sprite||!seen.insert(u).second)return;
            out<<"unit "<<listed<<" "<<int(u->owner)<<" "<<int(u->sprite->owner)<<" "<<int(u->unit_type->id)
               <<" "<<int(u->order_type->id)<<" "<<u->sprite->position.x<<" "<<u->sprite->position.y
               <<" "<<uint32_t(u->status_flags)<<" "<<uint32_t(u->detected_flags)<<"\n";
        };
        for(auto* u:ptr(g.st.visible_units))dump(u,true);
        for(int p=0;p<12;++p)for(auto* u:ptr(g.st.player_units[p]))dump(u,false);
        for(const auto& t:g.threads)if(!t.done&&g.scripts[t.file][t.pc]==14) {
            int p=t.owner;
            out<<"player "<<p<<" "<<t.pc<<" "<<t.pos.x<<" "<<t.pos.y<<" "<<g.ai_campaign_flag223(p);
            for(int a=0;a<12;++a)out<<" "<<int(g.st.alliances[p][a]);
            out<<"\n";
            for(const auto& r:g.regions112[p])out<<"region "<<p<<" "<<r.region<<" "<<int(r.state)<<" "<<r.flags<<"\n";
            for(int wave:{11,9})for(uint32_t seed:{0u,1u,123456789u,0xdeadbeefu}) {
                g.towns[p].wave.fill(0);g.towns[p].wave[wave-1]=1;g.st.lcg_rand_state=seed;
                auto route=g.campaign_route_for253(p,t.pos);
                csv<<mission<<','<<p<<','<<seed<<','<<wave<<','<<route.stage<<','<<route.goal<<'\n';
            }
        }
        out.close();check(out.good(),"snapshot write failed");
    }
    csv.close();check(csv.good(),"CSV write failed");close_game();return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<"\n";return 1;}
