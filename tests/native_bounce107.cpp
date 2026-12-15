// Original map only: observe startup and reproduce its precise rejected state.
#define main bounce107_unused_main89
#include "native_ums_integration89.cpp"
#undef main
static_assert(native_replay::ENGINE==107,"Bounce diagnosis must use engine107");
static unsigned checks107=0;
static void need107(bool yes,const char* why){++checks107;need89(yes,why);}
static void tick107(){if(!net_active){native_step();return;}if(g_ui->st.current_frame%4==0){std::array<std::vector<uint8_t>,8> commands;net_apply_all(commands);}net_step();}
static unit_t* stale107(){for(int p=0;p<12;++p)for(auto*u:ptr(g_ui->st.player_units[p]))if(g_ui->unit_is(u,UnitTypes::Zerg_Scourge)&&u->sprite&&u->sprite->position==xy(752,6928))return u;return nullptr;}
int main(int argc,char**argv){try{
 std::cout<<std::unitbuf;need107(argc==5,"Usage DATA MAP TIMING occupied|solo|lan");core89(argv[1]);const unsigned timing=std::stoul(argv[3]);const std::string mode=argv[4];const bool solo=mode=="solo",lan=mode=="lan";need107(solo||lan||mode=="occupied","Unknown roster mode");
 open_archive(3,argv[2]);auto chk=read_asset(3,"staredit/scenario.chk");auto owners=owner_bytes89(chk,"OWNR"),side=owner_bytes89(chk,"SIDE");int races[8]{},controllers[8]{},local=-1,humans=0;std::array<std::string,8> names;
 for(int p=0;p<8;++p){races[p]=side[p]<3?side[p]:1;if(owners[p]==6||owners[p]==2){controllers[p]=1;++humans;if(local<0)local=p;}else if(owners[p]==5||owners[p]==1)controllers[p]=2;names[p]="Corpus player "+std::to_string(p+1);}
 need107(local>=0&&humans>1,"Original human slots changed");if(solo||lan)for(int p=0;p<8;++p)if(p!=local&&controllers[p]==1)controllers[p]=0;
 configured_init(640,480,local,races,controllers,2,true,false,!solo,nullptr,false,false,true,nullptr,&names,local,timing,24);
 need107(g_campaign&&g_ui->game_st.eud_enabled95,"Original EUD program absent");need107(g_campaign->network_scenario==!solo&&net_active==!solo,"Session mode differs");auto*u=stale107();need107(u,"Original stationary Scourge witness absent");const auto initial=u->unit_finder_bounding_box;need107(initial.from==xy(740,6916)&&initial.to==xy(763,6939),"Original cached rectangle differs");need107(u->unit_type->dimensions.from==xy(12,12)&&u->unit_type->dimensions.to==xy(11,11),"Original pre-trigger dimensions differ");
 std::vector<uint64_t> hashes;for(int n=0;n<8;++n){tick107();hashes.push_back(sync89());if(g_ui->st.current_frame>=2){u=stale107();need107(u&&u->unit_type->dimensions.from==xy(1,1)&&u->unit_type->dimensions.to==xy(0,0),"Authored raw DAT shrink did not occur");need107(u->unit_finder_bounding_box.from==initial.from&&u->unit_finder_bounding_box.to==initial.to,"Stationary cached rectangle changed");}}
 need107(g_ui->st.current_frame==8&&!g_ui->outcome,"Original startup prefix terminated");auto saved=solo?save_game():net_save();const auto savedWorld=world_bytes89();auto replay=native_replay::save();
 auto failure=[&](){std::string error;try{tick107();need107(g_ui->st.current_frame==9,"Missing frame9");tick107();}catch(const std::exception&e){error=e.what();}need107(error=="Unsupported unit placement: non-advancing collision search (right)","Expected exact placement boundary changed");need107(g_ui->st.current_frame==10,"Placement boundary frame differs");return std::make_pair(error,sync89());};
 auto first=failure();const auto trigger=g_ui->st.eud95.current;const unsigned owner=g_ui->st.eud95.owner;need107(trigger!=0,"No original triggering EUD node");
 if(solo)restore_game(saved);else net_restore(saved);compare_world89(savedWorld,"Before-boundary saved world differs");auto second=failure();need107(first==second&&g_ui->st.eud95.current==trigger&&g_ui->st.eud95.owner==owner,"Restored boundary differs");
 native_replay::open(replay.data(),replay.size());for(auto hash:hashes){native_step();need107(sync89()==hash,"Startup prefix replay differs");}need107(g_ui->st.current_frame==8,"Startup replay frame count differs");compare_world89(savedWorld,"Startup replay final world differs");
 std::cout<<"RESULT {\"engineVersion\":"<<native_replay::ENGINE<<",\"diagnosticPassed\":true,\"mapCompatibilityPassed\":false,\"timingProfile\":"<<timing<<",\"mode\":"<<json89(mode)<<",\"frame\":10,\"trigger\":"<<trigger<<",\"owner\":"<<owner<<",\"checks\":"<<checks107<<",\"savedPrefixFrames\":1,\"replayedPrefixFrames\":8,\"restoredBoundaryIdentical\":true,\"productionModified\":false}\n";close_game();return 0;
}catch(const std::exception&e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
