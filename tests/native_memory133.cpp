// One fixture builds against delivered 1.7.0 and current 1.7.1. Real GLES
// wrappers measure texture storage; no renderer or asset decoder is stubbed.
#include "gpu_memory_tracking133.h"
#include "native/gpu_renderer.h"
#include "native/remastered/terrain.h"
#include <filesystem>
#include <iostream>
#include <thread>
#include <atomic>
namespace hd=stardroid::remastered::live;
namespace gpu=stardroid::gpu;
using Bytes=std::vector<uint8_t>;
static unsigned checks=0;
static void need(bool b,const char* s){++checks;if(!b)throw std::runtime_error(s);}
static constexpr int W133=256,H133=160,V133=128;
static std::array<uint8_t,1024> colors133;
static hd::Palette palette133;
static hd::Terrain terrain133;
static const uint8_t tint133[3]={29,137,239};
static std::string directory133;
static std::shared_ptr<const hd::Pack> pack133;
static uint64_t mapped_bytes133(){uint64_t n=0;for(size_t i=0;i<hd::body_count;++i)if(pack133->animations[i])n+=std::filesystem::file_size(std::filesystem::path(directory133)/hd::bodies[i].filename);return n;}
static uint64_t mapped_count133(){uint64_t n=0;for(const auto&a:pack133->animations)n+=bool(a);return n;}
static Bytes frame133(bool hdMode){
 Bytes indexed(size_t(W133)*H133,37);hd::DetailPlane detail;
 hd::SceneScope scope(&gpu::scene());need(detail.begin(hdMode,indexed.data(),W133,W133,H133,V133,colors133.data()),"GPU frame begin failed");
 if(hdMode){terrain133.select(directory133,4);terrain133.begin_frame(11,100,120);hd::LightingFrame lights;lights.reset(W133*2,H133*2);lights.add({180,125,130,.4f,.8f,1.f,.9f});hd::LightingScope lightScope(&lights);
  for(int y=0;y<V133;y+=32)for(int x=0;x<W133;x+=32)need(terrain133.draw(17+size_t(x/32+y/32)%8,false,x,y,32,32,detail,palette133,colors133.data(),indexed.data(),W133,W133,H133),"Actual terrain draw failed");
  unsigned at=0;for(unsigned id:{0u,13u,36u,63u,122u,145u,228u,325u,348u,508u,527u,758u}){auto art=pack133->get(id,0);need(art&&!art->poses.empty()&&!art->poses[0].empty(),"Actual sprite missing");need(detail.draw(art->poses[0],35+(at%4)*58,28+(at/4)*38,false,tint133,palette133,colors133.data(),indexed.data()),"Actual GPU sprite draw failed");++at;}
 }else terrain133.release();
 detail.finish_gpu();need(gpu::valid(),"GPU frame invalid");auto output=gpu132_read_texture(gpu::world_texture(),gpu::world_width(),gpu::world_height());need(glGetError()==GL_NO_ERROR,"GL error after frame");return output;
}
static void state133(const char* name){const auto s=gpu::statistics();
 std::cout<<"STATE {\"name\":\""<<name<<"\",\"decodedBytes\":"<<pack133->bytes<<",\"decodedEntries\":"<<pack133->cache.size()<<",\"mappedBytes\":"<<mapped_bytes133()<<",\"mappedCount\":"<<mapped_count133()<<",\"terrainTileBytes\":"<<terrain133.resident_bytes()<<",\"gpuReportedBytes\":"<<s.texture_bytes<<",\"glTextureBytes\":"<<memory_probe133::live_bytes<<",\"glTextureObjects\":"<<memory_probe133::textures.size();
#ifndef MEMORY133_BASELINE
 const auto t=terrain133.memory_stats133();std::cout<<",\"terrainDecodedBytes\":"<<t.decoded_bytes<<",\"terrainMetadataBytes\":"<<t.metadata_bytes<<",\"gpuHdAssetBytes\":"<<s.hd_asset_bytes<<",\"gpuHdStagingBytes\":"<<s.hd_staging_bytes<<",\"gpuHdResourceBytes\":"<<s.hd_resource_bytes<<",\"gpuWorldBytes\":"<<s.world_target_bytes<<",\"gpuWorldDensity\":"<<s.world_density<<",\"configuredGpuLimit\":"<<s.configured_hd_asset_limit;
#endif
 std::cout<<"}\n";
}
#ifndef MEMORY133_BASELINE
static void empty_hd133(){auto p=pack133->memory_stats133();auto t=terrain133.memory_stats133();auto g=gpu::statistics();need(p.decoded_bytes==0&&p.decoded_entries==0&&p.mapped_bytes==0&&p.mapped_count==0,"Classic retained decoded or mapped sprite data");need(t.decoded_bytes==0&&t.metadata_bytes==0,"Classic retained terrain art or metadata");need(g.hd_asset_bytes==0&&g.hd_cached_poses==0&&g.hd_transient_bytes==0&&g.hd_staging_bytes==0&&g.hd_resource_bytes==0&&g.hd_asset_limit==0,"Classic retained HD GPU resources");need(g.world_density==1&&gpu::world_texture()!=0,"Classic framebuffer did not survive");}
static void budget133(){
 const size_t side=512;std::vector<hd::Texel> pixels(side*side,{81,149,213,255,0});std::vector<hd::MaterialTexel> material(side*side);hd::Pose pose{0,0,int(side),int(side),int(side),pixels.data(),material.data()};Bytes indexed(W133*H133,17);const uint8_t white[3]={255,255,255};
 hd::set_memory_profile133(hd::EXPANDED133);gpu::trim_hd_resources();need(gpu::scene().begin(indexed.data(),W133,W133,H133,V133,colors133.data(),true),"Expanded GPU begin failed");
 for(unsigned i=0;i<24;++i){pose.gpu_identity=hd::next_gpu_identity();need(gpu::scene().draw(pose,0,0,false,white,false,{},nullptr),"Expanded cache draw failed");}
 gpu::scene().flush();auto high=gpu::statistics();need(high.hd_asset_bytes>96u*1024u*1024u&&high.hd_asset_bytes<=256u*1024u*1024u,"Expanded GPU budget did not retain more than old 96 MiB limit");
 hd::set_memory_profile133(hd::BASE133);gpu::trim_hd_resources();need(gpu::scene().begin(indexed.data(),W133,W133,H133,V133,colors133.data(),true),"Base GPU begin failed");for(unsigned i=0;i<24;++i){pose.gpu_identity=hd::next_gpu_identity();need(gpu::scene().draw(pose,0,0,false,white,false,{},nullptr),"Base cache draw failed");}gpu::scene().flush();auto base=gpu::statistics();need(base.hd_asset_bytes<=96u*1024u*1024u,"Base budget retained expanded cache limit");
 std::cout<<"BUDGET {\"expandedRetainedBytes\":"<<high.hd_asset_bytes<<",\"baseRetainedBytes\":"<<base.hd_asset_bytes<<",\"expandedLimit\":"<<high.configured_hd_asset_limit<<",\"baseLimit\":"<<base.configured_hd_asset_limit<<"}\n";
}
#endif
int main(int argc,char**argv){try{
 std::cout.setf(std::ios::unitbuf);need(argc==2,"Usage: memory133 PACK");directory133=argv[1];Gpu132Egl egl;
 for(unsigned i=0;i<256;++i){colors133[i*4]=uint8_t((i>>5)*255/7);colors133[i*4+1]=uint8_t(((i>>2)&7)*255/7);colors133[i*4+2]=uint8_t((i&3)*255/3);colors133[i*4+3]=255;}palette133.prepare(colors133.data());
#ifndef MEMORY133_BASELINE
 hd::set_memory_profile133(hd::BASE133);
#endif
 need(hd::select_mode(directory133,true)==999,"Actual HD catalog not available");pack133=std::atomic_load(&hd::active_pack);auto original=frame133(true);state133("hd-warm");
 need(hd::select_mode(directory133,false)==999,"Classic selection failed");auto classic=frame133(false);state133("classic-after-hd");
#ifndef MEMORY133_BASELINE
 empty_hd133();const auto classicBytes=memory_probe133::live_bytes;const auto classicObjects=memory_probe133::textures.size();
 for(unsigned round=0;round<8;++round){hd::set_memory_profile133(round&1?hd::BASE133:hd::EXPANDED133);need(hd::select_mode(directory133,true)==999,"HD restore failed");need(frame133(true)==original,"HD pixels changed after cache purge/profile change");auto lease=pack133->get(122,0);need(lease&&!lease->poses.empty(),"Pinned lease missing");const auto oldIdentity=lease->poses[0].gpu_identity;const auto oldFirst=lease->atlas.at(0);need(hd::select_mode(directory133,false)==999,"Classic switch failed");need(frame133(false)==classic,"Classic pixels changed after switch");empty_hd133();need(lease->atlas.at(0).r==oldFirst.r&&lease->poses[0].gpu_identity==oldIdentity,"Purge invalidated borrowed Sprite");auto stale=pack133->get(122,0);need(bool(stale),"Stale Pack lease could not finish draw");need(pack133->memory_stats133().decoded_entries==0&&pack133->memory_stats133().mapped_count==0,"Stale Pack access repopulated Classic caches");need(memory_probe133::live_bytes==classicBytes&&memory_probe133::textures.size()==classicObjects,"Repeated switch leaked GL texture storage");}
 state133("classic-after-eight-switches");hd::set_memory_profile133(hd::EXPANDED133);need(hd::select_mode(directory133,true)==999,"HD selection failed");need(frame133(true)==original,"HD reload after repeated switching changed pixels");hd::trim_memory133();terrain133.release();gpu::trim_hd_resources();auto p=pack133->memory_stats133();auto g=gpu::statistics();need(p.decoded_bytes==0&&p.mapped_count==0&&g.hd_asset_bytes==0&&g.hd_staging_bytes==0&&g.hd_resource_bytes==0,"Pressure trim retained HD resources");need(std::atomic_load(&hd::active_pack)==pack133&&hd::memory_profile133()==hd::EXPANDED133,"Pressure trim changed selected graphics/profile");need(frame133(true)==original,"Pressure trim changed reloaded HD pixels");state133("hd-reloaded-after-pressure");
 std::atomic<bool> stop{false},okay{true};std::atomic<unsigned> reads{0};std::thread reader([&]{while(!stop.load()){auto sprite=pack133->get(122,0);if(!sprite||sprite->poses.empty()||sprite->atlas.empty())okay=false;++reads;}});while(reads.load()<20)std::this_thread::yield();for(int i=0;i<12;++i){hd::select_mode(directory133,false);hd::select_mode(directory133,true);}stop=true;reader.join();need(okay&&reads>=20,"Concurrent stale Sprite lease failed");budget133();hd::select_mode(directory133,false);frame133(false);empty_hd133();
#endif
 hd::select_mode("",false);pack133.reset();terrain133.release();gpu::release();need(memory_probe133::live_bytes==0&&memory_probe133::textures.empty(),"Full release leaked texture storage");std::cout<<"RESULT {\"passed\":true,\"checks\":"<<checks<<",\"textureObjectsCreated\":"<<memory_probe133::created<<",\"textureObjectsDeleted\":"<<memory_probe133::deleted<<",\"liveTextureBytesAfterRelease\":"<<memory_probe133::live_bytes<<",\"realGLES\":true,\"hardwarePerformanceEvidence\":false}\n";
 }catch(const std::exception&e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
