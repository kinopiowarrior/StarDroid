#pragma once
// Sparse history in recorded-game time. A seek is a binary search per player.
// One entry per player per frame containing counted commands, independent of speed controls.
namespace native_replay {
class Apm198 {
    struct Point { int frame; float counter; };
    std::array<std::vector<Point>,8> points;
    int milliseconds=42;
    bool ready=false;

public:
    void clear(){for(auto& player:points)std::vector<Point>().swap(player);ready=false;}
    void prepare(const Parsed& p) {
        if(ready)return;
        constexpr int speeds[]={167,111,83,67,56,48,42};
        milliseconds=speeds[std::min<unsigned>(p.header[58],6)];
        std::array<int,256> slots;slots.fill(-1);
        for(int i=0;i<8;++i) {
            unsigned id=u32(p.header.data()+165+36*i);
            if(id<slots.size() && (p.controllers[i]==bwgame::player_t::controller_occupied
                || p.controllers[i]==bwgame::player_t::controller_computer_game)) slots[id]=i;
        }
        int frame=0;
        const auto& input=p.recorded_actions198.empty()?p.actions:p.recorded_actions198;
        walk_validated_actions197(p,input,[&](size_t at){frame=int(u32(input.data()+at));},
            [&](size_t at,size_t){
                if(!action_rate198::counted(input[at+1]) || slots[input[at]]<0)return;
                auto& row=points[slots[input[at]]];
                if(row.empty() || row.back().frame!=frame) {
                    float previous=row.empty()?0.f:float(row.back().counter*action_rate198::decay(frame-row.back().frame,milliseconds));
                    row.push_back({frame,previous});
                }
                row.back().counter+=1;
            });
        ready=true;
    }
    int value(int owner,int current) const {
        if(owner<0 || owner>=8 || current<=0)return 0;
        auto& row=points[owner];
        auto end=std::lower_bound(row.begin(),row.end(),current,
            [](const Point& point,int frame){return point.frame<frame;});
        if(end==row.begin())return 0;
        const auto& latest=*std::prev(end);
        return action_rate198::apm(latest.counter*action_rate198::decay(current-latest.frame,milliseconds),current,milliseconds);
    }
};
static Apm198 replay_apm198;
}
