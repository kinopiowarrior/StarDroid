#include <string>
#include <fstream>
#include <iostream>
#include <set>
#include <map>
#include <vector>
#include <array>
#include <algorithm>
#include <filesystem>
#include <stdexcept>
#include <tuple>
#include <cstdint>
namespace bwgame {struct campaign_ai;}
static std::ofstream routes,events,ops,checks;
static int route_count=0, launch_count=0, commanded=0,mining=0,production=0,moving=0,holding=0,transitions=0;
static bool recording=true;
void log_route(bwgame::campaign_ai&,int,int,int,unsigned,int,int);
void log_op(int tick,unsigned id,int p,int file,int at,int op){
 if(recording&&op==14)ops<<tick<<' '<<id<<' '<<p<<' '<<file<<' '<<at<<'\n';
}
#include "../native/runtime.cpp"
using namespace bwgame;
static void check(bool ok,const char* s){if(!ok)throw std::runtime_error(s);}
#include "compare246/terrain.h"
void log_route(campaign_ai& g,int p,int x,int y,unsigned seed,int stage,int goal){
 if(!recording)return;
 ++route_count;
 routes<<"S "<<g.ai_clock<<" "<<p<<" "<<x<<" "<<y<<" "<<g.ai_campaign_flag223(p)<<" "<<seed<<" "<<stage<<" "<<goal<<" "<<g.st.lcg_rand_state;
 for(int a=0;a<12;++a)routes<<' '<<int(g.st.alliances[p][a]);
 routes<<"\nW";
 for(int type=0;type<228;++type)for(int j=0;j<g.towns[p].wave[type];++j)routes<<' '<<type+1;
 routes<<"\n";
 for(const auto&r:g.regions112[p])if(r.state||r.flags)routes<<"R "<<r.region<<" "<<int(r.state)<<" "<<r.flags<<"\n";
 std::set<unit_t*> seen;
 auto put=[&](unit_t*u,bool listed){
  if(!u->sprite||!seen.insert(u).second)return;
  routes<<"U "<<listed<<" "<<int(u->owner)<<" "<<int(u->sprite->owner)<<" "<<int(u->unit_type->id)
    <<" "<<int(u->order_type->id)<<" "<<u->sprite->position.x<<" "<<u->sprite->position.y
    <<" "<<uint32_t(u->status_flags)<<" "<<uint32_t(u->detected_flags)<<"\n";
 };
 for(auto*u:ptr(g.st.visible_units))put(u,true);
 for(int a=0;a<12;++a)for(auto*u:ptr(g.st.player_units[a]))put(u,false);
 routes<<"E\n";
}
static xy home_point{0,0};
static bool have_home=false;
static void orders(campaign_ui& g,int pattern,int index){
 if(pattern==0||pattern==4||g.campaign_control_lock||g.scenario_units_paused())return;
 int p=g.my_player;
 std::vector<unit_t*> workers,troops,barracks,fields,bases,foes;
 for(auto*u:ptr(g.st.player_units[p])){
  if(!u->sprite||g.unit_dying(u)||g.ut_turret(u)||!g.u_completed(u)||g.us_hidden(u)||g.u_loaded(u)||g.unit_is_disabled(u))continue;
  if(g.ut_worker(u)) workers.push_back(u);
  else if(g.ut_building(u)){
    if(g.unit_is(u,UnitTypes::Terran_Barracks)||g.unit_is(u,UnitTypes::Protoss_Gateway))barracks.push_back(u);
    if(g.ut_resource_depot(u))bases.push_back(u);
  }else if(g.unit_is(u,UnitTypes::Zerg_Larva))barracks.push_back(u);
  else if(g.unit_can_attack(u)&&!g.unit_is_fighter(u))troops.push_back(u);
 }
 if(!have_home)for(auto*list:{&bases,&workers,&troops}){
   if(!list->empty()){home_point=(*list)[0]->sprite->position;have_home=true;break;}
 }
 if(!have_home)return;
 for(auto*u:ptr(g.st.visible_units)) {
   if(!u->sprite||g.unit_dying(u)||g.ut_turret(u))continue;
   if(g.unit_is_mineral_field(u))fields.push_back(u);
   if(u->owner<8&&u->owner!=p&&!g.st.alliances[p][u->owner]&&(g.ut_building(u)||g.unit_can_attack(u)))foes.push_back(u);
 }
 xy home=home_point;
 if(!bases.empty())home=bases.front()->sprite->position;
 auto distance=[&](unit_t*u){auto d=u->sprite->position-home;return d.x*d.x+d.y*d.y;};
 std::stable_sort(foes.begin(),foes.end(),[&](auto*a,auto*b){return distance(a)<distance(b);});
 std::stable_sort(fields.begin(),fields.end(),[&](auto*a,auto*b){return distance(a)<distance(b);});
 bw_cmd w(g.outgoing);
 auto single=[&](unit_t*u){auto id=g.get_unit_id(u).raw_value;w.select(&id,1);};
 if(index%8==0&&!fields.empty()&&distance(fields.front())<1024*1024){
  int i=0;
  for(auto*u:workers){
   if(g.unit_is_disabled(u)||g.u_burrowed(u)||g.ai_resource_target160(u))continue;
   auto*m=fields[i++%std::min<size_t>(fields.size(),6)];
   single(u);w.default_order(m->sprite->position,g.get_unit_id(m).raw_value,false);
   ++mining;
  }
 }
 if(index%2==0&&g.st.current_minerals[p]>=50){
  int n=0;
  for(auto*b:barracks){
   if(++n>8)break;
   auto type=g.unit_is(b,UnitTypes::Terran_Barracks)?UnitTypes::Terran_Marine:g.unit_is(b,UnitTypes::Protoss_Gateway)?UnitTypes::Protoss_Zealot:UnitTypes::Zerg_Zergling;
   single(b);w.type(g.unit_is(b,UnitTypes::Zerg_Larva)?35:31,type);++production;
  }
 }
 int width=int(g.game_st.map_width),height=int(g.game_st.map_height);
 xy dest=foes.empty()?xy(width/2,height/2):foes.front()->sprite->position;
 if(pattern==1)for(auto*u:foes)if(g.ut_building(u)){dest=u->sprite->position;break;}
 if(pattern==2&&index%6!=0&&index%6!=1)return;
 if(pattern==3&&index%8!=0&&index%8!=3&&index%8!=5)return;
 if(pattern==1&&index%5!=0)return;
 auto clamp=[&](xy v){return xy(std::clamp(v.x,32,width-33),std::clamp(v.y,32,height-33));};
 for(size_t i=0;i<troops.size();i+=12){
  uint32_t ids[12];int n=0;
  for(int j=0;j<12&&i+j<troops.size();++j)ids[n++]=g.get_unit_id(troops[i+j]).raw_value;
  w.select(ids,n);
  if(pattern==2&&index%6==1){w.queued(43,false);++holding;}
  else if(pattern==2){w.order(Orders::AttackMove,clamp(home+(dest-home)/6),0,false);++moving;}
  else if(pattern==3&&index%8==3){w.order(Orders::Move,home,0,false);++moving;}
  else {
   xy to=dest;
   if(pattern==3&&index%8==5&&!foes.empty())to=foes.back()->sprite->position;
   w.order(Orders::AttackMove,clamp(to),0,false);++moving;
  }
 }
}
static uint64_t sim_hash(){bool b=net_active;net_active=true;uint64_t h=net_hash();net_active=b;return h;}
static void evolution(campaign_ui&g,int cap,int pattern,bool hard,const std::string&prefix){
 std::array<int,8> last{},began{},beginTick{};
 int block=0,orderIndex=0,saveCount=0,scans=0,damage=0,enemyHits=0,late=0;
 int high=0,prevTick=-1;
 for(int i=0;i<cap&&!g_ui->outcome;i++){
  if(pattern==4)g.set_test_invincible(true);
  if(i>=120 && i%180==120 && !g.campaign_control_lock && !g.scenario_units_paused())orders(g,pattern,orderIndex++);
  if(!g.outgoing.empty())++commanded;
  native_step();if(!g.ai_error.empty())throw std::runtime_error(g.ai_error.c_str());
  const int tick=g.ai_clock;
  if(i%180==0){
   ++scans;int t=0,e=0;
   for(auto*u:ptr(g.st.visible_units)){
    if(!u->sprite||g.unit_dying(u)||g.ut_turret(u))continue;
    if(u->owner==g.my_player&&u->order_target.unit&&g.unit_target_is_enemy(u,u->order_target.unit))++t;
    if(u->owner<8&&u->owner!=g.my_player&&u->order_target.unit&&u->order_target.unit->owner==g.my_player&&g.unit_target_is_enemy(u,u->order_target.unit))++e;
   }
   damage+=t;enemyHits+=e;
  }
  for(int p=0;p<8;++p){
   const auto&a=g.region_policy112s[p];
   if(a.attack_phase!=last[p]||(a.attack_phase&&a.started!=began[p])){
    int cost=0;for(int n:g.towns[p].wave)cost+=n;
    auto&group=g.ai_town(p,a.attack_town).attackers;
    if(a.attack_phase==1)beginTick[p]=tick;
    if(a.attack_phase==2&&!group.empty()){++launch_count;if(tick>=120000)++late;}
    events<<tick<<" "<<p<<" "<<int(a.attack_phase)<<" "<<a.staging_region<<" "<<a.target_region<<" "<<a.started<<" "<<cost<<" "<<group.size()<<" "<<g.ai_campaign_flag223(p)<<"\n";
    ++transitions;last[p]=a.attack_phase;began[p]=a.started;
   }
   if(a.attack_phase==1)high=std::max(high,tick-beginTick[p]);
  }
  if(i%1200==0&&tick!=prevTick){
    g.ai_validate_regions112();g.ai_validate_assaults158();
    checks<<g.st.current_frame<<" "<<tick<<" "<<sim_hash()<<"\n";prevTick=tick;
  }
  if((i==5090||i==47090||i==145090)&&!g_ui->outcome&&pattern!=4){
   auto bytes=save_game();
   std::ofstream f(prefix+"."+std::to_string(i)+".save",std::ios::binary);
   f.write((const char*)bytes.data(),bytes.size());f.close();check(f.good(),"save write failed");++saveCount;
  }
 }
 std::ofstream out(prefix+".summary");
 out<<g.st.current_frame<<" "<<g.ai_clock<<" "<<g_ui->outcome<<" "<<route_count<<" "<<launch_count<<" "<<high<<" "<<late<<" "<<commanded<<" "<<mining<<" "<<production<<" "<<moving<<" "<<holding<<" "<<damage<<" "<<enemyHits<<" "<<saveCount<<" "<<sim_hash()<<"\n";
 check(out.good()&&routes.good()&&ops.good()&&events.good()&&checks.good(),"output failed");
}
int main(int argc,char**argv)try{
 check(argc==8,"play DATA ARCHIVE CODE STYLE HARD CAP PREFIX");
 std::string d=argv[1],prefix=argv[7];int code=std::stoi(argv[3]),pattern=std::stoi(argv[4]),hard=std::stoi(argv[5]),cap=std::stoi(argv[6]);
 open_archive(0,d+"/StarDat.mpq");open_archive(1,d+"/BrooDat.mpq");open_archive(2,d+"/patch_rt.mpq");open_archive(3,argv[2]);
 openbw_init_campaign(640,480,code);openbw_set_external_cursor(1);auto&g=*g_campaign;g.set_volume(0);
 if(hard)command(52,1,0,0,0);
 check(g.campaign_attacks253()&&g.hard_campaign_ai217==bool(hard),"wrong mode");
 routes.open(prefix+".routes");events.open(prefix+".events");ops.open(prefix+".attempts");checks.open(prefix+".checks");
 std::string map=std::filesystem::path(prefix).parent_path().string()+"/"+std::to_string(code)+".map";
 if(!std::filesystem::exists(map))write_terrain(g,map.c_str());
 evolution(g,cap,pattern,hard,prefix);
 close_game();return 0;
}catch(const std::exception&e){std::cerr<<"ERROR "<<e.what()<<"\n";return 1;}
