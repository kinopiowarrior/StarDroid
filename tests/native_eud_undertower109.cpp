// Bounded controls on the unchanged caller-owned UnderTower map.
#define main undertower109_retained_main89
#include "native_ums_integration89.cpp"
#undef main
#include <algorithm>
static_assert(native_replay::ENGINE==109,"UnderTower control requires engine109");
static int under_owner109=0;
static void under_tick109(){
 if(!net_active){native_step();return;}
 if(g_ui->st.current_frame%4==0){collect_eud_camera95();std::array<std::vector<uint8_t>,8>b;b[under_owner109].assign(g_ui->outgoing.begin(),g_ui->outgoing.end());g_ui->outgoing.clear();net_apply_all(b);}net_step();
}
static std::string under_text109(){
 std::string result;const auto&bytes=g_ui->st.eud95.text_bytes96[under_owner109];
 for(unsigned line=0;line<13;++line){auto first=bytes.begin()+line*218,last=std::find(first,first+218,uint8_t(0));for(auto i=first;i!=last;++i)if(*i>=32)result+=char(*i);result+='\n';}return result;
}
static std::string under_clean109(const a_string& text){std::string result;for(unsigned char c:text)if(c>=32)result+=char(c);return result;}
int main(int argc,char**argv){try{
 std::cout<<std::unitbuf;need89(argc==6,"Usage CORE MAP TIMING FRAMES SCRIPT(qn|q|idle)");
 const unsigned timing=std::atoi(argv[3]);const int requested=std::atoi(argv[4]);const std::string script=argv[5];need89(script=="qn"||script=="q"||script=="idle","Unknown control script");
 core89(argv[1]);close_game();open_archive(3,argv[2]);const auto chk=read_asset(3,"staredit/scenario.chk");const auto owners=owner_bytes89(chk,"OWNR"),side=owner_bytes89(chk,"SIDE");int races[8]{},controllers[8]{},humans=0;
 for(int p=0;p<8;++p){races[p]=side[p]<3?side[p]:1;if(owners[p]==6||owners[p]==2){controllers[p]=1;++humans;}else if(owners[p]==5||owners[p]==1)controllers[p]=2;}
 need89(owners[0]==6&&humans>1,"Expected authored multiplayer P1 slot");
 configured_init(640,480,0,races,controllers,2,true,false,true,nullptr,false,false,true,nullptr,nullptr,0,timing,24,0);
 need89(g_campaign&&!g_campaign->melee_ai&&net_active,"Original map did not enter authored multiplayer UMS");need89(g_ui->st.eud95.timing_profile99==timing,"Timing profile mismatch");
 bool menu=false,tutorial=false,qHeld=false,qReleased=false,nHeld=false,nReleased=false,tutorialDismissed=false,easy=false,round=false,skipText=false,recallIssued=false,recalled=false,selectionCleared=false;uint32_t assignedNative=0;int assignedType=-1;
 int qFrame=-1,lastQFrame=-1,qPresses=0,nFrame=-1,tutorialFrame=-1,dismissFrame=-1,roundFrame=-1,peak=all89(),initial=all89(),saveFrame=0,compareFrame=0;std::string prior;
 std::vector<uint64_t> hashes;std::vector<uint8_t> saved,savedWorld,comparison;const int checkpoint=720,target=960;
 for(int i=0;i<requested&&!g_ui->outcome;++i){
  const int f=g_ui->st.current_frame;
  const auto currentText=under_text109();
  const bool nextQ=(qPresses==0&&f==240)||(qPresses==1&&currentText.find("(Easy) Level ?")!=std::string::npos)||(qPresses==2&&currentText.find("Please select a game speed")!=std::string::npos&&currentText.find("[Q Key] X1 Speed")!=std::string::npos)||(qPresses==3&&currentText.find("[Q Key] X1 Speed ?")!=std::string::npos);
  if(script!="idle"&&nextQ&&(qPresses==0||f>=lastQFrame+64)&&f%4==0){need89(menu,"Difficulty menu absent before Q");g_ui->cmds.eud_key95('Q',true);if(qFrame<0)qFrame=f;lastQFrame=f;++qPresses;std::cout<<"INPUT frame="<<f<<" Q down pulse="<<qPresses<<"\n";}
  if(lastQFrame>=0&&f==lastQFrame+32){g_ui->cmds.eud_key95('Q',false);std::cout<<"INPUT frame="<<f<<" Q up\n";}
  if(script=="qn"&&tutorial&&nFrame<0&&f>=lastQFrame+64&&f%4==0){g_ui->cmds.eud_key95('N',true);nFrame=f;std::cout<<"INPUT frame="<<f<<" N down\n";}
  if(nFrame>=0&&f==nFrame+32){g_ui->cmds.eud_key95('N',false);std::cout<<"INPUT frame="<<f<<" N up\n";}
  if(script=="qn"&&nReleased&&f==632){uint32_t ignored=0;g_ui->cmds.select(&ignored,0);std::cout<<"INPUT frame="<<f<<" clear selection\n";}
  if(script=="qn"&&nReleased&&f==640){const auto&group=g_ui->current_action_state.control_groups[0][1];need89(!group.empty(),"Map-authored group1 empty");auto*u=g_ui->get_unit(group[0]);need89(u&&u->owner==0,"Map-authored group1 is not a live P1 unit");assignedNative=group[0].raw_value;assignedType=int(u->unit_type->id);g_ui->recall_group(1);need89(g_ui->current_selection.size()==1&&g_ui->current_selection[0].raw_value==assignedNative,"Actual UI group recall did not project authored unit");recallIssued=true;std::cout<<"INPUT frame="<<f<<" recall group1 native="<<assignedNative<<" type="<<assignedType<<"\n";}
  under_tick109();hashes.push_back(sync89());peak=std::max(peak,all89());const auto text=under_text109();const int now=g_ui->st.current_frame;
  if(text.find("[Q Key] (Easy) Level")!=std::string::npos&&text.find("Please select the level")!=std::string::npos)menu=true;
  const bool tutorialNow=text.find("View Tutorial")!=std::string::npos&&text.find("Y Key/N Key")!=std::string::npos;
  if(tutorialNow&&!tutorial){tutorial=true;tutorialFrame=now;}
  qHeld=qHeld||g_ui->st.eud_keys95[0]['Q'];nHeld=nHeld||g_ui->st.eud_keys95[0]['N'];
  qReleased=qReleased||(qHeld&&now>qFrame+32&&!g_ui->st.eud_keys95[0]['Q']);nReleased=nReleased||(nHeld&&now>nFrame+32&&!g_ui->st.eud_keys95[0]['N']);
  if(nHeld&&text.find("You skipped the tutorial")!=std::string::npos)skipText=true;
  if(script=="qn"&&now>=636&&now<640&&g_ui->current_action_state.selection[0].empty())selectionCleared=true;
  if(recallIssued&&now>=644){const auto&sel=g_ui->current_action_state.selection[0];if(sel.size()==1&&g_ui->get_unit_id(sel[0]).raw_value==assignedNative)recalled=true;}
  if(nHeld&&tutorial&&!tutorialNow&&!tutorialDismissed){tutorialDismissed=true;dismissFrame=now;}
  const auto&b=g_campaign->scenario_boards[0];const auto label=under_clean109(g_campaign->eud96_live_text96(b.text));easy=easy||label.find("Level:Easy")!=std::string::npos;
  if(text.find("Round 1")!=std::string::npos&&!round){round=true;roundFrame=now;}
  if(text!=prior&&(now%24==0||tutorialNow||round)){std::cout<<"TEXT frame="<<now<<" "<<json89(text)<<"\n";prior=text;}
  if(now%120==0)std::cout<<"STATE frame="<<now<<" units="<<all89()<<" minerals="<<g_ui->st.current_minerals[0]<<" HT="<<count89(UnitTypes::Protoss_High_Templar,0)<<" board="<<json89(label)<<"\n";
  if(now==checkpoint){saved=net_save();savedWorld=world_bytes89();saveFrame=now;}
  if(now==target){comparison=world_bytes89();compareFrame=now;}
 }
 const int frames=g_ui->st.current_frame,finalUnits=all89(),outcome=g_ui->outcome;const auto stats=g_ui->st.eud95;const auto aiError=g_campaign->ai_error;const int fallbacks=g_ui->eud96_graphics_fallbacks96;render89();const auto finalWorld=world_bytes89();const auto replay=native_replay::save();bool saveVerified=false,replayVerified=false;
 if(!saved.empty()&&!comparison.empty()){
  net_restore(saved);compare_world89(savedWorld,"UnderTower immediate checkpoint restore diverged");need89(g_ui->st.current_frame==saveFrame&&g_ui->st.eud95.timing_profile99==timing,"UnderTower checkpoint metadata changed");while(g_ui->st.current_frame<compareFrame&&!g_ui->outcome)under_tick109();compare_world89(comparison,"UnderTower checkpoint continuation diverged");saveVerified=true;
  need89(!replay.empty(),"UnderTower replay missing");native_replay::open(replay.data(),replay.size());for(int i=0;i<frames;++i){native_step();if(sync89()!=hashes[i]){std::cerr<<"REPLAY mismatch frame="<<i+1<<"\n";need89(false,"UnderTower replay frame diverged");}}compare_world89(finalWorld,"UnderTower replay final world diverged");replayVerified=true;
 }
 const bool accepted=script=="qn"&&menu&&qHeld&&qReleased&&tutorial&&nHeld&&nReleased&&tutorialDismissed&&skipText&&easy&&selectionCleared&&recalled&&saveVerified&&replayVerified&&!outcome&&fallbacks==0&&aiError.empty()&&stats.recovered109==0;
 std::cout<<"RESULT {\"engineVersion\":"<<native_replay::ENGINE<<",\"script\":"<<json89(script)<<",\"timingProfile\":"<<timing<<",\"authoredMultiplayer\":true,\"humanPlayers\":"<<humans<<",\"eudEnabled\":"<<(g_ui->game_st.eud_enabled95?"true":"false")<<",\"frames\":"<<frames<<",\"difficultyMenu\":"<<menu<<",\"qFrame\":"<<qFrame<<",\"qPresses\":"<<qPresses<<",\"qHeld\":"<<qHeld<<",\"qReleased\":"<<qReleased<<",\"tutorialMenu\":"<<tutorial<<",\"tutorialFrame\":"<<tutorialFrame<<",\"nFrame\":"<<nFrame<<",\"nHeld\":"<<nHeld<<",\"nReleased\":"<<nReleased<<",\"tutorialDismissed\":"<<tutorialDismissed<<",\"dismissFrame\":"<<dismissFrame<<",\"easyLeaderboard\":"<<easy<<",\"roundOneText\":"<<round<<",\"roundFrame\":"<<roundFrame<<",\"skipTextVerified\":"<<skipText<<",\"selectionCleared\":"<<selectionCleared<<",\"authoredGroupRecallVerified\":"<<recalled<<",\"authoredGroupUnitType\":"<<assignedType<<",\"initialUnits\":"<<initial<<",\"peakUnits\":"<<peak<<",\"finalUnits\":"<<finalUnits<<",\"outcome\":"<<outcome<<",\"saveFrame\":"<<saveFrame<<",\"comparisonFrame\":"<<compareFrame<<",\"saveContinuationVerified\":"<<saveVerified<<",\"replayVerified\":"<<replayVerified<<",\"recoveredOperations\":"<<stats.recovered109<<",\"wireframeFallbacks\":"<<fallbacks<<",\"aiError\":"<<json89(aiError)<<",\"boundedCompatibilityPassed\":"<<accepted<<",\"fullPlaythrough\":false}\n";close_game();return 0;
 }catch(const std::exception&e){std::cerr<<"FAIL: "<<e.what()<<"\n";
 if(g_ui&&g_campaign){const auto&st=g_ui->st.eud95;std::cout<<"FAULT current="<<std::hex<<st.current<<" cp="<<st.cp<<std::dec<<"\n";if(const auto*p=g_campaign->eud95_blob(st.current,2408)){for(unsigned i=0;i<16;++i){std::cout<<"COND "<<i<<std::hex;for(unsigned j=0;j<20;j+=4)std::cout<<' '<<g_campaign->eud95_le(p+8+i*20+j);std::cout<<std::dec<<"\n";}for(unsigned i=0;i<64;++i){std::cout<<"ACT "<<i<<std::hex;for(unsigned j=0;j<32;j+=4)std::cout<<' '<<g_campaign->eud95_le(p+328+i*32+j);std::cout<<std::dec<<"\n";}}}
 std::cout<<"RESULT {\"engineVersion\":"<<native_replay::ENGINE<<",\"failed\":true,\"frame\":"<<(g_ui?g_ui->st.current_frame:-1)<<",\"error\":"<<json89(e.what())<<"}\n";return 1;}}
