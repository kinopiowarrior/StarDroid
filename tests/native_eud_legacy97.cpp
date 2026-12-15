// Independent raw scratch remains separate from live locations in both modes.
#define main legacy97_retained_main
#include "native_ums_integration89.cpp"
#undef main
static unsigned checks97=0;
static void need97(bool x,const char* message){++checks97;need89(x,message);}
static void open97(const std::string& path,bool expansion,bool initialize=true){
 close_game();open_archive(3,path);
 int races[8]={1,1,1,1,1,1,1,1},controllers[8]={1,0,0,0,0,0,0,0};
 configured_init(640,480,0,races,controllers,2,expansion,false,false,nullptr,false,false,true);
 need97(g_ui->game_st.eud_enabled95&&g_ui->game_st.eud_expansion95==expansion,"Fixture lost selected EUD expansion mode");
 if(initialize)g_campaign->eud95_initialize();
}
static void arena97(const std::string& path,bool expansion){
 open97(path,expansion);auto& c=*g_campaign;
 constexpr uint32_t base=0x58d740,end=0x58dc40;
 const auto properties=c.properties;
 const auto switches=c.switches;
 const auto locations=c.st.locations;
 for(uint32_t a=base;a<end;a+=4)need97(c.eud95_read(a)==0,"Fresh legacy arena is not zero");
 for(uint32_t a=base;a<end;a+=4){uint32_t v=0x9e3779b9u*(1+(a-base)/4);c.eud95_write(a,v);need97(c.eud95_read(a)==v,"Legacy dword did not round-trip");}
 c.eud95_write(base,0x11223344);c.eud95_write_bytes(base+1,0xee,1);
 need97(c.eud95_read(base)==0x1122ee44,"Legacy byte write damaged neighbors");
 c.eud95_write(end-4,0x12345678);c.eud95_write(end-4,0xab0000,0xff0000);
 need97(c.eud95_read(end-4)==0x12ab5678,"Final legacy masked write failed");
 uint32_t dummy=0;
 for(uint32_t a:{base-4,base+1,end-3,end,0xffffffffu}){
  need97(!c.eud96_read_legacy96(a,dummy),"Legacy adapter read outside aligned block");
  need97(!c.eud96_write_legacy96(a,0xffffffff,0xffffffff),"Legacy adapter wrote outside aligned block");
 }
 need97(c.properties==properties&&c.switches==switches,"Legacy writes changed UPRP or switches");
 need97(c.st.locations.size()==locations.size(),"Legacy writes resized active locations");
 for(size_t i=0;i<locations.size();++i){const auto& a=c.st.locations[i];const auto& b=locations[i];
  need97(a.area.from==b.area.from&&a.area.to==b.area.to&&a.string_index==b.string_index&&a.elevation_flags==b.elevation_flags,"Legacy scratch aliases live location");
 }
 // Both CHK sizes target the active table; writing it must not edit scratch.
 const auto arena=c.st.eud95.legacy_locations96;
 c.eud95_write(0x58dc60,32);need97(c.st.locations[0].area.from.x==32,"Active location table is not live");
 need97(c.st.eud95.legacy_locations96==arena,"Active location table aliases legacy scratch");
 auto saved=save_game();auto world=world89(),hash=sync89();
 c.eud95_write(base,7);need97(sync89()!=hash,"Legacy bytes missing from synchronized hash");
 restore_game(saved);
 need97(g_campaign->st.eud95.legacy_locations96==arena&&world89()==world&&sync89()==hash,"Legacy save/restore changed state");
 open97(path,expansion);
 for(uint32_t a=base;a<end;a+=4)need97(g_campaign->eud95_read(a)==0,"New game inherited another game's scratch");
}
static void gameplay97(const std::string& path,bool expansion){
 open97(path,expansion,false);std::vector<uint64_t> hashes;std::vector<uint8_t> saved,firstWorld;
 const int initial=count89(UnitTypes::Terran_Marine,0);
 for(int frame=1;frame<=720;++frame){native_step();hashes.push_back(sync89());if(frame==240)saved=save_game();if(frame==1)firstWorld=world_bytes89();}
 uint32_t value=0;
 need97(g_campaign->eud96_read_legacy96(0x58d740,value)&&value==0x514178,"Authored legacy pointer write failed");
 need97(g_campaign->eud96_read_legacy96(0x58d744,value)&&value>=3,"Preserved scratch increment did not execute");
 need97(g_campaign->eud96_read_legacy96(0x58d900,value)&&value==7,"Scratch condition did not fire");
 need97(count89(UnitTypes::Terran_Marine,0)==initial+1,"Scratch condition failed to create a real unit");
 render89();const auto final=world89();auto replay=native_replay::save();
 restore_game(saved);for(int frame=241;frame<=720;++frame){native_step();need97(sync89()==hashes[frame-1],"Legacy save continuation diverged");}
 need97(world89()==final,"Legacy save continuation final world differs");
 native_replay::open(replay.data(),replay.size());
 for(int frame=1;frame<=720;++frame){native_step();if(sync89()!=hashes[frame-1]){std::cerr<<"Replay divergence at frame "<<frame<<"\n";if(frame==1)compare_world89(firstWorld,"Legacy replay first world differs");}need97(sync89()==hashes[frame-1],"Legacy replay diverged");}
 need97(world89()==final,"Legacy replay final world differs");
}
int main(int argc,char** argv){try{
 need97(argc==3,"Usage: native-eud-legacy97 CORE FIXTURES");core89(argv[1]);
 const std::string dir=argv[2];
 for(auto entry:{std::make_pair(dir+"/eud97-legacy-classic.scm",false),std::make_pair(dir+"/eud97-legacy-classic.scm",true),std::make_pair(dir+"/eud97-legacy-bw.scx",true)}){
  arena97(entry.first,entry.second);gameplay97(entry.first,entry.second);
 }
 close_game();std::cout<<"PASS "<<checks97<<" classic and BW legacy EUD97 checks\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}}
