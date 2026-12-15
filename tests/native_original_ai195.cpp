// Original AI field selection, legacy behavior, and Comsat order identity.
#define main hard_ai193_fixture_main
#include "native_hard_ai193.cpp"
#undef main

static void worker_assignments(const std::string& map) {
    setup(map,1);
    auto& ai = *g_campaign;
    ai.melee_ai_level = 3;
    ai.towns[1].center = {160,640};
    auto* worker = add(U::Terran_SCV,1,{160,640});
    auto mineral = [&](int x) {
        auto* m = add(U::Resource_Mineral_Field,11,{x,640});
        ai.set_unit_resources(m,1500);
        ai.st.tiles[ai.tile_index(m->position)].explored &= ~2;
        return m;
    };
    auto* left = mineral(32);
    auto selected = [&] {
        ai.set_unit_order(worker,ai.get_order_type(O::PlayerGuard));
        worker->order_target = {};
        worker->worker.gather_target = nullptr;
        worker->worker.target_resource_unit = nullptr;
        ai.ai_mine(1);
        return worker->order_target.unit;
    };
    require(selected()==left,"Open left-edge resource was skipped");
    const auto tiles=ai.st.tiles;
    for (xy offset : {xy(1,-2),xy(2,-2),xy(0,-1),xy(2,-1),xy(0,1),xy(1,1),xy(2,1),xy(0,-2)})
        ai.st.tiles[ai.tile_index({offset.x*32,640+offset.y*32})].flags |= tile_t::flag_occupied;
    require(!selected(),"Enclosed edge resource was selected");
    ai.st.tiles = tiles;
    auto* right = mineral(416);
    auto& explored = ai.st.tiles[ai.tile_index(left->position)].explored;
    explored |= 2;
    require(selected()==right,"Unexplored field displaced an available one");
    explored &= ~2;
    left->building.resource.is_being_gathered = true;
    require(selected()==right,"Busy field displaced an available one");
    left->building.resource.is_being_gathered = false;
    auto* peer = add(U::Terran_SCV,1,{192,680});
    ai.issue_order(peer,false,ai.get_order_type(O::MoveToMinerals),{left->position,left});
    require(selected()==right,"Claimed field displaced an available one");
    ai.set_unit_resources(right,0);
    require(selected()==left,"Second worker stayed idle with one claimed field");
    left->building.resource.is_being_gathered=true;
    require(selected()==left,"Second worker stayed idle with one busy field");
    explored |= 2;
    require(!selected(),"Queue fallback selected an unexplored field");
    explored &= ~2;
    left->building.resource.is_being_gathered=false;
    ai.set_unit_resources(left,0);
    require(!selected(),"Depleted field chosen");
    auto* distant = mineral(560);
    require(selected()==distant,"Small town failed to use its 512-pixel search");
    for (int i=0;i<10;++i) {
        auto* additional = add(U::Terran_SCV,1,{160+32*(i%4),768+32*(i/4)});
        ai.set_unit_order(additional,ai.get_order_type(O::Move),xy{900,900});
    }
    require(selected()==distant,"A town with exactly 12 workers lost its 512-pixel search");
    auto* thirteenth = add(U::Terran_SCV,1,{160,900});
    ai.set_unit_order(thirteenth,ai.get_order_type(O::Move),xy{900,900});
    require(!selected(),"A town with 13 workers exceeded its 256-pixel search");
    auto* near_limit = mineral(512);
    require(selected()==near_limit,"Unclaimed field at 352 pixels was missed by the nearby search");
    near_limit->building.resource.is_being_gathered=true;
    require(selected()==near_limit,"Busy field at 352 pixels was unavailable to a large town");
    ai.set_unit_resources(near_limit,0);
    auto* too_far = mineral(640);
    too_far->building.resource.is_being_gathered=true;
    require(!selected(),"Busy field at 480 pixels escaped the queue search radius");
    ai.set_unit_resources(too_far,0);
    std::cout<<"PASS 12 workers prefer within 512px, 13 within 256px; queue accepts 352px and rejects 480px\n";
    ai.st.game->updated_rules195 = false;
    require(selected()==distant,"Older recording lost its original mining assignment");
    std::cout<<"PASS original and legacy mining, enclosure, exploration, claims, alternate fields and search radii\n";
}

static void two_workers_share_last_patch(const std::string& map) {
    setup(map,1);
    auto& ai=*g_campaign;
    ai.melee_ai_level=3;
    ai.towns[1].center={640,640};
    add(U::Terran_Command_Center,1,{640,640});
    std::array<unit_t*,2> workers{add(U::Terran_SCV,1,{720,656}),add(U::Terran_SCV,1,{720,608})};
    auto* patch=add(U::Resource_Mineral_Field,11,{832,640});
    ai.set_unit_resources(patch,1500);
    ai.st.tiles[ai.tile_index(patch->position)].explored &= ~2;
    ai.ai_mine(1);
    require(workers[0]->order_target.unit==patch && workers[1]->order_target.unit==patch,
            "Both workers should start gathering from the only field");
    std::array<int,2> deposits{};
    for(int tick=0;tick<1500 && (!deposits[0]||!deposits[1]);++tick) {
        const std::array<int,2> carried{workers[0]->worker.resources_carried,workers[1]->worker.resources_carried};
        const auto before=ai.st.current_minerals[1];
        ai.state_functions::next_frame();
        for(size_t n=0;n<workers.size();++n) {
            if(carried[n] && !workers[n]->worker.resources_carried && ai.st.current_minerals[1]>before)
                deposits[n]+=carried[n];
        }
    }
    require(deposits[0] && deposits[1],"A worker failed to return ore from the shared field");
    std::cout<<"PASS two workers on the last field deposited "<<deposits[0]<<" and "<<deposits[1]<<" minerals\n";
}

int main(int argc,char** argv) {
    try {
        require(argc==3,"Pass core game data and the generated gameplay113-stopped.scx");
        const std::string root=argv[1], map=argv[2];
        open_archive(0,root+"/StarDat.mpq");open_archive(1,root+"/BrooDat.mpq");
        open_archive(2,root+"/patch_rt.mpq");
        worker_assignments(map);
        two_workers_share_last_patch(map);
        detection(map,1,U::Terran_Comsat_Station);
        bool target_retained=false;
        for (auto* unit:ptr(g_ui->st.player_units[1])) {
            if (unit->order_type->id==O::CastScannerSweep)
                target_retained = unit->order_target.unit && unit->order_target.pos==unit->order_target.unit->position;
        }
        require(target_retained,"Comsat lost the attacker or its last position");
        std::cout<<"PASS Comsat retains target and scan destination\n";
        close_game();
    } catch (const std::exception& ex) {
        std::cerr<<ex.what()<<'\n';
        return 1;
    }
}
