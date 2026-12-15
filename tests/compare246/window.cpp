// Take a short encounter directly from a replay, preserving actor order and terrain.
// Usage: window CORE REPLAY TERRAIN < pairs of zero-based seed frame and 1-based slot.
#define main replay81_original
#include "native_replay81.cpp"
#undef main
#include "../compare245/dump.h"
#include "terrain.h"
#include <sys/wait.h>
#include <unistd.h>

int main(int argc,char** argv){
 try{
    check(argc==4,"Expected core, replay, terrain");
    std::string core=argv[1];
    open_archive(0,core+"/StarDat.mpq");open_archive(1,core+"/BrooDat.mpq");open_archive(2,core+"/patch_rt.mpq");
    std::ifstream in(argv[2],std::ios::binary);
    std::vector<uint8_t> bytes{std::istreambuf_iterator<char>(in),{}};
    check(!native_replay::parse(bytes.data(),bytes.size()).use_map_settings,"Expected normal game");
    native_replay::open(bytes.data(),bytes.size());
    auto& g=*g_ui;
    g.set_volume(0);write_terrain(g,argv[3]);
    int start,slot;
    while(std::cin>>start>>slot){
        check(start>=g.st.current_frame&&start<native_replay::playing.frames,"Frame bounds");
        while(g.st.current_frame<start)native_replay::advance();
        auto*actor=g.st.units_container.try_get(slot-1);
        check(actor&&actor->sprite&&actor->order_target.unit,"Expected a live target");
        auto*target=actor->order_target.unit;
        std::vector<unit_t*> units;
        for(auto*u:ptr(g.st.visible_units))if(u==actor||u==target)units.push_back(u);
        check(units.size()==2,"Actor or target hidden");
        printf("! 2 55 1 %d %d %zu\n",start,slot,target->index+1);
        for(auto* vec:{&g.st.unit_finder_x,&g.st.unit_finder_y}){
            printf("X");
            for(auto&e:*vec)if(e.u==actor||e.u==target)printf(" %u %d",unsigned(g.eud95_unit_pointer(e.u)),e.value);
            printf("\n");
        }
        printf("T");
        for(size_t i=0;i<g.st.tiles.size();++i)if(g.st.tiles[i].flags&tile_t::flag_occupied)printf(" %zu",i);
        printf("\n");
        for(auto*u:units)dump(g,u,0);
        // Also evaluate the host with only those two actors being updated,
        // excluding earlier shots. Do not feed the isolated PC simulation a
        // later HP value taken from the live match.
        int incoming=0;
        for(auto* bullet:ptr(g.st.active_bullets))
            if(bullet->bullet_target==actor && bullet->bullet_state!=bullet_t::state_dying)++incoming;
        printf("B %d\n",incoming);
        fflush(nullptr);
        auto child=fork();check(child>=0,"Fork failed");
        if(!child){
            try{
                g.st.active_bullets.clear();g.st.active_bullets_size=0;
                g.st.visible_units.clear();g.st.hidden_units.clear();
                for(auto*u:units)g.st.visible_units.push_back(*u);
                ++g.st.current_frame;
                g.advance_spell_turn240();g.advance_chase_clear223();
                g.update_units();g.update_bullets();
                for(auto*u:units){check(u->sprite,"Expected death animation");dump(g,u,1);}
                fflush(nullptr);_exit(0);
            }catch(...){_exit(1);}
        }
        int status=0;
        check(waitpid(child,&status,0)==child&&WIFEXITED(status)&&WEXITSTATUS(status)==0,"Isolation failed");
        native_replay::advance();
        for(auto*u:units){check(u->sprite,"Expected live death animation");dump(g,u,1);}
    }
    close_game();
 }catch(const std::exception& ex){std::cerr<<ex.what()<<"\n";return 1;}
}
