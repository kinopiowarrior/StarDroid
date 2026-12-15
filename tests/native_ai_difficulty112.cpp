// Production CPU setup, original archive dispatch, save, lockstep and replay.
#define main integration89_main
#include "native_ums_integration89.cpp"
#undef main

static uint32_t tag112(const char* s){return uint32_t(uint8_t(s[0]))|(uint32_t(uint8_t(s[1]))<<8)|(uint32_t(uint8_t(s[2]))<<16)|(uint32_t(uint8_t(s[3]))<<24);}
static uint32_t expected112(int race,int difficulty,bool expansion){
    const char* suffix[4]={expansion?"LOx":"LOf",expansion?"MEx":"MED",expansion?"HIx":"HIf",expansion?"MCx":"MCu"};
    char name[5]={"ZTP"[race],suffix[difficulty][0],suffix[difficulty][1],suffix[difficulty][2],0};return tag112(name);
}
static void rehash112(std::vector<uint8_t>& bytes){auto value=native_save::hash_bytes(bytes.data(),bytes.size()-8);for(int i=0;i<8;i++)bytes[bytes.size()-8+i]=uint8_t(value>>(8*i));}
template<class F>static void reject112(F f,const char* why){bool rejected=false;try{f();}catch(const std::exception&){rejected=true;}need89(rejected,why);}
static void setup112(int race,int difficulty,bool expansion,bool network=false,bool computer=true){
    close_game();open_archive(3,"app/src/main/assets/native/weave.scx");
    int races[]={1,race,1,1,1,1,1,1},controllers[]={1,computer?2:0,0,0,0,0,0,0};
    configured_init(640,480,0,races,controllers,difficulty,expansion,false,network);
    if(!computer){need89(!g_campaign,"Practice game unexpectedly created an AI runtime");return;}
    need89(g_campaign&&g_campaign->melee_ai&&g_campaign->melee_ai_level==difficulty,"Native launch lost CPU policy");
    need89(g_campaign->original_ai112()==(difficulty==3)&&g_campaign->custom_melee_ai112()==(difficulty<3),"Original aliased enhanced difficulty");
    if(computer){need89(g_campaign->threads.size()==1&&g_campaign->threads[0].id==expected112(race,difficulty,expansion),"Native launch selected wrong imported script");need89(g_campaign->ai_error.empty(),"Selected imported script unavailable");}
}
static void roundtrip112(int race,int difficulty,bool expansion){
    setup112(race,difficulty,expansion);int frames=difficulty==3?2400:480;
    auto first=sync89();auto initial=world_bytes89();std::vector<uint64_t> hashes;hashes.push_back(first);
    for(int frame=0;frame<frames;frame++){native_step();hashes.push_back(sync89());}
    need89(g_ui->st.current_frame==frames&&g_campaign->ai_error.empty(),"CPU script failed during normal simulation");
    need89(g_campaign->towns[1].active,"Imported script did not activate AI town");
    if(difficulty==3){
        need89(g_campaign->towns[1].built+g_campaign->towns[1].trained>0,"Original did not execute real build/production requests");
        need89(std::none_of(g_campaign->towns[1].builds.begin(),g_campaign->towns[1].builds.end(),[](const auto& r){return r.priority>=300;}),"Original injected custom hero requests");
    }
    auto saved=save_game();auto replay=native_replay::save();auto state=world_bytes89();
    auto parsed=native_replay::parse(replay.data(),replay.size());need89(parsed.rules.difficulty==difficulty&&parsed.frames==frames,"Replay footer lost CPU difficulty");
    auto changed=replay;changed[parsed.classicSize+32]=4;rehash112(changed);reject112([&]{native_replay::parse(changed.data(),changed.size());},"Replay accepted invalid difficulty4");
    g_campaign->melee_ai_level=(difficulty+1)%4;need89(sync89()!=hashes.back(),"Lockstep hash ignored differing difficulty");
    reject112([&]{restore_game(saved);},"Save header accepted wrong CPU difficulty");g_campaign->melee_ai_level=difficulty;compare_world89(state,"Rejected restore changed game state");
    for(int frame=0;frame<120;frame++)native_step();auto continued=sync89();restore_game(saved);compare_world89(state,"CPU save restore changed simulation");
    need89(g_campaign->melee_ai_level==difficulty,"CPU save restore lost difficulty");for(int frame=0;frame<120;frame++)native_step();need89(sync89()==continued,"CPU save continuation diverged");
    native_replay::open(replay.data(),replay.size());need89(g_campaign->melee_ai_level==difficulty,"Replay startup lost CPU difficulty");
    need89(g_campaign->threads.size()==1&&g_campaign->threads[0].id==expected112(race,difficulty,expansion),"Replay selected wrong imported script");
    need89(sync89()==first,"Initial replay policy/world differs");compare_world89(initial,"Initial replay world differs");
    for(int frame=1;frame<=frames;frame++){native_step();need89(sync89()==hashes[frame],"Replay CPU simulation diverged");}
    native_replay::seek(frames/2);int pumps=0;while(native_replay::seeking){native_replay::pump_seek();need89(++pumps<1000,"CPU replay seek did not converge");}
    need89(g_ui->st.current_frame==frames/2&&sync89()==hashes[frames/2]&&g_campaign->melee_ai_level==difficulty,"Replay seek lost CPU policy/continuation");
    std::cout<<"PASS CPU policy race="<<race<<" difficulty="<<difficulty<<" expansion="<<expansion<<" frames="<<frames<<" original="<<(difficulty==3)<<" save/replay/seek/hash\n";
}
static void scenario112(const std::string& map){
    std::vector<uint64_t> baseline;
    for(int difficulty=0;difficulty<4;difficulty++){
        close_game();open_archive(3,map);int races[]={1,1,1,1,1,1,0,1},controllers[]={1,0,0,0,0,0,2,0};
        configured_init(640,480,0,races,controllers,difficulty,true,false,false,nullptr,false,false,true);
        need89(!g_campaign->melee_ai&&g_campaign->original_ai112()&&!g_campaign->custom_melee_ai112(),"UMS failed original map-authored policy");
        need89(g_campaign->threads.empty(),"UMS auto-started difficulty script");
        for(int frame=0;frame<120;frame++){native_step();if(!difficulty)baseline.push_back(sync89());else need89(sync89()==baseline[frame],"UMS behavior depended on CPU selection");}
        auto saved=save_game();g_campaign->melee_ai_level=(difficulty+1)%4;restore_game(saved);need89(g_campaign->original_ai112(),"UMS save required irrelevant CPU selection");
        g_campaign->ai_start(6,tag112("ZMCu"),0);need89(g_campaign->ai_error.empty()&&!g_campaign->threads.empty()&&g_campaign->threads.back().id==tag112("ZMCu"),"UMS failed explicit map-authored AI script");
    }
    std::cout<<"PASS UMS CPU independence: all4 settings, actual triggers, save and map-authored script dispatch\n";
}
int main(int argc,char** argv){try{
    std::cout.setf(std::ios::unitbuf);need89(argc==3,"Usage: native-ai-difficulty112 CORE_MPQ_DIR UMS_FIXTURE");core89(argv[1]);
    for(int race=0;race<3;race++)for(int difficulty=0;difficulty<4;difficulty++)for(bool expansion:{false,true})roundtrip112(race,difficulty,expansion);
    setup112(1,3,true,true);auto h=net_hash();g_campaign->melee_ai_level=2;need89(net_hash()!=h,"Network initial hash ignored Original policy");g_campaign->melee_ai_level=3;
    setup112(1,3,true,false,false);need89(native_replay::recording.difficulty==3&&!g_campaign,"Practice game lost selected policy");
    int races[]={1,1,1,1,1,1,1,1},controllers[]={1,2,0,0,0,0,0,0};for(int bad:{-1,4,255})reject112([&]{configured_init(640,480,0,races,controllers,bad,true,false,false);},"Native setup accepted invalid difficulty");
    close_game();open_archive(3,"app/src/main/assets/native/weave.scx");g_skirmish_expansion=true;g_terran_ai_level=2;
    mp_slot legacy_slot{0,race_t::zerg};init_game(640,480,0,&legacy_slot,1,false,1);
    need89(g_campaign&&g_campaign->ai_error.empty()&&g_campaign->threads.size()==1&&g_campaign->threads[0].id==tag112("THIx"),"Legacy unassigned computer slot lost Terran script fallback");
    scenario112(argv[2]);close_game();std::cout<<"PASS "<<checks89<<" native CPU difficulty112 checks\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';if(g_campaign)std::cerr<<"AI ERROR: "<<g_campaign->ai_error<<'\n';return 1;}}
