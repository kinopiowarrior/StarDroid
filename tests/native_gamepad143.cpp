// Controller clicks use the existing op33 native pointer path, including clicks=2.
#include "../native/runtime.cpp"
#include <iostream>
using namespace bwgame;using U=UnitTypes;
static int checks=0;static double clock_ms=100;
static void check(bool ok,const char* why){++checks;if(!ok)throw std::runtime_error(why);}
static void flush(){openbw_render(clock_ms+=20);}
static xy screen(unit_t* u){return u->sprite->position-g_ui->screen_pos;}
static bool selected(unit_t* u){return g_ui->current_selection_is_selected(u);}
static void clear(){g_ui->current_selection_clear();g_ui->on_selection(false);g_ui->refresh_card();g_ui->outgoing.clear();}
static void move(xy p){command(0,p.x,p.y,0,0);}
static void click(xy p,int count){move(p);command(33,1,1,count,0);command(33,0,1,count,0);flush();}
static unit_t* room(U type,int owner,xy around){auto*ut=g_ui->get_unit_type(type);for(int r=0;r<30;r++)for(int y=-r;y<=r;y++)for(int x=-r;x<=r;x++){xy p=around+xy(x*32,y*32);if(!g_ui->unit_type_can_fit_at(ut,p))continue;bool free=true;for(auto*u:g_ui->find_units(g_ui->square_at(p,48)))if(!g_ui->unit_dying(u))free=false;if(free)if(auto*u=g_ui->create_initial_unit(ut,p,owner))return u;}throw std::runtime_error("No fixture room");}
int main(int argc,char**argv){try{
 check(argc==2,"Usage: native_gamepad143 CORE");std::string core=argv[1];open_archive(0,core+"/STARDAT.MPQ");open_archive(1,core+"/BROODAT.MPQ");open_archive(2,core+"/patch_rt.mpq");open_archive(3,"app/src/main/assets/native/weave.scx");
 int races[]={1,0,2,1,1,1,1,1},slots[]={1,0,0,0,0,0,0,0};configured_init(640,480,0,races,slots,0,true,false,false);
 g_ui->fog_player=-1;g_ui->host_controls_edge_scroll=true;g_ui->view_scale=fp16::integer(1);command(34,0,0,0,0);
 auto*a=room(U::Terran_Marine,0,{640,640});auto*b=room(U::Terran_Marine,0,{760,640});auto*c=room(U::Terran_SCV,0,{880,640});
 auto*enemy=room(U::Terran_Marine,1,{760,800});auto*outside=room(U::Terran_Marine,0,{1600,1600});
 g_ui->screen_pos={400,420};flush();check(screen(a).x>20&&screen(c).x<620,"Fixture outside viewport");
 clear();click(screen(a),1);check(selected(a)&&g_ui->current_selection.size()==1,"First A did not select one Marine");
 click(screen(a),2);check(selected(a)&&selected(b)&&g_ui->current_selection.size()==2,"Double A failed to select two onscreen Marines");
 check(!selected(c)&&!selected(enemy)&&!selected(outside),"Double A selected another type, owner, or offscreen unit");
 check(!g_ui->wnd.get_mouse_button_state(1)&&!g_ui->is_drag_selecting,"Double A left held input");
 net_validate(g_ui->outgoing.data(),g_ui->outgoing.size());
 // Empty-terrain first click does not issue contextual touch move/attack orders.
 clear();click(screen(a)-xy(48,0),1);check(g_ui->outgoing.empty(),"Empty first A issued a world order");
 click(screen(a),2);check(selected(a)&&selected(b)&&!selected(c),"Double count over a unit after terrain did not select same type");
 clear();xy lo{std::min(screen(a).x,screen(b).x)-20,std::min(screen(a).y,screen(b).y)-20},hi{std::max(screen(a).x,screen(b).x)+20,std::max(screen(a).y,screen(b).y)+20};
 move(lo);command(33,1,1,1,0);move(hi);command(33,0,1,1,0);flush();
 check(selected(a)&&selected(b)&&!selected(c)&&!g_ui->is_drag_selecting,"Controller held drag-box selection regressed");
 clear();click(screen(a),1);command(2,'a',4,0,0);flush();check(g_ui->targeting,"Attack fixture did not enter targeting");
 click(screen(c)+xy(0,80),1);check(!g_ui->targeting,"Single controller target click failed");
 command(34,0,0,0,0);clear();click(screen(a),1);g_ui->paused=true;click(screen(b),2);check(selected(a)&&!selected(b),"Paused match selection changed");g_ui->paused=false;
 native_replay::active=true;g_ui->spectator=true;g_ui->paused_replay_inspection=true;clear();click(screen(a),1);check(selected(a)&&g_ui->outgoing.empty(),"Replay first A failed inspection");
 click(screen(a),2);check(selected(a)&&selected(b)&&!selected(c)&&g_ui->outgoing.empty(),"Replay double A failed read-only same-type inspection");
 g_ui->paused=true;clear();click(screen(a),2);check(selected(a)&&selected(b)&&g_ui->outgoing.empty(),"Paused replay double A failed");
 g_ui->paused=false;native_replay::active=false;g_ui->spectator=false;g_ui->paused_replay_inspection=false;
 clear();net_active=true;click(screen(a),1);click(screen(a),2);check(selected(a)&&selected(b),"Multiplayer double A failed local selection");net_validate(g_ui->outgoing.data(),g_ui->outgoing.size());net_active=false;
 std::cout<<"PASS "<<checks<<" native controller selection checks: first/double click, same type/owner/viewport, empty terrain, held drag, target command, pause, replay inspection, multiplayer command validation\n";
 close_game();return 0;
 }catch(const std::exception&e){std::cerr<<"FAIL "<<e.what()<<"\n";return 1;}}
