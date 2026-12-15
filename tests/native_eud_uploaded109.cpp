// Seven unchanged caller maps: bounded admission and runtime triage.
#define main uploaded109_retained_main
#include "native_ums_integration89.cpp"
#undef main
#include <algorithm>
static_assert(native_replay::ENGINE==109,"Uploaded-map acceptance requires current engine109");

static int owner109=-1;
static unsigned options109=0;
static void tick109(){
 if(!net_active){native_step();return;}
 if(g_ui->st.current_frame%4==0){collect_eud_camera95();std::array<std::vector<uint8_t>,8>b;b[owner109].assign(g_ui->outgoing.begin(),g_ui->outgoing.end());g_ui->outgoing.clear();net_apply_all(b);}net_step();
}
static void units109(){
 int shown=0;for(int p=0;p<12;++p)for(auto*u:ptr(g_ui->st.player_units[p]))if(!g_ui->unit_dying(u)&&!g_ui->ut_turret(u)&&int(u->unit_type->id)!=101){
  if(shown++<120)std::cout<<"UNIT owner="<<p<<" type="<<int(u->unit_type->id)<<" id="<<g_ui->get_unit_id(u).raw_value<<" x="<<u->position.x<<" y="<<u->position.y<<" hp="<<u->hp.integer_part()<<"\n";
 }
}
static void locations109(){ for(unsigned i=0;i<g_ui->st.locations.size();++i){const auto&a=g_ui->st.locations[i].area; if(i<40||i==236)std::cout<<"LOC id="<<i+1<<" from="<<a.from.x<<","<<a.from.y<<" to="<<a.to.x<<","<<a.to.y<<"\n";} }
static void dump109(){
 if(!g_ui||!g_campaign)return;
 const auto&e=g_ui->st.eud95;
 std::cout<<"STATE frame="<<g_ui->st.current_frame<<" current="<<std::hex<<e.current<<std::dec<<" cp="<<std::hex<<e.cp<<std::dec<<" executed="<<e.executed<<" payload="<<e.payload_executed<<" reads="<<e.reads<<" writes="<<e.writes<<"\n";
 if(const auto*p=g_campaign->eud95_blob(e.current,2408)){
  std::cout<<"NODE prev="<<std::hex<<g_campaign->eud95_le(p)<<" next="<<g_campaign->eud95_le(p+4)<<" flags="<<g_campaign->eud95_le(p+2376)<<" cursor="<<unsigned(p[2407])<<std::dec<<"\n";
  for(unsigned i=0;i<16;++i){std::cout<<"COND "<<i<<std::hex;for(unsigned j=0;j<20;j+=4)std::cout<<' '<<g_campaign->eud95_le(p+8+i*20+j);std::cout<<std::dec<<"\n";}
  for(unsigned i=0;i<64;++i){std::cout<<"ACT "<<i<<std::hex;for(unsigned j=0;j<32;j+=4)std::cout<<' '<<g_campaign->eud95_le(p+328+i*32+j);std::cout<<std::dec<<"\n";}
 }
}
struct controls109 {
 uint32_t civilian=0,oldVulture=0,mobile=0;xy from{},target{},mobileFrom{};
 int objective=0,minerals=0,clanTokens=0,peakZealots=0,selectionFrame=0;bool issued=false,moved=false,selected=false,mobileIssued=false,mobileMoved=false;
};
static unit_t* id109(uint32_t id){for(auto*u:ptr(g_ui->st.player_units[owner109]))if(!g_ui->unit_dying(u)&&g_ui->get_unit_id(u).raw_value==id)return u;return nullptr;}
static void input109(bool shogun,bool vulture,controls109&c){
 const int frame=g_ui->st.current_frame;
 if((shogun||vulture)&&frame==120){
  auto*u=find89(UnitTypes::Terran_Civilian,owner109);need89(u,"Original chooser Civilian missing");
  c.civilian=g_ui->get_unit_id(u).raw_value;c.from=u->position;c.objective=g_campaign->scenario_objectives[owner109];c.minerals=g_ui->st.current_minerals[owner109];c.clanTokens=count89(UnitTypes(196),owner109);
  if(auto*v=find89(UnitTypes(19),owner109))c.oldVulture=g_ui->get_unit_id(v).raw_value;
  unsigned location=1;if(const char*x=std::getenv("UPLOADED109_LOCATION"))location=std::atoi(x)-1;
  const auto&a=g_ui->st.locations.at(location).area;c.target=(a.from+a.to)/2;
  need89(a.from!=a.to,"Chooser location is empty after bootstrap");
  g_ui->cmds.select(&c.civilian,1);g_ui->cmds.order(Orders::Move,c.target,0,false);c.issued=true;
  std::cout<<"CONTROL chooser="<<c.civilian<<" location="<<location+1<<" from="<<c.from.x<<','<<c.from.y<<" target="<<c.target.x<<','<<c.target.y<<"\n";
  if(std::getenv("UPLOADED109_INSPECT")){units109();locations109();g_ui->screen_pos=xy(std::max(0,c.from.x-320),std::max(0,c.from.y-200));}
 }
 if(vulture&&frame==400){
  auto*u=find89(UnitTypes(19),owner109);need89(u,"Vulture selection created no controllable Vulture");c.mobile=g_ui->get_unit_id(u).raw_value;c.mobileFrom=u->position;
  xy target=u->position+xy(128,0);for(xy offset:{xy(128,0),xy(0,128),xy(-128,0),xy(0,-128)}){auto candidate=u->position+offset;if(g_ui->unit_type_can_fit_at(u->unit_type,candidate)&&!g_ui->is_blocked(u,candidate).first&&g_ui->is_reachable(u->position,candidate)){target=candidate;break;}}
  g_ui->cmds.select(&c.mobile,1);g_ui->cmds.order(Orders::Move,target,0,false);c.mobileIssued=true;
  std::cout<<"CONTROL vulture="<<c.mobile<<" from="<<c.mobileFrom.x<<','<<c.mobileFrom.y<<" target="<<target.x<<','<<target.y<<"\n";
 }
}
static void observe109(bool shogun,bool vulture,controls109&c){
 c.peakZealots=std::max(c.peakZealots,count89(UnitTypes::Protoss_Zealot,6));
 if(c.issued){if(auto*u=id109(c.civilian)){const xy d=u->position-c.from;if(std::abs(d.x)+std::abs(d.y)>=16)c.moved=true;
    if(shogun){const auto&a=g_ui->st.locations.at(19).area;const auto p=u->position;if(p.x>=a.from.x&&p.x<=a.to.x&&p.y>=a.from.y&&p.y<=a.to.y&&g_ui->st.current_minerals[owner109]>=c.minerals+500&&count89(UnitTypes(196),owner109)>c.clanTokens)c.selected=true;}
   }else if(vulture){if(auto*u=find89(UnitTypes(19),owner109))if(g_ui->get_unit_id(u).raw_value!=c.oldVulture)c.selected=true;}
  if(c.selected&&!c.selectionFrame)c.selectionFrame=g_ui->st.current_frame;
 }
 if(c.mobileIssued)if(auto*u=id109(c.mobile)){const xy d=u->position-c.mobileFrom;if(std::abs(d.x)+std::abs(d.y)>=16)c.mobileMoved=true;}
}
struct house_control109 {uint32_t civilian=0,producer=0;xy from{},target{};int deaths=0;bool move=false,arrived=false,train=false,text=false,consumed=false;};
static void house_input109(house_control109&h){
 const int f=g_ui->st.current_frame;
 if(f==400){auto*u=find89(UnitTypes::Terran_Civilian,owner109);need89(u,"House created no investigator Civilian");h.civilian=g_ui->get_unit_id(u).raw_value;h.from=u->position;const auto&a=g_ui->st.locations.at(21).area;need89(a.from!=a.to,"House original bed location22 empty after bootstrap");h.target=(a.from+a.to)/2;g_ui->cmds.select(&h.civilian,1);g_ui->cmds.order(Orders::Move,h.target,0,false);std::cout<<"CONTROL house civilian="<<h.civilian<<" from="<<h.from.x<<','<<h.from.y<<" bed="<<h.target.x<<','<<h.target.y<<"\n";}
 if(f==640){unit_t*producer=nullptr;for(auto*u:ptr(g_ui->st.player_units[owner109]))if(!g_ui->unit_dying(u)&&!g_ui->us_hidden(u)&&g_ui->u_completed(u)&&!g_ui->unit_is_disabled(u)&&g_ui->unit_is(u,UnitTypes::Terran_Barracks)){producer=u;break;}need89(producer,"House has no usable authored Barracks");h.producer=g_ui->get_unit_id(producer).raw_value;h.deaths=g_campaign->deaths[owner109][0];g_ui->cmds.select(&h.producer,1);g_ui->cmds.type(31,UnitTypes::Terran_Marine);h.train=true;std::cout<<"CONTROL house investigate producer="<<h.producer<<" minerals="<<g_ui->st.current_minerals[owner109]<<" gas="<<g_ui->st.current_gas[owner109]<<"\n";}
}
static void house_observe109(house_control109&h){
 if(h.civilian)if(auto*u=id109(h.civilian)){const auto d=u->position-h.from;if(std::abs(d.x)+std::abs(d.y)>=16)h.move=true;const auto&a=g_ui->st.locations.at(21).area;const auto p=u->position;if(p.x>=a.from.x&&p.x<=a.to.x&&p.y>=a.from.y&&p.y<=a.to.y)h.arrived=true;}
 if(h.train){if(g_campaign->deaths[owner109][0]>h.deaths)h.consumed=true;const auto expected=g_campaign->eud96_live_text96(107);if(!expected.empty())for(unsigned line=0;line<13;++line){const auto&b=g_ui->st.eud95.text_bytes96[owner109];auto first=b.begin()+line*218,last=std::find(first,first+218,uint8_t(0));const std::string text(first,last);if(text.find(std::string(expected.begin(),expected.end()))!=std::string::npos)h.text=true;}}
}
struct defmix_control109 {uint32_t unit=0;xy from{},target{};int initialZealots=0,peakZealots=0;std::set<uint32_t> before,newZealots;bool issued=false,moved=false,teleported=false,text=false;};
static void defmix_input109(defmix_control109&d){
 if(g_ui->st.current_frame!=120)return;auto*u=find89(UnitTypes(75),owner109);need89(u,"DefMix authored start Zeratul missing");d.unit=g_ui->get_unit_id(u).raw_value;d.from=u->position;const auto&a=g_ui->st.locations.at(20).area;need89(a.from!=a.to,"DefMix original start location21 empty");d.target=(a.from+a.to)/2;
 for(int owner=0;owner<12;++owner)for(auto*v:ptr(g_ui->st.player_units[owner]))if(!g_ui->unit_dying(v))d.before.insert(g_ui->get_unit_id(v).raw_value);
 d.initialZealots=count89(UnitTypes::Protoss_Zealot,7);g_ui->cmds.select(&d.unit,1);g_ui->cmds.order(Orders::Move,d.target,0,false);d.issued=true;std::cout<<"CONTROL defmix Zeratul="<<d.unit<<" from="<<d.from.x<<','<<d.from.y<<" start="<<d.target.x<<','<<d.target.y<<" initialP8Zealots="<<d.initialZealots<<"\n";
}
static void defmix_observe109(defmix_control109&d){
 if(!d.issued)return;d.peakZealots=std::max(d.peakZealots,count89(UnitTypes::Protoss_Zealot,7));for(auto*u:ptr(g_ui->st.player_units[7]))if(!g_ui->unit_dying(u)&&g_ui->unit_is(u,UnitTypes::Protoss_Zealot)){const auto id=g_ui->get_unit_id(u).raw_value;if(!d.before.count(id))d.newZealots.insert(id);}
 if(auto*u=id109(d.unit)){const auto delta=u->position-d.from;if(std::abs(delta.x)+std::abs(delta.y)>=16)d.moved=true;const auto&a=g_ui->st.locations.at(21).area;const auto p=u->position;if(d.moved&&d.newZealots.size()>=300&&p.x>=a.from.x&&p.x<=a.to.x&&p.y>=a.from.y&&p.y<=a.to.y)d.teleported=true;}
 const auto expected=g_campaign->eud96_live_text96(52);if(!expected.empty())for(unsigned line=0;line<13;++line){const auto&b=g_ui->st.eud95.text_bytes96[owner109];auto first=b.begin()+line*218,last=std::find(first,first+218,uint8_t(0));if(std::string(first,last).find(std::string(expected.begin(),expected.end()))!=std::string::npos)d.text=true;}
}
struct survival_control109 {uint32_t builder=0;bool issued=false,before=false,held=false,released=false,text=false;};
static bool survival_help109(){const auto&b=g_ui->st.eud95.text_bytes96[owner109];const std::string text(b.begin(),b.end());return text.find("[    V    ]")!=std::string::npos&&text.find("[    B    ]")!=std::string::npos;}
static void survival_input109(survival_control109&s){
 const int f=g_ui->st.current_frame;if(f==120){auto*u=find89(UnitTypes::Terran_SCV,owner109);need89(u,"Survival original Builder SCV missing");s.builder=g_ui->get_unit_id(u).raw_value;s.before=survival_help109();g_ui->cmds.select(&s.builder,1);g_ui->cmds.eud_key95(45,true);s.issued=true;std::cout<<"CONTROL survival selectBuilder="<<s.builder<<" Insert=down\n";}if(f==152){g_ui->cmds.eud_key95(45,false);std::cout<<"CONTROL survival Insert=up\n";}
}
static void survival_observe109(survival_control109&s){if(!s.issued)return;if(g_ui->st.eud_keys95[owner109][45])s.held=true;if(s.held&&g_ui->st.current_frame>=156&&!g_ui->st.eud_keys95[owner109][45])s.released=true;if(s.held&&!s.before&&survival_help109())s.text=true;}
int main(int argc,char**argv){try{
 std::cout<<std::unitbuf;
 if(argc==4&&std::string(argv[1])=="extract"){
  open_archive(3,argv[2]);auto chk=read_asset(3,"staredit/scenario.chk");std::ofstream out(argv[3],std::ios::binary);out.write(reinterpret_cast<const char*>(chk.data()),chk.size());need89(out.good(),"CHK extraction failed");std::cout<<"RESULT {\"engineVersion\":"<<native_replay::ENGINE<<",\"extractedBytes\":"<<chk.size()<<"}\n";return 0;
 }
 need89(argc>=6&&argc<=8,"Usage CORE MAP SOLO TIMING FRAMES [OPTIONS [INPUT_SCRIPT]]; or extract MAP OUTPUT");options109=argc>=7?unsigned(std::atoi(argv[6])):0;core89(argv[1]);close_game();open_archive(3,argv[2]);auto chk=read_asset(3,"staredit/scenario.chk");
 const std::string map=argv[2];const bool shogun=map.find("Shogun")!=std::string::npos,vulture=map.find("Vulture")!=std::string::npos,house=map.find("The House")!=std::string::npos,houseInput=house&&argc==8&&std::string(argv[7])=="house-inspect",defmixInput=map.find("Def Mix")!=std::string::npos&&argc==8&&std::string(argv[7])=="defmix-start",survivalInput=argc==8&&std::string(argv[7])=="survival-help",focused=shogun||vulture||houseInput||defmixInput||survivalInput,probe=std::getenv("UPLOADED109_INSPECT");
 auto owners=owner_bytes89(chk,"OWNR"),side=owner_bytes89(chk,"SIDE");bool solo=std::atoi(argv[3])!=0;unsigned timing=std::atoi(argv[4]);int requested=std::atoi(argv[5]);int races[8]{},controllers[8]{},humans=0;
 for(int p=0;p<8;++p){races[p]=side[p]<3?side[p]:1;if(owners[p]==6||owners[p]==2){if(owner109<0)owner109=p;controllers[p]=solo&&p!=owner109?0:1;if(controllers[p]==1)++humans;}else if(owners[p]==5||owners[p]==1)controllers[p]=2;}
 need89(owner109>=0,"No authored human slot");
 std::cout<<"START engine="<<native_replay::ENGINE<<" solo="<<solo<<" timing="<<timing<<" owner="<<owner109<<" humans="<<humans<<"\n";
 configured_init(640,480,owner109,races,controllers,2,true,false,!solo&&humans>1,nullptr,false,false,true,nullptr,nullptr,owner109,timing,24,options109);
 need89(g_campaign&&!g_campaign->melee_ai,"Map did not enter UMS runtime");need89(g_ui->st.eud95.timing_profile99==timing,"Timing mismatch");
 const bool under=map.find("UnderTower")!=std::string::npos,underInput=under&&argc==8&&std::string(argv[7])=="under-n";
 const bool network=net_active,eud=g_ui->game_st.eud_enabled95;int initial=all89(),peak=initial,saveFrame=0,comparisonFrame=0;controls109 control;house_control109 houseControl;defmix_control109 defmixControl;survival_control109 survivalControl;std::vector<uint64_t> hashes;std::vector<uint8_t> saved,comparison;
 std::cout<<"LOADED eud="<<eud<<" units="<<initial<<" strings="<<g_ui->game_st.map_strings.size()<<" triggers="<<g_ui->game_st.triggers.size()<<"\n";units109();render89();
 for(int i=0;i<requested&&!g_ui->outcome;++i){
  if(underInput){int f=g_ui->st.current_frame;if(f>=120&&f%240==120)g_ui->cmds.eud_key95('N',true);if(f>=152&&f%240==152)g_ui->cmds.eud_key95('N',false);}
  if(focused)input109(shogun,vulture,control);if(houseInput)house_input109(houseControl);if(defmixInput)defmix_input109(defmixControl);if(survivalInput)survival_input109(survivalControl);tick109();if(focused)observe109(shogun,vulture,control);if(houseInput)house_observe109(houseControl);if(defmixInput)defmix_observe109(defmixControl);if(survivalInput)survival_observe109(survivalControl);peak=std::max(peak,all89());
  if(focused&&!probe){hashes.push_back(sync89());if(saved.empty()&&((shogun&&solo&&g_ui->st.current_frame==1)||g_ui->st.current_frame==(houseInput?800:(defmixInput?124:480)))){saved=network?net_save():save_game();saveFrame=g_ui->st.current_frame;comparisonFrame=shogun&&solo?2:(houseInput?1120:(defmixInput?480:960));}}
  if(comparisonFrame&&g_ui->st.current_frame==comparisonFrame)comparison=world_bytes89();if(defmixInput&&g_ui->outcome&&!saved.empty()&&comparison.empty()){comparisonFrame=g_ui->st.current_frame;comparison=world_bytes89();}
  if((under||house)&&g_ui->st.current_frame%240==0){for(unsigned line=0;line<13;++line){const auto&b=g_ui->st.eud95.text_bytes96[owner109];auto first=b.begin()+line*218,last=std::find(first,first+218,uint8_t(0));if(first!=last)std::cout<<"TEXT frame="<<g_ui->st.current_frame<<" line="<<line<<" "<<json89(std::string(first,last))<<"\n";}}
  if(g_ui->st.current_frame%240==0){render89();auto*u=id109(control.civilian);std::cout<<"FRAME "<<g_ui->st.current_frame<<" units="<<all89()<<" executed="<<g_ui->st.eud95.executed<<" payload="<<g_ui->st.eud95.payload_executed<<" chooser="<<(u?u->position.x:-1)<<','<<(u?u->position.y:-1)<<" selected="<<control.selected<<" zealots="<<count89(UnitTypes::Protoss_Zealot,6)<<" objective="<<g_campaign->scenario_objectives[owner109]<<" minerals="<<g_ui->st.current_minerals[owner109]<<"\n";}
 }
 render89();capture89();units109();const auto stats=g_ui->st.eud95;const int frames=g_ui->st.current_frame,outcome=g_ui->outcome,finalUnits=all89(),fallbacks=g_ui->eud96_graphics_fallbacks96;const auto aiError=g_campaign->ai_error;bool saveVerified=false,replayVerified=false,bounded=false;
 if(focused&&!probe){
  need89(!saved.empty()&&!comparison.empty(),"Focused original-map run lacks a comparison checkpoint");
  const auto replay=native_replay::save();const auto finalWorld=world_bytes89();
  if(network)net_restore(saved);else restore_game(saved);need89(g_ui->st.current_frame==saveFrame,"Checkpoint frame changed");need89(g_ui->st.eud95.timing_profile99==timing,"Checkpoint timing changed");
  while(g_ui->st.current_frame<comparisonFrame&&!g_ui->outcome)tick109();compare_world89(comparison,"Original-map checkpoint continuation diverged");saveVerified=true;
  need89(!replay.empty(),"Original-map replay export failed");native_replay::open(replay.data(),replay.size());need89(g_ui->st.eud95.timing_profile99==timing,"Replay timing changed");
  for(int i=0;i<frames;++i){native_step();if(sync89()!=hashes[i]){std::cerr<<"REPLAY mismatch frame="<<i+1<<"\n";need89(false,"Original-map replay frame diverged");}}
  compare_world89(finalWorld,"Original-map replay final world diverged");replayVerified=true;
  need89(fallbacks==0&&aiError.empty(),"Focused run required graphics fallback or AI error");
  if(shogun&&solo){need89(frames==2&&outcome==1,"Shogun solo no-opponent terminal changed");}
  else if(survivalInput){if(!(survivalControl.issued&&survivalControl.held&&survivalControl.released&&survivalControl.text))std::cout<<"CONTROL_UNVERIFIED Survival original Insert help: held="<<survivalControl.held<<" released="<<survivalControl.released<<" help="<<survivalControl.text<<"\n";}
  else if(defmixInput){if(!(defmixControl.issued&&defmixControl.moved&&defmixControl.teleported&&defmixControl.text&&defmixControl.newZealots.size()==300))std::cout<<"CONTROL_UNVERIFIED DefMix original start-wave: moved="<<defmixControl.moved<<" teleported="<<defmixControl.teleported<<" newZealots="<<defmixControl.newZealots.size()<<" text="<<defmixControl.text<<"\n";}
  else if(houseInput){if(!(houseControl.move&&houseControl.arrived&&houseControl.train&&houseControl.text&&houseControl.consumed))std::cout<<"CONTROL_UNVERIFIED House original bed route/investigation: moved="<<houseControl.move<<" arrived="<<houseControl.arrived<<" trained="<<houseControl.train<<" text="<<houseControl.text<<" consumed="<<houseControl.consumed<<"\n";}
  else {need89(control.issued&&control.moved,"Original chooser did not move through normal commands");if(vulture)need89(control.selected&&control.mobileIssued&&control.mobileMoved,"Vulture authored selection or ordinary driving failed");if(shogun)need89(control.selected,"Shogun authored clan choice, transfer, teleport or mineral award failed");}
  bounded=options109==0&&((survivalInput&&survivalControl.issued&&survivalControl.held&&survivalControl.released&&survivalControl.text)||(defmixInput&&defmixControl.issued&&defmixControl.moved&&defmixControl.teleported&&defmixControl.text&&defmixControl.newZealots.size()==300)||(houseInput&&houseControl.move&&houseControl.arrived&&houseControl.train&&houseControl.text&&houseControl.consumed)||(!(shogun&&solo)&&control.selected&&(shogun||control.mobileMoved)));
 }
 std::cout<<"RESULT {\"engineVersion\":"<<native_replay::ENGINE<<",\"eudOptions\":"<<options109<<",\"recoveredOperations\":"<<stats.recovered109<<",\"lastRecoveryKind\":"<<stats.last_recovery_kind109<<",\"lastRecoveryAddress\":"<<stats.last_recovery_address109<<",\"fatalBoundary\":false,\"survivalHelpInput\":"<<(survivalInput?"true":"false")<<",\"survivalInsertHeldVerified\":"<<(survivalControl.held?"true":"false")<<",\"survivalInsertReleaseVerified\":"<<(survivalControl.released?"true":"false")<<",\"survivalBuilderHelpVerified\":"<<(survivalControl.text?"true":"false")<<",\"defMixStartInput\":"<<(defmixInput?"true":"false")<<",\"defMixNewZealots\":"<<defmixControl.newZealots.size()<<",\"defMixPeakP8Zealots\":"<<defmixControl.peakZealots<<",\"defMixTeleportVerified\":"<<(defmixControl.teleported?"true":"false")<<",\"defMixStartTextVerified\":"<<(defmixControl.text?"true":"false")<<",\"houseInvestigationInput\":"<<(houseInput?"true":"false")<<",\"houseBedReached\":"<<(houseControl.arrived?"true":"false")<<",\"houseBedTextVerified\":"<<(houseControl.text?"true":"false")<<",\"houseMarineConsumed\":"<<(houseControl.consumed?"true":"false")<<",\"underTowerTutorialNInput\":"<<(underInput?"true":"false")<<",\"triageOnly\":"<<(!focused||probe?"true":"false")<<",\"mapCompatibilityPassed\":"<<(bounded?"true":"false")<<",\"frames\":"<<frames<<",\"solo\":"<<(solo?"true":"false")<<",\"timingProfile\":"<<timing<<",\"humanPlayers\":"<<humans<<",\"outcome\":"<<outcome<<",\"eudEnabled\":"<<(eud?"true":"false")<<",\"initialUnits\":"<<initial<<",\"peakUnits\":"<<peak<<",\"finalUnits\":"<<finalUnits<<",\"eudReads\":"<<stats.reads<<",\"eudWrites\":"<<stats.writes<<",\"eudExecuted\":"<<stats.executed<<",\"eudPayload\":"<<stats.payload_executed<<",\"wireframeFallbacks\":"<<fallbacks<<",\"aiError\":"<<json89(aiError.c_str())<<",\"chooserCommandIssued\":"<<(control.issued?"true":"false")<<",\"chooserMovementVerified\":"<<(control.moved?"true":"false")<<",\"authoredSelectionVerified\":"<<(control.selected?"true":"false")<<",\"selectionFrame\":"<<control.selectionFrame<<",\"ordinaryVultureMovementVerified\":"<<(control.mobileMoved?"true":"false")<<",\"peakP7Zealots\":"<<control.peakZealots<<",\"saveFrame\":"<<saveFrame<<",\"comparisonFrame\":"<<comparisonFrame<<",\"saveContinuationVerified\":"<<(saveVerified?"true":"false")<<",\"replayVerified\":"<<(replayVerified?"true":"false")<<",\"soloNoOpponentTerminal\":"<<(shogun&&solo&&outcome==1?"true":"false")<<",\"fullPlaythrough\":false}\n";
 close_game();return 0;
}catch(const std::exception&e){std::cerr<<"FAIL: "<<e.what()<<"\n";dump109();std::cout<<"RESULT {\"engineVersion\":"<<native_replay::ENGINE<<",\"eudOptions\":"<<options109<<",\"recoveredOperations\":"<<(g_ui?g_ui->st.eud95.recovered109:0)<<",\"lastRecoveryKind\":"<<(g_ui?g_ui->st.eud95.last_recovery_kind109:0)<<",\"lastRecoveryAddress\":"<<(g_ui?g_ui->st.eud95.last_recovery_address109:0)<<",\"fatalBoundary\":true,\"triageOnly\":true,\"mapCompatibilityPassed\":false,\"failed\":true,\"eudEnabled\":"<<(g_ui&&g_ui->game_st.eud_enabled95?"true":"false")<<",\"frame\":"<<(g_ui?g_ui->st.current_frame:-1)<<",\"error\":"<<json89(e.what())<<"}\n";return 1;}}
