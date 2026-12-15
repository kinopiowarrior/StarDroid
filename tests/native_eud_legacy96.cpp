// Bounded BW legacy-location scratch; no alias to UPRP or active locations.
#define main legacy96_retained_main
#include "native_ums_integration89.cpp"
#undef main
static unsigned checks96=0;
static void need96(bool x,const char* message){++checks96;need89(x,message);}
static void open96(const char* path){
 close_game();open_archive(3,path);auto chk=read_asset(3,"staredit/scenario.chk");auto owners=owner_bytes89(chk,"OWNR"),sides=owner_bytes89(chk,"SIDE");
 int races[8]{},controllers[8]{};for(int p=0;p<8;p++){races[p]=sides[p]<3?sides[p]:1;controllers[p]=owners[p]==6||owners[p]==2?(p==0?1:0):owners[p]==5||owners[p]==1?2:0;}
 configured_init(640,480,0,races,controllers,2,true,false,false,nullptr,false,false,true);
 need96(g_ui->game_st.eud_enabled95&&g_ui->game_st.eud_expansion95,"Fixture is not expansion EUD");g_campaign->eud95_initialize();
}
int main(int argc,char** argv){try{
 need96(argc==3,"Usage: native-eud-legacy96 CORE EUD_MAP");core89(argv[1]);open96(argv[2]);
 auto& c=*g_campaign;constexpr uint32_t base=0x58d740,end=0x58dc40;
 const auto properties=c.properties;const auto locations=c.st.locations;const auto switches=c.switches;
 for(uint32_t a=base;a<end;a+=4)need96(c.eud95_read(a)==0,"Fresh legacy location arena is not zero");
 // Authored initial behaviors from Potatos Defense and chatEvent in Training.
 c.eud95_write(base,0x514178);need96(c.eud95_read(base)==0x514178,"Legacy scratch did not retain the requirement-data pointer");
 need96(c.eud95_read(0x58d900)!=0xffffffffu,"Fresh chatEvent scratch unexpectedly requests reinitialization");
 c.eud95_write(0x58d900,0xffffffff);need96(c.eud95_read(0x58d900)==0xffffffffu,"chatEvent sentinel did not round-trip");
 c.eud95_write(0x58d900,0);need96(c.eud95_read(0x58d900)==0,"chatEvent scratch did not clear");
 for(uint32_t a=base;a<end;a+=4){uint32_t v=0x9e3779b9u*(1+(a-base)/4);c.eud95_write(a,v);need96(c.eud95_read(a)==v,"Legacy arena dword did not round-trip");}
 c.eud95_write(base,0x11223344);c.eud95_write_bytes(base+1,0xee,1);need96(c.eud95_read(base)==0x1122ee44,"Legacy byte write damaged neighbors");
 c.eud95_write(end-4,0x12345678);c.eud95_write(end-4,0xab0000,0xff0000);need96(c.eud95_read(end-4)==0x12ab5678,"Final legacy masked write failed");
 uint32_t dummy=0;
 for(uint32_t a:{base-4,base+1,end-3,end,0xffffffffu}){
  need96(!c.eud96_read_legacy96(a,dummy),"Legacy adapter read outside aligned block");
  need96(!c.eud96_write_legacy96(a,0xffffffff,0xffffffff),"Legacy adapter wrote outside aligned block");
 }
 need96(c.properties==properties&&c.switches==switches,"Legacy writes changed UPRP or adjacent trigger switches");
 need96(c.st.locations.size()==locations.size(),"Legacy writes resized active locations");
 for(size_t i=0;i<locations.size();i++){const auto& a=c.st.locations[i];const auto& b=locations[i];need96(a.area.from==b.area.from&&a.area.to==b.area.to&&a.string_index==b.string_index&&a.elevation_flags==b.elevation_flags,"Legacy scratch aliases an active expansion location");}
 auto saved=save_game();const auto bytes=c.st.eud95.legacy_locations96;auto world=world89(),hash=sync89();
 c.eud95_write(base,7);need96(sync89()!=hash,"Legacy bytes missing from synchronized hash");restore_game(saved);
 need96(c.st.eud95.legacy_locations96==bytes&&world89()==world&&sync89()==hash,"Saved legacy scratch changed on restore");
 auto& game=const_cast<game_state&>(c.game_st);game.eud_expansion95=false;
 need96(c.eud96_read_legacy96(base,dummy)&&dummy==0x1122ee44,"Classic mode lost the independent legacy scratch bytes");
 need96(c.eud96_write_legacy96(base,0,0xffffffff)&&c.eud95_read(base)==0,"Classic legacy scratch write failed");
 game.eud_expansion95=true;open96(argv[2]);
 for(uint32_t a=base;a<end;a+=4)need96(g_campaign->eud95_read(a)==0,"New game inherited another game's legacy scratch");
 std::cout<<"PASS "<<checks96<<" legacy EUD96 checks\n";close_game();return 0;
}catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}}
