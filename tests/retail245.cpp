// Regression checks for normal-game replays and simultaneous hits.
#define main replay81_original
#include "native_replay81.cpp"
#undef main
#include <zlib.h>

using Bytes245=std::vector<uint8_t>;
static void start245(){
 int races[]={1,2,0,1,1,1,1,1},controllers[]={1,0,0,0,0,0,0,0};
 configured_init(640,480,0,races,controllers,2,true,false,false);
 g_ui->set_volume(0);
}
static native_replay::Parsed parse245(const Bytes245& b){
 return native_replay::parse(b.data(),b.size());
}
static void zip_block245(Bytes245& out,const uint8_t* bytes,size_t n) {
 auto word=[&](uint32_t v){size_t pos=out.size();out.resize(pos+4);put32(out,pos,v);};
 word(data_loading::crc32_t()(bytes,n));word(1);
 uLongf size=compressBound(n);Bytes245 packed(size);
 check(compress2(packed.data(),&size,bytes,n,6)==Z_OK&&size<n,"Test compression");
 word(size);out.insert(out.end(),packed.begin(),packed.begin()+size);
}
static void formats245(){
 start245();for(int i=0;i<4;i++)native_step();
 auto p=parse245(native_replay::save());
 p.header[60]=p.header[129]=4;p.header[61]=p.header[130]=0;
 p.actions.clear();
 int first=-1,second=-1;
 for(int i=0;i<8;i++)if(p.controllers[i]==2)first=i;
 check(first>=0,"No player");
 second=first==0?1:0;
 const int secondBase=161+36*second;
 auto one=classic(p);
 rejected([&]{parse245(one);},"One-player duel admitted");
 p.header[secondBase+8]=2;p.header[secondBase+9]=1;
 for(int i=0;i<4;i++)p.header[secondBase+4+i]=0;
 p.header[secondBase+4]=1;
 auto two=classic(p);
 auto valid=parse245(two);
 check(!valid.rules.present&&!valid.use_map_settings,"Competitive recording misclassified");
 p.actions={0,0,0,0,6,p.header[161+36*first+4],18,1,0,0,0};
 auto request=classic(p);
 parse245(request);
 p.actions[7]=0x10;
 rejected([&]{parse245(classic(p));},"Unrelated cheat admitted");
 p.actions.clear();
 auto chunk=[&](std::initializer_list<uint8_t> body){
    p.map.insert(p.map.end(),{'S','T','R',' ',uint8_t(body.size()),0,0,0});
    p.map.insert(p.map.end(),body.begin(),body.end());
 };
 chunk({3,0,8,0,10,0,255,255,'a',0,'b',0});
 chunk({0});parse245(classic(p));
 chunk({1,0,255,255,0});
 rejected([&]{parse245(classic(p));},"Invalid title offset admitted");
 p=valid;
 auto raw=classic(p);
 Bytes245 mixed(raw.begin(),raw.begin()+16);
 zip_block245(mixed,p.header.data(),p.header.size());
 mixed.insert(mixed.end(),raw.begin()+16+12+p.header.size(),raw.end());
 check(parse245(mixed).zlibClassic245,"Classic zlib header rejected");
 std::array<uint8_t,1152> names{};names[0]='X';
 zip_block245(mixed,names.data(),names.size());
 auto named=parse245(mixed);
 check(named.names[0]=="X"&&!named.remastered159&&named.actions==p.actions&&named.map==p.map,"Classic display names or payload changed");
 mixed.push_back(0);rejected([&]{parse245(mixed);},"Garbage after name table accepted");
 mixed.pop_back();mixed.pop_back();rejected([&]{parse245(mixed);},"Short name table accepted");
 mixed=two;mixed.at(54)^=1;rejected([&]{parse245(mixed);},"Bad checksum accepted");
}
static void damage245(){
 start245();
 auto& g=*g_ui;
 auto* killer=g.create_initial_unit(g.get_unit_type(UnitTypes::Terran_Wraith),xy(608,820),0);
 auto* victim=g.create_initial_unit(g.get_unit_type(UnitTypes::Zerg_Scourge),xy(720,820),1);
 check(killer&&victim,"Failed to create air units");
 g.u_set_status_flag(victim,unit_t::status_flag_lifetime_expired);
 victim->user_action_flags|=4;g.kill_unit(victim,false);
 check(g.unit_dying(victim)&&!g.unit_dead(victim),"Bad death phase");
 g.st.game->retail_parity245=false;
 g.unit_deal_damage(victim,fp8::integer(50),killer,0);
 check(victim->hp.raw_value>0&&!killer->kill_count,"Changed old rule");
 g.st.game->retail_parity245=true;
 g.unit_deal_damage(victim,fp8::integer(50),killer,0);
 check(!victim->hp.raw_value&&killer->kill_count==1&&(victim->user_action_flags&1),"Concurrent hit lost");
 g.unit_deal_damage(victim,fp8::integer(50),killer,0);
 check(killer->kill_count==1,"Kill counted twice");
}
static void saved245(){
 start245();auto &g=*g_ui;
 auto* u=g.create_initial_unit(g.get_unit_type(UnitTypes::Zerg_Infested_Terran),xy(750,1020),0);
 check(u&&u->sprite&&g.global_st.empty_attack245,"Missing attack fixture");
 auto id=g.get_unit_id(u);
 g.set_unit_order(u,g.get_order_type(Orders::Nothing));
 {
    auto ctx=g.make_thingy_setter(g.iscript_unit,u);
    g.sprite_run_anim(u->sprite,iscript_anims::Walking);
    g.sprite_run_anim(u->sprite,iscript_anims::GndAttkInit);
 }
 auto &script=u->sprite->main_image->iscript_state;
 check(!script.raw_mode98&&script.wait==31,"Unexpected attack delay");
 auto bytes=save_game();
 auto sample=[&](){
   std::vector<int> trace;
   for(int i=0;i<90;i++){
     auto* v=g_ui->get_unit(id);check(v&&v->sprite,"Lost unit");
     auto ctx=g_ui->make_thingy_setter(g_ui->iscript_unit,v);
     auto* im=v->sprite->main_image;g_ui->iscript_execute(im,im->iscript_state);
     trace.push_back(v->heading.raw_value);
   }
   return trace;
 };
 auto before=sample();
 check(before[30]!=before[31]&&before[31]==before.back(),"Wrong facing transition");
 restore_game(bytes);check(before==sample(),"Saved attack changed timing");
}
// PC 1.16.1 queues in selection order and settles supply in update order.
// Cross-check both orders to separate supply priority from mineral priority.
static void morph245() {
    
    for (int cap : {0, 1, 2}) for (int minerals : {0, 50, 100, 200}) for (bool reverse : {false, true}) {
        start245();
        auto& g=*g_ui;
        auto* drone=g.get_unit_type(UnitTypes::Zerg_Drone);
        auto* larva=g.get_unit_type(UnitTypes::Zerg_Larva);
        auto* a=g.create_initial_unit(larva,xy(520,880),0);
        auto* b=g.create_initial_unit(larva,xy(568,896),0);
        check(a && b,"Larva pair missing");
        std::vector<unit_t*> update;
        for (auto* u:ptr(g.st.visible_units)) if (u==a || u==b) update.push_back(u);
        check(update.size()==2,"Visible larva pair changed");
        auto selected=update;
        if (reverse) std::reverse(selected.begin(),selected.end());
        g.st.current_minerals[0]=minerals;
        g.st.current_gas[0]=0;
        auto& used=g.st.supply_used[0][0];
        used=fp1::zero();
        g.st.supply_available[0][0]=fp1::integer(cap);
        const_cast<game_state&>(g.game_st).unit_type_allowed[0][UnitTypes::Zerg_Drone]=true;
        g.action_select(0,selected);
        const int count=cap?std::min(2,minerals/50):0;
        check(g.action_morph(0,drone)==(count!=0),"Morph admission changed");
        check(g.st.current_minerals[0]==minerals-50*count && used==fp1::zero(),"Wrong intake cost");
        for (int i=0;i<2;++i)
            check((selected[i]->order_type->id==Orders::ZergUnitMorph)==(i<count),"Wrong queue order");
        for (auto* u:update) {
            if (u->order_type->id!=Orders::ZergUnitMorph) continue;
            auto context=g.make_thingy_setter(g.iscript_unit,u);
            g.order_ZergUnitMorph(u);
        }
        const int eggs=std::min(count,cap);
        check(used==fp1::integer(eggs) && g.st.current_minerals[0]==minerals-50*eggs,"Wrong morph refund");
        for (int i=0;i<2;++i) {
            bool expected=count==1 ? update[i]==selected[0] : i<eggs;
            check((update[i]->unit_type->id==UnitTypes::Zerg_Egg)==expected,"Supply assigned by selection order");
            check((!update[i]->build_queue.empty())==expected,"Morph queue left behind");
        }
    }
}

int main(int argc,char**argv){
 try{
  check(argc==3,"Expected data and Weave");std::string d=argv[1];
  open_archive(0,d+"/StarDat.mpq");open_archive(1,d+"/BrooDat.mpq");open_archive(2,d+"/patch_rt.mpq");open_archive(3,argv[2]);
  formats245();damage245();morph245();saved245();close_game();
  std::cout<<"PASS "<<checks<<" replay, morph, same-frame combat and save checks\n";
 }catch(const std::exception& ex){std::cerr<<"FAIL "<<ex.what()<<"\n";return 1;}
}
