// Asset-free real native damage consumer and mapped-field tests.
#include "../native-engine/bwgame.h"
#include <iostream>
#include <memory>
#include <stdexcept>
using namespace bwgame;
static unsigned checks=0;
static void check(bool ok,const char* why){++checks;if(!ok)throw std::runtime_error(why);}
int main(){try {
 auto global=std::make_unique<global_state>();auto game=std::make_unique<game_state>();auto state=std::make_unique<bwgame::state>();
 state->global=global.get();state->game=game.get();state_functions f(*state);game->eud_enabled95=true;
 const uint32_t expected[25]={0,0,0,0,0,1,0,128,192,256,2,0,256,128,64,3,0,256,256,256,4,0,256,256,256};
 auto read=[&](uint32_t at){uint32_t v=0;check(f.eud95_read_dword(at,v),"Mapped damage read rejected");return v;};
 auto write=[&](uint32_t at,uint32_t v,uint32_t mask=~0u){check(f.eud95_write_dword(at,v,mask),"Mapped damage write rejected");};
 for(unsigned i=0;i<25;++i){const uint32_t at=0x515b84u+4*i;check(read(at)==expected[i],"Retail table initial value differs");
  check(f.eud95_can_write_dword(at,0xdeadbeef),"Dry-run rejected");check(read(at)==expected[i],"Dry-run mutated table");
  write(at,0x12345678);write(at,0xab00,0xff00);check(read(at)==0x1234ab78,"Masked write changed adjacent bytes");write(at,expected[i]);}
 for(uint32_t at:{0x515b80u,0x515be8u,0x515b85u}){uint32_t v=0;const auto before=state->eud95.damage_factors103;check(!f.eud95_read_dword(at,v),"Unsupported adjacent/unaligned read accepted");check(!f.eud95_write_dword(at,123),"Unsupported adjacent/unaligned write accepted");check(state->eud95.damage_factors103==before,"Rejected write changed table");}
 upgrade_type_t armor_upgrade{};armor_upgrade.id=UpgradeTypes(0);
 unit_type_t type{};type.id=UnitTypes::Terran_Marine;type.hitpoints=fp8::integer(1000000);type.armor=0;type.armor_upgrade=&armor_upgrade;type.has_shield=false;
 weapon_type_t weapon{};weapon.id=WeaponTypes::Gauss_Rifle;unit_t target{};target.unit_type=&type;target.owner=0;
 // Keep a live unit, without completed graphics; the actual HP and native
 // strength consumers run, but unrelated images and iscript need no assets.
 auto hit=[&](int dt,int size,uint32_t factor,int damage,int armor=0){
  weapon.damage_type=dt;type.unit_size=size;type.armor=armor;target.hp=type.hitpoints;target.shield_points=0_fp8;
  write(0x515b88u+dt*20+size*4,factor);
  f.weapon_deal_damage(&weapon,fp8::integer(damage),1,&target,0_dir,nullptr,1);
  return int((type.hitpoints-target.hp).raw_value);
 };
 for(int dt=0;dt<5;++dt)for(int size=0;size<4;++size){const auto factor=expected[dt*5+1+size];
  check(hit(dt,size,factor,32)==int(std::max(128u,factor*32)),"Default damage type/size differs");
  check(hit(dt,size,384,32)==12288,"Custom factor did not reach native HP damage");
  check(hit(dt,size,0,32)==128,"Zero multiplier minimum hit differs");}
 check(hit(1,1,512,32,2)==15360,"Armor was not subtracted before factor");
 check(hit(4,1,512,32,2)==16384,"IgnoreArmor applied ordinary armor");
 check(hit(1,1,0x80000000u,32)==128,"Low-DWORD overflow semantics differ");
 check(hit(1,1,0xffffffffu,32)==int(0x00ffffe0u),"Raw multiplier logical shift differs");
 // Record ID is stored but never used to redirect the consumer's row.
 write(0x515b98,4);check(hit(1,1,128,32)==4096,"Record type metadata changed row lookup");
 // A fresh game must not inherit another map's table.
 bwgame::state fresh;check(fresh.eud95.damage_factors103==eud_damage_defaults103,"New-map defaults contaminated");
 const state_base_copyable copy=*state;check(copy.eud95.damage_factors103==state->eud95.damage_factors103,"State copy lost table");
 std::cout<<"RESULT {\"checks\":"<<checks<<",\"tableWords\":25,\"nativeDamageCombinations\":60,\"actualHpDamage\":true,\"maskedWrites\":true,\"integerWrap\":true}\n";
 }catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
