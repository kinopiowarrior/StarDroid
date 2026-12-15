// Real Braxis world/layout with synthetic HD artwork and explicit star geometry.
#define main retained_stars158_main
#include "native_stars158.cpp"
#undef main
#include <chrono>
extern uint64_t copies162,copyPixels162;
using Clock162=std::chrono::steady_clock;
static double median162(std::vector<double>v){std::sort(v.begin(),v.end());return v[v.size()/2];}
static void opt162(bool enabled,float zoom){
#ifndef STARDROID_BASELINE161
 stardroid::gpu::set_optimization_test(enabled,zoom);
#endif
}
int main(int argc,char**argv){try{
 need(argc==5,"space-mission162 DATA PACK CLASSIC_SPK OUTPUT");std::cout.setf(std::ios::unitbuf);
 Gpu132Egl egl;const fs::path data=argv[1],pack=argv[2],out=argv[4];catalog(pack,argv[3]);fs::create_directories(out);
 mount(data,data/"patch_rt.mpq");init();g_ui->hud_bottom_inset=80;hd::enhanced_effects.store(false);
 unsigned raster=0,fullExact=0,simulationChecks=0;
 for(bool hdMode:{false,true}){
  need(set_hd2_sprites(pack.string(),hdMode)>0,"Mode activation failed");
  for(int view=0;view<2;++view)for(int zoom:{100,75,50}){
   const int w=640*100/zoom,h=360*100/zoom,fullscale=hdMode?2:1,shown=hd::hud_visible_rows(h,true);
   openbw_resize(w,h);openbw_set_view_scale(zoom/100.);g_ui->screen_pos=view==0?bwgame::xy{288,3552}:bwgame::xy{640,480};g_ui->fog_player=view==0?1:-1;
   const auto state=simulation_hash158();std::vector<uint8_t> cpuPixels(size_t(w)*h*fullscale*fullscale*4);opt162(false,1);
   render_world_pixels(cpuPixels.data(),w*fullscale*4,w*fullscale,h*fullscale,0);cpuPixels.resize(size_t(w)*shown*fullscale*fullscale*4);
   need(simulation_hash158()==state,"CPU rendering changed mission state");++simulationChecks;
   const auto key=std::string(hdMode?"hd":"classic")+"-"+std::to_string(view)+"-"+std::to_string(zoom);
   {std::ofstream f(out/(key+"-cpu.rgba"),std::ios::binary);f.write((const char*)cpuPixels.data(),cpuPixels.size());}
   std::vector<uint8_t> offPixels;
#ifdef STARDROID_BASELINE161
   const int variants=1;
#else
   const int variants=hdMode?3:2;
#endif
   for(int variant=0;variant<variants;++variant){
    const std::string mode=variant==0?"off":variant==1?"full":"adaptive";
    opt162(variant!=0,variant==2?zoom/100.f:1.f);std::vector<double> times;
    uint64_t draws=0,uploads=0,bytes=0,copies=0,pixels=0;stardroid::gpu::Statistics last{};
    for(int sample=-2;sample<3;++sample){const auto before=stardroid::gpu::statistics();const auto c=copies162,p=copyPixels162;
     const auto start=Clock162::now();g_ui->external_minimap=true;g_ui->hd2_output_requested=true;g_ui->hd2_visible_height=shown;
     {hd::SceneScope scope(&stardroid::gpu::scene());openbw_render(0);stardroid::gpu::scene().flush();}glFinish();const auto end=Clock162::now();last=stardroid::gpu::statistics();
     need(stardroid::gpu::valid(),"Mission GPU frame failed");
     if(sample>=0){times.push_back(std::chrono::duration<double,std::milli>(end-start).count());draws+=last.draws-before.draws;uploads+=last.uploads-before.uploads;bytes+=last.uploaded_bytes-before.uploaded_bytes;copies+=copies162-c;pixels+=copyPixels162-p;}
    }
    need(simulation_hash158()==state,"GPU rendering changed mission state");++simulationChecks;
    const int scale=stardroid::gpu::world_width()/w;need(scale==1||scale==2,"Invalid density");need(stardroid::gpu::world_width()==w*scale&&stardroid::gpu::world_height()==shown*scale,"Wrong mission target dimensions");
    auto actual=gpu132_read_texture(stardroid::gpu::world_texture(),w*scale,shown*scale);
    if(variant==0)offPixels=actual;
    if(variant!=0&&scale==fullscale){need(actual==offPixels,"Full-resolution experimental mission raster changed");++fullExact;}
    unsigned maxDelta=0;uint64_t changed=0,sum=0;
    for(size_t at=0;at<actual.size();++at){size_t reference=at;
     if(scale!=fullscale){const size_t pixel=at/4,x=pixel%w,y=pixel/w;reference=((y*2+1)*size_t(w)*2+x*2+1)*4+(at%4);}
     const auto& baseline=variant==0?cpuPixels:offPixels;const unsigned d=unsigned(std::abs(int(actual[at])-int(baseline[reference])));maxDelta=std::max(maxDelta,d);changed+=d!=0;sum+=d;
    }
    {std::ofstream f(out/(key+"-"+mode+".rgba"),std::ios::binary);f.write((const char*)actual.data(),actual.size());}++raster;
    std::cout<<"BENCH {\"key\":\""<<key<<"\",\"variant\":\""<<mode<<"\",\"mode\":\""<<(hdMode?"surrogate_hd":"original_classic")<<"\",\"view\":\""<<(view?"revealed_platform":"original_fogged_start")<<"\",\"zoomPercent\":"<<zoom
     <<",\"logicalWidth\":"<<w<<",\"logicalHeight\":"<<h<<",\"shownRows\":"<<shown<<",\"worldDensity\":"<<scale<<",\"draws\":"<<draws/3<<",\"uploads\":"<<uploads/3<<",\"uploadedBytes\":"<<bytes/3<<",\"copies\":"<<copies/3<<",\"copiedPixels\":"<<pixels/3
     <<",\"worldTargetBytes\":"<<last.world_target_bytes<<",\"gpuAssetBytes\":"<<last.hd_asset_bytes<<",\"gpuCacheLimit\":"<<last.hd_asset_limit<<",\"hostSoftwareGlesMedianMs\":"<<median162(times)<<",\"reference\":\""<<(variant==0?"same-state CPU":scale==fullscale?"OFF same resolution":"OFF nearest-downsample quality comparison")<<"\",\"maxChannelDelta\":"<<maxDelta<<",\"changedChannels\":"<<changed<<",\"meanChannelDelta\":"<<double(sum)/actual.size()<<",\"simulationHash\":\""<<state<<"\"}\n";
   }
  }
 }
 close_game();stardroid::gpu::release();std::cout<<"RESULT {\"passed\":true,\"checks\":"<<checks<<",\"rasterCases\":"<<raster<<",\"fullResolutionExact\":"<<fullExact<<",\"simulationChecks\":"<<simulationChecks<<",\"originalMission\":305,\"originalHdArtwork\":false,\"hardwarePerformanceEvidence\":false,\"renderer\":\""<<egl.renderer()<<"\"}\n";
}catch(const std::exception&e){std::cerr<<e.what()<<'\n';return 1;}}
