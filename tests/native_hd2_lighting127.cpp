#include "../native/remastered/compositor.h"
#include <chrono>
#include <fstream>
#include <iostream>
using namespace stardroid::remastered;
using namespace stardroid::remastered::live;
static size_t checks=0;
static void require(bool ok,const char* why){++checks;if(!ok)throw std::runtime_error(why);}
int main(int argc,char**argv){try{
 require(argc>=2,"Usage: lighting127 IMPORT_GENERATION [CAPTURE.ppm]");
 auto pack=read_pack(argv[1]);require(pack->count==999,"Missing complete installation");
 size_t active_images=0,keys=0,materials=0,normals=0,changed=0;
 for(const auto& image:pack->lights.images){size_t active=0;for(const auto& k:image)active+=k.intensity&&k.radius;keys+=active;active_images+=active!=0;}
 require(active_images==196 && keys==4193,"Light table census mismatch");
 for(const auto& anim:pack->animations)if(anim){materials+=anim->has_layer("bright");normals+=anim->has_layer("normal");}
 require(materials==217 && normals==216,"Material census mismatch");
 Texel transparent{5,7,9,0,0};MaterialTexel alternate{};alternate.alpha=123;
 Pose alpha_pose{0,0,1,1,1,&transparent,&alternate};unsigned seen_alpha=0;
 for_each_texel(alpha_pose,0,0,false,reinterpret_cast<const uint8_t*>("xxx"),2,2,[&](int,int,uint8_t,uint8_t,uint8_t,uint8_t alpha){seen_alpha=alpha;},true);
 require(seen_alpha==123,"Bright silhouette incorrectly uses diffuse alpha");
 LightingFrame frame;frame.reset(1024,768);const uint8_t white[3]={255,255,255};
 MaterialTexel flat{{120,90,60},128,128,{0,0,0},255,0,{0,0,0},255};
 uint8_t r=120,g=90,b=60;frame.shade(&flat,false,0,white,100,100,r,g,b);
 require(r>100 && r<120 && g>75 && b>50,"Directional light not applied");
 auto dark=flat;dark.ao=0;dark.emit[0]=51;dark.emit[1]=26;dark.emit[2]=13;
 r=g=b=255;frame.shade(&dark,false,255,white,100,100,r,g,b);
 require(r==51 && g==26 && b==13,"Emissive wrongly attenuated by AO");
 auto side=flat;side.nx=235;
 uint8_t front=100,mirror=100,j=0,k=0;frame.shade(&side,false,0,white,100,100,front,j,k);j=k=0;frame.shade(&side,true,0,white,100,100,mirror,j,k);
 require(front>mirror+30,"Mirrored normal did not reverse X");
 const uint8_t blue[3]={0,0,255};r=g=b=255;frame.shade(&flat,false,255,blue,100,100,r,g,b);
 require(r==0 && g==0 && b>0,"Bright albedo ignores team mask");
 frame.add({100,100,80,2,0,0,1});r=g=b=80;frame.shade(nullptr,false,0,white,100,100,r,g,b,true);
 require(r>180 && g==80 && b==80,"Point light does not illuminate terrain with its color");
 r=g=b=80;frame.shade(nullptr,false,0,white,181,100,r,g,b,true);require(r==80&&g==80&&b==80,"Point light leaked outside radius");
 r=g=b=80;frame.shade(nullptr,false,0,white,100,100,r,g,b,false);require(r==80&&g==80&&b==80,"Baked diffuse was lit twice");
 for(int i=0;i<1000;++i)frame.add({100,100,80,1,1,1,1});require(frame.count()==512,"Light count not bounded");
 bool rejected=false;try{LightTable::parse({1,0,0,0});}catch(const FormatError&){rejected=true;}require(rejected,"Truncated light table accepted");
 Palette palette;std::array<uint8_t,1024>wpe{};for(size_t i=0;i<1024;++i)wpe[i]=uint8_t(i);palette.prepare(wpe.data());const auto old=palette.nearest;palette.ready=false;palette.prepare(wpe.data());require(palette.ready&&palette.nearest==old,"Palette warm toggle changed lookup");
 // Exercise every material animation, including missing normal/spec defaults.
 frame.reset(1024,768);
 for(unsigned id=0;id<999;++id){if(pack->source[id]!=int(id) || !pack->animations[id]->has_layer("bright"))continue;
  const auto& anim=*pack->animations[id];size_t f=0;while(f<anim.frames().size()&&!anim.frame_bounds(f).width)++f;
  if(f==anim.frames().size())continue;auto sprite=pack->get(id,f);require(bool(sprite),"Material decode failed");
  require(sprite->material.size()==sprite->atlas.size(),"Material dimensions mismatch");
  for(size_t p=0;p<sprite->atlas.size();++p){const auto& t=sprite->atlas[p];if(!t.a)continue;r=t.r;g=t.g;b=t.b;
   frame.shade(&sprite->material[p],false,t.team,white,100,100,r,g,b);changed+=(r!=t.r||g!=t.g||b!=t.b);}
  require(sprite->bytes==sprite->atlas.size()*(sizeof(Texel)+sizeof(MaterialTexel))+sizeof(Pose),"Material cache budget omits pixels");
 }
 require(changed>100000,"Actual materials did not change rendering");require(pack->bytes<=max_pack_bytes,"Cache exceeds budget");
 // Compare copied placement against the original parsed geometry for every
 // frame, including aliases and sprites without authored canvas dimensions.
 struct Geometry133 {unsigned id;size_t index;FramePlacement rect;bool visible;};
 std::vector<Geometry133> geometry;
 for(unsigned id=0;id<body_count;++id){if(pack->source[id]<0)continue;
  const auto& anim=*pack->animations[size_t(pack->source[id])];const auto& body=bodies[id];
  for(size_t index=0;index<anim.frames().size();++index){const auto& f=anim.frames()[index];
   const bool visible=f.width&&f.height;FramePlacement rect;
   if(visible)rect=place_frame_hd2(f,anim.canvas_width_hd()?anim.canvas_width_hd():uint16_t(body.grp_width*4),
       anim.canvas_height_hd()?anim.canvas_height_hd():uint16_t(body.grp_height*4),0,0,false);
   geometry.push_back({id,index,rect,visible});}}
 const size_t geometry_loads=pack->loads;pack->release_memory133();
 require(!pack->memory_stats133().mapped_count&&!pack->memory_stats133().decoded_bytes,"Geometry setup did not unmap and purge");
 for(const auto& expected:geometry){FramePlacement actual;
  require(pack->frame_placement133(expected.id,expected.index,actual)==expected.visible,"Lazy geometry changed frame visibility");
  require(actual.left==expected.rect.left&&actual.top==expected.rect.top&&actual.width==expected.rect.width&&actual.height==expected.rect.height,
      "Lazy geometry changed emitter placement");}
 require(pack->loads==geometry_loads&&!pack->memory_stats133().decoded_bytes,"Geometry lookup decoded sprite pixels");
 FramePlacement absent;require(!pack->frame_placement133(body_count,0,absent)&&!pack->frame_placement133(4,bodies[4].frames,absent),"Invalid emitter geometry accepted");
 // Paired diffuse/material views use caller-owned art and remain private.
 if(argc>=3){const unsigned ids[]={0,45,63,81,100,122,145,177,202,228,325,348};const int W=768,H=768;
  std::vector<uint8_t> image(size_t(W)*H*3,24);
  for(unsigned i=0;i<12;++i){auto sprite=pack->get(ids[i],0);if(!sprite||sprite->poses.empty())continue;const auto& p=sprite->poses[0];
   for(int version=0;version<2;++version){const int cx=(int(i)%3)*256+64+version*128,cy=(int(i)/3)*192+96;
    for_each_texel(p,cx/2,cy/2,false,white,W,H,[&](int x,int y,uint8_t red,uint8_t green,uint8_t blue,uint8_t alpha){
     const int sx=x-cx-p.left,sy=y-cy-p.top;const size_t at=size_t(sy)*p.stride+sx;
     if(version&&p.material)frame.shade(p.material+at,false,p.first[at].team,white,x,y,red,green,blue);
     const uint8_t colors[]={red,green,blue};for(unsigned c=0;c<3;++c)image[(size_t(y)*W+x)*3+c]=uint8_t((colors[c]*unsigned(alpha)+24*(255-alpha))/255);
    });}}
  std::ofstream out(argv[2],std::ios::binary);out<<"P6\n"<<W<<' '<<H<<"\n255\n";out.write((const char*)image.data(),image.size());
 }
 std::cout<<"RESULT {\"passed\":true,\"checks\":"<<checks<<",\"materialAnimations\":"<<materials<<",\"normalAnimations\":"<<normals<<",\"lightAnimations\":"<<active_images<<",\"lightFrames\":"<<keys<<",\"geometryFrames\":"<<geometry.size()<<",\"changedMaterialPixels\":"<<changed<<",\"cachePeakBytes\":"<<pack->peak_bytes<<"}\n";
 }catch(const std::exception&e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
