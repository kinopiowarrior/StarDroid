// Run each caster in its own copy of the initialized world on the Linux host.
#define main test_fixture237
#include "native_ums_triggers89.cpp"
#undef main
#include <sys/wait.h>
#include <unistd.h>
int main(int argc,char**argv){
if (argc!=3) return 2;
#include "compare236/init.inc"
g.st.players[2].controller=player_t::controller_computer_game;
g.st.alliances[2][1]=g.st.alliances[1][2]=0;
{std::vector<unit_t*> old;for(auto*u:g.find_units(g.map_bounds()))old.push_back(u);for(auto*u:old)g.move_unit(u,{168,168});}
int i,ord,j,mode,dist,pair;
for (auto n:{"units","weapons","orders","sprites","images","techdata","upgrades"}) {
    a_vector<uint8_t> data;
    g.load_data_file(data,format("arr/%s.dat",n));
    auto f=fopen((std::string(argv[2])+"/"+n+".dat").c_str(),"wb");
    if (!f || fwrite(data.data(),1,data.size(),f)!=data.size() || fclose(f)) return 1;
}
fflush(nullptr);
int fails=0;
while(std::cin>>i>>ord>>j>>mode>>dist>>pair){
 pid_t pid=fork();
 if(pid<0)return 2;
 if(pid){int rc;waitpid(pid,&rc,0);if(rc){++fails;fprintf(stderr,"skip %d %d %d %d status %d\n",i,ord,j,mode,rc);}continue;}
 try{
   const bool firing=mode==28||mode==29;
   
   auto o=Orders(ord);
   int tech=int(g.order_tech168(g.get_order_type(o)));
   for(int k=0;k<44;k++){g.st.tech_researched[2][TechTypes(k)]=true;g.st.game->tech_available[2][TechTypes(k)]=true;}
   auto start=[&](int n,int player,xy pos,Orders order){
     auto*u=make(U(n),player,pos);
     g.move_unit(u,pos);u->sprite->visibility_flags=255;u->detected_flags=255;
     u->energy=fp8::integer(g.ut_has_energy(u)?200:0);
     u->status_flags&=~0x3000;u->order_state=0;u->order_type=g.get_order_type(order);
     u->order_target.unit=nullptr;u->order_target.pos=pos;
     return u;
   };
   auto*a=start(i,2,{800,960},Orders::Guard);
   a->military_home_region223=1;
   bool matrix=mode==70||mode==71;
   int enemy=matrix?0:j;
   auto* typ=g.get_unit_type(U(enemy));
   auto* t=start(enemy,1,{800+dist,960},firing?Orders::AttackUnit:(typ->flags&1)?Orders::Nothing:Orders::PlayerGuard);
   int initShield=typ->shield_points*256;
   unit_t* t2=nullptr;
   if(firing)t->order_target.unit=a;
   bool mirage=mode==20||mode==29;
   if(mode==21||mode==28)t->energy=fp8::integer(0);
   if(mirage){
     check(g.unit_tech_target_valid(a,g.get_tech_type(TechTypes::Hallucination),t),"illusion invalid");
     g.make_unit_hallucination(t);t->energy=fp8::integer(0);
     check(g.u_hallucination(t),"not a genuine copy");
   }
   unit_t* friendly=nullptr;
   if(matrix){
      int team=mode==70?3:2;
      g.st.alliances[2][team]=g.st.alliances[team][2]=1;
      g.st.alliances[1][team]=g.st.alliances[team][1]=0;
      if(team!=2)g.st.players[team].controller=player_t::controller_occupied;
      friendly=start(j,team,{896,1024},Orders::AttackUnit);
      friendly->hp=fp8::integer(60);friendly->shield_points=fp8::integer(0);
      friendly->energy=fp8::integer(0);
      friendly->order_target.unit=t;
      check(g.unit_can_attack_target(friendly,t),"ally cannot attack");
   }
   unit_t* third=nullptr;unit_t* fourth=nullptr;
   if(mode==82||mode==83){
      // Four separated units, side length 64, centered in a 2 by 2 block.
      t2=start(j,1,{800+dist,1024},Orders::PlayerGuard);
      third=start(j,1,{864+dist,960},Orders::PlayerGuard);
      fourth=start(j,1,{864+dist,1024},Orders::PlayerGuard);
      for(auto* member:{t,t2,third,fourth}){
              check(member->unit_type->has_shield && member->shield_points>=fp8::integer(50),"shield stock");
              member->shield_points=fp8::integer(mode==82?50:49);
              member->energy=fp8::integer(0);
      }
   }
   int sid=t->subunit?int(t->subunit->unit_type->id):0;
   check(g.has_order_ai223(a)&&g.unit_can_see_target(a,t)&&g.u_completed(t)&&!g.u_invincible(t)&&!g.us_hidden(t),"selection");
   check(g.ai_spell_ready(a,o),"spell ready");
   if (firing) check(g.unit_can_attack_target(t,a),"Attack control failed");
   if (matrix) check(g.u_completed(friendly)&&g.st.alliances[2][friendly->owner],"support control");

   const bool legacy=std::getenv("STARDROID_237_TEST_LEGACY")!=nullptr;
   g.st.game->retail_parity237=!legacy;
   // Match a build 236 replay. A single flag would leave newer search rules active.
   g.st.game->retail_parity238=!legacy;
   g.st.game->retail_parity239=!legacy;
   g.st.game->retail_parity240=!legacy;
   g.ai_combat_abilities(2);
   auto tar=a->order_target.unit;
   printf("p %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d\n",
       i,ord,j,mode,dist,pair,sid,int(a->status_flags),int(t->status_flags),int(t->hp.raw_value),int(t->shield_points.raw_value),int(t->energy.raw_value),int(t->order_type->id),int(a->order_type->id),tar==t?1:tar==t2&&tar?2:tar==friendly&&tar?3:tar==a?4:tar&&tar==third?6:tar&&tar==fourth?7:tar?5:0,tech,1,int(a->hp.raw_value),int(a->shield_points.raw_value),int(t->position.x-a->position.x),int(t->position.y-a->position.y),int(a->order_target.pos.x-a->position.x),int(a->order_target.pos.y-a->position.y),int(t->lockdown_timer),friendly?int(friendly->status_flags):int(initShield));
   const bool emp=a->order_type->id==Orders::CastEMPShockwave;
   const int late=emp?int(g.spell_order_valid(a)):-1;
   printf("valid %d\n", late);
   if (!legacy && mode==82) {
       // PC scores 200 shields first but rejects a center with only 50 at release.
       check(emp && tar==t && late==0,"EMP submission or late check");
       auto energy=a->energy;
       g.order_Spell(a);
       check(a->order_type->id!=Orders::CastEMPShockwave && a->energy==energy,"Invalid EMP spent energy");
   }
   if (!legacy && mode==70) check(tar==friendly && g.spell_order_valid(a),"Ally lost during approach");
   fflush(nullptr);_exit(0);
 }catch(const std::exception&e){fprintf(stderr,"fixture %d %d %d: %s\n",ord,j,mode,e.what());_exit(1);}
}
return fails?1:0;
}
