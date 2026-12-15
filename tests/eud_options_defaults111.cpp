#include "eud_timing99.h"
#include <algorithm>
#include <array>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

template<class T> using a_vector=std::vector<T>;
struct grp_t {struct frame_t {};};
struct play_ui {
    struct {struct {uint32_t options109=0;} eud95;} st;
    void load_wire_grp() {}
    // Unchanged production allocation/descriptor code, extracted by the runner.
    // Only asset loading and unused raster-cache payloads are test adapters.
#include "options_graphics111.inc"
};

// The production function is the map-visible memory contract. These are
// consumer counterexamples, not a second implementation of its arithmetic.
int main() {
    unsigned checks=0;
    auto check=[&](bool ok,const char* message) {++checks;if(!ok)throw std::runtime_error(message);};
    for(bool network:{false,true}) {
        const auto classic=bwgame::eud99_provider_frames99(1,24,42,network,4);
        const auto modern=bwgame::eud99_provider_frames99(2,24,42,network,4);
        check(classic==1,"Classic frame-count consumer changed");
        check(modern==1000,"Modern milli-frame consumer changed");
        check((classic==1)!=(modern==1),"An exact-value classic trigger cannot distinguish profiles");
        check((classic>=1000)!=(modern>=1000),"A modern timing guard cannot distinguish profiles");
    }
    check(bwgame::eud99_provider_frames99(1,8,42,true,4)==2,"Classic TR8 count changed");
    check(bwgame::eud99_provider_frames99(2,8,42,true,4)==2976,"Modern TR8 value changed");
    check(bwgame::eud99_provider_frames99(0,24,42,true,4)==4,"Legacy saved timing changed");
    const std::vector<uint8_t> resource={2,0,1,0,1,0, 0,0,1,1,22,0,0,0, 0,0,1,1,24,0,0,0, 1,1,1,2};
    play_ui ui;for(auto& source:ui.eud96_graphics_raw96)source=resource;
    check(ui.eud109_graphics_memory109()[0]==resource,"Classic bytes changed");
    ui.st.eud95.options109=2;const auto& expanded=ui.eud109_graphics_memory109();
    for(unsigned k=0;k<3;++k) {
        check(expanded[k].size()==34,"Expanded descriptor allocation changed");
        check(play_ui::eud96_graphics_le96(resource.data()+14)==0x01010000u,"Classic frame-one geometry fixture invalid");
        check(play_ui::eud96_graphics_le96(expanded[k].data()+14)==0,"Classic eight-byte stride did not encounter expanded high word");
        check(play_ui::eud96_graphics_le96(expanded[k].data()+18)==0x01010000u,"Expanded twelve-byte stride lost geometry");
        check(play_ui::eud96_graphics_le96(expanded[k].data()+10)==30,"Expanded pixel pointer did not relocate");
        check(ui.eud96_graphics_raw96[k]==resource,"Expanded layout mutated imported source bytes");
    }
    ui.st.eud95.options109=0;
    check(ui.eud109_graphics_memory109()[0]==resource,"Explicit classic layout did not return original bytes");
    std::cout<<"RESULT {\"passed\":true,\"checks\":"<<checks<<",\"fastestTr24Classic\":1,\"fastestTr24Modern\":1000,\"timingAffectsMapVisibleValues\":true,\"classicWireframeStrideConflictsWithExpandedLayout\":true,\"syntheticGraphicsResources\":3}\n";
}
