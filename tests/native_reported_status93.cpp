// Actual timer/order/render regressions for the two earlier community reports.
// Requires caller-owned original archives; emits diagnostic captures separately.
#define main controls80_main
#include "native_controls80.cpp"
#undef main
#include <filesystem>
#include <fstream>
#include <sstream>

static std::string destination93;
static std::vector<int> fields93(const char* text) {
 std::vector<int> out; std::istringstream in(std::string(text).substr(0,std::string(text).find('\n')));
 std::string value; while(std::getline(in,value,'\t'))out.push_back(std::stoi(value)); return out;
}
static void friendly93() {
 for(int a=0;a<12;++a)for(int b=0;b<12;++b)g_ui->st.alliances[a][b]=1;
 g_ui->fog_player=-1;
}
static void capture93(const std::string& name,unit_t* u) {
 select(u);g_ui->center_on(u->position);openbw_render(g_ui->st.current_frame*42.0);
 auto* rgba=openbw_framebuffer();int width=openbw_framebuffer_width(),height=openbw_framebuffer_height();
 std::ofstream image(destination93+"/"+name+".ppm",std::ios::binary);
 image<<"P6\n"<<width<<" "<<height<<"\n255\n";
 for(int i=0;i<width*height;++i)image.write(reinterpret_cast<const char*>(rgba+i*4),3);
 for(int query:{0,1,2,3,4,14})std::ofstream(destination93+"/"+name+"-text-"+std::to_string(query)+".txt")<<text_query(query);
 std::ofstream values(destination93+"/"+name+"-values.tsv");
 for(int query=0;query<=34;++query)values<<query<<"\t"<<value_query(query,0)<<"\n";
 int box=openbw_wire_box();auto* wire=g_ui->render_wireframe(0);
 if(wire&&box>0) {std::ofstream bytes(destination93+"/"+name+"-wire.rgba",std::ios::binary);bytes.write(reinterpret_cast<const char*>(wire),box*box*4);}
 require(image.good()&&values.good(),"Could not write diagnostic capture");
}
static int energy_pixels93(unit_t* u) {
 g_ui->center_on(u->position);
 std::vector<uint8_t> image(g_ui->screen_width*g_ui->screen_height,255);
 g_ui->draw_health_bars(u->sprite,u,image.data(),g_ui->screen_width);
 int color=g_ui->img.hp_bar_colors[13];
 require(color!=255,"Sentinel overlaps energy palette");
 return std::count(image.begin(),image.end(),color);
}
static void lifetime93(const char* archive) {
 for(U type:{U::Protoss_Zealot,U::Protoss_High_Templar,U::Terran_Marine}) {
  setup(archive);friendly93();int owner=g_ui->my_player;
  auto* original=room(type,owner,units(U::Zerg_Hatchery,owner).front()->position+xy(160,160));
  auto* caster=room(U::Protoss_High_Templar,owner,original->position+xy(64,0));
  caster->energy=fp8::integer(200);g_ui->st.tech_researched[owner][TechTypes::Hallucination]=true;
  const_cast<game_state&>(g_ui->game_st).tech_available[owner][TechTypes::Hallucination]=true;
  g_ui->set_unit_order(caster,g_ui->get_order_type(Orders::CastHallucination),original);
  g_ui->set_unit_heading(caster,g_ui->xy_direction(original->position-caster->position));
  g_ui->order_CastHallucination(caster);
  unit_t* h=nullptr;int copies=0;
  for(auto* candidate:ptr(g_ui->st.player_units[owner]))if(g_ui->u_hallucination(candidate)){h=candidate;++copies;}
  require(copies==2&&h,"Actual Hallucination spell did not create two copies");
  require(!g_ui->us_hidden(h),"Actual Hallucination spell left copy hidden");
  require(caster->energy==fp8::integer(100),"Actual Hallucination spell did not consume its energy");
  auto id=g_ui->get_unit_id(h);require(h->remove_timer==1350,"Unexpected initial hallucination lifetime");
  int elapsed=0,prior_pixels=100000;std::vector<int> pixel_counts;
  for(int frame:{0,338,675,1013,1323}) {
   step(frame-elapsed);elapsed=frame;h=g_ui->get_unit(id);
   require(h&&!g_ui->unit_dying(h),"Hallucination expired too early");
   require(h->remove_timer==1350-frame,"Natural hallucination timer did not advance once per frame");
   select(h);auto values=fields93(g_ui->unit_details());
   require(values[3]==h->remove_timer/10&&values[4]==135,"Native HUD lifetime data is missing or incorrect");
   int pixels=energy_pixels93(h);require(pixels>0&&pixels<=prior_pixels,"Actual lifetime bar pixels grew or disappeared");
   prior_pixels=pixels;pixel_counts.push_back(pixels);
   std::string name="hallucination-"+std::to_string(int(type))+"-"+std::to_string(frame);
   capture93(name,h);
   std::cout<<"RESULT lifetime type="<<int(type)<<" frame="<<frame<<" timer="<<h->remove_timer
            <<" hud="<<values[3]<<"/"<<values[4]<<" energyPixels="<<pixels<<"\n";
   if(frame==675) {
    auto save=save_game();step(37);h=g_ui->get_unit(id);int expected_timer=h->remove_timer,expected_pixels=energy_pixels93(h);
    restore_game(save);step(37);h=g_ui->get_unit(id);
    require(h->remove_timer==expected_timer&&energy_pixels93(h)==expected_pixels,"Saved hallucination lifetime continuation changed");
    restore_game(save);
   }
  }
  require(pixel_counts.front()>pixel_counts[2]&&pixel_counts[2]>pixel_counts.back(),"Lifetime bar did not visibly decrease across its lifetime");
  step(27);h=g_ui->get_unit(id);require(!h||g_ui->unit_dying(h),"Hallucination survived its natural expiry");
  std::cout<<"PASS naturally elapsed hallucination type="<<int(type)<<": timer, real world-bar pixels, native HUD bridge, saved continuation, expiry\n";
 }
}
static std::vector<uint8_t> sprite_pixels93(unit_t* u) {
 g_ui->center_on(u->position);std::vector<uint8_t> image(g_ui->screen_width*g_ui->screen_height,255);
 g_ui->draw_sprite(u->sprite,image.data(),g_ui->screen_width);
 if(u->subunit)g_ui->draw_sprite(u->subunit->sprite,image.data(),g_ui->screen_width);
 return image;
}
static void rescue93(const char* archive) {
 for(U type:{U::Hero_Hunter_Killer,U::Hero_Jim_Raynor_Marine,U::Hero_Edmund_Duke_Tank_Mode,U::Terran_Marine}) {
  setup(archive);friendly93();int local=g_ui->my_player,old=local==2?1:2;
  g_ui->st.players[old].controller=player_t::controller_rescue_passive;
  g_ui->st.players[old].color=2;g_ui->st.players[local].color=0;
  auto* rescued=room(type,old,units(U::Zerg_Hatchery,local).front()->position+xy(600,400));
  auto id=g_ui->get_unit_id(rescued);int body=rescued->sprite->owner,turret=rescued->subunit?rescued->subunit->sprite->owner:-1;
  require(rescued->order_type->id==Orders::RescuePassive,"Rescue fixture does not use the automatic rescue order");
  // A nearby human unit must drive the original RescuePassive visitor path.
  auto* visitor=room(U::Terran_Marine,local,rescued->position+xy(48,0));
  require(g_ui->units_distance(rescued,visitor)<64,"Rescue visitor is too far away");
  for(int n=0;n<40&&rescued->owner!=local;++n)native_step();
  require(rescued->owner==local,"Automatic visitor rescue did not transfer control");
  require(rescued->sprite->owner==body,"Automatic rescue changed body color owner");
  require(!rescued->subunit||rescued->subunit->sprite->owner==turret,"Automatic rescue changed turret color owner");
  // Compare the real sprite renderer with its known original-color result.
  auto actual=sprite_pixels93(rescued);g_ui->set_sprite_owner(rescued,local);auto recolored=sprite_pixels93(rescued);
  require(actual!=recolored,"Rescued sprite rendering ignored the retained original color");
  g_ui->set_sprite_owner(rescued,body);require(sprite_pixels93(rescued)==actual,"Restoring original sprite color changed render output");
  auto save=save_game();restore_game(save);rescued=g_ui->get_unit(id);
  require(rescued&&rescued->owner==local&&rescued->sprite->owner==body,"Rescued control/color did not survive save/load");
  require(!rescued->subunit||rescued->subunit->sprite->owner==turret,"Saved rescued turret lost original color");
  require(sprite_pixels93(rescued)==actual,"Saved rescued sprite pixels changed");
  capture93("rescued-"+std::to_string(int(type)),rescued);
  std::cout<<"PASS automatic rescue type="<<int(type)<<": visitor order, retained body/turret palette, real sprite rendering, save/load\n";
 }
 setup(archive);friendly93();int local=g_ui->my_player,other=local==1?2:1;
 g_ui->st.players[other].controller=player_t::controller_computer_game;
 auto* ordinary=room(U::Terran_Marine,other,units(U::Zerg_Hatchery,local).front()->position+xy(500,400));
 require(g_ui->trigger_give_unit_to(ordinary,local),"Ordinary Give failed");
 require(ordinary->owner==local&&ordinary->sprite->owner==local,"Ordinary Give incorrectly retains prior color");
 std::cout<<"PASS ordinary non-rescue Give still adopts the recipient color\n";
}
int main(int argc,char** argv) {
 std::cout.setf(std::ios::unitbuf);
 try {
  require(argc==4,"Usage: native-reported-status93 CORE_DIR STARCRAFT_MPQ OUTPUT_DIR");
  destination93=argv[3];std::filesystem::create_directories(destination93);std::string core=argv[1];
  open_archive(0,core+"/STARDAT.MPQ");open_archive(1,core+"/BROODAT.MPQ");open_archive(2,core+"/patch_rt.mpq");
  lifetime93(argv[2]);rescue93(argv[2]);close_game();return 0;
 }catch(const std::exception& error){std::cerr<<"FAIL "<<error.what()<<"\n";return 1;}
}
