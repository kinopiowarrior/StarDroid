// Run live scenario actions and replay round trips using the production engine.
#include "../native/runtime.cpp"
#include <iostream>
#include <tuple>
using namespace bwgame;
static void require(bool b, const char* s) { if(!b) throw std::runtime_error(s); }
using Order = std::tuple<int,int,int,int,int>;
static std::vector<Order> orders() {
    std::vector<Order> out;
    for (int p=0;p<12;++p) for (auto* u:ptr(g_ui->st.player_units[p]))
        out.emplace_back(p,int(u->unit_type->id),u->index,int(u->order_type->id),u->order_state);
    return out;
}
static int event(int owner,int action) {
    g_campaign->events.clear(); trigger::action a{};
    a.type=action; a.location=2; a.string_index=7; a.sound_index=10;
    a.extra_n=0; a.time_n=42; a.group2_n=300; a.num_n=8;
    return g_campaign->on_scenario_action(owner,a);
}
static std::vector<uint8_t> classic(const native_replay::Parsed& p) {
    std::vector<uint8_t> out;
    auto word=[&](uint32_t n){for(int shift=0;shift<32;shift+=8)out.push_back(n>>shift);};
    auto block=[&](const uint8_t* b,size_t n) {
        data_loading::crc32_t crc;word(crc(b,n));word((n+8191)/8192);
        for(size_t at=0;at<n;at+=8192){size_t count=std::min(size_t(8192),n-at);word(count);out.insert(out.end(),b+at,b+at+count);}
    };
    auto num=[&](uint32_t n){uint8_t b[]={uint8_t(n),uint8_t(n>>8),uint8_t(n>>16),uint8_t(n>>24)};block(b,4);};
    num(0x53526572);block(p.header.data(),p.header.size());num(p.actions.size());block(p.actions.data(),p.actions.size());
    num(p.map.size());block(p.map.data(),p.map.size());return out;
}
int main(int argc,char** argv) {
    try {
        require(argc==4,"Expected core data directory and both generated scenario maps");
        std::string core=argv[1]; open_archive(0,core+"/StarDat.mpq");open_archive(1,core+"/BrooDat.mpq");open_archive(2,core+"/patch_rt.mpq");open_archive(3,argv[2]);
        int races[8]={1,2,1,1,1,1,0,2}, slots[8]={1,1,0,0,0,0,2,0};
        configured_init(640,480,0,races,slots,0,true,false,true,nullptr,false,false,true);
        require(g_campaign&&g_campaign->network_scenario&&g_campaign->use_map_settings,"Two-human UMS session setup failed");
        const auto initial=g_ui->st.alliances; const auto shared=g_ui->st.shared_vision; const auto placement=orders();
        require(g_ui->st.alliances[0][1] && (shared[0] & (1u<<1)) && !placement.empty(),"Fixture lacks an allied shared-vision force and initial units");
        for(int i=0;i<128;++i) {if(i%4==0)net_apply_all({});net_step();}
        require(g_campaign->deaths[0][227]==10,"Force-owned UMS trigger did not run live");
        auto bytes=native_replay::save(); require(!bytes.empty(),"Did not record UMS");
        for(int type:{7,8,9,10,29}) {
            event(1,type);require(g_campaign->events.empty(),"Other player's live event leaked");
            int wait=event(0,type);require(!g_campaign->events.empty(),"Local presentation event missing");
            if(type==7)require(wait==342,"Wrong UMS transmission wait");
        }
        event(0,5);require(!g_campaign->units_paused,"Multiplayer Pause Game affected simulation");
        std::cout<<"PASS live 2-human UMS viewer filtering: transmission wait, Play WAV, text, center, talking portrait; multiplayer pause\n";
        native_replay::open(bytes.data(),bytes.size());
        require(g_campaign->use_map_settings&&g_campaign->network_scenario,"Replay lost UMS/MP setup");
        require(g_ui->st.alliances==initial && g_ui->st.shared_vision==shared,"Replay changed opening force alliances/shared vision");
        require(orders()==placement,"Replay changed opening unit instances/orders");
        for(int i=0;i<128;++i)native_replay::step();
        require(g_campaign->deaths[0][227]==10,"Force-owned UMS trigger did not run in playback");
        std::cout<<"PASS replay opening force alliances, shared vision, exact per-slot unit order list ("<<placement.size()<<" units), and force-owned trigger replay\n";
        native_replay::set_view(-1);
        for (int type : {7, 8, 9, 10, 29}) {
            int delay = event(0, type);
            require(g_campaign->events.empty(), "Observer received private trigger presentation");
            if (type == 7) require(delay == 342, "Observer changed the transmission wait");
        }
        native_replay::set_view(1);
        event(0, 9); require(g_campaign->events.empty(), "Old replay viewer leaked");
        event(1, 8); require(g_campaign->events.empty(), "Replay queued standalone Play WAV");
        for (int type : {7, 9, 29}) {
            event(1, type); require(!g_campaign->events.empty(), "Followed player lost their presentation");
        }
        std::cout << "PASS observer and followed-player replay presentation, WAV and transmission wait\n";
        native_replay::seek(0); while(native_replay::seeking)native_replay::pump_seek();
        require(g_campaign->events.empty(),"Seek produced old presentation");
        close_game();open_archive(3,argv[3]);slots[1]=0;
        configured_init(640,480,0,races,slots,0,true,false,false,nullptr,false,false,true);
        bool scroll=false,pause=false,live_text=false;
        for(int i=0;i<1000&&!g_ui->outcome;++i) {
            native_step();
            scroll|=g_campaign->scenario_center_active111 && g_ui->st.trigger_waiting[0];
            pause|=g_campaign->units_paused && !g_campaign->scenario_center_pending111;
            live_text|=g_campaign->events.find("9\t7\t")!=a_string::npos;
        }
        require(scroll&&pause&&live_text&&g_ui->outcome==1,"Single player failed center/wait/pause/text/victory sequence");
        auto victory=native_replay::save();native_replay::open(victory.data(),victory.size());
        for(int i=0;i<native_replay::playing.frames;++i) {native_replay::step();require(!g_ui->outcome,"Victory popup interrupted replay");}
        require(g_ui->st.players[0].victory_state>0,"Replay did not execute authored victory");
        std::cout<<"PASS authored single-player camera wait, game pause, wait/resume, display text and victory; playback suppresses live outcome popup\n";
        close_game();open_archive(3,"app/src/main/assets/native/weave.scx");
        int mr[8]={1,2}, ms[8]={1,1};configured_init(640,480,0,mr,ms,0,true,false,true);
        net_apply_all({});net_step();auto melee=native_replay::save();
        auto parsed=native_replay::parse(melee.data(),melee.size());
        require(parsed.header[141] == 2, "New melee recording does not declare its full starting base");
        for (int mode : {0, 1, 2}) {
            parsed.header[141] = mode;
            auto replay = classic(parsed);
            native_replay::open(replay.data(), replay.size());
            int depots = 0, probes = 0, scvs = 0;
            for (int owner = 0; owner < 2; ++owner) {
                for (auto* unit : ptr(g_ui->st.player_units[owner])) {
                    auto id = unit->unit_type->id;
                    if (id == UnitTypes::Terran_Command_Center || id == UnitTypes::Protoss_Nexus) ++depots;
                    if (id == UnitTypes::Terran_SCV) ++scvs;
                    if (id == UnitTypes::Protoss_Probe) ++probes;
                }
            }
            require(depots == (mode == 2 ? 2 : 0), "Wrong starting depot count");
            require(scvs == (mode == 0 ? 0 : 4) && scvs == probes, "Wrong starting worker count");
        }
        const uint8_t saved_race = parsed.header[161 + 9];
        parsed.header[161 + 9] = uint8_t(race_t::zerg);
        for (int mode : {0, 1, 2}) {
            parsed.header[141] = mode;
            auto replay = classic(parsed);
            native_replay::open(replay.data(), replay.size());
            int drones = 0, overlords = 0, hatcheries = 0;
            for (auto* unit : ptr(g_ui->st.player_units[0])) {
                auto id = unit->unit_type->id;
                if (id == UnitTypes::Zerg_Drone) ++drones;
                if (id == UnitTypes::Zerg_Overlord) ++overlords;
                if (id == UnitTypes::Zerg_Hatchery) ++hatcheries;
            }
            require(drones == (mode == 0 ? 0 : 4), "Wrong Zerg starting workers");
            require(overlords == (mode == 2 ? 1 : 0) && overlords == hatcheries, "Wrong Zerg starting base");
        }
        parsed.header[161 + 9] = saved_race;
        // Build the old writer's full-base header and its retained app trailer.
        parsed.header[141] = 0;
        auto legacy = classic(parsed);
        const size_t trailer = legacy.size();
        legacy.insert(legacy.end(), melee.begin() + parsed.classicSize, melee.end());
        legacy[trailer + 8] = 194;
        const uint64_t checksum = native_save::hash_bytes(legacy.data(), legacy.size() - 8);
        for (size_t i = 0; i < 8; ++i) legacy[legacy.size() - 8 + i] = uint8_t(checksum >> (8 * i));
        native_replay::open(legacy.data(), legacy.size());
        require(orders().size() >= 10, "Old StarDroid replay lost its starting base");
        std::cout << "PASS external no-start, workers-only and full-base modes, and old StarDroid base start\n";
        close_game();
    } catch(const std::exception& e) { std::cerr<<"FAIL "<<e.what()<<'\n';return 1; }
}
