// Mixed queue/energy bit readers, actual native energy and snapshot boundaries.
#define EUD_CAMERA95_NO_MAIN
#include "native_eud_camera95.cpp"
#undef EUD_CAMERA95_NO_MAIN
#include <functional>

static void reject_energy97(const std::function<void()>& fn,const char* why){
 bool rejected=false;try{fn();}catch(const std::exception&){rejected=true;}require95(rejected,why);
}
static void energy97(const std::string& map){
 load95(map);g_campaign->eud95_initialize();g_campaign->st.eud95.owner=local95;
 unit_t* unit=nullptr;for(auto* u:ptr(g_ui->st.visible_units))if(u->sprite&&!g_ui->unit_dying(u)){unit=u;break;}
 require95(unit!=nullptr,"Energy fixture lacks a live unit");
 const uint32_t address=g_ui->eud95_unit_pointer(unit)+0xa0u;
 const auto queue=unit->build_queue;
 auto queueSame=[&]{return unit->build_queue.size()==queue.size()&&std::equal(queue.begin(),queue.end(),unit->build_queue.begin());};
 for(unsigned energy:{0u,1u,255u,256u,64000u,65535u}){
  g_campaign->eud95_write(address,energy<<16,0xffff0000u);
  require95(unsigned(unit->energy.raw_value)==energy,"Ordinary masked energy write changed semantics");
  const uint32_t original=g_campaign->eud95_read(address);uint32_t reconstructed=0;
  for(int bit=31;bit>=0;--bit){uint32_t mask=1u<<bit;
   uint32_t remaining=g_campaign->eud95_read(address);
   if(remaining>=mask){g_campaign->eud95_write(address,remaining-mask);reconstructed+=mask;}
  }
  require95(g_campaign->eud95_read(address)==0&&reconstructed==original,"Legacy subtract reader lost mixed DWORD bits");
  require95(queueSame(),"Bit reader modified native production queue");
  g_campaign->eud95_write(address,g_campaign->eud95_read(address)+reconstructed);
  require95(g_campaign->eud95_read_shadow.empty()&&g_campaign->eud95_read(address)==original,"Reader failed exact restoration");
  require95(unsigned(unit->energy.raw_value)==energy&&queueSame(),"Restored reader changed native unit");
 }
 uint32_t original=g_campaign->eud95_read(address);
 g_campaign->eud95_write(address,(original-128u)&0xffffu,0xffffu);
 require95((g_campaign->eud95_read(address)&0xffffu)==((original-128u)&0xffffu),"Eevee low-word subtraction failed");
 require95(queueSame(),"Eevee reader reached native queue");
 reject_energy97([&]{net_save();},"Incomplete queue reader was saved as completed state");
 g_campaign->eud95_write(address,12345u<<16,0xffff0000u);
 require95((g_campaign->eud95_read(address)>>16)==12345,"Energy edit during a pending reader was lost");
 g_campaign->eud95_write(address,original,0xffffu);
 require95(g_campaign->eud95_read_shadow.empty()&&unit->energy.raw_value==12345&&queueSame(),"Restoring queue did not commit final energy");
 const auto expected=world89();const auto hash=sync89();auto saved=net_save();
 g_campaign->eud95_write(address,777u<<16,0xffff0000u);net_restore(saved);
 require95(world89()==expected&&sync89()==hash,"Mixed-field result changed across save/restore");
 // Free CUnit slots can be scanned without creating a native unit or retaining
 // stale energy. A final nonzero energy edit still must not allocate a unit.
 uint32_t free=g_campaign->eud95_read(0x628438u);require95(free!=0,"No free classic unit slot");
 const uint32_t freeAddress=free+0xa0u;
 require95(g_campaign->eud95_read(freeAddress)==0,"Free-slot reader exposed stale native memory");
 g_campaign->eud95_write(freeAddress,0xffffff80u);
 require95(g_campaign->eud95_read(freeAddress)==0xffffff80u,"Free-slot arithmetic was discarded");
 g_campaign->eud95_write(freeAddress,0);
 require95(g_campaign->eud95_read_shadow.empty()&&g_campaign->eud95_read(freeAddress)==0,"Free-slot reader did not restore");
 reject_energy97([&]{g_campaign->eud95_write(freeAddress,1u<<16,0xffff0000u);},"Free-slot energy write silently allocated data");
 std::cout<<"PASS "<<checks95<<" mixed energy97 checks\n";
}
int main(int argc,char** argv){try{
 require95(argc==3,"Usage: native-eud-energy97 CORE EUD_MAP");core89(argv[1]);energy97(argv[2]);close_game();return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
