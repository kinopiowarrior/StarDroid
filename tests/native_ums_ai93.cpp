// Production-runtime tests for stock town opcodes and paid Zerg defenses.
#define main integration89_main
#include "native_ums_integration89.cpp"
#undef main
static std::vector<uint8_t> world93(){auto b=world_bytes89();native_save::Codec c(false,b,g_ui->st);c.fields(g_campaign->extra_towns,g_campaign->wide_placement);return b;}
static void compare93(const std::vector<uint8_t>& expected,const char* why){need89(world93()==expected,why);}
static void init93(const char* map,int race=0){
 close_game();open_archive(3,map);int races[8]={1,race},slots[8]={1,2};configured_init(640,480,0,races,slots,1,true,true,false);
 g_ui->competitive=false;g_ui->rep_on=false;g_campaign->threads.clear();g_campaign->spawned.clear();g_campaign->extra_towns={};g_campaign->wide_placement={};
 g_campaign->towns={};auto& a=g_campaign->towns[1];a.active=true;a.center=g_campaign->ai_depots(1).front()->position;
}
static void script93(std::initializer_list<uint8_t> code,int town=0){
 auto& b=g_campaign->scripts[0];b.assign({uint8_t(code.size()+4),0,0,0});b.insert(b.end(),code.begin(),code.end());
 campaign_ai::thread t;t.owner=1;t.pc=4;t.town_index=town;t.pos=g_campaign->ai_town(1,town).center;t.id=0x33395453;g_campaign->ai_run(t);
 need89(g_campaign->ai_error.empty(),g_campaign->ai_error.c_str());
}
static void tick93(int n){for(int f=0;f<n;f++){g_ui->state_functions::next_frame();g_campaign->ai_tick();}}
static void creep93(const char* map){
 init93(map);g_campaign->melee_ai=false;g_ui->st.current_minerals[1]=5000;
 // Use the same terrain and saved unit state for both modes.
 tick93(96);auto original=g_campaign->scripts[0];auto saved=save_game();xy sites[2];
 for(int mode=0;mode<2;mode++){
  if(mode){g_campaign->scripts[0]=original;restore_game(saved);}
  script93({67,uint8_t(mode?4:3),36});need89(g_campaign->wide_placement[1]==bool(mode),"creep mode did not set controller placement policy");
  need89(g_campaign->ai_produce(1,143),"creep mode could not order a legal Creep Colony");unit_t* builder=nullptr;
  for(auto* u:ptr(g_ui->st.player_units[1]))if(g_ui->ut_worker(u)&&!u->build_queue.empty()&&int(u->build_queue.front()->id)==143)builder=u;
  need89(builder,"Colony build action did not reserve a Drone");sites[mode]=builder->order_target.pos;for(auto& order:builder->order_queue)if(order.order_type->id==Orders::DroneStartBuild)sites[mode]=order.target.position;
  auto distance=g_ui->xy_length(sites[mode]-g_campaign->towns[1].center);std::cout<<"CREEP mode="<<(mode?4:3)<<" distance="<<distance<<" site="<<sites[mode].x<<","<<sites[mode].y<<"\n";
 }
 need89(sites[0]!=sites[1],"creep3 and creep4 selected identical placement despite open creep perimeter");
 need89(g_ui->xy_length(sites[1]-g_campaign->towns[1].center)>g_ui->xy_length(sites[0]-g_campaign->towns[1].center),"creep4 did not spread placement outward");
 auto before=world93();auto snapshot=save_game();g_campaign->wide_placement[1]=false;restore_game(snapshot);
 need89(g_campaign->wide_placement[1]&&world93()==before,"creep controller mode changed across save restore");
 std::cout<<"PASS real creep3/4 bytecode selects distinct compact/perimeter legal colony sites\n";
}
static void expand93(const char* map){
 for(int race:{0,1,2}){
  init93(map,race);g_campaign->melee_ai=false;g_ui->st.current_minerals[1]=g_ui->st.current_gas[1]=5000;
  int depot=race==0?131:race==1?106:154;
  auto& b=g_campaign->scripts[0];b={25,0,0,0,5,1,9,0,36,3,6,1,uint8_t(depot),0,100,9,1,uint8_t(depot),0,59,2,67,4,36,36};
  campaign_ai::thread t;t.owner=1;t.pc=4;t.pos=g_campaign->towns[1].center;t.id=0x33395845;g_campaign->ai_run(t);
  need89(g_campaign->ai_error.empty()&&t.done,"expand opcode failed to continue parent script");
  need89(g_campaign->extra_towns[1].size()==1&&g_campaign->spawned.size()==1,"expand did not create a separate town/thread");
  auto site=g_campaign->extra_towns[1][0].center;need89(g_ui->xy_length(site-g_campaign->towns[1].center)>512,"expand reused main base location");
  need89(g_campaign->spawned[0].town_index==1,"Expansion child lost town identity");
  auto before=world93();auto saved=save_game();int startFrame=g_ui->st.current_frame;
  bool completed=false;for(int f=0;f<6000;f++){
   tick93(1);auto& a=g_campaign->extra_towns[1][0];
   if(!a.pending&&a.old_peons==0&&g_campaign->wide_placement[1]){completed=true;break;}
  }
  if(!completed)std::cout<<"EXPAND_DEBUG race="<<race<<" pending="<<g_campaign->extra_towns[1][0].pending<<" peons="<<g_campaign->extra_towns[1][0].old_peons<<" bases="<<g_campaign->ai_depots(1).size()<<" error="<<g_campaign->ai_error<<"\n";
  need89(completed,"Expansion depot/wait_build/get_oldpeons did not complete");
  need89(g_campaign->ai_depots(1).size()==2,"Expansion did not construct exactly one paid second depot");
  {campaign_ai::town_scope scope(*g_campaign,1,1);need89(g_campaign->ai_build_count(1,depot,true)==1,"Local depot count includes main base");}
  auto& a=g_campaign->extra_towns[1][0];need89(a.workers.size()>=2,"get_oldpeons did not transfer two surviving workers");
  for(auto id:a.workers)if(auto* u=g_ui->get_unit(id))need89(g_campaign->ai_unit_town(1,u)==1,"Transferred worker was reclaimed by main town");
  int mainBuild=g_campaign->towns[1].built;tick93(240);need89(g_campaign->towns[1].built==mainBuild,"Main town duplicated the expansion build request");
  int elapsed=g_ui->st.current_frame-startFrame;auto expected=world93();restore_game(saved);
  need89(world93()==before,"Pending expansion town/thread/worker/save changed on restore");tick93(elapsed);
  need89(world93()==expected,"Expansion build and worker transfer continuation diverged after save restore");
  std::cout<<"PASS expansion race="<<race<<" frame="<<g_ui->st.current_frame<<" site="<<site.x<<","<<site.y<<" workers="<<g_campaign->extra_towns[1][0].workers.size()<<" separate build/wait counts, paid depot and existing-worker transfer\n";
 }
}
static void defenses93(const char* map){
 init93(map);g_campaign->melee_ai=true;g_campaign->ai_clock=2400;
 // Normal opening economy: no granted resources, production or completion cheats.
 need89(g_ui->st.current_minerals[1]==50&&g_ui->st.current_gas[1]==0,"Defense test must begin with normal economy");
 int firstSunken=-1,firstSpore=-1;for(int f=0;f<24000;f++){
  tick93(1);
  if(firstSunken<0&&g_campaign->ai_count(1,146,true))firstSunken=f;
  if(firstSpore<0&&g_campaign->ai_count(1,144,true))firstSpore=f;
  if(firstSunken>=0&&firstSpore>=0)break;
 }
 std::cout<<"DEFENSE_DEBUG sunken="<<firstSunken<<" spore="<<firstSpore<<" minerals="<<g_ui->st.current_minerals[1]<<" gas="<<g_ui->st.current_gas[1]<<" drones="<<g_campaign->ai_count(1,41)<<" creep="<<g_campaign->ai_count(1,143)<<" built="<<g_campaign->towns[1].built<<"\n";
 need89(firstSunken>=0&&firstSpore>=0,"Zerg normal economy failed to build Sunken and Spore defenses");
 need89(g_ui->st.total_minerals_gathered[1]>0,"Zerg defenses were not funded by mining");
 auto snapshot=save_game();tick93(480);auto expected=world93();restore_game(snapshot);tick93(480);
 need89(world93()==expected,"Zerg colony/economy continuation diverged after save restore");
 std::cout<<"PASS Zerg paid Creep Colony construction and Sunken/Spore morphs from a normal four-Drone economy\n";
}
static void other_defenses93(const char* map){
 for(int race:{1,2}){
  init93(map,race);g_campaign->ai_clock=2400;int type=race==1?125:162,first=-1;
  for(int f=0;f<24000;f++){tick93(1);if(g_campaign->ai_count(1,type,true)){first=f;break;}}
  need89(first>=0,"Terran/Protoss defense construction regressed");
  std::cout<<"PASS existing defense race="<<race<<" type="<<type<<" frame="<<first<<" normal economy\n";
 }
}
static void corpus_ai93(const std::string& map,int requested){
 close_game();open_archive(3,map);auto chk=read_asset(3,"staredit/scenario.chk");auto owners=owner_bytes89(chk,"OWNR"),side=owner_bytes89(chk,"SIDE");
 int local=-1,races[8]{},controllers[8]{};for(int i=0;i<8;i++){races[i]=side[i]<3?side[i]:1;if(owners[i]==6||owners[i]==2){if(local<0){local=i;controllers[i]=1;}}else if(owners[i]==5||owners[i]==1)controllers[i]=2;}
 need89(local>=0,"Corpus map has no playable human slot");
 // This competitive scenario legitimately wins immediately when its opposing
 // force has no human. Retain an idle opponent to exercise its actual runtime.
 bool idleOpponent=map.find("Temple Siege v1.4.scx")!=std::string::npos;
 if(idleOpponent){auto forces=owner_bytes89(chk,"FORC");bool added=false;for(int i=0;i<8;i++)if((owners[i]==6||owners[i]==2)&&forces[i]!=forces[local]){controllers[i]=1;added=true;break;}need89(added,"Temple Siege corpus setup lacks an opposing human force");}
 // Optional corpus setup for multiplayer-only scenarios. Keep real map human
 // slots occupied with idle peers rather than declaring an instant no-opponent
 // victory/draw. This is bounded simulation, not automated human gameplay.
 bool keepHumans=std::getenv("UMS90_KEEP_HUMANS")&&std::string(std::getenv("UMS90_KEEP_HUMANS"))=="1";
 int idleHumanPeers=0;
 if(keepHumans){for(int i=0;i<8;i++)if(owners[i]==6||owners[i]==2){controllers[i]=1;if(i!=local)++idleHumanPeers;}if(idleHumanPeers)idleOpponent=true;}
 configured_init(640,480,local,races,controllers,2,true,false,idleOpponent,nullptr,false,false,true);
 need89(g_campaign&&!g_campaign->melee_ai,"Corpus map was not launched as UMS");
 const int initial=all89();int peak=initial,advances=0;uint64_t initialHash=native_save::hash(world93());std::vector<uint8_t> saved,savedWorld,expected;int saveFrame=-1,finishFrame=-1;bool roundtrip=false;
 CorpusInput89 inputs;inputs.eclectic=map.find("EclecticDefense_v1.scx")!=std::string::npos;
 CorpusInput89 savedInputs;
 auto advance=[&]{if(idleOpponent){if(g_ui->st.current_frame%4==0){std::array<std::vector<uint8_t>,8> batch;net_apply_all(batch);}net_step();}else native_step();};
 for(int i=0;i<requested&&!g_ui->outcome;i++){
  int before=g_ui->st.current_frame;inputs.step(before,local);advance();if(g_ui->st.current_frame>before)advances++;
  peak=std::max(peak,all89());if(i%240==0)render89();
  if(g_ui->st.current_frame==240&&!roundtrip){saved=idleOpponent?net_save():save_game();savedWorld=world93();savedInputs=inputs;saveFrame=240;roundtrip=true;}
  if(g_ui->st.current_frame==720&&finishFrame<0){expected=world93();finishFrame=720;}
 }
 int frames=g_ui->st.current_frame,outcome=g_ui->outcome,finalUnits=all89(),threads=g_campaign->threads.size(),triggerCount=g_ui->game_st.triggers.size();
 std::string aiError=g_campaign->ai_error;bool changed=native_save::hash(world93())!=initialHash;
 auto finalWorld=world93();auto finalSnapshot=idleOpponent?net_save():save_game();
 capture89();
 need89(advances==requested||outcome,"Real UMS map stopped advancing without an outcome");
 if(saved.size()&&finishFrame==720){if(idleOpponent)net_restore(saved);else restore_game(saved);compare93(savedWorld,"Real UMS map snapshot differs immediately after restore");auto continuation=savedInputs;for(int guard=0;guard<720&&g_ui->st.current_frame<720&&!g_ui->outcome;guard++){continuation.step(g_ui->st.current_frame,local);advance();}compare93(expected,"Real UMS map save continuation diverged");}
 if(idleOpponent)net_restore(finalSnapshot);else restore_game(finalSnapshot);compare93(finalWorld,"Final map AI state changed on restore");
 need89(aiError.empty(),"Real UMS map AI script reported an error");
 if(inputs.eclectic&&frames>=4800){need89(inputs.difficulty&&inputs.faction,"Eclectic Defense ordinary selection commands failed to enter gameplay");need89(inputs.peakMarines>0,"Eclectic Defense Marine production did not run");}
 std::cout<<"RESULT {\"map\":"<<json89(map)<<",\"frames\":"<<frames<<",\"requestedFrames\":"<<requested<<",\"localPlayer\":"<<local<<",\"idleOpposingHuman\":"<<(idleOpponent?"true":"false")<<",\"keepHumanSlots\":"<<(keepHumans?"true":"false")<<",\"idleHumanPeers\":"<<idleHumanPeers<<",\"initialUnits\":"<<initial<<",\"peakUnits\":"<<peak<<",\"finalUnits\":"<<finalUnits<<",\"triggers\":"<<triggerCount<<",\"aiThreads\":"<<threads<<",\"aiError\":"<<json89(aiError)<<",\"outcome\":"<<outcome<<",\"worldAdvanced\":"<<(changed?"true":"false")<<",\"saveContinuationVerified\":"<<(saved.size()&&finishFrame==720?"true":"false")<<",\"scriptedPlayerCommands\":"<<inputs.commands<<",\"difficultySelected\":"<<(inputs.difficulty?"true":"false")<<",\"factionSelected\":"<<(inputs.faction?"true":"false")<<",\"peakProducedMarines\":"<<inputs.peakMarines<<",\"fullPlaythrough\":false}\n";
}
int main(int argc,char**argv){try{std::cout.setf(std::ios::unitbuf);need89(argc>=3,"CORE_DATA MAP [creep|expand|defense]");core89(argv[1]);std::string mode=argc>3?argv[3]:"all";
 if(mode=="corpus") {
  corpus_ai93(argv[2],argc>4?std::stoi(argv[4]):18000);
  std::cout<<"AI_STATUS\n"<<g_campaign->ai_status();
  for(int p=0;p<8;p++)if(g_campaign->towns[p].active)std::cout<<"AI_TOWNS owner="<<p<<" extra="<<g_campaign->extra_towns[p].size()<<" wide="<<g_campaign->wide_placement[p]<<"\n";
  for(auto& t:g_campaign->threads)std::cout<<"AI_THREAD owner="<<t.owner<<" id="<<t.id<<" town="<<t.town_index<<" pc="<<t.pc<<" wake="<<t.wake<<" done="<<t.done<<"\n";
 }
 if(mode=="all"||mode=="creep")creep93(argv[2]);if(mode=="all"||mode=="expand")expand93(argv[2]);if(mode=="all"||mode=="defense")defenses93(argv[2]);if(mode=="all"||mode=="other-defenses")other_defenses93(argv[2]);
 close_game();std::cout<<"PASS "<<checks89<<" AI93 checks\n";return 0;}catch(const std::exception&e){std::cerr<<"FAIL "<<e.what()<<"\n";return 1;}}
