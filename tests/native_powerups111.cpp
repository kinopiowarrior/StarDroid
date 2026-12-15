// Current111 acceptance retains the original105 CTF assertions below.
#define main ctf105_retained_integration_main
#include "native_ums_integration89.cpp"
#undef main
static_assert(native_replay::ENGINE==111,"Powerup evidence requires ENGINE111");
static unsigned checks105=0,replayFrames105=0,saveFrames105=0;
static void need105(bool b,const char* why){++checks105;need89(b,why);}
static void load105(const std::string& file,int viewer=0,unsigned timing=1){
 close_game();open_archive(3,file);int races[8]={1,1,1,1,1,1,1,1},controllers[8]={1,1,0,0,0,0,0,0};
 configured_init(640,480,viewer,races,controllers,0,true,false,true,nullptr,false,false,true,nullptr,nullptr,0,timing,24);
}
static void turn105(const std::array<std::vector<uint8_t>,8>& cmds={},std::vector<uint64_t>* hashes=nullptr){
 net_apply_all(cmds);for(unsigned i=0;i<4;++i){net_step();if(hashes)hashes->push_back(sync89());}
}
static void run105(unsigned n){need105(n%4==0,"Test frame boundary");while(n){turn105();n-=4;}}
static std::vector<uint8_t> move105(unit_t* u,xy to){a_vector<uint8_t> out;bw_cmd c(out);uint32_t id=g_ui->get_unit_id(u).raw_value;c.select(&id,1);c.order(Orders::Move,to,0,false);return {out.begin(),out.end()};}
static void sendmove105(unit_t* u,xy to){std::array<std::vector<uint8_t>,8> cmd;cmd[u->owner]=move105(u,to);turn105(cmd);}
static std::vector<uint8_t> schema_snapshot105(unsigned version){
 auto& c=*g_campaign;std::vector<uint8_t> bytes;native_save::Codec codec(false,bytes,c.st);codec.version=version;native_save::header(codec,*g_ui,g_campaign);native_save::HostState host;codec.io(host);codec.world();codec.presentation(*g_ui,g_campaign);auto sum=native_save::hash(bytes);codec.io(sum);return bytes;
}
static void legacy105(const std::string& file){
 load105(file);auto& c=*g_campaign;auto* beacon=find89(UnitTypes::Special_Terran_Flag_Beacon,0);c.set_unit_order(beacon,c.get_order_type(Orders::Nothing));
 auto* worker=find89(UnitTypes::Terran_SCV,0);auto* item=c.create_initial_unit(c.get_unit_type(UnitTypes::Powerup_Psi_Emitter),worker->sprite->position,0);need105(item,"Cannot create legacy campaign item");item->main_order_timer=0;c.order_campaign_powerup(item);need105(worker->worker.powerup==item&&c.us_hidden(item),"Legacy campaign carry setup failed");
 auto old=schema_snapshot105(17);net_restore(old);beacon=find89(UnitTypes::Special_Terran_Flag_Beacon,0);worker=find89(UnitTypes::Terran_SCV,0);item=find89(UnitTypes::Powerup_Psi_Emitter,0);
 need105(!beacon->ctf_placed105&&!beacon->ctf_carrier105&&beacon->order_type->id==Orders::Nothing,"Schema17 inert beacon was silently converted into new CTF progress");
 need105(worker->worker.powerup==item&&item->order_target.unit==worker&&c.us_hidden(item)&&!item->ctf_carrier105,"Schema17 ordinary campaign carry relationship was lost");
 c.kill_unit(worker);need105(!c.us_hidden(item),"Schema17 campaign carrier death no longer drops ordinary item");
 std::cout<<"PASS synthetic schema17 inert beacon and ordinary campaign carried-item compatibility\n";
}
static void callback105(const std::string& file){
 load105(file);auto& c=*g_campaign;c.eud95_initialize();auto* beacon=find89(UnitTypes::Special_Terran_Flag_Beacon,0);need105(beacon,"CTF callback beacon missing");
 c.clear_pending();c.menu=0;c.current_selection_clear();c.current_selection_add(beacon);c.on_selection(false);c.outgoing.clear();
 const uint32_t at=c.eud95_button_identity95(unsigned(beacon->unit_type->id));
 c.eud95_write(c.eud95_buttons_base+unsigned(beacon->unit_type->id)*12,1);
 c.eud95_write(at,1);c.eud95_write(at+4,0x4282d0);c.eud95_write(at+8,0x423e90);c.eud95_write(at+12,0);c.eud95_write(at+16,0);
 c.card.clear();need105(c.custom_card95(beacon)&&c.card.size()==1&&c.card[0].act==play_ui::C_BUILD,"PlaceCOP callback did not produce a usable native build card");
 c.st.current_minerals[0]=0;c.st.current_gas[0]=0;
 c.run_command(0,0);need105(c.pending_build==beacon->unit_type&&c.pending_build_order96==int(Orders::CTFCOP2),"PlaceCOP did not use selected beacon type and order155 at zero resources; authored argument must be ignored");
 for(auto& tile:c.st.tiles){tile.visible=0;tile.explored=0;}c.screen_pos={0,0};
 const xy original=beacon->sprite->position;need105(c.placement_valid(368,240),"COP target cursor is not placeable");c.place_pending(368,240);
 need105(!c.pending_build&&!c.outgoing.empty(),"COP cursor did not issue placement command at zero resources");
 std::array<std::vector<uint8_t>,8> batch;batch[0].assign(c.outgoing.begin(),c.outgoing.end());c.outgoing.clear();turn105(batch);
 need105(beacon->ctf_placed105&&beacon->sprite->position!=original&&c.st.current_minerals[0]==0&&c.st.current_gas[0]==0,"COP cursor command failed to relocate existing beacon for free");
 std::cout<<"PASS authored PlaceCOP callback reaches native placement cursor with selected beacon type\n";
}
static void start105(){
 auto* beacon=find89(UnitTypes::Special_Terran_Flag_Beacon,0);
 need105(beacon,"Fixture flag beacon missing");
 std::cout<<"INITIAL order="<<int(beacon->order_type->id)<<" normal="<<int(beacon->unit_type->human_ai_idle->id)<<"\n";
 need105(beacon->order_type->id==Orders::CTFCOPInit,"Flag beacon did not retain CTFCOPInit");
 run105(596);need105(count89(UnitTypes::Powerup_Flag,0)==0,"Flag appeared at the obsolete frame600 deadline");run105(9000);need105(count89(UnitTypes::Powerup_Flag,0)==0,"Flag appeared before 600 game seconds");run105(28);
 need105(count89(UnitTypes::Powerup_Flag,0)==1&&count89(UnitTypes::Powerup_Flag,1)==1,"Flag initialization missing or repeated");
 need105(beacon->ctf_placed105&&beacon->order_type->id==Orders::CTFCOPStarted,"Beacon start/button state missing");
 need105(g_ui->eud95_native_buttonset95(beacon)==228,"Started flag beacon card remains reusable");
}
static void basic105(const std::string& file){
 load105(file);auto* b=find89(UnitTypes::Special_Terran_Flag_Beacon,0);need105(b,"No beacon");
 const xy old=b->sprite->position;
 g_campaign->set_unit_order(b,g_campaign->get_order_type(Orders::CTFCOP2),xy(-100,-100));g_campaign->order_CTFCOPPlace105(b);
 need105(b->sprite->position==old&&!b->ctf_placed105&&b->order_type->id==Orders::CTFCOPInit,"Rejected beacon placement consumed one-shot state");
 // Reveal candidate area, then use the real build packet and ordinary validator.
 for(auto& t:g_campaign->st.tiles){t.visible=0;t.explored=0;}
 a_vector<uint8_t> out;bw_cmd commands(out);uint32_t id=g_campaign->get_unit_id(b).raw_value;commands.select(&id,1);commands.build(Orders::CTFCOP2,b->unit_type->id,10,6);
 std::array<std::vector<uint8_t>,8> packets;packets[0].assign(out.begin(),out.end());turn105(packets);
 need105(b->ctf_placed105,"Build packet did not place flag beacon");
 need105(b->sprite->position!=old,"Beacon placement did not move actual unit");
 const xy placed=b->sprite->position;
 need105(!g_campaign->unit_build_order_valid(b,g_campaign->get_order_type(Orders::CTFCOP2),b->unit_type,0),"One-shot placement remained commandable");
 g_campaign->set_unit_owner(b,1,false);need105(b->ctf_placed105,"Beacon ownership transfer reset consumed placement control");g_campaign->set_unit_owner(b,0,false);
 auto saved=net_save();b->ctf_placed105=false;net_restore(saved);b=find89(UnitTypes::Special_Terran_Flag_Beacon,0);need105(b->ctf_placed105&&b->sprite->position==placed,"Placement save state lost");
 load105(file);start105();auto* flag=find89(UnitTypes::Powerup_Flag,0);auto* own=find89(UnitTypes::Terran_SCV,0);
 g_campaign->move_unit(own,flag->sprite->position);g_campaign->order_flag105(flag,false);need105(!own->worker.powerup,"Owner picked up own flag");
 auto* enemy=find89(UnitTypes::Terran_SCV,1);g_campaign->move_unit(enemy,flag->sprite->position);g_campaign->order_flag105(flag,false);
 need105(enemy->worker.powerup==flag&&flag->ctf_carrier105==enemy&&g_campaign->us_hidden(flag)&&flag->order_type->id==Orders::Nothing,"Enemy flag pickup/carrier state incorrect");
 need105(g_campaign->visible_to_everyone(enemy),"Flag carrier does not reveal to everyone");
 uint32_t projected=0;need105(g_campaign->eud95_read_unit_dword(g_campaign->eud95_unit_pointer(flag)+0xd4,projected)&&projected==g_campaign->eud95_unit_pointer(enemy),"Classic Flag carrier pointer absent");
 saved=net_save();g_campaign->kill_unit(enemy);need105(!flag->ctf_carrier105&&!g_campaign->us_hidden(flag)&&flag->order_type->id==Orders::UnusedPowerup,"Carrier death did not drop flag");
 run105(3100);need105(flag->sprite->position==flag->building.powerup.origin&&flag->order_type->id==Orders::PowerupIdle,"Dropped flag did not return after native countdown");
 auto final=world_bytes89();net_restore(saved);enemy=find89(UnitTypes::Terran_SCV,1);g_campaign->kill_unit(enemy);run105(3100);saveFrames105+=3100;compare_world89(final,"Carried-flag saved continuation differs");
 load105(file);start105();flag=find89(UnitTypes::Powerup_Flag,1);own=find89(UnitTypes::Terran_SCV,0);g_campaign->move_unit(own,flag->sprite->position);g_campaign->order_flag105(flag,false);
 g_campaign->set_unit_owner(own,1,false);need105(!own->worker.powerup&&!flag->ctf_carrier105,"Give to flag owner kept carried flag");
 std::cout<<"PASS real beacon placement, one-shot buttons, 600-game-second creation, owner restriction, carrier link, drop/return and saved continuation\n";
}
static void edges105(const std::string& file){
 load105(file);start105();auto& c=*g_campaign;
 auto* flag=find89(UnitTypes::Powerup_Flag,1);auto* worker=find89(UnitTypes::Terran_SCV,0);
 c.move_unit(worker,flag->sprite->position);c.u_set_status_flag(worker,unit_t::status_flag_hallucination);c.order_flag105(flag,false);
 need105(!worker->worker.powerup,"Hallucinated worker took flag");c.u_unset_status_flag(worker,unit_t::status_flag_hallucination);
 c.u_set_status_flag(worker,unit_t::status_flag_burrowed);c.order_flag105(flag,false);need105(!worker->worker.powerup,"Burrowed worker took flag");c.u_unset_status_flag(worker,unit_t::status_flag_burrowed);
 worker->carrying_flags=2;worker->worker.resources_carried=8;c.order_flag105(flag,false);
 need105(worker->carrying_flags==4&&worker->worker.powerup==flag,"Powerup did not replace mineral carry presentation");
 auto* art=c.find_image(worker->sprite,ImageTypes::IMAGEID_Flag,ImageTypes::IMAGEID_Flag);need105(art&&art->modifier==14&&art->modifier_data1==flag->owner,"Carried flag overlay lost original flag color");
 c.set_unit_owner(flag,2,false);need105(flag->ctf_carrier105==worker&&worker->worker.powerup==flag&&c.us_hidden(flag),"Flag ownership transfer destroyed carrier relationship");c.set_unit_owner(flag,1,false);
 auto* freeSlot=c.st.units_container.top();need105(freeSlot,"No free unit for reuse regression");freeSlot->ctf_placed105=true;freeSlot->ctf_carrier105=worker;
 auto* reused=c.create_initial_unit(c.get_unit_type(UnitTypes::Terran_Marine),xy(1536,1536),0);need105(reused==freeSlot&&!reused->ctf_placed105&&!reused->ctf_carrier105,"Reused pool slot retained previous CTF fields");
 auto good=net_save();const auto plain=sync89();flag->ctf_carrier105=nullptr;need105(sync89()!=plain,"Carrier link omitted from shared checksum");
 bool reverseRejected=false;try{net_save();}catch(const std::exception&){reverseRejected=true;}need105(reverseRejected,"Save accepted one-sided worker to flag relationship");auto reverseBad=schema_snapshot105(18);flag->ctf_carrier105=worker;auto reverseBefore=world_bytes89();reverseRejected=false;try{net_restore(reverseBad);}catch(const std::exception&){reverseRejected=true;}need105(reverseRejected,"Restore accepted one-sided worker to flag relationship");compare_world89(reverseBefore,"Rejected reverse flag save changed live world");
 auto* wrong=find89(UnitTypes::Terran_SCV,1);flag->ctf_carrier105=wrong;
 bool rejected=false;try{net_save();}catch(const std::exception&){rejected=true;}need105(rejected,"Save accepted inconsistent flag/carrier relationship");
 std::vector<uint8_t> bad;native_save::Codec codec(false,bad,c.st);native_save::header(codec,*g_ui,g_campaign);native_save::HostState host;codec.io(host);codec.world();codec.presentation(*g_ui,g_campaign);auto sum=native_save::hash(bad);codec.io(sum);
 flag->ctf_carrier105=worker;auto before=world_bytes89();rejected=false;try{net_restore(bad);}catch(const std::exception&){rejected=true;}need105(rejected,"Restore accepted inconsistent flag/carrier relationship");compare_world89(before,"Rejected flag save changed live world");
 c.move_unit(worker,xy(1024,768));c.drop_carried_items(worker);need105(flag->order_type->id==Orders::UnusedPowerup,"Flag drop did not select timer order");
 c.move_unit(worker,xy(1536,768));flag->order_state=0;c.order_flag105(flag,true);need105(flag->remaining_build_time==337,"Flag return deadline is not337order ticks");
 for(unsigned i=0;i<337;++i)c.order_flag105(flag,true);need105(flag->order_type->id==Orders::UnusedPowerup&&flag->remaining_build_time==0,"Flag returned before zero-count order");
 c.order_flag105(flag,true);need105(flag->order_type->id==Orders::PowerupIdle&&flag->sprite->position==flag->building.powerup.origin,"Flag did not return to saved origin");
 // Ordinary completed Protoss/Zerg flag beacons use the same authored orders.
 for(auto type:{UnitTypes::Special_Zerg_Flag_Beacon,UnitTypes::Special_Protoss_Flag_Beacon}){
  auto* beacon=c.create_initial_unit(c.get_unit_type(type),xy(type==UnitTypes::Special_Zerg_Flag_Beacon?1280:1536,1280),0);need105(beacon,"Cannot create other-race flag beacon");
  const int old=count89(UnitTypes::Powerup_Flag,0);c.order_CTFCOPInit105(beacon);need105(count89(UnitTypes::Powerup_Flag,0)==old+1&&beacon->order_type->id==Orders::CTFCOPStarted,"Other race flag beacon did not spawn real flag");
 }
 net_restore(good);flag=find89(UnitTypes::Powerup_Flag,1);worker=find89(UnitTypes::Terran_SCV,0);need105(flag->ctf_carrier105==worker&&worker->worker.powerup==flag,"Carry snapshot restored stale pointers");
 c.kill_unit(flag);need105(!worker->worker.powerup&&!worker->carrying_flags&&!flag->ctf_carrier105,"Removing carried flag left carrier references");
 std::cout<<"PASS all races, flag color, carry eligibility, exact337order boundary, canonical hash and atomic malformed-save rejection\n";
}
static std::vector<uint64_t> replay105(const std::string& file,int viewer,unsigned timing){
 load105(file,viewer,timing);std::vector<uint64_t> hashes;std::vector<uint8_t> saved;unsigned savedFrame=0;bool seenCarry=false,seenCapture=false;
 for(unsigned frame=0;frame<11000;frame+=4){std::array<std::vector<uint8_t>,8> cmd;
  auto* worker=find89(UnitTypes::Terran_SCV,0);
  if(frame==9624)cmd[0]=move105(worker,xy(768,256));
  if(frame>=9624&&worker->worker.powerup&&!seenCarry){seenCarry=true;cmd[0]=move105(worker,xy(256,256));saved=net_save();savedFrame=frame;}
  turn105(cmd,&hashes);
  if(seenCarry&&!worker->worker.powerup&&count89(UnitTypes::Powerup_Flag,1)==0)seenCapture=true;
 }
 need105(seenCarry&&seenCapture,"Real moving worker never completed flag pickup/capture");
 need105(count89(UnitTypes::Powerup_Flag,0)==1&&count89(UnitTypes::Powerup_Flag,1)==0,"Capture removed wrong flag or respawned a captured flag");
 need105(g_campaign->scores[0][7]==1,"Authored UMS score did not observe real flag capture");
 auto final=world_bytes89();auto replay=native_replay::save();
 net_restore(saved);auto* worker=find89(UnitTypes::Terran_SCV,0);std::array<std::vector<uint8_t>,8> back;back[0]=move105(worker,xy(256,256));turn105(back);saveFrames105+=4;for(unsigned frame=savedFrame+4;frame<11000;frame+=4){turn105();saveFrames105+=4;}compare_world89(final,"Capture continuation changed across save/restore");
 native_replay::open(replay.data(),replay.size());for(unsigned frame=0;frame<11000;++frame){native_step();need105(sync89()==hashes[frame],"CTF replay frame hash differs");++replayFrames105;}compare_world89(final,"CTF replay final world differs");
 std::cout<<"PASS ordinary movement pickup/capture,11000-frame replay, saved carry continuation viewer="<<viewer<<" timing="<<timing<<"\n";return hashes;
}
static int retained_ctf111(int argc,char**argv){try{std::cout.setf(std::ios::unitbuf);need105(argc==3,"Usage: native-ctf105 DATA FIXTURES");std::string dir=argv[2];legacy105(dir+"/ctf105-eud.scx");callback105(dir+"/ctf105-eud.scx");
 for(const auto* kind:{"ums","eud"}){std::string map=dir+"/ctf105-"+kind+".scx";basic105(map);edges105(map);for(unsigned timing:{1u,2u}){auto a=replay105(map,0,timing),b=replay105(map,1,timing);need105(a==b,"CTF local viewpoint changed shared state");}}
 std::cout<<"RESULT {\"engineVersion\":111,\"checks\":"<<checks105<<",\"saveFrames\":"<<saveFrames105<<",\"replayFrames\":"<<replayFrames105<<",\"passed\":true}\n";return 0;
}catch(const std::exception& ex){std::cerr<<"FAIL: "<<ex.what()<<'\n';return 1;}}

