// Replay in which an SCV reaches a canceled site while a geyser is retained.
// Assert the actual type, owner, table bounds and persistence at the transient tick.
#define main old81
#include "native_replay81.cpp"
#undef main
static uint64_t fingerprint250() {
    auto& g=*g_ui;
    auto h=sync_hash();
    auto mix=[&](uint64_t n){h=(h^n)*1099511628211ull;};
    mix(g.st.current_frame);mix(g.st.lcg_rand_state);mix(retail_lan200::units(g.st));
    for(auto* u:ptr(g.st.visible_units)) {
        mix(u->index);mix(int(u->unit_type->id));mix(u->owner);mix(u->hp.raw_value);
        mix(u->position.x);mix(u->position.y);mix(int(u->order_type->id));mix(u->order_state);
    }
    return h;
}
static void check_marker250(bool expected){
    auto& g=*g_ui;
    const auto* marker=&g.game_st.canceled_site247;
    check(marker->id==UnitTypes::None,"Site represents an actual unit");
    check(g.game_st.unit_types.vec.size()==228,"DAT table grew");
    const auto* unused=g.get_unit_type(UnitTypes::Unused_Protoss1);
    check(unused!=marker && int(unused->id)==158,"Normal type overwritten");
    int found=0,geysers=0;
    unit_t* worker=nullptr;
    for(auto* u:ptr(g.st.visible_units)){
        if(u->unit_type->id==UnitTypes::Terran_SCV && g.u_completed(u))worker=u;
        if(u->position==xy(3616,2688) && u->unit_type->id==UnitTypes::Resource_Vespene_Geyser)++geysers;
        if(u->unit_type==marker){
            ++found;
            check(u->position==xy(3616,2688) && u->owner==3,"Wrong canceled site");
            check(g.get_unit_strength(u,true)==0 && g.get_unit_strength(u,false)==0,"Marker acquired strength");
            check(g.unit_dying(u),"Marker must be removed");
        }else check(unsigned(u->unit_type->id)<228,"Unknown live type");
    }
    check(worker && !g.unit_can_build(worker,marker),"Trainable marker");
    check(g.st.unit_counts[3][UnitTypes::Unused_Protoss1]==0,"Marker counted toward 158");
    check(geysers==1 && found==int(expected),"Unexpected site lifetime");
}
int main(int argc,char**argv){
 try{
    check(argc==3,"Expected data directory and Fighting Spirit replay r3f5d3ad4a");
    std::string d=argv[1];
    open_archive(0,d+"/StarDat.mpq");open_archive(1,d+"/BrooDat.mpq");open_archive(2,d+"/patch_rt.mpq");
    std::ifstream in(argv[2],std::ios::binary);
    std::vector<uint8_t> bytes{std::istreambuf_iterator<char>(in),{}};
    native_replay::open(bytes.data(),bytes.size());
    check(native_replay::playing.tournament247,"Expected expanded replay");
    while(g_ui->st.current_frame<6003)native_replay::advance();
    check_marker250(false);
    native_replay::advance();
    check_marker250(true);
    const auto during=fingerprint250();
    // Force a checkpoint on this exact frame even when a nearby one exists.
    native_replay::checkpoints.clear();
    native_replay::remember_checkpoint();
    check(native_replay::checkpoints.size()==1 && native_replay::checkpoints.back().frame==6004,"Missing checkpoint");
    std::vector<uint64_t> after;
    for(int i=0;i<180;++i){
        native_replay::advance();if(!i)check_marker250(false);
        after.push_back(fingerprint250());
    }
    native_replay::seek(6004);
    for(int n=0;native_replay::seeking&&n<100;++n)native_replay::pump_seek();
    check(g_ui->st.current_frame==6004 && fingerprint250()==during,"Restore changed marker frame");
    check_marker250(true);
    for(auto h:after){
        native_replay::advance();
        check(h==fingerprint250(),"Continuation diverged");
    }
    close_game();
    std::cout<<"PASS "<<checks<<" checks, marker 6004 and 180 frames after seek\n";
 }catch(const std::exception& ex){std::cerr<<"FAIL "<<ex.what()<<"\n";return 1;}
}
