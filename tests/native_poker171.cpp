// Strict acceptance of caller-owned, unchanged Poker Defense7.1.4 and7.1.7.
// A bounded pass is not a full-map or arbitrary-EUD compatibility claim.
#define main retained_ums171_main
#include "native_ums_integration89.cpp"
#undef main
#include <algorithm>

static std::string text169(){
 std::string out;const auto& bytes=g_ui->st.eud95.text_bytes96[0];
 for(unsigned r=0;r<13;++r){const auto*p=bytes.data()+r*218;for(unsigned i=0;i<218&&p[i];++i)if(p[i]>=32)out+=char(p[i]);out+='\n';}return out;
}
static unsigned cards169(){unsigned n=0;auto&c=*g_campaign;for(auto*u:ptr(c.st.player_units[0]))if(!c.unit_dying(u)&&u->unit_type->id==UnitTypes::Protoss_Dark_Templar&&(u->position.y==1488||u->position.y==1520)&&u->position.x>=1504&&u->position.x<=1888)++n;return n;}
static void init169(const char* path,unsigned options){
 close_game();open_archive(3,path);auto chk=read_asset(3,"staredit/scenario.chk");auto own=owner_bytes89(chk,"OWNR"),side=owner_bytes89(chk,"SIDE");int races[8]{},controllers[8]{};
 for(int p=0;p<8;++p){races[p]=side[p]<3?side[p]:1;controllers[p]=(own[p]==6||own[p]==2)?(p==0?1:0):(own[p]==5||own[p]==1?2:0);}
 configured_init(640,480,0,races,controllers,2,true,false,false,nullptr,false,false,true,nullptr,nullptr,0,2,24,options);
 need89(g_campaign&&g_ui->game_st.eud_enabled95&&!g_campaign->melee_ai&&!(g_ui->st.eud95.options109&1u),"Poker requires strict UMS");
}
static void detail169(){
 auto&c=*g_campaign;
 std::cout<<"STATE frame="<<c.st.current_frame<<" units="<<all89()<<" P1cards="<<cards169()<<"\nTEXT "<<json89(text169())<<"\n";
 for(const auto& entry:c.eud95_read_shadow){
   std::cout<<"READONLY_SHADOW address="<<std::hex<<entry.first<<" original="<<entry.second.first<<" pending="<<entry.second.second<<std::dec;
   if(entry.first>=c.eud95_unit_base&&entry.first-c.eud95_unit_base<1700*c.eud95_unit_stride){const auto slot=(entry.first-c.eud95_unit_base)/c.eud95_unit_stride,off=(entry.first-c.eud95_unit_base)%c.eud95_unit_stride;auto*u=c.st.units_container.try_get(slot);std::cout<<" slot="<<slot<<" offset="<<off;if(u)std::cout<<" type="<<unsigned(u->unit_type->id)<<" owner="<<u->owner<<" xy="<<u->position.x<<","<<u->position.y;}
   std::cout<<"\n";
 }
}
static unit_t* control169(){for(auto*u:ptr(g_ui->st.player_units[0]))if(!g_ui->unit_dead(u)&&unsigned(u->unit_type->id)==77)return u;return nullptr;}
static xy move169(){
 auto&c=*g_campaign;auto*u=control169();need89(u&&u->eud_buttonset169==37,"Map did not install per-unit Zergling control card");
 c.clear_pending();c.menu=0;c.current_selection_clear();c.current_selection_add(u);c.on_selection(false);
 c.card.clear();need89(c.custom_card95(u),"Map control card did not reach renderer");
 int move=-1;for(size_t i=0;i<c.card.size();++i){const auto& b=c.card[i];std::cout<<"CONTROL_BUTTON index="<<i<<" action="<<b.act<<" enabled="<<b.enabled<<"\n";if(b.act==play_ui::C_MOVE&&b.enabled)move=int(i);}
 need89(move>=0,"Map control card has no enabled Move command");const xy start=u->position;
 need89(c.run_command(move,0)&&c.targeting,"Map Move card did not enter targeting");c.issue_target(start+xy(64,0));need89(!c.outgoing.empty(),"Map Move card emitted no native packet");
 return start;
}
static unit_t* findcard171(){for(auto*u:ptr(g_ui->st.player_units[0]))if(!g_ui->unit_dying(u)&&unsigned(u->unit_type->id)==61&&u->position.x==1504&&(u->position.y==1488||u->position.y==1520))return u;return nullptr;}
static unit_t* selector171(){for(auto*u:ptr(g_ui->st.player_units[0]))if(!g_ui->unit_dying(u)&&unsigned(u->unit_type->id)==130&&u->position.x==1968&&u->position.y>=1400&&u->position.y<=1600)return u;return nullptr;}
static void button171(unit_t*u,play_ui::cmd_act action,xy target=xy()){
 auto&c=*g_campaign;need89(u,"Missing poker command unit");c.clear_pending();c.menu=0;c.current_selection_clear();c.current_selection_add(u);c.on_selection(false);c.card.clear();need89(c.custom_card95(u),"No authored poker card");int pick=-1;for(size_t i=0;i<c.card.size();++i)if(c.card[i].act==action&&c.card[i].enabled){pick=int(i);break;}
 need89(pick>=0,"No enabled authored poker command");std::cout<<"POKER_COMMAND frame="<<c.st.current_frame<<" type="<<unsigned(u->unit_type->id)<<" position="<<u->position.x<<","<<u->position.y<<" action="<<action<<" target="<<target.x<<","<<target.y<<"\n";
 need89(c.run_command(pick,0),"Authored poker command rejected");if(c.targeting)c.issue_target(target);need89(!c.outgoing.empty(),"Poker command emitted no packet");
}
static unsigned defenders171(){unsigned n=0;auto& c=*g_campaign;for(auto* u:ptr(c.st.player_units[0]))if(!c.unit_dying(u)&&!c.ut_building(u)&&u->position.x<1400&&u->position.y<1300)++n;return n;}
static void hand171(int limit,unsigned required_hands){
 unsigned redraws=0,accepted=0,defenders_before=0;int phase=0,command_frame=0;bool poker=false,round1=false,round2=false,save_ok=false,replay_ok=false,moved=false;xy move_start;
 std::vector<uint8_t> checkpoint,saved_world,comparison_world;std::map<int,uint64_t> hashes;
 for(int f=0;f<limit&&!g_ui->outcome;++f){native_step();const int frame=g_ui->st.current_frame;
  const auto text=text169();poker=poker||text.find("Poker:")!=std::string::npos;round1=round1||text.find("| Round: 1\n")!=std::string::npos;round2=round2||text.find("| Round: 2\n")!=std::string::npos;
  if(frame<=900&&(frame%20==0||frame==900))hashes[frame]=sync89();
  if(frame>=600&&phase==0&&cards169()==5&&selector171()){
   if(!redraws)defenders_before=defenders171();button171(findcard171(),play_ui::C_HOLD);command_frame=frame;phase=1;
  }else if(phase==1&&frame==command_frame+20){
   need89(cards169()==4,"Poker redraw did not consume exactly one swap control");++redraws;
   auto* selector=selector171();need89(selector,"Redraw lost hand selector");button171(selector,play_ui::C_MOVE,selector->position-xy(0,32));phase=2;
  }else if(phase==2&&frame==command_frame+80){
   need89(cards169()==0&&selector171()==nullptr&&text.find("Poker:")!=std::string::npos,"Poker acceptance did not evaluate and consume hand");++accepted;phase=0;
   if(accepted==1){need89(defenders171()>defenders_before,"Accepted first hand did not grant defenders");checkpoint=save_game();saved_world=world_bytes89();need89(frame==680,"First hand timing changed");}
  }
  if(frame==640)move_start=move169();
  if(frame==660){auto* unit=control169();moved=unit&&unit->position!=move_start;need89(moved,"Authored control-token Move did not apply");}
  if(frame==900)comparison_world=world_bytes89();
  if(frame%600==0)detail169();
 }
 const int frames=g_ui->st.current_frame,outcome=g_ui->outcome;const auto recovered=g_ui->st.eud95.recovered109;
 need89(moved&&redraws>=required_hands&&accepted>=required_hands&&poker&&(required_hands==1?round1:round2)&&!checkpoint.empty()&&!comparison_world.empty(),"Declared ordinary poker hand milestones were not reached");
 auto replay=native_replay::save();restore_game(checkpoint);compare_world89(saved_world,"Poker hand snapshot differs");
 while(g_ui->st.current_frame<900){native_step();auto it=hashes.find(g_ui->st.current_frame);if(it!=hashes.end())need89(sync89()==it->second,"Poker hand saved continuation diverged");}
 compare_world89(comparison_world,"Poker hand saved final world differs");save_ok=true;
 native_replay::open(replay.data(),replay.size());
 while(g_ui->st.current_frame<900){native_step();auto it=hashes.find(g_ui->st.current_frame);if(it!=hashes.end())need89(sync89()==it->second,"Poker redraw/accept replay diverged");}
 compare_world89(comparison_world,"Poker hand replay final world differs");replay_ok=true;
 need89(recovered==0&&!(g_ui->st.eud95.options109&1u),"Poker hand test recovered unsupported operations");
 std::cout<<"RESULT {\"validationPassed\":true,\"fullPlaythrough\":false,\"mode\":\"hand\",\"requiredAcceptedHands\":"<<required_hands<<",\"frames\":"<<frames<<",\"outcome\":"<<outcome<<",\"strict\":true,\"recoveredOperations\":"<<recovered<<",\"ordinaryCommandInput\":true,\"firstHandRewards\":true,\"redrawnCards\":"<<redraws<<",\"acceptedHands\":"<<accepted<<",\"round2\":"<<(round2?"true":"false")<<",\"saveContinuation\":"<<(save_ok?"true":"false")<<",\"replayContinuation\":"<<(replay_ok?"true":"false")<<"}\n";
}
static void counts171(){
 auto& c=*g_campaign;c.eud95_initialize();c.st.trigger_timer=1000000;
 const auto original_kills=c.kills;const auto original_deaths=c.deaths;const auto original_scores=c.score_killed;const auto original_unit_scores=c.score_kills;const auto original_building_scores=c.score_razings;const auto original_score_aliases=c.scores;
 const uint32_t base=0x581ea4u;
 const auto old_hash=sync89();c.st.eud_fields171=false;need89(sync89()!=old_hash,"Capability missing from network hash");
 for(unsigned p=0;p<12;++p){bool fail=false;try{(void)c.eud95_read(base+4*p);}catch(const std::runtime_error&){fail=true;}need89(fail,"Old ABI admitted kill-counter view");}
 c.st.eud_fields171=true;
 for(uint32_t table:{0x581e74u,0x581ea4u,0x581f04u,0x581fc4u,0x581ff4u,0x582054u})for(unsigned p=0;p<12;++p){
  const uint32_t address=table+4*p,old=c.eud95_read(address);
  c.st.eud_fields171=false;bool blocked=false;try{(void)c.eud95_read(address);}catch(const std::runtime_error&){blocked=true;}need89(blocked,"Old ABI admitted statistics view");c.st.eud_fields171=true;
  c.eud95_write(address,old^0xa5a5a5a5u);need89(c.eud95_read(address)==(old^0xa5a5a5a5u),"Statistics read shadow differs");
  c.eud95_write(address,old);need89(c.eud95_read_shadow.empty(),"Statistics shadow restoration failed");
 }
 // Each table uses distinct per-player values; score views include the
 // existing SetScore deltas and wrap as unsigned DWORDs.
 for(unsigned p=0;p<12;++p){
  c.deaths[p][230]=c.scenario_counter_bits(0x12340000u+p);c.deaths[p][231]=c.scenario_counter_bits(0x23450000u+p);
  if(p<8){c.kills[p][230]=c.scenario_counter_bits(0x34560000u+p);c.kills[p][231]=c.scenario_counter_bits(0x45670000u+p);}
  c.score_kills[p]=c.scenario_counter_bits(0xfffffff0u+p);c.scores[p][4]=0x30+p;
  c.score_razings[p]=c.scenario_counter_bits(0x76540000u+p);c.scores[p][5]=0x40+p;
  need89(c.eud95_read(0x581e74+4*p)==0x12340000u+p,"Unit losses player table differs");
  need89(c.eud95_read(0x581fc4+4*p)==0x23450000u+p,"Building losses player table differs");
  need89(c.eud95_read(0x581ea4+4*p)==(p<8?0x34560000u+p:0),"Unit kills player table differs");
  need89(c.eud95_read(0x581ff4+4*p)==(p<8?0x45670000u+p:0),"Building kills player table differs");
  need89(c.eud95_read(0x581f04+4*p)==uint32_t(0xfffffff0u+p+0x30+p),"Unit destruction score alias/wrap differs");
  need89(c.eud95_read(0x582054+4*p)==0x76540000u+p+0x40+p,"Building destruction score alias differs");
 }
 c.deaths=original_deaths;c.score_kills=original_unit_scores;c.score_razings=original_building_scores;c.scores=original_score_aliases;
 // Test all 12 slots and every byte without crossing table boundaries. These
 // are diagnostic counter fixtures, separate from original-map gameplay runs.
 for(unsigned p=0;p<8;++p)c.kills[p][230]=c.scenario_counter_bits(0x98765432u+0x01010101u*p);
 for(unsigned p=0;p<12;++p){
  const uint32_t value=p<8?0x98765432u+0x01010101u*p:0;
  need89(c.eud95_read(base+4*p)==value,"Player kill total differs");
  for(unsigned b=0;b<4;++b)need89(c.eud95_read_bytes(base+4*p+b,1)==uint8_t(value>>(8*b)),"Kill table byte order differs");
 }
 uint32_t ignored=0;need89(!c.eud95_readonly_dword(0x581e70u,ignored)&&!c.eud95_readonly_dword(0x582084u,ignored),"Kill view swallowed adjacent fields");
 const uint32_t old=c.eud95_read(base);const auto canonical=c.kills;
 for(uint32_t mask:{0x000000ffu,0x0000ff00u,0x00ff0000u,0xff000000u,0xffffffffu}){
  c.eud95_write(base,old^mask,mask);need89(c.eud95_read(base)==(old^mask),"Masked read shadow differs");
  need89(c.kills==canonical&&c.score_killed==original_scores,"Destructive read changed authoritative counts");
  bool blocked=false;try{(void)save_game();}catch(const std::runtime_error&){blocked=true;}need89(blocked,"Incomplete counter read admitted snapshot");
  c.eud95_write(base,old,mask);need89(c.eud95_read_shadow.empty()&&c.eud95_read(base)==old,"Counter restoration retained a shadow");
 }
 // A persistent edit must be rejected at the existing trigger-pass boundary;
 // do not turn an unsupported gameplay write into detached scratch memory.
 c.eud95_write(base,0);state_functions::execute_trigger_struct ets{};
 const auto head=c.st.eud95.heads[0];c.st.eud95.heads[0]=0;bool rejected=false;
 try{c.scenario_eud_triggers95(0,ets);}catch(const std::runtime_error& e){rejected=std::string(e.what()).find("persistent write to read-only data")!=std::string::npos;}
 need89(rejected&&c.kills==canonical,"Persistent kill-counter edit was accepted");
 c.st.eud95.heads[0]=head;c.eud95_write(base,old);c.eud95_finish_camera95(0);c.kills=original_kills;
 // Genuine native damage credit must become visible immediately; building
 // kills remain in their separate counter and do not inflate this table.
 auto spawn=[&](UnitTypes type,int owner){for(int y=128;y<3968;y+=128)for(int x=128;x<3968;x+=128){xy at(x,y);if(!c.unit_type_can_fit_at(c.get_unit_type(type),at))continue;bool occupied=false;for(auto*u:c.find_units({at-xy(96,96),at+xy(96,96)})){(void)u;occupied=true;break;}if(!occupied)if(auto*u=c.create_initial_unit(c.get_unit_type(type),at,owner))return u;}throw std::runtime_error("No counter test spawn position");};
 auto* source=spawn(UnitTypes::Terran_Marine,0);auto* target=spawn(UnitTypes::Terran_Marine,1);auto* building=spawn(UnitTypes::Terran_Supply_Depot,1);
 const auto before=c.eud95_read(base),before_loss=c.eud95_read(0x581e78),before_score=c.eud95_read(0x581f04);
 const unsigned unit_score=target->unit_type->destroy_score;
 c.unit_deal_damage(target,target->hp,source,0,false);need89(c.eud95_read(base)==before+1,"Live kill did not reach EUD view");
 need89(c.eud95_read(0x581e78)==before_loss+1&&c.eud95_read(0x581f04)==before_score+unit_score,"Live losses/destruction score did not reach view");
 const auto building_kills=c.eud95_read(0x581ff4),building_loss=c.eud95_read(0x581fc8),building_score=c.eud95_read(0x582054);const unsigned destroy_score=building->unit_type->destroy_score;
 c.unit_deal_damage(building,building->hp,source,0,false);need89(c.eud95_read(base)==before+1,"Building kill polluted nonbuilding table");
 need89(c.eud95_read(0x581ff4)==building_kills+1&&c.eud95_read(0x581fc8)==building_loss+1&&c.eud95_read(0x582054)==building_score+destroy_score,"Live building statistics differ");
 auto checkpoint=save_game();const auto world=world_bytes89();const auto hash=sync89();
 c.kills[0][230]=12345;restore_game(checkpoint);compare_world89(world,"Kill view changed snapshot world");need89(sync89()==hash,"Kill view changed restored hash");
 // eud95_read increments serialized diagnostics. Compare the restored world
 // before making that diagnostic read, then identify its exact byte delta.
 const auto reads=g_ui->st.eud95.reads;need89(g_campaign->eud95_read(base)==before+1,"Restored view lost authoritative kills");need89(g_ui->st.eud95.reads==reads+1,"Diagnostic read counter did not advance once");
 const auto after_read=world_bytes89();size_t read_offset=0;while(read_offset<world.size()&&world[read_offset]==after_read[read_offset])++read_offset;
 std::cout<<"DIAGNOSTIC readCounterWorldOffset="<<read_offset<<" oldReads="<<reads<<" newReads="<<g_ui->st.eud95.reads<<"\n";
 std::cout<<"RESULT {\"validationPassed\":true,\"mode\":\"counts\",\"checks\":"<<checks89<<",\"playerSlots\":12,\"legacyGate\":true,\"authoritativeCounters\":true,\"byteOrderAndMasks\":true,\"tableBounds\":true,\"incompleteReadSaveRejected\":true,\"persistentWriteRejected\":true,\"liveCombatCounter\":true,\"buildingsExcluded\":true,\"saveRoundtrip\":true}\n";
}

