// Test103 retains test100 assertions except newly supported sight12..32.
#define EUD_AI96_NO_MAIN
#include "native_eud_ai96.cpp"
#undef EUD_AI96_NO_MAIN

static void open_vision100(const std::string& map,bool eud,unsigned profile=1,bool network=false,int viewer=0){
    close_game();open_archive(3,map);
    int races[8]={1,1,1,1,1,1,1,1},controllers[8]={1,network?1:0,0,0,0,0,0,0};
    configured_init(640,480,viewer,races,controllers,0,true,false,network,nullptr,false,false,true,nullptr,nullptr,0,profile,24);
    check96(g_campaign&&g_ui->game_st.eud_enabled95==eud,"Vision fixture EUD detection differs");
}
static void advance_vision100(){if(net_active&&!native_replay::is_active())tick96();else native_step();}
static void clear_vision100(){for(auto& t:g_ui->st.tiles){t.visible=255;t.explored=255;}}
static size_t seen_vision100(unsigned mask){size_t n=0;for(const auto& t:g_ui->st.tiles)if((uint8_t(~t.visible)&mask)==mask)++n;return n;}
static uint32_t status_vision100(unit_t* u){return g_ui->eud95_unit_pointer(u)+0x120u;}
static void direct_vision100(const std::string& map,bool eud){
    open_vision100(map,eud);auto& c=*g_campaign;auto* observer=find89(UnitTypes::Protoss_Observer,0);
    auto* neutral=find89(UnitTypes::Zerg_Overlord,11);check96(observer&&neutral,"Vision fixture units missing");
    check96(c.unit_can_detect(observer),"Baseline observer cannot detect");
    const uint32_t at=status_vision100(observer);
    for(unsigned bit=0;bit<8;++bit){
        c.blind_unit(observer,int(bit));uint32_t raw=0;
        check96(c.eud95_read_unit_dword(at,raw)&&uint8_t(raw>>24)==((1u<<(bit+1))-1u),"Optical-flare read collapsed player bitmask");
    }
    c.restore_unit(observer);check96(observer->blinded_by==0&&observer->parasite_flags==0,"Ordinary restoration left flags");
    const int countdown=c.st.update_tiles_countdown;
    const size_t images=range_size(observer->sprite->images);
    for(unsigned value=0;value<256;++value){
        const uint32_t next=(value<<24)|((255-value)<<8);
        uint32_t old=0,raw=0;check96(c.eud95_read_unit_dword(at,old),"Packed field read failed");
        check96(c.eud95_write_unit_dword(at,next,0xff00ff00u),"Raw vision mask write failed");
        check96(c.eud95_read_unit_dword(at,raw)&&raw==((old&0x00ff00ffu)|next),"Raw vision masks or neighbor bytes differ");
        check96(observer->parasite_flags==int(255-value)&&observer->blinded_by==int(value),"Native vision flags differ");
        check96(c.unit_can_detect(observer)==(value==0),"Blindness detector policy differs");
        check96(c.unit_sight_range(observer)==32*(value?2:observer->unit_type->sight_range),"Blindness sight policy differs");
        check96(c.unit_sight_range(observer,true)==32*observer->unit_type->sight_range,"Ignore-blindness getter changed");
        check96(c.st.update_tiles_countdown==countdown&&range_size(observer->sprite->images)==images,"Raw edit cast a spell or forced refresh");
    }
    uint32_t old=0;check96(c.eud95_read_unit_dword(at,old),"Packed state absent");
    for(uint32_t neighbor:{1u,0x10000u}){
        check96(!c.eud95_write_unit_dword(at,old^neighbor^0x80008000u,0xffffffffu),"Invalid adjacent field accepted");
        uint32_t after=0;check96(c.eud95_read_unit_dword(at,after)&&after==old,"Rejected mixed write partially committed");
    }
    check96(c.eud95_write_unit_dword(at,0,0xff00ff00u),"Clear masks failed");
    c.st.shared_vision[0]=1;c.st.shared_vision[1]=6;c.st.shared_vision[2]=4;
    check96(c.eud95_write_unit_dword(at,0x80000200u,0xff00ff00u),"Blind parasite edit failed");
    clear_vision100();c.refresh_unit_vision(observer);
    check96((c.tile_visibility(observer->position)&7)==7,"Parasite did not reveal to player and shared allies");
    check96(!(c.tile_visibility(observer->position+xy(160,0))&7),"Blinded observer retained long sight");
    check96((c.unit_calculate_detected_flags(observer)&7)==7,"Parasite failed native detection flags");
    const size_t short_sight=seen_vision100(7);
    check96(c.eud95_write_unit_dword(at,0,0xff000000u),"Clear blindness failed");
    clear_vision100();c.refresh_unit_vision(observer);
    check96((c.tile_visibility(observer->position+xy(160,0))&7)==7&&seen_vision100(7)>short_sight,"Clearing blindness did not restore sight");
    c.restore_unit(observer);clear_vision100();c.refresh_unit_vision(observer);
    check96(c.tile_visibility(observer->position)==1&&c.unit_can_detect(observer),"Restoration did not remove parasite and restore detection");
    for(unsigned owner=8;owner<12;++owner){
        c.set_unit_owner(neutral,int(owner),false);c.st.shared_vision[owner]=int(1u<<owner);
        check96(c.eud95_write_unit_dword(status_vision100(neutral),0x200u,0xff00u),"Neutral parasite write failed");
        clear_vision100();c.refresh_unit_vision(neutral);
        check96(c.tile_visibility(neutral->position)==6,"Neutral owner polluted parasite participant mask");
        check96(c.eud95_write_unit_dword(status_vision100(neutral),0,0xff00u),"Neutral parasite clear failed");
        clear_vision100();c.refresh_unit_vision(neutral);check96(seen_vision100(1)==0&&seen_vision100(2)==0,"Unparasited neutral revealed vision");
    }
    for(bool air:{false,true})for(int range:{0,2,11,12,255,-1})for(uint32_t mask:{0x100u,0x101u,0xfffu,0xffffffffu}){
        clear_vision100();c.reveal_sight_at(observer->position,range,int(mask),air);
        check96(seen_vision100(1)==0&&seen_vision100(2)==0,"High player mask was truncated into valid sight");
    }
    for(bool air:{false,true})for(unsigned mask=0;mask<256;++mask){
        clear_vision100();c.reveal_sight_at(observer->position,2,int(mask),air);
        check96(c.tile_visibility(observer->position)==mask,"Valid eight-player reveal mask changed");
    }
    for(int range:{33,255,-1})reject96([&]{c.reveal_sight_at(observer->position,range,1,true);},"Invalid sight range silently clamped or expanded");
    if(eud){
        c.eud95_initialize();observer=find89(UnitTypes::Protoss_Observer,0);
        c.eud95_write(at,0x40000200u,0xff00ff00u);
        check96(observer->blinded_by==64&&observer->parasite_flags==2&&c.eud95_read_shadow.empty(),"VM routed valid flags through read shadow");
        const uint32_t saved_word=c.eud95_read(at);const int before_blind=observer->blinded_by,before_parasite=observer->parasite_flags;
        c.eud95_write(at,saved_word-1u);
        check96(c.eud95_read(at)==saved_word-1u&&observer->blinded_by==before_blind&&observer->parasite_flags==before_parasite,"Legacy subtract reader mutated native flags");
        c.eud95_write(at,saved_word);check96(c.eud95_read_shadow.empty(),"Restored legacy reader retained shadow");
        c.eud95_write(at,saved_word^0x10001u^0x80008000u);
        check96(observer->blinded_by==before_blind&&observer->parasite_flags==before_parasite,"Mixed VM edit partially committed masks");
        reject96([&]{state_functions::execute_trigger_struct ets{};c.scenario_eud_triggers95(7,ets);},"Persistent unsupported neighbor edit survived pass");
        c.eud95_write(at,saved_word);check96(c.eud95_read_shadow.empty(),"Repairing neighbor edit did not restore shadow");
        for(auto* field:{&observer->parasite_flags,&observer->blinded_by}){
            const auto before=sync89();*field^=1;check96(sync89()!=before,"Vision mask missing from synchronization hash");*field^=1;
        }
        const auto before=sync89();observer->detected_flags^=1;check96(sync89()!=before,"Detected flags missing from synchronization hash");observer->detected_flags^=1;
    }
}
static void recorded_vision100(const std::string& map,unsigned profile,bool network,bool extended=false){
    open_vision100(map,true,profile,network);std::vector<uint64_t> hashes;std::vector<uint8_t> saved,at_save;
    auto* marine=find89(UnitTypes::Terran_Marine,0);check96(marine,"Missing movement unit");const auto start=marine->position;
    for(int frame=0;frame<480;++frame){
        if(frame==8){uint32_t id=g_ui->get_unit_id(marine).raw_value;g_ui->cmds.select(&id,1);g_ui->cmds.order(Orders::Move,xy(768,512),0,false);}
        advance_vision100();hashes.push_back(sync89());auto* observer=find89(UnitTypes::Protoss_Observer,0);
        check96(observer&&observer->index==0,"Authored target CUnit slot differs");
        const auto phase=g_campaign->deaths[0][125];
        if(extended&&phase>=1)check96(observer->unit_type->sight_range==12,"Authored sight12 DAT byte differs");
        if(extended&&phase>=2)check96(g_campaign->unit_sight_range(observer)==12*32,"Unblinded unit lost extended sight");
        if(phase==1)check96(observer->parasite_flags==2&&observer->blinded_by==128&&!g_ui->unit_can_detect(observer),"Authored blinded parasite phase differs");
        if(phase==2)check96(observer->parasite_flags==4&&observer->blinded_by==0&&g_ui->unit_can_detect(observer),"Authored unblind phase differs");
        if(phase==3)check96(observer->parasite_flags==0&&observer->blinded_by==0,"Authored cure phase differs");
        if(frame==119){
            check96(phase==1,"Blindness trigger did not execute");
            check96((g_ui->tile_visibility(observer->position)&7)==7&&!(g_ui->tile_visibility(observer->position+xy(160,0))&7),"Live blinded parasite sight differs");
            saved=network?net_save():save_game();at_save=world_bytes89();
        }
        if(frame==299)check96(phase==2&&(g_ui->tile_visibility(observer->position+xy(160,0))&5)==5,"Live unblind sight did not expand for parasite participant");
        if(frame==479)check96(phase==3&&!(g_ui->tile_visibility(observer->position)&6)&&(g_ui->tile_explored(observer->position)&6)==6,"Clearing parasite failed live fog or erased explored terrain");
    }
    check96(g_campaign->deaths[0][125]==3,"Complete authored vision sequence did not execute");
    check96(find89(UnitTypes::Terran_Marine,0)->position!=start,"Vision fixture ordinary movement did not run");
    const auto final=world_bytes89(),replay=native_replay::save();if(network)net_restore(saved);else restore_game(saved);compare_world89(at_save,"Vision save state differs");
    while(g_ui->st.current_frame<480){advance_vision100();check96(sync89()==hashes[g_ui->st.current_frame-1],"Vision saved continuation frame differs");}compare_world89(final,"Vision saved continuation world differs");
    for(int viewer=0;viewer<(network?2:1);++viewer){
        open_vision100(map,true,profile,network,viewer);native_replay::open(replay.data(),replay.size());native_replay::set_view(viewer);
        for(int frame=0;frame<480;++frame){advance_vision100();check96(sync89()==hashes[frame],"Vision replay viewpoint diverges");}
    }
}
#include "eud_hallucination103_checks.h"
int main(int argc,char** argv){try{
    std::cout<<std::unitbuf;check96(argc==3,"Usage native-eud-vision103 CORE FIXTURES");core89(argv[1]);const std::string folder=argv[2];
    direct_vision100(folder+"/vision100-ordinary.scx",false);direct_vision100(folder+"/vision100-eud.scx",true);
    hallucination_pixels103(folder+"/vision100-eud.scx");
    for(unsigned profile:{1u,2u})for(bool network:{false,true})recorded_vision100(folder+"/vision100-eud.scx",profile,network);
    for(unsigned profile:{1u,2u})for(bool network:{false,true})recorded_vision100(folder+"/vision103-eud-sight12.scx",profile,network,true);
    close_game();std::cout<<"RESULT {\"checks\":"<<checks96<<",\"rawPlayerMasks\":true,\"nativeSightDetection\":true,\"neutralParasites\":true,\"maskGuard\":true,\"sightBoundary0to32\":true,\"extendedSight12SaveReplay\":true,\"hallucinationPixels8Tilesets\":true,\"legacySubtractiveReaders\":true,\"atomicWrites\":true,\"saveContinuationFrames\":2880,\"replayFrames\":5760,\"sessionModes\":8}\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL after "<<checks96<<" checks: "<<e.what()<<'\n';return 1;}}
