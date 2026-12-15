// Verified stock BUTTON data, sparse metadata and actual native command dispatch.
#define main stockbuttons96_retained_main
#include "native_ums_integration89.cpp"
#undef main
static unsigned checks96=0;
static void need96(bool value,const char* message){++checks96;need89(value,message);}
static void reject96(const eud_state95& e){bool failed=false;try{g_campaign->eud95_validate_buttons95(e);}catch(const std::exception&){failed=true;}need96(failed,"Invalid stock button pointer admitted");}
int main(int argc,char** argv){try{
 need96(argc==4,"Usage: native-eud-stockbuttons96 CORE EUD_MAP RETAIL_1161_PE");
 std::ifstream file(argv[3],std::ios::binary);need96(file.good(),"Missing caller-owned retail PE");std::vector<uint8_t> pe{std::istreambuf_iterator<char>(file),{}};
 core89(argv[1]);open_archive(3,argv[2]);auto chk=read_asset(3,"staredit/scenario.chk");auto owners=owner_bytes89(chk,"OWNR"),sides=owner_bytes89(chk,"SIDE");
 int races[8]{},controllers[8]{};for(int p=0;p<8;p++){races[p]=sides[p]<3?sides[p]:1;controllers[p]=owners[p]==6||owners[p]==2?(p==0?1:0):owners[p]==5||owners[p]==1?2:0;}
 configured_init(640,480,0,races,controllers,2,true,false,false,nullptr,false,false,true);g_campaign->eud95_initialize();auto& c=*g_campaign;auto& e=c.st.eud95;
 auto original=[&](uint32_t a){need96(size_t(a-0x400000)+4<=pe.size(),"Retail button fixture is truncated");return c.eud95_le(pe.data()+a-0x400000);};
 for(uint32_t a=0x515be8;a<0x5193a0;a+=4)need96(c.eud95_read(a)==original(a),"Virtual original button data differs from verified executable");
 for(uint32_t a=0x5187e8;a<0x5193a0;a+=4)c.eud95_write(a,original(a));
 need96(e.button_words.empty(),"Original button metadata retained redundant overrides");c.eud95_validate_buttons95(e);
 constexpr uint32_t set=0x5187e8+19*12;
 c.eud95_write(set,6);c.eud95_write(set+4,0x517c10);c.eud95_validate_buttons95(e);
 need96(e.button_words.size()==1&&!e.button_words.count(set),"Original count was not inherited for stock alias");
 need96(c.eud95_read(set+8)==2,"Original connected button set was discarded");
 const auto* type=c.get_unit_type(UnitTypes::Hero_Jim_Raynor_Vulture);unit_t* unit=nullptr;
 for(int y=128;y<c.game_st.map_tile_height*32-128&&!unit;y+=96)for(int x=128;x<c.game_st.map_tile_width*32-128&&!unit;x+=96){xy p(x,y);if(!c.unit_type_can_fit_at(type,p))continue;bool blocked=false;for(auto* n:c.find_units({p-xy(64,64),p+xy(64,64)})){(void)n;blocked=true;break;}if(!blocked)unit=c.create_initial_unit(type,p,0);}
 need96(unit!=nullptr,"Could not create native stock-button fixture unit");unit->vulture.spider_mine_count=3;
 c.current_selection_clear();c.current_selection_add(unit);c.on_selection(false);c.refresh_card();need96(c.card.size()==6,"Stock Vulture alias did not expose six genuine buttons");
 unsigned mineSlot=99;for(unsigned i=0;i<c.card.size();++i){need96(c.card[i].eud_slot95>=0,"Stock alias fell back to unrelated unit card");if(c.card[i].act==play_ui::C_SPELL&&c.card[i].tech==TechTypes::Spider_Mines)mineSlot=i;}
 need96(mineSlot<6&&c.card[mineSlot].enabled,"Stock Spider Mines callback is absent or disabled");
 auto beforeRender=world89();c.refresh_card();need96(world89()==beforeRender,"Stock button rendering changed simulation");
 need96(c.run_command(0,mineSlot)&&c.targeting&&c.pending_spell_order==Orders::PlaceMine,"Stock Spider Mines callback did not enter native targeting");
 c.issue_target(unit->position);auto commands=std::move(c.outgoing);c.outgoing.clear();need96(!commands.empty(),"Stock button produced no simulation command");net_validate(commands.data(),commands.size());c.apply_commands(0,commands.data(),commands.size());
 // Isolate this command test from the original map's unrelated startup code.
 c.st.trigger_timer=1000000;
 for(unsigned i=0;i<180&&unit->vulture.spider_mine_count==3;i++)c.state_functions::next_frame();
 need96(unit->vulture.spider_mine_count==2&&count89(UnitTypes::Terran_Vulture_Spider_Mine,0)>0,"Stock button did not create a real mine or consume its charge");
 auto saved=save_game();auto aliases=e.button_words;auto savedWorld=world89();c.eud95_write(set+4,original(set+4));need96(e.button_words.empty(),"Restoring original pointer did not erase alias");restore_game(saved);
 need96(e.button_words==aliases&&world89()==savedWorld,"Stock button alias changed on restore");
 auto bad=e;bad.button_words[set+4]=0x515be4;reject96(bad);bad=e;bad.button_words[set+4]=0x5187e4;reject96(bad);bad=e;bad.button_words[set]=65;reject96(bad);
 c.eud95_write(set,0,0xff);need96(c.eud95_read(set)==0,"Partial count write ignored stock baseline");c.eud95_write(set,6,0xff);need96(!e.button_words.count(set),"Partial count restoration retained redundant state");
 uint32_t body=original(0x517c10);c.eud95_write(0x517c10,body^1);need96(c.eud95_read(0x517c10)==(body^1),"Read-only stock button subtract/restore shadow missing");c.eud95_write(0x517c10,body);need96(c.eud95_read_shadow.empty(),"Restored stock button shadow leaked");
 std::cout<<"PASS "<<checks96<<" stockbuttons EUD96 checks\n";close_game();return 0;
}catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}}
