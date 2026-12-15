// Real campaign maps and ordinary UMS input; no game assets are bundled.
#include "../native/runtime.cpp"
#include <iostream>
#include <fstream>
#include <filesystem>
using namespace bwgame;
namespace fs=std::filesystem;
static unsigned checks=0,campaign_targets=0,input_cases=0;
static void need(bool value,const char* why){++checks;if(!value)throw std::runtime_error(why);}
static std::vector<uint8_t> world(){std::vector<uint8_t> b;native_save::Codec c(false,b,g_ui->st);c.world();return b;}
static void select(unit_t* unit){
 g_ui->clear_pending();g_ui->targeting=false;g_ui->menu=0;g_ui->outgoing.clear();
 g_ui->current_selection_clear();g_ui->current_selection_add(unit);g_ui->refresh_card();
}
static unit_t* attacker(){for(auto*u:ptr(g_ui->st.player_units[g_ui->my_player]))
 if(!g_ui->unit_dying(u)&&!g_ui->ut_building(u)&&!g_ui->ut_worker(u)&&g_ui->command_can_attack(u))return u;
 throw std::runtime_error("No actual player combat unit");}
static void render(){openbw_render(g_ui->st.current_frame*42.0);}
static xy pixel(unit_t* target){
 g_ui->screen_pos=target->sprite->position-xy(320,180);g_ui->clamp_viewport();render();
 const xy center=target->sprite->position-g_ui->screen_pos;
 for(int r=0;r<=40;r+=2)for(int y=-r;y<=r;y+=2)for(int x=-r;x<=r;x+=2){
  xy p=center+xy(x,y);if(p.x<4||p.x>=636||p.y<4||p.y>=366)continue;
  if(g_ui->select_get_unit_at(g_ui->screen_to_map(p.x,p.y))==target)return p;
 }
 throw std::runtime_error("Actual target has no clickable pixel: "+std::to_string(int(target->unit_type->id)));
}
static std::vector<uint8_t> last_record(const a_vector<uint8_t>& bytes){
 std::vector<uint8_t> last;size_t at=0;
 while(at<bytes.size()){need(bytes.size()-at>=2,"Truncated command length");size_t n=bytes[at]|size_t(bytes[at+1])<<8;at+=2;
  need(n&&n<=bytes.size()-at,"Invalid command size");last.assign(bytes.begin()+at,bytes.begin()+at+n);at+=n;}
 return last;
}
static uint32_t target_id(const std::vector<uint8_t>& r){return r[5]|uint32_t(r[6])<<8|uint32_t(r[7])<<16|uint32_t(r[8])<<24;}
static int classify(xy p){
 const auto before=world();const auto pending=g_ui->outgoing;int action=openbw_touch_action(p.x,p.y);
 need(world()==before&&g_ui->outgoing==pending,"Touch classification changed simulation or command stream");return action;
}
static a_vector<uint8_t> dispatch(xy p,bool desktop=false){
 g_ui->outgoing.clear();const auto before=world();
 if(desktop){command(0,p.x,p.y,0,0);command(33,1,3,1,0);command(33,0,3,1,0);}
 else command(4,p.x,p.y,0,0);
 render();need(before==world(),"Input changed simulation before synchronized command application");
 auto bytes=g_ui->outgoing;g_ui->outgoing.clear();++input_cases;return bytes;
}
static void context(unit_t* actor,unit_t* target){
 select(actor);const auto p=pixel(target);need(classify(p)==1,"Friendly/rescue/neutral tap forced Attack");
 const auto tap=dispatch(p);const auto record=last_record(tap);
 need(!record.empty()&&record[0]==203&&target_id(record)==g_ui->get_unit_id(target).raw_value,"Friendly tap did not issue contextual target order");
 select(actor);const auto right=dispatch(p,true);need(tap==right,"Touch and desktop context streams differ");
 need(g_ui->primary_selected()==actor,"Friendly context tap replaced current selection");
 const auto* order=g_ui->get_default_order(g_ui->default_action(actor),actor,target->position,target,nullptr);
 need(order&&order->id==Orders::Follow,"Actual neutral default order is not Follow");
}
static void enemy(unit_t* actor,unit_t* target){
 select(actor);const auto p=pixel(target);need(classify(p)==3,"Enemy tap stopped offering Attack");
 auto attack=last_record(dispatch(p));need(attack.size()==13&&attack[0]==204&&attack[11]==int(Orders::AttackDefault)&&target_id(attack)==g_ui->get_unit_id(target).raw_value,"Enemy tap lost explicit attack target");
 select(actor);auto right=last_record(dispatch(p,true));need(right.size()==12&&right[0]==203,"Desktop right-click lost default command");
 const auto* order=g_ui->get_default_order(g_ui->default_action(actor),actor,target->position,target,nullptr);
 need(order&&order->id==Orders::AttackDefault,"Enemy right-click no longer resolves to Attack");
}
static void force_attack(unit_t* actor,unit_t* target){
 select(actor);const auto p=pixel(target);g_ui->start_target(g_ui->T_ATTACK);need(classify(p)==2,"Explicit Attack targeting was overridden");
 const auto record=last_record(dispatch(p));need(record.size()==13&&record[0]==204&&record[11]==int(Orders::AttackDefault)&&target_id(record)==g_ui->get_unit_id(target).raw_value,"Explicit Attack cannot target a vulnerable friendly building");
}
static unit_t* find(UnitTypes type,int owner){for(auto*u:ptr(g_ui->st.player_units[owner]))if(g_ui->unit_is(u,type)&&!g_ui->unit_dying(u))return u;return nullptr;}
static void campaign(const fs::path& data,int code,const fs::path& pack){
 close_game();open_archive(3,(data/(code==201?"StarCraft.mpq":"BroodWar.mpq")).string());openbw_init_campaign(640,480,code);
 openbw_set_external_cursor(1);command(26,1,0,0,0);command(22,0,1,1,0);
 for(int i=0;i<120;++i)native_step();need(!g_ui->campaign_control_lock&&!g_ui->paused,"Actual mission opening still locks input");
 g_ui->fog_player=-1;auto* actor=attacker();unit_t* vulnerable=nullptr;unsigned count=0;bool gate=false;
 const auto alliances=g_ui->st.alliances;
 for(auto&list:g_ui->st.player_units)for(auto*u:ptr(list))if(u->owner!=actor->owner&&g_ui->ut_building(u)&&g_ui->unit_race(u)==race_t::protoss&&!g_ui->unit_dying(u)){
  need(!g_ui->unit_target_is_enemy(actor,u),"Authored Protoss rescue/neutral building unexpectedly hostile");
  const int controller=g_ui->st.players[u->owner].controller;
  need(controller==player_t::controller_neutral||controller==player_t::controller_rescue_passive,"Authored building is not neutral or rescue-owned");
  context(actor,u);++count;++campaign_targets;
  if(!g_ui->u_invincible(u))vulnerable=u;
  if(int(u->unit_type->id)==189){gate=true;need(code==301&&u->owner==7&&g_ui->u_invincible(u),"Warp Gate authored owner/invincibility changed");}
 }
 need(count>=6&&vulnerable,"Missing actual campaign building coverage");need(code!=301||gate,"Escape from Aiur Warp Gate not tested");
 need(g_ui->st.alliances==alliances,"Context fix rewrote mission alliances");force_attack(actor,vulnerable);
 // Execute the real contextual stream once: no damage or Attack order appears.
 select(actor);const auto p=pixel(vulnerable);const auto bytes=dispatch(p);const auto hp=vulnerable->hp,shields=vulnerable->shield_points;
 g_ui->apply_commands(g_ui->my_player,bytes.data(),bytes.size());
 need(actor->order_type->id!=Orders::AttackUnit&&actor->order_type->id!=Orders::AttackDefault,"Friendly contextual order resolved to Attack");
 need(vulnerable->hp==hp&&vulnerable->shield_points==shields,"Friendly contextual application damaged target");
 // Only the style changes: command identity/coordinates must remain identical.
 select(actor);const auto classic=dispatch(pixel(vulnerable));
 need(set_hd2_sprites(pack.string(),true)==999,"Cannot enable supplied HD pack");select(actor);const auto hd=dispatch(pixel(vulnerable));
 need(hd==classic,"Classic and HD hit-testing emitted different friendly commands");
 need(set_hd2_sprites(pack.string(),false)==999,"Cannot restore Classic style");
 std::cout<<"PASS actual mission "<<code<<": "<<count<<" neutral/rescue buildings, touch/right-click parity, explicit Attack, unchanged alliances, Classic/HD command identity\n";
}
static void ums(const fs::path& path){
 close_game();open_archive(3,path.string());int races[]={2,1,2,2,2,1,1,1},controllers[]={1,2,0,0,2,0,0,0};
 configured_init(640,480,0,races,controllers,1,true,false,false,nullptr,false,false,true);
 openbw_set_external_cursor(1);command(26,1,0,0,0);command(22,0,1,1,0);for(int i=0;i<2;++i)native_step();g_ui->fog_player=-1;
 need(g_campaign&&g_campaign->use_map_settings,"Fixture did not use authored map settings");
 auto* actor=find(UnitTypes::Protoss_Zealot,0);auto* neutral=find(UnitTypes::Protoss_Pylon,2);
 auto* rescue=find(UnitTypes::Protoss_Pylon,3);auto* ally=find(UnitTypes::Protoss_Pylon,4);
 auto* hostile=find(UnitTypes::Protoss_Pylon,1);auto* own=find(UnitTypes::Protoss_Pylon,0);auto* foreign=find(UnitTypes::Terran_Marine,1);
 need(actor&&neutral&&rescue&&ally&&hostile&&own&&foreign,"UMS relation fixture incomplete");
 context(actor,neutral);context(actor,rescue);context(actor,ally);enemy(actor,hostile);force_attack(actor,neutral);
 select(actor);need(classify(pixel(own))==0,"Owned building tap stopped selecting");
 select(actor);g_ui->current_selection_add(foreign);need(classify(pixel(neutral))!=3,"Foreign selection member forced friendly Attack");
 select(foreign);need(classify(pixel(neutral))==0,"Nonowned selection issued a command");
 select(actor);auto enemy_pixel=pixel(foreign);foreign->sprite->visibility_flags=0;g_ui->fog_player=0;
 need(g_ui->unit_hidden_by_fog(foreign),"Hidden enemy setup failed");need(classify(enemy_pixel)==3,"Hidden target did not become ordinary ground attack-move");
 auto hidden=last_record(dispatch(enemy_pixel));need(hidden.size()==11&&hidden[0]==21&&hidden[9]==int(Orders::AttackMove),"Hidden unit leaked into attack target stream");
 g_ui->fog_player=-1;foreign->sprite->visibility_flags=255;
 // Real CHK triggers change this computer player's relationship at one/two
 // elapsed seconds. Classification follows live state, never a fixed faction.
 while(g_ui->st.current_frame<50)native_step();g_ui->fog_player=-1;enemy(actor,ally);
 while(g_ui->st.current_frame<100)native_step();g_ui->fog_player=-1;context(actor,ally);
 auto saved=save_game();const auto actor_id=g_ui->get_unit_id(actor),neutral_id=g_ui->get_unit_id(neutral);
 restore_game(saved);actor=g_ui->get_unit(actor_id);neutral=g_ui->get_unit(neutral_id);g_ui->fog_player=-1;context(actor,neutral);
 select(actor);const auto p=pixel(neutral);touch_attack_move=false;need(classify(p)==1,"Move-tap setting changed relationship classification");
 const auto moved=last_record(dispatch(p));need(moved.size()==12&&moved[0]==203,"Move-tap setting lost friendly context");touch_attack_move=true;
 std::cout<<"PASS UMS: own/allied/rescue/neutral/enemy Protoss, explicit Attack, mixed ownership, hidden targets, authored alliance changes and save restore\n";
}
int main(int argc,char**argv){try{
 need(argc==4,"Usage: neutral134 CLASSIC_DATA HD_PACK UMS_MAP");const fs::path data=argv[1],pack=argv[2];
 open_archive(0,(data/"StarDat.mpq").string());open_archive(1,(data/"BrooDat.mpq").string());open_archive(2,(data/"patch_rt.mpq").string());
 campaign(data,201,pack);campaign(data,301,pack);ums(argv[3]);
 need(native_replay::ENGINE==123,"UI-only fix changed simulation compatibility");
 std::cout<<"RESULT {\"passed\":true,\"checks\":"<<checks<<",\"campaignBuildingTargets\":"<<campaign_targets<<",\"inputCases\":"<<input_cases<<",\"simulationVersion\":"<<native_replay::ENGINE<<"}\n";
 close_game();return 0;
}catch(const std::exception&e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
