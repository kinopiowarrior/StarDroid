// Unchanged Single Dark Defense: normal chooser/wave controls and authored text.
#define main ums_integration89_unused_main
#include "native_ums_integration89.cpp"
#undef main
static unsigned timing106=1;
static bool solo106=false;
static unsigned checks106=0;
static int variant106=0;
static void require106(bool okay,const char* why){++checks106;need89(okay,why);}
static void original_contract106(const a_vector<uint8_t>& chk){
 const uint8_t* record=nullptr;unsigned sections=0;std::set<size_t> seen;
 for(size_t at=0;at+8<=chk.size()&&seen.insert(at).second;){
  const int32_t length=int32_t(native_replay::u32(chk.data()+at+4));const int64_t next=int64_t(at)+8+length;
  if(next<0||uint64_t(next)>chk.size())break;
  if(length>=0&&!std::memcmp(chk.data()+at,"TRIG",4)){
   ++sections;require106(size_t(length)>=347u*2400u,"Original first-wave record missing");record=chk.data()+at+8+346u*2400u;
  }at=size_t(next);
 }
 require106(sections==1&&record,"Original trigger section contract changed");
 unsigned batches=0,total=0;
 for(unsigned i=0;i<64;++i){
  const auto* a=record+320+i*32;const uint16_t unit=uint16_t(a[24])|(uint16_t(a[25])<<8);
  if(a[26]!=44||unit!=7)continue;
  require106(i==2+3*batches&&a[27]==9&&!(a[28]&2)&&native_replay::u32(a)==1&&native_replay::u32(a+16)==4,"Original first-wave SCV action differs");
  total+=a[27];++batches;
 }
 require106(batches==19&&total==171,"Original first wave is not nineteen batches of nine SCVs");
 const auto* end=record+320+60*32;
 require106(end[26]==45&&end[24]==179&&end[25]==0&&end[27]==8&&native_replay::u32(end+16)==0&&native_replay::u32(end+20)==1,"Original wave completion counter action differs");
}
static void load106(const std::string& map){
 close_game();open_archive(3,map);auto chk=read_asset(3,"staredit/scenario.chk");original_contract106(chk);
 auto owners=owner_bytes89(chk,"OWNR"),side=owner_bytes89(chk,"SIDE");int races[8]{},controllers[8]{};
 for(int p=0;p<8;++p){races[p]=side[p]<3?side[p]:1;if(owners[p]==6||owners[p]==2)controllers[p]=(!solo106||p==0)?1:0;else if(owners[p]==5||owners[p]==1)controllers[p]=2;}
 require106(controllers[0]==1,"Original player-one human slot is unavailable");
 std::array<std::string,8> names;for(int p=0;p<8;++p)names[p]="Single Dark player "+std::to_string(p+1);
 configured_init(640,480,0,races,controllers,2,true,false,!solo106,nullptr,false,false,true,nullptr,&names,0,timing106,24);
 require106(g_campaign&&g_ui->game_st.eud_enabled95,"Original map did not load its EUD scenario");
 require106(g_ui->st.eud95.timing_profile99==timing106,"Wrong timing profile");
 require106(g_ui->game_st.map_tile_width==128&&g_ui->game_st.map_tile_height==128,"Unexpected original map geometry");
}
static bool at106(const unit_t* u,unsigned location){const auto& a=g_ui->st.locations.at(location-1).area;return u->position.x>=a.from.x&&u->position.x<a.to.x&&u->position.y>=a.from.y&&u->position.y<a.to.y;}
static unit_t* chooser106(unsigned location){unit_t* found=nullptr;for(auto* u:ptr(g_ui->st.player_units[0]))if(!g_ui->unit_dying(u)&&g_ui->unit_is(u,UnitTypes::Terran_Civilian)&&at106(u,location)){require106(found==nullptr,"Ambiguous original chooser");found=u;}return found;}
static void move106(bw_cmd& cmd,unsigned location,xy destination){auto* u=chooser106(location);require106(u!=nullptr,"Authored civilian chooser was not created");uint32_t id=g_ui->get_unit_id(u).raw_value;cmd.select(&id,1);cmd.order(Orders::Move,destination,0,false);std::cout<<"INPUT frame="<<g_ui->st.current_frame<<" location="<<location<<" unit="<<id<<" from="<<u->position.x<<','<<u->position.y<<" to="<<destination.x<<','<<destination.y<<'\n';}
static void command106(unsigned frame,int variant){
 a_vector<uint8_t> bytes;bw_cmd cmd(bytes);
 if(frame==192&&variant!=1)move106(cmd,49,{1856,608});
 if(frame==384&&variant==0)move106(cmd,48,{2552,608});
 if(frame==600&&variant==0)cmd.eud_key95(0x2d,true);
 if(frame==632&&variant==0)cmd.eud_key95(0x2d,false);
 if(net_active){std::array<std::vector<uint8_t>,8> batch;batch[0].assign(bytes.begin(),bytes.end());net_apply_all(batch);}
 else g_ui->outgoing.insert(g_ui->outgoing.end(),bytes.begin(),bytes.end());
}
static void tick106(){if(net_active)net_step();else native_step();}
static std::string plain106(const std::string& wire){
 std::string out;size_t begin=wire.find('\n');if(begin==std::string::npos)return out;
 auto hex=[](unsigned char c)->int{return c>='0'&&c<='9'?c-'0':c>='a'&&c<='f'?c-'a'+10:-1;};
 for(size_t i=begin+1;i<wire.size();){if(wire[i]=='\n'){out+=' ';++i;continue;}if(i+1>=wire.size())break;int a=hex(wire[i]),b=hex(wire[i+1]);if(a<0||b<0)break;unsigned char c=(a<<4)|b;if(c>=32&&c!=127)out+=char(c);i+=2;}return out;
}
static void sample106(const char* phase,const std::string& wire){std::cout<<"TEXT_SAMPLE {\"phase\":"<<json89(phase)<<",\"variant\":"<<variant106<<",\"frame\":"<<g_ui->st.current_frame<<",\"wire\":"<<json89(wire)<<"}\n";}
struct evidence106{bool initial=false,choices=false,start=false,wave=false,prices=false,released=false;unsigned startFrame=0,waveFrame=0,priceFrame=0;int peak=0;std::set<uint32_t> createdSCVs;};
static void observe106(evidence106& e){
 const auto wire=g_campaign->eud96_text_view96();const auto text=plain106(wire);const auto frame=g_ui->st.current_frame;
 auto mark=[&](bool& value,const char* needle,const char* phase){if(!value&&text.find(needle)!=std::string::npos){value=true;sample106(phase,wire);return true;}return false;};
 mark(e.initial,"go right","initial");mark(e.choices,"Starting Game","choices");
 if(mark(e.start,"Start The Defense","start"))e.startFrame=frame;
 if(mark(e.wave,"Wave Count 1 Start","wave"))e.waveFrame=frame;
 if(mark(e.prices,"SCV : 1000","prices"))e.priceFrame=frame;
 e.peak=std::max(e.peak,count89(UnitTypes::Terran_SCV,4));
 for(auto* u:ptr(g_ui->st.player_units[4]))if(!g_ui->unit_dying(u)&&g_ui->unit_is(u,UnitTypes::Terran_SCV))e.createdSCVs.insert(g_ui->get_unit_id(u).raw_value);
 if(frame>632&&g_ui->st.eud_keys95[0][0x2d]==0)e.released=true;
}
static evidence106 run106(const std::string& map,int variant,unsigned frames,bool exact){
 variant106=variant;load106(map);evidence106 e;std::vector<uint64_t> hashes;std::vector<std::string> textFrames;std::vector<uint8_t> saved,checkpoint;std::vector<uint8_t> final;
 for(unsigned frame=0;frame<frames;++frame){
  if(frame%4==0)command106(frame,variant);tick106();observe106(e);
  require106(g_ui->st.current_frame==int(frame+1),"Original scenario stopped before requested frame");
  require106(g_ui->outcome==0,"Original scenario ended before the bounded first-wave checks finished");
  if(exact){hashes.push_back(sync89());textFrames.push_back(g_campaign->eud96_text_view96());if(frame+1==800)saved=net_active?net_save():save_game();if(frame+1==1280)checkpoint=world_bytes89();}
 }
 require106(g_ui->outcome==0,"Original scenario unexpectedly reached a terminal result");
 const auto waveCounter=g_campaign->deaths[0][179];
 std::cout<<"OBSERVATION {\"variant\":"<<variant<<",\"initial\":"<<e.initial<<",\"choices\":"<<e.choices<<",\"start\":"<<e.start<<",\"wave\":"<<e.wave<<",\"prices\":"<<e.prices<<",\"peakSCV\":"<<e.peak<<",\"createdSCVs\":"<<e.createdSCVs.size()<<",\"authoredSpawnBatches\":19,\"waveCounter\":"<<waveCounter<<",\"outcome\":"<<g_ui->outcome<<"}\n";
 require106(e.initial&&e.choices,"Original startup captions never reached the visible text view");
 if(variant==1){require106(!e.start&&!e.wave&&e.peak==0&&waveCounter==0,"Uncommanded chooser started defense/wave");return e;}
 require106(e.start,"Normal start chooser move did not display authored defense caption");
 if(variant==2){require106(!e.wave&&e.peak==0&&waveCounter==0,"Wave started without the second normal move");return e;}
 require106(e.wave&&e.peak>=9,"Original first-wave control did not display caption and create nine SCVs");
 require106(waveCounter==1,"Original first-wave trigger did not finish its spawn sequence");
 require106(e.createdSCVs.size()==171,"Original first wave did not create its nineteen authored batches of nine SCVs");
 require106(e.prices&&e.released,"Original Insert-key price list or release did not work");
 if(exact){
  final=world_bytes89();auto replay=native_replay::save();require106(!replay.empty()&&!saved.empty()&&!checkpoint.empty(),"Missing save/replay evidence");
  if(net_active)net_restore(saved);else restore_game(saved);
  while(g_ui->st.current_frame<1280){if(g_ui->st.current_frame%4==0)command106(g_ui->st.current_frame,variant);tick106();const auto f=g_ui->st.current_frame;require106(sync89()==hashes[f-1],"Save continuation sync state diverged");require106(g_campaign->eud96_text_view96()==textFrames[f-1],"Save continuation visible text diverged");}
  compare_world89(checkpoint,"Save continuation full world diverged");
  native_replay::open(replay.data(),replay.size());
  for(unsigned f=0;f<frames;++f){native_step();require106(sync89()==hashes[f],"Original control replay diverged");require106(g_campaign->eud96_text_view96()==textFrames[f],"Original control replay visible text diverged");}
  compare_world89(final,"Replay final full world differs");
 }
 std::cout<<"RESULT {\"testedBuild\":"<<native_replay::ENGINE<<",\"timingProfile\":"<<timing106<<",\"solo\":"<<(solo106?"true":"false")<<",\"frames\":"<<frames<<",\"startFrame\":"<<e.startFrame<<",\"waveFrame\":"<<e.waveFrame<<",\"priceFrame\":"<<e.priceFrame<<",\"peakSCV\":"<<e.peak<<",\"createdSCVs\":"<<e.createdSCVs.size()<<",\"authoredSpawnBatches\":19,\"waveCounter\":"<<waveCounter<<",\"outcome\":"<<g_ui->outcome<<",\"saveFrame\":800,\"saveContinuationFrame\":1280,\"saveContinuationVerified\":"<<(exact?"true":"false")<<",\"replayFrames\":"<<(exact?frames:0)<<",\"exactVisibleTextReplay\":"<<(exact?"true":"false")<<",\"fullPlaythrough\":false,\"checks\":"<<checks106<<"}\n";
 return e;
}
int main(int argc,char**argv){try{
 require106(argc==5,"Usage: native-eud-single-dark106 CORE ORIGINAL_MAP TIMING SOLO");timing106=std::stoul(argv[3]);solo106=std::stoi(argv[4])!=0;require106(timing106==1||timing106==2,"Expected Classic or Modern timing");core89(argv[1]);run106(argv[2],1,800,false);run106(argv[2],2,800,false);run106(argv[2],0,1800,true);close_game();std::cout<<"PASS "<<checks106<<" Single Dark Defense normal-control and text checks\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
