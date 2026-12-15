// Names must reach the native card intact without splitting its wire fields.
#include "../native/runtime.cpp"
#include <iostream>
#include <set>
using namespace bwgame;
static int checks=0;
static void check(bool value,const char* why){++checks;if(!value)throw std::runtime_error(why);}
static std::array<uint8_t,12> section(const std::vector<uint8_t>& chk,const char* tag) {
 std::array<uint8_t,12> value{};std::set<size_t> seen;
 for(size_t p=0;p+8<=chk.size()&&seen.insert(p).second;){
  uint32_t raw=uint32_t(chk[p+4])|uint32_t(chk[p+5])<<8|uint32_t(chk[p+6])<<16|uint32_t(chk[p+7])<<24;
  int64_t n=raw<=0x7fffffffu?int64_t(raw):int64_t(raw)-0x100000000ll,next=int64_t(p)+8+n;
  if(next<0||uint64_t(next)>chk.size())break;
  if(n>=0&&!std::memcmp(chk.data()+p,tag,4))for(size_t i=0;i<std::min<size_t>(12,size_t(n));i++)value[i]=chk[p+8+i];
  p=size_t(next);
 }
 return value;
}
static std::string safe(std::string text){for(char& c:text)if(c=='\t'||c=='\n'||c=='\r'||c=='\f')c=' ';return text;}
static void map_test(const char* path) {
 close_game();open_archive(3,path);auto chk=read_asset(3,"staredit/scenario.chk");auto owners=section(chk,"OWNR"),sides=section(chk,"SIDE");
 int local=-1,races[8]{},controllers[8]{};
 for(int p=0;p<8;p++){races[p]=sides[p]<3?sides[p]:1;if(owners[p]==6||owners[p]==2){if(local<0){local=p;controllers[p]=1;}}else if(owners[p]==5||owners[p]==1)controllers[p]=2;}
 check(local>=0,"No playable map slot");configured_init(640,480,local,races,controllers,2,true,false,false,nullptr,false,false,true);
 int custom=0;for(int type=0;type<228;type++) {
  auto index=g_ui->get_unit_type(UnitTypes(type))->unit_map_string_index;
  check(value_query(34,type)==index,"Native custom-name query disagrees with loaded unit");
  if(index&&index<=g_ui->game_st.map_strings.size()&&!g_ui->game_st.map_strings[index-1].empty()) {
   const auto& raw=g_ui->game_st.map_strings[index-1];
   check(std::string(g_ui->unit_name(UnitTypes(type)))==safe(std::string(raw.data(),raw.size())),"Native custom name lost bytes or controls");custom++;
  }
 }
 check(custom>0,"Map did not exercise custom unit names");check(value_query(34,-1)==0&&value_query(34,228)==0,"Invalid native name query read out of bounds");
 unit_t* selected=nullptr;for(int p=0;p<12&&!selected;p++)for(auto* u:ptr(g_ui->st.player_units[p]))if(u->sprite&&!g_ui->unit_dying(u)&&!g_ui->ut_turret(u)){selected=u;break;}
 check(selected!=nullptr,"Map has no selectable unit for name framing test");
 auto type=selected->unit_type->id;game_load_functions loader(g_ui->player.st());auto* settings=loader.get_unit_type(type);
 auto originalIndex=settings->unit_map_string_index;
 loader.game_st.map_strings.push_back("\3Custom\tName\nThird\rFourth\fFifth");settings->unit_map_string_index=loader.game_st.map_strings.size();
 g_ui->current_selection_clear();g_ui->current_selection_add(selected);g_ui->on_selection(false);
 std::string card=openbw_card();auto first=card.substr(0,card.find('\n'));
 check(first.find("\3Custom Name Third Fourth Fifth\t")==0,"Custom card title was replaced or split into fake command rows");
 check(std::count(first.begin(),first.end(),'\t')==3,"Custom card title shifted HP/status columns");
 std::string a=g_ui->unit_name(type);loader.game_st.map_strings.back()="\4Refreshed\tName";
 check(std::string(g_ui->unit_name(type))=="\4Refreshed Name"&&a=="\3Custom Name Third Fourth Fifth","Name cache retained stale text or invalidated copied output");
 settings->unit_map_string_index=0;check(std::string(g_ui->unit_name(type))==g_ui->stat_name(int(type)),"Zero map name index did not use stock name");
 settings->unit_map_string_index=originalIndex;loader.game_st.map_strings.pop_back();
 std::cout<<"PASS real-map names/card transport: "<<path<<" customTypes="<<custom<<"\n";
 close_game();
}
int main(int argc,char** argv){try{
 check(argc>=3,"Usage: native-ums_text90 CORE_DIR MAP...");std::string core=argv[1];
 open_archive(0,core+"/StarDat.mpq");open_archive(1,core+"/BrooDat.mpq");open_archive(2,core+"/patch_rt.mpq");
 for(int i=2;i<argc;i++)map_test(argv[i]);std::cout<<"PASS "<<checks<<" native UMS90 name checks\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<"\n";return 1;}}
