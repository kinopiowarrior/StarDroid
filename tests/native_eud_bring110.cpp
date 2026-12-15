// Pending trigger deaths remain visible to retail Bring until the unit leaves
// the spatial finder. The shipped classic map and game assets are caller-owned.
#define main bring110_retained_main
#include "native_ums_triggers89.cpp"
#undef main
static void bring110(){
 for(int action:{22,23,24,25}){
  setup();auto*m=make(U::Terran_Marine,0,home()+xy(128,128));const auto id=g_ui->get_unit_id(m);
  auto*q=make(U::Terran_Marine,1,home()+xy(256,128));(void)q;
  g_ui->st.locations.push_back(g_ui->st.locations[0]);
  auto a=act(action,0,int(U::Terran_Marine));a.num_n=1;
  {
   state_functions::trigger_count_scope scope(*g_ui);
   check(test(cond(3,int(U::Terran_Marine),1)),"Before action Bring omitted Marine");
   execute(a);
   check(g_ui->unit_dying(m)&&!g_ui->unit_dead(m),"Trigger did not enter pending death");
   check(test(cond(3,int(U::Terran_Marine),action<24?1:0)),"Kill/Remove same-pass Bring visibility differs from retail");
   auto other=cond(3,int(U::Terran_Marine),action<24?1:0);other.location=2;
   check(test(other),"Bring recount at second location lost pending death visibility");
   check(test(cond(3,int(U::Terran_Marine),1,10,1)),"Kill/Remove affected another player's Bring");
  }
  auto saved=save_game();restore_game(saved);m=g_ui->get_unit(id);
  check(m&&g_ui->unit_dying(m)&&!g_ui->unit_dead(m),"Pending death lost across save");
  check(test(cond(3,int(U::Terran_Marine),action<24?1:0)),"Save changed pending Bring visibility");
  native_step();
  check(test(cond(3,int(U::Terran_Marine),0)),"Bring retained killed unit after simulation death processing");
 }
 setup();auto*m=make(U::Terran_Marine,0,home()+xy(128,128));
 auto*h=make(U::Terran_Marine,0,home()+xy(256,128));g_ui->make_unit_hallucination(h);
 check(test(cond(3,int(U::Terran_Marine),1)),"Bring counts hallucinations");
 execute(act(22,0,int(U::Terran_Marine)));
 check(test(cond(3,int(U::Terran_Marine),1)),"Pending hallucination changed normal death count");
 g_ui->st.locations[0].area={xy(1000,1000),xy(0,0)};
 check(test(cond(3,int(U::Terran_Marine),0)),"Inverted location admits pending deaths");
 setup();m=make(U::Terran_Marine,0,home()+xy(128,128));g_ui->hide_unit(m);
 check(test(cond(3,int(U::Terran_Marine),0)),"Hidden non-cargo unit counts as spatial Bring");
 g_ui->kill_unit(m);check(test(cond(3,int(U::Terran_Marine),0)),"Hidden pending-death unit counts as spatial Bring");
 std::cout<<"PASS same-pass Kill/Remove Bring, other-location recount, owner separation, next-frame retirement, pending save, hallucination/hidden/inverted filters\n";
}
int main(int argc,char**argv){try{std::cout<<std::unitbuf;check(argc==2,"Usage: native-eud-bring110 CORE");const std::string p=argv[1];open_archive(0,p+"/StarDat.mpq");open_archive(1,p+"/BrooDat.mpq");open_archive(2,p+"/patch_rt.mpq");bring110();std::cout<<"RESULT {\"engineVersion\":"<<native_replay::ENGINE<<",\"passed\":true,\"checks\":"<<checks<<"}\n";close_game();return 0;}catch(const std::exception&e){std::cout<<"FAIL "<<e.what()<<"\n";return 1;}}
