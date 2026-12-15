// General lazy BUTTON memory consumption and exact native command adapters.
#define EUD_COMMANDS97_NO_MAIN
#include "native_eud_commands97.cpp"
#undef EUD_COMMANDS97_NO_MAIN

static void commands98(const std::string& map){
 load95(map);auto& c=*g_campaign;c.eud95_initialize();c.st.trigger_timer=1000000;
 auto require=[&](bool value,const char* why){require95(value,why);};
 auto reject=[&](auto&& fn,const char* why){bool bad=false;try{fn();}catch(const std::exception&){bad=true;}require(bad,why);};
 auto spawn=[&](UnitTypes id){const auto* type=c.get_unit_type(id);unit_t* unit=nullptr;
  for(int y=128;y<c.game_st.map_height-128&&!unit;y+=128)for(int x=128;x<c.game_st.map_width-128&&!unit;x+=128){xy p(x,y);if(!c.unit_type_can_fit_at(type,p))continue;bool occupied=false;for(auto* other:c.find_units({p-xy(96,96),p+xy(96,96)})){(void)other;occupied=true;break;}if(!occupied)unit=c.create_initial_unit(type,p,0);}
  require(unit!=nullptr,"Cannot create command98 fixture unit");return unit;};
 auto select=[&](unit_t* u){c.clear_pending();c.menu=0;c.current_selection_clear();if(u)c.current_selection_add(u);c.on_selection(false);c.outgoing.clear();};
 using B=campaign_ui::eud95_button;
 auto button=[](uint32_t req,uint32_t act,unsigned pos=1,unsigned arg=0,unsigned icon=0){return B{uint16_t(pos),uint16_t(icon),req,act,uint16_t(arg),uint16_t(arg),0,0};};
 const uint32_t reserve=c.eud95_string_base+((c.st.eud95.strings.size()-8192)&~3u);
 auto write=[&](uint32_t at,const B& b){c.eud95_write(at,uint32_t(b.position)|uint32_t(b.icon)<<16);c.eud95_write(at+4,b.requirement);c.eud95_write(at+8,b.action);c.eud95_write(at+12,uint32_t(b.req_arg)|uint32_t(b.act_arg)<<16);c.eud95_write(at+16,uint32_t(b.label)|uint32_t(b.disabled_label)<<16);};
 auto meta=[&](unsigned id,uint32_t pointer,unsigned count){c.eud95_write(c.eud95_buttons_base+id*12,count);c.eud95_write(c.eud95_buttons_base+id*12+4,pointer);};
 auto install=[&](unit_t* u,std::initializer_list<B> rows){c.st.eud95.button_words.clear();unsigned i=0;for(auto b:rows)write(reserve+20*i++,b);meta(c.eud95_native_buttonset95(u),reserve,i);c.card.clear();require(c.custom_card95(u),"Controlled card not admitted");};
 auto* marine=spawn(UnitTypes::Terran_Marine);auto* bay=spawn(UnitTypes::Terran_Engineering_Bay);auto* covert=spawn(UnitTypes::Terran_Covert_Ops);auto* target=spawn(UnitTypes::Terran_SCV);
 const auto marineId=c.get_unit_id(marine),bayId=c.get_unit_id(bay),covertId=c.get_unit_id(covert),targetId=c.get_unit_id(target);
 select(nullptr);auto pristine=net_save();
 // All alias bytes remain ordinary storage. A valid eight-row Bay card extends
 // through the first Covert Ops record; only the Bay is rendered here.
 const uint32_t bayPointer=c.eud95_button_identity95(122),covertPointer=c.eud95_button_identity95(117);
 require(bayPointer==0x518480&&covertPointer==0x518510,"Original alias identities changed");
 for(unsigned i=0;i<8;++i)write(bayPointer+20*i,button(0x4282d0,0x4233f0,i+1));meta(122,bayPointer,8);
 c.eud95_validate_buttons95(c.st.eud95);auto raw=c.st.eud95.button_words;auto edited=net_save();
 select(bay);c.card.clear();require(c.custom_card95(bay)&&c.card.size()==8,"Valid expanded Bay alias did not render");
 const auto before=sync89();for(int i=0;i<8;++i){c.card.clear();c.custom_card95(bay);}require(sync89()==before,"Deferred card decoding changed canonical state");
 select(nullptr);net_restore(pristine);net_restore(edited);require(c.st.eud95.button_words==raw,"Inactive aliased record was lost across save/rewind");
 marine=c.get_unit(marineId);bay=c.get_unit(bayId);covert=c.get_unit(covertId);target=c.get_unit(targetId);
 c.current_selection_clear();c.current_selection_add(covert);c.card.clear();reject([&]{c.custom_card95(covert);},"Selecting invalid aliased requirement did not fail explicitly");
 c.current_selection_clear();c.st.eud95.button_words.clear();select(marine);
 // Hidden records do not consume icon/action bytes. A visible sentinel stops
 // before the following record's requirement or even its storage is consumed.
 c.u_set_status_flag(marine,unit_t::status_flag_burrowed);
 install(marine,{button(0x4283c0,0xdeadbeef,1,0,65535),button(0x4282d0,0x4233f0)});
 require(c.card.size()==1&&c.card[0].act==play_ui::C_STOP,"Hidden invalid action/icon was consumed");
 c.u_unset_status_flag(marine,unit_t::status_flag_burrowed);
 for(unsigned position:{10u,65535u}){install(marine,{button(0x4282d0,0xdeadbeef,position,0,65535),button(0xdeadbeef,0xdeadbeef)});require(c.card.empty(),"Beyond-card row did not stop cursor traversal");}
 // Retail has a monotonically advancing dialog cursor: duplicate authored
 // positions occupy the next remaining dialog instead of silently vanishing.
 install(marine,{button(0x4282d0,0x4233f0,3),button(0x4282d0,0x4233f0,3)});
 require(c.card.size()==2&&c.card[0].eud_slot95==2&&c.card[1].eud_slot95==3,"Duplicate positions did not consume successive dialogs");
 install(marine,{button(0x4282d0,0xdeadbeef)});
 require(c.card.size()==1&&c.card[0].act==play_ui::C_EUD_UNKNOWN98,"Unknown visible action was replaced by another command");
 auto out=c.outgoing;reject([&]{c.run_command(0,0);},"Unknown visible action executed");require(c.outgoing==out,"Unknown action emitted a native command");
 install(marine,{button(0x4286e0,0xdeadbeef)});require(!c.card[0].enabled&&c.run_command(0,0)&&c.outgoing==out,"Disabled action was executed");
 c.card.clear();write(reserve,button(0xdeadbeef,0x4233f0));reject([&]{c.custom_card95(marine);},"Reached unknown requirement was ignored");
 // Hardware hotkeys and touch tokens resolve the current authored card.
 install(marine,{button(0x4282d0,0x4233f0)});int staleToken=c.command_token(c.card[0]);write(reserve+0,button(0x4282d0,0x424440));
 native_window::event_t key{};key.type=native_window::event_t::type_key_down;key.sym='s';c.outgoing.clear();c.handle_game_input(key);require(c.outgoing.empty()&&!c.targeting,"Keyboard executed stale Stop after live action edit");
 native_window::event_t click{};click.type=native_window::event_t::type_command_button;click.command_index=0;click.command_token=staleToken;c.handle_game_input(click);require(c.outgoing.empty()&&!c.targeting,"Touch executed stale command token");
 key.sym='m';c.handle_game_input(key);require(c.targeting&&c.pending_targ==play_ui::T_MOVE,"Keyboard ignored current authored action");c.targeting=false;c.clear_pending();
 install(marine,{button(0x4282d0,0x423180)});write(reserve,button(0x4282d0,0x4233f0));key.sym=27;key.scancode=41;c.handle_game_input(key);require(c.outgoing.empty(),"Escape executed stale authored Cancel");
 auto bytearg=button(0x428960,0x423180,1,0xff00u);select(marine);install(marine,{bytearg});require(c.eud95_read(reserve+12)==0xff00ff00u,"Requirement argument high byte was destroyed");
 require(c.card.empty()||c.card[0].act==play_ui::C_EUD_UI97,"Low-byte requirement argument was not decoded");
 // Bounds are checked by actual consumption. Zero count never reads pointer;
 // nine occupied dialogs do not dereference a declared tenth unavailable row.
 c.st.eud95.button_words.clear();meta(0,0xffffffffu,0);c.card.clear();require(c.custom_card95(marine)&&c.card.empty(),"Zero count consumed invalid pointer");
 meta(0,0xfffffffcu,2);reject([&]{c.custom_card95(marine);},"Wrapped/unknown button address was consumed");
 meta(0,reserve,65);reject([&]{c.custom_card95(marine);},"Selected unbounded row count accepted");
 const uint32_t last=c.eud95_string_base+uint32_t(c.st.eud95.strings.size()-180);require(!(last&3u),"Fixture string tail is not aligned");
 meta(0,last,64);for(unsigned i=0;i<9;++i)write(last+20*i,button(0x4282d0,0x4233f0,i+1));c.card.clear();require(c.custom_card95(marine)&&c.card.size()==9,"Decoder read unreachable rows past dialog9");
 write(last+160,button(0x4283c0,0x4233f0,9));c.u_set_status_flag(marine,unit_t::status_flag_burrowed);c.card.clear();reject([&]{c.custom_card95(marine);},"Reached truncated row did not fail safely");c.u_unset_status_flag(marine,unit_t::status_flag_burrowed);
 c.st.eud95.button_words.clear();select(nullptr);meta(0,0,1);auto incomplete=net_save();c.st.eud95.button_words.clear();net_restore(incomplete);require(c.st.eud95.button_words.at(c.eud95_buttons_base+4)==0,"Inactive incomplete definition was rejected from save");
 reject([&]{c.eud98_button_span_for98(c.st.eud95,0);},"Selected null pointer was consumed");c.st.eud95.button_words.clear();marine=c.get_unit(marineId);bay=c.get_unit(bayId);target=c.get_unit(targetId);
 auto invalid=c.st.eud95;invalid.button_words[0x12345678]=1;reject([&]{c.eud95_validate_buttons95(invalid);},"Invalid storage address passed admission");
 // The original selected count is a WORD, and byte-aligned raw arrays
 // are legal. All unconsumed high bytes stay intact in canonical storage.
 auto rawrow=button(0x4282d0,0x4233f0);uint8_t packed[20]{};auto put16=[](uint8_t* p,uint16_t v){p[0]=v;p[1]=v>>8;};
 put16(packed,rawrow.position);c.eud95_put(packed+4,rawrow.requirement);c.eud95_put(packed+8,rawrow.action);
 const uint32_t unaligned=reserve+1;for(unsigned i=0;i<20;++i){uint32_t a=unaligned+i,shift=(a&3u)*8;c.eud95_write(a&~3u,uint32_t(packed[i])<<shift,255u<<shift);}
 meta(0,reserve+1,0xabcd0001u);select(marine);c.card.clear();require(c.custom_card95(marine)&&c.card.size()==1&&c.eud95_read(c.eud95_buttons_base)==0xabcd0001u,"Raw count highWORD or unaligned row was not preserved/decoded");
 c.st.eud95.button_words.clear();install(marine,{button(0x4282d0,0x4233f0)});write(reserve,button(0x4282d0,0x4233f0,1,0,65535));c.card.clear();reject([&]{c.custom_card95(marine);},"Reached invalid icon was consumed");c.st.eud95.button_words.clear();
 // Distinct callbacks use distinct native packets/orders, including when a map
 // assigns one to a different unit type. Engine permission remains authoritative.
 auto* carrier=spawn(UnitTypes::Protoss_Carrier);auto* reaver=spawn(UnitTypes::Protoss_Reaver);
 auto* scourge=spawn(UnitTypes::Zerg_Scourge);select(carrier);
 for(auto row:std::initializer_list<std::pair<uint32_t,Orders>>{{0x424200,Orders::CarrierAttack},{0x4241a0,Orders::ReaverAttack},{0x424320,Orders::AttackDefault}}){
  install(carrier,{button(0x4282d0,row.first)});require(c.run_command(0,0),"Special attack callback did not enter targeting");c.issue_target(target->position);
  require(c.outgoing.size()>2&&c.outgoing[c.outgoing.size()-2]==unsigned(row.second),"Special attack lost its exact unit-target order");c.outgoing.clear();
  c.issue_target(xy(2900,2900));require(c.outgoing.size()>2&&c.outgoing[c.outgoing.size()-2]==unsigned(row.first==0x424320?Orders::AttackDefault:Orders::AttackMove),"Special attack lost its exact ground-target order");c.outgoing.clear();
 }
 for(auto pair:std::initializer_list<std::pair<unit_t*,uint32_t>>{{carrier,0x424200},{reaver,0x4241a0},{scourge,0x424320}}){
  select(pair.first);install(pair.first,{button(0x4282d0,pair.second)});c.run_command(0,0);c.issue_target(target->position);apply_pending95();
  auto expected=pair.second==0x424200?Orders::CarrierAttack:pair.second==0x4241a0?Orders::ReaverAttack:pair.first->unit_type->attack_unit->id;

  require(pair.first->order_type->id==expected,"Special attack did not reach native simulation");
 }
 for(auto pair:std::initializer_list<std::pair<unit_t*,uint32_t>>{{carrier,0x4233d0},{reaver,0x4233b0}}){select(pair.first);install(pair.first,{button(0x4282d0,pair.second)});c.run_command(0,0);
  require(!c.outgoing.empty()&&c.outgoing.back()==(pair.second==0x4233d0?27:28),"Special Stop was replaced by ordinary queued Stop");apply_pending95();require(pair.first->order_type->id==(pair.second==0x4233d0?Orders::CarrierStop:Orders::ReaverStop),"Special Stop did not reach native simulation");}
 select(carrier);install(carrier,{button(0x4282d0,0x424260)});c.run_command(0,0);c.issue_target(xy(2900,2900));require(c.outgoing[c.outgoing.size()-2]==unsigned(Orders::ReaverCarrierMove),"Carrier/Reaver ground Move lost native order");apply_pending95();require(carrier->order_type->id==Orders::ReaverCarrierMove,"Carrier Move did not reach native simulation");
 c.issue_target(target->position);require(c.outgoing[c.outgoing.size()-2]==unsigned(Orders::Follow),"Carrier/Reaver unit Move lost Follow order");c.outgoing.clear();
 install(carrier,{button(0x4282d0,0x424440)});c.run_command(0,0);require(c.pending_eud_target_unit98<0&&c.pending_eud_target_ground98<0,"Ordinary cursor retained EUD order policy");
 // New requirement identities exercise active selection, disabled ammo rows,
 // producer count and cloak state instead of just checking numeric recognition.
 select(carrier);require(c.eud95_button_condition95(button(0x4286e0,0x424200),carrier)==0,"Empty Carrier should keep disabled attack");
 select(reaver);require(c.eud95_button_condition95(button(0x4286a0,0x4241a0),reaver)==0,"Empty Reaver should keep disabled attack");
 c.trigger_add_unit_hangar(carrier,1);c.trigger_add_unit_hangar(reaver,1);
 select(carrier);require(c.eud95_button_condition95(button(0x4286e0,0x424200),carrier)==1,"Real Interceptor did not enable Carrier attack");
 select(reaver);require(c.eud95_button_condition95(button(0x4286a0,0x4241a0),reaver)==1,"Real Scarab did not enable Reaver attack");
 select(marine);c.current_selection_add(carrier);require(c.eud95_button_condition95(button(0x4286e0,0x424200),marine)==1,"Secondary Carrier ammo ignored");
 auto* nydus=spawn(UnitTypes::Zerg_Nydus_Canal);select(nydus);install(nydus,{button(0x428340,0x423c40,1,134)});require(c.card.size()==1&&c.card[0].enabled,"Unlinked Nydus lost exit command");
 require(c.run_command(0,0)&&c.pending_nydus&&c.pending_build->id==UnitTypes::Zerg_Nydus_Canal,"Nydus callback did not enter native exit placement");
 nydus->building.nydus.exit=nydus;require(c.eud95_button_condition95(button(0x428340,0x423c40),nydus)<0,"Linked Nydus retained exit command");nydus->building.nydus.exit=nullptr;
 install(nydus,{button(0x4282d0,0x423c40,1,0)});c.run_command(0,0);require(c.pending_build->id==UnitTypes::Terran_Marine&&c.pending_nydus,"Nydus callback discarded authored type argument");c.clear_pending();
 auto* hatch=spawn(UnitTypes::Zerg_Hatchery);select(hatch);require(c.eud95_button_condition95(button(0x428500,0x423930),hatch)==1&&c.eud95_button_condition95(button(0x429740,0x4244a0),hatch)==1,"Hatchery upgrading-only card lost larva/rally controls");
 require(c.eud95_button_condition95(button(0x428500,0x423930),marine)<0,"Non-Hatchery acquired upgrading larva row");
 select(marine);c.current_selection_add(carrier);c.u_set_status_flag(marine,unit_t::status_flag_burrowed);require(c.eud95_button_condition95(button(0x428360,0x4233f0),marine)<0,"Mixed burrow states exposed uniform-stop row");c.u_set_status_flag(carrier,unit_t::status_flag_burrowed);require(c.eud95_button_condition95(button(0x428360,0x4233f0),marine)==1,"Matching burrow states hid uniform-stop row");c.u_unset_status_flag(marine,unit_t::status_flag_burrowed);c.u_unset_status_flag(carrier,unit_t::status_flag_burrowed);
 auto* ghost=spawn(UnitTypes::Terran_Ghost);select(ghost);c.st.game->tech_available[0][TechTypes::Personnel_Cloaking]=true;c.st.tech_researched[0][TechTypes::Personnel_Cloaking]=true;ghost->energy=100_fp8;
 auto cloak=button(0x4293e0,0x423730,1,unsigned(TechTypes::Personnel_Cloaking)),decloak=button(0x429370,0x423270,1,unsigned(TechTypes::Personnel_Cloaking));
 require(c.eud95_button_condition95(cloak,ghost)==1&&c.eud95_button_condition95(decloak,ghost)<0,"Visible Ghost cloak/decloak state differs");c.u_set_status_flag(ghost,unit_t::status_flag_requires_detector);require(c.eud95_button_condition95(cloak,ghost)<0&&c.eud95_button_condition95(decloak,ghost)==1,"Cloaked Ghost button state differs");c.u_set_status_flag(ghost,unit_t::status_flag_passively_cloaked);require(c.eud95_button_condition95(cloak,ghost)<0&&c.eud95_button_condition95(decloak,ghost)<0,"Free cloak exposed active cloak controls");
 c.st.eud95.button_words.clear();select(nullptr);
 std::cout<<"PASS "<<checks95<<" command98 checks: alias/save admission, reached-only requirements/icons/actions, nine-dialog traversal, native Carrier/Reaver/suicide/Nydus orders and new requirement states\n";
}
static void zombie98(const std::string& map){
 load95(map);std::cout<<"PHASE original Zombie loaded units="<<all89()<<'\n';
 for(int i=0;i<1200&&!g_ui->outcome;++i){if(g_ui->st.current_frame%4==0){std::array<std::vector<uint8_t>,8> batch;net_apply_all(batch);}net_step();if(i%240==0)render89();}
 require95(g_campaign->ai_error.empty(),"Original Zombie reported AI error");require95(g_ui->st.current_frame==1200||g_ui->outcome,"Original Zombie stopped");
 std::cout<<"PASS original Zombie startup probe frame="<<g_ui->st.current_frame<<" units="<<all89()<<" outcome="<<g_ui->outcome<<" eud="<<g_ui->st.eud95.executed<<'\n';
}
int main(int argc,char** argv){try{std::cout.setf(std::ios::unitbuf);require95(argc==3||argc==4,"Usage: native-eud-commands98 CORE EUD_MAP [ZOMBIE_MAP]");core89(argv[1]);if(argc==4)zombie98(argv[3]);callbacks96(argv[2]);commands97(argv[2]);commands98(argv[2]);close_game();return 0;}catch(const std::exception& error){std::cerr<<"FAIL "<<error.what()<<'\n';return 1;}}
