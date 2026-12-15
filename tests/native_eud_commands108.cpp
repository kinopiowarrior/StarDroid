#include "retained108_commands.cpp"

static std::vector<uint8_t> selection108(std::initializer_list<unsigned> ids,unsigned op=9){std::vector<uint8_t> b{uint8_t(op),uint8_t(ids.size())};for(auto id:ids)word105(b,id);return b;}
static std::vector<uint8_t> train108(unsigned id,unsigned type=0){auto b=select105(id);b.push_back(31);word105(b,type);return b;}
static void append108(std::vector<uint8_t>& a,const std::vector<uint8_t>& b){a.insert(a.end(),b.begin(),b.end());}
static void run108(const std::vector<uint8_t>& b,bool authored=true,int owner=0){if(authored){stage105(owner,b);dispatch105();}else{std::vector<uint8_t> framed;for(size_t at=0;at<b.size();){unsigned op=b[at];size_t n=(op==9||op==10)?2+2*b.at(at+1):op==31?3:1;word105(framed,n);framed.insert(framed.end(),b.begin()+at,b.begin()+at+n);at+=n;}apply105(owner,framed);}}
static void fresh108(const std::string& map){load105(map);turn105();need105(g_ui->st.current_minerals[0]==1000&&g_ui->st.current_gas[0]==1000,"Production fixture resources differ");}
static std::vector<unit_t*> templars108(int owner,bool dark=false){std::vector<unit_t*> out;for(auto* u:ptr(g_ui->st.player_units[owner]))if(!g_ui->unit_dying(u)&&u->unit_type->id==(dark?UnitTypes::Protoss_Dark_Templar:UnitTypes::Protoss_High_Templar))out.push_back(u);return out;}
static void parser108(){
 using namespace eud_commands105;command_buffer q;decoded d;
 for(unsigned type=0;type<228;type++){q={};q.bytes[0]=31;q.bytes[1]=type;q.used=3;need105(decode(q,d)&&d.records.size()==1&&d.records[0].size==3,"Valid train unit WORD refused");}
 for(unsigned type:{228u,65535u}){q={};q.bytes[0]=31;q.bytes[1]=type;q.bytes[2]=type>>8;q.used=3;need105(!decode(q,d),"Invalid train unit WORD accepted");}
 q={};q.bytes[0]=31;for(unsigned n:{1u,2u}){q.used=n;need105(!decode(q,d),"Truncated train packet accepted");}
 for(unsigned op:{42u,90u}){q.bytes.fill(op);q.used=512;need105(decode(q,d)&&d.records.size()==512,"Full single-byte merge stream refused");}
 std::cout<<"PASS train WORD bounds, truncation and full-capacity merge packet grammar\n";
}
static void rejection108(const std::string& map){
 for(bool authored:{false,true}){
  fresh108(map);auto* barracks=find89(UnitTypes::Terran_Barracks,0);need105(barracks!=nullptr,"Missing barracks");auto packet=train108(classic105(barracks));
  for(int n=1;n<=5;n++){run108(packet,authored);need105(barracks->build_queue.size()==unsigned(n)&&g_ui->st.current_minerals[0]==1000-50*n,"Native train did not queue and charge exact resources");}
  run108(packet,authored);need105(barracks->build_queue.size()==5&&g_ui->st.current_minerals[0]==750,"Full queue charged or accepted sixth unit");
  fresh108(map);barracks=find89(UnitTypes::Terran_Barracks,0);g_ui->st.current_minerals[0]=49;run108(train108(classic105(barracks)),authored);need105(barracks->build_queue.empty()&&g_ui->st.current_minerals[0]==49,"Unaffordable training changed queue/resources");
  fresh108(map);barracks=find89(UnitTypes::Terran_Barracks,0);g_ui->st.supply_used[0][size_t(race_t::terran)]=g_ui->available_supply(0,size_t(race_t::terran));run108(train108(classic105(barracks)),authored);need105(barracks->build_queue.empty()&&g_ui->st.current_minerals[0]==1000,"Supply-blocked training was charged");
  for(auto type:{UnitTypes::Terran_Command_Center,UnitTypes::Protoss_High_Templar}){fresh108(map);run108(train108(classic105(find89(type,0))),authored);need105(g_ui->st.current_minerals[0]==1000,"Wrong selected producer was charged");}
  fresh108(map);run108(train108(classic105(find89(UnitTypes::Terran_Barracks,1))),authored);need105(find89(UnitTypes::Terran_Barracks,1)->build_queue.empty()&&g_ui->st.current_minerals[0]==1000&&g_ui->st.current_minerals[1]==1000,"Enemy producer was trained");
  run108(train108(0xffff),authored);need105(g_ui->current_action_state.selection[0].empty()&&g_ui->st.current_minerals[0]==1000,"Stale producer ID was trained");
  for(bool dark:{false,true}){fresh108(map);auto own=templars108(0,dark);auto b=selection108({classic105(own[0])});b.push_back(dark?90:42);run108(b,authored);need105(own[0]->order_type->id!=(dark?Orders::DarkArchonMeld:Orders::ArchonWarp),"One templar was ordered to merge");}
 }
 fresh108(map);auto packet=train108(classic105(find89(UnitTypes::Terran_Barracks,0)));auto own=templars108(0);append108(packet,selection108({classic105(own[0]),classic105(own[1])}));packet.push_back(42);
 for(const auto& malformed:std::vector<std::vector<uint8_t>>{{31},{31,0},{31,228,0},{31,255,255},{42,31,0}}){stage105(0,packet);stage105(1,malformed);const auto before=world_bytes89();bad105(dispatch105,"Malformed later owner train/merge accepted");compare_world89(before,"Malformed later owner partially trained/merged earlier owner");}
 std::cout<<"PASS ordinary/authored training refusal, resources, supply, full queue, owner/stale selection and all-owner atomic validation\n";
}
static void selection108_tests(const std::string& map){
 for(bool authored:{false,true})for(bool dark:{false,true})for(unsigned op:{9u,10u}){
  for(int mode=0;mode<6;mode++){
   fresh108(map);auto own=templars108(0,dark),enemy=templars108(1,dark);const unsigned a=classic105(own[0]),b=classic105(enemy[0]);auto originalOwn=own[0]->order_type,originalEnemy=enemy[0]->order_type;
   std::vector<uint8_t> packet;
   if(mode==0)packet=selection108({a,b},op);
   if(mode==1)packet=selection108({b,a},op);
   if(mode==2)packet=selection108({b},op);
   if(mode==3)packet=selection108({0xffff,b},op);
   if(mode==4){run108(selection108({a}),authored);packet=selection108({b},10);}
   if(mode==5){run108(selection108({b}),authored);packet=selection108({a},10);}
   run108(packet,authored);auto& s=g_ui->current_action_state.selection[0];need105(s.size()==((mode==1||mode==5)?2u:1u),"Classic additional-unit owner admission differs");need105(s[0]==((mode==0||mode==4)?own[0]:enemy[0]),"First accepted selection/foreign inspection differs");
   run108({uint8_t(dark?90:42)},authored);need105(own[0]->order_type==originalOwn&&enemy[0]->order_type==originalEnemy,"Mixed-owner merge changed a unit order");
  }
  fresh108(map);auto own=templars108(0,dark),enemy=templars108(1,dark);auto b=selection108({classic105(own[0]),classic105(enemy[0]),0xffff,classic105(own[1])},op);b.push_back(dark?90:42);auto enemyOrder=enemy[0]->order_type;run108(b,authored);need105(g_ui->current_action_state.selection[0].size()==2&&own[0]->order_target.unit==own[1]&&own[1]->order_target.unit==own[0]&&enemy[0]->order_type==enemyOrder,"Owned pair with interleaved enemy/stale IDs did not merge correctly");
 }
 for(bool authored:{false,true}){fresh108(map);std::vector<uint8_t> initial{9,11};unsigned last=0;for(int i=0;i<12;i++){auto* u=g_ui->create_initial_unit(g_ui->get_unit_type(UnitTypes::Terran_Marine),xy(128+i*96,1024),0);need105(u!=nullptr,"Cannot create selection-cap test unit");if(i<11)word105(initial,classic105(u));else last=classic105(u);}run108(initial,authored);auto before=g_ui->current_action_state.selection[0];need105(before.size()==11,"Selection-cap setup differs");run108(selection108({classic105(before[0]),last},10),authored);need105(std::equal(before.begin(),before.end(),g_ui->current_action_state.selection[0].begin(),g_ui->current_action_state.selection[0].end()),"ShiftSelect did not apply raw count cap before duplicate filtering");run108(selection108({last},10),authored);need105(g_ui->current_action_state.selection[0].size()==12,"Exact selection capacity refused");}
 std::cout<<"PASS retail Select/ShiftSelect accepted-count ownership, first enemy inspection, stale IDs and mixed pairs via ordinary/authored routes\n";
}
static std::vector<uint64_t> authored108(const std::string& map,int viewer,unsigned timing,bool network,bool input=true){
 load105(map,viewer,timing,network);constexpr int frames=768;std::vector<uint64_t> hashes;std::vector<uint8_t> pending,turnSave,working;const auto supply0=g_ui->st.supply_used[0][size_t(race_t::protoss)];
 auto schedule=[&](int frame){auto b=scheduled105(frame);if(!input)b={};return b;};
 auto advance=[&](int frame){if(network){if(frame%4==0)net_apply_all(schedule(frame));net_step();}else{apply105(0,schedule(frame)[0]);openbw_step();}};
 for(int frame=0;frame<frames;frame++){
  advance(frame);hashes.push_back(sync89());
  if(frame==4&&input){need105(g_ui->st.eud_command_buffers105[0].used==21,"Authored production batch not published");need105(find89(UnitTypes::Terran_Barracks,0)->build_queue.empty()&&g_ui->st.current_minerals[0]==1000,"Production batch executed during publishing pass");native_save::HostState host;pending=native_save::save(*g_ui,g_campaign,host);}
  if(frame==7&&network&&input){need105(g_ui->st.eud_command_buffers105[0].used==21,"Production batch dispatched before fourth-frame boundary");turnSave=net_save();}
  if(frame==(network?8:5)&&input){for(int p=0;p<(network?2:1);p++){auto* u=find89(UnitTypes::Terran_Barracks,p);need105(u->build_queue.size()==1&&u->build_queue.front()->id==UnitTypes::Terran_Marine&&g_ui->st.current_minerals[p]==950&&g_ui->st.current_gas[p]==1000,"Authored train did not execute native queue/cost behavior");need105(g_ui->st.eud_command_buffers105[p].used==0,"Authored batch stayed pending");}}
  if(frame==127&&input){native_save::HostState host;working=native_save::save(*g_ui,g_campaign,host);}
 }
 for(int p=0;p<(network?2:1);p++){
  need105(count89(UnitTypes::Terran_Marine,p)==(input?1:0)&&count89(UnitTypes::Protoss_Archon,p)==(input?1:0)&&count89(UnitTypes::Protoss_Dark_Archon,p)==(input?1:0),"Authored production did not complete real units");
  need105(count89(UnitTypes::Protoss_High_Templar,p)==(input?0:2)&&count89(UnitTypes::Protoss_Dark_Templar,p)==(input?0:2),"Merge did not consume real Templar pairs");
  if(input){need105(g_ui->st.supply_used[p][size_t(race_t::terran)]==fp1::integer(1)&&g_ui->st.supply_used[p][size_t(race_t::protoss)]==supply0,"Training/merge supply tracking differs");need105(g_ui->st.current_minerals[p]==950&&g_ui->st.current_gas[p]==1000&&find89(UnitTypes::Terran_Barracks,p)->build_queue.empty(),"Completed production queue/resources differ");for(auto type:{UnitTypes::Protoss_Archon,UnitTypes::Protoss_Dark_Archon})need105(find89(type,p)->order_type->id!=Orders::CompletingArchonSummon,"Merged unit is still stuck completing");}
 }
 if(!input)return hashes;
 const auto final=world_bytes89(),recording=native_replay::save();
 native_save::restore(*g_ui,g_campaign,pending);need105(g_ui->st.current_frame==5&&g_ui->st.eud_command_buffers105[0].used==21,"Pending production save lost packet");if(network)net_remaining=3;for(int f=5;f<frames;f++){advance(f);++saveFrames105;}compare_world89(final,"Pending production save continuation differs");
 if(network){net_restore(turnSave);for(int f=8;f<frames;f++){advance(f);++saveFrames105;}compare_world89(final,"Boundary production save continuation differs");}
 if(network)net_restore(working);else native_save::restore(*g_ui,g_campaign,working);for(int f=128;f<frames;f++){advance(f);++saveFrames105;}compare_world89(final,"In-progress train/merge save continuation differs");
 auto parsed=native_replay::parse(recording.data(),recording.size());unsigned actions=0;for(size_t at=0;at<parsed.actions.size();){data_loading::data_reader_le r(parsed.actions.data()+at,parsed.actions.data()+parsed.actions.size());r.get<int32_t>();unsigned n=r.get<uint8_t>();need105(n%7==0,"Production replay recorded derived command block");for(unsigned used=0;used<n;used+=7){r.get<uint8_t>();need105(r.get<uint8_t>()==213,"Train/merge commands duplicated in recording");for(unsigned k=0;k<5;k++)r.get<uint8_t>();++actions;}at+=5+n;}need105(actions==(network?4u:2u),"Production recording pointer action count differs");
 native_replay::open(recording.data(),recording.size());for(int f=0;f<frames;f++){native_step();need105(sync89()==hashes[f],"Production replay exact frame differs");++replayFrames105;}compare_world89(final,"Production replay final world differs");return hashes;
}
int main(int argc,char** argv){try{
 std::cout.setf(std::ios::unitbuf);need105(argc==4,"Usage commands108 DATA FIXTURES EXPECTED_ENGINE");need105(native_replay::ENGINE==std::stoul(argv[3]),"Wrong current engine provenance");core89(argv[1]);std::string dir=argv[2],inert=dir+"/eud105-commands-inert.scx",authored=dir+"/eud105-commands-authored.scx",production=dir+"/eud108-production-authored.scx",productionInert=dir+"/eud108-production-inert.scx";
 parser105();parser108();storage105(inert);native105(inert);invalid105(inert);rejection108(productionInert);selection108_tests(productionInert);
 for(unsigned timing:{1u,2u})for(bool network:{true,false}){auto a=authored105(authored,0,timing,network);if(network)need105(a==authored105(authored,1,timing,network),"Retained commands changed with viewer");}
 pause105(authored);const auto resume=dir+"/eud105-commands-resume.scx";for(unsigned timing:{1u,2u}){auto a=authored105(resume,0,timing,true,true);need105(a==authored105(resume,1,timing,true,true),"Retained Resume changed with viewer");authored105(resume,0,timing,false,true);}pause105(resume,true);
 for(unsigned timing:{1u,2u})for(bool network:{true,false}){auto a=authored108(production,0,timing,network);if(network)need105(a==authored108(production,1,timing,network),"Production changed with viewer");authored108(production,0,timing,network,false);}
 std::cout<<"PASS authored real training and completed merges, pointer counterfactual, both timing profiles, two views, solo/network cadence, pending/in-progress saves and exact replay\nRESULT {\"engineVersion\":"<<native_replay::ENGINE<<",\"checks\":"<<checks105<<",\"savedFrames\":"<<saveFrames105<<",\"replayFrames\":"<<replayFrames105<<",\"passed\":true}\n";
 }catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<"\n";return 1;}}