static std::vector<uint64_t> powerup_route111(const std::string& file,int kind,int viewer,unsigned timing){
 load105(file,viewer,timing);auto& c=*g_campaign;auto* worker=find89(UnitTypes::Terran_SCV,0);
 auto type=UnitTypes(kind);auto* item=find89(type,0);need105(worker&&item,"Powerup fixture lacks worker/item");
 need105(c.campaign_carryable_powerup(item),"Map object kind is not admitted for ordinary pickup");
 std::vector<uint64_t> hashes;std::vector<uint8_t> saved;unsigned saveFrame=0;bool carried=false;
 for(unsigned frame=0;frame<720;frame+=4){
  std::array<std::vector<uint8_t>,8> cmd;
  if(frame==0)cmd[0]=move105(worker,xy(768,512));
  if(worker->worker.powerup&&!carried){
   carried=true;need105(worker->worker.powerup==item&&worker->carrying_flags==4&&c.us_hidden(item),"Ordinary movement picked the wrong cargo state");
   saved=net_save();saveFrame=frame;cmd[0]=move105(worker,xy(1100,768));
  }
  turn105(cmd,&hashes);
 }
 need105(carried&&worker->worker.powerup==item,"Worker did not pick up/retain authored map object");
 need105(c.st.current_minerals[0]==0&&c.st.current_gas[0]==0,"Cargo artwork incorrectly awarded resources");
 need105(item->sprite->position==worker->sprite->position,"Carried nonflag object did not follow its worker");
 render89();auto final=world_bytes89();auto replay=native_replay::save();auto carrying=net_save();
 net_restore(saved);worker=find89(UnitTypes::Terran_SCV,0);std::array<std::vector<uint8_t>,8> back;back[0]=move105(worker,xy(1100,768));
 turn105(back);saveFrames105+=4;for(unsigned frame=saveFrame+4;frame<720;frame+=4){turn105();saveFrames105+=4;}
 compare_world89(final,"Powerup saved continuation differs");
 net_restore(carrying);item=find89(type,0);worker=find89(UnitTypes::Terran_SCV,0);
 c.kill_unit(worker);need105(!c.us_hidden(item)&&!item->order_target.unit,"Carrier death did not release powerup");
 run105(32);auto dropped=world_bytes89();net_restore(carrying);worker=find89(UnitTypes::Terran_SCV,0);c.kill_unit(worker);run105(32);
 saveFrames105+=32;compare_world89(dropped,"Powerup death/drop continuation differs");
 native_replay::open(replay.data(),replay.size());for(unsigned frame=0;frame<720;++frame){native_step();need105(sync89()==hashes[frame],"Powerup replay differs");++replayFrames105;}
 compare_world89(final,"Powerup replay final world differs");
 std::cout<<"PASS common powerup ordinary movement/carry/drop/save/replay type="<<kind<<" viewer="<<viewer<<" timing="<<timing<<"\n";
 return hashes;
}
static void powerup_edges111(const std::string& file){
 load105(file);auto& c=*g_campaign;auto* worker=find89(UnitTypes::Terran_SCV,0);auto* item=find89(UnitTypes::Powerup_Mineral_Cluster_Type_1,0);
 need105(worker&&item,"Powerup edge fixture missing");
 c.move_unit(worker,item->sprite->position);
 auto pickup=[&](){item->main_order_timer=0;c.order_campaign_powerup(item);};
 c.u_set_status_flag(worker,unit_t::status_flag_hallucination);pickup();need105(!worker->worker.powerup,"Hallucination took map object");c.u_unset_status_flag(worker,unit_t::status_flag_hallucination);
 c.u_set_status_flag(worker,unit_t::status_flag_burrowed);pickup();need105(!worker->worker.powerup,"Burrowed worker took map object");c.u_unset_status_flag(worker,unit_t::status_flag_burrowed);
 c.u_unset_status_flag(worker,unit_t::status_flag_completed);pickup();need105(!worker->worker.powerup,"Incomplete worker took map object");c.u_set_status_flag(worker,unit_t::status_flag_completed);
 worker->carrying_flags=2;worker->worker.resources_carried=8;
 c.u_set_status_flag(worker,unit_t::status_flag_disabled);pickup();
 need105(worker->worker.powerup==item&&worker->carrying_flags==4,"Disabled resource-carrying worker did not replace resource carry with map object");
 c.u_unset_status_flag(worker,unit_t::status_flag_disabled);
 auto* second=c.create_initial_unit(c.get_unit_type(UnitTypes::Powerup_Terran_Gas_Tank_Type_2),worker->sprite->position,0);need105(second,"Cannot create second cargo");
 second->main_order_timer=0;c.order_campaign_powerup(second);need105(worker->worker.powerup==item&&!c.us_hidden(second),"Worker picked a second powerup");
 c.move_unit(second,xy(1500,1200));c.kill_unit(second);c.move_unit(worker,xy(1200,1200));c.drop_carried_items(worker);
 need105(!worker->worker.powerup&&!worker->carrying_flags&&!c.us_hidden(item),"Explicit drop retained cargo reference");
 const xy origin=item->building.powerup.origin;
 // Outside-map location is also invalid terrain and must fall back to origin.
 c.release_powerup(item,xy(-100,-100));need105(item->sprite->position==origin,"Invalid-terrain drop failed original-position fallback");
 const xy water(1200,1200);auto& groundTile=c.st.tiles[c.tile_index(water)];auto oldFlags=groundTile.flags;
 groundTile.flags&=~(tile_t::flag_walkable|tile_t::flag_partially_walkable|tile_t::flag_has_creep);
 need105(!c.unit_type_can_fit_at(item->unit_type,water),"Water-drop counterexample is walkable");
 c.release_powerup(item,water);need105(item->sprite->position==origin,"Water-drop displaced nearby instead of returning to origin");groundTile.flags=oldFlags;
 c.move_unit(worker,xy(256,512));auto* neutral=c.create_initial_unit(c.get_unit_type(UnitTypes::Terran_SCV),origin,8);need105(neutral,"Cannot create neutral worker");
 item->main_order_timer=0;c.order_campaign_powerup(item);need105(neutral->worker.powerup==item,"Nonplayable worker was excluded despite retail filter");
 c.kill_unit(neutral);c.move_unit(item,origin);c.move_unit(worker,xy(1536,512));
 // First match and nearest match deliberately differ. Capture the finder order
 // before running pickup; expected eligibility is independent of pickup helper.
 const xy farPosition=origin-xy(23+worker->unit_type->dimensions.to.x,0);
 auto* far=c.create_initial_unit(c.get_unit_type(UnitTypes::Terran_SCV),farPosition,0);
 auto* near=c.create_initial_unit(c.get_unit_type(UnitTypes::Terran_SCV),origin+xy(0,1),0);need105(far&&near,"Cannot create first-match contenders");
 c.move_unit(far,farPosition);c.move_unit(near,origin);
 unit_t* expected=nullptr;for(auto* u:c.find_units(rect{origin-xy(24,24),origin+xy(24,24)}))if(c.ut_worker(u)&&!c.unit_dying(u)&&!c.us_hidden(u)&&!u->worker.powerup){expected=u;break;}

 need105(expected==far&&c.units_distance(item,near)<c.units_distance(item,far),"First-match case does not distinguish nearest-worker selection");
 item->main_order_timer=0;c.order_campaign_powerup(item);need105(expected->worker.powerup==item,"Powerup did not honor first finder match");
 std::cout<<"PASS common powerup exclusions, resource replacement, neutral worker, multiple cargo, invalid-terrain fallback and first match\n";
}
static void powerup_cadence111(const std::string& file){
 load105(file);auto& c=*g_campaign;auto* worker=find89(UnitTypes::Terran_SCV,0);auto* item=find89(UnitTypes::Powerup_Mineral_Cluster_Type_1,0);
 need105(worker&&item,"Powerup cadence fixture missing");c.move_unit(worker,item->sprite->position);
 item->order_process_timer=3;item->main_order_timer=99;
 for(int i=0;i<3;++i){c.execute_main_order(item);need105(!worker->worker.powerup,"Cargo pickup bypassed ordinary order cadence");}
 c.execute_main_order(item);need105(worker->worker.powerup==item,"Cargo pickup incorrectly waited for unrelated main-order timer");
 c.drop_carried_items(worker);need105(!worker->worker.powerup,"Cadence drop did not clear cargo");
 item->order_process_timer=0;c.execute_main_order(item);need105(worker->worker.powerup==item,"Dropped cargo retained an invented pickup cooldown");
 std::cout<<"PASS common powerup ordinary order cadence and immediate eligibility after drop\n";
}
static void ctf_clock111(const std::string& file){
 close_game();open_archive(3,file);int races[8]={1,1,1,1,1,1,1,1},controllers[8]={1,0,0,0,0,0,0,0};
 configured_init(640,480,0,races,controllers,0,true,false,false,nullptr,false,false,true);
 auto& c=*g_campaign;auto* beacon=find89(UnitTypes::Special_Terran_Flag_Beacon,0);need105(beacon,"Clock fixture beacon missing");
 for(int i=0;i<8000;++i)native_step();need105(c.scenario_elapsed_seconds()==500&&count89(UnitTypes::Powerup_Flag,0)==0,"CTF deadline used raw frame count");
 need105(c.unit_build_order_valid(beacon,c.get_order_type(Orders::CTFCOP2),beacon->unit_type,0),"Beacon placement expired before600 game seconds");
 c.card.clear();c.card_for_unit(beacon,beacon->unit_type->id);need105(c.card.size()==1,"Beacon placement button expired early");
 trigger::action pause{};pause.type=5;c.on_scenario_action(0,pause);need105(c.units_paused,"Pause Game action did not pause clock test");
 for(int i=0;i<1600;++i)native_step();need105(c.scenario_elapsed_seconds()==500&&count89(UnitTypes::Powerup_Flag,0)==0,"Paused game advanced CTF deadline");
 auto paused=save_game();pause.type=6;c.on_scenario_action(0,pause);
 for(int i=0;i<1596;++i)native_step();need105(c.scenario_elapsed_seconds()==599&&count89(UnitTypes::Powerup_Flag,0)==0,"CTF flag spawned before600 active seconds");
 for(int i=0;i<32;++i)native_step();need105(count89(UnitTypes::Powerup_Flag,0)==1,"CTF flag did not spawn at600 active seconds");
 auto finished=world_bytes89();restore_game(paused);pause.type=6;c.on_scenario_action(0,pause);for(int i=0;i<1628;++i)native_step();saveFrames105+=1628;
 compare_world89(finished,"Paused CTF deadline changed across save/restore");
 std::cout<<"PASS CTF600-game-second deadline, still-available placement, Pause Game, unpause and saved continuation\n";
}
int main(int argc,char**argv){try{
 std::cout.setf(std::ios::unitbuf);need105(argc==3,"Usage: native-powerups111 DATA FIXTURES");
 core89(argv[1]);std::string dir=argv[2];powerup_edges111(dir+"/powerup111-220.scx");powerup_cadence111(dir+"/powerup111-220.scx");
 ctf_clock111(dir+"/ctf105-ums.scx");
 for(int kind:{128,129,216,217,218,219,220,221,222,223,224,225,226,227})for(unsigned timing:{1u,2u}){
  auto file=dir+"/powerup111-"+std::to_string(kind)+".scx";
  auto a=powerup_route111(file,kind,0,timing),b=powerup_route111(file,kind,1,timing);need105(a==b,"Powerup local viewpoint changed shared simulation");
 }
 if(retained_ctf111(argc,argv))return 1;
 std::cout<<"RESULT {\"engineVersion\":111,\"checks\":"<<checks105<<",\"saveFrames\":"<<saveFrames105<<",\"replayFrames\":"<<replayFrames105<<",\"powerupTypes\":14,\"passed\":true}\n";return 0;
}catch(const std::exception& ex){std::cerr<<"FAIL: "<<ex.what()<<'\n';return 1;}}
