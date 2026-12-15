// Strict acceptance probe of the caller-owned, unchanged Poker Defense7.1.4.
// A bounded pass is not a full-map or arbitrary-EUD compatibility claim.
#define main retained_ums169_main
#include "native_ums_integration89.cpp"
#undef main
#include <algorithm>

static std::string text169(){
 std::string out;const auto& bytes=g_ui->st.eud95.text_bytes96[0];
 for(unsigned r=0;r<13;++r){const auto*p=bytes.data()+r*218;for(unsigned i=0;i<218&&p[i];++i)if(p[i]>=32)out+=char(p[i]);out+='\n';}return out;
}
static unsigned cards169(){unsigned n=0;auto&c=*g_campaign;for(auto*u:ptr(c.st.player_units[0]))if(!c.unit_dying(u)&&u->unit_type->id==UnitTypes::Protoss_Dark_Templar&&u->position.y==1488&&u->position.x>=1504&&u->position.x<=1888)++n;return n;}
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
static void fields169(){
 auto&c=*g_campaign;c.eud95_initialize();c.st.trigger_timer=1000000;
 auto spawn=[&](){for(int y=128;y<3968;y+=128)for(int x=128;x<3968;x+=128){xy p(x,y);if(!c.unit_type_can_fit_at(c.get_unit_type(UnitTypes::Terran_Marine),p))continue;bool occupied=false;for(auto*other:c.find_units({p-xy(64,64),p+xy(64,64)})){(void)other;occupied=true;break;}if(!occupied){auto*u=c.create_initial_unit(c.get_unit_type(UnitTypes::Terran_Marine),p,0);if(u)return u;}}throw std::runtime_error("No field-test spawn position");};
 auto*u=spawn();auto*v=spawn();const auto id=c.get_unit_id(u);const uint32_t a=c.eud95_unit_pointer(u),b=c.eud95_unit_pointer(v);
 auto read=[&](uint32_t at){uint32_t n=0;need89(c.eud95_read_unit_dword(at,n),"Field read rejected");return n;};
 auto write=[&](uint32_t at,uint32_t n,uint32_t mask=0xffffffffu){return c.eud95_write_unit_dword(at,n,mask);};
 need89(u->eud_buttonset169==0xffff&&uint16_t(read(a+0x94))==0,"Stock button projection changed");
 const auto original=read(a+0x94);c.st.eud_fields169=false;need89(!write(a+0x94,37,0xffff)&&!write(a+0x104,1u<<16,0xff0000),"Legacy ABI admitted169 field write");c.st.eud_fields169=true;
 for(unsigned i=0;i<250;++i){need89(write(a+0x94,i,0xffff),"Valid button ID rejected");need89(uint16_t(read(a+0x94))==i&&uint16_t(read(b+0x94))==0,"Button ID did not roundtrip or affected another unit");}
 for(unsigned i:{250u,251u,65535u}){const auto before=read(a+0x94);need89(!write(a+0x94,i,0xffff)&&read(a+0x94)==before,"Out-of-range button ID mutated state");}
 for(unsigned bit:{16u,24u}){const auto before=read(a+0x94);need89(!write(a+0x94,before^(1u<<bit))&&read(a+0x94)==before,"Button write overwrote cloak/movement");}
 need89((read(a+0x94)&0xffff0000u)==(original&0xffff0000u),"Button writes corrupted adjacent bytes");
 for(unsigned i=0;i<256;++i){need89(write(a+0x104,i<<16,0x00ff0000u),"Unused byte rejected");need89(((read(a+0x104)>>16)&255u)==i,"Unused byte roundtrip failed");}
 for(unsigned bit:{0u,8u,24u}){const auto before=read(a+0x104);need89(!write(a+0x104,before^(1u<<bit))&&read(a+0x104)==before,"Unused byte write changed pathing/healing");}
 c.eud95_write_bytes(a+0x106,77,1);need89(u->unused_0x106==77&&c.eud95_read_shadow.empty(),"Actual EUD byte writer retained readonly shadow");c.eud95_write_bytes(a+0x106,255,1);
 need89(write(a+0x94,37,0xffff),"Stock Zergling card rejected");c.menu=0;c.current_selection_clear();c.current_selection_add(u);c.on_selection(false);c.card.clear();const auto hash=sync89();need89(c.custom_card95(u)&&!c.card.empty(),"Untouched stock BUTTONSET did not render per-unit override");need89(sync89()==hash,"Card rendering changed simulation");
 auto saved=save_game();const auto world=world_bytes89();need89(write(a+0x94,38,0xffff)&&write(a+0x104,3u<<16,0xff0000u),"Mutation before restore failed");need89(sync89()!=hash,"169 fields absent from network hash");restore_game(saved);compare_world89(world,"Field save roundtrip differs");need89(sync89()==hash,"Field save restored wrong hash");
 u=c.get_unit(id);need89(u&&u->eud_buttonset169==37&&u->unused_0x106==255,"Restored169 values differ");c.set_unit_disabled(u);need89(u->eud_buttonset169==0xffff,"Native disable failed to reset card");
 need89(write(a+0x94,37,0xffff),"Card rewrite before type change failed");c.reinitialize_unit_type(u,c.get_unit_type(UnitTypes::Terran_Ghost));need89(u->eud_buttonset169==0xffff&&c.eud95_native_buttonset95(u)==unsigned(UnitTypes::Terran_Ghost),"Native type replacement retained old card");
 c.u_unset_status_flag(u,unit_t::status_flag_completed);const auto before=read(a+0x94);need89(!write(a+0x94,37,0xffff)&&read(a+0x94)==before,"Unfinished unit admitted card override");c.u_set_status_flag(u,unit_t::status_flag_completed);
 std::cout<<"RESULT {\"validationPassed\":true,\"mode\":\"fields\",\"checks\":"<<checks89<<",\"buttonIds\":250,\"unusedByteValues\":256,\"adjacentBytesProtected\":true,\"legacyGate\":true,\"stockCardConsumption\":true,\"saveRoundtrip\":true,\"networkHash\":true,\"nativeLifecycleReset\":true}\n";
}
int main(int argc,char**argv){
 std::cout<<std::unitbuf;
 try{
  need89(argc==5,"Usage CORE MAP MODE(acceptance|probe|wireframe) FRAMES");core89(argv[1]);const std::string mode=argv[3];const int limit=std::atoi(argv[4]);need89(limit>=3&&limit<=100000,"Invalid bounded frame count");
  init169(argv[2],mode=="wireframe"?0:2);
  if(mode=="fields"){fields169();return 0;}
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
