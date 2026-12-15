// Diagnostic only: a passing reproduction does not admit the original map.
// Unchanged user EUD archives: admission, simulation, save, replay, viewpoints.
// The executable never rewrites the original map or strips its compiled payload.
#define main ums_integration89_unused_main
#include "native_ums_integration89.cpp"
#undef main
#include <tuple>

static int checks96=0,local96=-1;
static unsigned timing_profile99=1,provider_rate99=24;
static int input_owner97(const std::string& map){return map.find("dDzjhH8B-")!=std::string::npos||map.find("97RxyDYs-")!=std::string::npos?1:0;}
static std::vector<int> humans96;
static void need96(bool value,const char* why){++checks96;need89(value,why);}
static void verify_timing99(){
 need96(g_ui->st.eud95.timing_profile99==timing_profile99,"Actual world timing profile differs from requested profile");
 need96(g_ui->st.eud95.provider_rate99==provider_rate99,"Actual world provider rate differs from requested rate");
}
static void load96(const std::string& map,int viewpoint=-1,bool solo=false){
 close_game();open_archive(3,map);auto chk=read_asset(3,"staredit/scenario.chk");
 auto owners=owner_bytes89(chk,"OWNR"),side=owner_bytes89(chk,"SIDE");
 int races[8]{},controllers[8]{};local96=-1;humans96.clear();
 for(int p=0;p<8;p++){
  races[p]=side[p]<3?side[p]:1;
  if(owners[p]==6||owners[p]==2){controllers[p]=1;humans96.push_back(p);if(local96<0)local96=p;}
  else if(owners[p]==5||owners[p]==1)controllers[p]=2;
 }
 if(viewpoint<0&&input_owner97(map)!=0)viewpoint=input_owner97(map);
 if(viewpoint>=0){need96(viewpoint<8&&controllers[viewpoint]==1,"Viewpoint is not an authored human slot");local96=viewpoint;}
 need96(local96>=0,"Map has no authored human slot");
 if(solo)for(int p:humans96)if(p!=local96)controllers[p]=0;
 std::array<std::string,8> names98;
 for(int p=0;p<8;++p)names98[p]="Corpus player "+std::to_string(p+1);
 const int host98=solo?local96:humans96.front();
 configured_init(640,480,local96,races,controllers,2,true,false,!solo&&humans96.size()>1,nullptr,false,false,true,nullptr,&names98,host98,timing_profile99,provider_rate99);
 verify_timing99();
 const auto& expectedHost98=names98[host98];
 need96(std::equal(expectedHost98.begin(),expectedHost98.end(),g_ui->rep.host_name98.begin())&&g_ui->rep.host_name98[expectedHost98.size()]==0,"Shared host identity differs from authored host slot");
 need96(g_campaign&&!g_campaign->melee_ai,"Map did not enter its authored scenario");
 need96(g_ui->game_st.eud_enabled95,"Map's EUD program was not recognized");
 std::cout<<"PHASE loaded viewpoint="<<local96<<" humans="<<humans96.size()<<" solo="<<solo<<" units="<<all89()<<"\n";
}
static void tick96(){
 if(!net_active){native_step();return;}
 if(g_ui->st.current_frame%4==0){
  collect_eud_camera95();std::array<std::vector<uint8_t>,8> batch;
  batch[local96].assign(g_ui->outgoing.begin(),g_ui->outgoing.end());g_ui->outgoing.clear();net_apply_all(batch);
 }
 net_step();
}

