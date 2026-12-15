// Command packets, indexed artwork and the replay viewer using supplied stock game data.
#define main other_trigger_fixture_main
#include "native_ums_triggers89.cpp"
#undef main

static void choose(std::initializer_list<unit_t*> units) {
    g_ui->current_selection_clear();
    for (auto* u : units) g_ui->current_selection_add(u);
    g_ui->outgoing.clear();
    g_ui->rescue_flashes.clear();
    g_ui->fog_flashes223.clear();
    g_ui->marker_start = -1;
}
static std::vector<uint8_t> last_packet() {
    const auto& bytes=g_ui->outgoing;
    std::vector<uint8_t> packet;
    for (size_t i=0;i<bytes.size();) {
        check(i+2<=bytes.size(),"Short command header");
        size_t n=bytes[i]+256*bytes[i+1]; i+=2;
        check(i+n<=bytes.size(),"Short command");
        packet.assign(bytes.begin()+i,bytes.begin()+i+n); i+=n;
    }
    return packet;
}
static campaign_ai::thread script224(int owner,std::initializer_list<uint8_t> code,xy pos={},bool town=true, int radius=1) {
    auto& g=*g_campaign;
    auto& file=g.scripts[0];file={uint8_t(code.size()+5),0,0,0};
    file.insert(file.end(),code.begin(),code.end());file.push_back(36);
    campaign_ai::thread t;t.owner=owner;t.pc=4;t.pos=pos;t.script_area197=g.square_at(pos,radius);t.has_town197=town;
    g.ai_run(t);check(g.ai_error.empty(),g.ai_error.c_str());
    return t;
}

using O=Orders;
static void runScenario(int action, int carrier, int type, int count, int variant) {
    setup();auto& g=*g_campaign;int p=2;
    g.st.players[p].controller=player_t::controller_computer_game;
    if(carrier==42)g.st.upgrade_levels[p][UpgradeTypes::Ventral_Sacs]=1;
    auto* ship=make(U(carrier),p,{1050,870});ship->sprite->visibility_flags=255;
    if(variant==1)g.u_set_status_flag(ship,unit_t::status_flag_hallucination);
    if(variant==2){if(carrier==125) g.u_set_status_flag(ship,unit_t::status_flag_disabled);else ship->lockdown_timer=60;}
    unit_t* other=nullptr;
    if(variant==2&&action!=86)other=make(U(carrier),p,ship->position+xy(184,0));
    std::vector<unit_t*> troops;
    for(int n=0;n<count;++n){
        auto* u=make(U(type),p,ship->position+xy(variant==4?-512:-96,n*67));troops.push_back(u);
        if(variant==3)u->maelstrom_timer=60;
        if(variant==5)g.u_unset_status_flag(u,unit_t::status_flag_completed);
        if(action==86)g.unit_load_target(ship,u);
    }
    if(action==86&&carrier!=125)g.set_unit_order(ship,g.get_order_type(O::Move),xy(1500,1450));
    if(action==86 && variant==6){g.set_unit_order(ship,g.get_order_type(O::Unload));ship->order_state=2;}
    printf("run %d ship=%d passenger=%d n=%d variant=%d start=%d ",action,carrier,type,count,variant,int(ship->order_type->id));
    script224(p,{uint8_t(action)},ship->position,true,820);
    int assigned=0,fallback=0;
    for(auto* u:troops)if(u->order_type->id==O::EnterTransport){assigned+=u->order_target.unit==ship;fallback+=other&&u->order_target.unit==other;}
    printf("enter=%d secondary=%d post=%d state=%d dest=%d,%d ship=%d,%d\n",assigned,fallback,int(ship->order_type->id),ship->order_state,ship->order_target.pos.x,ship->order_target.pos.y,ship->position.x,ship->position.y);fflush(stdout);
}
static void observed(){
    setup();auto& g=*g_campaign;int p=2;g.st.players[p].controller=player_t::controller_computer_game;
    for(int op:{87,88})for(int n:{3,8,11}){
        auto& file=g.scripts[0];file={8,0,0,0,uint8_t(op),uint8_t(n),82,36};campaign_ai::thread t;t.owner=p;t.pc=4;t.has_town197=true;
        g.st.current_minerals[p]=0;g.ai_error.clear();g.ai_run(t);
        printf("vision op=%d slot=%d minerals=%d failure=%d bits=%d\n",op,n,g.st.current_minerals[p],!g.ai_error.empty(),int(g.st.shared_vision[n] & (1<<p)));
    }
    g.ai_error.clear();
    auto* a=make(U::Terran_Marine,p,{680,640});
    g.set_unit_order(a,g.get_order_type(O::Move),xy(1560,1400));
    script224(p,{101},a->position,true,120);
    printf("junkyard order=%d dest=%d,%d\n",int(a->order_type->id),a->order_target.pos.x,a->order_target.pos.y);
    for (int n:{1,8,16,21,51,99,100,104}) {
        g.st.tech_researched[p][TechTypes::Cloaking_Field]=true;g.st.tech_researched[p][TechTypes::Personnel_Cloaking]=true;
        g.st.game->tech_available[p][TechTypes::Cloaking_Field]=true;g.st.game->tech_available[p][TechTypes::Personnel_Cloaking]=true;
        script224(p,{108,uint8_t(n),0,0,4,0,4});
        for(auto* u:ptr(g.st.player_units[p]))if(u->unit_type->id==U(n)){
            printf("spawn %d status=%x timer=%d order=%d\n",n,int(u->status_flags)&0x300,int(u->secondary_order_timer),int(u->secondary_order_type->id));break;}
    }
}
int main(int argc,char** argv)try{
    std::string p=argv[1];
    open_archive(0,p+"/StarDat.mpq");open_archive(1,p+"/BrooDat.mpq");open_archive(2,p+"/patch_rt.mpq");
    printf("orders enter=%d unload=%d moveunload=%d\n",int(O::EnterTransport),int(O::Unload),int(O::MoveUnload));
    observed();
    for(int op:{41,85}){
        int ship=op==41?125:11;
        for(int v:{0,1,2,3,4,5})runScenario(op,ship,0,1,v);
        runScenario(op,ship,7,1,0);runScenario(op,ship,0,ship==125?5:9,0);
    }
    runScenario(85,125,0,1,0);
    for(int n:{0,1})for(int v:{0,2,6})runScenario(86,11,0,n,v);
    for(int carrier:{42,69,125}){
        for(int count:{0,1})runScenario(86,carrier,0,count,0);
        if(carrier!=125)for(int variant:{0,3,4})runScenario(85,carrier,0,1,variant);
    }
    return 0;
}catch(std::exception& e){std::cerr<<e.what()<<"\n";return 1;}
