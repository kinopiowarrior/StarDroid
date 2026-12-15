#define EUD_REQUIREMENTS95_NO_MAIN
#include "native_eud_requirements95.cpp"
#undef EUD_REQUIREMENTS95_NO_MAIN

static void build_state97(const std::string& map){
 map89(map);g_campaign->eud95_initialize();
 auto* factory=find89(UnitTypes::Terran_Factory,0);auto* barracks=find89(UnitTypes::Terran_Barracks,0);
 auto* scv=find89(UnitTypes::Terran_SCV,0);need89(factory&&barracks&&scv,"Missing producers");
 auto original=g_ui->st.eud95;auto reset=[&]{g_ui->st.eud95=original;};
 auto state=[&](const unit_t* unit,unsigned id=0){return g_ui->eud97_button_build_state97(unit,id,0);};
 need89(state(barracks)==-1,"Map-disabled Marine should be hidden");
 for(unsigned id:{0u,3u,116u})g_ui->st.game->unit_type_allowed[0][UnitTypes(id)]=true;
 need89(state(barracks)==1,"Ordinary Marine build state disabled");
 need89(state(factory,3)==0,"Missing Armory should disable Goliath without hiding it");
 need89(state(scv,116)==0,"Missing Starport should disable Science Facility without hiding it");
 auto* armory=g_ui->create_completed_unit(g_ui->get_unit_type(UnitTypes::Terran_Armory),{1600,1024},0);need89(armory!=nullptr,"Cannot create Armory");
 need89(state(factory,3)==1,"Completed Armory did not enable Goliath");
 reset();program95(0,0,{0xff02,113,0xff01,0xff02,111,0xffff});
 need89(state(factory)==1&&state(barracks)==1&&state(scv)==0,"Producer OR enabled/disabled states differ");
 reset();program95(0,0,{0xff02,0xff14,0xff01,0xff02,113,0xffff});
 need89(state(factory)==1&&state(barracks)==0,"Impossible producer alternative was not safely disabled");
 reset();program95(0,0,{0xff05,0xffff});
 need89(state(factory)==1&&state(scv)==-1,"Grounded-building failure should hide");
 g_ui->u_unset_status_flag(factory,unit_t::status_flag_grounded_building);need89(state(factory)==-1,"Lifted producer remained visible");g_ui->u_set_status_flag(factory,unit_t::status_flag_grounded_building);
 reset();program95(0,0,{0xff07,0xffff});need89(state(factory)==1,"Idle producer hidden");
 factory->build_queue.push_back(g_ui->get_unit_type(UnitTypes::Terran_Marine));need89(state(factory)==-1,"Busy producer failure should hide");factory->build_queue.clear();
 reset();program95(0,0,{0xff04,120,0xffff});need89(state(factory)==0,"Missing addon should disable");
 reset();program95(0,0,{0xff25,0,0xffff});bool researched=g_ui->st.tech_researched[0][TechTypes::Stim_Packs];g_ui->st.tech_researched[0][TechTypes::Stim_Packs]=false;
 need89(state(factory)==0,"Missing research should disable");g_ui->st.tech_researched[0][TechTypes::Stim_Packs]=true;need89(state(factory)==1,"Researched tech did not enable");g_ui->st.tech_researched[0][TechTypes::Stim_Packs]=researched;
 reset();program95(0,0,{0xff26,0xffff});need89(state(factory)==0,"Not-burrowed failure should disable");
 reset();program95(0,0,{0xff22,0xffff});need89(state(factory)==0,"Explicit disabled predicate hidden");
 program95(0,0,{0xff23,0xffff});need89(state(factory)==-1,"Explicit hidden predicate visible");
 // Retail returns on a missing AND group before reaching later predicates.
 reset();program95(0,0,{167,0xff23,0xffff});need89(state(factory)==0,"Missing prerequisite did not return before later hidden predicate");
 program95(0,0,{0xff23,167,0xffff});need89(state(factory)==-1,"Hidden predicate was deferred across a later group");
 reset();program95(0,0,{0xffff});
 need89(g_ui->eud97_button_build_state97(factory,0,1)==-1,"Foreign owner passed UI gate");
 g_ui->u_unset_status_flag(factory,unit_t::status_flag_completed);need89(state(factory)==-1,"Incomplete producer visible");g_ui->u_set_status_flag(factory,unit_t::status_flag_completed);
 g_ui->u_set_status_flag(factory,unit_t::status_flag_hallucination);need89(state(factory)==-1,"Hallucinated producer visible");g_ui->u_unset_status_flag(factory,unit_t::status_flag_hallucination);
 g_ui->u_set_status_flag(factory,unit_t::status_flag_disabled);need89(state(factory)==-1,"Disabled producer visible");g_ui->u_unset_status_flag(factory,unit_t::status_flag_disabled);
 reset();program95(0,0,{0xff16,0xffff});bool rejected=false;try{state(factory);}catch(const std::exception&){rejected=true;}need89(rejected,"Another interpreter's opcode silently approximated");
 reset();std::cout<<"PASS "<<checks89<<" build state97 checks\n";
}
int main(int argc,char** argv){try{need89(argc==3,"Usage: native-eud-build-state97 CORE MAP");core89(argv[1]);build_state97(argv[2]);close_game();return 0;}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
