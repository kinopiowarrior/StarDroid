// Reuse the original-data integration assertions, then capture the actual
// native tint bands for the ten authored six-layer Carbot unit frames.
#define main original_wire11_main
#include "native_wireframes11.cpp"
#undef main
int main(int argc,char** argv) {
 int result=original_wire11_main(argc,argv);if(result)return result;
 try {
  std::string core=argv[1],out=argv[2];
  open_archive(0,core+"/STARDAT.MPQ");open_archive(1,core+"/BROODAT.MPQ");
  open_archive(2,core+"/patch_rt.mpq");open_archive(3,"app/src/main/assets/native/weave.scx");
  int races[]={1,1,2,1,1,1,1,1},controllers[]={1,0,0,0,0,0,0,0};
  configured_init(640,480,0,races,controllers,0,true,false,false);
  check(g_ui->load_wire_grp(),"Missing original wire GRPs");
  for(int id:{121,186,220,221,222,223,224,225,226,227}) {
   unit_t u{};u.unit_type=g_ui->get_unit_type((UnitTypes)id);u.hp=u.unit_type->hitpoints;
   u.shield_points=fp8::integer(u.unit_type->shield_points);u.wireframe_randomizer=2;
   write(out,std::to_string(id)+"-0-100",pixels(&u,g_ui->wire_big_grp,64));
  }
  close_game();std::cout<<"PASS ten additional native color fixtures for six-layer Carbot masks\n";return 0;
 } catch(const std::exception& e) {std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}
}
