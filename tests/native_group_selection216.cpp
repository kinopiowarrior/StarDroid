// Native comparison with Brood War 1.16.1 portrait ranks and BUTTONSET rows.
// Run with original data directory, Weave melee map, and gameplay113-stopped.scx.
#define main retained_larvae214
#include "native_larva214.cpp"
#undef main
#include <array>
#include <fstream>

static int group_checks;
static void check_group(bool condition,const char* reason) {
    ++group_checks;
    require(condition,reason);
}
static void select_group(std::initializer_list<unit_t*> units) {
    g_ui->current_selection_clear();
    for (auto* unit:units) g_ui->current_selection_add(unit);
    g_ui->targeting=false;g_ui->clear_pending();g_ui->on_selection(false);
}
static void portrait_is(unit_t* unit) {
    check_group(g_ui->primary_selected()==unit,"Incorrect active portrait");
    check_group(value_query(1,0)==int(unit->unit_type->id),"HUD portrait type differs");
    check_group(value_query(40,0)==int(g_ui->get_unit_id(unit).raw_value),"HUD portrait identity differs");
}
static void card_is(unsigned set,std::array<int,9> expected) {
    std::array<int,9> actual{};
    for (const auto& command:g_ui->card) {
        check_group(command.eud_set98==set,"Wrong original button set");
        const int pos=command.eud_slot95;
        check_group(pos>=0 && pos<9 && !actual[pos],"Duplicate or invalid command slot");
        actual[pos]=command.eud_icon95;
    }
    if (actual!=expected) {
        std::cerr<<"Set "<<set<<" got";for(int icon:actual)std::cerr<<' '<<icon;std::cerr<<'\n';
        throw std::runtime_error("Wrong set of command icons");
    }
    group_checks+=9;
}
static const std::array<int,9> movement{228,229,230,254,255,0,0,0,0};
// Compare the engine's resolver with a binary input/output capture from the
// original client routines. Each record has twelve (type, set, bonus, flags)
// slots, padded with type 255. Output is the winning index and command set.
static void compare_pc_groups(const char* input_path,const char* output_path,const char* projected_path) {
    std::ifstream input(input_path,std::ios::binary),original(output_path,std::ios::binary);
    std::ofstream projected(projected_path,std::ios::binary);
    require(input.good() && original.good() && projected.good(),"Missing differential input or output");
    std::array<uint8_t,48> input_row{};
    std::array<unit_t,12> units{};
    size_t rows=0,portrait_matches=0,card_matches=0,eligible_cards=0;
    const bool original_fields=g_ui->st.eud_fields169;
    g_ui->st.eud_fields169=true;
    while (input.read(reinterpret_cast<char*>(input_row.data()),input_row.size())) {
        int win=original.get(),card=original.get();require(win>=0 && card>=0,"Incomplete original client capture");
        static_vector<const unit_t*,12> selected;
        const unit_t* active=nullptr;
        bool same_unit_cards=true;
        for (size_t i=0;i<12 && input_row[4*i]!=255;++i) {
            auto& unit=units[i];
            const auto* record=input_row.data()+4*i;
            const auto mask=record[3];
            unit.unit_type=g_ui->get_unit_type(U(record[0]));
            unit.eud_buttonset169=record[1];
            unit.order_type=g_ui->get_order_type(Orders::Stop);
            unit.rank_increase=record[2];
            unit.status_flags=unit_t::status_flag_completed;
            if(mask&1)g_ui->u_set_status_flag(&unit,unit_t::status_flag_disabled);
            if(mask&16)g_ui->u_set_status_flag(&unit,unit_t::status_flag_flying);
            unit.lockdown_timer=mask&2;unit.stasis_timer=mask&4;unit.maelstrom_timer=mask&8;
            if(g_ui->portrait_precedes216(&unit,active))active=&unit;
            const auto own_set=g_ui->eud95_native_buttonset95(&unit);
            if(own_set!=record[1])same_unit_cards=false;
            input_row[4*i+1]=uint8_t(own_set);
            selected.push_back(&unit);
        }
        auto grouping=g_ui->selection_buttonset216(selected,active,[](const unit_t* unit){return unit;});
        const int index=int(active-units.data());
        ++rows;portrait_matches+=index==win;
        if(same_unit_cards){++eligible_cards;card_matches+=int(grouping)==card;}
        projected.write(reinterpret_cast<const char*>(input_row.data()),input_row.size());
        if(index!=win || (same_unit_cards && int(grouping)!=card))
            throw std::runtime_error("Original client group comparison failed at record "+std::to_string(rows-1));
    }
    g_ui->st.eud_fields169=original_fields;
    require(input.eof() && input.gcount()==0 && original.get()==EOF,"Original client captures differ in length");
    std::cout<<"PASS "<<rows<<" PC portrait winners, "<<card_matches<<"/"<<eligible_cards
        <<" PC cards with identical CUnit button-set inputs\n";
}

