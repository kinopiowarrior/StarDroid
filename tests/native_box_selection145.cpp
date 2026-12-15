// Real app native pointer queue, box collection, selection and command dispatch.
// Core MPQs supplied by the caller; this fixture distributes no game artwork.
#include "../native/runtime.cpp"
#include <iostream>
#include <set>
using namespace bwgame;
using U=UnitTypes;
static int checks=0,boxes=0;
static void need(bool ok,const char* text){++checks;if(!ok)throw std::runtime_error(text);}
static std::vector<unit_t*> friendly;
static unit_t* barracks=nullptr;
static void selected(int count=12){
 need(g_ui->current_selection.size()==size_t(count),"Box did not select requested eligible count");std::set<uint32_t> unique;
 for(auto id:g_ui->current_selection){auto*u=g_ui->get_unit(id);need(u&&u->owner==0&&!g_ui->ut_building(u)&&!g_ui->ut_turret(u)&&!g_ui->unit_dying(u)&&!g_ui->u_loaded(u),"Invalid box selection member");need(unique.insert(id.raw_value).second,"Duplicate selected unit");}
}
static void reset(const std::string& map){
 close_game();open_archive(3,map);int races[8]={1,1,1,1,1,1,1,1},slots[8]={1,2,0,0,0,0,0,0};
 configured_init(640,480,0,races,slots,0,true,false,false,nullptr,false,false,true);
 g_ui->competitive=false;g_ui->fog_player=-1;g_ui->host_controls_edge_scroll=true;g_ui->campaign_speech_muted=true;
 g_ui->screen_pos=xy(480,560);g_ui->hud_bottom_inset=0;g_ui->current_selection_clear();friendly.clear();barracks=nullptr;
 for(auto*u:ptr(g_ui->st.player_units[0]))if(g_ui->unit_is(u,U::Terran_Marine))friendly.push_back(u);else if(g_ui->unit_is(u,U::Terran_Barracks))barracks=u;
 need(friendly.size()==24&&barracks,"Fixture units missing");
 g_ui->outgoing.clear();
}
static void box(int route,bool shift=false,bool reverse=false){
 const int x1=reverse?600:40,y1=reverse?450:40,x2=reverse?40:600,y2=reverse?40:450;
 command(32,shift?1:0,0,225,0);
 command(0,x1,y1,0,0);
 if(route==0)command(1,1,1,x1,y1);else command(33,1,1,1,0);
 command(0,x2,y2,0,0);
 if(route==0)command(1,0,1,x2,y2);else command(33,0,1,1,0);
 g_ui->update();command(32,0,0,225,0);g_ui->update();++boxes;
 need(!g_ui->is_drag_selecting,"Drag did not finish");selected();
}
int main(int argc,char**argv){try{
 need(argc==3,"Usage: native_box_selection145 CORE_MPQS MAP");std::string core=argv[1];
 open_archive(0,core+"/StarDat.mpq");open_archive(1,core+"/BrooDat.mpq");open_archive(2,core+"/patch_rt.mpq");
 reset(argv[2]);
 // Actual collector must encounter the structure, foreign and neutral candidates.
 int own=0,foreign=0,structures=0,neutrals=0;
 for(auto*u:g_ui->find_units({xy(520,600),xy(1080,1010)}))if(g_ui->unit_can_be_box_selected121(u)){own+=u->owner==0;foreign+=u->owner==1;structures+=g_ui->ut_building(u);neutrals+=u->owner==11;}
 need(own>=26&&foreign>0&&structures>0&&neutrals>0,"Mixed box candidate fixture incomplete");
 // Fresh/one selected/building/twelve selected, non-additive and additive, bothdirections.
 for(int route:{0,1})for(bool reverse:{false,true})for(int prior:{0,1,12,99}){
  g_ui->current_selection_clear();if(prior==99)g_ui->current_selection_add(barracks);else for(int i=0;i<prior;++i)g_ui->current_selection_add(friendly[i]);
  const auto checksum=sim_checksum(g_ui->st);box(route,false,reverse);need(sim_checksum(g_ui->st)==checksum,"Selection changed simulation");
 }
 for(int route:{0,1})for(int prior:{1,6,11,12}){
  g_ui->current_selection_clear();for(int i=0;i<prior;++i)g_ui->current_selection_add(friendly[i]);auto preserved=g_ui->current_selection;
  box(route,true);for(size_t i=0;i<preserved.size();++i)need(g_ui->current_selection[i]==preserved[i],"Shift box lost or duplicated existing selected unit");
 }
 // Dying/loaded units retained before a shift gesture cannot reserve group capacity.
 for(int kind:{0,1}){
  auto* stale=friendly.front();auto savedFlags=stale->status_flags;auto* savedOrder=stale->order_type;
  if(kind==0)stale->status_flags|=unit_t::status_flag_loaded;else stale->order_type=g_ui->get_order_type(Orders::Die);
  g_ui->current_selection_clear();g_ui->current_selection_add(stale);box(0,true);
  stale->status_flags=savedFlags;stale->order_type=savedOrder;
 }
 // The twelve displayed units are also emitted and accepted as twelve command recipients.
 g_ui->outgoing.clear();g_ui->sync_selection();auto bytes=std::move(g_ui->outgoing);g_ui->outgoing.clear();
 need(!bytes.empty(),"No native selection action emitted");g_ui->apply_commands(0,bytes.data(),bytes.size());
 int recipients=0;for(auto*u:g_ui->selected_units(0)){need(u&&u->owner==0&&!g_ui->ut_building(u),"Command recipient ineligible");++recipients;}need(recipients==12,"Simulation command selection lost a unit");
 // Ordinary single clicks retain building/enemy inspection rather than forcing12.
 g_ui->current_selection_clear();g_ui->current_selection_add(barracks);g_ui->on_selection(false);need(g_ui->current_selection.size()==1&&g_ui->current_selection[0]==g_ui->get_unit_id(barracks),"Single building selection changed");
 close_game();std::cout<<"RESULT {\"passed\":true,\"checks\":"<<checks<<",\"boxes\":"<<boxes<<",\"commandRecipients\":"<<recipients<<"}\n";return 0;
}catch(const std::exception&e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
