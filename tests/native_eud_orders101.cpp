#define EUD_AI96_NO_MAIN
#include "native_eud_ai96.cpp"
#undef EUD_AI96_NO_MAIN
static void open_orders101(const std::string& map,unsigned profile=1,bool network=true,bool eud=true){
 close_game();open_archive(3,map);int races[8]={1,1,1,1,1,1,1,1},controllers[8]={1,network?1:0,0,0,0,0,0,0};
 configured_init(640,480,0,races,controllers,0,true,false,network,nullptr,false,false,true,nullptr,nullptr,0,profile,24);
 check96(g_campaign&&g_ui->game_st.eud_enabled95==eud,"Orders fixture admission differs");
}
static void advance_orders101(){if(net_active&&!native_replay::is_active())tick96();else native_step();}
static void set_order_byte101(uint32_t base,Orders order,unsigned value){g_campaign->eud95_write_bytes(base+unsigned(order),value,1);}
static void fields_orders101(const std::string& map){
 open_orders101(map);auto& c=*g_campaign;c.eud95_initialize();auto original=net_save();
 std::vector<uint8_t> raw(189*22);for(unsigned i=0;i<189;++i){raw[189*2+i]=uint8_t(i+2);raw[189*9+i]=uint8_t(255-i);}
 const auto imported=data_loading::load_orders_dat(raw);for(unsigned i=0;i<189;++i)check96(imported.vec[i].targets_enemies==uint8_t(i+2)&&imported.vec[i].can_be_queued==uint8_t(255-i),"Raw orders import normalized nonboolean bytes");
 const auto target_base=c.game_st.order_weapon_targeting101,queue_base=c.game_st.order_can_be_queued101;
 for(unsigned i=0;i<189;++i)check96(target_base[i]==c.global_st.order_types.vec[i].targets_enemies&&queue_base[i]==c.global_st.order_types.vec[i].can_be_queued,"Fresh map DAT differs from immutable imports");
 for(uint32_t base:{0x664b00u,0x665700u}){
  for(unsigned i=0;i<188;i+=4){const uint32_t word=uint32_t(uint8_t(i+2))|uint32_t(uint8_t(i+37))<<8|uint32_t(uint8_t(i+101))<<16|uint32_t(uint8_t(255-i))<<24;c.eud95_write(base+i,word);check96(c.eud95_read(base+i)==word,"Packed raw order DWORD lost bits");}
  c.eud95_write(base+188,255);check96(c.eud95_read(base+188)==255,"Final order/padding DWORD differs");
  c.eud95_write(base,0x55aa0000,0xffff0000);check96(c.eud95_read(base)==0x55aa2502,"Masked raw order DWORD changed neighbors");
  uint32_t before=c.eud95_read(base+188);reject96([&]{c.eud95_write(base+188,0x1234);},"Padding write accepted");check96(c.eud95_read(base+188)==before,"Rejected mixed padding write partially changed final order");
  reject96([&]{c.eud95_read(base+192);},"Order column read escaped into next column");reject96([&]{c.eud95_write(base+192,1);},"Order column write escaped into next column");
 }
 auto changed=net_save();const auto world=world_bytes89();const auto target=c.game_st.order_weapon_targeting101,queue=c.game_st.order_can_be_queued101;const auto h=sync89();
 c.eud95_write(0x664b00u,c.eud95_read(0x664b00u)^0x100u);check96(sync89()!=h,"Order overlay missing from canonical hash");
 net_restore(original);check96(c.game_st.order_weapon_targeting101==target_base&&c.game_st.order_can_be_queued101==queue_base,"Baseline restore leaked order edits");
 net_restore(changed);compare_world89(world,"Restored orders canonical world differs");check96(c.game_st.order_weapon_targeting101==target&&c.game_st.order_can_be_queued101==queue,"Restore failed to apply both raw DAT overlays");
 for(unsigned i=0;i<189;++i)check96(c.global_st.order_types.vec[i].targets_enemies==target_base[i]&&c.global_st.order_types.vec[i].can_be_queued==queue_base[i],"Map edits leaked into global original order types");
 for(uint32_t address:{0x664bbcu,0x6657bcu}){net_restore(original);c.st.eud95.dat_overrides[address]=0x100;auto bad=net_save();net_restore(original);const auto before=world_bytes89();reject96([&]{net_restore(bad);},"Saved nonzero order padding accepted");compare_world89(before,"Rejected order save changed live world");}
 open_orders101(map);check96(g_campaign->game_st.order_weapon_targeting101==target_base&&g_campaign->game_st.order_can_be_queued101==queue_base,"Fresh match inherited previous map DAT edits");
}
static void consumers_orders101(const std::string& map){
 open_orders101(map);auto& c=*g_campaign;c.eud95_initialize();auto baseline=net_save();
 for(unsigned raw:{0u,1u,2u,255u}){
  for(unsigned consumer=0;consumer<4;++consumer){
   net_restore(baseline);auto* u=find89(UnitTypes::Terran_Marine,0);auto* target=find89(UnitTypes::Terran_Marine,1);check96(u&&target,"Missing transfer target units");
   c.st.alliances[0][1]=c.st.alliances[1][0]=0;c.st.alliances[0][0]=c.st.alliances[1][1]=1;
   set_order_byte101(0x664b00u,Orders::AttackUnit,raw);if(consumer==2)c.hide_unit(u);u->order_type=c.get_order_type(Orders::AttackUnit);u->order_target.unit=target;
   if(consumer==0)c.set_unit_owner(u,1,false);
   else if(consumer<3)c.set_unit_owner(target,0,false);
   else{auto alliances=c.st.alliances[0];alliances[1]=1;c.action_set_alliances(0,alliances);}
   check96((u->order_target.unit==nullptr)==(raw!=0),"Transfer/alliance consumer ignored raw targeting override");
  }
  net_restore(baseline);auto* u=find89(UnitTypes::Terran_Marine,0);u->order_type=c.get_order_type(Orders::Move);set_order_byte101(0x664b00u,Orders::Move,raw);
  {auto context=c.make_thingy_setter(c.iscript_unit,u);check96(c.spell_order_valid(u)==(raw==0),"Spell validity did not consume raw targeting byte");}
  net_restore(baseline);u=find89(UnitTypes::Terran_Marine,0);u->order_type=c.get_order_type(Orders::AttackUnit);set_order_byte101(0x665700u,Orders::Move,raw);c.issue_order(u,true,c.get_order_type(Orders::Move),{xy(768,256),nullptr});
  check96((!u->order_queue.empty())==(raw!=0),"Queue eligibility normalized or ignored raw byte");check96(u->order_type->id==(raw?Orders::AttackUnit:Orders::Move),"Queue policy selected wrong immediate order");
  net_restore(baseline);auto* caster=find89(UnitTypes::Terran_Ghost,0);auto* victim=find89(UnitTypes::Terran_Goliath,1);check96(caster&&victim,"Missing AI spell units");
  c.st.alliances[0][1]=0;c.st.tech_researched[0][TechTypes::Lockdown]=true;caster->energy=fp8::integer(200);c.set_sprite_visibility(victim->sprite,255);set_order_byte101(0x664b00u,Orders::CastLockdown,raw);
  const auto* o=c.get_order_type(Orders::CastLockdown);check96(o->weapon!=WeaponTypes::None,"Lockdown has no target weapon");check96(c.weapon_can_target_unit(c.get_weapon_type(o->weapon),victim,caster)&&!c.unit_tech_target_valid(caster,c.get_tech_type(o->tech_type),victim),"AI weapon and technology branches are not distinct");
  check96(c.ai_spell_ready(caster,Orders::CastLockdown)&&c.ai_spell_enemy(caster,victim),"AI spell setup not eligible");check96(c.ai_unit_spell(caster,Orders::CastLockdown)==(raw!=0),"AI spell consumer ignored map-local targeting override");
 }
}
static void gameplay_orders101(const std::string& map,unsigned profile,bool network){
 open_orders101(map,profile,network);std::vector<uint64_t> hashes;std::vector<uint8_t> saved,at_save;const auto start=find89(UnitTypes::Terran_Marine,0)->position;
 for(int frame=0;frame<240;++frame){
  if(frame==8){auto* u=find89(UnitTypes::Terran_Marine,0);uint32_t id=g_ui->get_unit_id(u).raw_value;g_ui->cmds.select(&id,1);g_ui->cmds.order(Orders::Move,xy(768,256),0,false);g_ui->cmds.order(Orders::Move,xy(768,768),0,true);}
  advance_orders101();hashes.push_back(sync89());if(frame==9)check96(!find89(UnitTypes::Terran_Marine,0)->order_queue.empty(),"Authored raw2 queue flag did not retain queued movement");if(frame==63){saved=network?net_save():save_game();at_save=world_bytes89();}
 }
 auto& c=*g_campaign;check96(c.game_st.order_weapon_targeting101[182]==2&&c.game_st.order_can_be_queued101[145]==2,"Authored Universe-style ADD did not preserve raw2");check96(c.st.current_minerals[0]>=7&&find89(UnitTypes::Terran_Marine,0)->position!=start,"Authored resource gate or movement did not execute");
 const auto final=world_bytes89(),replay=native_replay::save();if(network)net_restore(saved);else restore_game(saved);compare_world89(at_save,"Orders save restore differs");
 while(g_ui->st.current_frame<240){int frame=g_ui->st.current_frame;advance_orders101();check96(sync89()==hashes[frame],"Orders continuation checksum differs");}compare_world89(final,"Orders final restored world differs");
 for(int viewer:{-1,0,1}){if(!network&&viewer==1)continue;open_orders101(map,profile,network);native_replay::open(replay.data(),replay.size());native_replay::set_view(viewer);for(int frame=0;frame<240;++frame){advance_orders101();check96(sync89()==hashes[frame],"Orders replay/viewpoint differs");}}
}
int main(int argc,char** argv){try{
 std::cout<<std::unitbuf;check96(argc==3,"Usage native-eud-orders101 CORE FIXTURES");core89(argv[1]);const auto map=std::string(argv[2])+"/orders101-eud.scx";
 fields_orders101(map);consumers_orders101(map);for(unsigned profile:{1u,2u})for(bool network:{false,true})gameplay_orders101(map,profile,network);
 open_orders101(std::string(argv[2])+"/orders101-ordinary.scx",1,false,false);auto& c=*g_campaign;for(const auto& order:c.global_st.order_types.vec){check96(c.order_uses_weapon_targeting101(&order)==(order.targets_enemies!=0),"Ordinary targeting changed");check96(c.order_can_be_queued101(&order)==(order.can_be_queued!=0),"Ordinary queue eligibility changed");}for(int i=0;i<24;++i)advance_orders101();
 close_game();std::cout<<"RESULT {\"checks\":"<<checks96<<",\"rawColumns\":2,\"entriesPerColumn\":189,\"nativeConsumers\":7,\"nonBooleanBytes\":true,\"perMapIsolation\":true,\"saveContinuationFrames\":704,\"replayFrames\":2400,\"sessionModes\":4}\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL after "<<checks96<<" checks: "<<e.what()<<'\n';return 1;}}
