// Read-only acceptance probe of the caller-owned, unchanged Poker Defense7.1.4.
// A passing validation means the documented strict blocker was reproduced;
// it never means the map is playable or that failed EUD operations were skipped.
#define main retained_ums168_main
#include "native_ums_integration89.cpp"
#undef main
#include <algorithm>

static std::string text168(){
 std::string out;const auto& bytes=g_ui->st.eud95.text_bytes96[0];
 for(unsigned r=0;r<13;++r){const auto*p=bytes.data()+r*218;for(unsigned i=0;i<218&&p[i];++i)if(p[i]>=32)out+=char(p[i]);out+='\n';}return out;
}
static unsigned cards168(){unsigned n=0;auto&c=*g_campaign;for(auto*u:ptr(c.st.player_units[0]))if(!c.unit_dying(u)&&u->unit_type->id==UnitTypes::Protoss_Dark_Templar&&u->position.y==1488&&u->position.x>=1504&&u->position.x<=1888)++n;return n;}
static void init168(const char* path,unsigned timing,unsigned options,bool legacy){
 close_game();open_archive(3,path);auto chk=read_asset(3,"staredit/scenario.chk");auto own=owner_bytes89(chk,"OWNR"),side=owner_bytes89(chk,"SIDE");int races[8]{},controllers[8]{};
 for(int p=0;p<8;++p){races[p]=side[p]<3?side[p]:1;controllers[p]=(own[p]==6||own[p]==2)?(p==0?1:0):(own[p]==5||own[p]==1?2:0);}
 configured_init(640,480,0,races,controllers,2,true,false,false,nullptr,false,false,true,nullptr,nullptr,0,timing,24,options);
 if(legacy)g_ui->st.eud_fields168=false;
 need89(g_campaign&&g_ui->game_st.eud_enabled95&&!g_campaign->melee_ai&&!(g_ui->st.eud95.options109&1u),"Poker requires strict UMS");
}
static void detail168(){
 auto&c=*g_campaign;
 std::cout<<"STATE frame="<<c.st.current_frame<<" units="<<all89()<<" P1cards="<<cards168()<<" CP="<<std::hex<<c.st.eud95.cp<<" trigger="<<c.st.eud95.current<<std::dec<<"\n";
 std::cout<<"TEXT "<<json89(text168())<<"\n";
 for(const auto& entry:c.eud95_read_shadow){
   std::cout<<"READONLY_SHADOW address="<<std::hex<<entry.first<<" original="<<entry.second.first<<" pending="<<entry.second.second<<std::dec;
   if(entry.first>=c.eud95_unit_base&&entry.first-c.eud95_unit_base<1700*c.eud95_unit_stride){const auto slot=(entry.first-c.eud95_unit_base)/c.eud95_unit_stride,off=(entry.first-c.eud95_unit_base)%c.eud95_unit_stride;auto*u=c.st.units_container.try_get(slot);std::cout<<" slot="<<slot<<" offset="<<off;if(u)std::cout<<" type="<<unsigned(u->unit_type->id)<<" owner="<<u->owner<<" xy="<<u->position.x<<","<<u->position.y;}
   std::cout<<"\n";
 }
}
int main(int argc,char**argv){
 std::cout<<std::unitbuf;
 try{
  need89(argc==6,"Usage CORE MAP TIMING OPTIONS EXPECTATION(legacy|wireframe|control)");
  core89(argv[1]);const unsigned timing=std::atoi(argv[3]),options=std::atoi(argv[4]);const std::string expected=argv[5];
  init168(argv[2],timing,options,expected=="legacy");
  std::string failure;bool reached240=false;
  try{for(int f=0;f<1200&&!g_ui->outcome;++f){native_step();if(g_ui->st.current_frame==240){reached240=true;detail168();}}}
  catch(const std::exception&e){failure=e.what();}
  detail168();auto&c=*g_campaign;
  bool expectedBlock=false;
  if(expected=="legacy")expectedBlock=c.st.current_frame==2&&failure.find("unsupported memory read at 0x006D0F60")!=std::string::npos;
  if(expected=="wireframe")expectedBlock=c.st.current_frame==2&&failure.find("invalid wireframe GRP saved immutable bytes")!=std::string::npos;
  if(expected=="control")expectedBlock=reached240&&c.st.current_frame>=576&&cards168()==5&&text168().find("Poker Start")!=std::string::npos&&failure.find("unsupported persistent write to read-only data at 0x0060BBBC")!=std::string::npos;
  const bool strict=c.st.eud95.recovered109==0&&!(c.st.eud95.options109&1u);
  std::cout<<"RESULT {\"validationPassed\":"<<(expectedBlock&&strict?"true":"false")<<",\"mapPlayable\":false,\"fullPlaythrough\":false,\"expectation\":"<<json89(expected)<<",\"timingProfile\":"<<timing<<",\"wireframeProfile\":"<<options<<",\"capability168\":"<<(c.st.eud_fields168?"true":"false")<<",\"frames\":"<<c.st.current_frame<<",\"strict\":"<<(strict?"true":"false")<<",\"recoveredOperations\":"<<c.st.eud95.recovered109<<",\"firstHandCards\":"<<cards168()<<",\"pokerStart\":"<<(text168().find("Poker Start")!=std::string::npos?"true":"false")<<",\"ordinaryCardInputTested\":false,\"roundProgressVerified\":false,\"error\":"<<json89(failure)<<"}\n";
  return expectedBlock&&strict?0:1;
 }catch(const std::exception&e){std::cout<<"RESULT {\"validationPassed\":false,\"mapPlayable\":false,\"error\":"<<json89(e.what())<<"}\n";return 1;}
}
