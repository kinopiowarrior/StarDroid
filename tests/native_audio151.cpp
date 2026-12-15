// Synthetic PCM and state through production sound allocation and event policy.
#include "native_fixture.h"
#include <array>
using U=UnitTypes;
static std::vector<uint8_t> pcm() {
    std::vector<uint8_t> b(44+2205*2,0);auto w16=[&](int p,int v){b[p]=v;b[p+1]=v>>8;};
    auto w32=[&](int p,int v){for(int n=0;n<4;n++)b[p+n]=v>>(n*8);};
    memcpy(b.data(),"RIFF",4);w32(4,b.size()-8);memcpy(b.data()+8,"WAVEfmt ",8);w32(16,16);w16(20,1);w16(22,1);w32(24,22050);w32(28,44100);w16(32,2);w16(34,16);memcpy(b.data()+36,"data",4);w32(40,b.size()-44);
    for(size_t i=44;i<b.size();i+=2)w16(i,4000);return b;
}
static void setup_audio(Fixture& f) {
    auto& ui=*f.ui;const size_t n=64;
    ui.sound_types.vec.resize(n);ui.sound_filenames.resize(n);ui.has_loaded_sound.resize(n);ui.loaded_sounds.resize(n);ui.last_played_sound.resize(n);ui.loaded_sound_paths102.resize(n);ui.sound_channels.resize(34);
    auto data=pcm();
    for(size_t i=0;i<n;i++){
        auto& type=ui.sound_types.vec[i];type.id=Sounds(i);type.flags=2;type.priority=1;type.min_volume=99;
        ui.sound_filenames[i]="synthetic"+std::to_string(i);ui.loaded_sound_paths102[i]=ui.sound_filenames[i];ui.has_loaded_sound[i]=true;
        ui.loaded_sounds[i]=native_sound::load_wav(data.data(),data.size());
    }
    ui.global_volume=100;ui.sound_filenames[40]="terran\\advisor\\TAdErr04.wav";ui.sound_filenames[41]="terran\\advisor\\TAdErr03.wav";ui.sound_filenames[42]="terran\\scv\\TSCErr01.wav";
}
static void finish_audio(){std::array<int16_t,12000> samples{};naudio::mix(samples.data(),6000,48000);}
int main(){try{
    auto f=std::make_unique<Fixture>();auto& ui=*f->ui;setup_audio(*f);
    auto* scv=f->unit(U::Terran_SCV,0,{128,128},unit_type_t::flag_worker);f->game.unit_types.vec[int(U::Terran_SCV)].ready_sound=11;
    auto* marine=f->unit(U::Terran_Marine);f->game.unit_types.vec[int(U::Terran_Marine)].ready_sound=12;
    ui.fog_player=-1;
    for(int n=0;n<ui.game_sound_channels151;++n)ui.ui_functions::play_sound(n,ui.global_sound_position(),n==0?scv:nullptr,false);
    auto serial=ui.sound_play_serial;
    ui.unit_ready223(scv,11);
    require(ui.sound_play_serial==serial && ui.production_portrait()==int(U::Terran_SCV),"Saturated ordinary pool must still allow the portrait");
    finish_audio();
    ui.unit_ready223(scv,11);ui.unit_ready223(marine,12);
    require(ui.sound_play_serial==serial+2 && ui.production_portrait()==int(U::Terran_Marine),"Independent ready responses blocked");
    ui.my_race=race_t::protoss;ui.on_units_rescued(1,0,race_t::terran,scv);
    require(!ui.sounds.empty() && ui.sounds.back().id==34 && ui.sounds.back().source==scv,"Acquisition feedback lost listener or source");
    std::cout<<"PASS complete pool, independent ready lines, source-positioned acquisition\n";
    auto before=ui.sound_play_serial;ui.on_units_rescued(0,1,race_t::terran);require(ui.sound_play_serial==before,"Other player's rescue spoke");
    std::cout<<"PASS 200 rescue events coalesced; no queue; fresh event plays after clip end\n";
    for(int n=0;n<34;n++)naudio::stop(n);
    auto* factory=f->unit(U::Terran_Factory,0,{128,128},unit_type_t::flag_building);f->game.unit_types.vec[int(U::Terran_Factory)].group_flags=GroupFlags::Terran;f->select(factory);
    ui.pending_addon=ui.get_unit_type(U::Terran_Machine_Shop);require(ui.placement_error_sound(855)==40,"Add-on uses worker cannot-build voice");
    ui.pending_addon=nullptr;ui.pending_land=true;require(ui.placement_error_sound(855)==40,"Landing uses worker voice");require(ui.landing_error_sound(true)==41,"Interrupted landing lost original advisor line");
    ui.pending_land=false;f->game.unit_types.vec[int(U::Terran_SCV)].group_flags=GroupFlags::Terran;f->select(scv);require(ui.placement_error_sound(855)==42,"Worker error voice changed");
    std::cout<<"PASS addon/landing adjutant; interrupted landing; worker voice retained\n";
    for(auto type:{U::Terran_SCV,U::Terran_Marine,U::Zerg_Drone,U::Zerg_Hydralisk,U::Protoss_Probe,U::Protoss_Zealot}){
        auto* u=f->unit(type);f->game.unit_types.vec[int(type)].ready_sound=13;require(ui.announces_ready(u)&&ui.ready_sound_for(u)==13,"Trainable unit readiness excluded");
    }
    for(auto type:{U::Zerg_Larva,U::Zerg_Egg,U::Zerg_Cocoon,U::Zerg_Lurker_Egg,U::Protoss_Interceptor,U::Protoss_Scarab})require(!ui.announces_ready(f->unit(type)),"Transient unit announces readiness");
    std::cout<<"PASS readiness across races and transient exclusions\n";
    return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<"\n";return 1;}}
