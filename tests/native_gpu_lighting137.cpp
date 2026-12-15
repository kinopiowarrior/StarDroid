// Inspect production shader uniforms and final pixels on real Mesa GLES.
#define main retained_gpu132_main
#include "native_gpu132.cpp"
#undef main
static bool lit137(){GLint program=0,value=0;glGetIntegerv(GL_CURRENT_PROGRAM,&program);GLint at=glGetUniformLocation(program,"lighting");need(at>=0,"lighting uniform missing");glGetUniformiv(program,at,&value);return value!=0;}
static uint64_t hash137(const Bytes& bytes){uint64_t v=1469598103934665603ull;for(auto b:bytes)v=(v^b)*1099511628211ull;return v;}
int main(int argc,char**argv){try{
 need(argc==2,"gpu_lighting137 PACK");Gpu132Egl egl;palette.prepare(wpe.data());auto pack=hd::read_pack(argv[1]);
 hd::TerrainFile file;file.open(std::string(argv[1])+"/hd2/tileset/jungle.dds.vr4",true);auto image=file.decode(17);std::vector<hd::Texel> pixels(4096);for(size_t i=0;i<pixels.size();++i)pixels[i]={image.rgba[i*4],image.rgba[i*4+1],image.rgba[i*4+2],255,0};hd::Pose tile{0,0,64,64,64,pixels.data(),nullptr,hd::next_gpu_identity()};
 auto marine=pack->get(0,0,true);need(marine&&!marine->poses.empty()&&marine->poses[0].material,"material test art missing");
 for(int zoom:{1,2})for(int count:{0,1,8}){
  const int w=1040*zoom,h=480*zoom,shown=hd::hud_visible_rows(h,true);Frame f(true,true,w,h,shown);hd::LightingFrame lights;lights.reset(w*2,h*2);
  for(int i=0;i<count;++i)lights.add({float(i?i*211+41:w*2+20),float(i*97+83),140,.5f,.7f,1.f,.9f});hd::LightingScope scope(&lights);
  hd::DrawOptions option;option.opaque_terrain=option.flat_terrain_lighting=true;unsigned terrain=0,lit=0;
  for(int y=0;y<shown;y+=32)for(int x=0;x<w;x+=32){f.draw(tile,x,y,option);++terrain;lit+=lit137();}
  f.draw(marine->poses[0],w/2,shown/2);need(lit137(),"sun/ambient material lighting was skipped");
  f.draw(marine->poses[0],w/2+32,shown/2+32,{},false,true);need(!lit137(),"shadow became lit");
  for(auto effect:{hd::SpriteEffect::Additive,hd::SpriteEffect::Cloak,hd::SpriteEffect::Warp}){hd::DrawOptions o;o.effect=effect;o.opacity=191;o.phase=23;f.draw(marine->poses[0],w/3,shown/3,o);}
  auto out=f.output();std::cout<<"CASE {\"zoom\":"<<zoom<<",\"lights\":"<<count<<",\"terrainDraws\":"<<terrain<<",\"litTerrainDraws\":"<<lit<<",\"rasterHash\":\""<<hash137(out)<<"\",\"pixels\":"<<out.size()/4<<"}\n";
 }
 gpu::release();std::cout<<"RESULT {\"passed\":true,\"checks\":"<<checks<<",\"cases\":6,\"realGLES\":true,\"hardwarePerformanceEvidence\":false}\n";
 }catch(const std::exception&e){std::cerr<<e.what()<<'\n';return 1;}}
