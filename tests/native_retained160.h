// Genuine build159/schema24 saves and read-only observer continuation on160.
// Included after native_ums_integration89.cpp by the shared native AI harness.
#pragma once
static std::vector<uint8_t> retained_read160(const std::string& path) {
 std::ifstream f(path,std::ios::binary);need89(bool(f),"Missing retained160 fixture");
 return std::vector<uint8_t>((std::istreambuf_iterator<char>(f)),{});
}
static void retained_write160(const std::string& path,const std::vector<uint8_t>& bytes) {
 std::ofstream f(path,std::ios::binary);f.write(reinterpret_cast<const char*>(bytes.data()),bytes.size());need89(bool(f),"Cannot write retained160 fixture");
}
static void retained_init160(const std::string& core,const std::string& maps,int mode) {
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
static const char* retained_names160[]={"normal159","original159","observer2-159","observer8-159","observer-closed0-159","ums159","campaign-sc159","campaign-bw159"};
static int retained_saves160(const std::string& core,const std::string& maps,const std::string& out) {
 const int checks_before=checks89;
 for(int mode=0;mode<8;++mode){retained_init160(core,maps,mode);for(int f=0;f<240;++f)native_step();
  const std::string base=out+"/"+retained_names160[mode];
#ifdef RETAINED160_LEGACY_WRITER
  auto saved=save_game();need89(saved.at(8)==24,"Genuine159 writer must produce schema24");retained_write160(base+".sav",saved);
  retained_write160(base+".world",world_bytes89());std::ofstream hashes(base+".hashes");need89(bool(hashes),"Cannot write159 continuation witness");
  hashes<<sync89()<<'\n';for(int f=0;f<120;++f){native_step();hashes<<sync89()<<'\n';}
#else
  std::ifstream hashes_file(base+".hashes");need89(bool(hashes_file),"Missing159 continuation witness");
  std::vector<uint64_t> hashes;uint64_t h;while(hashes_file>>h)hashes.push_back(h);need89(hashes.size()==121,"Incomplete159 continuation witness");
  auto saved=retained_read160(base+".sav"),world=retained_read160(base+".world");need89(saved.at(8)==24,"Legacy retained fixture is not schema24");
  need89(sync89()==hashes.front(),"Pre-depletion opening changed from159");compare_world89(world,"Pre-depletion world changed from159");
  restore_game(saved);need89(sync89()==hashes.front(),"Genuine159 restore changed stored canonical state");compare_world89(world,"Genuine159 restore changed stored world");
  need89(g_ui->observer159==(mode>=2&&mode<=4),"Genuine159 save lost local role");
  if(g_ui->observer159)need89(g_ui->observer_view159==(mode==4?2:1)&&g_ui->fog_player==g_ui->observer_view159,"Genuine159 save lost observer viewpoint");
  auto current=save_game();need89(current.at(8)==24,"Retained save unexpectedly changed schema");
  for(auto* bytes:{&saved,&current}){restore_game(*bytes);for(size_t f=1;f<hashes.size();++f){native_step();need89(sync89()==hashes[f],"Retained159/160 continuation diverged where recovery is inactive");}}
#endif
  std::cout<<"PASS retained "<<retained_names160[mode]<<'\n';
 }
 return checks89-checks_before;
}
#ifndef RETAINED160_LEGACY_WRITER
static void retained_observer_depleted160(const std::string& maps) {
 close_game();open_archive(3,maps+"/observer-finite160.scx");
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
 auto parsed=native_replay::parse(recording.data(),recording.size());need89(parsed.rules.observer159&&parsed.rules.ai==3,"Depleted observer replay lost AI0 or role");
 native_replay::open(recording.data(),recording.size());need89(sync89()==hashes[0],"Depleted observer replay initial state differs");
 for(size_t f=1;f<hashes.size();++f){native_replay::advance();need89(sync89()==hashes[f],"Depleted observer replay diverged");if(f%1800==0)native_replay::remember_checkpoint();}
 need89(!native_replay::checkpoint_disabled,"Observer replay checkpoint failed after depletion");
 native_replay::set_view(1);native_replay::seek(depleted);
 for(int n=0;n<100000&&native_replay::seeking;++n)native_replay::pump_seek();
 need89(!native_replay::seeking&&g_ui->st.current_frame==depleted&&sync89()==hashes.at(depleted),"Observer replay seek diverged at depletion");
 need89(g_ui->observer159&&g_ui->observer_view159==1&&g_ui->fog_player==1,"Observer seek lost viewpoint");
 std::cout<<"PASS depleted observer160 save/recording/seek frame="<<depleted<<" playbackFrames="<<hashes.size()-1<<'\n';
}
#endif
static int retained160(const std::string& core,const std::string& maps,const std::string& saves) {
 const int before=checks89;const int migration=retained_saves160(core,maps,saves);
#ifndef RETAINED160_LEGACY_WRITER
 retained_observer_depleted160(maps);
#endif
 close_game();std::cout<<"RETAINED160 {\"passed\":true,\"checks\":"<<checks89-before<<",\"migrationChecks\":"<<migration<<",\"genuine159Saves\":8,\"saveSchema\":24,\"retainedContinuationFrames\":1920,\"physicalAndroidTested\":false}\n";
 return 0;
}