static xy center105(size_t n) {const auto& a=g_campaign->st.locations.at(n).area;return (a.from+a.to)/2;}
static void print105(xy p){std::cout<<'['<<p.x<<','<<p.y<<']';}
static xy branch105(int index) {
 auto& c=*g_campaign;const auto t=c.game_st.triggers.at(index);state_functions::execute_trigger_struct ets;running_trigger rt{};
 std::cout<<"BRANCH {\"triggerIndex\":"<<index<<",\"origin\":";print105(find89(UnitTypes::Terran_Civilian,0)->position);
 for(size_t n=0;n<t.actions.size();++n){const auto&a=t.actions[n];if(!a.type)break;
  need96(c.execute_trigger_action(ets,0,rt,rt.actions[n],a),"Original action unexpectedly waited");
  if(a.type==44){int count=0;std::cout<<",\"spatialOrder\":[";for(auto*u:c.find_units(c.st.locations[6].area))if(c.unit_is(u,UnitTypes::Zerg_Devourer)&&!c.unit_dying(u)){if(count++)std::cout<<',';print105(u->position);}std::cout<<']';need96(count==9,"Original mobile grid did not create nine Devourers");}
  if(a.type==48){int given=0;for(auto*u:ptr(c.st.player_units[11]))if(c.unit_is(u,UnitTypes::Zerg_Devourer)&&!c.unit_dying(u))++given;need96(given==a.num_n,"Give Units count changed");std::cout<<",\"given\":"<<given;}
  if(a.type==38&&a.group2_n==1){std::cout<<",\"selectedTarget\":";print105(center105(0));}
 }
 std::cout<<"}\n";need96(count89(UnitTypes::Zerg_Devourer,7)==0&&count89(UnitTypes::Zerg_Devourer,11)==0,"Grid cleanup left Devourers alive");return center105(0);
}

