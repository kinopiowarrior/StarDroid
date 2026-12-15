// Exercise the projections against the generated eud95-ordinary-eud.scx map.
#define main old_ums_main
#include "native_ums_integration89.cpp"
#undef main
#include "state203_extra.h"

static void load_map203(const char* path) {
    close_game(); open_archive(3, path);
    int races[8]={1,1,1,1,1,1,1,1}, controllers[8]={1};
    configured_init(640,480,0,races,controllers,0,true,false,false,nullptr,false,false,true);
}

int main(int argc, char** argv) {
    try {
        if (argc != 4) throw std::runtime_error("Usage: state203_eud CORE ORDINARY_EUD_MAP CURRENT_PLAYER_EUD_MAP");
        core89(argv[1]); load_map203(argv[2]);
        constexpr uint32_t address = 0x58a364u + 50 * 48;
        for (int i=0; i<64; ++i) native_step();
        auto extra=extra203();
        need89(g_campaign && g_campaign->game_st.eud_enabled95 && g_campaign->st.eud95.initialized,"map did not enable EUD");
        need89(!extra.count(11),"active EUD claimed an empty native host table");
        const auto& records=extra.at(0x800a);
        auto word=[&](size_t at) {return native_replay::u32(reinterpret_cast<const uint8_t*>(records.data()+at));};
        bool found=false;
        for (size_t at=18; at+8<=records.size(); at+=8)
            if (word(at)==address) {found=true;need89(word(at+4)==7,"map's SetDeaths was not observed");}
        need89(found,"authored DWORD omitted");
        load_map203(argv[2]);for (int i=0; i<64; ++i) native_step();
        need89(extra==extra203(),"nondeterministic second run");
        load_map203(argv[3]);
        for (int i=0; i<2; ++i) native_step();
        auto snapshot=extra203().at(0x800a);
        unsigned matched=0;
        for (size_t at=18; at+8<=snapshot.size(); at+=8) {
            auto get=[&](size_t p){return native_replay::u32(reinterpret_cast<const uint8_t*>(snapshot.data()+p));};
            if (get(at)==address) {need89(get(at+4)==100,"initial owner lost"); ++matched;}
            if (get(at)==address+48) {need89(get(at+4)==0,"initial owner received redirected write"); ++matched;}
            if (get(at)==address+52) {need89(get(at+4)==200,"CP DWORD write did not redirect SetDeaths"); ++matched;}
        }
        need89(matched==3,"missing current-player watch fields");
        std::cout<<"PASS second authored map. At frame 2 an EUD write to 0x6509b0 redirected SetDeaths to owner 1.\n";
        std::cout<<"PASS authored EUD. At frame 64 interpreter active, deaths[0][50] = 7 at "
                 <<std::hex<<address<<"; both runs agree in every projected sample.\n";
    } catch (const std::exception& error) {std::cerr<<error.what()<<'\n';return 1;}
}
