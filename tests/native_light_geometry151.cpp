// Synthetic timing and exact curve/math oracle; no game assets are required.
#ifndef LIGHTING_HEADER
#define LIGHTING_HEADER "../native/remastered/lighting.h"
#endif
#include LIGHTING_HEADER
#include <chrono>
#include <iostream>
#include <cstring>
#include <stdexcept>
namespace hd=stardroid::remastered::live;
int main(){try{
 hd::LightingFrame frame;uint64_t digest=1469598103934665603ULL;
 for(unsigned test=0;test<80;++test){frame.reset(640,480);float radius=20.f+(test%37)*7.125f,intensity=.1f+(test%13)*.075f;
  frame.add({100.f,100.f,radius,.3f,.5f,.7f,intensity});const auto&p=frame.gpu_points().at(0);
  for(unsigned i=0;i<257;++i){
   // Match original radius-squared grouping exactly.
   const float sq=float(i)/256.f*(radius*radius);
   const float expected=(1.f-std::sqrt(float(i)/256.f))*250.f/std::sqrt(sq+62500.f)*intensity*.9f;
   if(p.flat_curve[i]!=expected)throw std::runtime_error("Falloff changed");
  }
  hd::MaterialTexel m{{87,171,233},uint8_t(test*13),uint8_t(test*7),{19,31,59},197,uint8_t(test*19),{2,3,5},255};
  uint8_t tint[]={47,111,211};
  for(int y=0;y<200;y+=7)for(int x=0;x<200;x+=3){uint8_t r=77,g=133,b=219;frame.shade(&m,test&1,87,tint,x,y,r,g,b);for(uint8_t v:{r,g,b}){digest^=v;digest*=1099511628211ULL;}}
 }
 volatile float sink=0;auto start=std::chrono::steady_clock::now();
 for(unsigned batch=0;batch<4000;++batch){frame.reset(1280,720);for(unsigned i=0;i<48;++i)
  frame.add({float(40+(i%8)*150),float(45+(i/8)*110),float(40+(i%4)*12),.3f,.5f,.7f,1.1f});
  sink+=frame.gpu_points().back().flat_curve[100];}
 double ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();
 const auto resident=frame.resident_bytes133();frame.release();if(frame.resident_bytes133()!=0)throw std::runtime_error("Lighting cache release incomplete");
 std::cout<<"RESULT {\"passed\":true,\"add192000LightsMs\":"<<ms<<",\"shadeDigest\":"<<digest<<",\"residentBytes\":"<<resident<<",\"hardwarePerformanceEvidence\":false}\n";
 }catch(const std::exception&e){std::cerr<<e.what()<<'\n';return 1;}}
