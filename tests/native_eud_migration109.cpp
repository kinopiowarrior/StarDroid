// Read genuine schema15/16/17/18 full saves; the candidate never creates old inputs.
#define main migration109_retained_integration_main
#include "native_ums_integration89.cpp"
#undef main
#include <filesystem>

static unsigned migrated104=0,continuation104=0,captured104=0,fresh_layout109=0;
struct fixture104 {
 std::string label,map,file;unsigned frame=0,profile=0,damage=0,redraw=0;
 int image_index=-1,image_id=-1;unsigned remap=0;
};
static std::vector<uint8_t> bytes104(const std::filesystem::path& path){
 std::ifstream in(path,std::ios::binary);need89(bool(in),"Cannot open genuine migration input");
 return std::vector<uint8_t>(std::istreambuf_iterator<char>(in),{});
}
static uint64_t version104(const std::vector<uint8_t>& bytes){
 need89(bytes.size()>=16,"Save header truncated");uint64_t value=0;
 for(unsigned i=0;i<8;++i)value|=uint64_t(bytes[8+i])<<(8*i);return value;
}
static void load104(const fixture104& f){
 close_game();open_archive(3,f.map);
 int races[]={2,0,1,1,1,1,2,1},controllers[]={1,0,0,0,0,0,2,0},teams[]={1,2,3,4,5,6,7,8};
 configured_init(640,480,0,races,controllers,0,true,false,false,teams,false,false,true,nullptr,nullptr,0,f.profile,24);
 need89(g_campaign&&g_ui->game_st.eud_enabled95==(f.profile!=0),"Fixture EUD mode differs");
 need89(g_ui->st.eud95.repulse_layout109==1,"Fresh game did not select the low repulse allocation");
 // Preserve a coherent fresh layout1 world before restoring genuine legacy
 // layout0 pointers. Relabeling an old world would not prove migration safety.
 auto& free=g_ui->st.units_container.free_list;need89(!free.empty(),"Fresh fixture has no free unit slot");
 const size_t free_index=free.front().index;free.front().shield_construction_rate=fp8::from_raw(0x1357);
 auto fresh=save_game();need89(version104(fresh)==19,"Fresh writer did not use schema19");
 g_ui->st.eud95.repulse_layout109=0;free.front().shield_construction_rate={};restore_game(fresh);
 need89(g_ui->st.eud95.repulse_layout109==1,"Schema19 lost the fresh repulse allocation layout");
 need89(g_ui->st.units_container.try_get(free_index)->shield_construction_rate.raw_value==0x1357,"Schema19 lost a dormant free-unit shield construction rate");++fresh_layout109;
}
static image_t* image104(const fixture104& f){
 if(f.image_index<0)return nullptr;
 auto* image=g_ui->st.images_container.try_get(size_t(f.image_index));
 need89(image&&image->image_type&&int(image->image_type->id)==f.image_id,"Saved image identity differs");
 need89(image->modifier==9,"Saved image modifier differs");return image;
}
static void defaults104(const fixture104& f,unsigned schema){
 auto& e=g_ui->st.eud95;
 need89(e.options109==0&&e.recovered109==0&&e.last_recovery_kind109==0&&e.last_recovery_address109==0,"Old save did not default all schema19 EUD options/recovery fields");
 need89(e.repulse_layout109==0,"Old save did not retain the legacy high repulse allocation");
 for(const auto& unit:g_ui->st.units_container.free_list)need89(unit.shield_construction_rate.raw_value==0,"Old save retained a future free-unit shield construction rate");
 const eud_pause104::table expected_quotas{{0,1,2,3,4,5,254,255}};
 need89(e.pause_remaining104==(schema>=17&&f.profile?expected_quotas:eud_pause104::defaults)&&!e.game_paused104,"Old save lost/defaulted pause quota/state incorrectly");
 const bool preserved105=schema>=18&&f.profile;
 for(size_t i=0;i<g_ui->st.eud_pointer105.size();++i){const auto& pointer=g_ui->st.eud_pointer105[i];
  if(preserved105&&i==0)need89(pointer.flags==8&&pointer.x==321&&pointer.y==123,"Genuine105 pointer state was lost");
  else need89(eud_mouse105::empty(pointer),"Old save retained future mouse capture/coordinates");
 }
 need89(e.drop_last_closed105==(preserved105?f.frame*42u:uint32_t(0u-120000u))&&e.drop_remaining105==(preserved105?7u:45u),"Legacy disconnect clock defaults/preservation differ");
 for(size_t i=0;i<g_ui->st.eud_chat_recipients105.size();++i)need89(g_ui->st.eud_chat_recipients105[i]==(preserved105&&i==0?3:255),"Legacy chat recipient defaults/preservation differ");
 for(size_t i=0;i<g_ui->st.eud_command_buffers105.size();++i){const auto& queue=g_ui->st.eud_command_buffers105[i];
  need89(queue.used==0,"Legacy queued-command length differs");
  for(auto byte:queue.bytes)need89(byte==(preserved105&&i==0?0xa5:0),"Legacy queued-command backing bytes differ");
 }
 for(const auto* unit:ptr(g_ui->st.visible_units)){
  need89(unit->unused_0x08c105==(preserved105?0x1234:0),"Legacy per-unit word08C defaults/preservation differ");
  need89(!unit->ctf_placed105&&!unit->ctf_carrier105,"Old save retained future flag placement/carrier state");
 }
 need89(g_ui->st.current_frame==int(f.frame)&&!g_ui->outcome,"Old save did not restore an active frame120 world");
 need89(e.timing_profile99==f.profile,"Old save lost its timing profile");
 if(schema==15){
  need89(e.damage_factors103==eud_damage_defaults103,"Schema15 did not default damage factors");
  need89(!eud_redraw103::dirty(e.screen_redraw_tiles103),"Schema15 retained future redraw state");
 }else{
  need89(e.damage_factors103[6]==f.damage,"Schema16 lost authored damage factor");
  need89(e.screen_redraw_tiles103[17]==f.redraw,"Schema16 lost authored redraw request");
 }
 if(auto* image=image104(f)){
  need89(image->remap_palette104==f.remap,"Schema16 capture did not derive from restored DAT overlay");
  // Inspect the restored native DAT directly: an EUD memory read increments
  // canonical read counters and would perturb the continuation under test.
  need89(image->image_type->color_shift==(schema>=17?5u:f.remap),"Saved DAT overlay was not restored");
  ++captured104;
 }
 // Check every allocated live image, not only the deliberately changed one.
 auto& pool=g_ui->st.images_container;using pool_t=std::decay_t<decltype(pool)>;
 std::unordered_set<const image_t*> free;for(const auto& image:pool.free_list)free.insert(&image);
 for(size_t offset=0;offset<pool.size;++offset){const size_t index=pool_t::index_for(offset);
  const auto* image=pool.try_get(index);if(free.count(image)||eud95_pool_retired95(e.pools[2],index))continue;
  const unsigned expected=image->modifier==9&&image->image_type?image->image_type->color_shift:0;
  if(schema<17)need89(image->remap_palette104==expected,"Migrated live image capture differs from restored DAT");
 }
 for(const auto& fog:g_ui->fog_snapshots)for(const auto& image:fog.images){
  const unsigned expected=image.modifier==9&&image.image_type?image.image_type->color_shift:0;
  if(schema<17)need89(image.remap_palette104==expected,"Migrated fog image capture differs from restored DAT");
 }
}
static void dirty104(const fixture104& f){
 auto& e=g_ui->st.eud95;e.pause_remaining104.fill(0);e.game_paused104=true;
 e.options109=3;e.recovered109=9;e.last_recovery_kind109=7;e.last_recovery_address109=0x12345678u;e.repulse_layout109=1;
 for(auto& unit:g_ui->st.units_container.free_list)unit.shield_construction_rate=fp8::from_raw(0x2468);
 for(auto& pointer:g_ui->st.eud_pointer105){pointer.flags=2;pointer.x=222;pointer.y=111;}
 e.drop_last_closed105=321u;e.drop_remaining105=11;
 g_ui->st.eud_chat_recipients105.fill(7);
 for(auto& queue:g_ui->st.eud_command_buffers105){queue.bytes.fill(0x5a);queue.used=512;}
 for(auto* unit:ptr(g_ui->st.visible_units)){
  unit->unused_0x08c105=0x5678;
  unit->ctf_placed105=true;unit->ctf_carrier105=unit;
 }
 e.damage_factors103[6]=991;e.screen_redraw_tiles103[17]=255;
 if(f.image_id>=0)g_campaign->eud95_write_bytes(0x669a40u+unsigned(f.image_id),7,1);
 for(auto* unit:ptr(g_ui->st.player_units[0]))if(unit->sprite&&unit->sprite->main_image)
  unit->sprite->main_image->remap_palette104=7;
}
static void current_fields104(const fixture104& f,std::vector<uint8_t>& old,unsigned schema){
 restore_game(old);defaults104(f,schema);
 if(!f.profile)return;
 auto& e=g_ui->st.eud95;
 const eud_pause104::table quotas{{0,1,2,3,4,5,254,255}};
 e.pause_remaining104=quotas;e.game_paused104=true;
 e.options109=1;e.recovered109=9;e.last_recovery_kind109=7;e.last_recovery_address109=0x12345678u;
 if(image104(f))g_campaign->eud95_write_bytes(0x669a40u+unsigned(f.image_id),5,1);
 auto current=save_game();need89(version104(current)==19,"Current writer did not use schema19");
 e.pause_remaining104.fill(3);e.game_paused104=false;
 e.options109=0;e.recovered109=0;e.last_recovery_kind109=0;e.last_recovery_address109=0;
 if(auto* image=image104(f))image->remap_palette104=6;
 restore_game(current);
 need89(g_ui->st.eud95.options109==1&&g_ui->st.eud95.recovered109==9&&g_ui->st.eud95.last_recovery_kind109==7&&g_ui->st.eud95.last_recovery_address109==0x12345678u,"Schema19 lost recovery options/count/last failure metadata");
 need89(g_ui->st.eud95.repulse_layout109==0,"Schema19 relabeled migrated legacy repulse pointers");
 need89(g_ui->st.eud95.pause_remaining104==quotas&&g_ui->st.eud95.game_paused104,"Schema19 lost pause quota/state");
 if(auto* image=image104(f)){
  need89(image->remap_palette104==f.remap,"Schema19 recomputed existing capture from later DAT");
  need89(image->image_type->color_shift==5,"Schema19 lost independent later DAT edit");
 }
}
static void run104(const std::filesystem::path& dir,unsigned schema){
 std::ifstream manifest(dir/"manifest.tsv");need89(bool(manifest),"Missing genuine fixture manifest");
 std::string line;unsigned count=0;
 while(std::getline(manifest,line)){
  std::vector<std::string> columns;std::istringstream split(line);std::string value;
  while(std::getline(split,value,'\t'))columns.push_back(value);
  need89(columns.size()==(schema>=16?10u:5u),"Unexpected manifest columns");
  fixture104 f;f.label=columns[0];f.map=columns[1];f.file=columns[2];f.frame=std::stoul(columns[3]);f.profile=std::stoul(columns[4]);
  if(schema>=16){f.damage=std::stoul(columns[5]);f.redraw=std::stoul(columns[6]);f.image_index=std::stoi(columns[7]);f.image_id=std::stoi(columns[8]);f.remap=std::stoul(columns[9]);}
  auto old=bytes104(dir/f.file);need89(version104(old)==schema,"Input is not the claimed old save schema");
  load104(f);dirty104(f);restore_game(old);defaults104(f,schema);
  auto current=save_game();need89(version104(current)==19,"Migrated save did not re-encode as schema19");
  const auto initial=world_bytes89();std::vector<uint64_t> hashes;
  for(unsigned i=0;i<120;++i){const auto before=g_ui->st.current_frame;native_step();
   need89(g_ui->st.current_frame==before+1&&!g_ui->outcome,"Migration continuation failed to advance");
   hashes.push_back(sync89());++continuation104;
  }
  const auto final=world_bytes89();
  for(unsigned branch=0;branch<2;++branch){
   dirty104(f);if(branch)restore_game(current);else restore_game(old);defaults104(f,schema);
   compare_world89(initial,"Migration reread changed canonical frame120 world");
   for(unsigned i=0;i<120;++i){const auto before=g_ui->st.current_frame;native_step();
    need89(g_ui->st.current_frame==before+1&&!g_ui->outcome,"Restored continuation failed to advance");
    need89(sync89()==hashes[i],"Old/current saved continuation hash diverged");++continuation104;
   }
   compare_world89(final,"Old/current saved continuation world differs");
  }
  current_fields104(f,old,schema);++count;++migrated104;
  std::cout<<"PASS genuine schema"<<schema<<' '<<f.label<<" ->19, 3x120 actual continuation frames\n";
 }
 need89(count==3,"Expected ordinary, Classic and Modern genuine saves");
}
int main(int argc,char** argv){try{
 std::cout.setf(std::ios::unitbuf);need89(argc==9,"Usage: native-eud-migration109 CORE SCHEMA15_SAVES SCHEMA16_SAVES SCHEMA17_SAVES SCHEMA18_105_SAVES SCHEMA18_106_SAVES SCHEMA18_107_SAVES SCHEMA18_108_SAVES");
 need89(native_replay::ENGINE==109,"Migration tests require candidate109");core89(argv[1]);
 run104(argv[2],15);run104(argv[3],16);run104(argv[4],17);run104(argv[5],18);run104(argv[6],18);run104(argv[7],18);run104(argv[8],18);close_game();
 std::cout<<"RESULT {\"testedBuild\":109,\"targetSchema\":19,\"genuineOldSaves\":"<<migrated104
  <<",\"freshLayoutRoundtrips\":"<<fresh_layout109<<",\"freeUnitRateRoundtrips\":"<<fresh_layout109<<",\"actualContinuationFrames\":"<<continuation104<<",\"nondefaultRemapRestorations\":"<<captured104
  <<",\"checks\":"<<checks89<<"}\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