static void cases(bool scenario,const char* map,const char* pc_input=nullptr,const char* pc_output=nullptr,const char* projected=nullptr) {
    open_archive(3,map);
    int races[8]={1,1},slots[8]={1,2};
    configured_init(640,480,0,races,slots,2,true,false,false,nullptr,false,false,scenario);
    g_ui->fog_player=-1;g_ui->competitive=false;
    auto place=[&](U type,int x,int y){
        for (int iy=0;iy<24;++iy) for (int ix=0;ix<24;++ix) {
            const xy point{128+(x+ix*80)%1728,128+(y+iy*80)%1728};
            auto* unit=g_ui->create_initial_unit(g_ui->get_unit_type(type),point,0);
            if (unit) {unit->sprite->visibility_flags=255;return unit;}
        }
        throw std::runtime_error("No placement for fixture unit "+std::to_string(int(type)));
    };
    auto* marine=place(U::Terran_Marine,512,1100);
    auto* observer=place(U::Protoss_Observer,608,1100);
    auto* battlecruiser=place(U::Terran_Battlecruiser,704,1100);
    auto* valkyrie=place(U::Terran_Valkyrie,800,1100);
    auto* zeratul=place(U::Hero_Zeratul,896,1100);
    auto* dark_templar=place(U::Protoss_Dark_Templar,992,1100);
    auto* veteran=place(U::Hero_Dark_Templar,1024,1200);
    auto* second_templar=place(U::Protoss_Dark_Templar,1088,1100);
    auto* firebat=place(U::Terran_Firebat,1184,1100);
    auto* scv=place(U::Terran_SCV,1280,1100);
    auto* probe=place(U::Protoss_Probe,1376,1100);
    auto* ghost=place(U::Terran_Ghost,1472,1100);
    auto* wraith=place(U::Terran_Wraith,1568,1100);
    auto* kerrigan=place(U::Hero_Sarah_Kerrigan,1664,1100);
    auto* ling=place(U::Zerg_Zergling,512,1350);
    auto* hydra=place(U::Zerg_Hydralisk,608,1350);
    auto* overlord=place(U::Zerg_Overlord,704,1350);
    select_group({marine,observer});portrait_is(marine);
    select_group({observer,marine});portrait_is(observer);
    select_group({dark_templar,second_templar,zeratul});portrait_is(zeratul);card_is(244,movement);
    check_group(g_ui->current_selection.front()==g_ui->get_unit_id(dark_templar),"Portrait reordered wireframes");
    g_ui->assign_group(3);select_group({marine});g_ui->recall_group(3);portrait_is(zeratul);
    check_group(g_ui->current_selection.front()==g_ui->get_unit_id(dark_templar),"Group recall reordered units");
    select_group({veteran,zeratul});portrait_is(zeratul);card_is(75,movement);
    select_group({zeratul,battlecruiser});portrait_is(zeratul);
    select_group({battlecruiser,zeratul});portrait_is(battlecruiser);
    select_group({zeratul,valkyrie});portrait_is(valkyrie);
    valkyrie->lockdown_timer=1;g_ui->refresh_card();portrait_is(zeratul);
    valkyrie->lockdown_timer=0;valkyrie->stasis_timer=1;portrait_is(zeratul);
    valkyrie->stasis_timer=0;valkyrie->maelstrom_timer=1;portrait_is(zeratul);
    valkyrie->maelstrom_timer=0;g_ui->u_set_status_flag(valkyrie,unit_t::status_flag_disabled);portrait_is(zeratul);
    g_ui->u_unset_status_flag(valkyrie,unit_t::status_flag_disabled);
    marine->rank_increase=20;select_group({valkyrie,marine});portrait_is(marine);
    marine->rank_increase=255;portrait_is(valkyrie);marine->rank_increase=0;
    select_group({marine,firebat});portrait_is(firebat);
    check_group(g_ui->card.front().eud_set98==32 && g_ui->card.back().eud_icon95==237,"Shared infantry card lost Stim");
    select_group({probe,scv});portrait_is(scv);card_is(245,{228,229,230,0,231,0,0,0,0});
    probe->carrying_flags|=1;g_ui->refresh_card();card_is(245,{228,229,230,0,231,233,0,0,0});
    g_ui->st.tech_researched[0][TechTypes::Personnel_Cloaking]=true;
    g_ui->st.tech_researched[0][TechTypes::Cloaking_Field]=true;
    select_group({ghost,wraith});portrait_is(wraith);card_is(246,{228,229,230,254,255,0,252,0,0});
    g_ui->u_set_status_flag(ghost,unit_t::status_flag_requires_detector);g_ui->refresh_card();
    card_is(246,{228,229,230,254,255,0,252,0,0});
    g_ui->u_set_status_flag(wraith,unit_t::status_flag_requires_detector);g_ui->refresh_card();
    card_is(246,{228,229,230,254,255,0,253,0,0});
    select_group({ghost,kerrigan});portrait_is(kerrigan);
    check_group(g_ui->card.front().eud_set98==246,"Connected Ghost group lost cloaker specialization");
    g_ui->st.tech_researched[0][TechTypes::Burrowing]=true;
    select_group({ling,hydra});portrait_is(hydra);card_is(247,{228,229,230,254,255,0,0,0,259});
    select_group({ling,overlord});card_is(244,movement);
    // Genuine game effects rebuild an existing group without the disabled member.
    // Raw timer changes exercised above affect rank without issuing an event.
    select_group({marine,valkyrie});g_ui->assign_group(6);g_ui->lockdown_unit(valkyrie);
    check_group(g_ui->current_selection.size()==1,"Lockdown left its victim in a multi-selection");
    portrait_is(marine);g_ui->remove_lockdown(valkyrie);g_ui->recall_group(6);
    check_group(g_ui->current_selection.size()==2,"Disabling a member erased the stored control group");
    select_group({valkyrie});g_ui->lockdown_unit(valkyrie);portrait_is(valkyrie);
    check_group(g_ui->current_selection.size()==1,"Lockdown cleared a single-unit selection");
    g_ui->refresh_card();check_group(g_ui->card.empty(),"Disabled single unit retained combat commands");
    g_ui->remove_lockdown(valkyrie);
    // The same ordinary move is issued to every selected member, in original order.
    select_group({marine,valkyrie});g_ui->outgoing.clear();
    int index=button(C::C_MOVE);require(index>=0,"Move disappeared");
    g_ui->run_command(0,index);check_group(g_ui->targeting,"Group command failed to enter targeting");
    g_ui->refresh_card();
    check_group(g_ui->card.size()==1 && g_ui->card.front().act==C::C_CANCEL_MODE,"Group card masked target Cancel");
    xy destination{64,64};
    while (g_ui->select_get_unit_at(destination) && destination.x<1900) destination.x+=32;
    check_group(!g_ui->select_get_unit_at(destination),"Fixture lacks an empty ground target");
    g_ui->issue_target(destination);
    g_ui->apply_commands(0,g_ui->outgoing.data(),g_ui->outgoing.size());g_ui->outgoing.clear();
    const auto& chosen=g_ui->current_action_state.selection[0];
    check_group(chosen.size()==2 && chosen[0]==marine && chosen[1]==valkyrie,"Command reordered simulation selection");
    for (const auto* unit:{marine,valkyrie}) {
        const bool move=unit->order_type->id==Orders::Move || std::any_of(unit->order_queue.begin(),unit->order_queue.end(),
            [](const order_t& order){return order.order_type->id==Orders::Move;});
        if (!move) std::cerr<<"Unit "<<int(unit->unit_type->id)<<" current order "<<int(unit->order_type->id)<<'\n';
        check_group(move,"Group Move missed a unit");
    }
    if(pc_input)compare_pc_groups(pc_input,pc_output,projected);

    auto* copy=g_ui->create_hallucination(scv,0);
    check_group(copy!=nullptr,"Could not create a hallucinated SCV");
    const auto copy_id=g_ui->get_unit_id(copy);
    select_group({copy});g_ui->refresh_card();card_is(244,movement);
    select_group({scv,copy});g_ui->refresh_card();card_is(245,{228,229,230,0,231,0,0,0,0});
    auto round_trip=[&] {
        auto save=save_game();restore_game(save);copy=g_ui->get_unit(copy_id);
        check_group(copy!=nullptr,"Saved hallucination disappeared");
        return g_ui->eud95_native_buttonset95(copy);
    };
    check_group(round_trip()==244,"Save lost the fresh hallucination card");
    g_ui->lockdown_unit(copy);
    check_group(g_ui->eud95_native_buttonset95(copy)==228,"Lockdown left a hallucination card active");
    g_ui->remove_lockdown(copy);
    check_group(round_trip()==unsigned(U::Terran_SCV),"Save lost the recovered unit-type card");
    close_game();
}
int main(int argc,char** argv) {
    try {
        require(argc==4 || argc==7,"Pass the Classic data directory, weave.scx, and gameplay113-stopped.scx");
        std::string data=argv[1];open_archive(0,data+"/StarDat.mpq");open_archive(1,data+"/BrooDat.mpq");open_archive(2,data+"/patch_rt.mpq");
        cases(false,argv[2],argc==7?argv[4]:nullptr,argc==7?argv[5]:nullptr,argc==7?argv[6]:nullptr);cases(true,argv[3]);
        std::cout<<"PASS "<<group_checks<<" portrait, button, wireframe, targeting and dispatch checks in melee and UMS\n";
    }catch(const std::exception& error){std::cerr<<"FAIL "<<error.what()<<'\n';return 1;}
}
