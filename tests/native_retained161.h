// Genuine build160/schema24 saves and read-only observer continuation on161.
// Included after native_ums_integration89.cpp by the shared native AI harness.
#pragma once
static std::vector<uint8_t> retained_read161(const std::string& path) {
 std::ifstream f(path,std::ios::binary);need89(bool(f),"Missing retained161 fixture");
 return std::vector<uint8_t>((std::istreambuf_iterator<char>(f)),{});
}
static void retained_write161(const std::string& path,const std::vector<uint8_t>& bytes) {
 std::ofstream f(path,std::ios::binary);f.write(reinterpret_cast<const char*>(bytes.data()),bytes.size());need89(bool(f),"Cannot write retained161 fixture");
}
static void retained_init161(const std::string& core,const std::string& maps,int mode) {
 close_game();
 if(mode>=6){open_archive(3,core+(mode==6?"/StarCraft.mpq":"/BroodWar.mpq"));openbw_init_campaign(640,480,mode==6?4:403);return;}
 open_archive(3,maps+(mode==5?"/ums89-settings.scx":"/observer159-8.scx"));
 int races[8]={1,2,0,1,2,0,1,2},controllers[8]={1,2},teams[8]={1,2,3,4,5,6,7,8};
 bool observer=mode>=2&&mode<=4;int difficulty=mode==0||mode==3?2:3;
 if(observer){controllers[0]=2;if(mode==3)for(auto& p:controllers)p=2;if(mode==4){controllers[0]=0;controllers[2]=2;}}
 if(mode==5){controllers[1]=0;controllers[6]=2;}
 configured_init(640,480,0,races,controllers,difficulty,true,false,false,teams,false,false,mode==5,nullptr,nullptr,0,0,24,0,0,observer);
 if(observer)observer_set_view159(mode==4?2:1);
}
static const char* retained_names161[]={"normal160","original160","observer2-160","observer8-160","observer-closed0-160","ums160","campaign-sc160","campaign-bw160"};
#ifndef RETAINED161_LEGACY_WRITER
// Remove only the newly recorded policy identity for comparison with160.
// No simulation frame runs under this projection; active watches are forbidden.
static uint64_t retained_legacy_hash161() {
 for(const auto& watches:g_campaign->supply_watches161)need89(watches.empty(),"Legacy projection cannot hide active watches");
 bool policy=g_campaign->supply_recovery161;g_campaign->supply_recovery161=false;
 auto value=sync89();g_campaign->supply_recovery161=policy;return value;
}
#endif
static int retained_saves161(const std::string& core,const std::string& maps,const std::string& out) {
 const int checks_before=checks89;
#ifdef RETAINED161_LEGACY_WRITER
 need89(native_replay::ENGINE==160,"Writer must compile exact build160");
#else
 need89(native_replay::ENGINE==161,"Candidate must record new simulation161");
#endif
 for(int mode=0;mode<8;++mode){retained_init161(core,maps,mode);
#ifdef RETAINED161_LEGACY_WRITER
  std::vector<uint64_t> replayHashes;if(mode==2)replayHashes.push_back(sync89());
#endif
  for(int f=0;f<240;++f){native_step();
#ifdef RETAINED161_LEGACY_WRITER
   if(mode==2)replayHashes.push_back(sync89());
#endif
  }
  const int witness=mode>=6?2400:240;
  const std::string base=out+"/"+retained_names161[mode];
#ifdef RETAINED161_LEGACY_WRITER
  auto saved=save_game();need89(saved.at(8)==24,"Genuine160 writer must produce schema24");retained_write161(base+".sav",saved);
  retained_write161(base+".world",world_bytes89());std::ofstream hashes(base+".hashes");need89(bool(hashes),"Cannot write160 continuation witness");
  hashes<<sync89()<<'\n';for(int f=0;f<witness;++f){native_step();hashes<<sync89()<<'\n';if(mode==2)replayHashes.push_back(sync89());}
  if(mode==2){
   auto replay=native_replay::save();need89(!replay.empty(),"Genuine160 observer recording absent");retained_write161(base+".rep",replay);
   std::ofstream replayTrace(base+".replayhashes");need89(bool(replayTrace),"Cannot write160 replay witness");for(auto hash:replayHashes)replayTrace<<hash<<'\n';
  }
#else
  std::ifstream hashes_file(base+".hashes");need89(bool(hashes_file),"Missing160 continuation witness");
  std::vector<uint64_t> hashes;uint64_t h;while(hashes_file>>h)hashes.push_back(h);need89(hashes.size()==size_t(witness+1),"Incomplete160 continuation witness");
  auto saved=retained_read161(base+".sav"),world=retained_read161(base+".world");need89(saved.at(8)==24,"Legacy retained fixture is not schema24");
  need89(retained_legacy_hash161()==hashes.front(),"Pre-depletion opening changed from160");compare_world89(world,"Pre-depletion world changed from160");
  restore_game(saved);need89(retained_legacy_hash161()==hashes.front(),"Genuine160 restore changed stored canonical state");compare_world89(world,"Genuine160 restore changed stored world");
  need89(g_campaign->supply_recovery161,"Legacy save must adopt current supply recovery policy");
  need89(g_ui->observer159==(mode>=2&&mode<=4),"Genuine160 save lost local role");
  if(g_ui->observer159)need89(g_ui->observer_view159==(mode==4?2:1)&&g_ui->fog_player==g_ui->observer_view159,"Genuine160 save lost observer viewpoint");
  if(mode==0||mode==3||mode>=5){
   need89(g_campaign!=nullptr,"Retained context lacks scenario/AI runtime");
   need89(!g_campaign->melee_ai||g_campaign->melee_ai_level!=3,"Retained context unexpectedly enables Original skirmish policies");
   const auto inertHash=sync89();const auto inertWorld=world_bytes89();
   for(int owner=0;owner<8;++owner){
    need89(!g_campaign->ai_minerals_depleted160(owner)&&!g_campaign->ai_gas_depleted160(owner),"Skirmish depletion policy escaped its mode guard");
    need89(g_campaign->ai_worker_production_needed160(owner),"Skirmish worker-production policy escaped its mode guard");
    g_campaign->ai_recover_placement160(owner);g_campaign->ai_recover_supply161(owner);g_campaign->ai_recover_gas160(owner);
   }
   need89(sync89()==inertHash,"Excluded policy calls mutated canonical state");compare_world89(inertWorld,"Excluded policy calls mutated world");
  }
  auto current=save_game();need89(current.at(8)==25,"Retained save unexpectedly changed schema");
  for(auto* bytes:{&saved,&current}){restore_game(*bytes);for(size_t f=1;f<hashes.size();++f){native_step();need89(retained_legacy_hash161()==hashes[f],"Retained160/161 continuation diverged where recovery is inactive");}}
#endif
  std::cout<<"PASS retained "<<retained_names161[mode]<<'\n';
 }
 return checks89-checks_before;
}
#ifndef RETAINED161_LEGACY_WRITER
static void retained_put64_161(std::vector<uint8_t>& bytes,size_t at,uint64_t value) {
 need89(at+8<=bytes.size(),"Malformed-test offset out of bounds");
 for(int k=0;k<8;++k)bytes[at+k]=uint8_t(value>>(k*8));
}
static void retained_checksum161(std::vector<uint8_t>& bytes) {
 retained_put64_161(bytes,bytes.size()-8,native_save::hash_bytes(bytes.data(),bytes.size()-8));
}
static void retained_watch_codec161(const std::string& core,const std::string& maps,const std::string& saves) {
 retained_init161(core,maps,1);auto old=retained_read161(saves+"/original160.sav");restore_game(old);
 campaign_ai::supply_watch161 watch;watch.worker.raw_value=1;watch.type=109;
 watch.position={77,88};watch.target={99,111};watch.last_progress=1;
 const auto emptyHash=sync89();g_campaign->supply_watches161[1].push_back(watch);
 const auto watchedHash=sync89();need89(emptyHash!=watchedHash,"Watch was omitted from synchronization");
 auto saved=save_game();need89(saved.at(8)==25,"Watch save must use schema25");
 std::vector<uint8_t> encoded;native_save::Codec codec(false,encoded,g_ui->st);codec.io(watch);
 auto where=std::search(saved.begin(),saved.end(),encoded.begin(),encoded.end());
 need89(where!=saved.end(),"Saved watch codec missing");const size_t offset=where-saved.begin();
 need89(std::search(where+1,saved.end(),encoded.begin(),encoded.end())==saved.end(),"Watch mutation pattern is ambiguous");
 for(int field=0;field<7;++field){auto changed=watch;
  if(field==0)changed.worker.raw_value=2;if(field==1)changed.type=156;
  if(field==2)++changed.position.x;if(field==3)++changed.position.y;
  if(field==4)++changed.target.x;if(field==5)++changed.target.y;if(field==6)++changed.last_progress;
  g_campaign->supply_watches161[1][0]=changed;need89(sync89()!=watchedHash,"Watch field omitted from synchronization");
 }
 g_campaign->supply_watches161[1].clear();g_campaign->supply_watches161[0].push_back(watch);
 need89(sync89()!=watchedHash,"Watch owner omitted from synchronization");
 restore_game(saved);need89(sync89()==watchedHash&&g_campaign->supply_watches161[1].size()==1&&g_campaign->supply_watches161[0].empty(),"Watch failed save/restore");
 std::vector<uint64_t> continuation;for(int f=0;f<60;++f){native_step();continuation.push_back(sync89());}
 need89(g_campaign->supply_watches161[1].empty(),"Inactive stale computer watch was not cleared");
 restore_game(saved);for(int f=0;f<60;++f){native_step();need89(sync89()==continuation[f],"Stale watch cleanup diverged after restore");}
 restore_game(saved);const auto world=world_bytes89();
 auto reject=[&](std::vector<uint8_t> bytes){retained_checksum161(bytes);bool rejected=false;
  try{restore_game(bytes);}catch(const std::exception&){rejected=true;}
  need89(rejected,"Malformed supply watch was accepted");need89(sync89()==watchedHash,"Rejected watch restore mutated canonical state");
  compare_world89(world,"Rejected watch restore mutated world");
 };
 const std::pair<int,uint64_t> invalid[]={
  {0,0},{0,4096},{0,0x80000000u},{0,3401},{1,108},{1,157},
  {2,uint64_t(-1)},{3,uint64_t(-1)},{4,uint64_t(-1)},{5,uint64_t(-1)},
  {2,100000},{3,100000},{4,100000},{5,100000},{6,uint64_t(-1)},{6,uint64_t(g_campaign->ai_clock+1)}
 };
 for(auto value:invalid){auto bytes=saved;retained_put64_161(bytes,offset+8*value.first,value.second);reject(std::move(bytes));}
 {auto bytes=saved;retained_put64_161(bytes,offset-8,1701);reject(std::move(bytes));}
 {auto bytes=saved;retained_put64_161(bytes,offset-8,2);bytes.insert(bytes.begin()+offset+encoded.size(),encoded.begin(),encoded.end());reject(std::move(bytes));}
 {auto bytes=saved;retained_put64_161(bytes,offset-24,0);reject(std::move(bytes));}
 {auto bytes=saved;retained_put64_161(bytes,offset-24,2);reject(std::move(bytes));}
 // Exercise every truncation within the encoded record; checksum is valid,
 // so rejection must come from bounds/structure validation rather than damage.
 for(size_t n=0;n<encoded.size();++n){auto bytes=saved;bytes.resize(offset+n+8);reject(std::move(bytes));}
 // The bound itself remains usable; stale but structurally valid unit IDs
 // are allowed until the owning computer manager next removes them.
 g_campaign->supply_watches161[1].clear();
 for(unsigned id=1;id<=1700;++id){auto row=watch;row.worker.raw_value=id;g_campaign->supply_watches161[1].push_back(row);}
 auto full=save_game();auto fullHash=sync89();g_campaign->supply_watches161[1].clear();restore_game(full);
 need89(g_campaign->supply_watches161[1].size()==1700&&sync89()==fullHash,"Maximum bounded watch collection failed roundtrip");
 restore_game(old);need89(g_campaign->supply_recovery161,"Schema24 migration lost default current policy");
 for(const auto& watches:g_campaign->supply_watches161)need89(watches.empty(),"Schema24 restore retained a future watch");
 const auto currentPolicyHash=sync89();g_campaign->supply_recovery161=false;
 need89(sync89()!=currentPolicyHash,"Original AI profile is absent from synchronization");
 auto legacyProfile=save_game();g_campaign->supply_recovery161=true;restore_game(legacyProfile);
 need89(!g_campaign->supply_recovery161,"Schema25 restore lost legacy replay policy");
 restore_game(old);need89(g_campaign->supply_recovery161,"Old live save inherited legacy replay policy");
 std::cout<<"PASS supply watch161 codec, hash, stale cleanup, schema24 migration, invalid fields/count/duplicates/policy/truncations\n";
}
static void retained_genuine_replay161(const std::string& saves) {
 auto bytes=retained_read161(saves+"/observer2-160.rep");
 std::ifstream trace(saves+"/observer2-160.replayhashes");need89(bool(trace),"Missing genuine160 replay witness");
 std::vector<uint64_t> hashes;uint64_t hash;while(trace>>hash)hashes.push_back(hash);
 need89(hashes.size()==481,"Incomplete genuine160 replay witness");
 close_game();auto parsed=native_replay::parse(bytes.data(),bytes.size());
 need89(parsed.rules.engine==160&&parsed.frames==480&&parsed.rules.observer159&&parsed.rules.ai==3,"Genuine160 replay metadata changed");
 native_replay::open(bytes.data(),bytes.size());need89(!g_campaign->supply_recovery161,"Genuine160 replay enabled new supply policy");need89(sync89()==hashes.front(),"Genuine160 replay initial world changed");
 for(size_t f=1;f<hashes.size();++f){native_replay::advance();need89(sync89()==hashes[f],"Genuine160 replay playback diverged");if(f%120==0)native_replay::remember_checkpoint();}
 need89(!native_replay::checkpoint_disabled,"Genuine160 replay checkpoint failed");
 native_replay::set_view(1);native_replay::seek(240);
 for(int n=0;n<100000&&native_replay::seeking;++n)native_replay::pump_seek();
 need89(!native_replay::seeking&&g_ui->st.current_frame==240&&sync89()==hashes.at(240),"Genuine160 replay backward seek diverged");
 need89(g_ui->observer159&&g_ui->observer_view159==1&&g_ui->fog_player==1,"Genuine160 replay seek lost viewpoint");
 need89(!g_campaign->supply_recovery161,"Legacy replay checkpoint enabled current policy");
 for(int f=241;f<=480;++f){native_replay::advance();need89(sync89()==hashes.at(f),"Genuine160 replay continuation after seek diverged");}
 const auto unchanged=sync89();
 for(uint32_t engine:{159u,162u}){auto invalid=bytes;size_t at=parsed.classicSize+8;
  for(int k=0;k<4;++k)invalid.at(at+k)=uint8_t(engine>>(8*k));retained_checksum161(invalid);
  bool rejected=false;try{native_replay::parse(invalid.data(),invalid.size());}catch(const std::exception&){rejected=true;}
  need89(rejected&&sync89()==unchanged,"Unknown replay engine accepted or parse mutated live state");
 }
 std::cout<<"PASS genuine160 observer recording playback480/backward seek240/continuation240; unknown159/162 rejected\n";
}
static void retained_observer_depleted161(const std::string& maps) {
 close_game();open_archive(3,maps+"/observer-finite161.scx");
 int races[8]={1,2},controllers[8]={2,2},teams[8]={1,2,3,4,5,6,7,8};
 configured_init(640,480,0,races,controllers,3,true,false,false,teams,false,false,false,nullptr,nullptr,0,0,24,0,0,true);
 std::vector<uint64_t> hashes{sync89()};int depleted=-1;
 for(int f=0;f<18000;++f){native_step();hashes.push_back(sync89());
  bool empty=true;for(auto* r:ptr(g_ui->st.player_units[11]))if(g_ui->unit_is_mineral_field(r)&&!g_ui->unit_dying(r)&&r->building.resource.resource_count>0)
   for(int owner=0;owner<2;++owner)if(g_ui->xy_length(r->position-g_ui->game_st.start_locations[owner])<640)empty=false;
  if(empty&&depleted<0)depleted=g_ui->st.current_frame;
  if(depleted>=0&&g_ui->st.current_frame>=depleted+240)break;
  need89(!g_ui->outcome,"Observer fixture ended before resource depletion");
 }
 need89(depleted>0&&g_ui->st.current_frame>=depleted+240,"Observer finite resources did not naturally deplete");
 auto recording=native_replay::save();need89(!recording.empty(),"Depleted observer recording absent");
 observer_set_view159(1);auto saved=save_game();auto before=sync89();auto world=world_bytes89();
 command(9,0,0,0,0);command(48,255,255,255,255);need89(sync89()==before&&g_ui->outgoing.empty(),"Observer mutated depleted economy");
 std::vector<uint64_t> continued;for(int f=0;f<240;++f){native_step();continued.push_back(sync89());}
 restore_game(saved);need89(sync89()==before,"Depleted observer save changed canonical state");compare_world89(world,"Depleted observer save changed world");
 need89(g_ui->observer159&&g_ui->observer_view159==1,"Depleted observer save lost role/view");
 for(int f=0;f<240;++f){native_step();need89(sync89()==continued[f],"Depleted observer continuation diverged");}
 auto parsed=native_replay::parse(recording.data(),recording.size());need89(parsed.rules.engine==161&&parsed.rules.observer159&&parsed.rules.ai==3,"Depleted observer replay lost AI0 or role");
 native_replay::open(recording.data(),recording.size());need89(g_campaign->supply_recovery161,"Current replay disabled recovery");need89(sync89()==hashes[0],"Depleted observer replay initial state differs");
 for(size_t f=1;f<hashes.size();++f){native_replay::advance();need89(sync89()==hashes[f],"Depleted observer replay diverged");if(f%1800==0)native_replay::remember_checkpoint();}
 need89(!native_replay::checkpoint_disabled,"Observer replay checkpoint failed after depletion");
 native_replay::set_view(1);native_replay::seek(depleted);
 for(int n=0;n<100000&&native_replay::seeking;++n)native_replay::pump_seek();
 need89(!native_replay::seeking&&g_ui->st.current_frame==depleted&&sync89()==hashes.at(depleted),"Observer replay seek diverged at depletion");
 need89(g_ui->observer159&&g_ui->observer_view159==1&&g_ui->fog_player==1,"Observer seek lost viewpoint");
 std::cout<<"PASS depleted observer161 save/recording/seek frame="<<depleted<<" playbackFrames="<<hashes.size()-1<<'\n';
}
#endif
static int retained161(const std::string& core,const std::string& maps,const std::string& saves) {
 const int before=checks89;const int migration=retained_saves161(core,maps,saves);
#ifndef RETAINED161_LEGACY_WRITER
 retained_watch_codec161(core,maps,saves);
 retained_genuine_replay161(saves);
 retained_observer_depleted161(maps);
#endif
 close_game();
#ifdef RETAINED161_LEGACY_WRITER
 std::cout<<"RETAINED160_WRITER {\"passed\":true,\"build\":160,\"saveSchema\":24,\"genuineSaves\":8,\"genuineReplays\":1}\n";
#else
 std::cout<<"RETAINED161 {\"passed\":true,\"checks\":"<<checks89-before<<",\"migrationChecks\":"<<migration<<",\"genuine160Saves\":8,\"baselineBuild\":160,\"targetBuild\":161,\"replayCompatibility\":161,\"legacyReplayCompatibility\":160,\"saveSchema\":25,\"retainedContinuationFrames\":12480,\"genuine160ReplayFrames\":480,\"replayContinuationAfterSeekFrames\":240,\"physicalAndroidTested\":false}\n";
#endif
 return 0;
}
