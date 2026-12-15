// Correctness boundaries for skipping Classic patches hidden by opaque terrain.
#define main retained_gpu132_main
#include "native_gpu132.cpp"
#undef main
int main(){try{
 Gpu132Egl egl;palette.prepare(wpe.data());Fixture tile(64,false),alpha(41,true);
 tile.pose.left=tile.pose.top=0;for(auto&p:tile.pixels)p.team=0;
 hd::DrawOptions options;options.opaque_terrain=options.flat_terrain_lighting=true;
 auto fill=[&](Frame&f,int x,int y){for(int yy=y;yy<std::min(y+32,f.shown);++yy)f.write(x,yy,std::min(32,f.w-x),uint8_t(yy*7+x),true);f.draw(tile.pose,x,y,options);};
 run("all32-underlay-rows-then-opaque-tile",[&](Frame&f){fill(f,32,16);});
 run("clipped-opaque-tile-right-bottom",[&](Frame&f){fill(f,80,60);});
 run("pending-foreground-outside-next-opaque-tile",[&](Frame&f){f.draw(alpha.pose,13,12);for(int y=3;y<13;++y)f.write(2,y,25,239);fill(f,32,16);});
 run("pending-underlay-outside-next-opaque-tile",[&](Frame&f){f.draw(alpha.pose,13,12);for(int y=3;y<13;++y)f.write(2,y,25,239,true);fill(f,32,16);});
 run("two-opaque-tiles-with-interleaved-foreground",[&](Frame&f){fill(f,0,0);f.write(7,4,53,91);fill(f,32,32);});
 gpu::release();std::cout<<"RESULT {\"passed\":"<<(failures?"false":"true")<<",\"checks\":"<<checks<<",\"cases\":"<<cases<<",\"realGLES\":true,\"hardwarePerformanceEvidence\":false}\n";return failures?1:0;
 }catch(const std::exception&e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
