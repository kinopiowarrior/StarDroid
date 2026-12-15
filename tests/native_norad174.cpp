// Focused original Norad II diagnostic. Original game archives remain external.
// Diagnostic exception tracing belongs only to this host executable.
#include <execinfo.h>
#include <cstdarg>
#include <cstdio>
#include <stdexcept>
#include <iostream>
#include <fstream>
#include "../native/runtime.cpp"

namespace std {
[[noreturn]] void __throw_out_of_range_fmt(const char* fmt, ...) {
    char message[1024]; va_list args; va_start(args, fmt);
    vsnprintf(message, sizeof(message), fmt, args); va_end(args);
    std::cerr << "BOUNDS_EXCEPTION frame=" << (g_ui ? g_ui->st.current_frame : -1)
              << " message=" << message << "\n";
    void* frames[80]; int count = backtrace(frames, 80);
    backtrace_symbols_fd(frames, count, 2);
    throw std::out_of_range(message);
}
}
using namespace bwgame;
using U = UnitTypes;
static void require(bool value, const char* why) { if (!value) throw std::runtime_error(why); }
static std::vector<unit_t*> find(U type, int owner=-1) {
    std::vector<unit_t*> found;
    for (auto& list : g_ui->st.player_units) for (auto* unit : ptr(list))
        if (g_ui->unit_is(unit,type) && !g_ui->unit_dying(unit) && (owner<0 || unit->owner==owner)) found.push_back(unit);
    return found;
}
static void dump() {
    std::cout << "STATE frame=" << g_ui->st.current_frame << " outcome=" << g_ui->outcome
              << " aiError=" << g_campaign->ai_error << "\n";
    for (int owner=0; owner<12; ++owner) for (auto* u : ptr(g_ui->st.player_units[owner]))
        if (owner==g_ui->my_player || g_ui->unit_is(u,U::Special_Crashed_Norad_II) || g_ui->unit_is(u,U::Terran_Bunker)) {
            std::cout << "UNIT owner=" << owner << " type=" << int(u->unit_type->id)
                << " id=" << g_ui->get_unit_id(u).raw_value << " pos=" << u->position.x << ',' << u->position.y
                << " hp=" << u->hp.integer_part() << " order=" << int(u->order_type->id) << " loaded=" << g_ui->u_loaded(u) << '\n';
        }
}
static void step(int count, bool render=true) {
    for(int i=0;i<count && !g_ui->outcome;++i) {
        native_step();
        auto events = std::string(openbw_campaign_events());
        if(!events.empty()) std::cout << "EVENT frame=" << g_ui->st.current_frame << ' ' << events << '\n';
        if(render && i%24==0) openbw_render(openbw_frame()*42.);
        if(g_ui->st.current_frame%500==0)std::cout << "FRAME " << g_ui->st.current_frame << '\n';
    }
}
int main(int argc,char** argv) {
    std::cout.setf(std::ios::unitbuf);
    try {
        require(argc>=3,"Usage: native-norad174 DATA_DIR CAMPAIGN_MPQ [MODE]");
        std::string dir=argv[1], mode=argc>3?argv[3]:"idle";
        open_archive(0,dir+"/STARDAT.MPQ"); open_archive(1,dir+"/BROODAT.MPQ");
        open_archive(2,dir+"/patch_rt.mpq"); open_archive(3,argv[2]);
        openbw_init_campaign(640,480,6); openbw_set_external_cursor(1);
        dump(); step(mode=="idle"?2400:300); dump();
        std::vector<uint8_t> checkpoint;
        if(mode!="idle") {
            auto heroes=find(U::Hero_Jim_Raynor_Vulture,g_ui->my_player);
            auto ships=find(U::Special_Crashed_Norad_II);
            require(!heroes.empty()&&!ships.empty(),"Mission hero/ship missing");
            auto* hero=heroes.front(); auto* ship=ships.front();
            g_ui->u_set_status_flag(hero,unit_t::status_flag_invincible);
            // Controlled original-base rescue, preserving original triggers.
            openbw_debug_warp(g_ui->get_unit_id(hero).raw_value,400,2600);
            g_ui->center_on(hero->position);
            step(2200); dump();
            if(mode=="bunkers" || mode=="victory")
                g_ui->u_set_status_flag(ship,unit_t::status_flag_invincible);
            auto pos=ship->position+xy(-128,128);
            openbw_debug_warp(g_ui->get_unit_id(hero).raw_value,pos.x,pos.y);
            g_ui->center_on(ship->position);
            step(2400); dump();
            if(mode=="bunkers") {
                // Every original bunker: ordinary EnterTransport followed by
                // unload and death, rather than forced slot writes.
                for(auto* bunker:find(U::Terran_Bunker,g_ui->my_player)) {
                    require(!g_ui->outcome,"Mission ended before bunker exercise finished");
                    std::vector<unit_id> passengers;
                    for(auto* marine:find(U::Terran_Marine,g_ui->my_player)) {
                        if(g_ui->u_loaded(marine))continue;
                        auto p=bunker->position+xy(64,32);
                        openbw_debug_warp(g_ui->get_unit_id(marine).raw_value,p.x,p.y);
                        g_ui->issue_order(marine,false,g_ui->get_order_type(Orders::EnterTransport),{bunker->position,bunker});
                        passengers.push_back(g_ui->get_unit_id(marine));
                        if(passengers.size()==6)break;
                    }
                    step(300); dump();
                    g_ui->issue_order(bunker,false,g_ui->get_order_type(Orders::Unload),{bunker->position,nullptr});
                    step(300);
                    g_ui->kill_unit(bunker);step(120);
                }
                g_ui->u_unset_status_flag(ship,unit_t::status_flag_invincible);
                g_ui->kill_unit(ship);
            } else if(mode=="victory") {
                // Controlled delivery of the original trigger requirements.
                for(auto p:{xy(2256,2208),xy(2320,2208)}) {
                    auto* transport=g_ui->create_initial_unit(g_ui->get_unit_type(U::Terran_Dropship),p,g_ui->my_player);
                    require(transport,"Could not place delivery transport");
                }
                openbw_debug_warp(g_ui->get_unit_id(hero).raw_value,2256,2240);
            }
            checkpoint=save_game();
        }
        step(10000); dump();
        require(g_campaign->ai_error.empty(),"Campaign AI error");
        if(mode!="idle") {
            const int expected=mode=="victory"?1:2;
            require(g_ui->outcome==expected,"Original Norad result trigger did not finish");
            if(expected==2)require(g_ui->st.player_units[g_ui->my_player].empty(),"Defeated player retained units");
            const auto after=save_game();
            const int completed_frame=openbw_frame();
            close_game();openbw_init_campaign(640,480,6);openbw_set_external_cursor(1);
            restore_game(checkpoint);step(10000);
            require(g_ui->outcome==expected && openbw_frame()==completed_frame,"Save continuation changed result timing");
            require(save_game()==after,"Save continuation changed final state");
            std::cout << "PASS original result and exact save continuation\n";
        }
        std::cout << "RESULT {\"passed\":true,\"mode\":\"" << mode << "\",\"frame\":" << openbw_frame() << "}\n";
        close_game(); return 0;
    }catch(const std::exception& e){std::cerr << "ERROR frame=" << (g_ui?g_ui->st.current_frame:-1) << ' ' << e.what() << '\n';return 1;}
}
