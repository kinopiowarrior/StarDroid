// Virtual status/display identities mapped to real native HUD policies.
#define EUD_CAMERA95_NO_MAIN
#include "native_eud_camera95.cpp"
#undef EUD_CAMERA95_NO_MAIN

static std::string field_info96(const char* text,unsigned field){
 std::string line(text);line=line.substr(0,line.find('\n'));size_t start=0;
 for(unsigned i=0;i<field;++i){auto at=line.find('\t',start);if(at==std::string::npos)return "";start=at+1;}
 auto end=line.find('\t',start);return line.substr(start,end==std::string::npos?end:end-start);
}
static void info96(const std::string& map){
 load95(map);auto& c=*g_campaign;c.eud95_initialize();
 for(unsigned id=0;id<228;++id)for(unsigned field=0;field<3;++field)
  require95(c.eud95_read(0x5193a0u+id*12+field*4)==eud_unit_info_defaults96[id][field],"Unit-information table differs from verified original values");
 for(unsigned id:{203u,209u}){
  const uint32_t address=0x5193a0u+id*12;
  // Traps are normally map-placed, not CreateUnit-enabled in unmodified DAT.
  auto* trap=c.create_unit(c.get_unit_type(UnitTypes(id)),xy(1000+int(id-203)*64,1000),0);
  if(trap){c.finish_building_unit(trap);c.complete_unit(trap);}
  require95(trap!=nullptr,"Could not create trap HUD fixture");const auto trapId=c.get_unit_id(trap);
  c.current_selection.assign(1,trapId);
  // Give the fixture an ordinary existing armor upgrade. The original trap
  // panel suppresses it; the authored standard-building callback must show it.
  c.eud95_write_bytes(0x6635d0u+id,0,1);
  require95(std::string(c.unit_details()).find("\narmor\t")==std::string::npos,"Default trap panel unexpectedly has full armor details");
  auto clean=net_save();const auto originalSync=sync89();
  c.eud95_write(address+4,0x425180u);c.eud95_write(address+8,0x427890u);
  require95(c.eud96_unit_panel96(trap)==2,"Building callback was not mapped to native building layout");
  auto details=std::string(c.unit_details());
  require95(details.find("\narmor\t")!=std::string::npos,"Building callback did not expose actual trap armor");
  require95(field_info96(details.c_str(),5)=="1","Building callback did not select building layout");
  require95(sync89()!=originalSync,"Unit-information policy absent from synchronization state");
  c.set_unit_hp(trap,fp8::integer(37));c.refresh_card();
  require95(c.card_text.find("HP 37/")!=a_string::npos,"Native status callback did not refresh current health");
  auto changed=net_save();
  c.eud95_write(address+4,0x424980u);c.eud95_write(address+8,0x426f50u);
  require95(field_info96(c.unit_details(),5)=="0","Unit callback did not select unit layout");
  bool failed=false;auto old=c.eud95_read(address+8);
  try{c.eud95_write(address+8,0xdeadbeefu);}catch(const std::exception& error){failed=std::string(error.what()).find("memory write")!=std::string::npos;}
  require95(failed&&c.eud95_read(address+8)==old,"Unknown display callback was admitted or mutated the valid policy");
  failed=false;old=c.eud95_read(address+4);
  try{c.eud95_write(address+4,0);}catch(const std::exception&){failed=true;}
  require95(failed&&c.eud95_read(address+4)==old,"Unknown status callback was admitted");
  c.eud95_write(address,id-1);
  require95(c.eud95_read(address)==id-1&&c.eud96_unit_panel96(trap)==1,"Unit-information metadata changed dispatch or lost its authored value");
  net_restore(clean);auto& restored=*g_campaign;restored.current_selection.assign(1,trapId);
  require95(restored.eud96_unit_panel96(restored.get_unit(trapId))==0,"Clean snapshot kept a later display callback");
  require95(std::string(restored.unit_details()).find("\narmor\t")==std::string::npos,"Clean snapshot retained full trap display");
  net_restore(changed);g_campaign->current_selection.assign(1,trapId);
  require95(g_campaign->eud96_unit_panel96(g_campaign->get_unit(trapId))==2,"Saved building callback did not restore");
  require95(std::string(g_campaign->unit_details()).find("\narmor\t")!=std::string::npos,"Saved callback did not restore native HUD behavior");
 }
 load95(map);
 require95(g_campaign->game_st.unit_info96==eud_unit_info_defaults96,"Next map inherited unit-information callbacks");
 std::cout<<"PASS "<<checks95<<" unit-information96 checks: original table, real trap armor/building/unit layouts, live HP, callback rejection, sync/save/reset\n";
}
int main(int argc,char** argv){try{require95(argc==3,"Usage: native-eud-unit-info96 CORE EUD_MAP");core89(argv[1]);info96(argv[2]);close_game();return 0;
}catch(const std::exception& error){std::cerr<<"FAIL "<<error.what()<<'\n';return 1;}}
