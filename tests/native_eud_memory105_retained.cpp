// Retained build101 adapter coverage with the intentional raw movement-byte expectation updated for105.
// Test101 adaptation: retain95 checks; raw weapon storage now fails only on consumption.
// Live native-field, byte packing, transactional-write and combat-query tests.
// Expected offsets/layout are independently specified by BWAPI BWGame.h and
// the EUD Book; this harness does not derive its addresses from the adapter.
#include "../native-engine/bwgame.h"
#include <iostream>
#include <memory>
#include <stdexcept>
using namespace bwgame;
static unsigned checks=0;
static void check(bool v,const char* m){++checks;if(!v)throw std::runtime_error(m);}
static uint32_t read95(const state_functions& f,uint32_t a){uint32_t n=0;check(f.eud95_read_dword(a,n),"Mapped read failed");return n;}
static void write95(state_functions& f,uint32_t a,uint32_t n,uint32_t m=~0u){check(f.eud95_write_dword(a,n,m),"Mapped write failed");}
int main(){try{
 auto global=std::make_unique<global_state>();auto game=std::make_unique<game_state>();auto state=std::make_unique<bwgame::state>();
 state->global=global.get();state->game=game.get();state_functions f(*state);auto& s=*state;auto& g=*game;
 g.map_tile_width=128;g.map_tile_height=64;g.tileset_index=5;
 g.unit_types.vec.resize(228);g.weapon_types.vec.resize(130);g.upgrade_types.vec.resize(61);g.tech_types.vec.resize(44);
 global->flingy_types.vec.resize(209);global->sprite_types.vec.resize(517);global->image_types.vec.resize(999);global->order_types.vec.resize(189);
 for(unsigned i=0;i<999;++i)global->image_types.vec[i].id=ImageTypes(i);
 for(unsigned i=0;i<517;++i){global->sprite_types.vec[i].id=SpriteTypes(i);global->sprite_types.vec[i].image=&global->image_types.vec[0];}
 for(unsigned i=0;i<209;++i){global->flingy_types.vec[i].id=FlingyTypes(i);global->flingy_types.vec[i].sprite=&global->sprite_types.vec[0];}
 // Build96 makes the sprite/image tables map-local as well. Mirror the real
 // new-game clone and pointer rebinding rather than leaving the local tables
 // absent in this synthetic fixture.
 g.image_types.vec=global->image_types.vec;g.sprite_types.vec=global->sprite_types.vec;
 for(auto& sprite:g.sprite_types.vec)sprite.image=&g.image_types.vec[0];
 g.flingy_types.vec=global->flingy_types.vec;
 for(auto& flingy:g.flingy_types.vec)flingy.sprite=&g.sprite_types.vec[0];
 for(unsigned i=0;i<189;++i)global->order_types.vec[i].id=Orders(i);
 for(unsigned i=0;i<61;++i)g.upgrade_types.vec[i].id=UpgradeTypes(i);
 for(unsigned i=0;i<44;++i)g.tech_types.vec[i].id=TechTypes(i);
 for(unsigned i=0;i<130;++i){auto& w=g.weapon_types.vec[i];w.id=WeaponTypes(i);w.damage_upgrade=&g.upgrade_types.vec[0];w.flingy=&g.flingy_types.vec[0];}
 for(unsigned i=0;i<228;++i){auto& u=g.unit_types.vec[i];u.id=UnitTypes(i);u.ground_weapon=&g.weapon_types.vec[0];u.air_weapon=nullptr;u.turret_unit_type=nullptr;u.subunit2=nullptr;u.armor_upgrade=nullptr;u.flingy=&g.flingy_types.vec[0];u.sight_range=7;u.dimensions={{8,8},{8,8}};}
 for(unsigned p=0;p<12;++p){
  write95(f,0x57F0F0+p*4,0xfedcba98u+p);check(uint32_t(s.current_minerals[p])==0xfedcba98u+p,"Mineral player/order mapping");
  write95(f,0x57F120+p*4,200+p);check(s.current_gas[p]==int(200+p),"Gas mapping");
  write95(f,0x57F150+p*4,300+p);check(s.total_gas_gathered[p]==int(300+p),"Harvested gas mapping");
  write95(f,0x57F180+p*4,400+p);check(s.total_minerals_gathered[p]==int(400+p),"Harvested mineral mapping");
  write95(f,0x57F1EC+p*4,1u<<p);check(s.shared_vision[p]==1u<<p,"Vision source mapping");
  s.non_building_counts[p]=101+p;s.completed_non_building_counts[p]=201+p;s.total_non_buildings_ever_completed[p]=301+p;
  s.building_counts[p]=401+p;s.completed_building_counts[p]=501+p;s.total_buildings_ever_completed[p]=601+p;s.factory_counts[p]=701+p;s.completed_factory_counts[p]=801+p;
  check(read95(f,0x581DE4+p*4)==101+p&&read95(f,0x581E14+p*4)==201+p&&read95(f,0x581E44+p*4)==301+p,"Men count versus completed/ever-produced aliases");
  check(read95(f,0x581F34+p*4)==401+p&&read95(f,0x581F64+p*4)==501+p&&read95(f,0x581F94+p*4)==601+p,"Building count versus completed/ever-produced aliases");
  check(read95(f,0x582084+p*4)==701+p&&read95(f,0x5820B4+p*4)==801+p,"Factory count versus completed aliases");
  for(unsigned t=0;t<3;++t){unsigned b=t==0?0x5820E4:t==1?0x582114:0x5822F4;write95(f,b+p*4,0xabcdef00u+p+t);check(read95(f,b+p*4)==0xabcdef00u+p+t,"Aux owner counter wrap/readback");}
  for(unsigned r=0;r<3;++r){unsigned b=0x582144+r*144;write95(f,b+p*4,20+p);write95(f,b+48+p*4,10+p);check(s.supply_available[p][r].raw_value==int(20+p)&&s.supply_used[p][r].raw_value==int(10+p),"Supply race/order/half units");check(read95(f,b+96+p*4)==400,"Supply max not doubled");write95(f,b+96+p*4,1000);check(s.eud_supply_max95[p][r].raw_value==1000,"Supply maximum memory write lost");check(f.max_supply95(p,r).raw_value==400,"Ordinary map cap changed");g.eud_enabled95=true;check(f.max_supply95(p,r).raw_value==1000,"EUD mutable supply cap ignored");g.eud_enabled95=false;}
  for(unsigned u=0;u<228;++u){s.unit_counts[p][UnitTypes(u)]=int(100000+p*1000+u);s.completed_unit_counts[p][UnitTypes(u)]=int(200000+p*1000+u);check(read95(f,0x582324+(u*12+p)*4)==100000+p*1000+u,"Unit table transposition");check(read95(f,0x584DE4+(u*12+p)*4)==200000+p*1000+u,"Completed table transposition");}
 }
 // The virtual cap must affect the actual production gate, not only its HUD.
 auto& marine=g.unit_types.vec[unsigned(UnitTypes::Terran_Marine)];marine.flags=unit_type_t::flags_t(0);marine.group_flags=GroupFlags::Terran;marine.supply_required=fp1::integer(1);
 s.supply_available[0][unsigned(race_t::terran)]=fp1::integer(500);s.supply_used[0][unsigned(race_t::terran)]=fp1::integer(250);
 check(!f.has_available_supply_for(0,&marine),"Ordinary production exceeded the 200 supply cap");g.eud_enabled95=true;
 check(f.has_available_supply_for(0,&marine),"EUD supply maximum did not unlock actual production");
 write95(f,0x582234,500);check(!f.has_available_supply_for(0,&marine),"Lowered EUD supply maximum did not block production");
 write95(f,0x582234,1000);s.supply_available[0][unsigned(race_t::terran)]=fp1::integer(250);check(!f.has_available_supply_for(0,&marine),"EUD cap bypassed actual supply providers");g.eud_enabled95=false;
 write95(f,0x51CA14,0xfedcba98);check(s.lcg_rand_state==0xfedcba98&&read95(f,0x51CA14)==0xfedcba98,"Random seed address lost bits");
 check(read95(f,0x57F1D4)==(64u<<16|128u),"Packed map dimensions");s.current_frame=321;check(read95(f,0x57F23C)==321,"Frame count stale");
 write95(f,0x58D634,0x01020100u);check(s.alliances[0][0]==0&&s.alliances[0][1]==1&&s.alliances[0][2]==2&&s.alliances[0][3]==1,"Packed alliances little endian");
 auto old=read95(f,0x58D634);check(!f.eud95_write_dword(0x58D634,0x03000000u),"Invalid alliance state accepted");check(read95(f,0x58D634)==old,"Failed packed write partially mutated alliances");
 s.locations.resize(255);for(unsigned i=0;i<255;++i){unsigned b=0x58DC60+i*20;write95(f,b,100+i);write95(f,b+4,200+i);write95(f,b+8,300+i);write95(f,b+12,400+i);write95(f,b+16,0x003f0000u|i);auto&l=s.locations[i];check(l.area.from==xy(100+i,200+i)&&l.area.to==xy(300+i,400+i),"Location address/stride");check(l.string_index==i&&l.elevation_flags==63,"Location string/height packing");check(read95(f,b+16)==(0x003f0000u|i),"Location metadata readback");}
 for(unsigned i=0;i<228;++i){unsigned b=0x662350+i*4;write95(f,b,(50+i)*256+128);check(g.unit_types.vec[i].hitpoints.raw_value==int((50+i)*256+128),"HP fixed-point loss");unit_t u{};u.unit_type=&g.unit_types.vec[i];u.status_flags=unit_t::status_flags_t(0);f.set_unit_hp(&u,fp8::integer(10000));check(u.hp.raw_value==int((50+i)*256+128),"HP mutation not consumed by native HP clamp");}
 write95(f,0x656EB0,33u|44u<<16);write95(f,0x657678,4u|5u<<16);write95(f,0x58D2B0,7,255);check(f.weapon_damage_amount(&g.weapon_types.vec[0],0).raw_value==61*256,"Native damage does not observe changed DAT/upgrade fields");
 write95(f,0x6636B8,5,255);check(g.unit_types.vec[0].ground_weapon==&g.weapon_types.vec[5],"Weapon ID not rebound to native pointer");old=read95(f,0x6636B8);
 // Test101 deliberately supports raw bootstrap bytes. Retain exact storage,
 // require guarded native consumption, then restore before later queries.
 write95(f,0x6636B8,0xff000006u);check(read95(f,0x6636B8)==0xff000006u,"Raw packed weapon IDs were clamped");
 check(g.unit_types.vec[0].ground_weapon==&g.weapon_types.vec[6]&&WeaponTypes(g.unit_types.vec[3].ground_weapon)==WeaponTypes(255),"Mixed valid/raw weapon references lost");
 bool weaponRejected=false;try{(void)bool(g.unit_types.vec[3].ground_weapon);}catch(const std::exception&){weaponRejected=true;}
 check(weaponRejected,"Unsupported staged weapon ID consumed by native gameplay");write95(f,0x6636B8,old);
 check(read95(f,0x6636B8)==old,"Staged weapon ID restoration differs");
 // Preserve the rejected multi-reference transaction assertion using a table
 // whose out-of-range references remain unsupported, rather than the newly
 // implemented raw weapon storage column.
 const auto oldLinks=read95(f,0x6607C0);check(!f.eud95_write_dword(0x6607C0,0xffff0006u),"Invalid turret unit ID accepted");
 check(read95(f,0x6607C0)==oldLinks,"Failed multi-reference write partly applied");
 write95(f,0x6636B8,130,255);check(!g.unit_types.vec[0].ground_weapon,"None weapon did not become null");
 // Test97 preserves bootstrap bytes, rejecting an unsupported range only
 // when the native vision routine consumes it. Test96 remains unchanged.
 write95(f,0x663238,11,255);old=read95(f,0x663238);write95(f,0x663238,255,255);
 check((read95(f,0x663238)&255)==255,"Encoded sight byte was not preserved");
 bool sightRejected=false;try{f.reveal_sight_at({0,0},g.unit_types.vec[0].sight_range,1,true);}catch(const std::exception&){sightRejected=true;}
 check(sightRejected,"Unsupported sight range reached native vision");write95(f,0x663238,old);
 check(read95(f,0x663238)==old,"Temporary encoded sight byte did not restore");
 write95(f,0x6617C8,12u|14u<<16);check(g.unit_types.vec[0].dimensions.from==xy(12,14)&&g.max_unit_width==21&&g.max_unit_height==23,"Dimension mutation did not refresh search bounds");
 for(unsigned i=0;i<12*24;++i){unsigned a=0x58CF44+i;write95(f,a&~3u,1u<<((a&3u)*8),255u<<((a&3u)*8));check(s.tech_researched[i/24][TechTypes(i%24)],"SC research layout");}
 for(unsigned i=0;i<12*20;++i){unsigned a=0x58F140+i;write95(f,a&~3u,1u<<((a&3u)*8),255u<<((a&3u)*8));check(s.tech_researched[i/20][TechTypes(24+i%20)],"BW research layout");}
 for(unsigned i=0;i<12*15;++i){unsigned a=0x58F32C+i;write95(f,a&~3u,9u<<((a&3u)*8),255u<<((a&3u)*8));check(s.upgrade_levels[i/15][UpgradeTypes(46+i%15)]==9,"BW upgrade layout");}
 // EUD downgrade of a completed speed/cooldown upgrade must remove cached
 // per-unit flags, not merely change the player's numeric research level.
 unit_t zergling{};zergling.unit_type=&g.unit_types.vec[unsigned(UnitTypes::Zerg_Zergling)];zergling.owner=0;
 zergling.status_flags=unit_t::status_flags_t(0);zergling.flingy_movement_type=0;zergling.flingy_type=&g.flingy_types.vec[0];zergling.stim_timer=zergling.ensnare_timer=0;
 s.player_units[0].push_back(zergling);unsigned speed=0x58D2B0+unsigned(UpgradeTypes::Metabolic_Boost),cd=0x58D2B0+unsigned(UpgradeTypes::Adrenal_Glands);
 write95(f,speed&~3u,1u<<((speed&3u)*8),255u<<((speed&3u)*8));check(f.u_speed_upgrade(&zergling),"Existing unit did not gain speed upgrade");
 write95(f,speed&~3u,0,255u<<((speed&3u)*8));check(!f.u_speed_upgrade(&zergling),"Existing unit kept removed speed upgrade");
 write95(f,cd&~3u,1u<<((cd&3u)*8),255u<<((cd&3u)*8));check(f.u_cooldown_upgrade(&zergling),"Existing unit did not gain cooldown upgrade");
 write95(f,cd&~3u,0,255u<<((cd&3u)*8));check(!f.u_cooldown_upgrade(&zergling),"Existing unit kept removed cooldown upgrade");s.player_units[0].remove(zergling);
 // All seven independently specified Flingy arrays, including their final
 // entries, retain DAT byte packing and mutate native per-map movement data.
 auto packed=[&](unsigned base,unsigned width,unsigned index,uint32_t value){unsigned a=base+width*index,shift=(a&3u)*8;uint32_t mask=width==4?~0u:((1u<<(width*8))-1u)<<shift;write95(f,a&~3u,value<<shift,mask);check(((read95(f,a&~3u)&mask)>>shift)==value,"Flingy packed readback");};
 for(unsigned i=0;i<209;++i){
  packed(0x6CA318,2,i,(i*3)%517);packed(0x6C9EF8,4,i,0x12340000u+i);
  packed(0x6C9C78,2,i,0xff00u+i);packed(0x6C9930,4,i,0x76540000u+i);
  packed(0x6C9E20,1,i,i);packed(0x6CA240,1,i,255-i);packed(0x6C9858,1,i,i%3);
  const auto& v=g.flingy_types.vec[i];check(v.sprite==&g.sprite_types.vec[(i*3)%517]&&v.top_speed.raw_value==int(0x12340000u+i)&&v.acceleration.raw_value==int(i)-256&&v.halt_distance.raw_value==int(0x76540000u+i)&&v.turn_rate.raw_value==int(i)&&v.unused==int(255-i)&&v.movement_type==int(i%3),"Flingy native field mapping/sign extension");
  check(global->flingy_types.vec[i].sprite==&global->sprite_types.vec[0]&&global->flingy_types.vec[i].top_speed.raw_value==0&&global->flingy_types.vec[i].movement_type==0,"Flingy mutation leaked to immutable global baseline");
 }
 old=read95(f,0x6CA318);check(!f.eud95_write_dword(0x6CA318,6u|(517u<<16)),"Out-of-range sprite reference admitted");check(read95(f,0x6CA318)==old,"Packed sprite validation partially committed");
 old=read95(f,0x6C9858);check(f.eud95_write_dword(0x6C9858,0x00000301),"Raw Flingy movement byte rejected");check(read95(f,0x6C9858)==0x00000301,"Packed movement value was normalized");write95(f,0x6C9858,old);
 check(!f.eud95_write_dword(0x6C9928,0x100),"Flingy alignment padding accepted mutation");uint32_t unmapped=0;check(!f.eud95_read_dword(0x6C992C,unmapped),"Flingy inter-table gap silently zero-filled");
 packed(0x6644F8,1,0,9);write95(f,0x656CA8,9);check(g.unit_types.vec[0].flingy==&g.flingy_types.vec[9]&&g.weapon_types.vec[0].flingy==&g.flingy_types.vec[9]&&f.get_flingy_type(FlingyTypes(9))==&g.flingy_types.vec[9],"Unit/weapon Flingy pointers escaped per-map table");
 // Three arithmetic writes taken from the original G4 map payload. Native
 // refresh observes them; unrelated cached existing-unit values stay cached.
 packed(0x6C9858,1,9,2);packed(0x6C9C78,2,9,40);packed(0x6C9EF8,4,9,500);packed(0x6C9E20,1,9,64);packed(0x6C9930,4,9,777);
 unit_t moving{};moving.unit_type=&g.unit_types.vec[0];moving.flingy_type=&g.flingy_types.vec[9];moving.flingy_movement_type=0;moving.owner=0;moving.status_flags=unit_t::status_flags_t(0);moving.flingy_top_speed=fp8::from_raw(500);
 write95(f,0x6C9860,read95(f,0x6C9860)-0x200);write95(f,0x6C9C88,read95(f,0x6C9C88)+0x02940000);write95(f,0x6C9F1C,read95(f,0x6C9F1C)+0xD55);
 check(g.flingy_types.vec[9].movement_type==0&&g.flingy_types.vec[9].acceleration.raw_value==700&&g.flingy_types.vec[9].top_speed.raw_value==3913,"Original G4 arithmetic Flingy edits");check(moving.flingy_top_speed.raw_value==500,"DAT write incorrectly rewrote cached unit movement");
 f.update_unit_speed(&moving);check(moving.flingy_top_speed.raw_value==3913&&moving.flingy_acceleration.raw_value==700&&moving.flingy_turn_rate.raw_value==64,"Native movement refresh ignored Flingy DAT");moving.next_speed=moving.flingy_top_speed;check(f.unit_halt_distance(&moving).raw_value==777,"Native halt distance ignored Flingy DAT");
 check(f.eud95_is_dat_address(0x6C9860)&&f.eud95_is_dat_address(0x6C9C88)&&f.eud95_is_dat_address(0x6C9F1C),"Flingy edits omitted from saved DAT overlays");
 // Alignment padding of these fixed static arrays is readable zero, not a
 // license to swallow unrelated addresses or write unsupported bytes.
 write95(f,0x656FB8+128,0x00001122u,65535);check(read95(f,0x656FB8+128)==0x1122u,"Last two cooldown entries/padding");check(!f.eud95_write_dword(0x656FB8+128,0x331122),"DAT padding mutation was silently ignored");
 unsigned ir=0x656FB8+unsigned(WeaponTypes::Irradiate);write95(f,ir&~3u,5u<<((ir&3u)*8),255u<<((ir&3u)*8));check(!f.eud95_write_dword(ir&~3u,0,255u<<((ir&3u)*8)),"Irradiate zero-cooldown division was admitted");
 uint32_t dummy=0;check(!f.eud95_read_dword(0x12345678,dummy),"Unknown read silently zero-filled");check(!f.eud95_write_dword(0x12345678,1),"Unknown write silently accepted");check(!f.eud95_read_dword(0x57F0F1,dummy),"Unaligned dword read accepted");
 old=read95(f,0x656EB0);check(f.eud95_can_write_dword(0x656EB0,40,65535),"Valid dry-run rejected");check(read95(f,0x656EB0)==old,"Dry run changed data");
 check(f.eud95_is_dat_address(0x656EB0)&&f.eud95_is_dat_address(0x58F050)&&!f.eud95_is_dat_address(0x58F140)&&!f.eud95_is_dat_address(0x57F0F0),"DAT persistence scope incorrect");
 std::cout<<"PASS "<<checks<<" EUD memory adapter checks: byte packing, live combat data, all-player native tables, full locations, atomic writes, bounds and strict unknowns\n";return 0;
 }catch(const std::exception&e){std::cerr<<"FAIL "<<e.what()<<"\n";return 1;}}
