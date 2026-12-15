#define main batch_main
#include "play.cpp"
#undef main
int main(int argc,char**argv)try{
 std::string data=argv[1];int code=atoi(argv[2]),n=atoi(argv[3]);
 open_archive(0,data+"/StarDat.mpq");open_archive(1,data+"/BrooDat.mpq");open_archive(2,data+"/patch_rt.mpq");open_archive(3,data+(code>=300?"/BroodWar.mpq":"/StarCraft.mpq"));
 openbw_init_campaign(640,480,code);openbw_set_external_cursor(1);auto&g=*g_campaign;g.set_volume(0);
 if(argc>4)g.st.lcg_rand_state=std::stoul(argv[4]);
 std::map<int,int> prev;
 for(int i=0;i<=n;i++){
  if(i)native_step();
  if(g.outcome||!g.ai_error.empty())break;
  bool dump=i<=5||i==n||i==23||i==72||i==199||i==128||i==240||i==320||i==185||i==1808||i==2415||i==900||i==1300||i==1600||i==375;
  if(dump)for(int p=0;p<8;++p){
   auto&a=g.towns[p];int u=0;for(auto *v:ptr(g.st.player_units[p]))++u;
   if(!u)continue;
   std::cout<<"T "<<i<<" "<<p<<" "<<u<<" act="<<a.active<<" c="<<a.campaign<<" ex="<<g.extra_towns[p].size()<<" trained="<<a.trained<<" wk="<<a.workers.size()<<" hs="<<a.structures223.size()<<" wa=";
   for(int j=0;j<228;++j)if(a.wave[j])std::cout<<j<<":"<<a.wave[j]<<"/"<<g.ai_wave_available223(p,j)<<",";
   std::cout<<" build=";for(auto q:a.builds)std::cout<<q.type<<":"<<q.amount<<"/"<<g.ai_build_count(p,q.type)<<",";
   std::cout<<" need=";for(auto q:a.player_needs112)std::cout<<q.type<<":"<<q.amount<<",";
   std::cout<<" def=";auto goals=g.ai_defence_targets96(p);for(int j=0;j<228;++j)if(goals[j])std::cout<<j<<":"<<goals[j]<<",";
   std::cout<<" threads=";for(auto&t:g.threads)if(t.owner==p)std::cout<<t.pc<<":"<<t.wake<<",";
   std::cout<<" guard="<<g.resource_guards97[p].size()<<" areas="<<g.regions112[p].size()<<" marked="<<std::count_if(g.regions112[p].begin(),g.regions112[p].end(),[](auto r){return r.flags&256;})<<"\n";
  }
  for(int p=0;p<8;++p)for(auto*u:ptr(g.st.player_units[p])){
   int t=int(u->unit_type->id),id=g.get_unit_id(u).raw_value;
   if(!u->sprite||g.unit_dying(u)||g.ut_turret(u))continue;
   int hp=u->hp.ceil().integer_part();
   if((code==8&&t==16)||(code==501&&p==1&&t==143)||(code==505&&t==103)){
     if(hp!=prev[id]||dump)std::cout<<"H "<<i<<" "<<p<<" "<<id<<" "<<t<<" "<<hp<<" "<<u->position.x<<" "<<u->position.y<<" "<<int(u->order_type->id)<<"\n";
     prev[id]=hp;
   }
   if(dump||((code==8||code==501||code==505)&&i%12==0)){
    auto*v=u->order_target.unit;
    if(!dump&&(!v|| (code==8&&int(v->unit_type->id)!=16)||(code==501&&int(v->unit_type->id)!=143)))continue;
    std::cout<<"U "<<i<<" "<<p<<" "<<t<<" "<<id<<" "<<u->position.x<<" "<<u->position.y<<" "<<int(u->order_type->id)<<" "<<int(u->secondary_order_type->id)<<" "<<(v?int(v->unit_type->id):-1)<<" "<<(v?int(g.get_unit_id(v).raw_value):-1)<<" "<<int(u->military_home_region223)<<" "<<g.ai_defence_reserved97(p,u)<<" "<<g.u_loaded(u)<<" "<<u->build_queue.size()<<" "<<int(u->unit_type->ai_internal)<<" "<<g.u_burrowed(u)<<" "<<hp<<"\n";
   }
  }
 }
 close_game();return 0;
}catch(const std::exception&e){std::cerr<<e.what()<<"\n";return 1;}