static int clean105(const std::string& map,bool solo){
 load96(map,-1,solo);const std::array<char,4> keys=solo?std::array<char,4>{{'D','W','A','S'}}:std::array<char,4>{{'A','W','D','S'}};
 std::array<bool,4> moved{},targeted{},held{},released{};std::array<xy,4> starts{},finishes{},targets{};uint32_t civilianId=0;
 for(int f=0;f<920;++f){auto*u=find89(UnitTypes::Terran_Civilian,0);need96(u!=nullptr,"Clean input lost civilian");
  if(!civilianId)civilianId=g_ui->get_unit_id(u).raw_value;need96(g_ui->get_unit_id(u).raw_value==civilianId,"Clean input replaced civilian");
  for(int n=0;n<4;++n){const int press=120+n*200,release=press+32;if(f==press){starts[n]=u->position;g_ui->cmds.eud_key95(keys[n],true);}if(f==release)g_ui->cmds.eud_key95(keys[n],false);}
  tick96();u=find89(UnitTypes::Terran_Civilian,0);
  for(int n=0;n<4;++n){const int press=120+n*200,release=press+32;
   if(f>=press&&f<release){held[n]|=bool(g_ui->st.eud_keys95[0][unsigned(keys[n])]);const auto d=u->order_target.pos-starts[n],m=u->position-starts[n];const bool x=keys[n]=='A'||keys[n]=='D';const int sign=keys[n]=='A'||keys[n]=='W'?-1:1;
    const bool directed=u->order_type->id==Orders::Move&&(x?d.x:d.y)*sign>0&&std::abs(x?d.y:d.x)<=8;if(directed){targeted[n]=true;targets[n]=u->order_target.pos;}
    if(directed&&(x?m.x:m.y)*sign>0)moved[n]=true;
   }
   if(f>=release&&f<release+8)released[n]|=!g_ui->st.eud_keys95[0][unsigned(keys[n])];if(f==release+8)finishes[n]=u->position;
  }
 }
 bool passed=true;std::cout<<"RESULT {\"diagnosticPassed\":true,\"scenario\":"<<json89(solo?"solo-original-DWAS":"multiplayer-unobstructed-AWDS")<<",\"timingProfile\":"<<timing_profile99<<",\"allFourDirections\":";
 for(int n=0;n<4;++n)passed=passed&&moved[n]&&targeted[n]&&held[n]&&released[n];std::cout<<(passed?"true":"false")<<",\"keyEvents\":8,\"phases\":[";
 for(int n=0;n<4;++n){if(n)std::cout<<',';std::cout<<"{\"key\":\""<<keys[n]<<"\",\"start\":";print105(starts[n]);std::cout<<",\"finish\":";print105(finishes[n]);std::cout<<",\"authoredTarget\":";print105(targets[n]);std::cout<<",\"targetObserved\":"<<(targeted[n]?"true":"false")<<",\"moved\":"<<(moved[n]?"true":"false")<<",\"heldObserved\":"<<(held[n]?"true":"false")<<",\"releaseObserved\":"<<(released[n]?"true":"false")<<'}';}
 std::cout<<"],\"checks\":"<<checks96<<"}\n";close_game();return passed?0:1;
}
int main(int argc,char**argv){try{
 need96(native_replay::ENGINE==105,"Keys diagnostic requires final engine105 sources");
 std::cout.setf(std::ios::unitbuf);need96(argc>=3&&argc<=5,"Usage: native-keys-diagnostic105 CORE ORIGINAL_MAP [retained|solo|loop] [TIMING_PROFILE]");core89(argv[1]);if(argc>4)timing_profile99=unsigned(std::stoi(argv[4]));need96(timing_profile99==1||timing_profile99==2,"Use Classic or Modern timing");const std::string mode=argc>3?argv[3]:"retained";if(mode=="solo"||mode=="loop")return clean105(argv[2],mode=="solo");need96(mode=="retained","Unknown diagnostic mode");load96(argv[2]);
 for(int i=0;i<120;++i)tick96();auto aligned=net_save();const xy start=find89(UnitTypes::Terran_Civilian,0)->position;
 const std::array<int,4> branches{{11,17,38,48}};const std::array<xy,4> offsets{{{-48,0},{48,0},{0,48},{0,-48}}};
 for(size_t n=0;n<branches.size();++n){net_restore(aligned);need96(branch105(branches[n])==start+offsets[n],"Aligned original branch selected incorrect grid target");}
 load96(argv[2]);bool right=false,up=false;xy rightStart{},upStart{};unsigned keyEvents=0;
 for(int f=0;f<360;++f){auto*u=find89(UnitTypes::Terran_Civilian,0);need96(u!=nullptr,"Original civilian vanished");
  if(f==120){rightStart=u->position;g_ui->cmds.eud_key95('D',true);++keyEvents;}
  if(f==152){g_ui->cmds.eud_key95('D',false);++keyEvents;}
  if(f==320){
   std::cout<<"PRE_UP {\"position\":";print105(u->position);std::cout<<",\"orderTarget\":";print105(u->order_target.pos);std::cout<<",\"moveTarget\":";print105(u->move_target.pos);std::cout<<",\"movementState\":"<<u->movement_state<<",\"locationTarget\":";print105(center105(0));std::cout<<",\"nearbyUnits\":[";int near=0;for(auto*n:g_ui->find_units(rect{u->position-xy(40,40),u->position+xy(41,41)})){if(near++)std::cout<<',';std::cout<<"["<<int(n->unit_type->id)<<','<<n->owner<<','<<n->position.x<<','<<n->position.y<<']';}std::cout<<"]}\n";
   upStart=u->position;auto offset=net_save();const xy target=branch105(48);need96(target==upStart,"Offset diagnostic no longer reproduces center selection");net_restore(offset);g_ui->cmds.eud_key95('W',true);++keyEvents;}
  if(f==352){g_ui->cmds.eud_key95('W',false);++keyEvents;}
  tick96();u=find89(UnitTypes::Terran_Civilian,0);
  if(f>=120&&f<152&&u->position.x>rightStart.x)right=true;
  if(f>=320&&f<352&&u->position.y<upStart.y)up=true;
 }
 auto*u=find89(UnitTypes::Terran_Civilian,0);need96(right&&!up,"Original D/W reproduction changed; reassess diagnosis");
 need96(!g_ui->st.eud_keys95[0]['D']&&!g_ui->st.eud_keys95[0]['W'],"Original key releases missing");
 const auto pos=u->position;const bool fitHere=g_ui->unit_type_can_fit_at(u->unit_type,pos),fitRight=g_ui->unit_type_can_fit_at(u->unit_type,pos+xy(1,0));
 std::cout<<"RESULT {\"diagnosticPassed\":true,\"compatibilityPassed\":false,\"alignedBranchesCorrect\":4,\"keyEvents\":"<<keyEvents<<",\"rightMoved\":"<<(right?"true":"false")<<",\"upMoved\":"<<(up?"true":"false")<<",\"finalCivilian\":";print105(pos);std::cout<<",\"currentPositionFitsTerrain\":"<<(fitHere?"true":"false")<<",\"onePixelRightFitsTerrain\":"<<(fitRight?"true":"false")<<",\"dimensions\":["<<u->unit_type->dimensions.from.x<<','<<u->unit_type->dimensions.from.y<<','<<u->unit_type->dimensions.to.x<<','<<u->unit_type->dimensions.to.y<<"],\"checks\":"<<checks96<<"}\n";
 close_game();return 0;
}catch(const std::exception&e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
