// Real production-GLES regression and bounded lighting-work probe.
#define main retained_gpu132_main
#include "native_gpu132.cpp"
#undef main
#include <chrono>
#include <cstdlib>
#include <fstream>

static void save163(const std::string& name,const Bytes& data){
 if(const char* path=std::getenv("LIGHTING163_CAPTURES")){
  std::ofstream out(std::string(path)+"/"+name+".rgba",std::ios::binary);
  out.write(reinterpret_cast<const char*>(data.data()),data.size());need(bool(out),"capture failed");
 }
}
#ifndef LIGHTING163_BASELINE
static void test163(){
 Fixture tile(64,false),actor(64,false,true),detailActor(61,true,true);
 tile.pose.left=tile.pose.top=actor.pose.left=actor.pose.top=0;
 for(auto& p:tile.pixels)p={48,66,82,255,0};
 for(size_t i=0;i<actor.material.size();++i){auto& m=actor.material[i];m={{48,66,82},128,128,{0,0,0},255,0,{2,3,4},255};actor.pixels[i].a=255;actor.pixels[i].team=0;}
 hd::DrawOptions terrain;terrain.flat_terrain_lighting=terrain.opaque_terrain=true;
 auto draw=[&](bool enabled,int move,int width=192,int height=128,int count=8,bool material=false,bool hdEnabled=true){
  gpu::set_lighting_test163(enabled);gpu::set_optimization_test(false,.5f);
  Frame f(true,hdEnabled,width,height,height);
  hd::LightingFrame lights;lights.reset(width*2,height*2);
  for(int i=0;i<count;++i)lights.add({float(32+i*37+move),float(47+(i%3)*53),140,.13f+float(i%3)*.13f,.31f,.22f,.45f});
  hd::LightingScope scope(&lights);
  if(hdEnabled)for(int y=0;y<height;y+=32)for(int x=0;x<width;x+=32)f.draw(material?actor.pose:tile.pose,x,y,terrain);
  return f.output();
 };
 hd::LightingFrame workLights;workLights.reset(384,256);for(int i=0;i<8;++i)workLights.add({float(32+i*37),float(47+(i%3)*53),140,.13f+float(i%3)*.13f,.31f,.22f,.45f});
 uint64_t originalLightVisits=0;for(int y=0;y<256;++y)for(int x=0;x<384;++x)originalLightVisits+=workLights.gpu_cells()[size_t(y/64)*workLights.gpu_columns()+x/64].count;
 const auto baseline=draw(false,0);const auto offStats=gpu::statistics();
 const auto optimized=draw(true,0);const auto onStats=gpu::statistics();
 need(optimized.size()==baseline.size(),"lighting test preserves target resolution");
 const bool expectUnsupported=std::getenv("LIGHTING163_UNSUPPORTED")!=nullptr;
 need(onStats.lighting_fallback==expectUnsupported,"unexpected light field fallback state");
 need(expectUnsupported?onStats.light_field_passes==offStats.light_field_passes:onStats.light_field_passes>offStats.light_field_passes,"field execution differs from support state");
 need(onStats.world_density==2,"lighting test cannot lower world density");
 need(optimized!=draw(true,47),"moving lights update in next frame");
 need(baseline==draw(false,0),"disabling test restores exact original pixels");
 need(draw(false,0,192,128,0)==draw(true,0,192,128,0),"empty light field preserves terrain");
 need(draw(false,0,192,128,0,true)==draw(true,0,192,128,0,true),"solar materials preserve full-resolution detail");
 auto solarDetail=[&](bool on){gpu::set_lighting_test163(on);Frame f(true,true,96,80,71);hd::LightingFrame empty;empty.reset(192,160);hd::LightingScope scope(&empty);f.draw(detailActor.pose,13,11);f.draw(detailActor.pose,67,41,{},true);return f.output();};
 need(solarDetail(false)==solarDetail(true),"high-frequency normal/specular/team detail is unchanged without point lights");
 auto foreground=[&](bool on){gpu::set_lighting_test163(on);Frame f(true,true,96,80,71);hd::LightingFrame light;light.reset(192,160);light.add({64,42,115,.3f,1.f,.7f,1.1f});hd::LightingScope scope(&light);for(int y=0;y<71;y+=32)for(int x=0;x<96;x+=32)f.draw(tile.pose,x,y,terrain);for(int y=50;y<70;++y)f.write(5,y,85,177);return f.output();};
 const auto foregroundOff=foreground(false),foregroundOn=foreground(true);for(int y=100;y<140;++y)for(int x=10;x<180;++x)for(int c=0;c<4;++c)need(foregroundOff[(size_t(y)*192+x)*4+c]==foregroundOn[(size_t(y)*192+x)*4+c],"opaque HUD/text pixel changed");
 need(draw(false,0,192,128,8,true,false)==draw(true,0,192,128,8,true,false),"Classic is unaffected");
 const auto flatCpu=[&](){Frame f(false,true,192,128,128);hd::LightingFrame lights;lights.reset(384,256);for(int i=0;i<8;++i)lights.add({float(32+i*37),float(47+(i%3)*53),140,.13f+float(i%3)*.13f,.31f,.22f,.45f});hd::LightingScope scope(&lights);for(int y=0;y<128;y+=32)for(int x=0;x<192;x+=32)f.draw(tile.pose,x,y,terrain);return f.output();}();
 // The field deliberately approximates dynamic illumination, but a uniform
 // diffuse surface must stay close to the independent retained CPU equation.
 compare("field-flat-light-quality",flatCpu,optimized,12);
 save163("light-original",baseline);save163("light-field",optimized);
 save163("light-material",draw(true,0,192,128,8,true));
 // Alternating dimensions catch stale texture bounds and clamp-edge sampling.
 for(int w:{53,127,383,67}){auto off=draw(false,11,w,73),on=draw(true,11,w,73);need(off.size()==on.size(),"resize maintains dimensions");}
 const auto prior=draw(true,0);gpu::trim_hd_resources();need(prior==draw(true,0),"trim rebuilds field without stale state");
 auto densityRender=[&](float zoom){gpu::set_lighting_test163(true);gpu::set_optimization_test(true,zoom);Frame f(true,true,96,80,71);hd::LightingFrame light;light.reset(192,160);light.add({64,42,115,.3f,1.f,.7f,1.1f});hd::LightingScope scope(&light);for(int y=0;y<71;y+=32)for(int x=0;x<96;x+=32)f.draw(tile.pose,x,y,terrain);f.draw(detailActor.pose,12,14);f.draw(detailActor.pose,65,42,{},true);f.detail.finish_gpu();return gpu132_read_texture(gpu::world_texture(),gpu::world_width(),gpu::world_height());};
 const auto high=densityRender(1.f),low=densityRender(.5f);need(gpu::statistics().world_density==1,"existing adaptive test still selects1x");
 need(high.size()==low.size()*4,"combined tests preserve adaptive target bounds");Bytes sampled(low.size());for(int y=0;y<71;++y)for(int x=0;x<96;++x)for(int c=0;c<4;++c)sampled[(size_t(y)*96+x)*4+c]=high[(size_t(y*2+1)*192+x*2+1)*4+c];compare("field-adaptive-samples",sampled,low,1);gpu::set_optimization_test(false,1.f);

 // Informational quality bounds for surfaces at three authored heights.
 for(bool opposed:{false,true})for(int depth:{0,128,255})for(bool flip:{false,true}){
  Fixture quality(61,true,true);quality.pose.left=quality.pose.top=0;for(auto& m:quality.material)m.depth=uint8_t(depth);
  auto materialFrame=[&](bool enabled){gpu::set_lighting_test163(enabled);Frame f(true,true,96,80,71);hd::LightingFrame light;light.reset(192,160);if(opposed){light.add({16,70,180,1.f,.1f,.1f,1.2f});light.add({176,70,180,.1f,.1f,1.f,1.2f});}else{light.add({64,42,115,.3f,1.f,.7f,1.1f});light.add({148,145,100,1.f,.2f,.8f,.8f});}hd::LightingScope scope(&light);f.draw(quality.pose,flip?65:16,9,{},flip);return f.output();};
  const auto original=materialFrame(false),field=materialFrame(true);unsigned maximum=0;uint64_t sum=0,channels=0;
  const int left=flip?130-61:32,top=18;
  for(int y=0;y<61;++y)for(int x=0;x<61;++x){const int sx=flip?60-x:x;if(!quality.material[size_t(y)*61+sx].alpha)continue;for(int c=0;c<3;++c){const size_t at=(size_t(top+y)*192+left+x)*4+c;const unsigned delta=unsigned(std::abs(int(original[at])-int(field[at])));maximum=std::max(maximum,delta);sum+=delta;++channels;}}
  std::cout<<"QUALITY {\"materialHeight\":"<<double(depth)*150/255<<",\"opposedLights\":"<<(opposed?"true":"false")<<",\"flipped\":"<<(flip?"true":"false")<<",\"maxChannelDelta\":"<<maximum<<",\"meanMaterialChannelDelta\":"<<double(sum)/channels<<",\"channels\":"<<channels<<"}\n";
 }
 // Timing is diagnostic only: llvmpipe is not a phone GPU and no speedup is asserted.
 for(bool enabled:{false,true}){std::vector<double> elapsed;for(int sample=-2;sample<5;++sample){auto start=std::chrono::steady_clock::now();auto image=draw(enabled,5,384,256,8,true);need(!image.empty(),"benchmark output empty");auto end=std::chrono::steady_clock::now();if(sample>=0)elapsed.push_back(std::chrono::duration<double,std::milli>(end-start).count());}std::sort(elapsed.begin(),elapsed.end());std::cout<<"BENCH {\"lightingTest\":"<<(enabled?"true":"false")<<",\"hostSoftwareGlesMedianMs\":"<<elapsed[elapsed.size()/2]<<",\"samples\":5,\"logicalWidth\":384,\"logicalHeight\":256,\"lights\":8}\n";}
 auto denseFrame=[&](bool enabled,int layers){gpu::set_lighting_test163(enabled);Frame f(true,true,384,256,256);hd::LightingFrame light;light.reset(768,512);for(int i=0;i<8;++i)light.add({float(220+(i%4)*100),float(155+(i/4)*170),950,.2f+float(i%3)*.1f,.4f,.3f,.35f});hd::LightingScope scope(&light);for(int layer=0;layer<layers;++layer)for(int y=0;y<256;y+=32)for(int x=0;x<384;x+=32)f.draw(actor.pose,x,y,terrain);return f.output();};
 for(int layers:{1,3})for(bool enabled:{false,true}){std::vector<double> elapsed;for(int sample=-2;sample<5;++sample){auto start=std::chrono::steady_clock::now();auto image=denseFrame(enabled,layers);need(!image.empty(),"dense benchmark output empty");auto end=std::chrono::steady_clock::now();if(sample>=0)elapsed.push_back(std::chrono::duration<double,std::milli>(end-start).count());}std::sort(elapsed.begin(),elapsed.end());std::cout<<"BENCH {\"lightingTest\":"<<(enabled?"true":"false")<<",\"hostSoftwareGlesMedianMs\":"<<elapsed[elapsed.size()/2]<<",\"samples\":5,\"logicalWidth\":384,\"logicalHeight\":256,\"lights\":8,\"dense\":true,\"overdrawLayers\":"<<layers<<"}\n";}
 // Retain the field only while all light data and exact viewport bounds match.
 auto reusable=[&](bool enabled,int change,int width=192){gpu::set_lighting_test163(enabled);Frame f(true,true,width,128,128);hd::LightingFrame light;light.reset(width*2,256);if(change!=6){hd::PointLight p{96.f+(change==1?9.f:0.f),83.f,change==3?125.f:140.f,change==2?.8f:.4f,.3f,.2f,change==4?.8f:.6f};light.add(p);if(change==5)light.add({240,95,180,.2f,.1f,.7f,.4f});}hd::LightingScope scope(&light);for(int y=0;y<128;y+=32)for(int x=0;x<width;x+=32)f.draw(tile.pose,x,y,terrain);return f.output();};
 reusable(false,0);need(gpu::statistics().light_field_bytes==0,"OFF frees optionalfield targets");
 auto reuseBefore=gpu::statistics();const auto firstReuse=reusable(true,0);auto reuseAfter=gpu::statistics();need(reuseAfter.light_field_passes-reuseBefore.light_field_passes==(expectUnsupported?0u:1u),"first field isbuilt once");
 reuseBefore=reuseAfter;need(firstReuse==reusable(true,0),"same lighting frame retainsexactpixels");reuseAfter=gpu::statistics();need(reuseAfter.light_field_passes==reuseBefore.light_field_passes,"unchangedlighting avoidsanotherpass");need(expectUnsupported||reuseAfter.light_field_reused_frames==reuseBefore.light_field_reused_frames+1,"fieldreuse countedonceperframe");
 for(int change:{1,2,3,4,5,0}){reuseBefore=gpu::statistics();reusable(true,change);reuseAfter=gpu::statistics();need(reuseAfter.light_field_passes-reuseBefore.light_field_passes==(expectUnsupported?0u:1u),"changing position/color/radius/intensity/cells invalidatesfield");}
 const auto zeroField=reusable(true,6),zeroOriginal=reusable(false,6);need(zeroField==zeroOriginal,"zerolights cannotreusevisibleglow");need(firstReuse==reusable(true,0),"returninglightstate correctafterOFF");
 reusable(true,0,193);reuseBefore=gpu::statistics();reusable(true,0,194);reuseAfter=gpu::statistics();need(reuseAfter.light_field_bytes==reuseBefore.light_field_bytes,"fixturebounds change inside sameallocatedgrid");need(reuseAfter.light_field_passes-reuseBefore.light_field_passes==(expectUnsupported?0u:1u),"exactviewportbounds invalidatewithsameceilgrid");
 std::cout<<"CACHE {\"unchangedFrameReuseVerified\":true,\"lightStateInvalidationCases\":6,\"sameGridResizeVerified\":true,\"offReleasesTargets\":true}\n";
 std::cout<<"WORK {\"baseWorldFragments\":"<<192*128*4<<",\"baseLightEvaluations\":"<<originalLightVisits
  <<",\"fieldPasses\":"<<onStats.light_field_passes-offStats.light_field_passes<<",\"fieldSamples\":"<<onStats.light_field_samples-offStats.light_field_samples
  <<",\"fieldLightEvaluations\":"<<onStats.light_field_light_evaluations-offStats.light_field_light_evaluations<<",\"fieldBytes\":"<<onStats.light_field_bytes<<",\"worldDensity\":"<<onStats.world_density<<"}\n";
}
#endif
int main(){try{
 std::cout.setf(std::ios::unitbuf);palette.prepare(wpe.data());
 auto egl=std::make_unique<Gpu132Egl>();std::cout<<"DRIVER "<<egl->renderer()<<'\n';
 basic();
#ifndef LIGHTING163_BASELINE
 test163();
 gpu::release();egl.reset();egl=std::make_unique<Gpu132Egl>();gpu::set_lighting_test163(true);run("new-context-light-test",[](Frame& f){f.write(0,0,20,42);},0,false);
 gpu::abandon();egl.reset();egl=std::make_unique<Gpu132Egl>();gpu::set_lighting_test163(true);run("lost-context-light-test",[](Frame& f){f.write(0,0,20,43);},0,false);
#endif
 gpu::release();std::cout<<"RESULT {\"passed\":"<<(failures?"false":"true")<<",\"checks\":"<<checks<<",\"cases\":"<<cases<<",\"realGLES\":true,\"physicalAndroidTested\":false}\n";
 return failures?1:0;
 }catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
