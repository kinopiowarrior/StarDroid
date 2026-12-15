// Real runtime admission and legacy saves, plus Java/native classifier agreement.
#define main retained_ums89_main
#include "native_ums_integration89.cpp"
#undef main
static_assert(native_replay::ENGINE==116,"Final map admission acceptance requires engine116");
static std::vector<uint8_t> bytes116(const std::string& path){std::ifstream f(path,std::ios::binary);need89(f.good(),"Cannot read fixture");return {std::istreambuf_iterator<char>(f),std::istreambuf_iterator<char>()};}
static void init116(const char* path,bool expansion,bool ums,bool network=false) {
 open_archive(3,path);auto chk=read_asset(3,"staredit/scenario.chk");auto owners=owner_bytes89(chk,"OWNR"),side=owner_bytes89(chk,"SIDE");int races[8]{},controllers[8]{};int local=-1;
 for(int p=0;p<8;++p){races[p]=side[p]<3?side[p]:1;if(owners[p]==6||owners[p]==2){if(local<0){local=p;controllers[p]=1;}}else if(owners[p]==5||owners[p]==1)controllers[p]=2;}
 if(!ums){local=0;for(int p=0;p<8;++p){controllers[p]=p==0?1:p==1?2:0;races[p]=1;}}
 need89(local>=0,"No human slot in fixture");configured_init(640,480,local,races,controllers,2,expansion,false,network,nullptr,false,false,ums,nullptr,nullptr,0,ums?2:0,24,0);
}
int main(int argc,char**argv){try{
 std::cout<<std::unitbuf;need89(argc==6,"Usage CORE FIXTURES WEAVE POKER BLOOD_BATH");
 int parity=0;std::ifstream manifest(std::string(argv[2])+"/manifest.txt");need89(manifest.good(),"Missing Java fixture manifest");int expected;std::string file;
 while(manifest>>expected>>file){auto b=bytes116(std::string(argv[2])+"/"+file);auto actual=stardroid_map116::classify(b.data(),b.size());if(actual!=expected)throw std::runtime_error("Java/native classification mismatch: "+file);++parity;}
 need89(parity>500,"Insufficient classifier coverage");core89(argv[1]);
 init116(argv[3],false,false);for(int i=0;i<16;i++)native_step();need89(!g_skirmish_expansion&&!g_ui->game_st.tech_available[0][TechTypes::Mind_Control],"Legacy Classic Weave did not retain Classic rules");
 auto saved=save_game();for(int i=0;i<16;i++)native_step();auto continued=world_bytes89();restore_game(saved);for(int i=0;i<16;i++)native_step();compare_world89(continued,"Classic Weave legacy save continuation diverged");
 // Reject before close_game, preserving live world and game configuration.
 auto before=world_bytes89();auto* ui=g_ui;int frame=g_ui->st.current_frame;bool expansion=g_skirmish_expansion,networkActive=net_active;int aiLevel=g_terran_ai_level,botSlot=custom_bot_slot,remaining=net_remaining,rejected=0;
 for(bool network:{false,true}){bool caught=false;try{init116(argv[4],false,true,network);}catch(const std::exception& e){caught=std::string(e.what()).find("requires Brood War")!=std::string::npos;}
  need89(caught,"Poker Classic UMS did not produce explicit Brood War error");need89(g_ui==ui&&g_ui->st.current_frame==frame&&g_skirmish_expansion==expansion&&net_active==networkActive&&g_terran_ai_level==aiLevel&&custom_bot_slot==botSlot&&net_remaining==remaining,"Rejected Poker launch replaced running world/configuration");compare_world89(before,"Rejected Poker launch mutated world");++rejected;
 }
 init116(argv[4],true,true);for(int i=0;i<500;i++)native_step();need89(g_ui->game_st.eud_enabled95&&g_campaign&&!g_campaign->melee_ai,"Poker Brood War did not run EUD UMS");need89(g_ui->st.current_frame==500&&!g_ui->outcome,"Poker Brood War failed to advance");need89(count89(UnitTypes::Protoss_Dark_Archon,0)>0,"Poker Dark Archon missing in Brood War");need89(g_ui->st.eud95.recovered109==0&&g_campaign->ai_error.empty(),"Poker required recovery during admission smoke");
 init116(argv[5],false,true);need89(!g_skirmish_expansion&&g_campaign&&g_campaign->use_map_settings,"Blood Bath Classic UMS did not initialize");native_step();
 std::cout<<"RESULT {\"passed\":true,\"engineVersion\":"<<native_replay::ENGINE<<",\"checks\":"<<checks89<<",\"javaNativeFixtureParity\":"<<parity<<",\"pokerClassicRejectedContexts\":"<<rejected<<",\"rejectionPreservesWorld\":true,\"legacyClassicWeaveSaveContinuation\":true,\"pokerBroodWarFrames\":500,\"pokerDarkArchonPresent\":true,\"bloodBathClassicUmsAllowed\":true,\"fullPlaythrough\":false}\n";return 0;
 }catch(const std::exception&e){std::cerr<<"RESULT {\"passed\":false,\"error\":"<<json89(e.what())<<"}\n";return 1;}}
