// Exercise fallback pixels, transparency and overlapping HD effects without an external HD pack.
#define main old_gpu132_main
#include "../native_gpu132.cpp"
#undef main
int main(){try {
  Gpu132Egl context;
  palette.prepare(wpe.data());
  basic();
  Fixture body(51,true),warp(58,false),cover(63,true);
  warp.pose.top= -14;warp.pose.left=-16;
  for(size_t t=0;t<body.pixels.size();t++)body.pixels[t].a=uint8_t((t*57)%256);
  for(size_t t=0;t<cover.pixels.size();t++)cover.pixels[t].a=uint8_t((t*110)%256);
  for(int mode=0;mode<=6;mode++)for(int opacity:{1,63,127,192,254,255})for(bool flip:{false,true}){
    hd::DrawOptions op;op.effect=hd::SpriteEffect(mode);op.opacity=opacity;op.phase=13;
    if(mode==4)op.warp_texture179=&warp.pose;
    op.solid={{255,65,161}};op.cloak_threshold=8;
    auto name="stack-"+std::to_string(mode)+"-"+std::to_string(opacity)+"-"+std::to_string(flip);
    run(name,[&](Frame& f){
      for(auto c:{std::pair<int,int>{0,1},{32,17},{85,42},{50,25},{94,58},{3,62}}){
        f.draw(cover.pose,c.first,c.second,{},!flip);
        f.draw(body.pose,c.first+1,c.second,op,flip);
        f.draw(body.pose,c.first,c.second+2,op,!flip);
      }
    },0,true,95,91,64);
  }
  uint64_t total=0,bad=0;for(auto& item:results){total+=item.total;bad+=item.changed;}
  std::cout<<"RESULT "<<cases<<" frames "<<total/4<<" pixels "<<bad<<" changed channels "<<failures<<" failures\n";
  gpu::release();return failures?2:0;
}catch(const std::exception&e){std::cerr<<e.what()<<std::endl;return 1;}}
