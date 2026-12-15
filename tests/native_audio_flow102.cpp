// Real runtime audio loading, optional failures, resource changes and replay.
#define main original_ums89_main
#include "native_ums_integration89.cpp"
#undef main
#include <cmath>
#include <csignal>
#include <execinfo.h>

static int checks102=0;
static void check102(bool value,const char* why){++checks102;if(!value)throw std::runtime_error(why);}
static void set_links102(const eud_archive_list101::order& order) {
 auto links=eud_archive_list101::make_links(order);auto& c=*g_campaign;auto& e=c.st.eud95;
 for(unsigned i=0;i<10;++i){uint32_t at=i<2?eud_archive_list101::terminator+4*i:eud_archive_list101::addresses[(i-2)/2]+4*((i-2)%2);c.eud101_archive_transaction.write(e.archive_links101,e.archive_changed101,at,links[i],0xffffffffu);}
 c.eud101_archive_transaction.commit(e.archive_links101,e.archive_changed101);
}
static void string102(int index,const char* text) {
 auto& c=*g_campaign;c.eud95_initialize();auto& e=c.st.eud95;const auto original=c.eud96_live_text96(index);check102(strlen(text)<=original.size(),"Replacement must fit fixture STR allocation");
 unsigned stride=c.game_st.eud_wide_strings95?4:2;size_t base=e.str_pointer-c.eud95_string_base;
 auto word=[&](size_t p){return stride==4?c.eud95_le(e.strings.data()+p):uint32_t(e.strings[p])|uint32_t(e.strings[p+1])<<8;};
 uint32_t at=e.str_pointer+word(base+index*stride);
 for(size_t i=0;i<=strlen(text);++i){unsigned shift=((at+i)&3)*8;c.eud95_write((at+i)&~3u,uint32_t(uint8_t(text[i]))<<shift,0xffu<<shift);}
 check102(c.eud96_live_text96(index)==text,"EUD STR write failed");
}
static void audible102(int channel) {
 std::vector<int16_t> mixed(2*2048);naudio::mix(mixed.data(),2048,8000);
 check102(std::any_of(mixed.begin(),mixed.end(),[](int16_t x){return x!=0;}),"Expected clip did not reach native mixer");
 check102(!naudio::playing(channel),"Short clip did not end");
}
static std::shared_ptr<naudio::Clip> unit_sound102(int id) {
 for(unsigned i=0;i<32;++i){naudio::stop(i);g_ui->sound_channels[i].playing=false;}
 g_ui->last_played_sound[id]=g_ui->clock.now()-std::chrono::seconds(1);
 g_ui->play_sound(id,{},nullptr,false);
 for(unsigned i=0;i<32;++i)if(naudio::voices[i].clip)return naudio::voices[i].clip;
 return {};
}
static void duration_boundary102() {
 const uint64_t limit=2147483647;
 check102(optional_audio102::duration_ms(limit-1)==2147483646,"Below-limit milliseconds changed");
 check102(optional_audio102::duration_ms(limit)==2147483647,"Exact INT_MAX milliseconds changed");
 check102(optional_audio102::duration_ms(limit+1)==2147483647,"Above-limit milliseconds wrapped");
 for(unsigned frames:{2147483u,2147484u}) {
  a_vector<uint8_t> bytes(44+frames+(frames&1),128);
  auto put16=[&](size_t p,unsigned n){bytes[p]=uint8_t(n);bytes[p+1]=uint8_t(n>>8);};
  auto put32=[&](size_t p,uint32_t n){for(unsigned i=0;i<4;++i)bytes[p+i]=uint8_t(n>>(8*i));};
  memcpy(bytes.data(),"RIFF",4);put32(4,uint32_t(bytes.size()-8));memcpy(bytes.data()+8,"WAVEfmt ",8);put32(16,16);put16(20,1);put16(22,1);put32(24,1);put32(28,1);put16(32,1);put16(34,8);memcpy(bytes.data()+36,"data",4);put32(40,frames);
  auto clip=naudio::wav(bytes.data(),bytes.size());check102(clip->rate==1&&clip->pcm.size()==frames,"Valid low-rate PCM fixture failed decoding");
  const int expected=frames==2147483u?2147483000:2147483647;
  check102(optional_audio102::duration(clip)==expected,"Valid low-rate PCM duration wrapped or changed");
  auto callback=g_campaign->sound_file;g_campaign->sound_file=[&](int)->const a_vector<uint8_t>&{return bytes;};
  check102(g_campaign->sound_duration(10)==expected,"Campaign duration metadata disagrees at INT_MAX boundary");
  bool ums=g_campaign->use_map_settings;g_campaign->use_map_settings=false;
  auto events=g_campaign->events;trigger::action a{};a.type=7;a.sound_index=10;a.string_index=19;a.location=1;a.extra_n=0;a.time_n=0;a.group2_n=0;a.num_n=8;
  check102(g_campaign->on_scenario_action(0,a)==expected,"Campaign transmission wait overflowed for valid low-rate PCM");
  check102(g_campaign->events.find(format("7\t19\t10\t%d",expected))!=a_string::npos,"Clamped duration did not reach transmission event");
  a.group2_n=1000;check102(g_campaign->on_scenario_action(0,a)==2147483647,"Adding transmission wait to long valid audio overflowed");
  a.num_n=9;check102(g_campaign->on_scenario_action(0,a)==expected-1000,"Subtracting transmission wait from long valid audio overflowed");
  a.num_n=8;state_functions::execute_trigger_struct ets{};running_trigger rt{};running_trigger::action ra{};
  auto timers=g_campaign->st.trigger_wait_timers;auto waiting=g_campaign->st.trigger_waiting;auto timer=g_campaign->st.trigger_timer;
  g_campaign->st.trigger_waiting[0]=false;
  check102(!g_campaign->execute_trigger_action(ets,0,rt,ra,a)&&g_campaign->st.trigger_waiting[0]&&g_campaign->st.trigger_wait_timers[0]==2147483647,"Long transmission did not schedule a positive native trigger wait");
  g_campaign->st.trigger_timer=100;g_campaign->process_triggers();
  check102(g_campaign->st.trigger_waiting[0]&&g_campaign->st.trigger_wait_timers[0]==2147483605,"Native trigger wait wrapped instead of advancing by 42ms");
  g_campaign->st.trigger_wait_timers=timers;g_campaign->st.trigger_waiting=waiting;g_campaign->st.trigger_timer=timer;
  g_campaign->events=events;g_campaign->use_map_settings=ums;g_campaign->sound_file=callback;
 }
 std::cout<<"PASS valid low-rate PCM and exact INT_MAX duration/scheduler boundaries\n";
}
static void failures102(const std::string& directory) {
 map89(directory+"/audio-negative102.scx");check102(g_ui->game_st.eud_enabled95,"Audio fixture lacks EUD");
 duration_boundary102();const auto world=world89();const uint64_t failures=g_ui->audio_warning_count102;
 const auto stock=read_asset(0,"sound/Misc/Transmission.wav");
 check102(!stock.empty()&&mission_sound(11)==stock,"Stock trigger sound did not fall back to game archives");
 check102(optional_audio102::voice(10)==200,"Valid custom speech duration differs");audible102(62);
 const uint64_t attempts=optional_audio102::decode_attempts;
 for(int i=0;i<100;++i){check102(optional_audio102::voice(12)==0,"Missing resource invented audio");optional_audio102::effect(12);}
 check102(optional_audio102::decode_attempts==attempts,"Missing resource reached decoder repeatedly");
 check102(g_ui->audio_warning_count102==failures+1,"Missing resource diagnostic was not coalesced");
 for(int i=0;i<100;++i){check102(optional_audio102::voice(13)==0,"Truncated data was treated as playable");optional_audio102::effect(14);}
 check102(optional_audio102::decode_attempts==attempts+2,"Malformed clips were repeatedly decoded");
 check102(g_ui->audio_warning_count102==failures+3,"Decode diagnostics were lost or repeated");
 check102(!naudio::playing(62),"Missing voice left unrelated speech playing");
 check102(world89()==world,"Audio error handling changed simulation state");
 const auto events=g_campaign->events;trigger::action a{};a.type=7;a.sound_index=13;a.string_index=19;a.location=1;a.extra_n=0;a.time_n=200;a.group2_n=1200;a.num_n=7;
 check102(g_campaign->on_scenario_action(0,a)==1200,"Missing audio changed authored transmission wait");
 check102(g_campaign->events.find("7\t19\t13\t1200")!=a_string::npos,"Missing audio lost transmission text/timing event");g_campaign->events=events;
 auto sound_file=g_campaign->sound_file;g_campaign->sound_file=[](int)->const a_vector<uint8_t>&{throw std::runtime_error("deliberate bounded resource failure");};
 check102(g_campaign->sound_duration(13)==0,"Optional campaign duration escaped loader failure");g_campaign->sound_file=sound_file;
 const int id=0;auto original=g_ui->sound_filenames[id];g_ui->sound_filenames[id]="audio102-missing.wav";auto count=g_ui->audio_warning_count102;
 check102(!unit_sound102(id)&&g_ui->has_loaded_sound[id],"Missing unit sound was not a cached optional failure");
 check102(!unit_sound102(id)&&g_ui->audio_warning_count102==count+1,"Missing unit sound retried/flooded diagnostics");
 g_ui->sound_filenames[id]="misc/youwin.wav";check102(bool(unit_sound102(id)),"Changed unit sound path retained a stale failure");g_ui->sound_filenames[id]=original;
 for(int i=0;i<100;++i)g_ui->note_audio_warning102(format("missing %d",i),a_string(500,'x'));
 check102(g_ui->audio_warnings102.size()==16,"Diagnostics retained unbounded distinct failures");
 for(const auto& e:g_ui->audio_warnings102)check102(e.path.size()<=192&&e.reason.size()<=192,"Diagnostics retained unbounded strings");
 check102(std::string(g_ui->debug_dump()).find("optional_audio_failures=")!=std::string::npos,"Audio failures absent from diagnostics");
 std::cout<<"PASS missing/core WAVs, coalesced decoder failures, transmission timing, unit sounds and diagnostics\n";
}
static void cache102(const std::string& directory,const std::string& core) {
 map89(directory+"/eud-audio102.scx");
 auto a=optional_audio102::clip(16);check102(a&&a->pcm.front()==0.25f,"Original custom clip mismatch");
 std::cerr<<"PHASE cache save\n";auto saved=save_game();const auto before=world89();std::cerr<<"PHASE cache effects\n";
 optional_audio102::effect(16);optional_audio102::effect(16);
 auto count16=[](){return std::count_if(naudio::scenario_streams223.begin(),naudio::scenario_streams223.end(),[](const naudio::Voice& v){return v.effect_id==16;});};int count=count16();
 check102(count==2,"Same cached trigger clip did not start independent streams");
 optional_audio102::effect(10);auto unrelated=optional_audio102::clip(10);const auto resourceRevision=g_mission_sound_revision102;
 std::cerr<<"PHASE cache STR\n";string102(16,"staredit\\wav\\tone-b.wav");auto b=optional_audio102::clip(16);
 check102(b&&b!=a&&b->pcm.front()==-0.25f,"Live EUD sound path retained stale PCM");
 optional_audio102::effect(16);count=count16();
 check102(count==3,"Changed sound path reused old active effect identity");
 const auto decoded=optional_audio102::decode_attempts;optional_audio102::effect(10);int unrelatedCount=0;for(int i=48;i<56;++i)unrelatedCount+=naudio::voices[i].clip==unrelated;
 check102(unrelatedCount==1&&optional_audio102::decode_attempts==decoded&&g_mission_sound_revision102==resourceRevision,"Another STR path change invalidated/duplicated an unrelated active recording");
 const auto original=g_ui->sound_filenames[0];g_ui->sound_filenames[0]="misc/youwin.wav";
 auto normal=unit_sound102(0);check102(bool(normal),"Default unit sound unavailable");
 set_links102({{0,1,2,3}});auto override=unit_sound102(0);
 check102(override&&override!=normal&&override->pcm.size()==1600&&override->pcm.front()==0.125f,"Changed archive order retained cached unit audio");
 check102(a->pcm.front()==0.25f&&normal->pcm.size()>1600,"Invalidation destroyed in-flight shared PCM");
 restore_game(saved);
 check102(world89()==before,"Audio cache restore changed simulation");
 auto restored=optional_audio102::clip(16);check102(restored&&restored->pcm.front()==0.25f,"Same-object save restore retained changed STR audio");
 auto normalAgain=unit_sound102(0);check102(normalAgain&&normalAgain->pcm==normal->pcm,"Same-object save restore retained changed archive priority");
 string102(16,"STAREDIT/WAV/TONE-A.WAV");check102(mission_sound(16)==mission_sound(10),"MPQ slash/case aliases changed filename resolution");
 g_ui->sound_filenames[0]=original;
 // All three base archives deliberately contain different synthetic PCM.
 auto* previous=g_loader;
 open_archive(0,directory+"/star-audio102.mpq");open_archive(1,directory+"/brood-audio102.mpq");open_archive(2,directory+"/patch-audio102.mpq");
 g_loader=new loader_t(data_loading::data_files_directory<loader_t>(""));
 auto patch=optional_audio102::clip(17);check102(patch&&patch->pcm.front()==0.0625f,"Default game sound search skipped Patch");
 set_links102({{3,2,1,0}});auto star=optional_audio102::clip(17);
 check102(star&&star!=patch&&star->pcm.front()==0.1875f,"Stock sound fallback ignored committed SCMLoader order");
 delete g_loader;g_loader=previous;core89(core);close_game();
 map89(directory+"/audio-other102.scx");check102(optional_audio102::clip(10)->pcm.front()==0.5f,"New map retained previous map PCM");
 const auto raw=mission_sound(10);int handle=naudio::add(raw.data(),raw.size());naudio::play(handle,0,128,0);auto running=naudio::voices[0].clip;
 naudio::release(handle);check102(naudio::voices[0].clip==running,"Handle release stopped a playing clip");
 int reused=naudio::add(raw.data(),raw.size());check102(reused==handle,"Released sound handle was not reused");naudio::release(reused);audible102(0);
 std::cout<<"PASS live STR paths, archive priority, same-object save restore, map changes and safe handle reuse\n";
}
static void step102() {
 if(net_active&&!native_replay::is_active()) {if(!net_remaining){std::array<std::vector<uint8_t>,8> batch;net_apply_all(batch);}net_step();}
 else native_step();
}
static void oversized102(const std::string& directory) {
 map89(directory+"/audio-oversized102.scx");auto before=optional_audio102::decode_attempts;
 for(int i=0;i<3;++i)optional_audio102::effect(10);
 auto& streams=naudio::scenario_streams223;
 check102(streams.size()==3 && optional_audio102::decode_attempts==before+1,"Oversized repeated streams did not share decoded PCM");
 auto clip=streams.front().clip;
 check102(clip && clip->pcm.size()==optional_audio102::max_cached_samples+1 && clip->pcm.front()==.25f,"Oversized PCM changed");
 check102(optional_audio102::samples==0 && optional_audio102::clips.empty(),"Oversized PCM entered strong cache");
 std::array<int16_t,2> out{};naudio::mix(out.data(),1,8000);
 optional_audio102::voice(10);optional_audio102::voice(10);
 check102(streams.size()==4 && streams.front().position==1 && naudio::voices[62].clip==clip,"Overlapping dialogue disturbed earlier effects");
 string102(10,"staredit\\wav\\tone-b.wav");optional_audio102::effect(10);
 check102(streams.back().clip!=clip && streams.back().clip->pcm[0]==-.25f,"Changed mission string retained stale PCM");
 std::weak_ptr<naudio::Clip> old=clip;clip.reset();naudio::stop(62);naudio::clear_game();
 check102(old.expired(),"Stopped oversized PCM remained pinned");
}
static void eviction102(const std::string& directory) {
 for(bool budget:{false,true}) {
  map89(directory+(budget?"/audio-budget102.scx":"/audio-cache102.scx"));optional_audio102::effect(10);
  const auto& streams=naudio::scenario_streams223;std::weak_ptr<naudio::Clip> active=streams.front().clip;
  if(budget)optional_audio102::clip(20);else for(int i=20;i<84;++i)optional_audio102::clip(i);
  check102(!optional_audio102::clips.count(10) && optional_audio102::samples<=optional_audio102::max_cached_samples,"Strong cache did not evict clip");
  auto attempts=optional_audio102::decode_attempts;optional_audio102::effect(10);optional_audio102::voice(10);
  check102(streams.size()==2 && streams.back().clip==active.lock() && naudio::voices[62].clip==active.lock() && optional_audio102::decode_attempts==attempts,"Cache eviction broke active PCM reuse");
  naudio::stop(62);naudio::clear_game();check102(active.expired(),"Weak caches pinned unused normal PCM");
  optional_audio102::effect(10);check102(optional_audio102::decode_attempts==attempts+1,"Expired PCM was not decoded again");
 }
}
static void raw_eviction102(const std::string& directory) {
 for(bool budget:{false,true}) {
  map89(directory+(budget?"/audio-oversized102.scx":"/audio-cache102.scx"));optional_audio102::effect(10);
  auto retained=naudio::scenario_streams223.front().clip;
  if(budget)mission_sound(20);else for(int i=20;i<84;++i)mission_sound(i);
  check102(!g_mission_sounds.count(10),"Raw fixture did not evict clip");
  auto attempts=optional_audio102::decode_attempts;optional_audio102::effect(10);
  check102(naudio::scenario_streams223.back().clip==retained && optional_audio102::decode_attempts==attempts,"Raw eviction broke active sound identity");
  string102(10,"staredit\\wav\\tone-b.wav");optional_audio102::effect(10);
  check102(naudio::scenario_streams223.back().clip!=retained && naudio::scenario_streams223.back().clip->pcm.front()==-.25f,"Raw eviction hid changed authored file");
 }
}
static void scene102(const std::string& map) {
 map89(map,0,true,true);std::vector<uint64_t> hashes{sync89()};std::vector<uint8_t> saved;int audio=0,speech=0;
 auto consume=[&]{std::istringstream lines(std::string(g_campaign->events.begin(),g_campaign->events.end()));g_campaign->events.clear();std::string line;while(std::getline(lines,line)){std::istringstream row(line);int type=0,text=0,sound=0,time=0,unit=0;row>>type>>text>>sound>>time>>unit;std::cerr<<"AUDIO EVENT frame="<<g_ui->st.current_frame<<" "<<line<<"\n";
  if(type==8){check102(bool(optional_audio102::clip(sound)),"Positive authored effect was unavailable");optional_audio102::effect(sound);++audio;}
  if(type==7){check102(optional_audio102::voice(sound)>0,"Positive authored transmission unavailable");check102(text==19&&time==1200,"Authored transmission text/timing changed");++speech;}}};
 for(int frame=1;frame<=240;++frame){step102();const auto before=sync89();consume();check102(sync89()==before,"Presenting authored sound changed simulation");hashes.push_back(before);if(frame==120){saved=net_save();}}
 std::cerr<<"SCENE effects="<<audio<<" speech="<<speech<<" frame="<<g_ui->st.current_frame<<" outcome="<<g_ui->outcome<<"\n";check102(audio==3&&speech==1,"Original positive scene did not execute every authored audio action");
 check102(g_ui->audio_warning_count102==0,"Positive audio scene reported a failed recording");
 auto record=native_replay::save();check102(!record.empty(),"Positive audio scene did not record");
 net_restore(saved);
 for(int frame=121;frame<=240;++frame){step102();check102(sync89()==hashes[frame],"Audio-scene saved continuation diverged");}
 for(int viewer:{0,1}){open_archive(3,"");native_replay::open(record.data(),record.size());native_replay::set_view(viewer);for(int frame=1;frame<=240;++frame){step102();check102(sync89()==hashes[frame],"Audio-scene replay diverged by viewpoint");consume();}}
 std::cout<<"PASS authored PCM/stock/GSM/transmission scene;120 save and480 replay frames\n";
}
static void trace102(int){void* frames[64];int n=backtrace(frames,64);backtrace_symbols_fd(frames,n,2);std::_Exit(139);}
int main(int argc,char**argv){try{signal(SIGSEGV,trace102);
 check102(argc==3,"Usage: native-audio-flow102 CORE FIXTURES");const std::string core=argv[1],directory=argv[2];core89(core);
 failures102(directory);cache102(directory,core);oversized102(directory);eviction102(directory);raw_eviction102(directory);scene102(directory+"/eud-audio102.scx");close_game();
 std::cout<<"PASS "<<checks102<<" audio-flow102 checks\n";return 0;
}catch(const std::exception& ex){std::cerr<<"FAIL "<<ex.what()<<'\n';return 1;}}
