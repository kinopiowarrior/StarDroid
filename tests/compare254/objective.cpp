// Destructive host test in an isolated mission world. Run once per area query.
#define main batch_main
#include "play.cpp"
#undef main
int main(int argc,char** argv)try {
    check(argc==3,"objective DATA INDEXED");
    std::string data=argv[1];
    open_archive(0,data+"/StarDat.mpq");
    open_archive(1,data+"/BrooDat.mpq");
    open_archive(2,data+"/patch_rt.mpq");
    open_archive(3,data+"/StarCraft.mpq");
    openbw_init_campaign(640,480,8);
    auto& g=*g_campaign;
    g.set_volume(0);
    for(int f=0;f<72;++f)native_step();
    unit_t* item=nullptr;
    for(auto* u:ptr(g.st.player_units[0]))
        if(g.unit_is(u,UnitTypes::Powerup_Psi_Emitter))item=u;
    check(item && item->ctf_carrier105 && g.us_hidden(item),"mission pickup");
    auto* worker=item->ctf_carrier105;
    const auto where=worker->position;
    int count=0;
    for(auto* target:g.damage_targets254(g.square_at(where,160),std::atoi(argv[2])!=0)) {
        check(target!=item,"newly dropped item included in hit list");
        if(target==worker) {
            check(g.unit_finder_search_index==0,"live spatial iterator");
            g.kill_unit(worker);
            ++count;
        }
    }
    check(count==1 && !g.us_hidden(item) && !item->ctf_carrier105 && !worker->worker.powerup,"release");
    bool visible=false;
    for(auto* target:g.find_units(g.square_at(item->position,80)))if(target==item)visible=true;
    check(visible,"objective missing from spatial lookup");
    std::cout<<"PASS carried objective released exactly once, indexed="<<argv[2]<<std::endl;
    close_game();
    return 0;
}catch(const std::exception& e){std::cerr<<"ERROR "<<e.what()<<"\n";return 1;}
