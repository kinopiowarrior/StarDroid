// Runs the same Land command decoder used by live play and replays.
#include "actions.h"
#include <iostream>
#include <stdexcept>
using namespace bwgame;

static void require(bool result, const char* label) {
    if (!result) throw std::runtime_error(label);
}
static void test_building(data_loading::data_files_loader<>& assets, const char* map, UnitTypes id) {
    game_player game(assets);
    game.load_map_file(map);
    state& st = game.st();
    action_state selected;
    action_functions f(st, selected);
    const auto* type = f.get_unit_type(id);
    const auto* land = f.get_order_type(Orders::BuildingLand);
    auto center = [&](xy tile) { return tile * 32 + type->placement_size / 2; };
    auto reveal = [&]() { for (auto& t : st.tiles) t.explored = t.visible = 0; };
    reveal();
    // Pick a naturally buildable strip clear of map objects.
    xy origin{};
    for (int y=5; !origin.x && y < int(st.game->map_tile_height)-6; ++y) {
        for (int x=6; !origin.x && x < int(st.game->map_tile_width)-22; ++x) {
            bool clear=true;
            for (int i=0; i<18 && clear; ++i)
                clear = f.can_place_building(nullptr,0,type,center({x+i,y}),true,true);
            if (clear) origin={x,y};
        }
    }
    require(origin.x!=0,"could not find free landing strip");
    const xy a=origin+xy(6,0), b=origin+xy(12,0), c=b+xy(1,0);
    unit_t* u=f.create_completed_unit(type,center(origin),0);
    require(u && f.action_select(0,u),"could not select building");
    require(f.action_liftoff(0,u->position),"lift-off refused");
    auto tick = [&]() { game.next_frame(); reveal(); };
    auto wait = [&](auto predicate, const char* message) {
        for (int n=0; n<2200 && !predicate(); ++n) tick();
        require(predicate(),message);
    };
    auto command = [&](xy tile) {
        const uint8_t packet[]={12,uint8_t(Orders::BuildingLand),uint8_t(tile.x),uint8_t(tile.x>>8),
            uint8_t(tile.y),uint8_t(tile.y>>8),uint8_t(id),uint8_t(unsigned(id)>>8)};
        require(f.read_action(0,packet,sizeof packet),"land packet rejected");
    };
    auto pending = [&]() {
        int n=0; for (auto& order:u->order_queue) if (order.order_type==land) ++n;
        return n;
    };
    wait([&]{return u->order_type->id==Orders::LiftingOff;},"lift did not start");
    command(a); command(b); command(a);
    require(pending()<=1,"lift accumulated landing orders");
    wait([&]{return u->order_type==land && u->order_state==1;},"failed to leave lift-off");
    require(u->order_target.pos==center(a),"lift followed an obsolete landing target");
    command(b); command(a); command(b);
    require(u->order_target.pos==center(b) && !pending(),"queued approach target");
    wait([&]{return u->building.is_landing && u->order_state==3 && u->position.y>center(b).y-34;},
        "did not start descent");
    command(b);
    require(u->building.is_landing && !pending(),"same target interrupted descent");
    command({-1,-1});
    require(u->building.is_landing && u->order_target.pos==center(b),"invalid target interrupted descent");
    require(f.can_place_building(u,0,type,center(c),false,false),"own reserved tiles blocked adjacent destination");
    require(!f.can_place_building(nullptr,0,type,center(b),true,true),"another building can claim the reserved site");
    command(c);
    require(!u->building.is_landing && !f.u_grounded_building(u),"old site remained committed");
    require(f.can_place_building(nullptr,0,type,center(b),true,true),"old reservation was not released");
    command(a); command(c);
    require(pending()<=1,"redirect accumulated intermediate sites");
    wait([&]{return f.u_grounded_building(u);},"final landing never completed");
    require(u->position==center(c) && !pending(),"building landed at a superseded site");
    for(int i=0;i<100;++i)tick();
    require(f.u_grounded_building(u) && u->position==center(c),"building subsequently took off");
    std::cout<<"PASS type "<<unsigned(id)<<" latest target during lift, approach and descent\n";
}
int main(int argc,char** argv) {
    try {
        require(argc==3,"usage: landing-orders CORE_MPQ_DIRECTORY MAP");
        data_loading::data_files_loader<> assets;
        for(const char* name:{"patch_rt.mpq","BrooDat.mpq","StarDat.mpq"})
            assets.add_mpq_file(a_string(argv[1])+"/"+name);
        for(auto type:{UnitTypes::Terran_Command_Center,UnitTypes::Terran_Barracks,UnitTypes::Terran_Factory,
                       UnitTypes::Terran_Starport,UnitTypes::Terran_Science_Facility,UnitTypes::Terran_Engineering_Bay,
                       UnitTypes::Zerg_Infested_Command_Center}) test_building(assets,argv[2],type);
    } catch(const std::exception& e){ std::cerr<<e.what()<<"\n"; return 1; }
}
