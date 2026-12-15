// Authored BUTTON bytes, native command dispatch, pure UI and save regression.
#define main retained_buttons95_main
#include "native_ums_integration89.cpp"
#undef main
static void flush_buttons95(){auto out=std::move(g_ui->outgoing);g_ui->outgoing.clear();if(!out.empty()){net_validate(out.data(),out.size());g_ui->apply_commands(0,out.data(),out.size());}}
static void step_buttons95(){if(g_ui->st.current_frame%4==0){std::array<std::vector<uint8_t>,8> batch;net_apply_all(batch);}net_step();}
static std::vector<uint8_t> file_buttons95(const char* name){std::ifstream f(name,std::ios::binary);need89(f.good(),"Missing authored button fixture");return {std::istreambuf_iterator<char>(f),{}};}
static uint32_t word_buttons95(const std::vector<uint8_t>& b,size_t p){need89(p+4<=b.size(),"Truncated button fixture");return uint32_t(b[p])|uint32_t(b[p+1])<<8|uint32_t(b[p+2])<<16|uint32_t(b[p+3])<<24;}
static void rejected_buttons95(const eud_state95& e){bool bad=false;try{g_campaign->eud95_validate_buttons95(e);}catch(const std::exception&){bad=true;}need89(bad,"Invalid EUD button metadata accepted");}
static void selected_card_buttons95(unit_t* vessel,unit_t* marine){
 auto& selections=g_ui->current_action_state.selection;
 auto select=[&](unsigned owner,std::initializer_list<unit_t*> units){selections[owner].clear();for(auto* u:units)selections[owner].push_back(u);};
 auto read=[&](){uint32_t value=0;need89(g_campaign->eud95_read_current_buttonset95(value),"Selected button set read rejected");return value;};
 auto spawn=[&](UnitTypes type,int x,int y){auto* u=g_ui->create_initial_unit(g_ui->get_unit_type(type),{x,y},0);need89(u!=nullptr,"Selected card fixture unit failed to spawn");return u;};
 auto* hyperion=spawn(UnitTypes::Hero_Hyperion,1100,500);auto* marine2=spawn(UnitTypes::Terran_Marine,640,550);
 auto* scv=spawn(UnitTypes::Terran_SCV,640,600);auto* probe=spawn(UnitTypes::Protoss_Probe,700,600);
 auto* ghost=spawn(UnitTypes::Terran_Ghost,640,650);auto* wraith=spawn(UnitTypes::Terran_Wraith,700,650);
 auto* ling=spawn(UnitTypes::Zerg_Zergling,640,700);auto* hydra=spawn(UnitTypes::Zerg_Hydralisk,700,700);
 auto* overlord=spawn(UnitTypes::Zerg_Overlord,800,700);
 g_ui->st.eud95.owner=0;select(0,{});need89(read()==228,"Empty canonical selection is not Blank228");
 select(0,{vessel});need89(read()==9&&g_campaign->eud95_read(0x68c14c)==9,"Single selected native/custom card ID differs");
 need89((g_campaign->eud95_read(g_campaign->eud95_unit_pointer(vessel)+0x94)&0xffffu)==9,"CUnit and canonical selected card IDs disagree");
 select(1,{hyperion});g_ui->st.eud95.owner=1;need89(read()==28,"Executing owner did not select Hyperion28");
 int old_player=g_ui->my_player,old_view=g_campaign->scenario_view_player,old_menu=g_ui->menu;
 auto hash=sync89();auto reads=g_ui->st.eud95.reads;
 for(int p=0;p<2;++p){g_ui->my_player=p;g_campaign->scenario_view_player=p;g_ui->menu=1242;g_ui->current_selection_clear();g_ui->current_selection_add(p?marine:vessel);need89(read()==28,"Local viewer/selection/menu leaked into canonical button ID");}
 need89(sync89()==hash&&g_ui->st.eud95.reads==reads,"Pure selected-card decoder changed canonical hash/counters");
 g_ui->my_player=old_player;g_campaign->scenario_view_player=old_view;g_ui->menu=old_menu;g_ui->st.eud95.owner=0;
 select(0,{marine,marine2});need89(read()==0,"Same-type group lost its native card");
 select(0,{marine,vessel});need89(read()==244,"Mixed group card differs");
 select(0,{scv,probe});need89(read()==245,"Mixed worker card differs");
 select(0,{ghost,wraith});need89(read()==246,"Mixed cloakable card differs");
 select(0,{ling,hydra});need89(read()==247,"Mixed grounded burrowable card differs");
 select(0,{ling,overlord});need89(read()==244,"Flying Zerg incorrectly retained burrow group");
 auto* firebat=spawn(UnitTypes::Terran_Firebat,1000,600);select(0,{marine,firebat});
 need89(read()==32,"Shared infantry card did not use the higher-ranked Firebat");
 select(0,{firebat,marine});need89(read()==32,"Reversing the selection changed the active portrait rank");
 select(0,{vessel});vessel->lockdown_timer=1;need89(read()==228,"Disabled nonbuilding card is not blank");vessel->lockdown_timer=0;
 select(0,{ghost});auto old_order=ghost->order_type;ghost->order_type=g_ui->get_order_type(Orders::NukeTrack);need89(read()==237,"NukeTrack card is not CancelNukeStrike237");ghost->order_type=old_order;
 auto construction=[&](UnitTypes type,int x,int y,unsigned expected,bool rally){
  auto* u=spawn(type,x,y);g_ui->u_unset_status_flag(u,unit_t::status_flag_completed);select(0,{u});
  need89(read()==expected,"Incomplete building projection differs");g_ui->card.clear();g_ui->card_for_unit(u,type);
  bool saw_cancel=false,saw_rally=false;for(const auto& c:g_ui->card){saw_cancel|=c.act==play_ui::C_CANCEL;saw_rally|=c.act==play_ui::C_RALLY;}
  need89(saw_cancel&&saw_rally==rally,"Projected construction card differs from native Cancel/Rally capabilities");
  g_ui->u_set_status_flag(u,unit_t::status_flag_completed);return u;
 };
 construction(UnitTypes::Terran_Supply_Depot,128,700,231,false);
 construction(UnitTypes::Terran_Barracks,300,700,232,true);
 construction(UnitTypes::Zerg_Spawning_Pool,128,850,233,false);
 auto* hatchery=construction(UnitTypes::Zerg_Hatchery,300,850,234,true);
 g_ui->u_unset_status_flag(hatchery,unit_t::status_flag_completed);hatchery->build_queue.push_back(g_ui->get_unit_type(UnitTypes::Zerg_Lair));select(0,{hatchery});need89(read()==236,"Morphing Hatchery lost its specialized card");hatchery->build_queue.clear();g_ui->u_set_status_flag(hatchery,unit_t::status_flag_completed);
 auto* egg=spawn(UnitTypes::Zerg_Egg,450,850);select(0,{egg});need89(read()==36,"Egg lost its actual unit-type button set");
 auto* nydus=spawn(UnitTypes::Zerg_Nydus_Canal,800,850);g_ui->u_unset_status_flag(nydus,unit_t::status_flag_completed);nydus->building.nydus.exit=hatchery;select(0,{nydus});need89(read()==228,"Constructing Nydus exit is not blank");nydus->building.nydus.exit=nullptr;g_ui->u_set_status_flag(nydus,unit_t::status_flag_completed);
 g_ui->st.eud95.owner=8;uint32_t invalid=0;need89(!g_campaign->eud95_read_current_buttonset95(invalid),"Nonexecuting owner acquired a canonical card");g_ui->st.eud95.owner=0;
 select(0,{vessel});select(1,{});
}
int main(int argc,char**argv){try{
 need89(argc==4,"Usage: native-eud-buttons95 DATA EUD_FIXTURE AUTHORED_BUTTONS");core89(argv[1]);close_game();open_archive(3,argv[2]);int races[8]={1,1,1,1,1,1,1,1},controllers[8]={1,1,0,0,0,0,0,0};configured_init(640,480,0,races,controllers,0,true,false,true,nullptr,false,false,true);
 need89(g_ui->game_st.eud_enabled95,"Button fixture not EUD");g_campaign->eud95_initialize();
 auto& e=g_ui->st.eud95;auto payload=file_buttons95(argv[3]);size_t cursor=4;unsigned storage=256;unsigned rows=0,sets=word_buttons95(payload,0);
 for(unsigned i=0;i<sets;++i){unsigned id=word_buttons95(payload,cursor),n=word_buttons95(payload,cursor+4);cursor+=8;need89(cursor+20*n<=payload.size(),"Truncated authored rows");
  need89(storage+20*n<=e.strings.size(),"Reserved fixture memory too small");uint32_t pointer=g_campaign->eud95_string_base+storage;std::copy(payload.begin()+cursor,payload.begin()+cursor+20*n,e.strings.begin()+storage);storage+=20*n;cursor+=20*n;rows+=n;
  g_campaign->eud95_write(g_campaign->eud95_buttons_base+id*12+4,pointer);g_campaign->eud95_write(g_campaign->eud95_buttons_base+id*12,n);
  need89(g_campaign->eud95_read(g_campaign->eud95_buttons_base+id*12)==n,"Authored count did not read back");
 }
 need89(cursor==payload.size()&&sets==10&&rows==74,"Expected original G4 ten sets and74 rows");
 e.memory_hash=eud95_blob_hash95(e.strings,g_campaign->eud95_string_base)^eud95_blob_hash95(e.triggers,g_campaign->eud95_trigger_base);
 g_campaign->eud95_validate_buttons95(e);
 auto invalid=e;invalid.button_words[0x12345678]=0;rejected_buttons95(invalid);
 // Raw inactive descriptors/rows are preserved in test98; their reached
 // consumer checks are exercised by native_eud_commands98. The original
 // fixture still verifies all74authored rows and real native dispatch below.
 invalid=e;invalid.button_words[g_campaign->eud95_buttons_base+9*12]=65;g_campaign->eud95_validate_buttons95(invalid);
 bool countRejected=false;try{g_campaign->eud98_button_span_for98(invalid,9);}catch(const std::exception&){countRejected=true;}need89(countRejected,"Selected unbounded button count accepted");
 invalid=e;invalid.button_words[g_campaign->eud95_buttons_base+9*12+4]=0xfffffffcu;g_campaign->eud95_validate_buttons95(invalid);
 invalid=e;invalid.button_words[g_campaign->eud95_buttons_base+9*12+8]=7;g_campaign->eud95_validate_buttons95(invalid);
 invalid=e;invalid.button_words.erase(g_campaign->eud95_buttons_base+9*12);need89(g_campaign->eud96_button_word96(invalid,g_campaign->eud95_buttons_base+9*12)==8,"Missing count override did not retain original Science Vessel count");
 auto* vessel=g_ui->create_initial_unit(g_ui->get_unit_type(UnitTypes::Terran_Science_Vessel),{512,512},0);
 auto* target=g_ui->create_initial_unit(g_ui->get_unit_type(UnitTypes::Terran_Marine),{576,512},0);
 need89(vessel&&target,"Could not create native button control units");auto vesselId=g_ui->get_unit_id(vessel),targetId=g_ui->get_unit_id(target);
 selected_card_buttons95(vessel,target);
 vessel->energy=fp8::integer(200);g_ui->st.tech_researched[0][TechTypes::EMP_Shockwave]=true;g_ui->st.tech_researched[0][TechTypes::Irradiate]=true;
 g_ui->current_selection_clear();g_ui->current_selection_add(vessel);g_ui->on_selection(false);g_ui->refresh_card();
 need89(g_ui->card.size()==7,"Science Vessel callback visibility differs");
 const int slots[]={0,1,3,4,6,7,8};const char keys[]={'m','s','p','h'};for(unsigned i=0;i<4;++i)need89(g_ui->card[i].key==keys[i],"Authored hotkey changed");for(size_t i=0;i<g_ui->card.size();++i){need89(g_ui->card[i].eud_slot95==slots[i],"Authored slot changed");need89(g_ui->card[i].eud_icon95>=0,"Authored icon absent");need89(g_ui->card[i].label&&*g_ui->card[i].label,"Authored tooltip absent");}
 auto hash=sync89();auto reads=e.reads;for(int i=0;i<20;++i)g_ui->refresh_card();need89(sync89()==hash&&e.reads==reads,"Local button rendering changed canonical state");
 auto run=[&](play_ui::cmd_act act,TechTypes tech=TechTypes::None){g_ui->refresh_card();for(unsigned i=0;i<g_ui->card.size();++i)if(g_ui->card[i].act==act&&(tech==TechTypes::None||g_ui->card[i].tech==tech)){need89(g_ui->card[i].enabled,"Authored executable button disabled");need89(g_ui->run_command(0,i),"Authored command not dispatched");return;}throw std::runtime_error("Authored command absent");};
 run(play_ui::C_MOVE);need89(g_ui->targeting&&g_ui->pending_targ==play_ui::T_MOVE,"Custom Move did not enter native targeting");g_ui->issue_target({768,512});flush_buttons95();
 need89(vessel->order_type->id==Orders::Move||vessel->order_target.pos==xy(768,512),"Custom Move did not issue a simulation order");
 run(play_ui::C_STOP);flush_buttons95();need89(vessel->order_type->id==Orders::Stop,"Custom Stop did not execute");
 run(play_ui::C_SPELL,TechTypes::Defensive_Matrix);need89(g_ui->pending_spell_order==Orders::CastDefensiveMatrix,"Custom spell chose wrong native order");g_ui->issue_target(target->position);flush_buttons95();
 for(int i=0;i<40&&target->defensive_matrix_hp==0_fp8;++i)step_buttons95();
 need89(target->defensive_matrix_hp>0_fp8&&vessel->energy<fp8::integer(200),"Custom spell did not apply native effect and spend energy");
 while(g_ui->st.current_frame%4)step_buttons95();
 auto state=world_bytes89();auto saved=net_save();auto words=e.button_words;g_campaign->eud95_write(g_campaign->eud95_buttons_base+9*12,0);g_ui->refresh_card();need89(g_ui->card.empty(),"Count zero failed to remove custom controls");net_restore(saved);
 need89(g_ui->st.eud95.button_words==words,"Saved button table not restored");compare_world89(state,"Buttons changed restored native state");
 vessel=g_ui->get_unit(vesselId);target=g_ui->get_unit(targetId);need89(vessel&&target,"Button save lost native units");g_ui->current_selection_clear();g_ui->current_selection_add(vessel);g_ui->on_selection(false);g_ui->refresh_card();need89(g_ui->card.size()==7,"Restored custom card differs");
 std::cout<<"PASS "<<checks89<<" EUD button checks:10originalsets/74rows; slots/icons/hotkeys; canonical owner selection/group IDs independent of viewer/menu; native move,stop andDefensiveMatrix; pure UI hash; raw-state bounds and selected-count rejection; save restore\n";
 close_game();return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
