#define main previous_replay81_main
#include "native_replay81.cpp"
#undef main
#include <filesystem>
#include "replay159_cases.h"
static std::vector<uint8_t> file159(const std::string& path){std::ifstream f(path,std::ios::binary);check(bool(f),"Replay fixture unavailable");return {std::istreambuf_iterator<char>(f),{}};}
int main(int argc,char** argv){try{
 std::cout.setf(std::ios::unitbuf);check(argc==3,"Usage: native-replay159 CORE_DIR FIXTURE_DIR");std::string core=argv[1];
 open_archive(0,core+"/StarDat.mpq");open_archive(1,core+"/BrooDat.mpq");open_archive(2,core+"/patch_rt.mpq");
 bool allPassed=true;for(const char* name:{"LastReplay","example","stryker","stryker2","stryker3","broken_tags"}){try{
  auto bytes=file159(std::string(argv[2])+"/"+name+".rep");
  if(std::string(name)!="example"&&std::string(name)!="broken_tags"){
   auto before=g_ui?world_hash():0;bool rejectedProfile=false;try{native_replay::open(bytes.data(),bytes.size());}catch(const std::exception& e){rejectedProfile=std::string(e.what()).find("build/configuration is not yet supported")!=std::string::npos;}
   check(rejectedProfile,"Unaudited Remastered profile was not explicitly rejected");check(!g_ui||world_hash()==before,"Unsupported profile replaced current replay");std::cout<<"PASS unsupported profile rejected: "<<name<<"\n";continue;
  }
  auto p=native_replay::parse(bytes.data(),bytes.size());check(p.remastered159,"Expected modern replay");
  admission159(p);
  auto selections=commands159(p);size_t selection_cursor=0,misses=0,resolved=0,inconsistent=0,wrongOwners=0,emptySelections=0;int first_miss=-1;
  std::cout<<"PARSED "<<name<<" frames="<<p.frames<<" expanded="<<p.expanded159<<"\n";
  native_replay::open(bytes.data(),bytes.size());check(g_ui->game_st.remastered_replay159,"Modern playback mode missing");
  check(g_ui->st.units_container.allocation_limit==(p.expanded159?3400u:1700u),"Wrong modern unit capacity");
  check(g_ui->st.bullets_container.allocation_limit==(p.expanded159?400u:100u),"Wrong modern bullet capacity");
  rules159();std::unordered_map<uint32_t,int> lastLive;unsigned detailCount=0;
  std::vector<unsigned> sums;for(int frame=0;frame<p.frames;++frame){
  for(int owner=0;owner<12;owner++)for(auto* obj:ptr(g_ui->st.player_units[owner]))if(obj->sprite&&obj->order_type&&!g_ui->unit_dead(obj)){auto& v=*obj;
   unsigned bits=p.expanded159?13:11,field=v.index+1;if(p.expanded159)field=v.index==0?1:v.index<1700?v.index+1701:v.index-1698;
   lastLive[uint32_t(field)|(v.unit_id_generation<<bits)]=frame;
  }
  while(selection_cursor<selections.size()&&selections[selection_cursor].frame==unsigned(frame)){
   auto& c=selections[selection_cursor++];if(c.op==99||c.op==100){bool bad=false;unsigned found=0;int slot=-1;for(int j=0;j<8;j++)if(native_replay::u32(p.header.data()+161+j*36+4)==c.owner)slot=j;
    for(unsigned i=0;i<c.payload[0];++i){auto tag=native_replay::u32(c.payload.data()+1+i*4);auto* u=g_ui->replay_tag159(tag);if(u){++found;++resolved;if(c.payload[0]>1&&u->owner!=slot){++wrongOwners;bad=true;}}else{++misses;bad=true;if(first_miss<0)first_miss=frame;
      if(detailCount++<12){unsigned bits=p.expanded159?13:11,field=tag&((1u<<bits)-1),index=!p.expanded159?field-1:field==1?0:field>=1702?field-1701:field+1698;auto* raw=g_ui->st.units_container.try_get(index);auto seen=lastLive.find(tag);
       std::cout<<"MISS "<<name<<" frame="<<frame<<" tag="<<tag<<" index="<<index<<" wantedGen="<<(tag>>bits)<<" currentGen="<<(raw?int(raw->unit_id_generation):-1)<<" owner="<<(raw?int(raw->owner):-1)<<" type="<<(raw&&raw->unit_type?int(raw->unit_type->id):-1)<<" order="<<(raw&&raw->order_type?int(raw->order_type->id):-1)<<" sprite="<<(raw&&raw->sprite?1:0)<<" lastAlive="<<(seen==lastLive.end()?-1:seen->second)<<"\n";
      }}}
    if(bad)++inconsistent;if(c.payload[0]&&!found)++emptySelections;
   }
  }native_replay::advance();if(frame%1000==999)sums.push_back(sim_checksum(g_ui->st));}
  auto end=world_hash();std::cout<<"PLAYED "<<name<<" hash="<<end<<" selections="<<resolved<<" misses="<<misses<<" inconsistent="<<inconsistent<<" wrongOwners="<<wrongOwners<<" emptySelections="<<emptySelections<<" firstMiss="<<first_miss<<"\n";
  native_replay::open(bytes.data(),bytes.size());size_t at=0;
  for(int frame=0;frame<p.frames;++frame){native_replay::advance();if(frame%1000==999)check(sim_checksum(g_ui->st)==sums.at(at++),"Replay repeated simulation diverged");}
  check(world_hash()==end,"Replay repeated full world diverged");
  native_replay::seek(p.frames/2);while(native_replay::seeking)native_replay::pump_seek();
  while(g_ui->st.current_frame<p.frames)native_replay::advance();check(world_hash()==end,"Replay checkpoint seek diverged");
  auto before=world_hash();auto damaged=bytes;damaged.at(32)^=1;rejected([&]{native_replay::open(damaged.data(),damaged.size());},"Corrupt replay accepted");check(world_hash()==before,"Rejected replay replaced live state");
  if(!p.expanded159){auto narrow=legacy_equivalent159(p);native_replay::open(narrow.data(),narrow.size());size_t cursor=0;for(int frame=0;frame<p.frames;frame++){native_replay::advance();if(frame%1000==999)check(sim_checksum(g_ui->st)==sums.at(cursor++),"Modern command semantics differ from classic encoding");}check(world_hash()==end,"Modern/classic full world differs");}
  std::cout<<"PASS "<<name<<" repeated playback + seek parity\n";
 }catch(const std::exception& e){allPassed=false;std::cout<<"FIXTURE_FAILED "<<name<<": "<<e.what()<<"\n";close_game();}
 }
 close_game();std::cout<<"PASS checks="<<checks<<"\n";return allPassed?0:1;
 }catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<"\n";return 1;}}
