#define main mapdata89_main
#include "native_ums_mapdata89.cpp"
#undef main
static void resource_action92(Bytes& b,int slot,int amount,int modifier=7,int flags=0){
    size_t p=320+32*slot;b[p+26]=26;b[p+27]=modifier;b[p+28]=flags;put(b,p+16,13);put(b,p+20,amount);put(b,p+24,0,2);
}
static Bytes cursor_trigger92(int cursor,int flags){Bytes b(2400);b[15]=23;b[2372]=1;b[2399]=cursor;put(b,2368,flags);return b;}
static void run92(game_player& player){player.st().trigger_timer=0;player.funcs().process_triggers();}
static void cursor_cases92(game_player& player,const Fixture& base){
    for(int cursor:{0,1,63,64,255}){
        auto f=base;auto b=cursor_trigger92(cursor,1);resource_action92(b,0,10);resource_action92(b,1,3,8);resource_action92(b,63,42);f.set("TRIG",b);load(player,f);
        auto& rt=player.st().running_triggers[0].front();check(rt.current_action_index==size_t(std::min(cursor,64)),"CHK action cursor was lost or unbounded");
        check(rt.t->initial_action_index==size_t(std::min(cursor,64)),"Immutable trigger cursor metadata was not retained");
        run92(player);int expected=cursor==0?13:cursor==1?3:cursor==63?42:0;
        check(player.st().current_minerals[0]==expected,"Encoded resumed trigger started at the wrong action");
        check(rt.current_action_index==64&&(rt.flags&8),"Completed cursor trigger remained runnable");
    }
    auto f=base;auto b=cursor_trigger92(1,0);resource_action92(b,0,10);resource_action92(b,1,3,8);f.set("TRIG",b);load(player,f);run92(player);
    check(player.st().current_minerals[0]==0,"Cursor without in-progress flag bypassed conditions");
    auto& cold=player.st().running_triggers[0].front();const_cast<trigger*>(cold.t)->conditions[0].type=22;run92(player);
    check(player.st().current_minerals[0]==13,"Fresh trigger incorrectly used saved-map cursor");
    b=cursor_trigger92(1,5);resource_action92(b,0,10);resource_action92(b,1,3,8);f.set("TRIG",b);load(player,f);run92(player);
    auto& preserved=player.st().running_triggers[0].front();check(player.st().current_minerals[0]==3&&preserved.current_action_index==0&&preserved.flags==4,"Preserved resumed trigger did not reset cursor/flags");
    run92(player);check(player.st().current_minerals[0]==3,"Preserved trigger did not recheck conditions");
    const_cast<trigger*>(preserved.t)->conditions[0].type=22;run92(player);check(player.st().current_minerals[0]==13,"Second preserved execution did not start at action0");
    b=cursor_trigger92(1,1);resource_action92(b,1,80,7,2);resource_action92(b,2,5,8);f.set("TRIG",b);load(player,f);run92(player);
    check(player.st().current_minerals[0]==5,"Resume cursor ignored disabled action flag");
    b=cursor_trigger92(1,9);resource_action92(b,1,90);f.set("TRIG",b);load(player,f);run92(player);
    check(player.st().current_minerals[0]==0,"Disabled trigger executed its resume cursor");
    b=cursor_trigger92(0,1);resource_action92(b,0,10);f.set("TRIG",b);load(player,f);auto& invalid=player.st().running_triggers[0].front();invalid.current_action_index=1000;run92(player);
    check(player.st().current_minerals[0]==0&&invalid.current_action_index==64,"Out-of-range runtime cursor was not safely completed");
    std::cout<<"PASS CHK initial action cursor0/1/63/64/255, conditions bypass/reset, preserve, disabled action/trigger and invalid runtime bounds\n";
}
int main(int argc,char** argv){try{
    check(argc==3,"Usage: native-ums-trigger-loader92 MPQ_DIRECTORY BASE_MAP");game_player player((const char*)argv[1]);Fixture base(argv[2]);cursor_cases92(player,base);
    std::cout<<"PASS "<<checks<<" UMS trigger-loader92 checks\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}}
