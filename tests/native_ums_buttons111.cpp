// Requirement bytes alter permission, never the command-card's fixed layout.
#define main retained_main111
#include "native_ums_integration89.cpp"
#undef main
static_assert(native_replay::ENGINE==111,"Requires current engine111");
static int select111(unit_t*u,TechTypes tech=TechTypes::None){
 auto& c=*g_campaign;c.current_selection_clear();c.current_selection_add(u);c.menu=0;c.refresh_card();int result=-1;
 for(unsigned i=0;i<c.card.size();++i)if(c.card[i].act==play_ui::C_SPELL&&c.card[i].tech==tech)result=int(i);return result;
}
static void card111(unit_t*u,bool authored){
 auto&c=*g_campaign;auto before=world_bytes89();int index=select111(u,TechTypes::Mind_Control);
 need89(index>=0,"Dark Archon lacks Mind Control");need89(c.card[index].enabled,"Researched Mind Control disabled");
 need89(c.card.size()==7,"Unrelated train/morph command added to Dark Archon");
 for(const auto&b:c.card)need89(b.act!=play_ui::C_TRAIN&&b.act!=play_ui::C_MORPH,"Requirement edit created a button");
 need89(c.card[index].eud_slot95==(authored?7:-1),"Stock Mind Control slot changed");
 compare_world89(before,"Reading command card mutated game state");
}
static void stock111() {
 auto& c=*g_campaign;auto before=world_bytes89();unsigned rows=0,submenus=0;
 for(unsigned id=0;id<250;++id){auto span=c.eud98_button_span_for98(c.st.eud95,id);
  for(unsigned i=0;i<span.count;++i){auto* bytes=c.eud95_button_blob95(c.st.eud95,span.pointer+i*20,20);need89(bytes,"Original stock row is outside retained data");auto b=c.eud95_decode_button95(bytes);b.req_arg=uint8_t(b.req_arg);
   need89(c.eud98_button_requirement98(b),"Original stock requirement callback missing");need89(c.eud98_button_action98(b),"Original stock action callback missing");++rows;
  }
 }
 for(auto type:{UnitTypes::Terran_SCV,UnitTypes::Protoss_Probe,UnitTypes::Zerg_Drone,UnitTypes::Terran_Barracks,UnitTypes::Protoss_High_Templar}){
  auto*u=find89(type,0);need89(u,"Compatibility unit missing");select111(u);need89(!c.card.empty()&&c.card.size()<=9,"Stock card is empty or exceeds nine slots");
  std::vector<int> menus;for(unsigned i=0;i<c.card.size();++i){const auto&b=c.card[i];need89(b.eud_slot95>=0&&b.eud_slot95<9,"Stock row has no valid screen slot");if(b.act==play_ui::C_EUD_MENU95)menus.push_back(int(i));}
  for(auto index:menus){select111(u);need89(c.run_command(0,index)&&c.menu>=1000,"Stock worker submenu cannot open");need89(!c.card.empty()&&c.card.size()<=9,"Worker submenu has no valid command rows");bool cancel=false;for(const auto&b:c.card){need89(b.eud_slot95>=0&&b.eud_slot95<9,"Submenu lost its authored slot");cancel=cancel||(b.key=='\x1b');}need89(cancel,"Worker submenu lacks Cancel");++submenus;}
 }
 need89(rows>400&&submenus>=3,"Stock callback/submenu sweep did not exercise its intended coverage");compare_world89(before,"Stock menu inspection changed simulation");std::cout<<"STOCK rows="<<rows<<" submenus="<<submenus<<"\n";
}
static void input111(bool enabled){
 if(!enabled||g_ui->st.current_frame!=24)return;
 auto*u=find89(UnitTypes::Protoss_Dark_Archon,0);auto*target=find89(UnitTypes::Terran_Marine,1);need89(u&&target,"Cast fixture lost its units");
 auto&c=*g_campaign;int index=select111(u,TechTypes::Mind_Control);need89(index>=0,"No cast button");
 need89(c.run_command(0,index)&&c.targeting&&c.pending_spell_order==Orders::CastMindControl,"Mind Control did not target a unit");
 need89(c.select_get_unit_at(target->position)==target,"Visible target not hit-testable");c.issue_target(target->position);c.targeting=false;
}
static void init111(const char*path){close_game();open_archive(3,path);int r[8]={2,1},c[8]={1,2};configured_init(640,480,0,r,c,2,true,false,false,nullptr,false,false,true,nullptr,nullptr,0,2,24,0);}
int main(int argc,char**argv){try{
 std::cout<<std::unitbuf;need89(argc==5,"CORE MAP AUTHORED INPUT");core89(argv[1]);bool authored=std::atoi(argv[3]),input=std::atoi(argv[4]);init111(argv[2]);
 std::vector<uint64_t>hashes;std::vector<uint8_t>saved;uint32_t targetId=0;bool captured=false;
 for(int f=0;f<240;++f){if(f==12){
  auto*u=find89(UnitTypes::Protoss_Dark_Archon,0);need89(u,"Caster missing");card111(u,authored);targetId=g_ui->get_unit_id(find89(UnitTypes::Terran_Marine,1)).raw_value;
  need89(g_ui->unit_can_build(u,g_ui->get_unit_type(UnitTypes::Terran_Marine))==authored,"Authored requirement did not alter actual producer permission");
  if(authored)stock111();saved=save_game();}
  input111(input);native_step();hashes.push_back(sync89());auto*t=g_ui->get_unit(unit_id{targetId});if(t&&t->owner==0)captured=true;
 }
 need89(captured==input,"Mind Control ownership result incorrect");need89(!g_ui->outcome,"Fixture ended unexpectedly");
 auto expected=world_bytes89();auto replay=native_replay::save();restore_game(saved);card111(find89(UnitTypes::Protoss_Dark_Archon,0),authored);
 while(g_ui->st.current_frame<240){input111(input);native_step();}compare_world89(expected,"Command-card cast diverged after save/restore");
 native_replay::open(replay.data(),replay.size());for(auto h:hashes){native_step();need89(sync89()==h,"Command-card cast replay diverged");}compare_world89(expected,"Replay world differs");
 std::cout<<"RESULT {\"engineVersion\":111,\"passed\":true,\"authoredRequirements\":"<<(authored?"true":"false")<<",\"inputEnabled\":"<<(input?"true":"false")<<",\"ownershipChanged\":"<<(captured?"true":"false")<<",\"frames\":240,\"checks\":"<<checks89<<",\"saveVerified\":true,\"replayVerified\":true}\n";return 0;
 }catch(const std::exception&e){std::cerr<<"RESULT {\"engineVersion\":111,\"passed\":false,\"error\":"<<json89(e.what())<<"}\n";return 1;}}
