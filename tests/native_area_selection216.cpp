// Compare actual area-selection membership with 1.16.1's 0x46F040 routine.
#define main box_selection145_regression
#include "native_box_selection145.cpp"
#undef main
#include <fstream>

int main(int argc, char** argv) {
    if (argc != 4) {
        std::cerr << "Usage: native_area_selection216 CORE_MPQS BOX_MAP RETAIL_EXPECTATIONS\n";
        return 1;
    }
    if (box_selection145_regression(3, argv) != 0) return 1;
    try {
        reset(argv[2]);
        std::ifstream expected(argv[3]);
        need(bool(expected), "Open retail expected slots");
        for (int scenario=0; scenario<128; ++scenario) {
            const int count=13+scenario%12;
            const int anchor=scenario%3==0 ? 0 : (scenario%3==1 ? 11 : -1);
            a_vector<unit_t*> candidates(friendly.begin(),friendly.begin()+count);
            struct Original { int elevation, flags; size_t index; int y; };
            std::vector<Original> before;
            for (int i=0; i<count; ++i) {
                auto* s=candidates[i]->sprite;
                before.push_back({s->elevation_level,s->flags,s->index,s->position.y});
                s->elevation_level=1+(i*3+scenario*5)%8;
                s->flags=(i+scenario)%4==0 ? sprite_t::flag_turret : 0;
                s->index=(17*i+scenario*23)%256;
                s->position.y=(31*i+7*scenario)%256;
            }
            g_ui->current_selection_clear();
            g_ui->add_area_selection216(candidates,anchor<0 ? nullptr : candidates[anchor]);
            need(g_ui->current_selection.size()==12, "Retail area selection limit");
            for (auto id : g_ui->current_selection) {
                int slot=-1;
                need(bool(expected >> slot) && slot>=0 && slot<count, "Retail fixture slot");
                need(g_ui->get_unit(id)==candidates[slot], "Over-cap slot differs from retail");
            }
            for (int i=0; i<count; ++i) {
                auto* s=candidates[i]->sprite;
                s->elevation_level=before[i].elevation;
                s->flags=before[i].flags;
                s->index=before[i].index;
                s->position.y=before[i].y;
            }
        }
        int extra;
        need(!(expected >> extra),"Unexpected additional fixture slots");
        for (int effect=0; effect<4; ++effect) {
            auto* disabled=friendly[1];
            if (effect==0) disabled->status_flags|=unit_t::status_flag_disabled;
            else if (effect==1) disabled->lockdown_timer=5;
            else if (effect==2) disabled->stasis_timer=5;
            else disabled->maelstrom_timer=5;
            g_ui->current_selection_clear();
            g_ui->add_area_selection216({friendly[0],disabled,friendly[2]});
            need(g_ui->current_selection.size()==2 && !g_ui->current_selection_is_selected(disabled),"Disabled unit took a group slot");
            g_ui->current_selection_clear();
            g_ui->add_area_selection216({disabled});
            need(g_ui->current_selection.size()==1 && g_ui->current_selection_is_selected(disabled),"Disabled unit could not be inspected alone");
            disabled->status_flags&=~unit_t::status_flag_disabled;
            disabled->lockdown_timer=disabled->stasis_timer=disabled->maelstrom_timer=0;
        }
        g_ui->current_selection_clear();
        friendly[1]->status_flags|=unit_t::status_flag_hallucination;
        friendly[2]->status_flags|=unit_t::status_flag_requires_detector;
        friendly[3]->status_flags|=unit_t::status_flag_burrowed;
        g_ui->add_area_selection216({friendly[0],friendly[1],friendly[2],friendly[3]},friendly[0]);
        need(g_ui->current_selection.size()==1 && g_ui->current_selection_is_selected(friendly[0]),"Double-click mixed incompatible unit states");
        close_game();
        std::cout<<"PASS 1536 crowded selection slots, disabled-unit inspection, double-click unit states and legacy pointer/gamepad routes\n";
        return 0;
    } catch (const std::exception& e) {
        std::cerr<<"FAIL "<<e.what()<<'\n';
        return 1;
    }
}
