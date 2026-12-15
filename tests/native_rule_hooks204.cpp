// Build against the current source or a pre-hook source with -DLEGACY_RULES204.
#include "runtime.cpp"
#include <iostream>
#include <fstream>
#include <map>

using namespace bwgame;
using U=UnitTypes;
using Bytes=std::vector<uint8_t>;
static void check(bool condition,const char* message) { if (!condition) throw std::runtime_error(message); }
static unit_t* owned(U type,bool finished=true) {
    for (unit_t* unit:ptr(g_ui->st.player_units[0]))
        if (g_ui->unit_is(unit,type) && !g_ui->unit_dying(unit) && (!finished || g_ui->u_completed(unit))) return unit;
    return nullptr;
}
static void init(const char* map,int viewer,bool heroes=true) {
    close_game();open_archive(3,map);
    int races[8]={1,1},controllers[8]={1,1};
    configured_init(640,480,viewer,races,controllers,2,true,false,true,nullptr,false,heroes,
                    false,nullptr,nullptr,0,0,24,0,4); // Ordinary, two-human melee with starting harvest.
}
static void select(unit_t* unit) {
    auto tag=g_ui->get_unit_id(unit).raw_value;
    g_ui->cmds.select(&tag,1);
}
static void build(U type,unit_t* worker) {
    const auto* building=g_ui->get_unit_type(type);
    auto start=owned(U::Terran_Command_Center)->position;
    for(int radius=3;radius<12;++radius) {
        for(int dy=-radius;dy<=radius;++dy)for(int dx=-radius;dx<=radius;++dx) {
            if(std::abs(dx)!=radius && std::abs(dy)!=radius)continue;
            int tx=start.x/32+dx,ty=start.y/32+dy;
            xy center(tx*32+building->placement_size.x/2,ty*32+building->placement_size.y/2);
            if(tx<0||ty<0||!g_ui->can_place_building(worker,0,building,center,false,false))continue;
            select(worker);g_ui->cmds.build(Orders::PlaceBuilding,type,tx,ty);
            return;
        }
    }
    throw std::runtime_error("Could not find a buildable tile in the map");
}
static void recruit(unit_t* producer) {
    g_ui->current_selection_clear();g_ui->current_selection_add(producer);
    g_ui->on_selection(false);g_ui->menu=0;g_ui->refresh_card();
    for(int i=0;i<int(g_ui->card.size());++i) {
        const auto item=g_ui->card[i];
        if(item.act==play_ui::C_TRAIN && item.ut==U::Hero_Jim_Raynor_Marine) {
            check(item.enabled,"Hero was unavailable at a completed Engineering Bay");
            check(g_ui->run_command(item.key,i),"Hero command card refused recruitment");return;
        }
    }
    throw std::runtime_error("Hero absent from the command card");
}
static void turn(const Bytes& input) {
    std::array<Bytes,8> orders{};
    orders[0]=input;
    net_apply_all(orders);
    while(net_remaining) net_step();
}
int main(int argc,char** argv) {
    try {
        check(argc==4,"Expected CORE MAP OUTPUT_REPLAY");
        std::string core=argv[1];
        open_archive(0,core+"/StarDat.mpq");open_archive(1,core+"/BrooDat.mpq");open_archive(2,core+"/patch_rt.mpq");
        init(argv[2],0,false);
#ifndef LEGACY_RULES204
        auto rejects=[&](unsigned api,rule_hooks::RuleVersion ref,unsigned op,U operand) {
            try{rule_hooks::compile(g_ui->game_st,api,ref,op,operand);}
            catch(const std::exception&){return true;}
            return false;
        };
        auto ref=hero_rules204::version;
        check(rejects(1,ref,1,U::Hero_Jim_Raynor_Marine),"Disabled rule accepted a command");
#endif
        init(argv[2],0);
#ifndef LEGACY_RULES204
        check(rejects(8,ref,1,U::Hero_Jim_Raynor_Marine) && rejects(1,{9,1},1,U::Hero_Jim_Raynor_Marine)
           && rejects(1,{1,2},1,U::Hero_Jim_Raynor_Marine),"Unknown version or id accepted");
        check(rejects(1,ref,99,U::Hero_Jim_Raynor_Marine) && rejects(1,ref,1,U::Terran_Marine)
           && rejects(1,ref,1,U::Hero_Edmund_Duke_Siege_Mode),"Unknown command, content or alias accepted");
#endif
        const auto* product=g_ui->get_unit_type(U::Hero_Jim_Raynor_Marine);
        check(product->mineral_cost==100 && product->build_time==g_ui->get_unit_type(U::Terran_Marine)->build_time,
              "Registered content was not installed");
        std::vector<Bytes> inputs;
        std::map<int,uint64_t> hashes;
        int phase=0,tries=0,saved_frame=-1;
        Bytes saved;
        hashes[0]=net_hash();
        while(g_ui->st.current_frame<15000 && !owned(U::Hero_Jim_Raynor_Marine)) {
            const int frame=g_ui->st.current_frame;
            if(phase==0 && g_ui->st.current_minerals[0]>=150) {
                build(U::Terran_Barracks,owned(U::Terran_SCV));phase=1;
            }else if(phase==1 && owned(U::Terran_Barracks) && g_ui->st.current_minerals[0]>=125) {
                build(U::Terran_Engineering_Bay,owned(U::Terran_SCV));phase=2;
            }else if(phase==2 && owned(U::Terran_Engineering_Bay) && g_ui->st.current_minerals[0]>=100) {
                recruit(owned(U::Terran_Engineering_Bay));phase=3;
            }else if(phase==3 && owned(U::Terran_Engineering_Bay)->build_queue.size()) {
                check(!g_ui->unit_can_build(owned(U::Terran_Engineering_Bay),product),"One-per-player rule permitted a second recruit");
                // Deliver a duplicate through the same canonical action decoder used by replays and remote peers.
                select(owned(U::Terran_Engineering_Bay));g_ui->cmds.type(31,U::Hero_Jim_Raynor_Marine);
                phase=4;tries++;
            }
            inputs.emplace_back(g_ui->outgoing.begin(),g_ui->outgoing.end());g_ui->outgoing.clear();
            turn(inputs.back());
            if(phase==4 && saved.empty()) {
                auto* bay=owned(U::Terran_Engineering_Bay);
                check(bay->build_queue.size()==1,"Unauthorized second recruit mutated the queue");
                saved=net_save();saved_frame=g_ui->st.current_frame;
            }
            if(!inputs.back().empty()||g_ui->st.current_frame%256==0 || g_ui->st.current_frame==saved_frame)
                hashes[g_ui->st.current_frame]=net_hash();
        }
        check(phase==4 && tries==1 && !saved.empty() && owned(U::Hero_Jim_Raynor_Marine),"Recruitment did not finish in this normal match");
        const int final_frame=g_ui->st.current_frame;
        hashes[final_frame]=net_hash();
        Bytes replay=native_replay::save();
        std::ofstream stream(argv[3],std::ios::binary);stream.write((const char*)replay.data(),replay.size());stream.close();
        check(native_replay::parse(replay.data(),replay.size()).rules.heroes,"Replay lost rule identity");
        init(argv[2],1);
        for(auto& input:inputs) {
            turn(input);
            auto expected=hashes.find(g_ui->st.current_frame);
            if(expected!=hashes.end())check(net_hash()==expected->second,"Remote slot simulation diverged");
        }
        init(argv[2],0);net_restore(saved);
        check(g_ui->st.current_frame==saved_frame && net_hash()==hashes.at(saved_frame),"Save restore lost queued custom command");
        while(g_ui->st.current_frame<final_frame)turn({});
        check(net_hash()==hashes.at(final_frame),"Save continuation diverged");
        init(argv[2],0,false);
        bool rejected=false;try{net_restore(saved);}catch(const std::exception&){rejected=true;}
        check(rejected,"Mismatched custom rule save accepted");
        native_replay::open(replay.data(),replay.size());
        check(g_ui->game_st.hero_mode,"Replay did not activate rule");
        for(int i=0;i<final_frame;i++) {
            native_replay::advance();
            if(auto h=hashes.find(g_ui->st.current_frame);h!=hashes.end()) {
                const bool before=net_active;net_active=true;auto value=net_hash();net_active=before;
                check(value==h->second,"Recorded custom command diverged");
            }
        }
        std::cout<<"PASS frames="<<final_frame<<" syncedCheckpoints="<<hashes.size()
                 <<" saveFrame="<<saved_frame<<" finalHash="<<hashes.at(final_frame)<<"\n";
    }catch(const std::exception& ex){std::cerr<<"FAIL "<<ex.what()<<"\n";return 1;}
}
