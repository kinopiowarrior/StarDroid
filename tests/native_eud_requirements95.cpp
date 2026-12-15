#define main retained_integration89_main
#include "native_ums_integration89.cpp"
#undef main

static uint32_t word95(uint32_t address){uint32_t value=0;need89(g_ui->eud95_read_requirement_word95(address,value),"Known requirement word unavailable");return value;}
static void put95(uint32_t address,uint16_t value){need89(g_ui->eud95_write_requirement_word95(address&~3u,uint32_t(value)<<(8*(address&3)),65535u<<(8*(address&3))),"Requirement halfword write failed");}
static void program95(unsigned kind,unsigned id,std::initializer_list<uint16_t> words){
    auto k=g_ui->eud95_requirement_kind(kind);uint32_t where=0x515180u;
    need89(where>=k.base&&where+words.size()*2<0x51521c,"Test program exceeds actual virtual block");
    put95(k.offsets+2*id,uint16_t((where-k.base)/2));for(auto w:words){put95(where,w);where+=2;}
}
static void direct95(const std::string& map){
    map89(map);g_campaign->eud95_initialize();auto* factory=find89(UnitTypes::Terran_Factory,0);auto* barracks=find89(UnitTypes::Terran_Barracks,0);auto* scv=find89(UnitTypes::Terran_SCV,0);
    need89(factory&&barracks&&scv,"Requirement fixture producers absent");
    auto original=g_ui->st.eud95;auto reset=[&]{g_ui->st.eud95=original;};
    need89(word95(0x514298)==0xffff008au&&word95(0x514354)==0xffff009fu&&word95(0x514aec)==0xffff0016u&&word95(0x514c8c)==0x0047ff02u,"Independent original-map requirement baseline words differ");
    for(unsigned k=0;k<5;++k)for(unsigned id=0;id<g_ui->eud95_requirement_kind(k).count;++id){
        auto p=g_ui->eud95_requirement_program(g_ui->st.eud95,k,id);
        need89(!p.changed,"Stock requirement program unexpectedly modified");g_ui->eud95_check_requirement_program95(p,k);
    }
    // Exact mutations from the unchanged Kerrigan fixture, including deliberate
    // impossible FF02 alternatives. These are comparisons, never array indexes.
    for(auto m:std::vector<std::pair<uint32_t,uint32_t>>{{0x514298,0xffff0062},{0x514354,0xffff00cd},{0x514aec,0xffffff14},{0x514c8c,0xff14ff02}})
        need89(g_ui->eud95_write_requirement_word95(m.first,m.second,~0u),"Authored Kerrigan requirement edit rejected");
    g_ui->eud95_validate_requirements95(g_ui->st.eud95);
    for(auto pair:std::vector<std::pair<unsigned,unsigned>>{{0,45},{0,84},{3,6},{3,21}})need89(g_ui->eud95_requirement_program(g_ui->st.eud95,pair.first,pair.second).changed,"Kerrigan edited requirement program not detected");
    reset();program95(0,0,{0xff02,113,0xffff});
    need89(g_ui->eud95_requirements95(0,0,factory)==1&&g_ui->eud95_requirements95(0,0,barracks)==0,"Producer equality requirement incorrect");
    reset();program95(0,0,{0xff02,113,0xff01,0xff02,111,0xff16,0xffff});
    need89(g_ui->eud95_requirements95(0,0,factory)==0&&g_ui->eud95_requirements95(0,0,barracks)==0,"OR leaked into following implicit AND predicate");
    reset();program95(0,0,{0xff02,113,0xff01,0xff02,111,0xffff});
    need89(g_ui->eud95_requirements95(0,0,factory)==1&&g_ui->eud95_requirements95(0,0,barracks)==1&&g_ui->eud95_requirements95(0,0,scv)==0,"OR alternatives were not grouped");
    reset();program95(0,0,{0xff02,0xff14,0xff01,0xff02,113,0xffff});
    need89(g_ui->eud95_requirements95(0,0,factory)==1&&g_ui->eud95_requirements95(0,0,barracks)==0,"Impossible unit comparison did not evaluate false");
    for(unsigned op:{0xff05u,0xff06u,0xff12u,0xff13u}){
        reset();program95(0,0,{uint16_t(op),0xffff});
        need89(g_ui->eud95_requirements95(0,0,factory)==(op==0xff05||op==0xff13),"Landed building requirement used flying state");
        g_ui->u_unset_status_flag(factory,unit_t::status_flag_grounded_building);
        need89(g_ui->eud95_requirements95(0,0,factory)==(op==0xff06||op==0xff12),"Lifted building requirement used landed state");
        g_ui->u_set_status_flag(factory,unit_t::status_flag_grounded_building);
        need89(g_ui->eud95_requirements95(0,0,scv)==(op==0xff12),"Ordinary unit treated as lifted building");
    }
    reset();program95(0,0,{0xff07,0xffff});need89(g_ui->eud95_requirements95(0,0,factory)==1,"Idle producer marked busy");
    factory->build_queue.push_back(g_ui->get_unit_type(UnitTypes::Terran_Marine));need89(!g_ui->eud95_requirements95(0,0,factory),"Queued training ignored by busy predicate");
    program95(0,0,{0xff08,0xffff});need89(g_ui->eud95_requirements95(0,0,factory)==1,"Not-building-addon predicate rejected ordinary training");factory->build_queue.clear();
    auto previousOrder=scv->order_type;scv->order_type=g_ui->get_order_type(Orders::ConstructingBuilding);
    reset();program95(0,0,{0xff0b,0xffff});need89(!g_ui->eud95_requirements95(0,0,scv),"Constructing SCV passed not-constructing predicate");
    program95(0,0,{0xff07,0xffff});need89(g_ui->eud95_requirements95(0,0,scv)==1,"Producer busy predicate was conflated with worker construction");scv->order_type=previousOrder;
    reset();program95(0,0,{0xff15,0xffff});need89(g_ui->eud95_requirements95(0,0,scv)==1&&!g_ui->eud95_requirements95(0,0,factory),"Weapon attack predicate incorrect");
    reset();program95(0,0,{0xff02,113,0xffff});g_ui->u_unset_status_flag(factory,unit_t::status_flag_completed);
    need89(!g_ui->eud95_requirements95(0,0,factory),"Modified requirements bypassed completion gate");g_ui->u_set_status_flag(factory,unit_t::status_flag_completed);
    reset();program95(0,0,{106,0xffff});need89(g_ui->eud95_requirements95(0,0,factory)==1,"Completed unit prerequisite failed");
    auto oldComplete=g_ui->st.completed_unit_counts[0][UnitTypes::Terran_Command_Center];g_ui->st.completed_unit_counts[0][UnitTypes::Terran_Command_Center]=0;
    need89(g_ui->eud95_requirements95(0,0,factory)==0,"Completed unit prerequisite accepted incomplete unit");
    program95(0,0,{0xff03,106,0xffff});need89(g_ui->eud95_requirements95(0,0,factory)==1,"Any-unit prerequisite discarded incomplete unit");g_ui->st.completed_unit_counts[0][UnitTypes::Terran_Command_Center]=oldComplete;
    reset();program95(1,0,{0xff02,113,0xff1f,0xffff,0xff20,112,0xffff,0xff21,111,0xffff});
    auto oldUpgrade=g_ui->st.upgrade_levels[0][UpgradeTypes::Terran_Infantry_Armor];
    for(unsigned level=0;level<5;++level){g_ui->st.upgrade_levels[0][UpgradeTypes::Terran_Infantry_Armor]=level;
        need89(g_ui->eud95_requirements95(1,0,factory)==(level!=1),"Upgrade level sublists used another level's predicates");}
    g_ui->st.upgrade_levels[0][UpgradeTypes::Terran_Infantry_Armor]=oldUpgrade;
    reset();program95(3,0,{0xff0f,0xff02,113,0xffff});auto researched=g_ui->st.tech_researched[0][TechTypes::Stim_Packs];g_ui->st.tech_researched[0][TechTypes::Stim_Packs]=false;
    need89(g_ui->eud95_requirements95(3,0,factory)==0&&g_ui->eud95_requirements95(3,0,factory,true)==1,"Current technology ignore-research contract changed");g_ui->st.tech_researched[0][TechTypes::Stim_Packs]=researched;
    reset();program95(0,0,{0xff24,0xffff});auto expansion=g_ui->st.game->eud_expansion95;g_ui->st.game->eud_expansion95=false;need89(g_ui->eud95_requirements95(0,0,factory)==0,"Brood War requirement ignored classic match");g_ui->st.game->eud_expansion95=true;need89(g_ui->eud95_requirements95(0,0,factory)==1,"Brood War requirement rejected expansion match");g_ui->st.game->eud_expansion95=expansion;
    reset();program95(0,0,{0xff02,113,0xffff});g_ui->u_set_status_flag(factory,unit_t::status_flag_hallucination);
    need89(!g_ui->eud95_requirements95(0,0,factory),"Default requirements admitted hallucination");program95(0,0,{0xff02,113,0xff1e,0xffff});need89(g_ui->eud95_requirements95(0,0,factory)==1,"Explicit hallucination permission ignored");
    program95(0,0,{0xff02,113,0xff01,0xff1e,0xffff});need89(!g_ui->eud95_requirements95(0,0,factory),"Short-circuited OR granted hallucination permission");g_ui->u_unset_status_flag(factory,unit_t::status_flag_hallucination);
    reset();program95(0,0,{0xff27,0xffff});bool rejected=false;try{g_ui->eud95_requirements95(0,0,factory);}catch(const std::exception&){rejected=true;}need89(rejected,"Unknown requirement opcode silently accepted");
    reset();program95(0,0,{0xff01,0xffff});rejected=false;try{g_ui->eud95_requirements95(0,0,factory);}catch(const std::exception&){rejected=true;}need89(rejected,"Malformed OR silently accepted");
    reset();put95(0x660a70,65535);rejected=false;try{g_ui->eud95_requirements95(0,0,factory);}catch(const std::exception&){rejected=true;}need89(rejected,"Out-of-block requirement pointer accepted");
    reset();auto before=save_game();need89(!g_ui->eud95_write_requirement_word95(0x51521c,1,~0u),"Unknown trailing requirement memory accepted");need89(save_game()==before,"Rejected requirement write mutated game state");
    auto stockSave=save_game();auto stockHash=sync89();put95(0x51417e,113);
    need89(sync89()!=stockHash,"Requirement overlay is absent from synchronization hash");
    auto changedSave=save_game();auto changedHash=sync89();put95(0x51417e,7);
    restore_game(changedSave);need89(word95(0x51417c)==0x0071ff02u&&sync89()==changedHash,"Restoring save did not rewind changed requirement bytes");
    restore_game(stockSave);need89(g_ui->st.eud95.requirement_words.empty()&&word95(0x51417c)==0x006fff02u&&sync89()==stockHash,"Restoring stock save retained a later requirement override");
    std::cout<<"PASS requirement baseline566lists, all4authored Kerrigan edits, typed gates, OR/AND, upgrade sublists, research, expansion, hallucination and malformed-data rejection\n";
}
static void integration95(const std::string& map){
    map89(map);auto* factory=find89(UnitTypes::Terran_Factory,0);auto* barracks=find89(UnitTypes::Terran_Barracks,0);auto* marine=g_ui->get_unit_type(UnitTypes::Terran_Marine);
    std::vector<uint64_t> hashes;std::vector<uint8_t> saved;bool trained=false;
    for(unsigned frame=0;frame<240;++frame){
        if(frame==8){need89(g_campaign->deaths[0][227]==1,"Authored requirement trigger did not execute");
            need89(g_ui->unit_can_build(factory,marine)&&!g_ui->unit_can_build(barracks,marine),"Authored DAT edit did not change real producer validation");
            uint32_t id=g_ui->get_unit_id(factory).raw_value;g_ui->cmds.select(&id,1);g_ui->cmds.type(31,UnitTypes::Terran_Marine);}
        native_step();hashes.push_back(sync89());if(frame==11)saved=save_game();if(count89(UnitTypes::Terran_Marine,0)>0)trained=true;
    }
    need89(trained&&count89(UnitTypes::Terran_Marine,0)==1,"Factory never completed authored Marine training");
    auto expected=world_bytes89();auto replay=native_replay::save();native_replay::open(replay.data(),replay.size());
    for(unsigned frame=0;frame<240;++frame){native_step();need89(sync89()==hashes[frame],"Modified requirement training replay diverged");}compare_world89(expected,"Modified requirement replay world differs");
    map89(map);restore_game(saved);for(unsigned frame=12;frame<240;++frame)native_step();compare_world89(expected,"Modified requirement saved training continuation differs");
    std::cout<<"PASS authored EUD requirement mutation drives real Factory Marine training,240-frame exact replay and228-frame save continuation\n";
}
#ifndef EUD_REQUIREMENTS95_NO_MAIN
int main(int argc,char** argv){try{need89(argc==3,"usage native_eud_requirements95 DATA MAP");core89(argv[1]);direct95(argv[2]);integration95(argv[2]);close_game();std::cout<<"PASS EUD95 requirements; checks="<<checks89<<"\n";return 0;}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<"\n";return 1;}}

#endif
