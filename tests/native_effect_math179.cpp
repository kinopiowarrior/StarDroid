// Independent pixel oracle for the mapped silhouette and white fade contracts.
#include "../native/remastered/compositor.h"
#include <fstream>
#include <iostream>
#include <stdexcept>
namespace hd=stardroid::remastered::live;
static size_t checks=0,pixels=0;
static void need(bool ok,const char* text){++checks;if(!ok)throw std::runtime_error(text);}
static constexpr int W=192,H=192;
struct Target {
 std::array<uint8_t,1024> palette{};hd::Palette quantizer;hd::DetailPlane plane;
 std::vector<uint8_t> indexed=std::vector<uint8_t>(W*H,83),classic=std::vector<uint8_t>(W*H*4,83),rgba=std::vector<uint8_t>(W*H*16);
 Target(){for(unsigned i=0;i<256;++i)for(int c=0;c<3;++c)palette[i*4+c]=uint8_t(i);for(size_t p=3;p<classic.size();p+=4)classic[p]=255;quantizer.prepare(palette.data());}
 bool draw(const hd::Pose& p,const hd::DrawOptions& o,int cx,int cy,bool flip=false){need(plane.begin(true,indexed.data(),W,W,H),"detail begin");uint8_t tint[]={70,160,20};bool ok=plane.draw(p,cx,cy,flip,tint,quantizer,palette.data(),indexed.data(),false,o);plane.present(rgba.data(),W*8,classic.data(),W*4,W,H,2);return ok;}
};
static void mapped(const hd::Pose& body,const hd::Pose& warp,int cx,int cy,bool flip){
 Target t;hd::DrawOptions o;o.effect=hd::SpriteEffect::Warp;o.phase=41;
#ifdef STARDROID_EFFECTS179
 o.warp_texture179=&warp;
#endif
 need(t.draw(body,o,cx,cy,flip),"mapped draw rejected");
 int left=cx*2+(flip?-body.left-body.width:body.left),top=cy*2+body.top;
 for(int y=0;y<H*2;++y)for(int x=0;x<W*2;++x){int lx=x-left,ly=y-top;unsigned alpha=0;hd::Texel sample{};
  if(lx>=0&&ly>=0&&lx<body.width&&ly<body.height){alpha=body.first[size_t(ly)*body.stride+(flip?body.width-1-lx:lx)].a;sample=warp.first[size_t(std::clamp(y-cy*2-warp.top,0,warp.height-1))*warp.stride+std::clamp(x-cx*2-warp.left,0,warp.width-1)];}
  const uint8_t channels[]={sample.r,sample.g,sample.b};for(int c=0;c<3;++c){unsigned expected=(channels[c]*alpha+83*(255-alpha)+127)/255;need(t.rgba[(size_t(y)*W*2+x)*4+c]==expected,"mapped RGB/alpha/crop oracle mismatch");}++pixels;
 }
 auto first=t.rgba;std::fill(t.indexed.begin(),t.indexed.end(),83);o.phase=2;need(t.draw(body,o,cx,cy,flip),"mapped redraw rejected");need(t.rgba==first,"camera-independent texture changed with global animation phase");
}
int main(int argc,char**argv){try{need(argc==2||argc==3,"usage: effect_math generation [carbot-generation]");auto pack=hd::read_pack(argv[1]);size_t cases=0;
 for(unsigned body_id:{171u,179u,189u}){auto body=pack->get(body_id,0,false);need(bool(body),"owned building absent");for(unsigned frame=0;frame<21;++frame){auto warp=pack->get(210,frame,false);need(bool(warp),"owned warp phase absent");mapped(body->poses[0],warp->poses[0],96,96,false);++cases;}}
 auto body=pack->get(179,0,false),warp=pack->get(210,8,false);
 for(auto p:{std::pair<int,int>{0,0},{192,192},{-20,96},{210,96},{96,-35},{96,220},{75,130}})for(bool flip:{false,true}){mapped(body->poses[0],warp->poses[0],p.first,p.second,flip);++cases;}
 // Partial coverage comes from the mask, not the map alpha or RGB.
 hd::Texel maskData[]={{255,0,0,0,255},{255,0,0,80,255},{0,255,0,170,0},{0,0,255,255,0}};
 hd::Texel mapData[]={{16,44,220,0,0},{240,5,80,1,0},{5,88,190,0,0},{190,100,20,0,0}};
 hd::Pose mask{0,0,2,2,2,maskData,nullptr,0},pattern{0,0,2,2,2,mapData,nullptr,0};mapped(mask,pattern,10,10,false);mapped(mask,pattern,10,10,true);cases+=2;
 // A translated/cropped map must retain its independent authored anchor.
 hd::Texel anchorData[35];for(unsigned i=0;i<35;++i)anchorData[i]={uint8_t(i*7),uint8_t(255-i*5),uint8_t(i*3),255,0};
 hd::Pose offsetMask=mask;offsetMask.left=-1;offsetMask.top=-1;hd::Pose offsetMap{-3,-2,7,5,7,anchorData,nullptr,0};
 mapped(offsetMask,offsetMap,10,10,false);mapped(offsetMask,offsetMap,10,10,true);cases+=2;
#ifdef STARDROID_EFFECTS179
 {Target t;hd::DrawOptions o;o.effect=hd::SpriteEffect::Warp;need(!t.draw(mask,o,10,10),"missing warp consumed pixels");for(size_t p=0;p<t.rgba.size();p+=4)need(t.rgba[p]==83&&t.rgba[p+1]==83&&t.rgba[p+2]==83,"missing warp changed output");hd::Pose empty;o.warp_texture179=&empty;need(!t.draw(mask,o,10,10),"empty warp consumed pixels");}
#endif
 // Brighten is white coverage over the existing scene; it fades out, never blue.
 for(unsigned opacity=0;opacity<=255;++opacity){Target t;hd::DrawOptions o;o.effect=static_cast<hd::SpriteEffect>(6);o.opacity=opacity;need(t.draw(mask,o,10,10),"brighten draw rejected");for(int y=0;y<2;++y)for(int x=0;x<2;++x){unsigned alpha=(maskData[y*2+x].a*opacity+127)/255;unsigned expected=(255*alpha+83*(255-alpha)+127)/255;size_t at=(size_t(20+y)*W*2+20+x)*4;need(t.rgba[at]==expected&&t.rgba[at+1]==expected&&t.rgba[at+2]==expected,"white fade mismatch");}}
 // Verify actual warp frame bounds are stable, including the separately authored
 // Carbot pack: no per-frame crop/origin shift is being discarded by map UVs.
 std::string geometry;
 for(int arg=1;arg<argc;++arg){auto p=hd::read_pack(argv[arg]);hd::Pose first;
  for(unsigned f=0;f<21;++f){auto s=p->get(210,f,false);need(bool(s),"warp geometry frame absent");const auto &v=s->poses[0];if(f==0)first=v;need(v.width==first.width&&v.height==first.height&&v.left==first.left&&v.top==first.top&&v.stride==first.stride,"warp texture crop changes between frames");
   if(arg==2)for(unsigned id:{171u,179u,189u}){auto b=p->get(id,0,false);need(bool(b),"Carbot building absent");mapped(b->poses[0],v,96,96,false);++cases;}
  }
  if(!geometry.empty())geometry+=",";
  geometry+="{\"style\":\""+std::string(arg==1?"Remastered":"Carbot")+"\",\"frames\":21,\"width\":"+std::to_string(first.width)+",\"height\":"+std::to_string(first.height)+",\"left\":"+std::to_string(first.left)+",\"top\":"+std::to_string(first.top)+"}";
 }
 std::cout<<"RESULT {\"passed\":true,\"checks\":"<<checks<<",\"pixels\":"<<pixels<<",\"mappedCases\":"<<cases<<",\"authoredTextureFrames\":21,\"whiteOpacityValues\":256,\"warpGeometry\":["<<geometry<<"]}\n";
}catch(const std::exception&e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
