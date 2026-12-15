#ifndef RENDER_BASELINE162
// Deliberately compare adaptive-resolution pixels to the corresponding HD
// sample only when the operation is sample-local. Cloak reads neighboring
// samples; black fog quantizes the available samples, so those quality changes
// instead have bounded, analytic tests below.
static Bytes output162(Frame& f){
 f.detail.finish_gpu();need(gpu::valid(),"adaptive valid");
 auto out=gpu132_read_texture(gpu::world_texture(),gpu::world_width(),gpu::world_height());
 need(out.size()==size_t(gpu::world_width())*gpu::world_height()*4,"adaptive extent");return out;
}
static Bytes downsample162(const Bytes& p,int w,int h){Bytes out(size_t(w)*h*4);
 for(int y=0;y<h;++y)for(int x=0;x<w;++x)for(int c=0;c<4;++c)out[(size_t(y)*w+x)*4+c]=p[(size_t(y*2+1)*w*2+x*2+1)*4+c];return out;}
static void starBatch162(){
 Fixture source(32,true);source.pose.left=source.pose.top=0;
 for(auto& p:source.pixels)p.team=0;
 const std::vector<hd::StarQuad162> qs={{-3,-5,0,0,17,19,1},{11,9,7,4,20,23,2},{27,11,1,2,17,21,3},{75,37,0,0,31,31,4},{94,1,5,0,27,13,5},{30,31,6,7,25,25,6}};
 const uint8_t white[3]={255,255,255};
 for(float zoom:{1.f,.5f}){
  gpu::set_optimization_test(true,zoom);Frame normal(true,true,53,47,41);
  for(const auto& q:qs){hd::Pose crop{q.left,q.top,q.width,q.height,32,source.pixels.data()+size_t(q.ty)*32+q.tx,nullptr,0};need(normal.detail.draw(crop,0,0,false,white,palette,wpe.data(),normal.indexed.data()),"crop draw");}
  const auto expected=output162(normal);
  Frame batched(true,true,53,47,41);need(gpu::scene().draw_stars162(source.pose,qs),"batch accepted");
  compare("star-batch-overlap-clip-density"+std::to_string(gpu::statistics().world_density),expected,output162(batched),0);
  auto bad=qs;bad.back().tx=99999;Frame untouched(true,true,53,47,41);
  need(!gpu::scene().draw_stars162(source.pose,bad),"invalid batch atomic reject");auto unchanged=output162(untouched);
  Frame blank(true,true,53,47,41);need(unchanged==output162(blank),"invalid batch consumed pixels");
  hd::Pose huge=source.pose;huge.width=huge.height=huge.stride=65536;need(!gpu::scene().draw_stars162(huge,qs),"oversizedatlas fallsback before access");
 }
}
template<class Render>static void adaptive162(hd::Terrain& terrain,Fixture& actor,Render render){
 starBatch162();
 Fixture alpha(39,true),material(43,true,true),opaque(64,false);opaque.pose.left=opaque.pose.top=0;
 hd::DrawOptions ground;ground.opaque_terrain=true;ground.flat_terrain_lighting=true;
 hd::LightingFrame lights;lights.reset(192,160);lights.add({64,42,115,.3f,1.f,.7f,1.1f});
 for(int effect=0;effect<7;++effect){
  auto action=[&](Frame& f){hd::LightingScope scope(effect==6?&lights:nullptr);f.draw(opaque.pose,1,2,ground);
    hd::DrawOptions option;option.effect=hd::SpriteEffect(effect==6?0:effect);option.opacity=191;option.phase=23;
    f.draw(effect==6?material.pose:alpha.pose,19,17,option);f.draw(alpha.pose,23,19,option,true);};
  gpu::set_optimization_test(true,1.f);Frame high(true,true);action(high);const auto reference=downsample162(output162(high),high.w,high.shown);
  gpu::set_optimization_test(true,.5f);Frame low(true,true);action(low);const auto result=output162(low);
  need(gpu::statistics().world_density==1&&gpu::world_width()==low.w,"adaptive target halves both axes");
  if(effect!=3)compare("adaptive-nearest-effect"+std::to_string(effect),reference,result,effect==6?3:0);
  else {Frame again(true,true);action(again);need(result==output162(again),"adaptive cloak stable");}
 }
 // Fog0 uses the available1x sample for nearest-palette quantization; with a
 // uniform opaque source the original2x average and1x sample are identical.
 Fixture uniform(64,false);uniform.pose.left=uniform.pose.top=0;
 for(auto& p:uniform.pixels)p={71,133,219,255,0};
 std::array<uint8_t,8192> dark{};for(unsigned l=0;l<32;++l)for(unsigned i=0;i<256;++i)dark[l*256+i]=palette.index((wpe[i*4]*l+15)/31,(wpe[i*4+1]*l+15)/31,(wpe[i*4+2]*l+15)/31);
 for(unsigned level:{0u,1u,15u,31u}){
  gpu::set_optimization_test(true,.5f);Frame low(true,true,32,32,32);low.draw(uniform.pose,0,0);
  low.detail.begin_fog();for(int y=0;y<32;++y)for(int x=0;x<32;++x){low.detail.fog(x,y,level);auto& v=low.indexed[size_t(y)*low.pitch+x];v=dark[level*256+v];}low.detail.end_fog(dark.data());
  auto pixels=output162(low);for(size_t i=0;i<pixels.size();i+=4){need(pixels[i+3]==255,"opaque fog result");
    if(level==0)need(pixels[i]==0&&pixels[i+1]==0&&pixels[i+2]==0,"black fog remains black");
    else for(unsigned c=0;c<3;++c){const unsigned rgb[]={71,133,219};need(pixels[i+c]==(rgb[c]*level+15)/31,"adaptive fog shade exact");}}
 }
 // Rare Classic destination readers: synchronize the actual1x coverage, then
 // retire a foreground write and ensure it wins over the HD source.
 gpu::set_optimization_test(true,.5f);Frame sync(true,true,32,32,32);sync.draw(uniform.pose,0,0);
 need(gpu::scene().sync_indexed(0,0,32,32,palette),"adaptive sync succeeds");
 for(int y=0;y<32;++y)for(int x=0;x<32;++x)need(sync.indexed[size_t(y)*sync.pitch+x]==palette.index(71,133,219),"adaptive sync palette");
 sync.write(3,4,17,99);auto pixels=output162(sync);for(int x=3;x<20;++x)for(int c=0;c<3;++c)need(pixels[(4*32+x)*4+c]==wpe[99*4+c],"adaptive foreground retirement");
 const auto lowBytes=gpu::statistics().world_target_bytes;
 gpu::set_optimization_test(true,.72f);Frame hysteresis(true,true,32,32,32);need(gpu::statistics().world_density==1,"density hysteresis holds");
 gpu::set_optimization_test(true,.75f);Frame high(true,true,32,32,32);need(gpu::statistics().world_density==2,"density restores");need(gpu::statistics().world_target_bytes>lowBytes*3,"lower target allocation");
 gpu::set_optimization_test(false,.5f);Frame off(true,true,32,32,32);need(gpu::statistics().world_density==2,"off restores originaldensity");
 gpu::set_optimization_test(true,.5f);Frame classic(true,false,32,32,32);need(gpu::statistics().world_density==1,"Classic target remains1x");auto plain=classic.output();
 Frame cpu(false,false,32,32,32);need(plain==cpu.output(),"Classic unchanged afterlowHD");
 gpu::set_optimization_test(true,.5f);Frame lowAgain(true,true,32,32,32);lowAgain.draw(uniform.pose,0,0);auto priorTrim=output162(lowAgain);need(!priorTrim.empty(),"Classic to adaptive HD");
 gpu::trim_hd_resources();need(!gpu::valid(),"HD trim invalidates adaptive frame");
 gpu::set_optimization_test(true,.5f);Frame afterTrim(true,true,32,32,32);afterTrim.draw(uniform.pose,0,0);need(output162(afterTrim)==priorTrim,"adaptive resource reconstruction");
 for(int zoom:{100,75,50})for(int mode:{0,2,3}){
  gpu::set_optimization_test(true,zoom/100.f);const int w=640*100/zoom,h=360*100/zoom,shown=hd::hud_visible_rows(h,true);
  gpu::Statistics before{},after{};uint64_t copyBefore=0,pixelsBefore=0;
  for(int sample=-1;sample<2;++sample){if(sample==0){before=gpu::statistics();copyBefore=copies160;pixelsBefore=copyPixels160;}
    Frame f(true,true,w,h,shown);render(f,mode,false,false);f.detail.finish_gpu();glFinish();}
  after=gpu::statistics();std::cout<<"ADAPTIVE {\"zoom\":"<<zoom<<",\"mode\":"<<mode<<",\"density\":"<<after.world_density<<",\"draws\":"<<(after.draws-before.draws)/2<<",\"copies\":"<<(copies160-copyBefore)/2<<",\"copiedPixels\":"<<(copyPixels160-pixelsBefore)/2<<",\"uploadBytes\":"<<(after.uploaded_bytes-before.uploaded_bytes)/2<<",\"targetBytes\":"<<after.world_target_bytes<<"}\n";
 }
 gpu::release();
}
#endif
