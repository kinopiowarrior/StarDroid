// Generated SCMLoader-style triggers, real resource dispatch and owned replays.
#define EUD_CAMERA95_NO_MAIN
#include "native_eud_camera95.cpp"
#undef EUD_CAMERA95_NO_MAIN
#include <algorithm>
#include <fstream>
#include <iterator>

namespace al101=eud_archive_list101;
template<class F> static void reject101(F f,const char* why){bool rejected=false;try{f();}catch(const std::exception&){rejected=true;}require95(rejected,why);}
static std::vector<uint8_t> file101(const std::string& path){std::ifstream in(path,std::ios::binary);return {(std::istreambuf_iterator<char>(in)),{}};}
static std::string text101(const a_vector<uint8_t>& bytes){return {bytes.begin(),bytes.end()};}
static void pure101(const std::string& directory){
 al101::order order{{0,1,2,3}};unsigned permutations=0;
 std::array<std::unique_ptr<data_loading::mpq_file<>>,4> archives;
 const char* names[]={"map","patch","brood","star"};
 for(unsigned i=0;i<4;++i)archives[i].reset(new data_loading::mpq_file<>((directory+"/"+names[i]+"101.mpq").c_str()));
 do {
  auto links=al101::make_links(order);require95(al101::valid(links)&&al101::search_order(links)==order,"Complete archive permutation rejected");
  a_vector<uint8_t> out;bool loaded=false;
  for(auto id:al101::search_order(links))if(try_archive_resource101(*archives[id],out,"eud101/collision.bin")){loaded=true;break;}
  require95(loaded&&text101(out)==names[order[0]],"Archive search did not select first matching file");
  for(unsigned id=0;id<4;++id){out.clear();require95(try_archive_resource101(*archives[id],out,"eud101/collision.bin")&&text101(out)==names[id],"Explicit archive read depended on list order");}
  al101::transaction pending;al101::links stored{};bool changed=false;
  for(unsigned i=0;i<10;++i){uint32_t address=i<2?al101::terminator+4*i:al101::addresses[(i-2)/2]+4*((i-2)%2);require95(pending.write(stored,changed,address,links[i],0xffffffffu),"Valid archive link not writable");}
  pending.commit(stored,changed);require95(al101::canonical(stored,changed)&&al101::effective(stored,changed)==links,"Archive commit/canonical state differs");
  ++permutations;
 }while(std::next_permutation(order.begin(),order.end()));
 require95(permutations==24,"Did not test all archive permutations");
 for(unsigned index=0;index<10;++index)for(uint32_t invalid:{0u,1u,0xdeadbeefu,0x30000008u,0x30001000u,~al101::terminator}){
  auto links=al101::default_links();links[index]=invalid;
  if(links==al101::default_links())continue;
  require95(!al101::valid(links),"Malformed graph passed bounded validation");
  al101::transaction transaction;transaction.pending=links;transaction.dirty=true;al101::links stored{};bool changed=false;
  reject101([&]{transaction.commit(stored,changed);},"Malformed graph committed");
  require95(!changed&&stored==al101::links{}&&!transaction.dirty,"Rejected graph modified committed state");
 }
 for(unsigned id=0;id<4;++id){auto links=al101::default_links();links[3+2*id]=al101::addresses[id];require95(!al101::valid(links),"Archive cycle accepted");}
 require95(al101::field_index(al101::addresses[0]+8)<0&&al101::field_index(al101::terminator-1)<0,"Archive field bounds widened");
}
static void set_links101(const al101::links& links){
 auto& c=*g_campaign;auto& e=c.st.eud95;
 for(unsigned i=0;i<10;++i){uint32_t address=i<2?al101::terminator+4*i:al101::addresses[(i-2)/2]+4*((i-2)%2);c.eud101_archive_transaction.write(e.archive_links101,e.archive_changed101,address,links[i],0xffffffffu);}
 c.eud101_archive_transaction.commit(e.archive_links101,e.archive_changed101);
}
static void invalid_pass101(const std::string& map){
 map89(map);const auto before=read_asset(-1,"rez/network.tbl");native_step();
 require95(g_ui->st.current_frame==1&&!g_ui->st.eud95.archive_changed101,"Invalid fixture changed archive order too early");
 std::string diagnostic;try{native_step();}catch(const std::exception& e){diagnostic=e.what();}
 require95(diagnostic.find("archive list links")!=std::string::npos,"Invalid authored graph did not reject at pass boundary");
 require95(!g_ui->st.eud95.archive_changed101&&g_ui->st.eud95.archive_links101==al101::links{}&&!g_campaign->eud101_archive_transaction.dirty,"Invalid authored graph partially committed");
 require95(read_asset(-1,"rez/network.tbl")==before,"Rejected authored graph changed resource priority");
 reject101([&]{g_campaign->eud95_read(0x30000008);},"Foreign archive field became a readable host pointer");
}
static void baseline_restore101(const std::string& map){
 map89(map);const auto signature=native_save::assets_signature(*g_ui,g_campaign);
 const auto original=g_campaign->eud96_graphics_assets96()[0];
 for(unsigned i=0;i<4;++i)native_step();
 require95(read_asset(-1,"unit/wirefram/wirefram.grp")!=original,"Fixture lacks a conflicting valid wireframe resource");
 // Frame 100 is valid in the original wireframe but outside the replacement's
 // one-frame header table. This used to fail candidate restore after reorder.
 const uint32_t address=0x71000000u+4+8*100;
 const uint32_t before=g_campaign->eud96_graphics_original_word96(0,address-0x71000000u);
 require95(g_campaign->eud96_write_graphics96(address,before^(1u<<16),0xffffffffu),"Cannot create original wireframe overlay");
 g_campaign->eud96_finish_graphics96();native_save::HostState host;
 auto saved=native_save::save(*g_ui,g_campaign,host);const auto checksum=sync89();
 native_save::restore(*g_ui,g_campaign,saved);
 require95(sync89()==checksum&&native_save::assets_signature(*g_ui,g_campaign)==signature,"Reordered resource changed restore baseline");
 map89(map);require95(!g_ui->st.eud95.archive_changed101,"Fresh restore fixture retained archive order");
 native_save::restore(*g_ui,g_campaign,saved);
 require95(sync89()==checksum&&g_campaign->eud96_graphics_assets96()[0]==original,"Fresh session restore changed immutable wireframe baseline");
 require95(read_asset(-1,"unit/wirefram/wirefram.grp")!=original,"Fresh session restore lost the committed resource order");
}
static void repulse101(const std::string& map){
 map89(map);std::vector<uint64_t> hashes{sync89()};uint32_t sampled=0;
 for(unsigned frame=1;frame<=120;++frame){
  native_step();hashes.push_back(sync89());
  if(frame==2){
   auto& c=*g_campaign;const unsigned pointer=(0x58b000-0x58a364)/4,word=pointer+1;
   require95(c.deaths[pointer%12][pointer/12]==0x76000000,"Authored destructive repulsion pointer read failed");
   require95(c.eud101_read_repulse101(0x76000000+344,sampled)&&sampled!=0,"Authored cell has no native flying-unit count");
   require95(c.deaths[word%12][word/12]==sampled&&c.eud95_read_shadow.empty(),"Authored indirect repulsion cell read failed to restore bytes");
  }
 }
 auto recording=native_replay::save();open_archive(3,"");native_replay::open(recording.data(),recording.size());
 for(unsigned frame=1;frame<=120;++frame){native_step();require95(sync89()==hashes[frame],"Repulsion reader replay diverged");}
 auto& c=*g_campaign;uint32_t value=0;const auto native=c.st.repulse_field;
 for(size_t at=0;at+4<=171*171;at+=4){
  uint32_t expected=0;for(unsigned b=0;b<4;++b){size_t x=(at+b)%171,y=(at+b)/171;if(x<c.game_st.repulse_field_width&&y<c.game_st.repulse_field_height)expected|=uint32_t(native[y*c.game_st.repulse_field_width+x])<<(8*b);}
  require95(c.eud101_read_repulse101(0x76000000+at,value)&&value==expected,"Retail fixed-stride repulsion grid differs from native cells");
 }
 for(uint32_t address:{0x75fffffcu,0x76000001u,0x76007240u,0x76007244u})require95(!c.eud101_read_repulse101(address,value),"Out-of-allocation repulsion dword was admitted");
 auto* flyer=c.create_initial_unit(c.get_unit_type(UnitTypes::Terran_Wraith),xy(288,288),0);require95(flyer,"Cannot create live repulsion test unit");
 const uint32_t pointer=c.eud95_unit_pointer(flyer),index=uint32_t(flyer->repulse_index);
 require95(c.eud95_read_unit_dword(pointer+0x14c,value)&&uint8_t(value>>16)==index%c.game_st.repulse_field_width&&uint8_t(value>>24)==index/c.game_st.repulse_field_width,"CUnit repulsion coordinates differ from native index");
 require95(uint8_t(value)==flyer->repulse_flags&&uint8_t(value>>8)==uint8_t(flyer->repulse_direction.raw_value),"CUnit repulsion flags/direction differ");
 const uint32_t at=0x76000000+uint32_t((index/c.game_st.repulse_field_width)*171+index%c.game_st.repulse_field_width),aligned=at&~3u;
 uint32_t original=0;c.eud101_read_repulse101(aligned,original);const auto before=c.st.repulse_field;
 c.eud95_write(aligned,original^1u);require95(c.st.repulse_field!=before&&c.eud95_read(aligned)==(original^1u)&&c.eud95_read_shadow.empty(),"Mutable repulsion write did not change the actual native cell");
 native_save::HostState host;require95(!native_save::save(c,&c,host).empty(),"Valid persistent repulsion write was not saved");
 c.eud95_write(aligned,original);require95(c.eud95_read_shadow.empty(),"Restored repulsion reader retained a shadow");
 const auto savedCount=c.st.repulse_field[index];c.decrement_repulse_field(flyer);
 require95(c.eud101_read_repulse101(aligned,value)&&uint8_t(value>>(8*(at&3)))==savedCount-1,"Repulsion projection ignored native decrement");
 c.increment_repulse_field(flyer);require95(c.st.repulse_field[index]==savedCount,"Repulsion test failed to restore native count");
 auto saved=native_save::save(c,&c,host);const auto checksum=sync89();c.st.repulse_field[index]^=1;
 native_save::restore(c,&c,saved);require95(sync89()==checksum&&c.st.repulse_field[index]==savedCount,"Native repulsion state failed save/restore");
}
static void world101(const std::string& map){
 map89(map);auto original=file101(map);auto metadata=g_ui->game_st.eud_archive95;
 require95(!metadata.empty(),"Generated archive program was not admitted as EUD");
 const auto signature=native_save::assets_signature(*g_ui,g_campaign);
 const auto legacy_signature=native_save::assets_signature(*g_ui,g_campaign,13);
 require95(g_ui->game_st.eud_archive_content_hash101==eud_archive95::content_hash101(original.data(),original.size()),"Streaming original archive identity differs from byte identity");
 std::vector<uint8_t> identity_save;
 auto base=read_asset(-1,"rez/network.tbl"),explicitBase=read_asset(0,"rez/network.tbl"),mapResource=read_asset(3,"rez/network.tbl");
 require95(!base.empty()&&!mapResource.empty()&&base!=mapResource,"Fixture does not distinguish base/map resource");
 a_vector<uint8_t> out;g_ui->load_data_file(out,"rez/network.tbl");require95(out==base,"Unchanged loader priority regressed");
 std::vector<uint64_t> hashes{sync89()};
 for(int frame=1;frame<=120;++frame){
  native_step();require95(g_ui->st.current_frame==frame,"Generated archive program did not advance");hashes.push_back(sync89());
  if(frame==1)require95(!g_ui->st.eud95.archive_changed101,"SCMLoader ran before its authored frame");
  if(frame==4){
   auto& c=*g_campaign;auto& e=c.st.eud95;
   require95(e.archive_changed101&&al101::search_order(e.archive_links101)==al101::order{{0,1,2,3}},"Authored destructive readers/list splice did not raise map priority");
   require95(c.eud95_read_shadow.empty()&&!c.eud101_archive_transaction.dirty,"Authored pointer copy left incomplete writes");
   // Inspect without incrementing the synchronized VM read counter: these
   // assertions are not recorded gameplay input.
   uint32_t tail=0,head=0,header=0;
   require95(c.eud101_archive_transaction.read(e.archive_links101,e.archive_changed101,0x1505adfc,tail)&&c.eud101_archive_transaction.read(e.archive_links101,e.archive_changed101,0x1505ae00,head)&&tail==al101::addresses[3]&&head==al101::addresses[0],"Storm list head/tail do not reflect mutation");
   require95(eud_archive95::read_dword(metadata,0x30000130,header)&&header==eud_archive95::header_base&&g_ui->game_st.eud_archive95==metadata,"List mutation changed original archive metadata");
   require95(read_asset(-1,"rez/network.tbl")==mapResource&&read_asset(0,"rez/network.tbl")==explicitBase,"Implicit and explicit native asset paths disagree");
   out.clear();g_ui->load_data_file(out,"rez/network.tbl");require95(out==mapResource,"Engine resource callback ignored archive order");
   require95(text101(read_asset(-1,"eud101/only-map.bin"))=="original map resource101","Map-only named resource unavailable");
   require95(read_asset(-1,"eud101/missing.bin").empty(),"Missing resource fabricated bytes");
   reject101([&]{g_ui->load_data_file(out,"eud101/missing.bin");},"Engine missing resource did not reject");
   require95(native_save::assets_signature(*g_ui,g_campaign)==signature,"Archive ordering changed original asset identity");
   const auto committed=e.archive_links101;const auto checksum=sync89();
   c.eud101_archive_transaction.write(e.archive_links101,e.archive_changed101,al101::terminator,0xdeadbeef,0xffffffffu);
   reject101([&]{al101::order order{};c.eud101_resource_order101(order);},"Resource lookup traversed incomplete foreign links");
   native_save::HostState host;
   reject101([&]{native_save::save(*g_ui,g_campaign,host);},"Incomplete archive transaction was saved");
   reject101([&]{c.eud101_archive_transaction.commit(e.archive_links101,e.archive_changed101);},"Foreign pointer committed");
   require95(e.archive_links101==committed&&sync89()==checksum,"Rejected archive update changed world/hash");
   auto saved=native_save::save(*g_ui,g_campaign,host);
   identity_save=saved;
   set_links101(al101::make_links({{2,1,0,3}}));require95(sync89()!=checksum,"Committed archive order absent from synchronization hash");
   native_save::restore(*g_ui,g_campaign,saved);require95(sync89()==checksum&&g_ui->st.eud95.archive_links101==committed,"Saved archive order failed to restore");
   out.clear();g_ui->load_data_file(out,"rez/network.tbl");require95(out==mapResource,"Resource order did not follow restored state");
  }
 }
 auto recording=native_replay::save();auto parsed=native_replay::parse(recording.data(),recording.size());
 require95(parsed.rules.original_archive101==original&&parsed.rules.eud_archive==metadata,"Replay did not retain exact original compressed archive");
 require95(recording.size()-parsed.classicSize-original.size()-metadata.size()==native_replay::FOOTER_FIXED_BYTES101,"Replay aggregate footer bound differs from serialization");
 // Remove the mounted map; all replay resource reads must use footer-owned bytes.
 open_archive(3,"");native_replay::open(recording.data(),recording.size());
 for(int frame=1;frame<=120;++frame){native_step();if(g_ui->st.current_frame!=frame||sync89()!=hashes[frame])std::cerr<<"Archive replay divergence at frame "<<frame<<" actual "<<g_ui->st.current_frame<<" reads "<<g_ui->st.eud95.reads<<"\n";require95(g_ui->st.current_frame==frame&&sync89()==hashes[frame],"Resource-bearing replay diverged");if(frame==4){out.clear();g_ui->load_data_file(out,"rez/network.tbl");require95(out==mapResource,"Replay resource depended on external map slot");}}
 for(bool fallback:{false,true}){
  if(fallback){native_replay::checkpoints.clear();native_replay::checkpoint_disabled=true;}
  native_replay::seek(fallback?4:20);unsigned budget=0;while(native_replay::seeking){native_replay::pump_seek();require95(++budget<100,"Archive replay seek stalled");}
  require95(sync89()==hashes[g_ui->st.current_frame],"Archive replay seek restored wrong world");
  out.clear();g_ui->load_data_file(out,"rez/network.tbl");require95(out==mapResource,"Archive replay seek lost owned resource");
 }
 auto* before=g_ui;const auto hash=sync89();
 const size_t archiveAt=recording.size()-8-original.size();
 auto repair=[](std::vector<uint8_t>& bytes){uint64_t hash=native_save::hash_bytes(bytes.data(),bytes.size()-8);for(unsigned i=0;i<8;++i)bytes[bytes.size()-8+i]=uint8_t(hash>>(8*i));};
 auto repairArchive=[&](std::vector<uint8_t>& bytes){const uint64_t hash=eud_archive95::content_hash101(bytes.data()+archiveAt,original.size());for(unsigned i=0;i<8;++i)bytes[archiveAt-12+i]=uint8_t(hash>>(8*i));repair(bytes);};
 auto bad=recording;bad[archiveAt]^=1;repairArchive(bad);
 reject101([&]{native_replay::open(bad.data(),bad.size());},"Corrupt owned MPQ replaced game");
 require95(g_ui==before&&sync89()==hash,"Corrupt replay rejection was not atomic");
 data_loading::mpq_data archive(original.data(),original.size());auto* entry=archive.mpq.find_hash_table_entry("staredit/scenario.chk");require95(entry,"Fixture scenario missing");
 bad=recording;bad[archiveAt+archive.mpq.archive_offset+archive.mpq.block_table[entry->block_index].data_offset]^=1;repairArchive(bad);
 reject101([&]{native_replay::open(bad.data(),bad.size());},"Mismatched original CHK replaced game");
 require95(g_ui==before&&sync89()==hash,"Mismatched CHK rejection was not atomic");
 bad=recording;eud_archive95::put32(bad.data()+archiveAt-4,uint32_t(native_replay::MAX_ARCHIVE101+1));repair(bad);
 reject101([&]{native_replay::open(bad.data(),bad.size());},"Oversized original archive length accepted");
 require95(g_ui==before&&sync89()==hash,"Oversized replay rejection was not atomic");
 // Same CHK, MPQ tables and resource byte length; only original resource bytes
 // differ. Old save identities stay compatible, while schema14 binds resources.
 auto variant=original;const auto* resource=archive.mpq.find_hash_table_entry("rez/network.tbl");require95(resource,"Fixture map resource missing");
 const size_t resourceAt=archive.mpq.archive_offset+archive.mpq.block_table[resource->block_index].data_offset;
 bad=recording;bad[archiveAt+resourceAt+8]^=1;repair(bad);
 reject101([&]{native_replay::open(bad.data(),bad.size());},"Resource-only replay corruption replaced game");
 require95(g_ui==before&&sync89()==hash,"Resource-only replay corruption rejection was not atomic");
 variant[resourceAt+8]^=1;
 const std::string variantPath=map+".identity-variant.scx";{std::ofstream file(variantPath,std::ios::binary);file.write(reinterpret_cast<const char*>(variant.data()),variant.size());require95(bool(file),"Cannot write original identity fixture variant");}
 map89(variantPath);require95(g_ui->game_st.eud_archive95==metadata&&native_save::assets_signature(*g_ui,g_campaign,13)==legacy_signature,"Legacy signature changed for equal metadata identity");
 require95(native_save::assets_signature(*g_ui,g_campaign)!=signature,"New save identity ignored changed resource bytes");
 before=g_ui;const auto variantHash=sync89();reject101([&]{native_save::restore(*g_ui,g_campaign,identity_save);},"Save accepted different original map resource bytes");
 require95(g_ui==before&&sync89()==variantHash,"Resource identity save rejection was not atomic");
}
int main(int argc,char** argv){try{
 require95(argc==3,"Usage: native-eud-archive101 CORE FIXTURE_DIRECTORY");pure101(argv[2]);core89(argv[1]);invalid_pass101(std::string(argv[2])+"/eud-archive-invalid101.scx");baseline_restore101(std::string(argv[2])+"/eud-archive-search101.scx");world101(std::string(argv[2])+"/eud-archive-search101.scx");repulse101(std::string(argv[2])+"/eud-repulse-read101.scx");close_game();
 std::cout<<"PASS "<<checks95<<" retained archive/repulse102 checks:24 orders, authored pointer/indirect reads, live collision cells, resource collisions, atomic graph/replay rejection, immutable baseline save/restore, owned archive playback and seeks\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
