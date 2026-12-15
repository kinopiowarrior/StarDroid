// Identical deterministic full-renderer workload for baseline and candidate.
// The runner creates private instrumented source copies; shipped sources stay untouched.
#include "../native/runtime.cpp"
#include <algorithm>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <numeric>
namespace fs=std::filesystem;
namespace hd=stardroid::remastered::live;
using namespace bwgame;
using Pixels=std::vector<uint32_t>;
static void need(bool ok,const std::string& why){if(!ok)throw std::runtime_error(why);}
static uint64_t hash_bytes(const void* raw,size_t count){auto* bytes=static_cast<const uint8_t*>(raw);uint64_t h=1469598103934665603ull;for(size_t i=0;i<count;++i){h^=bytes[i];h*=1099511628211ull;}return h;}
static uint64_t world_hash(){std::vector<uint8_t>b;native_save::Codec codec(false,b,g_ui->st);codec.world();return hash_bytes(b.data(),b.size());}
static uint64_t raster_hash(const Pixels& p){return hash_bytes(p.data(),p.size()*sizeof(uint32_t));}
static void capture(const fs::path& path,const Pixels& data,int width,int height){std::ofstream f(path,std::ios::binary);f<<"P6\n"<<width<<' '<<height<<"\n255\n";for(uint32_t p:data)f.write(reinterpret_cast<const char*>(&p),3);need(bool(f),"Cannot write raster capture");}
static double draw(Pixels& out,int width,int height){auto before=std::chrono::steady_clock::now();render_world_pixels(reinterpret_cast<uint8_t*>(out.data()),size_t(width)*8,width*2,height*2,0);return std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-before).count();}
static void center(xy point,int width,int height){g_ui->screen_pos=point-xy(width/2,height/2);g_ui->clamp_viewport();}
static void stats(std::ostream& out,const regression130::Counters& c){out<<"\"imageRequests\":"<<c.image_requests<<",\"imageHD\":"<<c.image_hd<<",\"imageClassicMode\":"<<c.image_classic_mode<<",\"imageIntentionalFallback\":"<<c.image_intentional<<",\"imageOffscreen\":"<<c.image_offscreen<<",\"imageMissingAsset\":"<<c.image_missing_asset<<",\"imageTransientFallback\":"<<c.image_transient_fallback<<",\"spriteRequests\":"<<c.sprite_gets<<",\"spriteNulls\":"<<c.sprite_nulls<<",\"detailDraws\":"<<c.detail_draws<<",\"detailFailures\":"<<c.detail_failures<<",\"detailBadAlloc\":"<<c.detail_bad_alloc<<",\"detailDrops\":"<<c.detail_drops<<",\"terrainRequests\":"<<c.terrain_gets<<",\"terrainNulls\":"<<c.terrain_nulls<<",\"injectedFaults\":"<<c.faults;}
static void setup(const fs::path& data,const fs::path& map,int width,int height,int campaign){
 const char* names[]={"StarDat.mpq","BrooDat.mpq","patch_rt.mpq"};for(int i=0;i<3;++i)open_archive(i,(data/names[i]).string());
 if(campaign){open_archive(3,(data/(campaign>=300?"BroodWar.mpq":"StarCraft.mpq")).string());openbw_init_campaign(width,height,campaign);}
 else{open_archive(3,map.string());openbw_init(width,height,1,0);}
 need(g_ui!=nullptr,"No initialized renderer");g_ui->competitive=false;g_ui->fog_player=-1;g_ui->st.players[1].controller=player_t::controller_computer_game;g_ui->st.alliances[0][1]=g_ui->st.alliances[1][0]=1;
 const xy at{1032,761};center(at,width,height);
 if(!campaign){const UnitTypes types[]={UnitTypes::Terran_Marine,UnitTypes::Terran_Firebat,UnitTypes::Terran_Medic,UnitTypes::Terran_Goliath,UnitTypes::Terran_Vulture,UnitTypes::Terran_Siege_Tank_Tank_Mode,UnitTypes::Terran_Wraith,UnitTypes::Terran_Battlecruiser,UnitTypes::Zerg_Zergling,UnitTypes::Zerg_Hydralisk,UnitTypes::Zerg_Ultralisk,UnitTypes::Zerg_Mutalisk,UnitTypes::Zerg_Guardian,UnitTypes::Zerg_Overlord,UnitTypes::Zerg_Queen,UnitTypes::Zerg_Defiler,UnitTypes::Protoss_Zealot,UnitTypes::Protoss_Dragoon,UnitTypes::Protoss_High_Templar,UnitTypes::Protoss_Dark_Templar,UnitTypes::Protoss_Archon,UnitTypes::Protoss_Dark_Archon,UnitTypes::Protoss_Scout,UnitTypes::Protoss_Carrier};
  for(int row=0;row<8;++row)for(int col=0;col<12;++col){xy pos=at+xy((col-6)*42,(row-4)*44);auto* unit=g_ui->create_completed_unit(g_ui->get_unit_type(types[(row*12+col)%24]),pos,1);need(unit&&unit->sprite&&unit->sprite->main_image,"Could not create scene unit");if(row==0&&col<4){auto* image=unit->sprite->main_image;image->modifier=col==0?3:col==1?12:16;}}
 }
}
int main(int argc,char**argv){try{
 need(argc==8,"Usage: renderer130 DATA MAP PACK OUTPUT WIDTH HEIGHT MODE");const fs::path data=argv[1],map=argv[2],pack_path=argv[3],output=argv[4];int width=std::stoi(argv[5]),height=std::stoi(argv[6]);std::string mode=argv[7];const bool effects=mode!="motion-flat",motion=mode=="motion"||mode=="motion-flat",fault=mode=="fault";const int campaign=mode=="jungle"?101:mode=="ashworld"?306:0;
 fs::create_directories(output);setup(data,map,width,height,campaign);Pixels pixels(size_t(width)*height*4),classic;
 set_hd2_sprites("",false);draw(pixels,width,height);classic=pixels;capture(output/"classic.ppm",pixels,width*2,height*2);
 need(hd::configure(pack_path.string(),true)==999,"Incomplete HD generation");g_ui->prepare_hd2_palette();hd::enhanced_effects.store(effects);const auto pack=std::atomic_load(&hd::active_pack);
 const uint64_t start_world=world_hash();regression130::counters={};if(fault)regression130::fail_detail_growth_after=8192;
 const double cold=draw(pixels,width,height);const auto cold_counters=regression130::counters;const uint64_t cold_hash=raster_hash(pixels);need(world_hash()==start_world,"Cold render mutated simulation");capture(output/"cold.ppm",pixels,width*2,height*2);
 size_t changed=0;for(size_t i=0;i<pixels.size();++i)changed+=pixels[i]!=classic[i];need(changed>1000,"Scene remained classic");
 // Fixed paused frames warm all visible cache entries before measured frames.
 for(int i=0;i<3;++i)draw(pixels,width,height);const uint64_t warm_hash=raster_hash(pixels);capture(output/"warm.ppm",pixels,width*2,height*2);
 const size_t loads_before=pack->loads,evictions_before=pack->evictions;std::vector<double> times;std::ofstream trace(output/"frames.jsonl");size_t unstable=0;uint64_t sequence_hash=1469598103934665603ull;regression130::counters={};
 for(int frame=0;frame<32;++frame){if(motion){for(int step=0;step<2;++step)native_step();center(xy(1032+(frame%16-8)*12,761+(frame/16)*28),width,height);}const auto before=world_hash();const size_t load0=pack->loads,evict0=pack->evictions;auto counters0=regression130::counters;double ms=draw(pixels,width,height);times.push_back(ms);need(world_hash()==before,"Measured render mutated simulation");uint64_t hash=raster_hash(pixels);if(!motion&&hash!=warm_hash)++unstable;sequence_hash^=hash;sequence_hash*=1099511628211ull;
 trace<<"{\"frame\":"<<frame<<",\"cpuDrawMs\":"<<ms<<",\"rasterHash\":\""<<std::hex<<hash<<std::dec<<"\",\"loads\":"<<pack->loads-load0<<",\"evictions\":"<<pack->evictions-evict0<<",\"spriteNulls\":"<<regression130::counters.sprite_nulls-counters0.sprite_nulls<<",\"detailDrops\":"<<regression130::counters.detail_drops-counters0.detail_drops<<",\"transientFallback\":"<<regression130::counters.image_transient_fallback-counters0.image_transient_fallback<<"}\n";
 if(frame==15||frame==31)capture(output/("frame-"+std::to_string(frame)+".ppm"),pixels,width*2,height*2);
 }
 auto sorted=times;std::sort(sorted.begin(),sorted.end());const double mean=std::accumulate(times.begin(),times.end(),0.0)/times.size(),p95=sorted[size_t(std::ceil(sorted.size()*.95))-1];
 need(unstable==0,"Paused frames changed raster unexpectedly");need(regression130::counters.image_transient_fallback==0&&regression130::counters.sprite_nulls==0&&regression130::counters.detail_drops==0,"Unexpected warm-frame HD fallback");
 need(pack->bytes<=hd::max_pack_bytes,"Sprite cache exceeded bounded budget");std::cout<<"RESULT {\"passed\":true,\"width\":"<<width<<",\"height\":"<<height<<",\"mode\":\""<<mode<<"\",\"frames\":"<<times.size()<<",\"unitsSpawned\":"<<(campaign?0:96)<<",\"tileset\":"<<g_ui->game_st.tileset_index<<",\"coldDrawMs\":"<<cold<<",\"meanDrawMs\":"<<mean<<",\"p95DrawMs\":"<<p95<<",\"pausedRasterChanges\":"<<unstable<<",\"changedFromClassicPixels\":"<<changed<<",\"coldHash\":\""<<std::hex<<cold_hash<<"\",\"warmHash\":\""<<warm_hash<<"\",\"sequenceHash\":\""<<sequence_hash<<"\",\"initialWorldHash\":\""<<start_world<<"\",\"finalWorldHash\":\""<<world_hash()<<std::dec<<"\",\"spriteCacheBytes\":"<<pack->bytes<<",\"spriteCachePeakBytes\":"<<pack->peak_bytes<<",\"spriteWarmLoads\":"<<pack->loads-loads_before<<",\"spriteWarmEvictions\":"<<pack->evictions-evictions_before<<",\"terrainCacheBytes\":"<<g_ui->hd2_terrain.resident_bytes()<<",\"coldCounters\":{";stats(std::cout,cold_counters);std::cout<<"},\"warmCounters\":{";stats(std::cout,regression130::counters);std::cout<<"}}\n";close_game();
 }catch(const std::exception&e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
