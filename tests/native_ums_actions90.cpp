// Production-runtime coverage for trigger targets versus their hidden cargo.
// Behavior references: neivv/teippi src/triggers.cpp (ChangeInvincibility_Main,
// Trig_KillUnitGeneric); https://docs.scmjs.dev/triggers/actions/.
#define main native_ums_trigger_baseline_main
#include "native_ums_triggers89.cpp"
#undef main

struct CargoFixture {
    unit_t *container, *marine, *marine2, *firebat;
};
static CargoFixture cargo(bool flying=false) {
    auto p=home()+xy(300,300);
    CargoFixture f{};
    f.container=make(flying?U::Terran_Dropship:U::Terran_Bunker,0,p);
    f.marine=make(U::Terran_Marine,0,p+xy(160,0));
    f.marine2=make(U::Terran_Marine,0,p+xy(240,0));
    f.firebat=make(U::Terran_Firebat,0,p+xy(320,0));
    for(auto* u:{f.marine,f.marine2,f.firebat}) {
        check(g_ui->unit_can_load_target(f.container,u),"Cargo fixture cannot load");
        g_ui->unit_load_target(f.container,u);
    }
    return f;
}
static void cargo_kill_and_groups() {
    setup();auto f=cargo();auto* ground=make(U::Terran_Marine,0,f.container->position+xy(180,0));
    execute(act(23,13,int(U::Terran_Marine),0,1));
    check(!g_ui->unit_dying(f.container),"KillAt marine destroyed its bunker");
    check(g_ui->unit_dying(f.marine)&&g_ui->unit_dying(f.marine2),"KillAt failed to kill matching cargo");
    check(!g_ui->unit_dying(f.firebat),"KillAt killed a different cargo type");
    check(g_ui->unit_dying(ground),"Cargo incorrectly consumed KillAt visible-unit count");
    check(g_campaign->deaths[0][int(U::Terran_Marine)]==0,"Scripted cargo death changed Deaths");
    setup();auto p=home()+xy(300,200);
    std::array<std::array<unit_t*,2>,3> units{};
    for(int owner=0;owner<3;++owner)for(int n=0;n<2;++n)units[owner][n]=make(U::Terran_Marine,owner,p+xy(owner*160,n*100));
    execute(act(23,17,int(U::Terran_Marine),0,1));
    for(auto& pair:units)check(int(g_ui->unit_dying(pair[0]))+int(g_ui->unit_dying(pair[1]))==1,"KillAt All Players count is not per-player");
    std::cout<<"PASS KillAt: matching passengers, visible-unit count, per-player group counts, no scripted deaths\n";
}
static void cargo_direct_actions() {
    setup();auto f=cargo();auto pos=f.container->position;
    auto hp=f.container->hp;auto passenger_hp=f.marine->hp;
    execute(act(49,13,int(U::Terran_Marine),20,0));
    check(f.container->hp==hp&&f.marine->hp==passenger_hp,"Modify HP matched a transport through cargo");
    execute(act(48,13,int(U::Terran_Marine),1,0));
    check(f.container->owner==0&&f.marine->owner==0,"Give Marines transferred their transport");
    g_ui->st.locations.push_back({{pos+xy(300,200),pos+xy(332,232)},0});
    execute(act(39,13,int(U::Terran_Marine),2,0));
    check(f.container->position==pos,"Move Marines teleported their transport");
    execute(act(49,13,int(U::Terran_Bunker),50,0));
    check(f.container->hp==f.container->unit_type->hitpoints/2,"Direct bunker HP modification failed");
    execute(act(48,13,int(U::Terran_Bunker),1,0));
    check(f.container->owner==1&&f.marine->owner==1&&f.marine2->owner==1&&f.firebat->owner==1,"Giving a transport lost cargo ownership");
    setup();f=cargo();pos=f.container->position;
    g_ui->st.locations.push_back({{xy(0,0),xy(32,32)},0});
    execute(act(38,13,int(U::Terran_Marine),2,0));
    check((g_ui->st.locations[1].area.from+g_ui->st.locations[1].area.to)/2==pos,"Move Location stopped following loaded passengers");
    std::cout<<"PASS HP/Give/Move direct targets, transport ownership propagation, cargo-based Move Location\n";
}
static void cargo_invincibility_and_height() {
    setup();auto f=cargo(true);
    // Exclude all three ground levels; hidden ground passengers still inherit
    // the visible flying transport's height qualification.
    g_ui->st.locations[0].elevation_flags=7;
    execute(act(43,13,int(U::Terran_Marine),0,4));
    check(g_ui->u_invincible(f.marine)&&g_ui->u_invincible(f.marine2),"Invincibility ignored loaded passengers");
    check(!g_ui->u_invincible(f.container)&&!g_ui->u_invincible(f.firebat),"Invincibility changed a nonmatching unit");
    execute(act(43,13,int(U::Terran_Marine),0,6));
    check(!g_ui->u_invincible(f.marine)&&!g_ui->u_invincible(f.marine2),"Invincibility toggle failed on passengers");
    execute(act(25,13,int(U::Terran_Marine),0,0));
    check(g_ui->unit_dying(f.marine)&&g_ui->unit_dying(f.marine2),"Air-only RemoveAt incorrectly tested passenger ground height");
    check(!g_ui->unit_dying(f.container)&&!g_ui->unit_dying(f.firebat),"RemoveAt destroyed nonmatching transport/cargo");
    setup();f=cargo();auto* ghost=make(U::Terran_Ghost,0,f.container->position+xy(200,160));
    auto* hallucination=g_ui->create_hallucination(ghost,0);check(hallucination,"Failed to create hallucination fixture");
    execute(act(43,13,int(U::Terran_Ghost),0,4));
    check(g_ui->u_invincible(ghost)&&!g_ui->u_invincible(hallucination),"Invincibility must exclude hallucinations");
    auto old_energy=hallucination->energy;
    execute(act(50,13,int(U::Terran_Ghost),100,0));
    check(hallucination->energy==old_energy,"Energy modification changed a hallucination");
    unit_t* neutral=nullptr;for(auto* u:ptr(g_ui->st.player_units[11]))if(g_ui->ut_invincible(u)){neutral=u;break;}
    check(neutral,"No naturally invincible fixture in map");
    check(g_ui->ut_invincible(neutral),"Expected naturally invincible test unit");
    for(int state:{5,6}){execute(act(43,11,int(neutral->unit_type->id),0,state));check(g_ui->u_invincible(neutral),"Trigger disabled DAT invincibility");}
    g_ui->u_unset_status_flag(neutral,unit_t::status_flag_invincible);
    execute(act(43,11,int(neutral->unit_type->id),0,4));
    check(g_ui->u_invincible(neutral),"Enable did not repair old disabled DAT-invincible state");
    std::cout<<"PASS cargo elevation, invincibility recursion/toggle, immutable DAT invincibility and hallucination exclusions\n";
}
int main(int argc,char** argv){try{
    std::cout.setf(std::ios::unitbuf);check(argc==2,"Usage: native-ums-actions90 CORE_MPQ_DIRECTORY");std::string p=argv[1];
    open_archive(0,p+"/STARDAT.MPQ");open_archive(1,p+"/BROODAT.MPQ");open_archive(2,p+"/patch_rt.mpq");
    cargo_kill_and_groups();cargo_direct_actions();cargo_invincibility_and_height();
    close_game();std::cout<<"PASS "<<checks<<" UMS action target checks\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<"\n";return 1;}}
