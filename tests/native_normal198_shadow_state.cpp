// Real simulation timeline plus bounded draw-anchor guards. Caller-owned art
// stays outside the source tree. Real GLES pixels have a separate gate.
#define main retained_normal197_burrow_main
#include "native_normal197_burrow.cpp"
#undef main
#include <map>
#ifndef NORMAL198_EXPECT_FIXED
#define NORMAL198_EXPECT_FIXED 1
#endif
static uint64_t hash198(const void* data,size_t n,uint64_t h=1469598103934665603ull){auto*p=static_cast<const uint8_t*>(data);while(n--)h=(h^*p++)*1099511628211ull;return h;}
static void add198(uint64_t& h,uint64_t n){h=hash198(&n,sizeof(n),h);}
struct Record198:hd::SceneSink {
 hd::Pose pose;int x=0,y=0;bool flipped=false;unsigned draws=0;
 bool begin(uint8_t*,size_t,int,int,int,const uint8_t*,bool enabled)override{return enabled;}
 void retire(size_t,size_t)override{}void underlay(size_t,size_t)override{}
 bool draw(const hd::Pose&p,int a,int b,bool f,const uint8_t*,bool,const hd::DrawOptions&,const hd::LightingFrame*)override{pose=p;x=a;y=b;flipped=f;++draws;return true;}
 void begin_fog()override{}void fog(int,int,unsigned)override{}void end_fog(const uint8_t*)override{}void flush()override{}
 bool sync_indexed(int,int,int,int,const hd::Palette&)override{return true;}void rgba_rect(int,int,int,int,uint32_t)override{}
};
static Record198 draw198(image_t image){
 auto&c=*g_ui;Record198 result;std::vector<uint8_t> indexed(W*H,64);
 c.hd2_palette.prepare(c.tileset_img.wpe.data());hd::SceneScope scene(&result);
 c.hd2_details.begin(true,indexed.data(),W,W,H,H,c.tileset_img.wpe.data());
 need(c.draw_hd2_image(&image,indexed.data(),W,0,nullptr),"HD draw unexpectedly declined");
 c.hd2_details.finish_gpu();c.hd2_details.release();need(result.draws==1,"Missing recorded HD draw");return result;
}
static image_t image198(unit_t*u,unsigned id,unsigned frame){
 image_t image=*u->sprite->main_image;image.image_type=g_ui->get_image_type(ImageTypes(id));image.grp=g_ui->global_st.image_grp[id];
 image.frame_index=frame;image.flags&=~(image_t::flag_hidden|image_t::flag_horizontally_flipped|image_t::flag_y_frozen);
 image.modifier=id==423?0:10;image.offset={};return image;
}
static uint64_t raster198(image_t image){
 auto&c=*g_ui;std::vector<uint8_t> indexed(W*H,64),classic(W*H*4),out(W*H*16);
 c.hd2_palette.prepare(c.tileset_img.wpe.data());hd::SceneScope scene(nullptr);
 c.hd2_details.begin(true,indexed.data(),W,W,H,H,c.tileset_img.wpe.data());
 {hd::ObserveFrame observe(&c.hd2_details);c.draw_image(&image,indexed.data(),W,0);}
 for(size_t i=0;i<indexed.size();++i)std::memcpy(classic.data()+i*4,c.tileset_img.wpe.data()+size_t(indexed[i])*4,4);
 c.hd2_details.present(out.data(),W*8,classic.data(),W*4,W,H,2);c.hd2_details.release();return hash198(out.data(),out.size());
}
int main(int argc,char**argv){try{
 need(argc==3,"Usage: shadow_state198 CLASSIC_DATA HD_PACK");
 for(int i=0;i<3;++i)open_archive(i,std::string(argv[1])+(i==0?"/StarDat.mpq":i==1?"/BrooDat.mpq":"/patch_rt.mpq"));
 open_archive(3,"app/src/main/assets/native/weave.scx");int races[8]={0,0},slots[8]={1,2};configured_init(W,H,0,races,slots,3,true,false,false);
 auto pack=hd::read_pack(argv[2]);std::atomic_store(&hd::active_pack,std::shared_ptr<const hd::Pack>(pack));hd::async_render159=false;
 auto&c=*g_ui;std::vector<unit_t*>units;
 for(auto type:{UnitTypes::Zerg_Drone,UnitTypes::Zerg_Zergling,UnitTypes::Zerg_Hydralisk,UnitTypes::Zerg_Defiler,UnitTypes::Zerg_Infested_Terran,UnitTypes::Zerg_Lurker}){auto*u=create197(type);need(u,"Fixture spawn failed");units.push_back(u);c.issue_order(u,false,c.get_order_type(Orders::Burrowing),{});}
 unsigned legacy=0;for(const auto range:std::vector<std::array<unsigned,3>>{{9,136,237},{14,272,288},{18,374,390},{30,280,296},{922,408,424}}){
  auto anim=hd::map_animation(pack->root.fd,hd::bodies[range[0]].filename);need(bool(anim),"Missing authored shadow");
  for(unsigned frame=range[1];frame<=range[2];++frame){const auto&raw=anim->frames().at(frame);const auto&sd=c.global_st.image_grp[range[0]]->frame_at105(frame);
   need(raw.flags==8&&raw.x_off==int(sd.offset.x)&&raw.y_off==int(sd.offset.y)&&raw.width==unsigned(sd.size.x)*4&&raw.height==unsigned(sd.size.y)*4,"Authored legacy shadow geometry does not match original GRP");++legacy;}}
 uint64_t timeline=1469598103934665603ull,world=timeline;unsigned attachedDust=0,independentDust=0,visibleLegacy=0,heldTicks=0;
 for(int tick=0;tick<1000;++tick){
  if(tick==500)for(auto*u:units)c.unburrow_unit(u);
  if(tick==700)for(auto*u:units)c.issue_order(u,false,c.get_order_type(Orders::Burrowing),{});
  native_step();add198(timeline,c.st.current_frame);
  const bool held=(tick>=60&&tick<500)||tick>=800;if(held)++heldTicks;
  for(auto*u:units){need(u->sprite,"Fixture unit lost its sprite");if(held)need(c.u_burrowed(u),"Held burrow order changed");if(tick>=580&&tick<700)need(!c.u_burrowed(u),"Unburrow did not finish");
   add198(timeline,unsigned(u->unit_type->id));add198(timeline,unsigned(u->order_type->id));add198(timeline,c.u_burrowed(u));
   for(auto*im:ptr(u->sprite->images)){add198(timeline,unsigned(im->image_type->id));add198(timeline,im->frame_index);add198(timeline,im->flags);add198(timeline,im->modifier);add198(timeline,unsigned(c.get_image_center_map_position(im).x));add198(timeline,unsigned(c.get_image_center_map_position(im).y));
    if(unsigned(im->image_type->id)==423)++attachedDust;
    if(im->modifier==10){if(held)need(c.i_flag(im,image_t::flag_hidden),"Settled burrow exposed a shadow");if(!c.i_flag(im,image_t::flag_hidden)){auto anim=hd::map_animation(pack->root.fd,hd::bodies[unsigned(im->image_type->id)].filename);if(anim&&anim->frames().at(im->frame_index).flags==8)++visibleLegacy;}}}
  }
  for(const auto&line:c.st.sprites_on_tile_line)for(auto*sp:ptr(line)){bool member=false;for(auto*u:units)member|=u->sprite==sp;if(member)continue;for(auto*im:ptr(sp->images))if(unsigned(im->image_type->id)==423){++independentDust;add198(timeline,im->frame_index);add198(timeline,sp->position.x);add198(timeline,sp->position.y);}}
  if(tick<60 || (tick>=495&&tick<560) || (tick>=695&&tick<760) || tick%25==0){const auto bytes=world197();world=hash198(bytes.data(),bytes.size(),world);}
 }
 need(legacy==170&&visibleLegacy>0&&attachedDust>0&&heldTicks==640,"Incomplete real transition coverage");
 auto*drone=units[0];c.screen_pos=drone->position-xy{W/2,H/2};image_t target=image198(drone,18,387);
 const auto art=pack->get(18,387,false);need(bool(art),"Missing authored Drone shadow");const auto stored=art->poses[0];
 unsigned anchorCases=0;
 for(bool mirror:{false,true})for(bool frozen:{false,true}){auto im=target;if(mirror)im.flags|=image_t::flag_horizontally_flipped;if(frozen){im.flags|=image_t::flag_y_frozen;im.frozen_y_value=drone->position.y+19;}
  const auto actual=draw198(im);const auto classic=(c.get_image_map_position(&im)-c.screen_pos)*2;
  const int left=actual.x*2+(mirror?-actual.pose.left-actual.pose.width:actual.pose.left),top=actual.y*2+actual.pose.top;
  need(NORMAL198_EXPECT_FIXED?(left==classic.x&&top==classic.y):(left!=classic.x||top!=classic.y),"Unexpected legacy shadow anchor");++anchorCases;}
 need(art->poses[0].left==stored.left&&art->poses[0].top==stored.top&&art->poses[0].gpu_identity==stored.gpu_identity,"Draw mutated cached pose");
 unsigned negative=0;
#if NORMAL198_EXPECT_FIXED
 auto reject=[&](image_t im,auto mutation){const uint32_t key=uint32_t(pack->source[unsigned(im.image_type->id)]*1024+im.frame_index);auto original=pack->get(unsigned(im.image_type->id),im.frame_index,false);need(bool(original),"Missing guard fixture frame");auto altered=std::make_shared<hd::Sprite>(*original);
  const auto&sd=im.grp->frame_at105(im.frame_index);altered->source_frame198.flags=8;altered->source_frame198.x_off=int(sd.offset.x);altered->source_frame198.y_off=int(sd.offset.y);altered->source_frame198.width=unsigned(sd.size.x)*4;altered->source_frame198.height=unsigned(sd.size.y)*4;
  altered->poses[0].left=-123;altered->poses[0].top=-117;altered->poses[0].width=int(sd.size.x)*2;altered->poses[0].height=int(sd.size.y)*2;mutation(*altered);
  pack->cache.at(key).sprite=altered;const auto drawn=draw198(im);pack->cache.at(key).sprite=original;
  need(drawn.pose.left==-123&&drawn.pose.top==-117,"Anchor guard changed unrelated artwork");++negative;};
 reject(target,[](hd::Sprite&s){s.source_frame198.flags=9;});reject(target,[](hd::Sprite&s){++s.source_frame198.x_off;});reject(target,[](hd::Sprite&s){++s.source_frame198.y_off;});
 reject(target,[](hd::Sprite&s){s.source_frame198.width+=4;});reject(target,[](hd::Sprite&s){s.source_frame198.height+=4;});reject(target,[](hd::Sprite&s){++s.poses[0].width;});reject(target,[](hd::Sprite&s){++s.poses[0].height;});
 auto nonshadow=target;nonshadow.modifier=0;reject(nonshadow,[](hd::Sprite&){});
 reject(image198(drone,9,135),[](hd::Sprite&){});reject(image198(drone,55,284),[](hd::Sprite&){});
#endif
 std::cout<<"RESULT {\"passed\":true,\"ticks\":1000,\"legacyFrames\":"<<legacy<<",\"visibleLegacyTransitionImages\":"<<visibleLegacy<<",\"attachedDustImages\":"<<attachedDust<<",\"independentDustImages\":"<<independentDust<<",\"heldTicks\":"<<heldTicks<<",\"timelineHash\":\""<<timeline<<"\",\"worldHash\":\""<<world<<"\",\"anchorCases\":"<<anchorCases<<",\"negativeGuards\":"<<negative<<",\"ordinaryShadowHash\":\""<<raster198(image198(drone,18,13))<<"\",\"zerglingShadowHash\":\""<<raster198(image198(drone,55,284))<<"\",\"dustHash\":\""<<raster198(image198(drone,423,0))<<"\"}\n";
 return 0;
}catch(const std::exception&e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
