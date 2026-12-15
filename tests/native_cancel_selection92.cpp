// Construction commands, exact returned-Drone selection and local-view boundaries.
#define main triggers92_unused_main
#include "native_ums_triggers89.cpp"
#undef main

static void ticks92(int n){while(n--)native_step();}
static void select92(unit_t* u){g_ui->current_selection_clear();g_ui->current_selection_add(u);g_ui->on_selection(false);g_ui->refresh_card();}
static void flush92(int owner=0){auto out=std::move(g_ui->outgoing);g_ui->outgoing.clear();check(!out.empty(),"No construction command emitted");g_ui->apply_commands(owner,out.data(),out.size());g_ui->refresh_card();}
static std::vector<unit_t*> units92(U type,int owner){std::vector<unit_t*> r;for(auto* u:ptr(g_ui->st.player_units[owner]))if(g_ui->unit_is(u,type)&&!g_ui->unit_dying(u))r.push_back(u);return r;}
static xy site92(unit_t* worker,U type){
    auto* t=g_ui->get_unit_type(type);xy best{};int score=1000000;
    for(int y=3;y<int(g_ui->game_st.map_tile_height)-5;y++)for(int x=3;x<int(g_ui->game_st.map_tile_width)-5;x++){
        xy p=xy(x*32,y*32)+t->placement_size/2;int d=g_ui->xy_length(p-worker->position);
        if(d>96&&d<score&&g_ui->can_place_building(worker,worker->owner,t,p,true,true)){best=p;score=d;}
    }
    check(score<1000000,"No legal construction test site");return best;
}
static unit_t* construct92(U type){
    auto* worker=make(U::Zerg_Drone,0,home()+xy(150,100));xy pos;
    if(type==U::Zerg_Extractor){
        auto geysers=units92(U::Resource_Vespene_Geyser,11);check(!geysers.empty(),"Fixture has no geyser");
        auto* gas=*std::min_element(geysers.begin(),geysers.end(),[&](unit_t* a,unit_t* b){return g_ui->xy_length(a->position-worker->position)<g_ui->xy_length(b->position-worker->position);});pos=gas->position;
        openbw_debug_warp(g_ui->get_unit_id(worker).raw_value,pos.x,pos.y-96);
    }else pos=site92(worker,type);
    select92(worker);auto* t=g_ui->get_unit_type(type);xy tile=(pos-t->placement_size/2)/32;
    g_ui->sync_selection();g_ui->cmd_build(Orders::DroneStartBuild,t,tile.x,tile.y);flush92();
    for(int frame=0;frame<1600;++frame){native_step();for(auto* u:units92(type,0))if(!g_ui->u_completed(u)&&g_ui->xy_length(u->position-pos)<32){select92(u);return u;}}
    throw std::runtime_error("Real Drone construction did not start");
}
static void reset92(){setup();g_ui->st.current_minerals[0]=g_ui->st.current_gas[0]=100000;}
static void cancel92(int route){
    if(route==0){check(g_ui->run_command(27),"Escape did not dispatch Cancel");flush92();}
    else if(route==1){
        int index=-1;for(int n=0;n<int(g_ui->card.size());++n)if(g_ui->card[n].act==play_ui::C_CANCEL)index=n;
        check(index>=0,"Constructing building lacks Cancel button");native_window::event_t e{};e.type=native_window::event_t::type_command_button;e.command_index=index;e.command_token=g_ui->command_token(g_ui->card[index]);
        check(g_ui->handle_game_input(e),"Android command-button event was not handled");flush92();
    }else{g_ui->cancel_queue_slot(0);flush92();}
}
static unit_t* returned92(const std::vector<unit_t*>& before,bwgame::unit_id buildingId,U type){
    if(type!=U::Zerg_Extractor){auto* u=g_ui->get_unit(buildingId);check(u&&g_ui->unit_is(u,U::Zerg_Drone),"Ordinary canceled building failed to restore same Drone");return u;}
    unit_t* result=nullptr;for(auto* u:units92(U::Zerg_Drone,0))if(std::find(before.begin(),before.end(),u)==before.end()){check(!result,"Extractor cancellation created more than one Drone");result=u;}
    check(result!=nullptr,"Extractor cancellation did not create a returned Drone");check(!(g_ui->get_unit_id(result)==buildingId),"Extractor unexpectedly reused geyser identity");return result;
}
static void construction92(){
    for(U type:{U::Zerg_Hatchery,U::Zerg_Extractor})for(int route=0;route<3;++route){
        reset92();auto* building=construct92(type);auto oldId=g_ui->get_unit_id(building);
        auto* decoy=make(U::Zerg_Drone,0,building->position+xy(96,32));auto decoyId=g_ui->get_unit_id(decoy);
        g_ui->groups[2]={oldId,decoyId};auto before=units92(U::Zerg_Drone,0);select92(building);
        if(route==2){auto save=save_game();restore_game(save);building=g_ui->get_unit(oldId);decoy=g_ui->get_unit(decoyId);before=units92(U::Zerg_Drone,0);}
        int minerals=g_ui->st.current_minerals[0],cost=g_ui->get_unit_type(type)->mineral_cost;
        cancel92(route);auto* drone=returned92(before,oldId,type);auto droneId=g_ui->get_unit_id(drone);
        check(g_ui->current_selection.size()==1&&g_ui->current_selection[0]==droneId,"Cancel did not automatically select exact returned Drone");
        check(g_ui->groups[2].size()==2&&g_ui->groups[2][0]==droneId&&g_ui->groups[2][1]==decoyId,"Cancel lost or changed unrelated control-group members");
        check(g_ui->st.current_minerals[0]==minerals+cost*3/4,"Cancellation refund changed");
        ticks92(48);check(g_ui->current_selection.size()==1&&g_ui->current_selection[0]==droneId,"Returned Drone selection was pruned after cancellation");
        g_ui->refresh_card();bool move=false,cancel=false;for(auto& c:g_ui->card){move|=c.act==play_ui::C_MOVE;cancel|=c.act==play_ui::C_CANCEL;}
        check(move&&!cancel,"Returned Drone has stale construction command card");
        xy target=drone->position+xy(64,0);g_ui->sync_selection();g_ui->cmd_order(Orders::Move,target,nullptr,false);flush92();
        check(drone->order_type->id==Orders::Move,"Returned Drone could not receive next move command");
        std::cout<<"PASS construction type="<<int(type)<<" cancel route="<<route<<": exact automatic selection, control group, refund and next command"<<(route==2?" after save/restore":"")<<"\n";
    }
}
static void boundaries92(){
    for(int mode=0;mode<4;++mode){
        reset92();auto* building=construct92(U::Zerg_Extractor);auto oldId=g_ui->get_unit_id(building);auto* other=make(U::Zerg_Drone,0,building->position+xy(96,32));auto otherId=g_ui->get_unit_id(other);
        g_ui->groups[3]={oldId,otherId};auto before=units92(U::Zerg_Drone,0);
        if(mode==0)select92(other); // unselected cancellation cannot steal focus
        else select92(building);
        if(mode==1)g_ui->my_player=1; // remote player's cancellation
        if(mode==2)g_ui->spectator=true;
        auto selection=g_ui->current_selection;
        if(mode==3){g_ui->kill_unit(building);check(g_ui->current_selection==selection&&g_ui->groups[3][0]==oldId,"Ordinary destruction invoked cancellation selection replacement");}
        else{
            g_ui->action_select(0,building);check(g_ui->action_cancel_building_unit(0),"Simulation cancel failed");auto* drone=returned92(before,oldId,U::Zerg_Extractor);
            check(g_ui->current_selection==selection,"Remote/unselected/spectator cancellation stole local selection");
            check(g_ui->groups[3][1]==otherId,"Cancellation changed unrelated group member");
            check(g_ui->groups[3][0]==(mode==0?g_ui->get_unit_id(drone):oldId),"Local ownership guard changed remote/spectator control groups");
        }
        std::cout<<"PASS cancellation view boundary "<<mode<<"\n";
    }
    // Keep existing mixed-selection members; replacement is in-place, never clear+select.
    reset92();auto* building=construct92(U::Zerg_Extractor);auto* other=make(U::Zerg_Drone,0,building->position+xy(96,32));auto before=units92(U::Zerg_Drone,0);auto oldId=g_ui->get_unit_id(building),otherId=g_ui->get_unit_id(other);
    g_ui->current_selection={oldId,otherId};g_ui->action_select(0,building);check(g_ui->action_cancel_morph(0),"Cancel-morph command failed");auto* drone=returned92(before,oldId,U::Zerg_Extractor);
    check(g_ui->current_selection.size()==2&&g_ui->current_selection[0]==g_ui->get_unit_id(drone)&&g_ui->current_selection[1]==otherId,"Cancellation replaced mixed selection instead of exact member");
    std::cout<<"PASS mixed selection preserves unrelated Drone and exact member position\n";
    reset92();auto* hatchery=units92(U::Zerg_Hatchery,0).front();auto hatcheryId=g_ui->get_unit_id(hatchery);
    make(U::Zerg_Spawning_Pool,0,hatchery->position+xy(200,200));select92(hatchery);
    g_ui->sync_selection();g_ui->cmd_type(53,U::Zerg_Lair);flush92();
    for(int n=0;n<32&&!g_ui->unit_is_morphing_building(hatchery);++n)native_step();
    check(g_ui->unit_is_morphing_building(hatchery),"Real Lair morph did not start");
    select92(hatchery);auto dronesBefore=units92(U::Zerg_Drone,0).size();g_ui->cancel_queue_slot(0);flush92();
    check(g_ui->unit_is(hatchery,U::Zerg_Hatchery)&&g_ui->u_completed(hatchery)&&!g_ui->unit_is_morphing_building(hatchery),"Canceling Lair did not restore completed Hatchery");
    check(g_ui->current_selection.size()==1&&g_ui->current_selection[0]==hatcheryId&&units92(U::Zerg_Drone,0).size()==dronesBefore,"Building morph cancellation selected or created a Drone");
    std::cout<<"PASS Lair morph progress-chip cancel retains completed Hatchery and selection\n";
}
int main(int argc,char**argv){try{check(argc==2,"Usage: native_cancel_selection92 CORE_MPQS");std::string data=argv[1];open_archive(0,data+"/StarDat.mpq");open_archive(1,data+"/BrooDat.mpq");open_archive(2,data+"/patch_rt.mpq");construction92();boundaries92();close_game();std::cout<<"PASS "<<checks<<" cancellation-selection92 checks\n";return 0;}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
