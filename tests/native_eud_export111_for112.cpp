// Compile only against the immutable delivered test111 runtime.
#include STARDROID_BASELINE_RUNTIME
#include <fstream>
#include <iostream>
#include <filesystem>
int main(int argc,char** argv) { try {
    if(argc!=7)throw std::runtime_error("Usage: export111 CORE ORDINARY_MAP EUD_MAP CENTER_MAP MELEE_MAP OUT");
    if(native_replay::ENGINE!=111)throw std::runtime_error("Exporter requires genuine test111");
    const std::string core=argv[1];
    open_archive(0,core+"/StarDat.mpq");open_archive(1,core+"/BrooDat.mpq");open_archive(2,core+"/patch_rt.mpq");
    std::filesystem::path out=argv[6];std::filesystem::create_directories(out);
    std::ofstream manifest(out/"manifest.tsv");
    for(unsigned context=0;context<5;++context) {
        const unsigned profile=context<3?context:0;const bool center=context==3,melee=context==4;const unsigned level=melee?2:0;const unsigned frame=center?3:120;
        close_game();const std::string map=argv[melee?5:center?4:profile?3:2];open_archive(3,map);
        int races[]={2,0,1,1,1,1,2,1},controllers[]={1,0,0,0,0,0,2,0},teams[]={1,2,3,4,5,6,7,8};
        configured_init(640,480,0,races,controllers,level,true,false,false,teams,false,false,!melee,nullptr,nullptr,0,profile,24);
        std::vector<uint8_t> check;native_save::Codec codec(false,check,g_ui->st);
        if(codec.version!=20)throw std::runtime_error("Exporter requires genuine schema20");
        if(g_ui->game_st.eud_enabled95!=(profile!=0))throw std::runtime_error("Fixture mode differs");
        if(center)g_campaign->eud95_project_camera95(0);
        for(unsigned i=0;i<frame;++i)native_step();
        if(g_ui->st.current_frame!=int(frame))throw std::runtime_error("Baseline fixture did not advance");
        // Populate state using the genuine111 engine and writer, never a
        // candidate serializer with its version number artificially lowered.
        g_campaign->ai_start(0,0x67547453u,1); // real Set Generic Command Target
        const auto ai_table=g_campaign->ai_script_word96(0,0);
        const auto ai_id=g_campaign->ai_script_word96(0,ai_table);
        g_campaign->ai_start(0,ai_id,0);
        if(g_campaign->threads.empty())throw std::runtime_error("Stock AI thread was not created");
        g_campaign->threads.back().wake=g_campaign->ai_clock+1000000;
        g_campaign->threads.back().kill_state111=1;
        if(center&&(!g_campaign->scenario_center_active111||!g_campaign->scenario_center_valid111()))throw std::runtime_error("Authored Center View did not enter valid active state");
        int image_index=-1,image_id=-1;unsigned image_remap=0;
        if(profile){
            g_campaign->eud95_write_bytes(0x00515B84u+6*4,173u+profile,4);
            g_campaign->eud95_write_bytes(0x006CEFF8u+17,1,1);
            for(auto* unit:bwgame::ptr(g_ui->st.player_units[0])){
                if(g_ui->unit_dying(unit)||!unit->sprite||!unit->sprite->main_image)continue;
                auto* image=unit->sprite->main_image;
                image_index=image->index;image_id=int(image->image_type->id);image_remap=profile+1;
                g_campaign->eud95_write_bytes(0x00669A40u+unsigned(image_id),image_remap,1);
                image->modifier=9;image->remap_palette104=uint8_t(image_remap);
                // A later DAT write must not alter the already captured selector.
                g_campaign->eud95_write_bytes(0x00669A40u+unsigned(image_id),5u,1);
                break;
            }
            if(image_index<0)throw std::runtime_error("No saved image to exercise remap migration");
        }
        if(profile){
            g_ui->st.eud95.pause_remaining104={{0,1,2,3,4,5,254,255}};
            g_ui->st.eud_pointer105[0]={8,321,123};
            g_ui->st.eud95.drop_last_closed105=uint32_t(g_ui->st.current_frame)*42u;
            g_ui->st.eud95.drop_remaining105=7;
            g_ui->st.eud_chat_recipients105[0]=3;
            // Valid retained backing bytes with no staged command to execute.
            g_ui->st.eud_command_buffers105[0].bytes.fill(0xa5);
            g_ui->st.eud_command_buffers105[0].used=0;
            for(auto* unit:bwgame::ptr(g_ui->st.visible_units))unit->unused_0x08c105=0x1234;
        }
        auto& free=g_ui->st.units_container.free_list;
        if(free.empty())throw std::runtime_error("No free slot for schema20 preservation");
        const size_t free_index=free.front().index;const unsigned free_rate=0x1357+profile;
        free.front().shield_construction_rate=bwgame::fp8::from_raw(free_rate);
        const unsigned options=profile?(profile==1?1:3):0;
        if(profile){auto& e=g_ui->st.eud95;e.options109=options;e.recovered109=9+profile;e.last_recovery_kind109=7;e.last_recovery_address109=0x12340000u+profile;}
        auto saved=save_game();std::string label=center?"center_ums":melee?"melee_hard":profile==0?"ordinary_ums":profile==1?"classic":"modern";
        std::ofstream bytes(out/(label+".sav"),std::ios::binary);
        bytes.write(reinterpret_cast<const char*>(saved.data()),saved.size());
        if(!bytes)throw std::runtime_error("Save write failed");
        manifest<<label<<'\t'<<map<<'\t'<<label<<".sav\t"<<frame<<'\t'<<profile<<'\t'
                <<g_ui->st.eud95.damage_factors103[6]<<'\t'
                <<unsigned(g_ui->st.eud95.screen_redraw_tiles103[17])<<'\t'
                <<image_index<<'\t'<<image_id<<'\t'<<image_remap<<'\t'<<free_index<<'\t'<<free_rate<<'\t'<<options
                <<'\t'<<unsigned(melee)<<'\t'<<level
                <<'\t'<<g_campaign->generic_targets111[0].x<<'\t'<<g_campaign->generic_targets111[0].y
                <<'\t'<<unsigned(g_campaign->threads.back().kill_state111)
                <<'\t'<<unsigned(g_campaign->scenario_center_active111)<<'\t'<<unsigned(g_campaign->scenario_center_pending111)
                <<'\t'<<g_campaign->scenario_center_owner111<<'\t'<<g_campaign->scenario_center_target111.x<<'\t'<<g_campaign->scenario_center_target111.y
                <<'\t'<<g_campaign->scenario_center_accel111<<'\t'<<g_campaign->scenario_center_phase111<<'\n';
        std::cout<<"PASS genuine111 "<<label<<" schema20 frame="<<frame<<" bytes="<<saved.size()<<'\n';
    }
    if(!manifest)throw std::runtime_error("Manifest write failed");close_game();return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
