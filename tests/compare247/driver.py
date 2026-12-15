"""Build the extended native driver from the unmodified build-246 measurement code."""
from pathlib import Path
import sys
root=Path(__file__).resolve().parent
text=(root.parent/'compare246/match.cpp').read_text()
assert text.count('auto detail_groups=[&](){')==text.count('auto report=[&](){')==1
text=text.replace('auto detail_groups=[&](){',(root/'sampled.h').read_text()+'\n    auto detail_groups=[&](){')
text=text.replace('auto report=[&](){','auto report=[&](){\n        capture();')
text=text.replace('check(fp.good()&&meta.good(),"trace write");','if(sampleOut.is_open()){sampleOut.close();check(bool(sampleOut),"Capture flush failed");}\n    check(fp.good()&&meta.good(),"trace write");')
text=text.replace('int main(int argc,char**argv) {','#include "compare246/terrain.h"\nint main(int argc,char**argv) {')
text=text.replace('auto bytes=read_file197(argv[2]);','''if(std::string(argv[2])=="--parse"){
        for(int i=3;i<argc;++i)try{
            auto h=parse197(read_file197(argv[i]));
            std::cout<<argv[i]<<" OK "<<h.frames<<" "<<h.tournament247<<" "<<!h.recorded_actions198.empty()<<"\\n";
        }catch(const std::exception& ex){std::cout<<argv[i]<<" ERROR "<<ex.what()<<"\\n";}
        return 0;
    }
    auto bytes=read_file197(argv[2]);''')
text=text.replace('g.set_volume(0);','''g.set_volume(0);
    std::cerr<<"Terrain mode "<<g.game_st.terrain_compat110_used<<"\\n";
    if(const char* path=std::getenv("SD_DUMP_TERRAIN")){
        write_terrain(g,path);
        std::ofstream route(std::string(path)+".routes");
        auto& graph=g.game_st.regions.regions;
        bool original=g.st.game->retail_parity247;
        for(auto& r:graph){
            if(!r.index)continue;
            const auto test=[&](const auto* k){
                if(!k->index)return;
                route<<r.index<<" "<<k->index;
                for(bool current:{false,true}){
                    g.st.game->retail_parity247=current;
                    route<<" "<<g.unit_can_move_from_to_region(0,&r,k);
                }
                route<<"\\n";
            };
            test(&r);
            for(auto* n:r.walkable_neighbors)test(n);
            for(auto* n:r.non_walkable_neighbors)test(n);
        }
        g.st.game->retail_parity247=original;
        check(route.good(),"Route output");
    }''')
text=text.replace("u->hp.raw_value,int(u->order_type->id)","int(u->hp.raw_value),int(u->order_type->id)")
Path(sys.argv[1]).write_text(text)
