// Original SPK input plus synthetic map state; no game artwork is distributed.
#include "native_fixture.h"
#include <fstream>
#include <iterator>
#include <climits>
static unsigned starChecks157=0;
static void check157(bool ok,const char* message){++starChecks157;require(ok,message);}
static std::vector<uint8_t> read157(const char* file){std::ifstream f(file,std::ios::binary);return {(std::istreambuf_iterator<char>(f)),{}};}
static std::vector<uint8_t> render157(const stardroid::ClassicStars157& stars,int cx,int cy,int w=640,int h=480){
 std::vector<uint8_t> p(size_t(w+7)*h,0xda);for(int y=0;y<h;++y)std::fill(p.begin()+size_t(y)*(w+7),p.begin()+size_t(y)*(w+7)+w,0);
 stars.draw(cx,cy,8192,8192,p.data(),w+7,w,h,[](uint8_t* out,uint8_t color){*out=color;});
 for(int y=0;y<h;++y)for(int x=w;x<w+7;++x)check157(p[size_t(y)*(w+7)+x]==0xda,"row padding modified");return p;
}
int main(int argc,char** argv){try{
 check157(argc==3,"usage native_stars157 ORIGINAL_STAR_SPK ORIGINAL_DEMO_MPQ");auto original=read157(argv[1]);
 stardroid::ClassicStars157 stars;check157(stars.load(original.data(),original.size()),"original SPK failed");check157(stars.star_count()==425,"wrong original star count");
 const auto base=render157(stars,0,0);check157(std::count_if(base.begin(),base.end(),[](uint8_t c){return c!=0&&c!=0xda;})==794,"original authored raster changed");
 check157(base==render157(stars,0,0),"stars depend on elapsed frame");check157(base!=render157(stars,37,53),"camera did not move parallax");
 render157(stars,-37,-53);render157(stars,8190,8190);render157(stars,INT_MIN,INT_MAX);render157(stars,0,0,1301,985);
 for(size_t length=0;length<original.size();++length){check157(!stars.load(original.data(),length),"truncated SPK accepted");check157(!stars.ready(),"stale SPK survived invalid reload");}
 auto corrupt=original;corrupt[0]=6;check157(!stars.load(corrupt.data(),corrupt.size()),"six layers accepted");
 corrupt=original;for(int i=0;i<4;++i)corrupt[16+i]=0xff;check157(!stars.load(corrupt.data(),corrupt.size()),"out-of-file image accepted");
 corrupt=original;corrupt[12]=0xff;corrupt[13]=0xff;check157(!stars.load(corrupt.data(),corrupt.size()),"out-of-layer position accepted");
 std::vector<uint8_t> work(4+8*20+4+648*488);work[0]=1;work[2]=20;const unsigned image=4+8*20;
 for(int i=0;i<20;++i)for(int b=0;b<4;++b)work[4+i*8+4+b]=uint8_t(image>>(8*b));
 work[image]=uint8_t(648);work[image+1]=648>>8;work[image+2]=uint8_t(488);work[image+3]=488>>8;
 check157(!stars.load(work.data(),work.size()),"aliased image expansion exceeds draw-work bound");
 uint8_t empty[]={1,0,0,0};check157(!stars.load(empty,sizeof(empty))&&!stars.ready(),"empty layers retained ready state");
 check157(stars.load(original.data(),original.size()),"reload original failed");
 open_archive(0,argv[2]);a_vector<uint8_t> mounted;(*readers[0])(mounted,"parallax/star.spk");
 check157(std::equal(mounted.begin(),mounted.end(),original.begin(),original.end()),"mounted MPQ loader differs from original fixture");
 Fixture fixture;auto& ui=*fixture.ui;auto& game=fixture.game;auto& state=fixture.st;
 game.tileset_index=1;ui.screen_width=ui.view_width=640;ui.screen_height=ui.view_height=480;ui.screen_pos={0,0};
 state.tiles_mega_tile_index.assign(32*32,0);ui.tileset_img.vx4.resize(2);ui.tileset_img.vr4.resize(2);
 for(auto& a:ui.tileset_img.vx4[0].images)a=0;for(auto& a:ui.tileset_img.vx4[1].images)a=2;
 for(auto& v:ui.tileset_img.vr4[0].bitmap)v=0;for(auto& v:ui.tileset_img.vr4[0].inverted_bitmap)v=0;
 std::memset(ui.tileset_img.vr4[1].bitmap.data(),73,64);std::memset(ui.tileset_img.vr4[1].inverted_bitmap.data(),73,64);
 check157(ui.classic_stars157.load(mounted.data(),mounted.size()),"UI SPK load failed");
 const size_t pitch=647;std::vector<uint8_t> canvas(pitch*480,0);
 ui.draw_tiles(canvas.data(),pitch);for(int y=0;y<480;++y)for(int x=0;x<640;++x)check157(canvas[size_t(y)*pitch+x]==base[size_t(y)*pitch+x],"draw_tiles did not call original stars");
 // Solid platform region must remain exactly its authored palette pixels.
 for(int ty=0;ty<32;++ty)for(int tx=0;tx<32;++tx)if(tx<10)state.tiles_mega_tile_index[ty*32+tx]=1;
 std::fill(canvas.begin(),canvas.end(),0);ui.draw_tiles(canvas.data(),pitch);
 for(int y=0;y<480;++y)for(int x=0;x<320;++x)check157(canvas[size_t(y)*pitch+x]==73,"star overwrote platform terrain");
 ui.tileset_img.dark_pcx.data.resize(32*256);for(int level=0;level<32;++level)for(int color=0;color<256;++color)ui.tileset_img.dark_pcx.data[level*256+color]=level?color:0;
 ui.fog_player=0;for(auto& tile:state.tiles){tile.visible=tile.explored=255;}ui.draw_fog(canvas.data(),pitch);
 for(int y=0;y<480;++y)for(int x=0;x<640;++x)check157(canvas[size_t(y)*pitch+x]==0,"stars leaked through unexplored fog");
 ui.fog_player=-1;game.tileset_index=0;std::fill(canvas.begin(),canvas.end(),0);ui.draw_tiles(canvas.data(),pitch);
 for(int y=0;y<480;++y)for(int x=320;x<640;++x)check157(canvas[size_t(y)*pitch+x]==0,"stars leaked into another tileset");
 // An active Remastered/Carbot terrain route must not call the Classic SPK.
 game.tileset_index=1;auto pack=std::make_shared<stardroid::remastered::live::Pack>("missing-fixture-hd-pack");
 std::atomic_store(&stardroid::remastered::live::active_pack,std::shared_ptr<const stardroid::remastered::live::Pack>(pack));ui.hd2_palette.ready=true;
 std::fill(canvas.begin(),canvas.end(),0);ui.draw_tiles(canvas.data(),pitch);
 for(int y=0;y<480;++y)for(int x=320;x<640;++x)check157(canvas[size_t(y)*pitch+x]==0,"Classic stars mixed into HD route");
 std::atomic_store(&stardroid::remastered::live::active_pack,std::shared_ptr<const stardroid::remastered::live::Pack>());
 std::fill(canvas.begin(),canvas.end(),0);ui.draw_tiles(canvas.data(),pitch);bool recovered=false;for(int y=0;y<480;++y)for(int x=320;x<640;++x)recovered|=canvas[size_t(y)*pitch+x]!=0;
 check157(recovered,"Classic stars did not return after SD/HD switch");
 std::cout<<"RESULT {\"passed\":true,\"checks\":"<<starChecks157<<",\"originalStars\":425,\"originalVisiblePixels\":794,\"truncatedFiles\":"<<original.size()<<",\"actualMPQLoader\":true,\"productionDrawTiles\":true,\"productionFog\":true}\n";
 return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
