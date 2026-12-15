// Retain the independent mapped-warp oracle with synthetic authored coordinates.
#define main retained_effect_math179_main
#define STARDROID_EFFECTS179
#include "native_effect_math179.cpp"
#undef main
int main() {try {
  hd::Texel maskData[]={{255,0,0,0,255},{255,0,0,80,255},{0,255,0,170,0},{0,0,255,255,0}};
  hd::Pose mask{-1,-1,2,2,2,maskData,nullptr,0};
  hd::Texel mapData[35];for(unsigned i=0;i<35;++i)mapData[i]={uint8_t(i*7),uint8_t(255-i*5),uint8_t(i*3),0,0};
  hd::Pose pattern{-3,-2,7,5,7,mapData,nullptr,0};
  unsigned cases=0;
  for(auto p:{std::pair<int,int>{0,0},{192,192},{-20,96},{210,96},{96,-35},{96,220},{75,130}})
    for(bool flip:{false,true}){mapped(mask,pattern,p.first,p.second,flip);++cases;}
  {Target t;hd::DrawOptions o;o.effect=hd::SpriteEffect::Warp;need(!t.draw(mask,o,10,10),"missing warp consumed pixels");
    hd::Pose empty;o.warp_texture179=&empty;need(!t.draw(mask,o,10,10),"empty warp consumed pixels");}
  for(unsigned opacity=0;opacity<=255;++opacity) {
    Target t;hd::DrawOptions o;o.effect=hd::SpriteEffect::Brighten;o.opacity=opacity;
    need(t.draw(mask,o,10,10),"brighten draw rejected");
    for(int y=0;y<2;++y)for(int x=0;x<2;++x) {
      unsigned alpha=(maskData[y*2+x].a*opacity+127)/255,expected=(255*alpha+83*(255-alpha)+127)/255;
      size_t at=(size_t(19+y)*W*2+19+x)*4;
      need(t.rgba[at]==expected&&t.rgba[at+1]==expected&&t.rgba[at+2]==expected,"white fade mismatch");
    }
  }
  std::cout<<"RESULT {\"passed\":true,\"checks\":"<<checks<<",\"mappedCases\":"<<cases
      <<",\"whiteOpacityValues\":256,\"pixels\":"<<pixels<<"}\n";
  return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<std::endl;return 1;}}
