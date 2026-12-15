// Real 1.16.1 frame-interval table, canonical raw values and native pacing.
#define main ums_speed97_retained_main
#include "native_ums_integration89.cpp"
#undef main
static int checks96=0,local96=-1;
static std::vector<int> humans96;
static void need96(bool value,const char* why){++checks96;need89(value,why);}
static void load96(const std::string& map,int viewpoint=-1,bool solo=false){
 close_game();open_archive(3,map);auto chk=read_asset(3,"staredit/scenario.chk");
 auto owners=owner_bytes89(chk,"OWNR"),side=owner_bytes89(chk,"SIDE");
 int races[8]{},controllers[8]{};local96=-1;humans96.clear();
 for(int p=0;p<8;p++){
  races[p]=side[p]<3?side[p]:1;
  if(owners[p]==6||owners[p]==2){controllers[p]=1;humans96.push_back(p);if(local96<0)local96=p;}
  else if(owners[p]==5||owners[p]==1)controllers[p]=2;
 }
 if(viewpoint>=0){need96(viewpoint<8&&controllers[viewpoint]==1,"Viewpoint is not an authored human slot");local96=viewpoint;}
 need96(local96>=0,"Map has no authored human slot");
 if(solo)for(int p:humans96)if(p!=local96)controllers[p]=0;
 configured_init(640,480,local96,races,controllers,2,true,false,!solo&&humans96.size()>1,nullptr,false,false,true);
 need96(g_campaign&&!g_campaign->melee_ai,"Map did not enter its authored scenario");
 need96(g_ui->game_st.eud_enabled95,"Map's EUD program was not recognized");
 std::cout<<"PHASE loaded viewpoint="<<local96<<" humans="<<humans96.size()<<" solo="<<solo<<" units="<<all89()<<"\n";
}
#include "eud_resource_checks97.h"
int main(int argc,char** argv){try{
 need96(argc==3,"Usage: native-eud-speed97 CORE EUD_MAP");core89(argv[1]);load96(argv[2]);g_campaign->eud95_initialize();resource_checks97();
 const std::array<uint32_t,7> expected{{167,111,83,67,56,48,42}};
 for(unsigned i=0;i<7;++i){need96(g_campaign->eud95_read(0x5124d8+i*4)==expected[i],"Original retail speed table differs");need96(g_campaign->eud97_frame_ms97(i)==0,"Unchanged table overrides user speed");}
 need96(value_query(44,6)==0,"Default table changed application pacing");
 for(unsigned i=0;i<7;++i){const uint32_t address=0x5124d8+i*4;uint32_t raw=expected[i];
  for(uint32_t value:{21u,0u,0xffffffffu,0x80000000u,65537u}){
   g_campaign->eud95_write(address,value);need96(g_campaign->eud95_read(address)==value,"Speed write lost raw DWORD bits");
   int ms=g_campaign->eud97_frame_ms97(i);need96(ms==int(std::max<uint32_t>(1,std::min<uint32_t>(value,0x7fffffffu))),"Effective frame delay is invalid");need96(value_query(44,i)==ms,"Application selected-speed index differs");
  }
  g_campaign->eud95_write(address,raw);
 }
 uint32_t untouched=0x12345678;need96(!g_campaign->eud97_read_speed97(0x5124d9,untouched)&&untouched==0x12345678,"Unaligned speed access admitted");
 need96(!g_campaign->eud97_write_speed97(0x5124f4,3,0xffffffff),"Replay interval table was accidentally aliased");
 need96(g_campaign->eud97_frame_ms97(7)==0,"Out-of-range speed index admitted");
 g_campaign->eud95_write(0x5124f0,0x11223344);need96(g_campaign->eud97_write_speed97(0x5124f0,0xaabbccdd,0x00ff00ff),"Masked table write rejected");
 need96(g_campaign->eud95_read(0x5124f0)==0x11bb33dd,"Masked table write changed unselected bytes");
 g_campaign->eud95_write(0x5124f0,21);need96(value_query(44,6)==21,"Application pacing ignored authored21ms");
 auto world=world89();auto hash=sync89();auto saved=net_save();g_campaign->eud95_write(0x5124f0,42);
 need96(sync89()!=hash&&world89()!=world,"Authored speed absent from lockstep/save state");net_restore(saved);
 need96(sync89()==hash&&world89()==world,"Speed save round-trip changed world");need96(g_campaign->eud95_read(0x5124f0)==21&&value_query(44,6)==21,"Saved speed interval was not restored");
 g_campaign->eud95_write(0x5124f0,0xffffffff);saved=net_save();g_campaign->eud95_write(0x5124f0,42);net_restore(saved);
 need96(g_campaign->eud95_read(0x5124f0)==0xffffffff&&value_query(44,6)==0x7fffffff,"Raw high speed value rejected by save or pacing boundary");
 load96(argv[2]);g_campaign->eud95_initialize();need96(g_campaign->eud95_read(0x5124f0)==42&&value_query(44,6)==0,"Speed edit leaked into another match");
 close_game();need96(value_query(44,6)==0,"Closed game retained speed override");std::cout<<"PASS "<<checks96<<" EUD speed97 checks\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}}
