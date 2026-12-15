// Exercise the exact scenario archives bundled in the APK, not test-only clones.
#include "../native/runtime.cpp"
#include <iostream>
#include <sstream>
using namespace bwgame;
static int checks=0;
static void check(bool b,const char* why){++checks;if(!b)throw std::runtime_error(why);}
static unit_t* find(UnitTypes type,int player){for(auto* u:ptr(g_ui->st.player_units[player]))if(!g_ui->unit_dying(u)&&g_ui->unit_is(u,type))return u;return nullptr;}
static void load(const char* file){
 close_game();open_archive(3,std::string("app/src/main/assets/ums/")+file);
 int races[8]={2,1,1,1,1,1,1,1},controllers[8]={1,0,0,0,0,0,2,0};
 configured_init(640,480,0,races,controllers,1,true,false,false,nullptr,false,false,true);
 check(g_campaign&&g_campaign->use_map_settings,"Lab did not load as UMS");
}
static void step(int n){for(int i=0;i<n;++i)native_step();}
static void presentation(){
 load("StarDroid_UmsNamesTextCarrierLab.scx");
 auto* carrier=find(UnitTypes::Protoss_Carrier,0);auto* target=find(UnitTypes::Terran_Command_Center,6);
 check(carrier&&target,"Lab lacks carrier/target");
 check(!g_ui->u_invincible(target),"Lab target cannot be attacked");
 check(std::string(g_ui->unit_name(UnitTypes::Terran_Marine))==u8"Café Test Marine","Custom UTF-8 lab name missing");
 bool launched=false,damaged=false,refreshA=false,refreshB=false;int attackFrames=0;
 for(int frame=0;frame<1500;++frame){
  native_step();launched|=carrier->carrier.outside_count>0;damaged|=target->hp<target->unit_type->hitpoints;
  g_ui->current_selection={g_ui->get_unit_id(carrier)};g_ui->refresh_card();
  if(carrier->order_type->id==Orders::CarrierFight){
   ++attackFrames;std::istringstream lines(g_ui->card_text.c_str());std::string line;bool active=false;
   while(std::getline(lines,line))if(line.size()>2&&line[0]=='a'&&line[1]=='\t'){
    std::istringstream columns(line);std::string field;for(int n=0;n<10;++n)std::getline(columns,field,'\t');active=field=="1";
   }check(active,"Bundled Carrier attack button is not highlighted");
  }
  std::istringstream events(g_campaign->events.c_str());std::string row;
  while(std::getline(events,row)){std::istringstream columns(row);int type,index;columns>>type>>index;
   if(type==9&&index>0&&size_t(index)<=g_ui->game_st.map_strings.size()){
    const auto& text=g_ui->game_st.map_strings[index-1];
    refreshA|=text.find("REFRESH A")!=a_string::npos;refreshB|=text.find("REFRESH B")!=a_string::npos;
   }
  }g_campaign->events.clear();
 }
 check(launched&&damaged&&attackFrames>100,"Bundled Carrier never sustained real interceptor damage");
 check(refreshA&&refreshB,"Both preserved text refresh phases did not run");
 check(!g_ui->outcome,"Diagnostic lab unexpectedly ended");
 std::cout<<"PASS bundled Names/Text/Carrier lab: exact custom name, launch, damage, Attack highlight, both text phases, 1500 frames\n";
}
static void lights(){
 load("StarDroid_UmsLightsStackingLab.scx");
 auto* probe=find(UnitTypes::Protoss_Probe,0);auto* pylon=find(UnitTypes::Protoss_Pylon,0);
 check(probe&&pylon,"Lights lab lacks Probe/Pylon");
 auto probeId=g_ui->get_unit_id(probe);auto site=pylon->position;
 g_ui->current_selection={probeId};g_ui->assign_group(1);step(5);
 check(g_ui->st.shared_vision[0]&1,"Lights did not start ON");
 bool off=false;for(int f=0;f<800;++f){native_step();if(!(g_ui->st.shared_vision[0]&1)){off=true;break;}}
 check(off,"Timed lab OFF script never ran");step(101);
 check(g_ui->unit_hidden_by_fog(probe),"Timed OFF leaves worker visible");
 g_ui->current_selection.clear();g_ui->recall_group(1);check(g_ui->current_selection.size()==1,"Probe control group lost while dark");
 auto* type=g_ui->get_unit_type(UnitTypes::Protoss_Pylon);
 check(g_ui->can_place_building(probe,0,type,site,false,false),"Lights lab does not permit dark stacked preview");
 uint32_t id=probeId.raw_value;g_ui->cmds.select(&id,1);xy tile=(site-type->placement_size/2)/32;
 g_ui->cmds.build(Orders::PlaceProtossBuilding,UnitTypes::Protoss_Pylon,tile.x,tile.y);
 step(110);int stacked=0;for(auto* u:ptr(g_ui->st.player_units[0]))if(!g_ui->unit_dying(u)&&g_ui->unit_is(u,UnitTypes::Protoss_Pylon)&&u->position==site)++stacked;
 check(stacked==2,"Normal Probe command did not stack a Pylon during timed blackout");
 bool on=false;for(int f=0;f<400;++f){native_step();if(g_ui->st.shared_vision[0]&1){on=true;break;}}
 check(on,"Timed lab ON script never returned");step(101);
 check(!g_ui->unit_hidden_by_fog(probe),"Timed ON did not reveal Probe");
 check(!g_ui->can_place_building(probe,0,type,site,false,false),"Lit stacked site permits a third placement");
 auto saved=save_game();restore_game(saved);check(g_ui->st.shared_vision[0]&1,"Save/load loses ON state");
 std::cout<<"PASS bundled Lights/Stacking lab: timed OFF/ON, hidden Probe, control group, ordinary Pylon construction stacked exactly, lit rejection and save/load\n";
}
int main(int argc,char** argv){try{
 check(argc==2,"Usage: native-ums-labs90 CORE_MPQS");std::string p=argv[1];
 open_archive(0,p+"/StarDat.mpq");open_archive(1,p+"/BrooDat.mpq");open_archive(2,p+"/patch_rt.mpq");
 presentation();lights();close_game();std::cout<<"PASS "<<checks<<" bundled feature lab checks\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<"\n";return 1;}}
