// Original Braxis simulation/layout/fog, private surrogate HD pixels and real
// modern star placement metadata. This is not original Remastered artwork.
#define main retained_stars158_main
#include "native_stars158.cpp"
#undef main
#include <chrono>
extern uint64_t copies160,copyPixels160;
using Clock160=std::chrono::steady_clock;
static double median160(std::vector<double> v){std::sort(v.begin(),v.end());return v[v.size()/2];}
int main(int argc,char**argv){try{
 need(argc==5,"space-mission160 DATA PACK INDEXED_SPK OUTPUT");std::cout.setf(std::ios::unitbuf);
 Gpu132Egl egl;const fs::path data=argv[1],pack=argv[2],out=argv[4];catalog(pack,argv[3]);fs::create_directories(out);
 mount(data,data/"patch_rt.mpq");init();g_ui->hud_bottom_inset=80;hd::enhanced_effects.store(false);
 unsigned raster=0,exactCpuGpu=0;
 for(bool hdMode:{false,true}){
  need(set_hd2_sprites(pack.string(),hdMode)>0,"Mode activation failed");
  for(int view=0;view<2;++view)for(int zoom:{100,75,50}){
   const int w=640*100/zoom,h=360*100/zoom,scale=hdMode?2:1,shown=hd::hud_visible_rows(h,true);
   openbw_resize(w,h);openbw_set_view_scale(zoom/100.);g_ui->screen_pos=view==0?bwgame::xy{288,3552}:bwgame::xy{640,480};g_ui->fog_player=view==0?1:-1;
   std::vector<uint8_t> expected(size_t(w)*h*scale*scale*4);std::vector<double> cpuTimes,gpuTimes;
   auto cpuFrame=[&]{render_world_pixels(expected.data(),w*scale*4,w*scale,h*scale,0);};
   auto gpuFrame=[&]{g_ui->external_minimap=true;g_ui->hd2_output_requested=true;g_ui->hd2_visible_height=shown;hd::SceneScope scope(&stardroid::gpu::scene());openbw_render(0);stardroid::gpu::scene().flush();glFinish();};
   const auto state=simulation_hash158();
   for(int sample=-1;sample<3;++sample){auto start=Clock160::now();cpuFrame();auto end=Clock160::now();if(sample>=0)cpuTimes.push_back(std::chrono::duration<double,std::milli>(end-start).count());}
   uint64_t draws=0,uploads=0,bytes=0,copies=0,pixels=0;stardroid::gpu::Statistics last{};
   uint64_t tiles=0,empty=0,stars=0;
   for(int sample=-2;sample<5;++sample){const auto before=stardroid::gpu::statistics();const auto c=copies160,p=copyPixels160;
    hd::space_tiles160=hd::space_empty_tiles160=hd::space_stars160=0;
    auto start=Clock160::now();gpuFrame();auto end=Clock160::now();last=stardroid::gpu::statistics();
    if(sample>=0){gpuTimes.push_back(std::chrono::duration<double,std::milli>(end-start).count());draws+=last.draws-before.draws;uploads+=last.uploads-before.uploads;bytes+=last.uploaded_bytes-before.uploaded_bytes;copies+=copies160-c;pixels+=copyPixels160-p;}
    tiles=hd::space_tiles160;empty=hd::space_empty_tiles160;stars=hd::space_stars160;
   }
   need(simulation_hash158()==state,"Rendering changed real mission simulation");
   auto actual=gpu132_read_texture(stardroid::gpu::world_texture(),stardroid::gpu::world_width(),stardroid::gpu::world_height());expected.resize(size_t(w)*shown*scale*scale*4);
   need(expected.size()==actual.size(),"Full mission dimensions differ");
   unsigned maxDelta=0;uint64_t changedChannels=0;
   for(size_t i=0;i<actual.size();++i){unsigned delta=unsigned(std::abs(int(actual[i])-int(expected[i])));maxDelta=std::max(maxDelta,delta);changedChannels+=delta!=0;}
   exactCpuGpu+=changedChannels==0;
   for(bool cpu:{false,true}){const auto& pixels=cpu?expected:actual;std::ofstream capture(out/("case-"+std::to_string(raster)+(cpu?"-cpu.rgba":"-gpu.rgba")),std::ios::binary);capture.write(reinterpret_cast<const char*>(pixels.data()),pixels.size());}++raster;
   const auto memory=g_ui->hd2_terrain.memory_stats133();
   std::cout<<"BENCH {\"mode\":\""<<(hdMode?"surrogate_hd":"original_classic")<<"\",\"view\":\""<<(view?"revealed_space":"original_start_fog")<<"\",\"zoomPercent\":"<<zoom<<",\"logicalWidth\":"<<w<<",\"logicalHeight\":"<<h<<",\"shownRows\":"<<shown
    <<",\"terrainCalls\":"<<tiles<<",\"emptyTerrainCalls\":"<<empty<<",\"starSubmissions\":"<<stars<<",\"draws\":"<<draws/5<<",\"uploads\":"<<uploads/5<<",\"uploadedBytes\":"<<bytes/5<<",\"copies\":"<<copies/5<<",\"copiedPixels\":"<<pixels/5
    <<",\"worldTargetBytes\":"<<last.world_target_bytes<<",\"gpuAssetBytes\":"<<last.hd_asset_bytes<<",\"gpuCacheLimit\":"<<last.hd_asset_limit<<",\"terrainBytes\":"<<memory.decoded_bytes<<",\"hostCpuMedianMs\":"<<median160(cpuTimes)<<",\"hostSoftwareGlesMedianMs\":"<<median160(gpuTimes)<<",\"cpuGpuMaxChannelDelta\":"<<maxDelta<<",\"cpuGpuChangedChannels\":"<<changedChannels<<"}\n";
  }
 }
 close_game();stardroid::gpu::release();
 std::cout<<"RESULT {\"passed\":true,\"checks\":"<<checks<<",\"rasterCases\":"<<raster<<",\"cpuGpuExactCases\":"<<exactCpuGpu<<",\"originalMission\":305,\"originalHdArtwork\":false,\"modernStarPlacements\":2832,\"hardwarePerformanceEvidence\":false,\"renderer\":\""<<egl.renderer()<<"\"}\n";
 }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
