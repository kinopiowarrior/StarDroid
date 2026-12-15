// Canonical text memory, real allocation errors, and legacy CCMU locale probes.
#define EUD_CAMERA95_NO_MAIN
#include "native_eud_camera95.cpp"
#undef EUD_CAMERA95_NO_MAIN

static void check_tech_bytes96(const std::string& map) {
 load95(map);auto& c=*g_campaign;const auto chk=read_asset(3,"staredit/scenario.chk");
 const uint8_t* tech=nullptr;
 for(size_t at=0;at+8<=chk.size();){
  const size_t length=native_replay::u32(chk.data()+at+4);
  if(length>chk.size()-at-8)break; // Unused protection tail, as in the loader.
  if(!std::memcmp(chk.data()+at,"PTEx",4)){require95(length>=44*38,"Fixture PTEx is truncated");tech=chk.data()+at+8;}
  at+=8+length;
 }
 require95(tech!=nullptr,"Raw technology regression requires a PTEx map");
 bool sawRaw=false;
 for(unsigned player=0;player<12;++player)for(unsigned id=0;id<44;++id){
  const bool global=tech[26*44+player*44+id]!=0;
  const uint8_t available=tech[(global?24:player)*44+id];
  const uint8_t researched=tech[(global?25:12+player)*44+id];
  require95(c.game_st.tech_available[player][TechTypes(id)]==available,"PTEx available byte was normalized");
  require95(c.st.tech_researched[player][TechTypes(id)]==researched,"PTEx researched byte was normalized");
  require95(c.player_tech_available(player,TechTypes(id))==(available!=0),"Raw available byte changed native nonzero semantics");
  require95(c.player_has_researched(player,TechTypes(id))==(researched!=0),"Raw researched byte changed native nonzero semantics");
  const unsigned offset=id<24?player*24+id:player*20+id-24;
  const uint32_t availableBase=id<24?0x58ce24u:0x58f050u,researchedBase=id<24?0x58cf44u:0x58f140u;
  require95(((c.eud95_read(availableBase+(offset&~3u))>>(8*(offset&3)))&255)==available,"Raw available byte differs in EUD memory");
  require95(((c.eud95_read(researchedBase+(offset&~3u))>>(8*(offset&3)))&255)==researched,"Raw researched byte differs in EUD memory");
  sawRaw|=available>1||researched>1;
 }
 require95(sawRaw,"Fixture has no raw PTEx bootstrap bytes");
 for(uint32_t address:{0x58ce24u,0x58cf44u,0x58f050u,0x58f140u}){
  const auto old=c.eud95_read(address);
  c.eud95_write(address,0xa500ff7eu);require95(c.eud95_read(address)==0xa500ff7eu,"EUD tech write normalized raw bytes");
  c.eud95_write(address,0x00340000u,0x00ff0000u);require95(c.eud95_read(address)==0xa534ff7eu,"Masked tech write changed adjacent raw bytes");
  c.eud95_write(address,old);
 }
}

