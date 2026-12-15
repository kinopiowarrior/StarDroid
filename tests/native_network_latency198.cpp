// Network exchanges group whole four-frame engine turns. The recording owns the actual command frames.
#define main legacy_replay_main198
#include "native_replay81.cpp"
#undef main

static void replay_preset198(int frames) {
    int races[8]={1,2}, controllers[8]={1,1};
    configured_init(640,480,0,races,controllers,0,true,false,true);
    auto* worker=unit(workerTypes[1]);check(worker,"Missing starting worker");
    const auto start=worker->position;
    const auto id=g_ui->get_unit_id(worker);
    std::vector<uint64_t> trace;
    bool moved=false;
    for(int f=0;f<144;f++){
        if(f%4==0){
            std::array<std::vector<uint8_t>,8> commands{};
            if(f==frames||f==frames*4){
                worker=g_ui->get_unit(id);check(worker,"Missing selected worker");
                classic_select93(g_ui->cmds,worker);
                if(f==frames)classic_order93(g_ui->cmds,Orders::Move,start+xy(96,0));
                else g_ui->cmds.queued(26,false);
                commands[0].assign(g_ui->outgoing.begin(),g_ui->outgoing.end());
                g_ui->outgoing.clear();check(!commands[0].empty(),"Missing player commands");
            }
            net_apply_all(commands);
        }
        net_step();trace.push_back(sim_checksum(g_ui->st));moved|=g_ui->get_unit(id)->position!=start;
    }
    check(moved,"Test order never moved the worker");auto snap=net_save();check(!snap.empty(),"Network boundary save failed");
    auto bytes=native_replay::save();auto replay=native_replay::parse(bytes.data(),bytes.size());
    check(replay.actions.size()>12,"Recording lost turn input");
    native_replay::open(bytes.data(),bytes.size());
    for(int f=0;f<144;f++){native_replay::advance();check(sim_checksum(g_ui->st)==trace[f],"Recorded preset diverged");}
    close_game();std::cout<<"PASS "<<frames<<"-frame exchange: commands, save boundary and 144 replay states\n";
}
int main(int argc,char** argv){
    try{check(argc==2,"Usage: native-network-latency198 DATA");std::string core=argv[1];
        open_archive(0,core+"/StarDat.mpq");open_archive(1,core+"/BrooDat.mpq");open_archive(2,core+"/patch_rt.mpq");
        open_archive(3,"app/src/main/assets/native/weave.scx");
        for(int frames:{4,8,12})replay_preset198(frames);
        return 0;
    }catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<"\n";return 1;}
}
