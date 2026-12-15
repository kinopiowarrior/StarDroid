#include "../native/remastered/compositor.h"
#include <filesystem>
#include <fstream>
#include <iostream>
#include <set>
namespace hd=stardroid::remastered::live;
namespace fs=std::filesystem;
static unsigned checks=0;
static void check(bool ok,const char*why){++checks;if(!ok)throw std::runtime_error(why);}
int main(int argc,char**argv){try{
 check(argc==2||argc==3,"Usage: full126 IMPORT_GENERATION [LEGACY29]");
 auto pack=hd::read_pack(argv[1]);
 check(pack->count==999&&pack->direct_count==868,"Complete install lacks expected image coverage");
 check(pack->bytes==0&&pack->loads==0,"Startup eagerly decoded atlases");
 size_t totalbytes=0,frames=0,aliases=0,pixels=0,largestFrame=0;
 for(unsigned i=0;i<hd::body_count;++i){
  const auto&anim=pack->animations[size_t(pack->source[i])];
  if(unsigned(pack->source[i])!=i){
   ++aliases;check(pack->get(i)==pack->get(unsigned(pack->source[i])),"Alias duplicated memory");continue;
  }
  const auto original=anim->decode_sprite(); // Independent whole-atlas iteration reference.
  const auto&diffuse=original.diffuse();const auto*mask=original.teamcolor();
  totalbytes+=hd::sprite_bytes(*anim);frames+=anim->frames().size();
  for(size_t frame=0;frame<anim->frames().size();++frame){
   auto art=pack->get(i,frame);check(bool(art),"Available frame failed to decode");
   check(art->poses.size()==1,"Frame cache decoded unrelated poses");
   check(art==pack->get(i,frame),"Repeated draw decoded twice");
   const auto crop=anim->frame_bounds(frame);const auto&pose=art->poses[0];
   largestFrame=std::max(largestFrame,art->bytes);
   check(art->atlas.size()==size_t(crop.width)*crop.height,"Frame crop has wrong size");
   if(crop.width&&crop.height){
    check(pose.first==art->atlas.data()&&pose.stride==int(crop.width),"Frame stride is not compact");
    for(unsigned y=0;y<crop.height;++y)for(unsigned x=0;x<crop.width;++x){
     const auto&t=art->atlas[size_t(y)*crop.width+x];const size_t src=(size_t(crop.tex_y+y)*diffuse.width+crop.tex_x+x)*4;
     const uint8_t team=mask?mask->rgba[(size_t(crop.tex_y+y)*mask->width+crop.tex_x+x)*4]:0;
     if(t.r!=diffuse.rgba[src]||t.g!=diffuse.rgba[src+1]||t.b!=diffuse.rgba[src+2]||t.a!=diffuse.rgba[src+3]||t.team!=team)
      throw std::runtime_error("Block crop differs from full atlas at image "+std::to_string(i)+" frame "+std::to_string(frame));
     ++pixels;
    }
   }else check(pose.empty(),"Empty source frame gained pixels");
   check(pack->bytes<=hd::max_pack_bytes&&pack->cache.size()<=hd::Pack::max_cached_frames,"Cache exceeds bound");
  }
 }
 check(aliases==131,"Unexpected alias coverage");
 check(pack->evictions>0&&totalbytes>hd::max_pack_bytes,"LRU never exercised");
 auto pinned=pack->get(0);check(bool(pinned),"Could not pin sprite");auto first=pinned->atlas[0];
 for(unsigned id:{549u,318u,50u,51u,215u,210u,915u,334u}) check(bool(pack->get(id)),"Large atlas frame failed");
 check(pinned->atlas[0].a==first.a&&pack->get(0)==pinned,"Borrowed frame was invalidated");
 check(pack->peak_bytes<=hd::max_pack_bytes,"Peak cache exceeds budget");
 // Exercise real atlas texels through all display effects at an edge crop.
 hd::Palette palette;std::array<uint8_t,1024>wpe{};for(int i=0;i<256;++i)wpe[i*4]=wpe[i*4+1]=wpe[i*4+2]=uint8_t(i);palette.prepare(wpe.data());
 constexpr int w=128,h=128;std::vector<uint8_t>canvas(w*h,100),classic(w*h*4,100),output(w*h*16);
 hd::DetailPlane plane;uint8_t white[3]={255,255,255};auto art=pack->get(122);
 for(auto effect:{hd::SpriteEffect::Normal,hd::SpriteEffect::Additive,hd::SpriteEffect::Blue,hd::SpriteEffect::Cloak,hd::SpriteEffect::Warp,hd::SpriteEffect::Solid}){
  check(plane.begin(true,canvas.data(),w,w,h),"Cannot start detail pass");hd::DrawOptions opts;opts.effect=effect;opts.phase=31;opts.opacity=173;
  check(plane.draw(art->poses[0],9,20,false,white,palette,wpe.data(),canvas.data(),false,opts),"Effect draw failed");
  plane.present(output.data(),w*8,classic.data(),w*4,w,h);
 }
 if(argc==3){
  auto old=hd::read_pack(argv[2]);check(old->count==29&&old->direct_count==29,"Legacy29 import rejected");
  for(unsigned id:{0u,1u,2u,3u,4u,5u,6u,7u,13u,24u,36u,45u,63u,81u,100u,122u,145u,177u,202u,228u,325u,348u,527u,545u,723u,747u,758u,862u,893u}){
   auto legacy=old->get(id);auto full=pack->get(id);check(legacy&&full&&legacy->atlas.size()==full->atlas.size(),"Legacy frame missing");
   check(std::memcmp(legacy->atlas.data(),full->atlas.data(),full->atlas.size()*sizeof(hd::Texel))==0,"Legacy graphics changed");
  }
  check(!old->get(50),"Partial pack invented absent art");
 }
 check(hd::configure(argv[1],true)==999,"Activation failed");auto active=std::atomic_load(&hd::active_pack);
 check(hd::configure("/path-that-does-not-exist",true)==-1&&std::atomic_load(&hd::active_pack)==active,"Failure dropped working pack");
 std::cout<<"RESULT {\"passed\":true,\"checks\":"<<checks<<",\"images\":"<<pack->count<<",\"direct\":"<<pack->direct_count<<",\"aliases\":"<<aliases<<",\"frames\":"<<frames<<",\"allDecodedBytes\":"<<totalbytes<<",\"framePixelsCompared\":"<<pixels<<",\"largestCachedFrameBytes\":"<<largestFrame<<",\"cachePeakBytes\":"<<pack->peak_bytes<<",\"cacheBudgetBytes\":"<<hd::max_pack_bytes<<",\"legacy29\":"<<(argc==3?"true":"false")<<",\"evictions\":"<<pack->evictions<<"}\n";
 }catch(const std::exception&e){std::cerr<<e.what()<<'\n';return 1;}}
