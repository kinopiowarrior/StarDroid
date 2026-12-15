// Production presentation shaders, including an actual EGLImage external OES
// texture. SurfaceTexture/BufferQueue lifecycle still requires Android device QA.
#include "gpu132_egl.h"
#include "../native/gpu_composition132.h"
#include <array>
#include <iostream>
#include <cmath>
using Bytes=std::vector<uint8_t>;
static unsigned checks=0,cases=0;
static void need(bool b,const char* message){++checks;if(!b)throw std::runtime_error(message);}
static GLuint texture(int w,int h,const Bytes& bytes){GLuint t=0;glGenTextures(1,&t);glBindTexture(GL_TEXTURE_2D,t);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,w,h,0,GL_RGBA,GL_UNSIGNED_BYTE,bytes.data());return t;}
static std::array<unsigned,4> sample(const Bytes& bytes,int w,int h,double x,double y,bool linear){
 std::array<unsigned,4> out{};
 if(!linear){int sx=std::max(0,std::min(w-1,int(std::floor(x)))),sy=std::max(0,std::min(h-1,int(std::floor(y))));for(int c=0;c<4;++c)out[c]=bytes[(size_t(sy)*w+sx)*4+c];return out;}
 x-=.5;y-=.5;int ix=int(std::floor(x)),iy=int(std::floor(y));double fx=x-ix,fy=y-iy;
 for(int c=0;c<4;++c){double value=0;for(int dy=0;dy<2;++dy)for(int dx=0;dx<2;++dx){int sx=std::max(0,std::min(w-1,ix+dx)),sy=std::max(0,std::min(h-1,iy+dy));value+=bytes[(size_t(sy)*w+sx)*4+c]*(dx?fx:1-fx)*(dy?fy:1-fy);}out[c]=unsigned(value+.5);}return out;
}
static const float identity[16]={1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1};
static Bytes test(Gpu132Egl& egl,int width,int height,int logicalWidth,bool cropped,bool smooth,bool external,bool flipOverlay,bool hud,int density){
 const int tw=640*density,full=480*density,th=(cropped?377:480)*density;
 Bytes world(size_t(tw)*th*4),overlay(size_t(width)*height*4),blank(size_t(width)*height*4,0);
 for(int y=0;y<th;++y)for(int x=0;x<tw;++x){auto*p=world.data()+(size_t(y)*tw+x)*4;p[0]=uint8_t(x*3);p[1]=uint8_t(y*5);p[2]=uint8_t((x+y)*7);p[3]=255;}
 for(int y=0;y<height;++y)for(int x=0;x<width;++x){auto*p=overlay.data()+(size_t(y)*width+x)*4;const int topY=flipOverlay?y:height-y-1;bool covers=hud&&topY>=int(height*376./480.);p[3]=covers?255:((x/80+y/60)%3?97:0);p[0]=uint8_t(((x*11+topY*7)&255)*p[3]/255);p[1]=uint8_t(((x*3+topY*13)&255)*p[3]/255);p[2]=uint8_t(((x*17+topY*5)&255)*p[3]/255);}
 GLuint input=texture(tw,th,world),output=texture(width,height,blank),fbo=0;glGenFramebuffers(1,&fbo);glBindFramebuffer(GL_FRAMEBUFFER,fbo);glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,output,0);need(glCheckFramebufferStatus(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE,"Output FBO incomplete");
 stardroid::gpu::Composition132 comp;comp.initialize(external);GLuint overlaySource=0;EGLImageKHR image=EGL_NO_IMAGE_KHR;
 auto createImage=reinterpret_cast<PFNEGLCREATEIMAGEKHRPROC>(eglGetProcAddress("eglCreateImageKHR"));auto destroyImage=reinterpret_cast<PFNEGLDESTROYIMAGEKHRPROC>(eglGetProcAddress("eglDestroyImageKHR"));
 if(external){need(createImage&&destroyImage,"EGL image extensions unavailable");overlaySource=texture(width,height,overlay);const EGLint attribs[]={EGL_GL_TEXTURE_LEVEL_KHR,0,EGL_IMAGE_PRESERVED_KHR,EGL_TRUE,EGL_NONE};image=createImage(egl.display,egl.context,EGL_GL_TEXTURE_2D_KHR,reinterpret_cast<EGLClientBuffer>(uintptr_t(overlaySource)),attribs);need(image!=EGL_NO_IMAGE_KHR,"Actual EGLImage creation failed");auto bindImage=reinterpret_cast<PFNGLEGLIMAGETARGETTEXTURE2DOESPROC>(eglGetProcAddress("glEGLImageTargetTexture2DOES"));need(bindImage!=nullptr,"External OES bind unavailable");glBindTexture(GL_TEXTURE_EXTERNAL_OES,comp.overlay_texture());bindImage(GL_TEXTURE_EXTERNAL_OES,image);need(glGetError()==GL_NO_ERROR,"External OES image bind failed");}
 else{glBindTexture(GL_TEXTURE_2D,comp.overlay_texture());glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,width,height,0,GL_RGBA,GL_UNSIGNED_BYTE,overlay.data());}
 std::array<float,16> matrix{};std::copy(identity,identity+16,matrix.begin());if(flipOverlay){matrix[5]=-1;matrix[13]=1;}
 comp.draw(width,height,input,logicalWidth,376,smooth,matrix.data(),external,fbo,true,cropped?full:0,cropped?th:0);
 auto actual=gpu132_read_texture(output,width,height);const double scale=std::min(double(width)/logicalWidth,double(height)/480.);const double left=(width-logicalWidth*scale)*.5,top=(height-480*scale)*.5;unsigned maxDelta=0;uint64_t deltaSum=0,changed=0,nearestBoundarySamples=0;
 for(int y=0;y<height;++y)for(int x=0;x<width;++x){std::array<unsigned,4> expected{{0,0,0,255}};const double px=x+.5,py=y+.5;if(px>=left&&px<left+logicalWidth*scale&&py>=top&&py<top+376*scale)expected=sample(world,tw,th,(px-left)/scale*tw/logicalWidth,(py-top)/scale*density,smooth);
  const int oy=flipOverlay?y:height-y-1;const auto*o=overlay.data()+(size_t(oy)*width+x)*4;for(int c=0;c<3;++c)expected[c]=std::min(255u,unsigned(o[c])+(expected[c]*(255-o[3])+127)/255);
  const size_t at=(size_t(height-y-1)*width+x)*4;
  // Nearest sampling is discontinuous exactly on texel boundaries. ES raster
  // interpolation may land on either adjacent texel; accept only that precise
  // tie, and require all channels to come from one complete candidate pixel.
  const double sx=(px-left)/scale*tw/logicalWidth,sy=(py-top)/scale*density;
  if(!smooth&&px>=left&&px<left+logicalWidth*scale&&py>=top&&py<top+376*scale){
   const bool xTie=sx>0&&std::abs(sx-std::round(sx))<.00001;
   const bool yTie=sy>0&&std::abs(sy-std::round(sy))<.00001;
   if(xTie||yTie){++nearestBoundarySamples;
    for(int dy=0;dy<=(yTie?1:0);++dy)for(int dx=0;dx<=(xTie?1:0);++dx){
     auto alternate=sample(world,tw,th,sx-dx*.00001,sy-dy*.00001,false);
     for(int c=0;c<3;++c)alternate[c]=std::min(255u,unsigned(o[c])+(alternate[c]*(255-o[3])+127)/255);
     unsigned best=0,other=0;for(int c=0;c<4;++c){best=std::max(best,unsigned(std::abs(int(actual[at+c])-int(expected[c]))));other=std::max(other,unsigned(std::abs(int(actual[at+c])-int(alternate[c]))));}
     if(other<best)expected=alternate;
    }
   }
  }
  for(int c=0;c<4;++c){unsigned d=unsigned(std::abs(int(actual[at+c])-int(expected[c])));if(d>2&&maxDelta<=2)std::cerr<<"FIRSTDIFF x="<<x<<" y="<<y<<" c="<<c<<" expected="<<expected[c]<<" actual="<<unsigned(actual[at+c])<<" sx="<<(px-left)/scale*tw/logicalWidth<<" sy="<<(py-top)/scale<<std::endl;maxDelta=std::max(maxDelta,d);deltaSum+=d;changed+=d!=0;}
 }
 std::cout<<"CASE composition "<<width<<'x'<<height<<" logical="<<logicalWidth<<" cropped="<<cropped<<" smooth="<<smooth<<" externalOES="<<external<<" flip="<<flipOverlay<<" hud="<<hud<<" density="<<density<<" max="<<maxDelta<<" changed="<<changed<<" nearestBoundarySamples="<<nearestBoundarySamples<<" mean="<<double(deltaSum)/actual.size()<<std::endl;
 ++cases;need(maxDelta<=2,"Production display composition differs from independent pixel reference");
 comp.release();if(image!=EGL_NO_IMAGE_KHR)destroyImage(egl.display,image);if(overlaySource)glDeleteTextures(1,&overlaySource);glDeleteFramebuffers(1,&fbo);glDeleteTextures(1,&input);glDeleteTextures(1,&output);need(glGetError()==GL_NO_ERROR,"Composition teardown GL error");return actual;
}
static void paired(Gpu132Egl& egl,int width,int height,int logicalWidth,bool cropped,bool smooth,bool external,bool flipOverlay){
 auto lo=test(egl,width,height,logicalWidth,cropped,smooth,external,flipOverlay,true,1);
 auto hi=test(egl,width,height,logicalWidth,cropped,smooth,external,flipOverlay,true,2);
 for(int y=int(height*376./480.);y<height;++y)for(int x=0;x<width;++x)for(int c=0;c<4;++c){
  size_t at=(size_t(height-y-1)*width+x)*4+c;
  need(lo[at]==hi[at],"World density changed opaque full-resolution UI pixels");
 }
}
int main(){try{Gpu132Egl egl;
 for(bool external:{false,true})for(bool cropped:{false,true})for(bool flip:{false,true})for(bool smooth:{false,true})paired(egl,640,480,640,cropped,smooth,external,flip);
 paired(egl,853,480,640,true,false,true,true);paired(egl,853,480,640,true,true,true,true);
 paired(egl,1040,480,1040,true,true,true,true);paired(egl,1280,960,640,true,true,true,true);
 std::cout<<"RESULT {\"passed\":true,\"cases\":"<<cases<<",\"checks\":"<<checks<<",\"densities\":[1,2],\"opaqueOverlayExactBetweenDensities\":true,\"actualExternalEGLImage\":true,\"realGLES\":true,\"hardwarePerformanceEvidence\":false,\"androidSurfaceTextureLifecycleTested\":false}\n";
 }catch(const std::exception&e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