static void check_text96(const std::string& map) {
 load95(map);auto& c=*g_campaign;auto& e=c.st.eud95;
 c.on_display_last_error(0,61);
 require95(!e.initialized,"Text fixture unexpectedly initialized its payload");
 require95(e.text_bytes96[0][12*218]!=0,"Pre-trigger allocation error not captured");
 const auto early=e.text_bytes96;
 c.eud95_initialize();require95(e.text_bytes96==early,"VM initialization erased native map-load text");
 e.owner=0;
 require95(c.eud95_read(0x641598u)==c.eud95_le(reinterpret_cast<const uint8_t*>(c.eud96_network_error(61).c_str())),"Error memory differs from imported original network.tbl");
 c.eud96_finish_text(0);require95(c.error_text==c.eud96_network_error(61),"Native error did not reach status presentation");
 const auto* first=c.st.units_container.top();require95(first!=nullptr,"Fixture has no free native unit");
 const uint32_t next=c.eud95_read(0x628438u);const int units=all89();
 c.eud95_write(0x628438u,0);
 auto* denied=c.trigger_create_unit(c.get_unit_type(UnitTypes::Terran_Marine),xy(1000,1000),0);
 require95(denied==nullptr&&c.st.last_error==61,"Temporarily cleared CUnit head did not raise real CCMU");
 require95(c.st.units_container.top()==first&&all89()==units,"CCMU probe consumed a native unit slot");
 c.eud95_write(0x628438u,next);
 require95(c.eud95_read_shadow.empty(),"Restored free-list head retained a destructive read shadow");
 require95(!c.eud96_unit_allocation_blocked(),"Restored free-list head still blocks creation");
 c.eud95_write(0x628438u,next+336);bool rejected=false;
 try{c.create_unit(UnitTypes::Terran_Marine,xy(1000,1000),0);}catch(const std::runtime_error&){rejected=true;}
 require95(rejected&&c.st.units_container.top()==first,"Arbitrary free-list pointer allowed native allocation");
 c.eud95_write(0x628438u,next);

 // Every word, including rows crossing word boundaries, is native-independent
 // mutable memory. The aligned final word exposes two fixed zero padding bytes.
 for(int owner=0;owner<8;++owner){
  e.owner=owner;
  for(unsigned at=0;at<13*218;at+=4){
   uint32_t value=(uint32_t(owner+1)<<24)^0x12345678u^at;
   if(at+4>13*218)value&=0xffffu;
   c.eud95_write(0x640b60u+at,value);
   require95(c.eud95_read(0x640b60u+at)==value,"Text dword write/read mismatch");
  }
 }
 e.owner=0;const auto other=e.text_bytes96[1];
 c.eud95_write(0x640b60u,0xab00u,0xff00u);
 require95(c.eud95_read(0x640b60u)==0x1334ab78u,"Text masked write changed adjacent bytes");
 require95(e.text_bytes96[1]==other,"Text writes leaked across synchronized owners");
 auto before=e.text_bytes96;rejected=false;
 try{c.eud95_write(0x641670u,0xff000000u);}catch(const std::runtime_error&){rejected=true;}
 require95(rejected&&e.text_bytes96==before,"Text boundary write was not atomic");
 c.eud95_write(0x640b58u,12);require95(c.eud95_read(0x640b58u)==12,"Status line12 was rejected");
 rejected=false;try{c.eud95_write(0x640b58u,13);}catch(const std::runtime_error&){rejected=true;}
 require95(rejected&&e.text_index96[0]==12,"Out-of-range display line changed the valid index");
 c.eud96_store_text(0,12,"Visible status");c.eud96_finish_text(0);
 require95(c.error_text=="Visible status","Direct native text was not presented");
 c.eud95_write(0x641598u,0);c.eud96_finish_text(0);
 require95(c.error_text.empty(),"EUD status-line clear left stale text");
 const auto canonical=e.text_bytes96;c.error_text="Local placement feedback";++c.error_seq;
 require95(e.text_bytes96==canonical,"Local-only error feedback entered simulation text memory");
 c.eud96_store_text(0,0,a_string(500,'A'));
 require95(e.text_bytes96[0][217]==0&&e.text_bytes96[0][218]==before[0][218],"Overlong line crossed its218byte row");

 e.text_index96[0]=10;c.eud96_display_text96(0,"First\nSecond");
 require95(e.text_index96[0]==1,"Multiline text did not wrap the11 ordinary lines");
 require95(std::string(reinterpret_cast<char*>(e.text_bytes96[0].data()+10*218))=="First","First display line missing");
 require95(std::string(reinterpret_cast<char*>(e.text_bytes96[0].data()))=="Second","Wrapped display line missing");
 // Save canonical buffers and index independently of presentation/viewpoint.
 c.eud96_status_dirty.fill(false);auto saved=net_save();auto expected=e.text_bytes96;auto indices=e.text_index96;
 e.text_bytes96={};e.text_index96={};net_restore(saved);
 require95(g_campaign->st.eud95.text_bytes96==expected&&g_campaign->st.eud95.text_index96==indices,"Save restore lost canonical text state");
 std::cout<<"PASS "<<checks95<<" EUD text96 checks: imported status bytes, real CCMU allocation failure, pointer restoration, all owners/rows, masks, bounds, clear and save\n";
}
int main(int argc,char** argv){try{
 require95(argc==3,"Usage: native-eud-text96 CORE EUD_MAP");core89(argv[1]);check_tech_bytes96(argv[2]);check_text96(argv[2]);close_game();return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
