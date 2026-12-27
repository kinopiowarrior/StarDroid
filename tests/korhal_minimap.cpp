// Host regression for mission 504. Pass a directory with the four original MPQs.
#include "runtime.cpp"
#include <iostream>
using namespace bwgame;
using U=UnitTypes;
static void require504(bool ok,const char*message){if(!ok)throw std::runtime_error(message);}

static void verify_sweeps(){
    auto& g=*g_ui;
    const auto& grp=g.img.minimap_blink225;
    require504(grp.frames.size()==20 && grp.width==128 && grp.height==128,"Expected original minimap animation");
    const auto w=int(g.game_st.map_width),h=int(g.game_st.map_height);
    int checked=0;
    for(auto size:{xy{96,32},xy{32,96},xy{128,128},xy{128,64},xy{64,128},xy{96,96}}){
        const xy pad{(128-size.x)/2,(128-size.y)/2};
        const rect area{pad,pad+size};
        for(int kind:{0,1,2}){
            g.alerts.clear();
            std::array<uint8_t,128*128> plain{};
            g.draw_minimap_pixels(plain.data(),128,area,true);
            const unsigned row=kind==1?16:kind==2?18:17;
            for(int y:{0,h/2,h-1})for(int x:{0,w/2,w-1}){
                xy pos{x,y};
                const xy center=pad+xy((x/32*32)*size.x/w,(y/32*32)*size.y/h);
                g.alerts.clear();g.add_minimap_sweep223(pos,kind);
                for(int t=0;t<20;t++){
                    g.alerts[0].ttl=g.ALERT_TTL-t;
                    std::array<uint8_t,128*128> actual{};
                    g.draw_minimap_pixels(actual.data(),128,area,true);
                    // Reference: draw the entire animation frame over a padded copy, then crop.
                    std::array<uint8_t,256*256> full{};
                    for(int i=0;i<128;++i)std::copy_n(plain.data()+i*128,128,full.data()+(64+i)*256+64);
                    const auto& f=grp.frames[t];
                    auto* dst=full.data()+(center.y+f.offset.y)*256+center.x+f.offset.x;
                    draw_frame(f,false,dst,256,0,0,f.size.x,f.size.y,
                        [&](uint8_t c,uint8_t old){return c<8?g.img.blink_colors[row*8+c]:old;});
                    auto expected=plain;
                    for(int i=pad.y;i<area.to.y;++i)
                        std::copy_n(full.data()+(64+i)*256+64+pad.x,size.x,expected.data()+128*i+pad.x);
                    require504(actual==expected,"Clipped alert pixels differ from full image crop");
                    ++checked;
                }
            }
        }
    }
    g.alerts.clear();
    std::cout<<"PASS "<<checked<<" full minimap pixel comparisons\n";
}
int main(int argc,char**argv){
    std::cout<<std::unitbuf;
    try{
        require504(argc>=2,"Usage: korhal <data directory> [valid-only]");
        for(auto a:{std::pair<int,const char*>{0,"StarDat.mpq"},{1,"BrooDat.mpq"},{2,"patch_rt.mpq"},{3,"BroodWar.mpq"}})
            open_archive(a.first,std::string(argv[1])+"/"+a.second);
        openbw_init_campaign(640,480,504);
        auto& g=*g_ui;
        const auto area=g.get_minimap_bitmap_area();
        require504(area.to-area.from==xy(96,32),"Wrong mission aspect ratio");
        auto refresh=[&]{
            minimap_cache165.refresh(g,1,!g.alerts.empty()||!g.minimap_blinks223.empty()||
                                      !g.warned_dot225.empty()||!g.notice_dot_until224.empty());
        };
        const auto origin=g.tick_origin225+=std::chrono::hours(24);
        auto step=[&]{
            g.advance_alerts225(origin+std::chrono::milliseconds(g.st.current_frame*42));
            native_step();g.poll_events();refresh();
        };
        for(int i=0;i<262;i++)step();
        require504(g.st.current_frame==262 && g.alerts.empty(),"Unexpected opening");
        std::cout<<"PASS unmodified opening through frame 262\n";
        unit_t* drone=nullptr;
        for(auto* u:ptr(g.st.player_units[g.my_player]))
            if(g.unit_is(u,U::Zerg_Drone) && u->position/32==xy(175,57)) drone=u;
        require504(drone!=nullptr,"Starting Drone missing");
        auto* type=g.get_unit_type(U::Zerg_Spawning_Pool);
        g.current_selection_clear();g.current_selection_add(drone);g.on_selection(false);g.refresh_card();
        g.clear_pending();g.pending_build=type;
        if(argc==2){
            // Try to place over a Hatchery. The warning pings the worker.
            auto where=xy(178*32,53*32)-g.screen_pos;
            require504(where.x>=0 && where.y>=0 && where.x<640 && where.y<480 &&
                       !g.placement_valid(where.x,where.y),"Expected occupied tile");
            g.place_pending(where.x,where.y);
            std::cout<<"frame="<<g.st.current_frame<<" placement warning, alerts="<<g.alerts.size()<<"\n";
            require504(!g.alerts.empty(),"Expected placement warning sweep");
            refresh();
            for(int i=0;i<55;i++)step();
            require504(g.alerts.empty(),"Warning did not expire");
            std::cout<<"PASS placement warning and expiry\n";
        }
        auto site=xy(174*32,57*32)+type->placement_size/2-g.screen_pos;
        require504(g.placement_valid(site.x,site.y),"Expected valid placement");
        g.place_pending(site.x,site.y);
        int started=0,finished=0,alerted=0;
        for(int i=0;i<1400;++i){
            native_step();
            g.advance_alerts225(origin+std::chrono::milliseconds(g.st.current_frame*42));g.poll_events();
            if(g.unit_is(drone,U::Zerg_Spawning_Pool)){
                if(!started)started=g.st.current_frame;
                if(!finished && g.u_completed(drone))finished=g.st.current_frame;
                if(!alerted && !g.alerts.empty()){
                    alerted=g.st.current_frame;
                    std::cout<<"Pool started at "<<started<<", completion alert at "<<alerted<<"\n";
                }
            }
            refresh();
        }
        require504(started && alerted && finished && g.alerts.empty(),"Pool did not finish normally");
        std::cout<<"PASS pool completed at "<<finished<<" and simulation continued to "<<g.st.current_frame<<"\n";
        verify_sweeps();
        close_game();return 0;
    }catch(const std::exception&e){
        std::cerr<<"FAIL "<<e.what()<<"\n";return 1;
    }
}