int main(int argc,char**argv){
 std::cout<<std::unitbuf;
 try{
  need89(argc==5,"Usage CORE MAP MODE(acceptance|probe|wireframe) FRAMES");core89(argv[1]);const std::string mode=argv[3];const int limit=std::atoi(argv[4]);need89(limit>=3&&limit<=100000,"Invalid bounded frame count");
  init169(argv[2],mode=="wireframe"?0:2);
  if(mode=="counts"){counts171();return 0;}
  if(mode=="hand"||mode=="first-hand"){hand171(limit,mode=="hand"?2:1);return 0;}
  bool start=false,hand=false,round1=false,round2=false,moved=false,issued=false,save_ok=false,replay_ok=false;
  std::string failure;xy move_start;std::vector<uint8_t> saved,save_world,world800;std::map<int,uint64_t> hashes;std::vector<uint8_t> replay;
  try{for(int f=0;f<limit&&!g_ui->outcome;++f){native_step();const int frame=g_ui->st.current_frame;const auto text=text169();
    start=start||text.find("Poker Start")!=std::string::npos;hand=hand||cards169()==5;
    round1=round1||text.find("| Round: 1\n")!=std::string::npos;round2=round2||text.find("| Round: 2\n")!=std::string::npos;
    if(frame%600==0)detail169();
    if(mode=="acceptance"){
      if(frame<=800&&(frame%60==0||frame==620||frame==800))hashes[frame]=sync89();
      if(frame==600){move_start=move169();issued=true;}
      if(frame==620){auto*u=control169();moved=u&&u->position!=move_start;need89(moved,"Native Move did not move map control unit");saved=save_game();save_world=world_bytes89();}
      if(frame==800)world800=world_bytes89();
    }
  }}catch(const std::exception&e){failure=e.what();}
  detail169();const int reached=g_ui->st.current_frame;const auto recovered=g_ui->st.eud95.recovered109;const int outcome=g_ui->outcome;
  if(mode=="acceptance"&&failure.empty()){
    need89(issued&&moved&&start&&hand&&round1&&round2&&reached==limit,"Bounded map milestones were not reached");
    replay=native_replay::save();need89(!replay.empty(),"Poker replay export failed");
    restore_game(saved);compare_world89(save_world,"Poker save lost overridden button card/state");
    while(g_ui->st.current_frame<800){native_step();auto i=hashes.find(g_ui->st.current_frame);if(i!=hashes.end())need89(sync89()==i->second,"Poker save continuation diverged");}
    compare_world89(world800,"Poker save continuation world differs");save_ok=true;
    native_replay::open(replay.data(),replay.size());
    while(g_ui->st.current_frame<800){native_step();auto i=hashes.find(g_ui->st.current_frame);if(i!=hashes.end())need89(sync89()==i->second,"Poker replay diverged around startup/input");}
    compare_world89(world800,"Poker replay world differs after ordinary input");replay_ok=true;
  }
  const bool strict=recovered==0&&!(g_ui->st.eud95.options109&1u);
  const bool wireframe_ok=mode=="wireframe"&&reached==2&&failure.find("64-bit wireframes")!=std::string::npos&&failure.find("start a new Use Map Settings game")!=std::string::npos;
  const bool pass=strict&&(wireframe_ok||(failure.empty()&&(reached==limit||(mode=="probe"&&outcome))&&(mode=="probe"||(save_ok&&replay_ok))));
  std::cout<<"RESULT {\"validationPassed\":"<<(pass?"true":"false")<<",\"fullPlaythrough\":false,\"mode\":"<<json89(mode)<<",\"timingProfile\":2,\"wireframeProfile\":"<<(mode=="wireframe"?0:2)<<",\"frames\":"<<reached<<",\"outcome\":"<<outcome<<",\"strict\":"<<(strict?"true":"false")<<",\"recoveredOperations\":"<<recovered<<",\"firstHand\":"<<(hand?"true":"false")<<",\"pokerStart\":"<<(start?"true":"false")<<",\"ordinaryCommandInput\":"<<(issued&&moved?"true":"false")<<",\"round1\":"<<(round1?"true":"false")<<",\"round2\":"<<(round2?"true":"false")<<",\"saveContinuation\":"<<(save_ok?"true":"false")<<",\"replayContinuation\":"<<(replay_ok?"true":"false")<<",\"error\":"<<json89(failure)<<"}\n";
  return pass?0:1;
 }catch(const std::exception&e){std::cout<<"RESULT {\"validationPassed\":false,\"fullPlaythrough\":false,\"error\":"<<json89(e.what())<<"}\n";return 1;}
}
