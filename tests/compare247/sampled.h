// Include in the host-only trace driver inside main(), after replay_slot.
// The paired recorder uses little-endian values and indexes on the wire.
std::ifstream sampleTimes;
std::ofstream sampleOut;
int captureAt=-1;
if(const char* schedule=std::getenv("SD_SAMPLE_TIMES")){
    sampleTimes.open(schedule);
    sampleOut.open(out+".raw",std::ios::binary);
    check(bool(sampleTimes >> captureAt) && sampleOut.good(),"Empty capture schedule");
}
auto capture=[&](){
    if(captureAt!=s.current_frame)return;
    auto v32=[&](int32_t value){sampleOut.write((const char*)&value,4);};
    auto v16=[&](uint16_t value){sampleOut.write((const char*)&value,2);};
    v32(captureAt);
    v32(8);
    for(int i=0;i<8;++i){
        sampleOut.put(char(i));
        v32(s.current_minerals[i]);v32(s.current_gas[i]);
        v32(s.total_minerals_gathered[i]);v32(s.total_gas_gathered[i]);
        for(int j=0;j<3;++j){
            v32(s.supply_available[i][j].raw_value);
            v32(s.supply_used[i][j].raw_value);
            v32(g.max_supply95(i,j).raw_value);
        }
    }
    v32(s.lcg_rand_state);v32(s.total_random_counts);v32(0);
    for(int i=0;i<256;++i)v32(s.random_counts[i]);
    auto list=[&](auto& q){
        int n=0;
        for(auto* u:ptr(q)){(void)u;++n;}
        v32(n);
        for(auto* u:ptr(q))v16(replay_slot(u->index));
    };
    list(s.visible_units);list(s.hidden_units);
    check(bool(sampleOut),"Capture write failed");
    int next=-1;
    if(sampleTimes>>next)check(next>captureAt,"Capture times out of order");
    captureAt=next;
};
