// Real native UI portrait routing with caller-owned retail campaign data.
// No original game bytes are included in this source.
#include "../native/runtime.cpp"
#include <fstream>
#include <iostream>
#include <set>
using namespace bwgame;
using U=UnitTypes;
static unsigned checks144=0, selected144=0, missions144=0, bw144=0;
static void check144(bool pass,const std::string& why){++checks144;if(!pass)throw std::runtime_error(why);}
static bool zerg_advisor144(int t){return(t>=131&&t<=149)||t==191||t==194||t==197||t==201;}
static bool protoss_advisor144(int t){return(t>=154&&t<=167)||(t>=169&&t<=172)||t==174||t==175||t==189||t==193||t==196||t==199;}
static int expected144(int type,bool bw){int raw=value_query(11,type);if(!bw)return raw;return zerg_advisor144(type)?35:protoss_advisor144(type)?51:raw;}
static void select144(unit_t* u){g_ui->current_selection_clear();g_ui->current_selection_add(u);g_ui->on_selection(false);}
static void raw_matrix144(){for(int t=0;t<228;++t)check144(value_query(63,t)==value_query(11,t),"Non-campaign portrait changed type="+std::to_string(t));}
static void load144(const std::string& mpq,int mission){close_game();open_archive(3,mpq);openbw_init_campaign(640,480,mission);g_ui->fog_player=-1;}
static void map_matrix144(const std::string& mpq,std::ofstream& census){
 for(const auto& entry:web_campaigns){
  load144(mpq,entry.code);++missions144;bw144+=entry.expansion;
  check144(g_campaign&&g_campaign->presentation_mission==entry.code,"Campaign identity not initialized");
  check144(!g_campaign->use_map_settings&&!g_campaign->melee_ai&&!g_campaign->network_scenario&&!g_ui->game_st.eud_enabled95,"Retail campaign unexpectedly in custom/EUD mode");
  check144(g_ui->get_unit_type(U(152))->portrait==35&&g_ui->get_unit_type(U(78))->portrait==51,"Owned reference DAT is not retail Daggoth/Fenix");
  const auto before=sim_checksum(g_ui->st);const auto outgoing=g_ui->outgoing;
  for(int t=0;t<228;++t){
   check144(value_query(63,t)==expected144(t,entry.expansion),"Portrait mismatch mission="+std::to_string(entry.code)+" type="+std::to_string(t));
   check144(value_query(11,t)==g_campaign->unit_portrait(U(t)),"Raw portrait query changed");
  }
  check144(value_query(63,-1)==-1&&value_query(63,228)==-1&&value_query(63,100000)==-1,"Out-of-range selection portrait accepted");
  unsigned mapped=0,units=0;std::set<int> owners;
  for(int owner=0;owner<12;++owner)for(auto* u:ptr(g_ui->st.player_units[owner])){
   if(!u->sprite||g_ui->unit_dying(u)||g_ui->u_loaded(u))continue;
   const int type=int(u->unit_type->id);select144(u);int shown=value_query(1,0);
   check144(shown==type,"Real selected unit type differs");
   check144(value_query(63,shown)==expected144(type,entry.expansion),"Real placed unit portrait mismatch");
   ++selected144;++units;owners.insert(owner);mapped+=value_query(63,shown)!=value_query(11,shown);
  }
  check144(sim_checksum(g_ui->st)==before&&g_ui->outgoing==outgoing,"Portrait queries or local selection altered simulation/network");
  census<<entry.code<<'\t'<<entry.expansion<<'\t'<<units<<'\t'<<mapped<<'\t';for(auto owner:owners)census<<owner<<',';census<<'\n';
  std::cout<<"PASS mission "<<entry.code<<" actualUnits="<<units<<" substituted="<<mapped<<"\n";
 }
}
static void modes144(const std::string& mpq){
 load144(mpq,408);
 check144(value_query(63,147)==35&&value_query(63,148)==35&&value_query(63,201)==35,"Retail Overmind/Cocoon building substitution absent");
 check144(value_query(63,130)==33&&value_query(63,151)==34&&value_query(63,152)==35&&value_query(63,168)==41,"Special building portrait changed");
 // No ownership, race-console, or observer-specific rule exists in retail.
 for(int viewer=0;viewer<12;++viewer){g_ui->my_player=viewer;for(int owner=0;owner<12;++owner){
  for(auto* u:ptr(g_ui->st.player_units[owner]))if(u->sprite&&g_ui->ut_building(u)&&!g_ui->unit_dying(u)){select144(u);check144(value_query(63,int(u->unit_type->id))==expected144(int(u->unit_type->id),true),"Owner-dependent substitution");break;}
 }}g_ui->my_player=6;
 // Guard all non-retail presentation contexts, including malformed identities.
 for(int mission:{0,1,210,300,309,400,409,414,416,500,511,598,600,999}){g_campaign->presentation_mission=mission;raw_matrix144();}
 g_campaign->presentation_mission=408;
 g_campaign->melee_ai=true;raw_matrix144();g_campaign->melee_ai=false;
 g_campaign->use_map_settings=true;raw_matrix144();g_campaign->use_map_settings=false;
 g_campaign->network_scenario=true;raw_matrix144();g_campaign->network_scenario=false;
 auto& game=const_cast<game_state&>(g_ui->game_st);game.eud_enabled95=true;raw_matrix144();game.eud_enabled95=false;
 // Map/custom DAT overrides remain authoritative; the replacement is itself DAT-driven.
 auto* hatch=const_cast<unit_type_t*>(g_ui->get_unit_type(U(131)));auto* nexus=const_cast<unit_type_t*>(g_ui->get_unit_type(U(154)));
 auto* daggoth=const_cast<unit_type_t*>(g_ui->get_unit_type(U(152)));auto* fenix=const_cast<unit_type_t*>(g_ui->get_unit_type(U(78)));
 const int hp=hatch->portrait,np=nexus->portrait,dp=daggoth->portrait,fp=fenix->portrait;
 hatch->portrait=34;nexus->portrait=59;check144(value_query(63,131)==34&&value_query(63,154)==59,"Selected DAT override discarded");
 hatch->portrait=hp;nexus->portrait=np;daggoth->portrait=34;fenix->portrait=50;
 check144(value_query(63,131)==34&&value_query(63,154)==50,"Replacement portrait identity hardcoded instead of using DAT");
 check144(value_query(11,131)==38&&value_query(11,154)==60,"Raw transmission/briefing portrait changed");
 daggoth->portrait=dp;fenix->portrait=fp;
 auto* marine=const_cast<unit_type_t*>(g_ui->get_unit_type(U::Terran_Marine));int old=marine->portrait;
 for(int p:{38,60}){marine->portrait=p;check144(value_query(63,0)==p,"Non-building with advisor DAT was substituted");}marine->portrait=old;
 // Presentation survives the app's real save flow: map reinitialization then snapshot restore.
 for(int mission:{301,408,510,201}){
  load144(mpq,mission);auto checksum=sim_checksum(g_ui->st);auto bytes=save_game();load144(mpq,mission);restore_game(bytes);
  check144(sim_checksum(g_ui->st)==checksum,"Save restore altered simulation");
  check144(value_query(63,131)==(mission>=300?35:38)&&value_query(63,154)==(mission>=300?51:60),"Saved campaign lost presentation identity");
 }
}
static void custom_replay144(const std::string& map,bool ums){
 close_game();open_archive(3,map);
 int races[]={1,0,2,1,1,1,1,1},slots[]={1,0,0,0,0,0,0,0};
 if(ums){slots[1]=0;slots[6]=2;}
 configured_init(640,480,0,races,slots,0,true,false,false,nullptr,false,false,ums);
 check144(!g_campaign||g_campaign->presentation_mission==0,"Custom map inherited campaign identity");raw_matrix144();
 g_ui->competitive=false;g_ui->outcome=0;native_replay::begin();
 for(int i=0;i<12;++i)native_step();auto checksum=sim_checksum(g_ui->st);auto rep=native_replay::save();
 check144(!rep.empty(),"Custom replay recording empty");native_replay::open(rep.data(),rep.size());
 raw_matrix144();for(int i=0;i<12;++i)native_step();
 check144(sim_checksum(g_ui->st)==checksum,"Custom replay simulation diverged");raw_matrix144();
 std::cout<<"PASS "<<(ums?"UMS":"melee")<<" real replay retains raw portraits\n";
}
int main(int argc,char**argv){try{
 check144(argc==5,"Usage: portrait144 CORE MAPS_MPQ UMS_MAP OUTPUT");std::string core=argv[1];
 open_archive(0,core+"/STARDAT.MPQ");open_archive(1,core+"/BROODAT.MPQ");open_archive(2,core+"/patch_rt.mpq");
 std::ofstream census(argv[4]);map_matrix144(argv[2],census);modes144(argv[2]);
 custom_replay144("app/src/main/assets/native/weave.scx",false);custom_replay144(argv[3],true);
 check144(missions144==64&&bw144==33,"Incomplete retail mission coverage");
 std::cout<<"RESULT {\"passed\":true,\"checks\":"<<checks144<<",\"missions\":"<<missions144<<",\"broodWarMissions\":"<<bw144<<",\"selectedUnits\":"<<selected144<<"}\n";
 close_game();return 0;
 }catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
