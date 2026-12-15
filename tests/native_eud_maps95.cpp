// Original-map EUD input, save, replay and viewpoint regressions.
// Test inputs are caller-owned unchanged MPQ archives, never modified fixtures.
#define main ums_integration89_unused_main
#include "native_ums_integration89.cpp"
#undef main
#include <tuple>

static int checks95=0;
static void require95(bool value,const char* why){++checks95;need89(value,why);}
static int local95=0;
static void load95(const std::string& map,int viewpoint=-1,bool network=true,int width=640,int height=480){
 close_game();open_archive(3,map);auto chk=read_asset(3,"staredit/scenario.chk");
 auto owners=owner_bytes89(chk,"OWNR"),side=owner_bytes89(chk,"SIDE");
 int races[8]{},controllers[8]{};local95=-1;int humans=0;
 for(int p=0;p<8;p++){
  races[p]=side[p]<3?side[p]:1;
  if(owners[p]==6||owners[p]==2){controllers[p]=1;++humans;if(local95<0)local95=p;}
  else if(owners[p]==5||owners[p]==1)controllers[p]=2;
 }
 if(viewpoint>=0){require95(viewpoint<8&&controllers[viewpoint]==1,"Requested EUD viewpoint is not a human slot");local95=viewpoint;}
 require95(local95>=0,"EUD corpus map has no human slot");
 configured_init(width,height,local95,races,controllers,2,true,false,network&&humans>1,nullptr,false,false,true);
 require95(g_campaign&&!g_campaign->melee_ai,"EUD corpus map is not running its scenario");
 require95(g_ui->game_st.eud_enabled95,"Original EUD map was not recognized");
}
static void apply_pending95(){
 auto pending=std::move(g_ui->outgoing);g_ui->outgoing.clear();
 if(!pending.empty()){net_validate(pending.data(),pending.size());g_ui->apply_commands(local95,pending.data(),pending.size());}
}
static uint32_t address95(const trigger::condition& c){return 0x58a364u+uint32_t(c.group)*4u+uint32_t(c.unit_id)*48u;}
static int key95(const trigger::condition& c){
 uint32_t a=address95(c),value=uint32_t(c.count_n);
 if(a<0x596a18u||a>=0x596b18u||c.num_n!=10)return -1;
 int key=-1;for(int i=0;i<4;i++)if((value>>(i*8))&255u){if(((value>>(i*8))&255u)!=1||key!=-1)return -1;key=int(a-0x596a18u)+i;}
 return key;
}
static void controls95(const std::string& map){
 load95(map);std::set<std::tuple<int,int,int>> seen;int tested=0,camera=0;
 for(const auto& t:g_ui->game_st.triggers)for(const auto& c:t.conditions){
  if(!c.type)break;if(c.type!=15||c.flags&2)continue;
  int key=key95(c);if(key<0)continue;
  if(!seen.emplace(c.group,c.unit_id,c.count_n).second)continue;
  command(40,0,0,0,0);apply_pending95();
  require95(!g_ui->test_trigger_condition(c,local95),"Original EUD key condition is true without a held key");
  command(38,key,1,0,0);apply_pending95();
  require95(g_ui->st.eud_keys95[local95][key]==1,"EUD input command failed to retain the real key edge");
  require95(g_ui->test_trigger_condition(c,local95),"Original EUD key condition did not read the production key command");
  command(38,key,0,0,0);apply_pending95();
  require95(!g_ui->test_trigger_condition(c,local95),"Original EUD key condition remained true after release");
  command(39,key,0,0,0);apply_pending95();
  require95(g_ui->test_trigger_condition(c,local95),"Original EUD key condition did not read the touch pulse");
  command(40,0,0,0,0);apply_pending95();
  require95(!g_ui->test_trigger_condition(c,local95),"Focus/reset command failed to clear original-map key condition");++tested;
 }
 for(const auto& t:g_ui->game_st.triggers)for(const auto& c:t.conditions){
  if(!c.type)break;if(c.type!=15||c.flags&2)continue;auto address=address95(c);
  if(address!=0x628448u&&address!=0x628470u)continue;
  require95(c.num_n==10,"Unexpected original camera comparison");
  // Camera commands carry classic logical coordinates. Physical viewport
  // projection and same-pass CenterView are tested by the authored chains.
  auto pos=g_ui->st.eud_cameras95[local95];if(address==0x628448u)pos.x=c.count_n;else pos.y=c.count_n;
  g_ui->cmds.eud_camera95(pos);apply_pending95();
  require95(g_ui->test_trigger_condition(c,local95),"Original camera EUD did not read its synchronized logical position");
  if(address==0x628448u)pos.x+=8;else pos.y+=8;
  g_ui->cmds.eud_camera95(pos);apply_pending95();
  require95(!g_ui->test_trigger_condition(c,local95),"Original camera EUD accepted the wrong synchronized coordinate");++camera;
 }
 require95(tested>0,"Control regression did not find an authored key condition");
 std::cout<<"RESULT {\"controlChecks\":"<<checks95<<",\"authoredKeyConditions\":"<<tested<<",\"authoredCameraConditions\":"<<camera<<",\"originalMapBytesUsed\":true}\n";
}
static void queued_tick95(){
 if(!net_active){native_step();return;}
 if(g_ui->st.current_frame%4==0){
  collect_eud_camera95();std::array<std::vector<uint8_t>,8> batch;
  batch[local95].assign(g_ui->outgoing.begin(),g_ui->outgoing.end());g_ui->outgoing.clear();net_apply_all(batch);
 }
 net_step();
}
static void ww2_camera95(const std::string& map){
 load95(map);const trigger* target=nullptr;
 for(const auto& t:g_ui->game_st.triggers){
  if(key95(t.conditions[0])!='W'||!t.enabled[local95])continue;
  if(t.actions[0].type==10){target=&t;break;}
 }
 require95(target!=nullptr,"Original WW2 W-key camera trigger is absent");
 auto location=g_ui->st.locations.at(target->actions[0].location-1).area;
 auto center=(location.from+location.to)/2;g_ui->center_on(center);auto expected=g_ui->screen_pos;
 g_ui->screen_pos={0,0};command(38,'W',1,0,0);
 for(int i=0;i<96&&!g_ui->outcome;i++)queued_tick95();
 require95(g_ui->screen_pos==expected,"Holding the original WW2 W key did not execute its authored camera action");
 command(38,'W',0,0,0);for(int i=0;i<4;i++)queued_tick95();
 std::cout<<"RESULT {\"ww2AuthoredCameraAction\":true,\"frame\":"<<g_ui->st.current_frame<<",\"checks\":"<<checks95<<"}\n";
}
static xy larva_camera95(const std::string& map,int width,int height){
 load95(map,-1,true,width,height);const trigger* keyTrigger=nullptr;const trigger* chain=nullptr;
 for(const auto& t:g_ui->game_st.triggers){
  if(key95(t.conditions[0])==18&&t.enabled[local95]&&t.actions[0].type==10)keyTrigger=&t;
  if(address95(t.conditions[0])==0x628448u&&t.conditions[0].count_n==1408&&t.actions[0].type==10)chain=&t;
 }
 require95(keyTrigger&&chain,"Original Larva Alt/camera chain is absent");
 require95(chain->actions[1].type==44&&chain->actions[1].extra_n==94&&chain->actions[1].num_n==20
     &&chain->actions[2].type==22&&chain->actions[2].extra_n==94,"Original Larva chain's twenty-Kakaru effect differs");
 const auto loc=g_ui->st.locations.at(chain->actions[0].location-1).area;const auto center=(loc.from+loc.to)/2;
 const xy expected(std::max(0,std::min(center.x-int(g_ui->view_width)/2,int(g_ui->game_st.map_width)-int(g_ui->view_width))),
                   std::max(0,std::min(center.y-int(g_ui->camera_height())/2,int(g_ui->game_st.map_height)-int(g_ui->camera_height()))));
 const xy logicalExpected(std::max(0,std::min(center.x-320,int(g_ui->game_st.map_width)-640))&~7,
                          std::max(0,std::min(center.y-200,int(g_ui->game_st.map_height)-400))&~7);
 const auto initialMarked=g_campaign->counted_deaths;std::set<uint32_t> scriptedKakaru;
 auto observeEffect=[&]{for(auto raw:g_campaign->counted_deaths){
  if(initialMarked.count(raw))continue;unit_id id{};id.raw_value=raw;
  if(!id.index())continue;auto* u=g_ui->st.units_container.try_get(id.index()-1);
  if(u&&g_ui->get_unit_id(u)==id&&u->owner==local95&&g_ui->unit_is(u,UnitTypes(94)))scriptedKakaru.insert(raw);
 }};
 std::vector<uint64_t> hashes;std::vector<uint8_t> checkpoint,expectedWorld;
 command(38,18,1,0,0);for(int i=0;i<2;i++){queued_tick95();hashes.push_back(sync89());observeEffect();}
 require95(scriptedKakaru.size()==20,"Alt did not run Larva's create/kill chain in the same trigger pass");
 require95(g_ui->screen_pos==expected,"Larva camera chain did not end at authored destination");
 require95(g_ui->st.eud_cameras95[local95]==logicalExpected,"Larva logical camera differs across physical viewport sizes");
 command(38,18,0,0,0);
 for(int i=2;i<120;i++){queued_tick95();hashes.push_back(sync89());observeEffect();if(g_ui->st.current_frame==20)checkpoint=net_save();}
 const int effect=int(scriptedKakaru.size());expectedWorld=world_bytes89();auto replay=native_replay::save();
 require95(!checkpoint.empty()&&!replay.empty(),"Larva authored control did not produce save/replay evidence");
 net_restore(checkpoint);while(g_ui->st.current_frame<120)queued_tick95();compare_world89(expectedWorld,"Larva camera-action save continuation differs");
 native_replay::open(replay.data(),replay.size());
 for(int i=0;i<120;i++){native_step();require95(sync89()==hashes[i],"Larva camera-action replay differs at a simulation frame");}
 std::cout<<"RESULT {\"larvaSamePassCameraChain\":true,\"viewportWidth\":"<<width<<",\"viewportHeight\":"<<height
  <<",\"samePassCreatedKilledUnits\":20,\"totalCreatedKilledUnits\":"<<effect<<",\"logicalCameraX\":"<<logicalExpected.x<<",\"logicalCameraY\":"<<logicalExpected.y
  <<",\"saveContinuationVerified\":true,\"replayVerified\":true,\"replayFrames\":120,\"checks\":"<<checks95<<"}\n";
 return logicalExpected;
}
static void smoke95(const std::string& map,int requested,bool requirePayload){
 load95(map);bool network=net_active;int initial=all89(),peak=initial;std::vector<uint64_t> hashes;std::vector<uint8_t> saved,at720;int savedAt=-1;
 std::set<uint32_t> observedUnits;int createdLiveUnits=0;uint64_t startupPayload=0;
 auto observeUnits=[&](bool initialScan){for(int p=0;p<12;p++)for(auto* u:ptr(g_ui->st.player_units[p])){
  if(u->map_owner||g_ui->unit_dying(u)||g_ui->unit_is(u,UnitTypes::Special_Map_Revealer))continue;
  if(observedUnits.insert(g_ui->get_unit_id(u).raw_value).second&&!initialScan)++createdLiveUnits;
 }};observeUnits(true);
 for(int i=0;i<requested&&!g_ui->outcome;i++){
  queued_tick95();hashes.push_back(sync89());peak=std::max(peak,all89());observeUnits(false);
  if(g_ui->st.current_frame<=2)startupPayload=g_ui->st.eud95.payload_executed;
  if(i%240==0)render89();
  if(g_ui->st.current_frame==240){saved=network?net_save():save_game();savedAt=240;}
  if(g_ui->st.current_frame==720)at720=world_bytes89();
 }
 int frames=g_ui->st.current_frame,outcome=g_ui->outcome,finalUnits=all89();
 const auto stats=g_ui->st.eud95;std::string aiError=g_campaign->ai_error;
 require95(frames==requested||outcome,"EUD map stopped progressing without an outcome");
 require95(stats.reads>0,"EUD map did not execute a virtual memory read");
 if(requirePayload){
  require95(stats.payload_executed>0,"Compiled EUD map did not execute its STR program");
  require95(createdLiveUnits>0,"Compiled map only executed bootstrap; no live gameplay unit was created");
  if(frames>=240)require95(stats.payload_executed>startupPayload,"Compiled map did not execute payload after its startup pass");
 }
 if(!aiError.empty())std::cerr<<"AI diagnostic: "<<aiError<<'\n';
 require95(aiError.empty(),"EUD map raised an AI error");
 auto replay=native_replay::save();bool saveVerified=false,replayVerified=false;
 if(!saved.empty()&&!at720.empty()){
  if(network)net_restore(saved);else restore_game(saved);require95(g_ui->st.current_frame==savedAt,"EUD checkpoint frame differs");
  while(g_ui->st.current_frame<720&&!g_ui->outcome)queued_tick95();
  compare_world89(at720,"Original EUD map save continuation diverged");saveVerified=true;
 }
 require95(!replay.empty(),"Original EUD map did not export a replay");
 native_replay::open(replay.data(),replay.size());
 for(int i=0;i<frames;i++){native_step();require95(sync89()==hashes[i],"Original EUD map replay diverged at a simulation frame");}
 replayVerified=true;
 std::cout<<"RESULT {\"frames\":"<<frames<<",\"requestedFrames\":"<<requested<<",\"outcome\":"<<outcome<<",\"initialUnits\":"<<initial<<",\"peakUnits\":"<<peak<<",\"finalUnits\":"<<finalUnits
  <<",\"eudReads\":"<<stats.reads<<",\"eudWrites\":"<<stats.writes<<",\"eudExecutedTriggers\":"<<stats.executed<<",\"eudPayloadTriggers\":"<<stats.payload_executed
  <<",\"createdLiveUnits\":"<<createdLiveUnits<<",\"payloadTriggersAfterStartup\":"<<(stats.payload_executed-startupPayload)
  <<",\"saveContinuationVerified\":"<<(saveVerified?"true":"false")<<",\"replayVerified\":"<<(replayVerified?"true":"false")<<",\"replayFrames\":"<<frames<<",\"checks\":"<<checks95<<",\"fullPlaythrough\":false}\n";
}
static std::vector<uint64_t> viewpoint95(const std::string& map,int local){
 load95(map,local);std::vector<uint64_t> hashes;
 for(int frame=0;frame<1200;frame+=4){
  std::array<std::vector<uint8_t>,8> batches;
  for(int p=0;p<2;p++){
   a_vector<uint8_t> output;bw_cmd cmd(output);
   if(frame==0)cmd.eud_camera95({p*128,p*64});
   if(frame==32&&p==0)cmd.eud_key95('W',true);
   if(frame==96&&p==0)cmd.eud_key95('W',false);
   if(frame==160&&p==1)cmd.eud_key95('E',true);
   if(frame==224&&p==1)cmd.eud_key95('E',false);
   batches[p].assign(output.begin(),output.end());
  }
  net_apply_all(batches);for(int i=0;i<4;i++){net_step();hashes.push_back(net_hash());}
 }
 return hashes;
}
static void error_dump95(){
 const char* prefix=std::getenv("STARDROID_EUD_DUMP95");if(!prefix||!*prefix||!g_ui||!g_campaign)return;
 try{
  const auto& e=g_ui->st.eud95;auto dump=[&](const char* suffix,const std::vector<uint8_t>& bytes){
   std::ofstream out(std::string(prefix)+suffix,std::ios::binary);out.write(reinterpret_cast<const char*>(bytes.data()),bytes.size());
  };dump("-strings.bin",e.strings);dump("-triggers.bin",e.triggers);
  std::ofstream out(std::string(prefix)+"-state.txt");out<<std::hex;
  out<<"frame "<<g_ui->st.current_frame<<" owner "<<e.owner<<" cp "<<e.cp<<" current "<<e.current<<" str_pointer "<<e.str_pointer<<"\n";
  for(unsigned owner=0;owner<8;owner++)out<<"owner "<<owner<<" head "<<e.heads[owner]<<" tail "<<e.tails[owner]<<"\n";
  for(const auto& item:g_campaign->eud95_read_shadow)out<<"readonly "<<item.first<<" original "<<item.second.first<<" current "<<item.second.second<<"\n";
  if(const auto* p=g_campaign->eud95_blob(e.current,2408)){
   out<<"node prev "<<g_campaign->eud95_le(p)<<" next "<<g_campaign->eud95_le(p+4)<<" flags "<<g_campaign->eud95_le(p+2376)<<" cursor "<<unsigned(p[2407])<<"\n";
   for(unsigned i=0;i<16;i++){out<<"condition "<<i;for(unsigned j=0;j<20;j+=4)out<<' '<<g_campaign->eud95_le(p+8+i*20+j);out<<"\n";}
   for(unsigned i=0;i<64;i++){out<<"action "<<i;for(unsigned j=0;j<32;j+=4)out<<' '<<g_campaign->eud95_le(p+328+i*32+j);out<<"\n";}
  }
 }catch(...){std::cerr<<"Diagnostic EUD dump could not be completed\n";}
}
int main(int argc,char**argv){try{
 std::cout.setf(std::ios::unitbuf);require95(argc>=4,"Usage: native-eud-maps95 CORE MAP smoke|payload|controls|ww2-camera|larva-camera|viewpoints [FRAMES]");
 core89(argv[1]);std::string map=argv[2],mode=argv[3];int frames=argc>4?std::stoi(argv[4]):6000;
 if(mode=="smoke"||mode=="payload")smoke95(map,frames,mode=="payload");
 else if(mode=="controls")controls95(map);
 else if(mode=="ww2-camera")ww2_camera95(map);
 else if(mode=="larva-camera"){auto a=larva_camera95(map,640,480),b=larva_camera95(map,1280,720);require95(a==b,"Larva canonical camera depends on viewport size");}
 else if(mode=="viewpoints"){auto first=viewpoint95(map,0),second=viewpoint95(map,1);require95(first==second,"Original WW2 EUD keys/cameras desynchronized by local viewpoint");std::cout<<"RESULT {\"viewpointFrames\":1200,\"viewpointIndependent\":true,\"checks\":"<<checks95<<"}\n";}
 else throw std::runtime_error("Unknown EUD map test mode");
 close_game();std::cout<<"PASS "<<checks95<<" original-map EUD checks\n";return 0;
}catch(const std::exception& e){error_dump95();std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}}
