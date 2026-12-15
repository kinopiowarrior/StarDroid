// Real imported Escape from Aiur data, controlled combat callbacks and
// authored AI requests. Does not claim a full mission playthrough.
#include "../native/runtime.cpp"
#include <iostream>
#include <fstream>
#include <filesystem>
using namespace bwgame;
namespace fs=std::filesystem;
static unsigned checks137=0;
static bool baseline137=false;
static void need137(bool v,const char* why){++checks137;if(!v)throw std::runtime_error(why);}
static void open137(const fs::path& data){
 close_game();open_archive(3,(data/"BroodWar.mpq").string());openbw_init_campaign(640,480,301);
 command(26,1,0,0,0);command(22,0,1,1,0);
 for(int i=0;i<120;++i)native_step();
 need137(g_campaign&&!g_campaign->melee_ai,"Campaign accidentally selected custom melee AI");
 need137(g_campaign->ai_error.empty(),"Original campaign AI startup failed");
}
static unit_t* find137(UnitTypes type,int owner){
 for(auto*u:ptr(g_ui->st.player_units[owner]))if(g_ui->unit_is(u,type)&&!g_ui->unit_dying(u))return u;
 throw std::runtime_error("Missing imported mission unit");
}
static std::vector<unit_id> army137(int owner){
 std::vector<unit_id> out;for(auto*u:ptr(g_ui->st.player_units[owner]))if(!g_ui->unit_dying(u)&&!g_ui->ut_building(u)&&!g_ui->ut_worker(u)&&u->unit_type->ground_weapon&&g_campaign->ai_idle(u))out.push_back(g_ui->get_unit_id(u));return out;
}
static int commanded137(const std::vector<unit_id>& ids){int n=0;for(auto id:ids)if(auto*u=g_ui->get_unit(id))if(u->order_type->id==Orders::AttackMove)++n;return n;}
static std::vector<uint8_t> world137(){std::vector<uint8_t>b;native_save::Codec c(false,b,g_ui->st);c.world();
 if(g_campaign){auto&a=*g_campaign;c.fields(a.towns,a.extra_towns,a.threads,a.spawned,a.ai_clock,a.ai_random,a.defence_alerts,a.defence_regions97,a.region_policy112s,a.presentation_mission);}return b;}
