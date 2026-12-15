// Real original unit data, controlled owner-list layouts. No campaign playthrough.
#include "../native/runtime.cpp"
#include <iostream>
#include <set>
#include <map>
using namespace bwgame;
using U=UnitTypes;
static unsigned checks=0,cases=0;
static std::vector<uint8_t> clean;
static void check(bool v,const char* why){++checks;if(!v)throw std::runtime_error(why);}
static std::set<uint32_t> ids(int owner){
 std::set<uint32_t> result;
 for(auto* u:ptr(g_ui->st.player_units[owner])){
  check(result.size()<8192,"Owner list did not terminate");
  check(u->owner==owner,"Owner list contains another player's unit");
  check(result.insert(g_ui->get_unit_id(u).raw_value).second,"Duplicate owner-list entry");
 }
 return result;
}
static unit_t* create(U type,int owner,xy pos){
 const auto* ut=g_ui->get_unit_type(type);
 // Original Norad terrain has cliffs. Find a real clear, legal area instead
 // of letting a guessed coordinate make a placement failure look like a bug.
 for(int y=160;y<int(g_ui->game_st.map_height)-160;y+=64)
  for(int x=160;x<int(g_ui->game_st.map_width)-160;x+=64){
   pos={x,y};
   if(!g_ui->unit_type_can_fit_at(ut,pos))continue;
   if(g_ui->ut_building(ut)&&!g_ui->can_place_building(nullptr,owner,ut,pos,true,false,true))continue;
   bool occupied=false;for(auto* other:g_ui->find_units(rect{pos-xy(128,128),pos+xy(129,129)})){
    if(!g_ui->unit_dying(other)){occupied=true;break;}
   }
   if(occupied)continue;
   auto* u=g_ui->create_initial_unit(ut,pos,owner);
   check(u!=nullptr,"Clear legal site rejected the controlled test unit");return u;
  }
 throw std::runtime_error("No legal site for controlled test unit");
}
static void reset(){restore_game(clean);g_ui->rep_on=false;}
static void ordered(unit_t* parent,unit_t* child,bool childFirst){
 auto& list=g_ui->st.player_units[parent->owner];list.remove(*parent);list.remove(*child);
 if(childFirst){list.push_front(*parent);list.push_front(*child);}
 else{list.push_front(*child);list.push_front(*parent);}
}
static void remove(int owner,int entry){
 if(entry==0)g_ui->remove_player(owner);
 else if(entry==1)g_ui->player_left(owner);
 else g_ui->player_dropped(owner);
}
static void exercise(U type,bool childFirst,int owner,int entry){
 reset();
 g_ui->st.players[owner].controller=owner==0?player_t::controller_occupied:player_t::controller_computer;
 auto* sentinel=create(U::Terran_Marine,11,{1280,2800});
 auto* opponent=create(U::Protoss_Zealot,2,{1440,2800});
 auto* parent=create(type,owner,{1200,2600});unit_t* child=g_ui->unit_turret(parent);
 if(type==U::Terran_Nuclear_Silo){
  child=create(U::Terran_Nuclear_Missile,owner,{1280,2600});
  parent->building.silo.nuke=child;parent->building.silo.ready=true;
  child->connected_unit=parent;g_ui->hide_unit(child);
 }
 check(child!=nullptr,"Expected linked turret or stored missile");
 auto parentId=g_ui->get_unit_id(parent),childId=g_ui->get_unit_id(child);
 auto* infantry=create(U::Terran_Marine,owner,{1360,2600});auto infantryId=g_ui->get_unit_id(infantry);
 ordered(parent,child,childFirst);
 auto original=ids(owner),neutral=ids(11),other=ids(2);
 auto neutralCounts=g_ui->st.unit_counts[11];auto departingCounts=g_ui->st.unit_counts[owner];
 auto otherCounts=g_ui->st.unit_counts[2];auto sentinelHp=sentinel->hp,opponentHp=opponent->hp;
 auto sentinelOrder=sentinel->order_type;auto opponentOrder=opponent->order_type;
 remove(owner,entry);
 check(ids(owner).empty(),"Departing owner retained units");
 auto expected=neutral;expected.insert(original.begin(),original.end());
 check(ids(11)==expected,"Neutral owner lost or duplicated transferred units");
 check(ids(2)==other,"Unrelated player's owner list changed");
 check(sentinel->hp==sentinelHp&&sentinel->order_type==sentinelOrder,"Existing neutral unit changed");
 check(opponent->hp==opponentHp&&opponent->order_type==opponentOrder,"Opponent unit changed");
 for(int i=0;i<228;++i){
  const auto t=U(i);
  check(g_ui->st.unit_counts[owner][t]==0,"Departing unit counts were not cleared");
  check(g_ui->st.unit_counts[11][t]==neutralCounts[t]+departingCounts[t],"Neutral unit counts do not conserve units");
  check(g_ui->st.unit_counts[2][t]==otherCounts[t],"Opponent unit counts changed");
 }
 parent=g_ui->get_unit(parentId);child=g_ui->get_unit(childId);infantry=g_ui->get_unit(infantryId);
 check(parent&&child&&infantry&&parent->owner==11&&child->owner==11&&infantry->owner==11,"Stable unit identities were not preserved");
 if(type==U::Terran_Nuclear_Silo)check(parent->building.silo.nuke==child&&child->connected_unit==parent&&g_ui->us_hidden(child),"Stored missile association changed");
 else check(g_ui->unit_turret(parent)==child&&child->subunit==parent,"Turret association changed");
 if(entry==1)check(g_ui->st.players[owner].victory_state==2,"Leave result changed");
 if(entry==2)check(g_ui->st.players[owner].victory_state==1,"Drop result changed");
 check(g_ui->st.players[owner].controller==(owner==0?player_t::controller_user_left:player_t::controller_computer_defeated),"Departed controller state changed");
 ++cases;
 std::cout<<"PASS linked type="<<int(type)<<" childFirst="<<childFirst<<" owner="<<owner<<" entry="<<entry<<'\n';
}
static void ordinary(){
 for(U type:{U::Terran_Marine,U::Zerg_Zergling,U::Protoss_Zealot}){
  reset();auto* u=create(type,0,{1200,2600});auto id=g_ui->get_unit_id(u);g_ui->remove_player(0);
  check(g_ui->get_unit(id)==u&&u->owner==11&&ids(0).empty(),"Ordinary unit removal failed");++cases;
 }
 reset();check(ids(7).empty(),"Expected empty player fixture");g_ui->remove_player(7);check(ids(7).empty(),"Empty removal created units");++cases;
 reset();auto* neutral=create(U::Terran_Goliath,11,{1200,2600});auto before=ids(11);g_ui->remove_player(11);
 check(ids(11)==before&&neutral->owner==11,"Neutral owner removal changed or lost units");++cases;
}
int main(int argc,char** argv){std::cout.setf(std::ios::unitbuf);try{
 check(argc==3,"Usage: native-player-removal174 CORE_DIR STARCRAFT_MPQ");std::string p=argv[1];
 open_archive(0,p+"/STARDAT.MPQ");open_archive(1,p+"/BROODAT.MPQ");open_archive(2,p+"/patch_rt.mpq");open_archive(3,argv[2]);
 openbw_init_campaign(640,480,6);g_ui->rep_on=false;
 for(int owner=0;owner<12;++owner)g_ui->clear_player_triggers(owner);
 g_campaign->threads.clear();g_campaign->spawned.clear();g_campaign->towns={};g_campaign->units_paused=false;g_ui->campaign_control_lock=false;
 // Preserve original placed units; each test adds its linked pair and checks
 // the entire departing list, including any original units owned by that slot.
 g_ui->outcome=0;g_campaign->ai_error.clear();
 for(int owner=0;owner<12;++owner)g_ui->st.players[owner].victory_state=0;
 clean=save_game();
 for(U type:{U::Terran_Goliath,U::Terran_Siege_Tank_Tank_Mode,U::Terran_Siege_Tank_Siege_Mode,U::Terran_Nuclear_Silo})
  for(bool childFirst:{false,true})for(int owner:{0,1})for(int entry:{0,1,2})exercise(type,childFirst,owner,entry);
 ordinary();close_game();
 std::cout<<"RESULT {\"passed\":true,\"cases\":"<<cases<<",\"checks\":"<<checks<<",\"physicalAndroid\":false,\"fullPlaythrough\":false}\n";return 0;
 }catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
