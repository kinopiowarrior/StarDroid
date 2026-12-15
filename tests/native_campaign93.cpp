// Original campaign ambush regression. Supply caller-owned archives externally.
// Triggers, AI threads, mission conditions and property records stay intact.
#include "../native/runtime.cpp"
#include <iostream>
#include <map>
#include <set>
using namespace bwgame;
using U=UnitTypes;
static void require(bool v,const char* why){if(!v)throw std::runtime_error(why);}
static void step(int n){while(n--)native_step();}
static std::vector<unit_t*> units(int owner,U type=U::None){std::vector<unit_t*> out;for(auto*u:ptr(g_ui->st.player_units[owner]))if(!g_ui->unit_dying(u)&&(type==U::None||u->unit_type->id==type))out.push_back(u);return out;}
static void load(const std::string& data,int mission){close_game();open_archive(3,data+(mission<300?"/StarCraft.mpq":"/BroodWar.mpq"));openbw_init_campaign(640,480,mission);openbw_set_external_cursor(1);}
static void warp(unit_t* u,xy p){openbw_debug_warp(g_ui->get_unit_id(u).raw_value,p.x,p.y);}
static void durable(unit_t* u){require(u,"Missing controlled encounter unit");u->hp=fp8::integer(10000);u->lockdown_timer=10000;}
static void protect_player(){for(auto*u:units(g_ui->my_player))if(!g_ui->ut_building(u))durable(u);}
struct ambush_watch {
 int owner;U type;rect spawn;std::set<unsigned> old;struct entry {int last=-1,emerges=0;bool surfaced=false;};std::map<unsigned,entry> seen;
 ambush_watch(int p,U t,rect r):owner(p),type(t),spawn(r){for(auto*u:units(p,t))old.insert(g_ui->get_unit_id(u).raw_value);}
 void tick(){for(auto*u:units(owner,type)){unsigned id=g_ui->get_unit_id(u).raw_value;if(old.count(id))continue;
   bool inside=u->position.x>=spawn.from.x&&u->position.x<spawn.to.x&&u->position.y>=spawn.from.y&&u->position.y<spawn.to.y;
   if(!inside&&!seen.count(id))continue;
   auto found=seen.find(id);if(found==seen.end()){
    require(g_ui->u_burrowed(u),"Original UPRP ambusher first appeared above ground");
    require(u->order_type->id==Orders::Burrowed||u->order_type->id==Orders::Unburrowing,"Ambusher began a visible Burrow command");
    require(u->sprite->main_image->iscript_state.animation==iscript_anims::Burrow||u->sprite->main_image->iscript_state.animation==iscript_anims::UnBurrow,"Burrow flags retained the standing Init image");
    require(!g_ui->find_image(u->sprite,ImageTypes::IMAGEID_Burrowing_Dust,ImageTypes::IMAGEID_Burrowing_Dust)||u->order_type->id==Orders::Unburrowing,"Initial spawn left visible burrowing dust");
   }
   auto&e=seen[id];int order=int(u->order_type->id);require(u->order_type->id!=Orders::Burrowing,"Ambusher re-burrowed");
   if(e.last!=order&&u->order_type->id==Orders::Unburrowing)++e.emerges;
   if(!g_ui->u_burrowed(u))e.surfaced=true;
   require(!e.surfaced||!g_ui->u_burrowed(u),"Surfaced ambusher re-entered buried state");e.last=order;
 }}
 void verify(int count){require(int(seen.size())==count,"Original trigger created the wrong ambusher count");for(auto&v:seen){require(v.second.surfaced,"Original ambusher never emerged");require(v.second.emerges==1,"Original ambusher did not emerge exactly once");}}
};
static void darkness(const std::string& data,bool second){
 load(data,206);protect_player();step(2400);
 // A Marine is required by the original two ambush conditions; the rest of
 // the mission remains live. Hold it still so it cannot kill the evidence.
 xy point=second?xy(2096,1952):xy(3584,1808);
 auto* marine=g_ui->create_initial_unit(g_ui->get_unit_type(U::Terran_Marine),point,7);durable(marine);
 ambush_watch watch(6,second?U::Zerg_Zergling:U::Zerg_Hydralisk,second?rect{{1800,1740},{2040,2000}}:rect{{3550,1740},{3800,1980}});
 for(int f=0;f<900;f++){native_step();watch.tick();}
 // The second group lies just outside the stationary Marine's range.
 if(second)warp(marine,{1968,1900});
 for(int f=0;f<600;f++){native_step();watch.tick();}
 watch.verify(second?8:3);require(marine->hp<fp8::integer(10000),"Emerged ambush did not damage the player");
 require(g_campaign->ai_error.empty(),"Original campaign AI script failed");
 std::cout<<"PASS Into the Darkness original "<<(second?"Zergling":"Hydralisk")<<" trigger: "<<watch.seen.size()<<" buried spawns, one emergence each, actual damage\n";
}
static void aiur(const std::string& data){
 load(data,301);protect_player();step(2400);
 std::vector<unit_t*> scouts;for(auto*u:units(2))if(!g_ui->ut_building(u)&&!g_ui->u_flying(u)&&scouts.size()<4){durable(u);scouts.push_back(u);}
 require(scouts.size()==4,"Original four tunnel scouts absent");
 ambush_watch watch(3,U::Zerg_Zergling,{{3400,1500},{4000,2000}});
 for(int i=0;i<4;i++)warp(scouts[i],{3640+i*24,1700});
 for(int f=0;f<900;f++){native_step();watch.tick();}
 const xy approaches[]={{3632,1640},{3860,1712},{3552,1776},{3856,1880}};
 for(int i=0;i<4;i++)warp(scouts[i],approaches[i]);
 for(int f=0;f<600;f++){native_step();watch.tick();}
 watch.verify(13);require(g_campaign->ai_error.empty(),"Escape from Aiur AI failed");
 std::cout<<"PASS Escape from Aiur original timed tunnel ambush: all 13 UPRP Zerglings spawn buried, emerge once on approach, never re-burrow\n";
}
static void shakuras(const std::string& data){
 load(data,302);protect_player();step(2400);
 ambush_watch watch(3,U::Zerg_Hydralisk,{{0,0},{1400,1200}});
 require(g_ui->create_initial_unit(g_ui->get_unit_type(U::Protoss_Nexus),{512,384},5),"Controlled Nexus placement failed");
 require(g_ui->create_initial_unit(g_ui->get_unit_type(U::Protoss_Pylon),{608,384},5),"Controlled Pylon placement failed");
 auto scouts=units(5,U::Protoss_Zealot);require(!scouts.empty(),"Original Zealots absent");durable(scouts.front());warp(scouts.front(),{688,816});
 for(int f=0;f<1800;f++){native_step();watch.tick();}
 require(watch.seen.size()>=6&&watch.seen.size()<=12,"Original Shakuras Hydra spawn branch did not execute");
 watch.verify(int(watch.seen.size()));
 require(g_campaign->switches[1],"Original ZCreated switch failed after the ambush emerged");
 require(g_campaign->ai_error.empty(),"Dunes of Shakuras AI failed");
 std::cout<<"PASS Dunes of Shakuras original base trigger, proximity wake-up, ZCreated switch and repeated SuiR: "<<watch.seen.size()<<" Hydras, one emergence each\n";
}
static void initial_pose(const std::string& data){
 load(data,206);auto enemy=units(6,U::Zerg_Hydralisk);require(!enemy.empty(),"Original burrowed Hydra absent");
 auto it=std::find_if(enemy.begin(),enemy.end(),[](unit_t*u){return g_ui->u_burrowed(u);});require(it!=enemy.end(),"Original Hydra not buried");auto*u=*it;
 require(u->sprite->main_image->iscript_state.animation==iscript_anims::Burrow,"Preplaced burrow used standing Init sprite");
 auto frame=u->sprite->main_image->frame_index;step(120);require(g_ui->u_burrowed(u)&&u->sprite->main_image->frame_index==frame,"Untouched ambush changed its buried pose");
 auto snapshot=save_game();step(60);auto continued=save_game();restore_game(snapshot);step(60);require(save_game()==continued,"Buried save/load continuation diverged");
 std::cout<<"PASS original preplaced buried pose remains stable and survives exact save continuation\n";
}
struct silent_spawn_probe : state_functions {
 using state_functions::state_functions;int sounds=0,down=0,up=0,effects=0;xy focus{};
 void play_sound(int id,xy at,const unit_t*,bool) override {++sounds;if(at==focus){if(id==16)++down;else if(id==17)++up;else ++effects;}}
};
static unit_t* room(U type,int owner,xy around){
 auto*ut=g_ui->get_unit_type(type);
 for(int r=0;r<30;r++)for(int y=-r;y<=r;y++)for(int x=-r;x<=r;x++){
  xy at=around+xy(x*32,y*32);if(!g_ui->unit_type_can_fit_at(ut,at))continue;
  bool free=true;for(auto*u:g_ui->find_units(g_ui->square_at(at,32)))if(!g_ui->unit_dying(u))free=false;
  if(free)if(auto*u=g_ui->create_initial_unit(ut,at,owner))return u;
 }
 throw std::runtime_error("No legal burrow matrix placement");
}
static void pose_matrix(const std::string& data){
 load(data,102);int owner=g_ui->my_player;
 // This is a focused state/animation comparison, separate from the unmodified
 // campaign-trigger scenarios above.
 for(auto&list:g_ui->st.running_triggers)list.clear();const_cast<game_state&>(g_ui->game_st).triggers.clear();
 g_campaign->threads.clear();g_campaign->towns={};g_campaign->units_paused=false;g_ui->campaign_control_lock=false;
 for(auto&alliances:g_ui->st.alliances)alliances.fill(1); // No encounter targets in this focused animation fixture.
 g_ui->st.tech_researched[owner][TechTypes::Burrowing]=true;
 const_cast<game_state&>(g_ui->game_st).tech_available[owner][TechTypes::Burrowing]=true;
 auto bases=units(owner,U::Zerg_Hatchery);require(!bases.empty(),"Matrix lacks original Hatchery");xy at=bases.front()->position+xy(500,300);
 const U types[]={U::Zerg_Drone,U::Zerg_Zergling,U::Zerg_Hydralisk,U::Zerg_Defiler,U::Zerg_Infested_Terran,U::Zerg_Lurker,U::Hero_Unclean_One,U::Hero_Hunter_Killer,U::Hero_Devouring_One};
 for(auto type:types){
  auto*initial=room(type,owner,at);auto*commanded=room(type,owner,at+xy(160,0));g_ui->u_set_status_flag(initial,unit_t::status_flag_invincible);g_ui->u_set_status_flag(commanded,unit_t::status_flag_invincible);
  silent_spawn_probe probe(g_ui->st);probe.apply_map_unit_flags(initial,2,2);
  require(probe.sounds==0,"Initial buried sprite emitted a sound event");
  require(g_ui->u_burrowed(initial)&&initial->sprite->main_image->iscript_state.animation==iscript_anims::Burrow,"Burrowable type lacked a completed initial pose");
  require(!g_ui->find_image(initial->sprite,ImageTypes::IMAGEID_Burrowing_Dust,ImageTypes::IMAGEID_Burrowing_Dust),"Silent spawn retained transition dust");
  probe.focus=initial->position;for(int frame=0;frame<180;frame++)probe.next_frame();
  require(probe.down==0&&probe.up==0&&probe.effects==0,"Initial buried pose emitted delayed sound");
  action_state as;action_functions af(g_ui->st,as);af.action_select(owner,commanded);require(af.action_burrow(owner,false),"Real Burrow action rejected");
  probe.focus=commanded->position;for(int frame=0;frame<180;frame++)probe.next_frame();
  require(probe.down>0,"Ordinary Burrow lost its sound");
  if(type==U::Zerg_Lurker)require(probe.effects>0,"Ordinary Lurker iscript sound remained muted");
  require(g_ui->u_burrowed(commanded),"Real Burrow action never finished");
  require(initial->sprite&&commanded->sprite&&!g_ui->unit_dying(initial)&&!g_ui->unit_dying(commanded),"Burrow matrix units did not survive");
  require(initial->sprite->main_image->frame_index_base==commanded->sprite->main_image->frame_index_base,"Initial buried pose differs from completed real Burrow animation");
  require(g_ui->u_burrowed(initial),"Human initial unit auto-unburrowed");
  af.action_select(owner,initial);require(af.action_unburrow(owner),"Real Unburrow action rejected");
  probe.focus=initial->position;probe.up=0;for(int frame=0;frame<180;frame++)probe.next_frame();
  require(probe.up>0,"Ordinary Unburrow lost its sound");
  require(!g_ui->u_burrowed(initial)&&g_ui->u_burrowed(commanded),"Unburrow failed or affected a waiting human unit");
  require(initial->sprite&&commanded->sprite&&!g_ui->unit_dying(initial)&&!g_ui->unit_dying(commanded),"Unburrow matrix units did not survive");
  g_ui->kill_unit(initial);g_ui->kill_unit(commanded);step(30);
  std::cout<<"PASS burrow type "<<int(type)<<": silent initial pose matches real action; human wait and real Unburrow stable\n";
 }
}
int main(int argc,char**argv){try{
 std::cout.setf(std::ios::unitbuf);require(argc>=2,"native-campaign93 CORE_DIR [matrix|pose|darkness|aiur|shakuras|all]");std::string data=argv[1],mode=argc>2?argv[2]:"all";
 open_archive(0,data+"/STARDAT.MPQ");open_archive(1,data+"/BROODAT.MPQ");open_archive(2,data+"/patch_rt.mpq");
 if(mode=="all"||mode=="matrix")pose_matrix(data);
 if(mode=="all"||mode=="pose")initial_pose(data);
 if(mode=="all"||mode=="darkness"){darkness(data,false);darkness(data,true);}
 if(mode=="all"||mode=="aiur")aiur(data);
 if(mode=="all"||mode=="shakuras")shakuras(data);
 close_game();return 0;
}catch(std::exception&e){std::cerr<<"FAIL "<<e.what()<<"\n";return 1;}}
