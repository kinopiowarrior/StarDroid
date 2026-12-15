#define main multiplayer_original_main
#include "native_multiplayer.cpp"
#undef main

// Run a combatant, then the observer over the same commands. Host save and
// replay snapshots belong to the combatants and exclude spectator identity.
static void compare(bool ums) {
 int races[8]={1,2}, players[8]={1,1}, colors[8]={0,1,2,3,4,5,6,7};
 std::array<std::string,8> names={"Alpha","Beta"};
 std::vector<uint64_t> trace;
 std::vector<std::array<std::vector<uint8_t>,8>> commands;
 std::vector<uint8_t> saved, recordedActions;
 for(int pass=0;pass<2;pass++){
  const bool viewer=pass==1;
  configured_init(640,480,viewer?-1:0,races,players,2,true,false,true,nullptr,false,false,ums,colors,&names,0,ums?1:0);
  require(g_ui->observer159==viewer && (!viewer||g_ui->fog_player==-1),"Incorrect native observer presentation");
  require(native_replay::recording.present && !native_replay::recording.observer159,"Replay must retain the combatant roster");
  for(int frame=0;frame<256;frame+=4){
   if(frame==128){
    auto bytes=native_replay::save();
    require(!bytes.empty(),"Missing native replay");
    auto parsed=native_replay::parse(bytes.data(),bytes.size());
    if(!viewer){saved=net_save();recordedActions=parsed.actions;}
    else require(parsed.actions==recordedActions,"Observer replay actions differ");
    if(viewer){bool blocked=false;try{net_save();}catch(const std::exception&){blocked=true;}require(blocked,"Viewer saved a host checkpoint");net_restore(saved);require(g_ui->observer159 && g_ui->spectator && g_ui->fog_player==-1,"Save lost native viewer role");}
   }
   if(!viewer){
    trace.push_back(net_hash());
    commands.emplace_back();auto& turn=commands.back();
    for(int p=0;p<2;p++){auto raw=input(p,frame);turn[p].assign(raw.begin(),raw.end());}
   }else{
    require(trace[frame/4]==net_hash(),"Host and observer world hashes differ");
    command(49,frame%8?1:-1,0,0,0);
    command(24,0,99,0,0);
    require(net_hash()==trace[frame/4],"Local observer UI command modified simulation");
   }
   net_apply_all(commands[frame/4]);
   for(int i=0;i<4;i++)net_step();
  }
  if(!viewer)trace.push_back(net_hash());else require(trace.back()==net_hash(),"Final observer world differs");
 }
}
int main(int argc,char** argv){try{
 if(argc!=3)throw std::runtime_error("native_room_observer204 CORE MAP");
 std::string d=argv[1];open_archive(0,d+"/StarDat.mpq");open_archive(1,d+"/BrooDat.mpq");open_archive(2,d+"/patch_rt.mpq");open_archive(3,argv[2]);
 compare(false);compare(true);
 std::cout<<"PASS 256 melee + 256 UMS frames, 130 shared hashes, two host saves restored on observer, native view isolation and replay headers\n";
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<"\n";return 1;}}
