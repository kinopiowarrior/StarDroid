// Original Poker map: terrain-dependent controls and ordinary Scarab input.
#define main retained_ums89_main
#include "native_ums_integration89.cpp"
#undef main
#include <algorithm>
static_assert(native_replay::ENGINE==110,"Poker acceptance requires engine110");

static unit_t* reaver110(int column) {
 for(auto*u:ptr(g_ui->st.player_units[0]))if(!g_ui->unit_dying(u)&&g_ui->unit_is(u,UnitTypes::Protoss_Reaver)&&u->position==xy(1376+96*column,1536))return u;
 return nullptr;
}
static std::set<uint32_t> card110(int column) {
 std::set<uint32_t> result;
 for(int p=0;p<12;++p)for(auto*u:ptr(g_ui->st.player_units[p]))if(!g_ui->unit_dying(u)&&!g_ui->ut_turret(u)&&u->position==xy(1376+96*column,1440))result.insert(g_ui->get_unit_id(u).raw_value);
 return result;
}
static void input110(bool enabled) {
 if(!enabled||g_ui->st.current_frame!=600)return;
 auto*u=reaver110(0);need89(u&&!g_ui->us_hidden(u)&&g_ui->u_completed(u),"First card control is not usable");
 uint32_t id=g_ui->get_unit_id(u).raw_value;g_ui->cmds.select(&id,1);g_ui->cmds.train_fighter();
 std::cout<<"INPUT frame=600 reaver="<<id<<" command=Scarab\n";
}
static void init110(const char*path,unsigned timing) {
 close_game();open_archive(3,path);auto chk=read_asset(3,"staredit/scenario.chk");auto owners=owner_bytes89(chk,"OWNR"),side=owner_bytes89(chk,"SIDE");int races[8]{},controllers[8]{};
 for(int p=0;p<8;++p){races[p]=side[p]<3?side[p]:1;controllers[p]=(owners[p]==6||owners[p]==2)?(p==0?1:0):(owners[p]==5||owners[p]==1?2:0);}
 configured_init(640,480,0,races,controllers,2,true,false,false,nullptr,false,false,true,nullptr,nullptr,0,timing,24,0);
 need89(g_campaign&&!g_campaign->melee_ai&&g_ui->game_st.eud_enabled95,"Poker must use strict EUD UMS");
}
int main(int argc,char**argv) {try{
 std::cout<<std::unitbuf;need89(argc==5,"Usage CORE ORIGINAL_MAP TIMING INPUT");core89(argv[1]);unsigned timing=std::atoi(argv[3]);bool input=std::atoi(argv[4])!=0;init110(argv[2],timing);
 std::vector<uint64_t> hashes;std::vector<uint8_t> saved,expected;std::set<uint32_t> initialCard;bool controls=false,changed=false,queued=false;int scarabs=0;
 for(int f=0;f<1200&&!g_ui->outcome;++f){
  if(f==600){initialCard=card110(0);need89(!initialCard.empty(),"First card missing before input");}
  input110(input);native_step();hashes.push_back(sync89());
  if(g_ui->st.current_frame==500){controls=true;for(int c=0;c<5;++c){auto*u=reaver110(c);controls=controls&&u&&!g_ui->us_hidden(u)&&g_ui->u_completed(u);if(u)std::cout<<"CONTROL column="<<c<<" id="<<g_ui->get_unit_id(u).raw_value<<" hidden="<<g_ui->us_hidden(u)<<"\n";}need89(controls,"All five card-changing Reavers must spawn visibly");}
  if(g_ui->st.current_frame==560)saved=save_game();
  if(f>=600){if(auto*u=reaver110(0))queued=queued||!u->build_queue.empty();scarabs=std::max(scarabs,count89(UnitTypes::Protoss_Scarab,0));auto current=card110(0);if(!current.empty()&&current!=initialCard){changed=true;if(f<650)std::cout<<"CARD_CHANGE frame="<<f+1<<"\n";}}
  if(g_ui->st.current_frame%240==0)render89();
 }
 need89(g_ui->st.current_frame==1200&&!g_ui->outcome,"Poker stopped before control acceptance");need89(controls,"No visible controls observed");need89(input?changed:!changed,input?"Scarab input did not replace the selected card":"Card changed without requested input");
 need89(g_ui->st.eud95.recovered109==0&&g_campaign->ai_error.empty(),"Original Poker required recovery or had an AI error");need89(g_ui->eud96_graphics_fallbacks96==0,"Original Poker used unsupported graphics fallback");
 g_ui->screen_pos=xy(1256,1312);capture89();expected=world_bytes89();auto replay=native_replay::save();need89(!saved.empty()&&!replay.empty(),"Poker checkpoint/replay missing");
 restore_game(saved);need89(g_ui->st.current_frame==560,"Checkpoint frame mismatch");while(g_ui->st.current_frame<1200&&!g_ui->outcome){input110(input);native_step();}compare_world89(expected,"Poker card continuation diverged after restore");
 native_replay::open(replay.data(),replay.size());for(size_t i=0;i<hashes.size();++i){native_step();need89(sync89()==hashes[i],"Poker exact-frame replay diverged");}compare_world89(expected,"Poker replay final world diverged");
 std::cout<<"RESULT {\"engineVersion\":110,\"passed\":true,\"timingProfile\":"<<timing<<",\"inputEnabled\":"<<(input?"true":"false")<<",\"frames\":1200,\"visibleReavers\":5,\"cardChanged\":"<<(changed?"true":"false")<<",\"trainingObserved\":"<<(queued?"true":"false")<<",\"peakScarabs\":"<<scarabs<<",\"saveVerified\":true,\"replayVerified\":true,\"recoveredOperations\":0,\"fullPlaythrough\":false}\n";return 0;
 }catch(const std::exception&e){std::cerr<<"RESULT {\"engineVersion\":110,\"passed\":false,\"error\":"<<json89(e.what())<<"}\n";return 1;}}
