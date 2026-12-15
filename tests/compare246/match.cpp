// Native replay trace. Recorded selections are observations, not ground truth
// about validity after input latency, deaths and simultaneous commands.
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

int main(int argc,char**argv) {
 try {
    check(argc>=4,"usage: match core replay output [limit [unit-detail-start [slot-list]]]");
    std::string core=argv[1];
    open_archive(0,core+"/StarDat.mpq");open_archive(1,core+"/BrooDat.mpq");open_archive(2,core+"/patch_rt.mpq");
    auto bytes=read_file197(argv[2]);
    auto params=parse197(bytes);
    check(!params.use_map_settings,"Scenario outside normal gameplay");
    std::cerr<<"Map "<<params.mapName<<" frames "<<params.frames<<" modern "<<params.remastered159<<" expanded "<<params.expanded159<<"\n";
    open_replay197(bytes);
    auto &p=native_replay::playing;
    auto &g=*g_ui;
    auto &s=g.st;
    g.set_volume(0);
    std::string out=argv[3];
    std::ofstream fp(out+".bin",std::ios::binary),meta(out+".txt");
    check(fp.good()&&meta.good(),"output");
    std::ofstream cross(out+".cross");
    const int dump_start=argc>=6?std::stoi(argv[5]):-1;
    const std::string filter=argc>=7?","+std::string(argv[6])+",":"";
    // Optional, independent state groups. Keep 0-based frame zero, use
    // big-endian 64-bit hashes over ordered 32-bit values on both hosts.
    std::ofstream extended;
    if(const char* target=std::getenv("SD_EXTRA_TRACE")){
        extended.open(target,std::ios::binary);
        check(bool(extended),"Extended trace output unavailable");
    }
    // The expanded replay format numbers the two pool segments in
    // reverse order after the first slot. Compare the on-wire slot.
    auto replay_slot=[&](unsigned i) -> unsigned {
        return !p.expanded159?i+1:i==0?1:i<1700?i+1701:i-1698;
    };
    auto detail_groups=[&](){
        std::array<uint64_t,6> hash;
        hash.fill(0xcbf29ce484222325ull);
        auto add=[&](int group,uint32_t value){hash[group]=(hash[group]^value)*1099511628211ull;};
        for(int player=0;player<8;player++)add(0,s.current_gas[player]);
        for(auto* u:ptr(s.visible_units)){
            add(1,replay_slot(u->index));add(1,u->owner);add(1,int(u->unit_type->id));
            add(2,u->hp.raw_value);add(2,u->shield_points.raw_value);add(2,uint16_t(u->energy.raw_value));
            add(3,int(u->order_type->id));add(3,u->order_state);add(3,u->remaining_build_time);
            add(3,u->order_process_timer);add(3,u->main_order_timer);
            add(3,u->order_target.pos.x);add(3,u->order_target.pos.y);
            add(4,u->exact_position.x.raw_value);add(4,u->exact_position.y.raw_value);
            add(4,u->velocity.x.raw_value);add(4,u->velocity.y.raw_value);
            add(4,u->current_speed.raw_value);add(4,u->next_speed.raw_value);
            add(4,uint8_t(u->heading.raw_value));add(4,uint8_t(u->current_velocity_direction.raw_value));
            add(4,uint8_t(u->desired_velocity_direction.raw_value));add(4,uint8_t(u->next_velocity_direction.raw_value));
            add(5,int(u->movement_state));add(5,u->movement_flags);add(5,u->status_flags);
            add(5,u->move_target.pos.x);add(5,u->move_target.pos.y);
            add(5,u->next_movement_waypoint.x);add(5,u->next_movement_waypoint.y);
            add(5,u->next_target_waypoint.x);add(5,u->next_target_waypoint.y);
            add(5,u->move_target_timer);add(5,u->pathing_collision_counter);add(5,u->pathing_flags);
        }
        for(auto v:hash)for(int shift=56;shift>=0;shift-=8)extended.put(char(v>>shift));
    };
    auto report=[&](){
        if(extended.is_open())detail_groups();
        cross<<s.current_frame<<" "<<retail_lan200::units(s)<<" "<<uint32_t(s.lcg_rand_state);
        for(int j=0;j<8;++j) cross<<" "<<s.current_minerals[j];
        cross<<"\n";
        if(dump_start>=0 && s.current_frame>=dump_start){
            cross<<"R "<<s.current_frame;
            for(int i=0;i<256;i++)if(s.random_counts[i])cross<<" "<<i<<"="<<s.random_counts[i];
            cross<<"\n";
            for(auto* u:ptr(s.visible_units)){
                if(!filter.empty() && filter.find(","+std::to_string(replay_slot(u->index))+",")==std::string::npos)continue;
                cross<<"D "<<s.current_frame<<" "<<u->owner<<" "<<int(u->unit_type->id)
                     <<" "<<u->position.x<<" "<<u->position.y<<" "<<(u->hp.raw_value+255)/256
                     <<" "<<u->shield_points.raw_value<<" "<<uint16_t(u->energy.raw_value)
                     <<" "<<int(u->order_type->id)<<" "<<int(u->order_state)<<" "<<u->remaining_build_time
                     <<" "<<replay_slot(u->index)
                     <<" "<<int(u->movement_state)<<" "<<u->movement_flags<<" "<<int(uint8_t(u->heading.raw_value))
                     <<" "<<int(uint8_t(u->current_velocity_direction.raw_value))<<" "<<int(uint8_t(u->desired_velocity_direction.raw_value))
                     <<" "<<int(uint8_t(u->next_velocity_direction.raw_value))<<" "<<u->current_speed.raw_value<<" "<<u->next_speed.raw_value
                     <<" "<<u->move_target.pos.x<<" "<<u->move_target.pos.y
                     <<" "<<u->next_movement_waypoint.x<<" "<<u->next_movement_waypoint.y
                     <<" "<<u->next_target_waypoint.x<<" "<<u->next_target_waypoint.y
                     <<" "<<u->exact_position.x.raw_value<<" "<<u->exact_position.y.raw_value
                     <<" "<<u->velocity.x.raw_value<<" "<<u->velocity.y.raw_value<<" "<<u->status_flags
                     <<" "<<u->order_target.pos.x<<" "<<u->order_target.pos.y<<" "<<u->order_process_timer
                     <<" "<<u->main_order_timer<<" "<<u->move_target_timer<<" "<<u->pathing_collision_counter
                     <<" "<<u->pathing_flags<<" "<<int(u->path!=nullptr);
                if(u->path){
                    auto* p=u->path;
                    cross<<" "<<p->delay<<" "<<p->state_flags<<" "<<p->creation_frame<<" "<<p->current_short_path_index;
                    for(auto v:p->short_path)cross<<" "<<v.x<<" "<<v.y;
                }
                cross<<"\n";
            }
        }
    };
    report();
    using ref=std::pair<int,size_t>;
    std::vector<ref> commands;
    int f=0;
    native_replay::walk_validated_actions197(p,[&](size_t pos){f=native_replay::u32(p.actions.data()+pos);},
        [&](size_t start,size_t end){commands.emplace_back(f,start);});
    size_t at=0,refs=0,missing=0;
    int stop=argc==4?p.frames:std::min(p.frames,atoi(argv[4]));
    std::cerr<<"commands "<<commands.size()<<"\n";
    struct Seen { int last=-1,owner=-1,type=-1,hp=0,order=0,x=0,y=0; };
    const bool detail=std::getenv("SD_UNIT_TIMELINE")!=nullptr;
    std::map<unsigned,Seen> history;
    for(int n=0;n<stop;n++) {
        auto remember=[&](const unit_t *u){
            if(!u->sprite||!u->order_type||g.unit_dead(u))return;
            const unsigned i=u->index;
            const bool expanded=p.expanded159;
            const unsigned slot=replay_slot(i);
            unsigned tag=unsigned(u->unit_id_generation)<<(expanded?13:11)|slot;
            if(!p.remastered159)tag&=65535;
            if(detail&&u->owner<8){
                if(!history.count(tag)||history[tag].type!=int(u->unit_type->id))
                    meta<<"B "<<n<<" "<<tag<<" "<<u->owner<<" "<<int(u->unit_type->id)<<" "<<u->position.x<<" "<<u->position.y<<"\n";
                if(n%50==0 && (g.ut_worker(u)||g.ut_resource_depot(u)) && n<=1300)
                    meta<<"U "<<n<<" "<<tag<<" "<<u->owner<<" "<<int(u->unit_type->id)<<" "<<u->position.x<<" "<<u->position.y<<" "<<int(u->order_type->id)<<" "<<int(u->order_state)<<" "<<int(u->secondary_order_type->id)<<" "<<u->remaining_build_time<<" "<<s.current_minerals[u->owner]<<"\n";
            }
            history[tag]={n,int(u->owner),int(u->unit_type->id),u->hp.raw_value,int(u->order_type->id),u->position.x,u->position.y};
        };
        for(auto*u:ptr(s.visible_units))remember(u);
        for(auto*u:ptr(s.hidden_units))remember(u);
        while(at<commands.size()&&commands[at].first<=n) {
            auto a=p.actions.data()+commands[at++].second;
            int op=a[1];
            if((op>=9&&op<=10)||(op>=99&&op<=100)){
                for(int i=0;i<a[2];i++){
                    int sz=op>=99?4:2;
                    const auto* k=a+3+sz*i;
                    unsigned id=sz==4?native_replay::u32(k):(k[0]|(k[1]<<8));
                    auto *u=sz==4?g.replay_tag159(id):g.get_unit(bwgame::classic_unit_id((uint16_t)id));
                    if(!u){
                        ++missing;
                        auto h=history[id];
                        meta<<"M "<<n<<" "<<id<<" "<<h.last<<" "<<h.owner<<" "<<h.type<<" "<<h.hp<<" "<<h.order<<" "<<h.x<<" "<<h.y<<"\n";
                    }
                    ++refs;
                    meta<<"S "<<n<<" "<<int(a[0])<<" "<<id<<" "<<(u?u->owner:-1)<<" "<<(u?int(u->unit_type->id):-1)<<"\n";
                }
            }
        }
        step197();
        report();
        uint64_t value=observation197();
        fp.write(reinterpret_cast<char*>(&value),sizeof(value));
        if(n%1000==999||n==stop-1){
            meta<<"F "<<n+1<<" "<<std::hex<<value<<std::dec<<" "<<s.lcg_rand_state<<" "<<at<<" "<<refs<<" "<<missing;
            for(int j=0;j<8;++j)if(p.controllers[j]==2||p.controllers[j]==1)meta<<" "<<j<<"="<<s.current_minerals[j]<<"/"<<s.current_gas[j];
            meta<<"\n";meta.flush();fp.flush();
        }
    }
    std::cerr<<"RESULT "<<stop<<" frames "<<at<<" commands "<<refs<<" selections "<<missing<<" missing\n";
    if(extended.is_open()){extended.close();check(bool(extended),"Extended trace write");}
    check(fp.good()&&meta.good(),"trace write");close_game();
 }catch(const std::exception& ex){std::cerr<<"FAILED at "<<failure_frame<<" "<<ex.what()<<"\n";return 1;}
}