static void restore137(std::vector<uint8_t>& bytes){
 // Map/session preferences are loaded before native restoration in the app.
 // Isolated classification probes below deliberately change these preferences.
 g_campaign->melee_ai=false;g_campaign->melee_ai_level=2;g_campaign->presentation_mission=301;
 restore_game(bytes);need137(g_campaign->ai_campaign_session137(),"Campaign identity lost during restore");
}
static void regression137(const fs::path& data){
 open137(data);auto& a=*g_campaign;const int owner=4;
 need137(a.towns[owner].campaign&&a.towns[owner].active&&!a.defence_scripted97[owner],"PB1A script contract changed");
 need137(a.towns[3].campaign&&a.towns[3].active&&!a.defence_scripted97[3],"PB1B script contract changed");
 auto* source=find137(UnitTypes::Protoss_Dragoon,a.my_player);auto* base=find137(UnitTypes::Zerg_Lair,owner);
 openbw_debug_warp(a.get_unit_id(source).raw_value,1216,1440);source->sprite->visibility_flags=255;
 const auto army=army137(owner);need137(army.size()>=40,"Actual dispersed Zerg garrison missing");
 auto initial=save_game();int farthest=0;
 for(int hit=0;hit<8;++hit){a.unit_deal_damage(base,1_fp8,source,source->owner);a.ai_clock+=48;a.ai_defend(owner);}
 int sent=commanded137(army);for(auto id:army)if(auto*u=a.get_unit(id))if(u->order_type->id==Orders::AttackMove)farthest=std::max(farthest,a.units_distance(u,base));
 std::cout<<"MEASURE PB1A sent="<<sent<<" farthest="<<farthest<<"\n";
 if(baseline137)need137(sent>=24,"Baseline no longer reproduces broad repeated recruitment");
 else{need137(sent==0,"Unscripted campaign damage recruited remote garrisons");need137(!a.defence_alerts[owner].until,"Campaign retained supplemental legacy alert");}
 need137(a.towns[owner].attacks==0&&a.towns[owner].attackers.empty(),"Damage manufactured a script attack wave");
 std::cout<<"CASE actual-PB1A army="<<army.size()<<" remoteOrders="<<sent<<" farthest="<<farthest<<"\n";
 restore137(initial);auto& other=*g_campaign;source=find137(UnitTypes::Protoss_Dragoon,other.my_player);
 unit_t* colony=nullptr;for(auto*u:ptr(other.st.player_units[3]))if(u->position==xy(3744,1312)&&other.unit_is(u,UnitTypes::Zerg_Sunken_Colony))colony=u;
 need137(colony,"PB1B forward colony missing");openbw_debug_warp(other.get_unit_id(source).raw_value,3600,1400);source->sprite->visibility_flags=255;
 need137(other.units_distance(source,colony)<=640,"PB1B controlled attacker was not placed in combat range");
 auto secondArmy=army137(3);for(int hit=0;hit<8;++hit){other.unit_deal_damage(colony,1_fp8,source,source->owner);other.ai_clock+=48;other.ai_defend(3);}
 int secondSent=commanded137(secondArmy);std::cout<<"MEASURE PB1B sent="<<secondSent<<" army="<<secondArmy.size()<<"\n";
 need137(baseline137?secondSent>=12:secondSent==0,"PB1B remote army recruitment mismatch");
 restore137(initial);auto& b=*g_campaign;source=find137(UnitTypes::Protoss_Dragoon,b.my_player);
 // Retaliation by the attacked unit and its immediate neighbours remains the
 // ordinary engine response, before any town-level manager runs.
 auto* victim=find137(UnitTypes::Zerg_Zergling,owner);auto id=b.get_unit_id(victim);
 openbw_debug_warp(b.get_unit_id(source).raw_value,victim->position.x+64,victim->position.y);source->sprite->visibility_flags=255;
 b.unit_deal_damage(victim,1_fp8,source,source->owner);
 need137(victim->auto_target_unit==source,"Local attacked Zergling stopped retaliating");
 b.ai_clock+=48;b.ai_defend(owner);need137(commanded137(army)==0,"A hit on a mobile guard recruited the whole army");
 std::cout<<"PASS actual damage preserves local unit retaliation\n";
 if(baseline137)return;
 // A genuine previous-build alert must be dropped after load too, with no
 // new save field and no destructive rewriting of existing unit orders.
 restore137(initial);auto& c=*g_campaign;source=find137(UnitTypes::Protoss_Dragoon,c.my_player);base=find137(UnitTypes::Zerg_Lair,owner);
 auto& alert=c.defence_alerts[owner];alert.source=c.get_unit_id(source);alert.victim=c.get_unit_id(base);alert.wake=c.ai_clock;alert.until=c.ai_clock+192;
 auto old=save_game();restore137(old);g_campaign->ai_defend(owner);
 need137(!g_campaign->defence_alerts[owner].until&&commanded137(army)==0,"Saved legacy campaign alert recruited guards after restore");
 std::cout<<"PASS restored legacy alerts clear without army orders\n";
 // The built-in campaign identity covers scripts such as TB8C which do
 // not execute start_campaign. Session and script guards are independent.
 for(int mission:{1,101,201,301,401,501})for(int race=0;race<3;++race){
  restore137(initial);auto& c=*g_campaign;c.presentation_mission=mission;c.st.players[owner].race=race_t(race);
  for(auto& t:c.towns)t.campaign=false;for(auto& list:c.extra_towns)for(auto&t:list)t.campaign=false;
  source=find137(UnitTypes::Protoss_Dragoon,c.my_player);base=find137(UnitTypes::Zerg_Lair,owner);
  c.on_scenario_attack(base,source);c.ai_clock+=48;c.ai_defend(owner);
  need137(commanded137(army)==0,"Built-in campaign recruitment guard depends on faction/episode");
 }
 // Custom campaigns can request this behavior with start_campaign, including
 // an area town, without falsely applying another owner's script flags.
 for(int player=0;player<8;++player){
  restore137(initial);auto& c=*g_campaign;c.presentation_mission=0;
  for(auto&t:c.towns)t.campaign=false;for(auto&l:c.extra_towns)l.clear();
  c.towns[player].campaign=true;
  need137(c.ai_campaign_defence137(player),"start_campaign flag not respected");
  need137(!c.ai_campaign_defence137((player+1)%8),"Campaign flag leaked to another player");
  c.towns[player].campaign=false;campaign_ai::town area;area.campaign=true;c.extra_towns[player].push_back(area);
  need137(c.ai_campaign_defence137(player),"Area campaign town ignored");
  c.melee_ai=true;c.melee_ai_level=2;
  need137(!c.ai_campaign_defence137(player),"Campaign helper changed custom melee policy");
 }
 std::cout<<"PASS all episode/faction classes and per-player custom campaign flags\n";
 // The script's authored defenceuse list is still authoritative.
 restore137(initial);auto& d=*g_campaign;source=find137(UnitTypes::Protoss_Dragoon,d.my_player);base=find137(UnitTypes::Zerg_Lair,owner);
 d.ai_defence_add96(owner,4,2,int(UnitTypes::Zerg_Zergling));
 d.on_scenario_attack(base,source);d.ai_clock+=48;d.ai_defend(owner);
 need137(!d.defence_regions97[owner].empty()&&!d.defence_regions97[owner].front().defenders.empty(),"Authored campaign defenseuse stopped recruiting");
 for(auto uid:d.defence_regions97[owner].front().defenders)need137(d.unit_is(d.get_unit(uid),UnitTypes::Zerg_Zergling),"Authored defense recruited an unlisted unit");
 std::cout<<"PASS authored campaign defenseuse retains its composition\n";
 // Explicit script waves retain exact requested composition and do not turn
 // into the legacy send-every-idle-unit response.
 restore137(initial);auto& e=*g_campaign;e.towns[owner].wave[int(UnitTypes::Zerg_Zergling)]=3;
 need137(e.ai_attack112(owner),"Authored campaign wave failed");need137(e.towns[owner].attackers.size()==3,"Authored wave lost requested size");
 for(auto uid:e.towns[owner].attackers)need137(e.unit_is(e.get_unit(uid),UnitTypes::Zerg_Zergling),"Authored wave lost requested type");
 auto saved=save_game();for(int i=0;i<120;++i)native_step();auto expected=world137();restore137(saved);for(int i=0;i<120;++i)native_step();
 need137(world137()==expected,"Campaign response/wave save continuation diverged");
 std::cout<<"PASS authored attack wave and120-frame deterministic save continuation\n";
 // Non-campaign unscripted behavior stays available; only start_campaign
 // scripts lose the extra automatic army-draining response.
 restore137(initial);auto& f=*g_campaign;f.presentation_mission=0;f.towns[owner].campaign=false;
 source=find137(UnitTypes::Protoss_Dragoon,f.my_player);base=find137(UnitTypes::Zerg_Lair,owner);
 f.on_scenario_attack(base,source);f.ai_clock+=48;f.ai_defend(owner);
 need137(commanded137(army)>0,"Non-campaign legacy defense was disabled");
 std::cout<<"PASS non-campaign legacy defense preserved\n";
}
static void replay137(const fs::path& map){
 close_game();open_archive(3,map.string());int races[8]={2,0,1,1,1,1,2,1},controllers[8]={1,0,0,0,0,0,2,0};
 configured_init(640,480,0,races,controllers,0,true,false,false,nullptr,false,false,true);
 std::vector<uint64_t> hashes;for(int frame=0;frame<120;++frame){native_step();hashes.push_back(native_save::hash(world137()));}
 auto recording=native_replay::save();need137(!recording.empty(),"Current replay was not recorded");
 auto parsed=native_replay::parse(recording.data(),recording.size());need137(parsed.frames==120&&parsed.rules.present,"Current replay parse failed");
 auto old=recording;for(int i=0;i<4;++i)old[parsed.classicSize+8+i]=uint8_t(123u>>(i*8));
 auto checksum=native_save::hash_bytes(old.data(),old.size()-8);for(int i=0;i<8;++i)old[old.size()-8+i]=uint8_t(checksum>>(i*8));
 const auto before=world137();bool rejected=false;
 try{native_replay::parse(old.data(),old.size());}catch(const std::runtime_error&e){rejected=std::string(e.what()).find("different version")!=std::string::npos;}
 need137(rejected&&world137()==before,"Old engine replay was not rejected without replacing current world");
 native_replay::open(recording.data(),recording.size());for(int frame=0;frame<120;++frame){native_step();need137(native_save::hash(world137())==hashes[frame],"Current replay simulation diverged");}
 std::cout<<"PASS current120-frame replay and version123 rejection\n";
}
int main(int argc,char**argv){try{std::cout.setf(std::ios::unitbuf);need137(argc>=2,"Usage: campaign-defence137 CORE [--baseline]");baseline137=argc>2&&std::string(argv[2])=="--baseline";fs::path data=argv[1];
 open_archive(0,(data/"StarDat.mpq").string());open_archive(1,(data/"BrooDat.mpq").string());open_archive(2,(data/"patch_rt.mpq").string());
 regression137(data);if(!baseline137&&argc>2)replay137(argv[2]);close_game();std::cout<<"RESULT {\"passed\":true,\"checks\":"<<checks137<<",\"baseline\":"<<(baseline137?"true":"false")<<"}\n";return 0;
}catch(const std::exception&e){std::cerr<<"FAIL "<<e.what()<<"\n";return 1;}}
