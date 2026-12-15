// Retained save/replay fixture;101 preserves metadata-length offset239 and appends archive content hash/bytes.
// Save migration, EUD rewind, command admission, deterministic replay.
#include "../native/runtime.cpp"
#include <fstream>
#include <iostream>
#include <iterator>
#include <sstream>
using namespace bwgame;
static unsigned checks95=0;
static void need95(bool ok,const char* why){++checks95;if(!ok)throw std::runtime_error(why);}
static std::vector<uint8_t> file95(const std::string& path){std::ifstream in(path,std::ios::binary);need95(bool(in),"Cannot open fixture");return std::vector<uint8_t>(std::istreambuf_iterator<char>(in),{});}
static void map95(const std::string& path){
    close_game();open_archive(3,path);int races[8]={1,1,1,1,1,1,1,1},controllers[8]={1,0,0,0,0,0,0,0};
    auto chk=read_asset(3,"staredit/scenario.chk");
    for(size_t at=0;at+8<=chk.size();) {
        uint32_t n=native_replay::u32(chk.data()+at+4);if(n>chk.size()-at-8)break;
        if(n>=8&&!memcmp(chk.data()+at,"OWNR",4))for(int p=1;p<8;++p)if(chk[at+8+p]==1||chk[at+8+p]==5)controllers[p]=2;
        at+=8+n;
    }
    configured_init(640,480,0,races,controllers,2,true,false,false,nullptr,false,false,true);
}
static uint64_t sync95(){bool old=net_active;net_active=true;uint64_t h=net_hash();net_active=old;return h;}
static std::vector<uint8_t> world95(){std::vector<uint8_t> bytes;native_save::Codec c(false,bytes,g_ui->st);c.world();c.fields(g_campaign->deaths,g_campaign->kills,g_campaign->scores,g_campaign->switches,g_campaign->countdown_ms);return bytes;}
template<class F>static void rejects95(F&& f,const char* why){bool bad=false;try{f();}catch(const std::exception&){bad=true;}need95(bad,why);}
static void legacy95(const std::string& map,const std::string& save){
    map95(map);auto bytes=file95(save);need95(bytes.size()>16&&bytes[8]==7,"Independent fixture is not schema7");
    g_campaign->transports_off95.fill(true);restore_game(bytes);
    for(bool disabled:g_campaign->transports_off95)need95(!disabled,"Schema7 migration retained future transport-manager disable state");
    std::ifstream expected(save+".continuation");need95(bool(expected),"Missing independent continuation");
    for(int i=0;i<241;++i){int frame,minerals,gas,countdown;uint64_t checksum;need95(bool(expected>>frame>>checksum>>minerals>>gas>>countdown),"Truncated independent continuation");
        need95(g_ui->st.current_frame==frame&&sim_checksum(g_ui->st)==checksum&&g_ui->st.current_minerals[0]==minerals&&g_ui->st.current_gas[0]==gas&&g_campaign->countdown_ms==countdown,"Schema7 continuation differs from unchanged94");
        if(i<240)native_step();}
    need95(!g_ui->st.eud95.initialized&&g_ui->st.eud95.strings.empty(),"Legacy save invented EUD state");
    auto upgraded=save_game();need95(upgraded[8]==8,"New save did not use schema8");
    auto before=world95();restore_game(upgraded);need95(before==world95(),"Ordinary schema8 roundtrip changed world");
    auto copy=copy_state(g_ui->st);need95(sim_checksum(copy)==sim_checksum(g_ui->st),"Ordinary state copier changed simulation");
    std::cout<<"PASS independent schema7 import,240-frame exact native continuation and schema8 upgrade\n";
}
static void admission95(){
    for(unsigned width:{2u,4u}) {
        std::vector<uint8_t> protected_strings(width*2,255);
        native_replay::validate_strings(protected_strings.data(),protected_strings.size(),width,true);
        ++checks95; // Advertised 65,535/4,294,967,295 never controls allocation.
        rejects95([&]{native_replay::validate_strings(protected_strings.data(),protected_strings.size(),width);},"Ordinary replay accepted a protected inflated string count");
        // The native protected-map loader ignores a trailing STR copy too
        // short to hold its count; ordinary replay tables remain strict.
        native_replay::validate_strings(protected_strings.data(),width-1,width,true);++checks95;
        rejects95([&]{native_replay::validate_strings(protected_strings.data(),width-1,width);},"Ordinary replay accepted a missing string count");
        std::fill(protected_strings.begin(),protected_strings.begin()+width,0);protected_strings[0]=1;
        native_replay::validate_strings(protected_strings.data(),protected_strings.size(),width,true);++checks95;
        rejects95([&]{native_replay::validate_strings(protected_strings.data(),protected_strings.size(),width);},"Ordinary replay accepted an invalid string offset");
        std::fill(protected_strings.begin()+width,protected_strings.end(),0);protected_strings[width]=uint8_t(width*2);
        protected_strings.push_back('X');
        native_replay::validate_strings(protected_strings.data(),protected_strings.size(),width,true);++checks95;
        rejects95([&]{native_replay::validate_strings(protected_strings.data(),protected_strings.size(),width);},"Ordinary replay accepted an unterminated map string");
    }
    {
        // Overlapping valid offsets must not multiply a small source into an
        // unbounded decoded table, even under protected EUD semantics.
        const unsigned count=4096,offset=4+count*4;
        std::vector<uint8_t> amplified(offset+16384,'X');
        auto put=[&](unsigned at,uint32_t value){for(unsigned i=0;i<4;++i)amplified[at+i]=uint8_t(value>>(8*i));};
        put(0,count);for(unsigned i=0;i<count;++i)put(4+i*4,offset);amplified.back()=0;
        rejects95([&]{native_replay::validate_strings(amplified.data(),amplified.size(),4,true);},"Protected replay bypassed the aggregate string allocation budget");
        native_replay::Parsed malformed;malformed.map={'S','T','R',' ',100,0,0,0,255,255};
        rejects95([&]{native_replay::each_map_chunk(malformed,[](const uint8_t*,const uint8_t*,size_t){});},"Protected replay accepted a truncated gameplay section");
    }
    for(const std::vector<uint8_t>& v:{std::vector<uint8_t>{3,0,206,90,1},{3,0,206,90,0},{5,0,207,0,1,0,2},{2,0,208,90},{1,0,209}})net_validate(v.data(),v.size());
    for(const std::vector<uint8_t>& v:{std::vector<uint8_t>{3,0,206,90,2},{2,0,206,90},{4,0,207,0,1,0},{1,0,208},{2,0,209,0}})rejects95([&]{net_validate(v.data(),v.size());},"Malformed EUD network input accepted");
    native_replay::Parsed p;p.rules.present=true;p.use_map_settings=true;p.frames=1;p.controllers[0]=player_t::controller_occupied;p.races[0]=1;
    auto replay=[&](std::initializer_list<uint8_t> op){p.actions={1,0,0,0,uint8_t(op.size()+1),0};p.actions.insert(p.actions.end(),op);native_replay::validate_actions(p);};
    replay({206,90,1});replay({207,0,1,0,2});replay({208,90});replay({209});
    rejects95([&]{replay({206,90,2});},"Invalid EUD replay key accepted");
    rejects95([&]{replay({207,0,1,0});},"Truncated EUD replay camera accepted");
    p.rules.present=false;rejects95([&]{replay({208,90});},"Classic replay admitted EUD command without footer");
    std::cout<<"PASS bounded EUD network/replay commands and required native footer\n";
}
static void snapshot95(const std::string& map){
    map95(map);need95(g_ui->game_st.eud_enabled95,"Fixture lacks EUD runtime");need95(g_ui->st.units_container.allocation_limit==1700,"EUD CUnit addresses did not retain classic capacity");
    const auto initial_flingy=g_ui->game_st.flingy_types.vec[9].top_speed;
    need95(initial_flingy.raw_value!=3913,"Authored Flingy fixture duplicates its initial value");
    {
        // Location name bytes are executable fake-trigger memory in legacy
        // compiled maps, so a divergence must be visible before it propagates.
        need95(!g_ui->st.locations.empty(),"Missing location hash fixture");
        auto& name=g_ui->st.locations.back().string_index;const auto old=name;const auto hash=sync95();
        name^=1;need95(sync95()!=hash,"EUD location-name memory omitted from lockstep hash");name=old;
        const auto available=g_ui->st.supply_available[0][0],maximum=g_ui->st.eud_supply_max95[0][0];
        const auto old_view=native_replay::viewpoint,old_race=native_replay::playing.races[0];
        native_replay::viewpoint=0;native_replay::playing.races[0]=0;
        g_ui->st.supply_available[0][0]=fp1::integer(350);g_ui->st.eud_supply_max95[0][0]=fp1::integer(300);
        std::istringstream info(native_replay::resources());std::vector<int> fields;int field;
        while(info>>field)fields.push_back(field);
        need95(fields.size()==11&&fields[3]==300&&fields[6]==300,"Replay HUD ignored EUD supply maximum");
        g_ui->st.supply_available[0][0]=available;g_ui->st.eud_supply_max95[0][0]=maximum;
        native_replay::viewpoint=old_view;native_replay::playing.races[0]=old_race;
    }
    auto before_copy=world95();rejects95([&]{auto copied=copy_state(g_ui->st);(void)copied;},"EUD state copier silently shared mutable DAT");need95(before_copy==world95(),"Rejected EUD shallow copy altered live state");
    g_ui->st.eud_owner_aux95[0][0]=0x80000000u;g_ui->st.eud_supply_max95[0][0]=fp1::from_raw(600);
    auto zero=save_game();need95(!g_ui->st.eud95.initialized,"Framezero snapshot unexpectedly initialized VM");
    const auto initial_world=world95();g_ui->st.eud95.bullet_count_bias=1;auto invalid_initial=save_game();g_ui->st.eud95.bullet_count_bias=0;
    rejects95([&]{restore_game(invalid_initial);},"Uninitialized EUD snapshot accepted an authored bullet counter");
    need95(world95()==initial_world,"Rejected uninitialized EUD state changed the live world");
    {
        // VM initialization is independent of the pending first local camera
        // capture; restoring must preserve both sides of that distinction.
        g_campaign->eud95_initialize();need95(!g_campaign->eud95_camera_baseline_valid,"VM initialization unexpectedly consumed the local camera capture");
        auto initialized=save_game();xy first,again;
        need95(g_campaign->eud95_collect_camera95(first),"Initial camera collection was not pending");
        restore_game(initialized);
        need95(g_campaign->eud95_collect_camera95(again)&&again==first,"Initialized framezero restore lost its pending camera capture");
        restore_game(zero);
    }
    std::vector<uint8_t> first_frame;
    for(int i=0;i<32;++i){
        if(i==8){const uint8_t bytes[]={3,0,206,90,1};g_ui->outgoing.insert(g_ui->outgoing.end(),bytes,bytes+sizeof bytes);}
        if(i==12){g_ui->center_on(xy(640,840));const uint8_t bytes[]={5,0,207,64,1,128,2};g_ui->outgoing.insert(g_ui->outgoing.end(),bytes,bytes+sizeof bytes);}
        if(i==20){const uint8_t bytes[]={2,0,208,81};g_ui->outgoing.insert(g_ui->outgoing.end(),bytes,bytes+sizeof bytes);}
        native_step();
        if(i==0)first_frame=world95();
    }
    need95(g_ui->st.eud95.initialized&&g_ui->st.eud95.strings.size()==8*1024*1024,"EUD8MB program memory not loaded");
    auto early=save_game();need95(early.size()<20*1024*1024,"Packed EUD memory inflated save size");
    need95(g_ui->st.eud_keys95[0][90]&&g_ui->st.eud_key_pulses95[0][81]>uint32_t(g_ui->st.current_frame),"Snapshot input fixture did not hold/pulse keys");
    need95(g_ui->st.eud_cameras95[0]==xy(320,640),"Snapshot input fixture camera command did not apply");
    need95(g_ui->get_unit_type(UnitTypes::Terran_Marine)->hitpoints==fp8::integer(250),"Initial fixture DAT mismatch");
    need95(g_ui->game_st.map_strings[0].substr(0,4)=="Star","Initial string mismatch");
    for(int i=0;i<96;++i)native_step();
    need95(g_ui->get_unit_type(UnitTypes::Terran_Marine)->hitpoints==fp8::integer(500),"EUD DAT change did not execute");
    need95(g_ui->game_st.flingy_types.vec[9].top_speed.raw_value==3913,"Authored Flingy DAT change did not execute");
    need95(g_ui->game_st.map_strings[0].substr(0,4)=="LATE","EUD text change did not execute");
    auto future=world95();auto expected=sync95();restore_game(early);
    need95(g_ui->get_unit_type(UnitTypes::Terran_Marine)->hitpoints==fp8::integer(250),"Rewind retained future DAT value");
    need95(g_ui->game_st.flingy_types.vec[9].top_speed==initial_flingy,"Rewind retained future Flingy DAT value");
    need95(g_ui->game_st.map_strings[0].substr(0,4)=="Star","Rewind retained future string value");
    for(int i=0;i<96;++i)native_step();need95(world95()==future&&sync95()==expected,"EUD exact save continuation diverged");
    auto valid=save_game();
    {
        const auto original_hash=sync95();g_campaign->transports_off95[0]=true;
        need95(sync95()!=original_hash,"AI transport-control state omitted from lockstep hash");
        g_campaign->transports_off95[7]=true;auto disabled=save_game();g_campaign->transports_off95.fill(false);
        restore_game(disabled);
        for(unsigned owner=0;owner<8;++owner)need95(g_campaign->transports_off95[owner]==(owner==0||owner==7),"AI transport-control state lost its player identity on restore");
        restore_game(valid);
        for(bool off:g_campaign->transports_off95)need95(!off,"Rewind retained future AI transport-control state");
    }
    {
        const auto* type=g_ui->get_unit_type(UnitTypes::Terran_Marine);
        const unsigned index=unsigned(FlingyTypes(type->flingy));
        const auto* pointer=&g_ui->game_st.flingy_types.vec[index];
        const auto original=pointer->top_speed;
        const auto immutable=g_ui->global_st.flingy_types.vec[index].top_speed;
        const uint32_t address=0x6c9ef8u+index*4;
        const auto signature=native_save::assets_signature(*g_ui,g_campaign);
        auto* marine=g_ui->create_initial_unit(type,xy(1280,1408),0);
        need95(marine&&marine->flingy_type==pointer,"Live Marine Flingy pointer escaped the per-map table");
        const auto id=g_ui->get_unit_id(marine);
        const auto before=sync95();
        g_campaign->eud95_write(address,uint32_t(original.raw_value)+512u);
        need95(g_ui->st.eud95.dat_overrides.at(address)==uint32_t(original.raw_value)+512u&&sync95()!=before,"Flingy overlay missing from snapshot/hash state");
        const auto overlay_hash=sync95();g_ui->st.eud95.dat_overrides.at(address)^=1u;
        need95(sync95()!=overlay_hash,"Flingy overlay bytes omitted from lockstep hash");g_ui->st.eud95.dat_overrides.at(address)^=1u;
        need95(native_save::assets_signature(*g_ui,g_campaign)==signature&&g_ui->global_st.flingy_types.vec[index].top_speed==immutable,"Flingy overlay changed the immutable asset baseline");
        auto modified=save_game();g_campaign->eud95_write(address,uint32_t(original.raw_value)+1024u);restore_game(modified);
        marine=g_ui->get_unit(id);
        need95(pointer==&g_ui->game_st.flingy_types.vec[index]&&pointer->top_speed.raw_value==original.raw_value+512
               &&type->flingy==pointer&&marine&&marine->flingy_type==pointer,"Flingy restore moved backing data or misrebased a live unit reference");
        restore_game(valid);need95(pointer->top_speed==original&&type->flingy==pointer,"Flingy restore retained a discarded future overlay");
        const uint32_t movement=0x6c9858u+index,word=movement&~3u,shift=(movement&3u)*8;
        const uint32_t original_word=g_campaign->eud95_read(word);
        const auto stable=world95();const auto old_overlays=g_ui->st.eud95.dat_overrides;
        g_ui->st.eud95.dat_overrides[word]=(original_word&~(255u<<shift))|(255u<<shift);
        auto invalid=save_game();g_ui->st.eud95.dat_overrides=old_overlays;
        rejects95([&]{restore_game(invalid);},"Invalid saved Flingy movement mode accepted");
        need95(world95()==stable&&pointer->top_speed==original&&g_ui->global_st.flingy_types.vec[index].top_speed==immutable,"Rejected Flingy overlay altered map/global data");
        auto& baseline=const_cast<global_state&>(g_ui->global_st).flingy_types.vec[index].top_speed;
        baseline=fp8::from_raw(immutable.raw_value+1);
        rejects95([&]{restore_game(valid);},"Flingy baseline mismatch was omitted from EUD asset identity");
        baseline=immutable;need95(world95()==stable,"Rejected Flingy baseline mismatch changed live state");
    }
    g_campaign->eud95_read_shadow[0x57f23cu]={uint32_t(g_ui->st.current_frame),0};
    rejects95([&]{(void)save_game();},"Incomplete EUD destructive read was saved without its transient state");
    restore_game(valid);need95(g_campaign->eud95_read_shadow.empty(),"Valid restore retained an incomplete EUD read from the discarded world");
    g_campaign->eud95_camera_dirty[0]=true;
    rejects95([&]{(void)save_game();},"Incomplete EUD camera update was saved without its transient state");
    restore_game(valid);need95(!g_campaign->eud95_camera_dirty[0],"Valid restore retained an incomplete EUD camera update from the discarded world");
    {
        const auto stable=world95();const bool was_network=net_active;
        ++g_ui->st.current_frame;auto incomplete=save_game();--g_ui->st.current_frame;
        net_active=true;rejects95([&]{net_restore(incomplete);},"Incomplete multiplayer turn was restored");
        need95(world95()==stable,"Rejected incomplete multiplayer save altered the live world");
        g_ui->st.eud_cameras95[1]=xy(320,640);native_save::HostState host_state;
        auto host=native_save::save(*g_ui,g_campaign,host_state);g_ui->my_player=1;
        net_restore(host);need95(g_ui->my_player==1&&g_ui->screen_pos==xy(640-int(g_ui->view_width)/2,840-int(g_ui->camera_height())/2),"Guest EUD restore replaced the recorded camera with a starting location");
        xy guest_camera;need95(!g_campaign->eud95_collect_camera95(guest_camera),"Guest camera projection generated spurious local input");
        net_active=was_network;restore_game(valid);
    }
    {
        g_campaign->eud95_note_camera95();g_ui->center_on(xy(800,1000));
        auto pending=save_game();xy expected,actual;
        need95(g_campaign->eud95_collect_camera95(expected),"Pending local camera pan fixture did not move");
        restore_game(pending);
        need95(g_campaign->eud95_collect_camera95(actual)&&actual==expected,"Same-local restore consumed a pending camera pan");
        const bool was_network=net_active;net_active=true;net_restore(pending);
        need95(g_campaign->eud95_collect_camera95(actual)&&actual==expected,"Same-local multiplayer restore consumed a pending camera pan");
        net_active=was_network;restore_game(valid);
        g_ui->st.eud_cameras95[0]=xy(1408,1648);g_campaign->eud95_project_camera95(0);
        auto edge=save_game();g_ui->center_on(xy(800,1000));restore_game(edge);
        need95(!g_campaign->eud95_collect_camera95(actual)&&g_ui->st.eud_cameras95[0]==xy(1408,1648),"Restored authored edge camera generated spurious local input");
        const auto stable_hash=sync95();g_campaign->eud95_camera_baseline_origin.x^=8;
        need95(sync95()==stable_hash,"Local camera collector presentation leaked into lockstep hash");
        restore_game(valid);
    }
    {
        auto& buttons=g_ui->st.eud95.button_words;const uint64_t original_hash=sync95();
        buttons[0x5187e8u]=0;buttons[0x5187ecu]=0;buttons[0x5187f0u]=0xffff;
        need95(sync95()!=original_hash,"Custom EUD button table omitted from lockstep hash");
        auto disabled=save_game();buttons.clear();restore_game(disabled);
        need95(buttons.size()==3&&buttons.at(0x5187e8u)==0&&buttons.at(0x5187f0u)==0xffff,"Custom EUD button table was lost while restoring");
        restore_game(valid);const auto stable=world95();
        buttons[0x12345678u]=1;auto invalid_button=save_game();buttons.clear();
        rejects95([&]{restore_game(invalid_button);},"Unknown saved EUD button table address accepted");
        need95(world95()==stable,"Rejected EUD button table altered the live world");
        buttons[0x5187e8u]=1;buttons[0x5187ecu]=0;invalid_button=save_game();buttons.clear();
        restore_game(invalid_button);
        need95(buttons.at(0x5187e8u)==1&&buttons.at(0x5187ecu)==0,"Inactive raw button pointer did not round-trip");
        rejects95([&]{g_campaign->eud98_button_span_for98(g_ui->st.eud95,0);},"Selected invalid button pointer was consumed");
        restore_game(valid);need95(world95()==stable,"Button rewind altered native world");
    }
    {
        uint32_t original=0;need95(g_campaign->eud95_read_requirement_word95(0x660a70u,original)&&(original&0xffffu),"Missing Marine requirement baseline");
        const uint64_t original_hash=sync95();
        need95(g_campaign->eud95_write_requirement_word95(0x660a70u,0,0xffffu),"Cannot disable authored requirement list");
        need95(sync95()!=original_hash,"EUD requirement table omitted from lockstep hash");
        auto disabled=save_game();g_ui->st.eud95.requirement_words.clear();restore_game(disabled);
        uint32_t restored=0;need95(g_campaign->eud95_read_requirement_word95(0x660a70u,restored)&&!(restored&0xffffu),"Saved EUD requirement override was lost");
        restore_game(valid);const auto stable=world95();
        g_ui->st.eud95.requirement_words[0x12345678u]=1;auto invalid_requirement=save_game();g_ui->st.eud95.requirement_words.clear();
        rejects95([&]{restore_game(invalid_requirement);},"Unknown saved EUD requirement address accepted");
        need95(world95()==stable,"Rejected EUD requirement table altered the live world");
        auto& expansion=const_cast<game_state&>(g_ui->game_st).eud_expansion95;const bool expected_expansion=expansion;expansion=!expansion;
        rejects95([&]{restore_game(valid);},"EUD snapshot accepted with different expansion requirement semantics");
        expansion=expected_expansion;need95(world95()==stable,"Rejected EUD expansion mismatch altered the live world");
    }
    auto* ling=g_ui->create_initial_unit(g_ui->get_unit_type(UnitTypes::Zerg_Zergling),xy(1280,1408),0);
    need95(ling!=nullptr,"Cannot create upgraded-unit save fixture");auto ling_id=g_ui->get_unit_id(ling);
    const uint32_t speed=0x58d2b0u+uint32_t(UpgradeTypes::Metabolic_Boost),cooldown=0x58d2b0u+uint32_t(UpgradeTypes::Adrenal_Glands);
    auto upgrade=[&](uint32_t address,uint32_t value){const unsigned shift=(address&3u)*8;g_campaign->eud95_write(address&~3u,value<<shift,255u<<shift);};
    upgrade(speed,1);upgrade(cooldown,1);auto boosted=save_game();
    upgrade(speed,0);upgrade(cooldown,0);auto downgraded=save_game();
    restore_game(boosted);ling=g_ui->get_unit(ling_id);need95(ling&&g_ui->u_speed_upgrade(ling)&&g_ui->u_cooldown_upgrade(ling),"Saved EUD upgrade restoration lost derived unit flags");
    restore_game(downgraded);ling=g_ui->get_unit(ling_id);need95(ling&&!g_ui->u_speed_upgrade(ling)&&!g_ui->u_cooldown_upgrade(ling),"Saved EUD downgrade retained derived unit flags");
    restore_game(valid);
    const uint32_t relocated_base=bwgame::campaign_ui::eud95_string_base+1024;
    g_campaign->eud95_write(relocated_base,0x00040001u);
    g_campaign->eud95_write(relocated_base+4,0x46494853u); // SHIF
    g_campaign->eud95_write(relocated_base+8,0x00444554u); // TED\0
    g_campaign->eud95_write(0x5993d4u,relocated_base);
    auto relocated=save_game();g_campaign->eud95_write(relocated_base+4,0x45545546u);restore_game(relocated);
    need95(g_ui->st.eud95.str_pointer==relocated_base&&g_ui->game_st.map_strings.size()==1&&g_ui->game_st.map_strings[0]=="SHIFTED","Saved relocated STR pointer decoded from the wrong base");
    restore_game(valid);
    auto old=g_ui->st.eud95.scratch;g_ui->st.eud95.scratch[0x12345678]=1;auto invalid=save_game();g_ui->st.eud95.scratch=old;
    auto stable=world95();auto datum=g_ui->get_unit_type(UnitTypes::Terran_Marine)->hitpoints;auto title=g_ui->game_st.map_strings[0];
    rejects95([&]{restore_game(invalid);},"Unknown saved EUD scratch address accepted");
    need95(stable==world95()&&datum==g_ui->get_unit_type(UnitTypes::Terran_Marine)->hitpoints&&title==g_ui->game_st.map_strings[0],"Rejected EUD save altered live state");
    auto oldDat=g_ui->st.eud95.dat_overrides;g_ui->st.eud95.dat_overrides[0x12345678]=0xffffffffu;invalid=save_game();g_ui->st.eud95.dat_overrides=oldDat;
    rejects95([&]{restore_game(invalid);},"Unknown saved EUD DAT address accepted");need95(stable==world95()&&datum==g_ui->get_unit_type(UnitTypes::Terran_Marine)->hitpoints,"Rejected DAT overlay changed live state");
    invalid=valid;invalid.back()^=1;rejects95([&]{restore_game(invalid);},"Damaged save checksum accepted");need95(stable==world95(),"Bad checksum altered live state");
    g_ui->st.eud95.memory_hash^=1;invalid=save_game();g_ui->st.eud95.memory_hash^=1;
    rejects95([&]{restore_game(invalid);},"Mismatched EUD memory hash accepted");need95(stable==world95(),"Bad EUD memory hash altered live state");
    auto oldPointer=g_ui->st.eud95.str_pointer;g_ui->st.eud95.str_pointer=0;invalid=save_game();g_ui->st.eud95.str_pointer=oldPointer;
    rejects95([&]{restore_game(invalid);},"Invalid saved STR pointer accepted");need95(stable==world95(),"Bad STR pointer altered live state");
    restore_game(zero);need95(!g_ui->st.eud95.initialized&&g_ui->st.eud95.strings.empty(),"Framezero rewind retained VM memory");
    need95(g_ui->st.eud_owner_aux95[0][0]==0x80000000u&&g_ui->st.eud_supply_max95[0][0].raw_value==600,"Framezero snapshot lost authored owner/supply projection before VM initialization");
    need95(!g_ui->st.eud_keys95[0][90]&&!g_ui->st.eud_key_pulses95[0][81],"Framezero rewind retained future key input");
    need95(g_ui->get_unit_type(UnitTypes::Terran_Marine)->hitpoints==fp8::integer(250)&&g_ui->game_st.map_strings[0].substr(0,4)=="Star","Framezero rewind retained EUD game data");
    need95(g_ui->game_st.flingy_types.vec[9].top_speed==initial_flingy,"Framezero rewind retained authored Flingy data");
    native_step();need95(world95()==first_frame,"Framezero rewind changed the first input/camera collection or trigger pass");
    {
        // Map transitions allocate a new world but may share archive tables.
        // The second world must start with original DAT data, not overlays.
        auto game=std::make_unique<game_state>();auto state=std::make_unique<bwgame::state>();
        state->global=g_ui->st.global;state->game=game.get();game_load_functions loader(*state);
        auto chk=g_ui->rep_map;loader.load_map_data(chk.data(),chk.size(),{},false);
        const auto initial=game->flingy_types.vec[9].top_speed;
        need95(initial==g_ui->global_st.flingy_types.vec[9].top_speed,"Fresh map inherited Flingy changes from another world");
        game->flingy_types.vec[9].top_speed=fp8::from_raw(initial.raw_value+512);
        auto next_game=std::make_unique<game_state>();auto next_state=std::make_unique<bwgame::state>();
        next_state->global=state->global;next_state->game=next_game.get();game_load_functions next_loader(*next_state);
        next_loader.load_map_data(chk.data(),chk.size(),{},false);
        need95(next_game->flingy_types.vec[9].top_speed==initial&&g_ui->global_st.flingy_types.vec[9].top_speed==initial
               &&game->flingy_types.vec[9].top_speed.raw_value==initial.raw_value+512,"New map retained or altered another world's Flingy changes");
        const auto* marine=next_loader.get_unit_type(UnitTypes::Terran_Marine);
        need95(marine->flingy==&next_game->flingy_types.vec[unsigned(FlingyTypes(marine->flingy))],"Fresh map unit DAT points outside its Flingy table");
        for(const auto& weapon:next_game->weapon_types.vec)need95(weapon.flingy==&next_game->flingy_types.vec[unsigned(FlingyTypes(weapon.flingy))],"Fresh map weapon DAT points outside its Flingy table");
    }
    std::cout<<"PASS8MB packed VM, DAT/text/Flingy rewind, fresh-map isolation, exact96-frame continuation and atomic malformed-save rejection\n";
}
static void replay95(const std::string& map){
    map95(map);std::vector<uint64_t> hashes;
    for(int frame=0;frame<192;++frame){
        if(frame==8){const uint8_t data[]={3,0,206,90,1};g_ui->outgoing.insert(g_ui->outgoing.end(),data,data+sizeof data);}
        if(frame==48){const uint8_t data[]={3,0,206,90,0};g_ui->outgoing.insert(g_ui->outgoing.end(),data,data+sizeof data);}
        if(frame==80){g_ui->center_on(xy(640,840));const uint8_t data[]={5,0,207,64,1,128,2,2,0,208,90};g_ui->outgoing.insert(g_ui->outgoing.end(),data,data+sizeof data);}
        if(frame==128){const uint8_t data[]={1,0,209};g_ui->outgoing.insert(g_ui->outgoing.end(),data,data+sizeof data);}
        native_step();hashes.push_back(sync95());
    }
    need95(g_campaign->deaths[0][227]>0,"Recorded EUD keyboard input never affected scenario");
    auto bytes=native_replay::save();auto result=world95();auto parsed=native_replay::parse(bytes.data(),bytes.size());
    for(int owner=8;owner<12;++owner)need95(parsed.controllers[owner]==255&&parsed.races[owner]==unsigned(g_ui->st.players[owner].race),"Replay changed safe extra-owner UMS slot metadata");
    unsigned metadata_sections=0;
    native_replay::each_map_chunk(parsed,[&](const uint8_t* tag,const uint8_t* data,size_t size){
        if(!memcmp(tag,"OWNR",4)||!memcmp(tag,"SIDE",4)) {
            need95(size>=12,"Replay truncated extra-owner UMS metadata");++metadata_sections;
            for(unsigned owner=8;owner<12;++owner)need95(data[owner]==255,"Replay changed authored extra-owner metadata in its embedded map");
        }
    });
    need95(metadata_sections==2,"Replay omitted authored extra-owner metadata sections");
    rejects95([&]{native_replay::open(bytes.data(),parsed.classicSize);},"Classic EUD replay admitted without input/context");
    need95(result==world95(),"Rejected classic EUD replay replaced current game");
    need95(!parsed.rules.eud_archive.empty()&&parsed.rules.eud_archive==g_ui->game_st.eud_archive95,"Replay lost original EUD archive metadata");
    auto invalid=bytes;const size_t blob_length=parsed.classicSize+239;
    need95(blob_length+4<invalid.size(),"Cannot locate EUD metadata footer");
    for(unsigned i=0;i<4;++i)invalid[blob_length+i]=255;
    uint64_t checksum=native_save::hash_bytes(invalid.data(),invalid.size()-8);for(unsigned i=0;i<8;++i)invalid[invalid.size()-8+i]=uint8_t(checksum>>(8*i));
    rejects95([&]{native_replay::open(invalid.data(),invalid.size());},"Oversized EUD replay metadata accepted");
    need95(result==world95(),"Rejected EUD replay metadata replaced the current game");
    native_replay::open(bytes.data(),bytes.size());
    for(size_t frame=0;frame<hashes.size();++frame){native_step();need95(sync95()==hashes[frame],"EUD replay frame differs from recorded execution");}
    need95(result==world95(),"EUD replay final serialized world differs");
    std::cout<<"PASS192-frame EUD program/key/pulse/camera/release replay with every-frame hash parity\n";
}
int main(int argc,char** argv){try{
    std::cout<<std::unitbuf;
    if(argc!=5)return 2;const std::string d=argv[1];open_archive(0,d+"/StarDat.mpq");open_archive(1,d+"/BrooDat.mpq");open_archive(2,d+"/patch_rt.mpq");
    admission95();legacy95(argv[2],argv[4]);snapshot95(argv[3]);replay95(argv[3]);close_game();
    std::cout<<"PASS "<<checks95<<" EUD save/replay/admission checks\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}}
