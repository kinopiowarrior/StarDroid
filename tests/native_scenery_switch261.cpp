// Exercise presentation changes at a fixed fog boundary, including the
// asynchronous sprite decoder used on Android. Do not advance the simulation.
#include "scenery261.h"
#include <chrono>
#include <thread>

int main(int argc,char** argv){
    try{
        need89(argc==5,"Expected core directory, map prefix, Remastered, Carbot");
        Gpu132Egl context;
        core89(argv[1]);
        open_archive(3,std::string(argv[2])+".scx");
        int races[8]={1,1},players[8]={1,2};
        configured_init(W,H,0,races,players,1,true,false,false,nullptr,false,false,true);
        g_ui->rep_on=false;
        g_ui->fog_player=0;
        for(int i=0;i<3;++i)native_step();
        std::ifstream file(std::string(argv[2])+".txt");
        int group=0,id=0,x=0,y=0;
        while(file>>group>>id>>x>>y) {
            if(g_ui->game_st.tileset_index==6 && id!=417)continue;
            if(g_ui->game_st.tileset_index==3 && id!=0)continue;
            break;
        }
        need89(bool(file),"No scenery for switching");
        const xy cam{x-W/2,y-H/2};
        mask({x,y},1);
        const auto state=sync89();
        Pixels references[3][2];
        int worst_wait=0;
        unsigned checks=0;
        auto select=[&](int mode){
            density=mode?2:1;
            const int count=set_hd2_sprites(mode?argv[mode+2]:"",mode!=0);
            need89(mode?count>0:count==0,"Style selection failed");
        };
        for(int m=0;m<3;++m){
            select(m);
            references[m][0]=shot(false,cam);
            references[m][1]=shot(true,cam);
            need89(!diff(references[m][0],references[m][1],1),"Warm reference differs");
        }
        need89(references[1][0]!=references[2][0],"Styles rendered identical art");
        hd::async_render159.store(true);
        for(int mode:{0,1,2,1,0,2,0,1,2,0}){
            select(mode);
            for(bool gpu:{false,true}){
                int n=0;
                // A cold frame may use the Classic sprite while the requested
                // HD texture is in flight. Compare settled output twice.
                for(;;){
                    auto candidate=shot(gpu,cam);
                    if(candidate==references[mode][gpu])break;
                    need89(mode && ++n<=20,"Selected style failed to converge");
                    std::this_thread::sleep_for(std::chrono::milliseconds(5));
                }
                worst_wait=std::max(worst_wait,n);
                need89(shot(gpu,cam)==references[mode][gpu],"Stale image after style switch");
                need89(sync89()==state,"Switching changed simulation");
                ++checks;
            }
        }
        set_hd2_sprites("",false);
        close_game();
        gl::release();
        std::cout<<"PASS switches checks="<<checks<<" longest_cold_frames="<<worst_wait<<"\n";
        return 0;
    }catch(const std::exception& e){std::cerr<<e.what()<<"\n";return 1;}
}
