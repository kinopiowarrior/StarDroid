#define main placement105_retained_main
#include "native_ums_integration89.cpp"
#undef main
static_assert(native_replay::ENGINE==105,"Placement progress evidence requires105");
static unsigned checks105=0,saved105=0,replayed105=0;
static void need105(bool value,const char* why){++checks105;need89(value,why);}
static void load105(const std::string& map,unsigned timing=1){
 close_game();open_archive(3,map);int races[8]={1,1,1,1,1,1,1,1},controllers[8]={1,1,0,0,0,0,0,0};
 configured_init(640,480,0,races,controllers,0,true,false,true,nullptr,false,false,true,nullptr,nullptr,0,timing,24);
}
static void tick105(){if(g_ui->st.current_frame%4==0){std::array<std::vector<uint8_t>,8> commands;net_apply_all(commands);}net_step();}
static void negative105(const std::string& map,xy position,const char* direction){
 load105(map);auto& c=*g_campaign;c.eud95_initialize();auto* stale=find89(UnitTypes::Zerg_Scourge,11);need105(stale&&stale->sprite->position==xy(752,6928),"Missing preplaced Scourge witness");
 if(position!=stale->sprite->position)c.move_unit(stale,position);const rect original=stale->unit_finder_bounding_box;need105(original.from==position-xy(12,12)&&original.to==position+xy(11,11),"Preplaced default collision rectangle differs");
 c.eud95_write(0x661940,0x00010001);c.eud95_write(0x661944,0);
 need105(stale->unit_finder_bounding_box.from==original.from&&stale->unit_finder_bounding_box.to==original.to,"DAT write silently reindexed preplaced unit");
 need105(c.unit_sprite_inner_bounding_box(stale).from==position-xy(1,1)&&c.unit_sprite_inner_bounding_box(stale).to==position,"Current DAT geometry did not shrink");
 // An ordinary large air blocker forces the perimeter search. Restrict that
 // search to the exact candidate rectangle observed in original Bounce.
 c.eud95_write(0x6617c8+12*8,0x0040000e);c.eud95_write(0x6617cc+12*8,0x002f000d);
 auto* block=c.create_initial_unit(c.get_unit_type(UnitTypes::Terran_Battlecruiser),xy(784,6800),0);need105(block,"Cannot create initial placement blocker");c.move_unit(block,xy(800,6872));
 if(std::string(direction)=="left"){c.eud95_write(0x6617c8+8*8,0);c.eud95_write(0x6617cc+8*8,0);auto* bridge=c.create_initial_unit(c.get_unit_type(UnitTypes::Terran_Wraith),xy(400,6000),0);need105(bridge,"Cannot create valid first-perimeter blocker");c.move_unit(bridge,xy(752,6936));}
 c.eud95_write(0x6617c8+67*8,0x00100010);c.eud95_write(0x6617cc+67*8,0x000f000f);
 c.eud95_write(0x664080+67*4,c.eud95_read(0x664080+67*4)|4u);
 auto* pending=c.create_unit(UnitTypes::Protoss_High_Templar,xy(800,6872),0);need105(pending&&c.u_flying(pending),"Missing pending air placement unit");
 const auto id=c.get_unit_id(pending);const rect bounds{xy(760,6936),xy(776,6936)};
 std::cout<<"SETUP pending="<<unsigned(pending->unit_type->id)<<" dims="<<pending->unit_type->dimensions.from.x<<","<<pending->unit_type->dimensions.from.y<<".."<<pending->unit_type->dimensions.to.x<<","<<pending->unit_type->dimensions.to.y<<" block="<<unsigned(block->unit_type->id)<<" pos="<<block->sprite->position.x<<","<<block->sprite->position.y<<" cache="<<block->unit_finder_bounding_box.from.x<<","<<block->unit_finder_bounding_box.from.y<<".."<<block->unit_finder_bounding_box.to.x<<","<<block->unit_finder_bounding_box.to.y<<"\n";
 auto saved=net_save();const auto before=world_bytes89();
 auto rejected=[&]{bool failed=false;try{auto result=c.find_unit_placement(c.get_unit(id),xy(800,6872),bounds,true,false);std::cerr<<"UNEXPECTED placement="<<result.first<<" at="<<result.second.x<<","<<result.second.y<<" dir="<<direction<<"\n";}catch(const std::runtime_error& e){std::cout<<"DIAGNOSTIC direction="<<direction<<" message="<<e.what()<<"\n";failed=std::string(e.what()).find(std::string("Unsupported unit placement: non-advancing collision search (")+direction+")")!=std::string::npos;}need105(failed,"Stale DAT placement did not produce explicit nonprogress diagnostic");compare_world89(before,"Rejected placement changed canonical world");};
 rejected();net_restore(saved);rejected();
 std::cout<<"PASS exact preplaced DAT shrink, retained cached bounds, nonprogress diagnostic and saved-state rejection direction="<<direction<<"\n";
}
static void authored105(const std::string& map,bool eud,unsigned timing){
 load105(map,timing);need105(g_ui->game_st.eud_enabled95==eud,"Unexpected ordinary/EUD fixture admission");std::vector<uint64_t> hashes;auto initial=net_save();std::vector<uint8_t> saved;
 for(unsigned frame=0;frame<80;++frame){tick105();hashes.push_back(sync89());if(frame==3){need105(count89(UnitTypes::Zerg_Scourge,0)==2,"Authored CreateUnit did not place two ordinary live units");std::set<std::pair<int,int>> positions;for(auto* u:ptr(g_ui->st.player_units[0]))if(g_ui->unit_is(u,UnitTypes::Zerg_Scourge))positions.emplace(u->sprite->position.x,u->sprite->position.y);need105(positions.size()==2,"Collision placement stacked the two units");saved=net_save();}}
 const auto final=world_bytes89(),recording=native_replay::save();net_restore(saved);
 for(unsigned frame=4;frame<80;++frame){tick105();need105(sync89()==hashes[frame],"Positive placement saved continuation differs");++saved105;}compare_world89(final,"Positive placement save final world differs");
 net_restore(initial);for(unsigned frame=0;frame<80;++frame){tick105();need105(sync89()==hashes[frame],"Frame-zero placement restore differs");++saved105;}compare_world89(final,"Frame-zero placement final world differs");
 native_replay::open(recording.data(),recording.size());native_replay::set_view(1);for(auto expected:hashes){native_step();need105(sync89()==expected,"Positive placement observer replay differs");++replayed105;}compare_world89(final,"Positive placement replay final world differs");
 std::cout<<"PASS ordinary or DAT-before-create placement, native displacement, frame-zero/mid-save and observer replay timing="<<timing<<"\n";
}
int main(int argc,char** argv){try{std::cout<<std::unitbuf;need105(argc==3,"Usage DATA FIXTURES");core89(argv[1]);const std::string dir=argv[2];const std::array<xy,4> positions{{xy(752,6928),xy(776,6960),xy(800,6936),xy(776,6912)}};const char* directions[]={"right","up","left","down"};for(size_t i=0;i<positions.size();++i)negative105(dir+"/eud105-placement-inert.scx",positions[i],directions[i]);for(unsigned timing:{1u,2u})for(auto kind:{"ums","shrink","grow"})authored105(dir+"/eud105-placement-"+kind+".scx",std::string(kind)!="ums",timing);std::cout<<"RESULT {\"engineVersion\":"<<native_replay::ENGINE<<",\"passed\":true,\"checks\":"<<checks105<<",\"savedFrames\":"<<saved105<<",\"replayFrames\":"<<replayed105<<"}\n";return 0;}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
