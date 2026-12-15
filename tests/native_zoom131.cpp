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
static void setup131(const fs::path& data,const fs::path& map,int width,int height,int campaign){
 const char* names[]={"StarDat.mpq","BrooDat.mpq","patch_rt.mpq"};for(int i=0;i<3;++i)open_archive(i,(data/names[i]).string());
 if(campaign){open_archive(3,(data/(campaign>=300?"BroodWar.mpq":"StarCraft.mpq")).string());openbw_init_campaign(width,height,campaign);}
 else{open_archive(3,map.string());openbw_init(width,height,1,0);}
 need(g_ui!=nullptr,"No initialized renderer");g_ui->competitive=false;g_ui->fog_player=-1;g_ui->st.players[1].controller=player_t::controller_computer_game;g_ui->st.alliances[0][1]=g_ui->st.alliances[1][0]=1;
 const xy at{1032,761};center(at,width,height);
 if(!campaign){const UnitTypes types[]={UnitTypes::Terran_Marine,UnitTypes::Terran_Firebat,UnitTypes::Terran_Medic,UnitTypes::Terran_Goliath,UnitTypes::Terran_Vulture,UnitTypes::Terran_Siege_Tank_Tank_Mode,UnitTypes::Terran_Wraith,UnitTypes::Terran_Battlecruiser,UnitTypes::Zerg_Zergling,UnitTypes::Zerg_Hydralisk,UnitTypes::Zerg_Ultralisk,UnitTypes::Zerg_Mutalisk,UnitTypes::Zerg_Guardian,UnitTypes::Zerg_Overlord,UnitTypes::Zerg_Queen,UnitTypes::Zerg_Defiler,UnitTypes::Protoss_Zealot,UnitTypes::Protoss_Dragoon,UnitTypes::Protoss_High_Templar,UnitTypes::Terran_Ghost,UnitTypes::Protoss_Archon,UnitTypes::Protoss_Dark_Archon,UnitTypes::Protoss_Scout,UnitTypes::Protoss_Carrier};
  for(int row=0;row<8;++row)for(int col=0;col<12;++col){xy pos=at+xy((col-6)*42,(row-4)*44);auto* unit=g_ui->create_completed_unit(g_ui->get_unit_type(types[(row*12+col)%24]),pos,1);need(unit&&unit->sprite&&unit->sprite->main_image,"Could not create scene unit");if(row==0&&col>0&&col<4){auto* image=unit->sprite->main_image;image->modifier=col==0?3:col==1?12:16;}}
 }
}
static Pixels physical131(const Pixels& src,int w,int h){
 need(w==2080||w==4160,"Unexpected source width");need(h==960||h==1920,"Unexpected source height");Pixels out(2080*960,0xff000000);int scale=w/2080;
 for(int y=0;y<752;++y)for(int x=0;x<2080;++x){if(scale==1)out[y*2080+x]=src[y*w+x];else{uint32_t pixel=0;for(int shift=0;shift<32;shift+=8){unsigned sum=0;for(int dy=0;dy<2;++dy)for(int dx=0;dx<2;++dx)sum+=(src[(y*2+dy)*w+x*2+dx]>>shift)&255;pixel|=((sum+2)/4)<<shift;}out[y*2080+x]=pixel;}}
 return out;
}
int main(int argc,char**argv){try{
 need(argc==9,"zoom131 DATA MAP PACK OUTPUT LOGICAL_WIDTH LOGICAL_HEIGHT OUTPUT_SCALE EFFECTS");fs::path data=argv[1],map=argv[2],pack_path=argv[3],out=argv[4];int width=std::stoi(argv[5]),height=std::stoi(argv[6]),scale=std::stoi(argv[7]);bool effects=std::stoi(argv[8]);fs::create_directories(out);setup131(data,map,width,height,0);command(21,height*104/480,0,0,0);center(xy(1032,761),width,height);
 const int output_width=width*scale,output_height=height*scale;Pixels pixels(size_t(output_width)*output_height);auto frame=[&]{auto now=std::chrono::steady_clock::now();render_world_pixels(reinterpret_cast<uint8_t*>(pixels.data()),size_t(output_width)*4,output_width,output_height,0);return std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-now).count();};
 set_hd2_sprites("",false);frame();auto classic=physical131(pixels,output_width,output_height);capture(out/"classic.ppm",classic,2080,960);need(hd::configure(pack_path.string(),true)==999,"Incomplete HD generation");g_ui->prepare_hd2_palette();hd::enhanced_effects.store(effects);auto pack=std::atomic_load(&hd::active_pack);const auto initial=world_hash();regression130::counters={};frame();auto cold=physical131(pixels,output_width,output_height);capture(out/"cold.ppm",cold,2080,960);need(cold!=classic,"HD renderer returned Classic pixels");for(int i=0;i<3;++i)frame();
 std::ofstream trace(out/"frames.jsonl");std::vector<double> times;uint64_t sequence=1469598103934665603ull,world_sequence=1469598103934665603ull;regression130::counters={};
 for(int i=0;i<32;++i){native_step();native_step();center(xy(1032+(i%16-8)*12,761+(i/16)*28),width,height);const auto before=world_hash();double ms=frame();need(world_hash()==before,"Render mutated simulation");times.push_back(ms);auto physical=physical131(pixels,output_width,output_height);auto hash=raster_hash(physical);sequence=(sequence^hash)*1099511628211ull;world_sequence=(world_sequence^before)*1099511628211ull;trace<<"{\"frame\":"<<i<<",\"cpuDrawMs\":"<<ms<<",\"rasterHash\":\""<<std::hex<<hash<<"\",\"worldHash\":\""<<before<<std::dec<<"\"}\n";if(i==0||i==15||i==31)capture(out/("frame-"+std::to_string(i)+".ppm"),physical,2080,960);}
 auto sorted=times;std::sort(sorted.begin(),sorted.end());need(regression130::counters.image_transient_fallback==0&&regression130::counters.sprite_nulls==0&&regression130::counters.detail_drops==0,"Unexpected HD fallback");std::cout<<"RESULT {\"passed\":true,\"logicalWidth\":"<<width<<",\"logicalHeight\":"<<height<<",\"outputWidth\":"<<output_width<<",\"outputHeight\":"<<output_height<<",\"outputPixels\":"<<size_t(output_width)*output_height<<",\"physicalWidth\":2080,\"physicalHeight\":960,\"visiblePhysicalHeight\":752,\"effects\":"<<effects<<",\"meanDrawMs\":"<<std::accumulate(times.begin(),times.end(),0.0)/times.size()<<",\"p95DrawMs\":"<<sorted[30]<<",\"sequenceHash\":\""<<std::hex<<sequence<<"\",\"worldSequenceHash\":\""<<world_sequence<<"\",\"initialWorldHash\":\""<<initial<<"\",\"finalWorldHash\":\""<<world_hash()<<std::dec<<"\",\"spriteCacheBytes\":"<<pack->bytes<<",\"counters\":{";stats(std::cout,regression130::counters);std::cout<<"}}\n";close_game();
 }catch(const std::exception&e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}return 0;}
