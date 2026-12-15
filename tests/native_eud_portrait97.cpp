#define EUD_AI96_NO_MAIN
#include "native_eud_ai96.cpp"
#undef EUD_AI96_NO_MAIN
int main(int argc,char** argv){try{
 check96(argc==3,"Usage native-eud-portrait97 CORE FIXTURE_DIR");core89(argv[1]);
 const std::string map=std::string(argv[2])+"/eud96-ai-payload.scx";load96(map);auto& c=*g_campaign;c.eud95_initialize();
 check96(c.eud95_read(0x51521c)==0x00110026u&&c.eud95_read(0x515220)==0x3cu,"Initial portrait words differ from verified retail data");
 for(int race=0;race<3;++race)check96(c.eud97_initial_portrait97(race)==std::array<int,3>{{38,17,60}}[race],"Native initial portrait race mapping differs");
 check96(c.eud97_initial_portrait97(-1)==-1&&c.eud97_initial_portrait97(3)==-1,"Initial portrait race bounds escaped");
 const int marine=c.unit_portrait(UnitTypes::Terran_Marine);const auto initial=net_save();const auto initialHash=sync89();
 c.eud95_write(0x51521c,0xffffffffu);c.eud97_validate_portrait_init97();
 check96(c.eud97_initial_portrait97(0)==-1&&c.eud97_initial_portrait97(1)==-1&&c.eud97_initial_portrait97(2)==60,"WallDefense FFFFFFFF init write mapped incorrectly");
 check96(value_query(45,0)==-1&&value_query(45,1)==-1&&value_query(45,2)==60,"JNI value45 missed authored portrait init table");
 check96(c.unit_portrait(UnitTypes::Terran_Marine)==marine&&value_query(11,int(UnitTypes::Terran_Marine))==marine,"Init table write changed an active unit portrait");
 check96(sync89()!=initialHash,"Portrait init words are absent from canonical hash");
 c.eud95_write(0x51521c,17u<<16,0xffff0000u);check96(c.eud95_read(0x51521c)==0x0011ffffu,"Masked portrait write changed another race");
 c.eud95_write_bytes(0x515220,0xffffu,2);check96(c.eud97_initial_portrait97(2)==-1,"Unaligned byte helper missed third portrait ID");
 c.eud97_validate_portrait_init97();auto hidden=net_save();const auto hiddenHash=sync89();
 auto rewind=initial;net_restore(rewind);check96(c.st.eud95.portrait_init_words97==c.eud97_portrait_init_defaults97,"Portrait rewind retained future IDs");
 net_restore(hidden);check96(c.eud97_initial_portrait97(0)==-1&&c.eud97_initial_portrait97(2)==-1&&sync89()==hiddenHash,"Portrait save lost words or canonical hash");
 const auto before=world_bytes89();const auto hash=sync89();for(int race=-1;race<4;++race)value_query(45,race);
 check96(world_bytes89()==before&&sync89()==hash,"HUD portrait initialization query mutated simulation");
 c.eud95_write(0x515220,0xdead0000u,0xffff0000u);reject96([&]{c.eud97_validate_portrait_init97();},"Persistent portrait padding write was admitted");
 c.eud95_write(0x515220,0,0xffff0000u);c.eud97_validate_portrait_init97();
 uint32_t ignored=0;for(uint32_t address:{0x515218u,0x51521du,0x515224u}){
  check96(!c.eud97_read_portrait_init97(address,ignored),"Portrait init read accepted adjacent or unaligned memory");
  check96(!c.eud97_write_portrait_init97(address,0,0xffffffffu),"Portrait init write accepted adjacent or unaligned memory");
 }
 const int viewer=c.my_player;c.my_player=1;c.st.eud95.owner=1;check96(value_query(45,0)==-1&&value_query(45,1)==17,"Explicit portrait race query depends on local viewer");c.my_player=viewer;c.st.eud95.owner=0;
 load96(map);check96(g_campaign->st.eud95.portrait_init_words97==g_campaign->eud97_portrait_init_defaults97,"Portrait initialization table leaked into a new game");
 close_game();std::cout<<"RESULT {\"checks\":"<<checks96<<",\"nativeWords\":2,\"raceIds\":3,\"wallDefenseWrite\":true,\"nativeHudQuery\":true,\"activePortraitUnchanged\":true,\"saveHashRewind\":true,\"bounds\":true}\n";return 0;
}catch(const std::exception& ex){std::cerr<<"FAIL: "<<ex.what()<<'\n';return 1;}}
