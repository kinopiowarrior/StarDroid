// New108 consumer coverage plus unchanged105 frame/save/replay regressions.
#include "image105_retained108.h"
#include <limits>
static unsigned frameChecks108=0,hitChecks108=0;
static uint16_t le16_108(const a_vector<uint8_t>& b,size_t p){return uint16_t(b.at(p))|uint16_t(b.at(p+1))<<8;}
static uint32_t le32_108(const a_vector<uint8_t>& b,size_t p){return uint32_t(le16_108(b,p))|uint32_t(le16_108(b,p+2))<<16;}
// Independent raw-asset row decoder keeps one byte per raster sample, separate
// opacity, and follows original offsets rather than native compressed data.
struct Raster108{unsigned x,y,w,h;std::vector<uint8_t> pixels,opaque;};
static Raster108 raster108(const a_vector<uint8_t>& b,size_t index){
 size_t p=6+8*index;Raster108 r{b.at(p),b.at(p+1),b.at(p+2),b.at(p+3),{}, {}};
 r.pixels.assign(r.w*r.h,0);r.opaque.assign(r.w*r.h,0);if(!r.h)return r;
 size_t data=le32_108(b,p+4);for(unsigned y=0;y<r.h;++y){size_t at=data+le16_108(b,data+2*y);unsigned x=0;
  while(x<r.w){uint8_t c=b.at(at++);unsigned count=c&(c&128?127:63);if(c==128)continue;check96(count!=0,"Reference zero opaque run");count=std::min(count,r.w-x);
   if(c&128)x+=count;else if(c&64){uint8_t color=b.at(at++);for(unsigned n=0;n<count;++n,++x){r.pixels[y*r.w+x]=color;r.opaque[y*r.w+x]=1;}}
   else for(unsigned n=0;n<count;++n,++x){r.pixels[y*r.w+x]=b.at(at++);r.opaque[y*r.w+x]=1;}
  }
 }return r;
}
// Direct model of the pinned classic routine004D4DB0, including its historical
// <=0 run-end convention. This deliberately is not zero-based pixel occupancy.
static bool raw_hit108(const a_vector<uint8_t>& b,size_t index,int x,int y){
 size_t h=6+index*8;if(unsigned(x)>=b.at(h+2)||unsigned(y)>=b.at(h+3))return false;
 size_t table=le32_108(b,h+4),p=table+le16_108(b,table+2*y);int cursor=x;
 for(;;){uint8_t c=b.at(p++);int n=c&(c&128?127:63);cursor-=n;if(!(c&128))p+=(c&64)?1:n;if(cursor<=0)return !(c&128);}
}
static a_vector<uint8_t> fixture_grp108(unsigned count,unsigned width,unsigned height,const std::vector<uint8_t>& stream,unsigned frames=1){
 const unsigned table=6+8*frames;std::vector<uint8_t> b(table+2*height+stream.size());b[0]=uint8_t(count);b[1]=uint8_t(count>>8);b[2]=uint8_t(width);b[4]=uint8_t(height);
 for(unsigned i=0;i<frames;++i){const size_t at=6+8*i;b[at+2]=uint8_t(width);b[at+3]=uint8_t(height);for(unsigned k=0;k<4;++k)b[at+4+k]=uint8_t(table>>(8*k));}
 for(unsigned y=0;y<height;++y){b[table+2*y]=uint8_t(2*height);b[table+2*y+1]=uint8_t((2*height)>>8);}
 std::copy(stream.begin(),stream.end(),b.begin()+table+2*height);return {b.begin(),b.end()};
}
static grp_t parse108(const a_vector<uint8_t>& b){return read_grp(data_loading::data_reader_le(b.data(),b.data()+b.size()));}
static void draw_check108(grp_t& grp,size_t index){
 auto r=raster108(grp.source_bytes105,index);const auto& frame=grp.frame_at105(index);
 check96(frame.offset==xy_t<size_t>(r.x,r.y)&&frame.size==xy_t<size_t>(r.w,r.h),"Declared geometry differs from exact raw header");
 // Real native palette compositor, clipped and mirrored. Expected output is
 // independently expanded from imported bytes, including opaque palette0.
 for(bool flip:{false,true})for(unsigned clip:{0u,1u,5u}){
  if(clip>=r.w||clip>=r.h)continue;const size_t pitch=r.w+16;std::vector<uint8_t> actual(pitch*(r.h+2)+64,231),expect=actual;
  bwgame::draw_frame(frame,flip,actual.data()+32+pitch,pitch,clip,clip,r.w,r.h);
  for(unsigned y=clip;y<r.h;++y)for(unsigned x=clip;x<r.w;++x){unsigned sx=flip?r.w-1-x:x;size_t at=y*r.w+sx;if(r.opaque[at])expect[32+pitch+y*pitch+x]=r.pixels[at];}
  check96(actual==expect,"Declared compositor pixels/clipping/flip differ from raw raster");++frameChecks108;
 }
 sprite_t sprite{};sprite.position={400,400};sprite.owner=0;image_t image{};image.sprite=&sprite;image.grp=&grp;image.frame_index=index;
 for(bool flip:{false,true}){image.flags=flip?image_t::flag_horizontally_flipped:0;xy pos=g_ui->get_image_map_position(&image);
  for(int y=-1;y<=int(r.h);++y)for(int x=-1;x<=int(r.w);++x){int rx=flip?int(grp.width)-2*int(r.x)-x:x;bool expected=raw_hit108(grp.source_bytes105,index,rx,y);
   check96(g_ui->image_has_data_at(&image,pos+xy(x,y))==expected,"Image hit test differs from pinned raw-RLE consumer");++hitChecks108;
  }
 }
}
static void synthetic108(const std::string& map){
 open105(map,1);for(unsigned f=0;f<4;++f)tick96();
 // Compare real compositor output separately from the classic hit convention.
 // Literal color bytes intentionally look like RLE commands to expose the old
 // missing payload advance. Include palette0, empty runs and exactEOF clipping.
 for(auto stream:std::vector<std::vector<uint8_t>>{{0x82,2,0,128,0x83,0x42,90},{2,128,255,0x83,0x42,0},{0x80,0x80,2,33,44,0x80,0x83,0x42,55}}){
  unsigned w=stream[0]==0x82?9:7;auto grp=parse108(fixture_grp108(1,w,3,stream));draw_check108(grp,0);
 }
 for(auto stream:std::vector<std::vector<uint8_t>>{{63,17,0},{0x7f,71},{0xff}}){auto grp=parse108(fixture_grp108(1,2,1,stream));draw_check108(grp,0);}
 auto grp=parse108(fixture_grp108(1,7,1,{2,128,255,0x83,0x42,0}));sprite_t sprite{};sprite.position={400,400};sprite.owner=0;image_t image{};image.sprite=&sprite;image.grp=&grp;image.frame_index=0;
 auto pos=g_ui->get_image_map_position(&image);auto hit=[&](int x){return g_ui->image_has_data_at(&image,pos+xy(x,0));};
 check96(hit(0)&&hit(2)&&!hit(3)&&!hit(5)&&hit(6),"Literal payload advance or historical run-end behavior differs");
 image.flags=image_t::flag_horizontally_flipped;pos=g_ui->get_image_map_position(&image);check96(!hit(0)&&hit(1),"Historical mirror boundary behavior changed");
 auto transparent=parse108(fixture_grp108(1,3,1,{0x81,0x42,9}));image.grp=&transparent;image.flags=0;pos=g_ui->get_image_map_position(&image);check96(!hit(0),"Leading transparent x=0 was treated as opaque");
 auto empty=parse108(fixture_grp108(1,1,1,{0x80,0x41,9}));image.grp=&empty;pos=g_ui->get_image_map_position(&image);check96(!hit(0),"Leading empty transparent x=0 convention changed");
 std::cout<<"PASS declared GRP independent raster/hit references, literal payloads, first opcode, run endpoints and mirror convention\n";
}
static void actual108(const std::string& map){
 open105(map,1);for(unsigned f=0;f<4;++f)tick96();auto& c=*g_campaign;auto* marine=find89(UnitTypes::Terran_Marine,0);auto* image=marine->sprite->main_image;
 const uint32_t address=c.eud95_pool_pointer(2,c.st.images_container,image)+0x18;const auto original=c.eud95_read(address);
 for(unsigned frame:{0u,17u}){
  c.eud95_write(address,frame<<16,0xffff0000u);check96(image->frame_index==frame,"EUD declared frame write did not commit");
  auto& grp=const_cast<grp_t&>(*image->grp);draw_check108(grp,frame);auto raw=raster108(grp.source_bytes105,frame);const auto before=world_bytes89();const auto hash=sync89();
  auto pos=g_ui->get_image_map_position(image);const bool flip=(image->flags&image_t::flag_horizontally_flipped)!=0;unsigned accepted=0,rejected=0;
  for(unsigned y=0;y<raw.h;++y)for(unsigned x=0;x<raw.w;++x){const xy point=pos+xy(x,y);const int rx=flip?int(grp.width)-2*int(raw.x)-int(x):int(x);
   const bool expected=raw_hit108(grp.source_bytes105,frame,rx,y)&&g_ui->is_in_bounds(point,g_ui->sprite_clickable_bounds(marine->sprite));
   check96(g_ui->unit_has_clickable_image_data_at(marine,point)==expected,"Real unit click consumer disagrees with source-backed classic hit test");expected?++accepted:++rejected;
  }
  check96(accepted&&rejected,"Real click test lacked both opaque and transparent points");pixels105();check96(sync89()==hash,"Click/render queries changed canonical hash");compare_world89(before,"Click/render queries changed saved state");
 }
 auto saved=net_save();const auto world=world_bytes89();const auto pixels=pixels105();c.eud95_write(address,0);net_restore(saved);compare_world89(world,"Declared-frame click fix changed save state");check96(pixels105()==pixels,"Declared-frame save/restore changed drawn pixels");
 // The loader relocates only declared pointer words. Undeclared nonempty data
 // is not admitted merely because treating its unrelocated word as a file
 // offset happens to produce bounded RLE. Zero-height105 remains separate.
 marine=find89(UnitTypes::Terran_Marine,0);auto* nuke=g_ui->create_image(g_ui->get_image_type(ImageTypes(318)),marine->sprite,{0,0},g_ui->image_order_top,nullptr);
 check96(nuke&&nuke->grp->frames.size()==26&&nuke->grp->source_bytes105.size()==290200,"Pinned negative NukeHit asset differs");
 const auto& bytes=nuke->grp->source_bytes105;check96(le32_108(bytes,6+1792*8+4)==126209&&!nuke->grp->has_frame105(1792),"Unrelocated nonempty header acquired unsupported source-relative semantics");
 const auto negativeWorld=world_bytes89();const auto negativeHash=sync89();const uint32_t nukeAddress=g_campaign->eud95_pool_pointer(2,g_ui->st.images_container,nuke)+0x18;
 check96(!g_campaign->eud105_write_image_frame105(nukeAddress,1792<<16),"Unproven resident pointer was admitted as source-relative pixel data");compare_world89(negativeWorld,"Rejected nonempty frame changed world");check96(sync89()==negativeHash&&nuke->frame_index<26,"Rejected nonempty frame changed live image/hash");
 std::cout<<"PASS real Marine declared frames, unit click consumer, public save/restore, and unrelocated nonempty-pointer rejection\n";
}
int main(int argc,char**argv){try{std::cout<<std::unitbuf;check96(argc==3,"Usage native-eud-graphics108 CORE FIXTURES");core89(argv[1]);const std::string dir=argv[2],old=dir+"/eud-image-frame105.scx";
 synthetic108(old);actual108(old);
 direct105(old);empty105(old);forged105(old);identity105(old);for(unsigned timing:{1u,2u}){recorded105(old,timing);recorded105(dir+"/eud-image-empty105.scx",timing,true);}
 close_game();std::cout<<"RESULT {\"passed\":true,\"checks\":"<<checks96<<",\"engineVersion\":"<<native_replay::ENGINE<<",\"newRenderCases\":"<<frameChecks108<<",\"rawHitComparisons\":"<<hitChecks108<<",\"realUnitClickConsumer\":true,\"unrelocatedPointerRejected\":true,\"retainedReplayFrames\":1600,\"retainedContinuationFrames\":544}\n";return 0;
}catch(const std::exception&e){std::cerr<<"FAIL after "<<checks96<<" checks: "<<e.what()<<'\n';return 1;}}
