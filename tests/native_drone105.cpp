#define main drone105_retained_integration_main
#include "native_ums_integration89.cpp"
#undef main
static_assert(native_replay::ENGINE==105,"Drone evidence requires ENGINE105");
static unsigned checks105=0,saveFrames105=0,replayFrames105=0;
static void need105(bool b,const char*why){++checks105;need89(b,why);}
static void load105(const std::string& file,int viewer=0,unsigned timing=1){
 close_game();open_archive(3,file);int races[8]={1,1,1,1,1,1,1,1},controllers[8]={1,1,0,0,0,0,0,0};
 configured_init(640,480,viewer,races,controllers,0,true,false,true,nullptr,false,false,true,nullptr,nullptr,0,timing,24);
}
static void tick105(){if(g_ui->st.current_frame%native_network_turn_frames97==0){std::array<std::vector<uint8_t>,8> batch;net_apply_all(batch);}net_step();}
static void direct105(const std::string& file){
 load105(file);auto& c=*g_campaign;c.st.trigger_timer=1000000;
 for(auto type:{UnitTypes::Terran_Marine,UnitTypes::Zerg_Mutalisk}) {
  auto* u=find89(type,0);need105(u&&u->sprite,"Missing mismatch fixture unit");const auto id=c.get_unit_id(u);const xy pos=u->sprite->position;
  c.set_unit_order(u,c.get_order_type(Orders::DroneBuild),xy(0,0));c.queue_order_back(u,c.get_order_type(Orders::Move),pos+xy(128,0));
  c.u_set_status_flag(u,unit_t::status_flag_order_not_interruptible);c.u_set_status_flag(u,unit_t::status_flag_no_collide);
  auto* shadow=&u->sprite->images.back();const bool hasShadow=shadow->modifier==10;if(hasShadow){shadow->offset.y=0;shadow->flags&=~image_t::flag_redraw;}
  const auto minerals=c.st.current_minerals[0],gas=c.st.current_gas[0];const auto live=count89(type,0);auto saved=net_save();
  c.order_DroneBuild(u);need105(u->order_type->id==Orders::ResetCollision&&u->build_queue.empty(),"Nonworker empty queue did not enter ResetCollision");
  need105(std::distance(u->order_queue.begin(),u->order_queue.end())==1&&u->order_queue.front().order_type->id==Orders::Move&&u->order_queue.front().target.position==pos+xy(128,0),"Mismatch replaced following order list");
  need105(c.st.current_minerals[0]==minerals&&c.st.current_gas[0]==gas&&count89(type,0)==live,"Mismatch changed resources/unit ownership");
  if(hasShadow)need105(shadow->offset.y==7&&(shadow->flags&image_t::flag_redraw),"Mismatch did not restore/redraw shadow offset");
  auto after=world_bytes89();net_restore(saved);u=g_campaign->get_unit(id);g_campaign->order_DroneBuild(u);compare_world89(after,"Mismatch cleanup differs after saved state");
  g_campaign->order_ResetCollision(u);need105(!g_campaign->u_no_collide(u)&&u->order_type->id==Orders::Move,"ResetCollision did not restore native collision and following order");
 }
 // A nonempty reservation is also untouched by the early branch, including
 // non-building IDs that the old cancel path would have refunded.
 auto* u=find89(UnitTypes::Terran_Marine,0);u->build_queue.push_back(c.get_unit_type(UnitTypes::Terran_Marine));const auto minerals=c.st.current_minerals[0];
 c.set_unit_order(u,c.get_order_type(Orders::DroneBuild),xy(0,0));c.order_DroneBuild(u);need105(u->build_queue.size()==1&&c.st.current_minerals[0]==minerals,"Mismatch canceled/refunded untouched reservation");u->build_queue.clear();
 u->order_type=c.get_order_type(Orders::DroneBuild);u->order_target.pos=u->sprite->position;bool rejected=false;try{c.order_DroneBuild(u);}catch(const std::exception&){rejected=true;}need105(rejected,"At-target missing queue silently admitted");
 std::cout<<"PASS mismatch nonworkers, empty/nonempty queue, collision, order list, resources, shadow and saved cleanup\n";
}
static void normal105(const std::string& file){
 load105(file);auto& c=*g_campaign;c.st.trigger_timer=1000000;c.st.current_minerals[0]=10000;c.st.current_gas[0]=10000;
 auto* u=c.create_initial_unit(c.get_unit_type(UnitTypes::Zerg_Drone),xy(768,768),0);need105(u,"Drone creation failed");const auto* hatch=c.get_unit_type(UnitTypes::Zerg_Hatchery);xy pos{};bool found=false;
 for(int y=4;y<56&&!found;++y)for(int x=4;x<56&&!found;++x){xy candidate=xy(x*32,y*32)+hatch->placement_size/2;if(c.can_place_building(u,0,hatch,candidate,true,true)){pos=candidate;found=true;}}
 need105(found,"No normal Hatchery site");c.move_unit(u,pos);u->build_queue.push_back(hatch);c.set_unit_order(u,c.get_order_type(Orders::DroneBuild),pos);const auto minerals=c.st.current_minerals[0];
 c.order_DroneBuild(u);need105(c.unit_is(u,UnitTypes::Zerg_Hatchery)&&!c.u_completed(u)&&u->order_type->id==Orders::IncompleteMorphing&&c.st.current_minerals[0]==minerals-hatch->mineral_cost,"Valid at-target DroneBuild did not begin native morph/cost");
 for(unsigned i=0;i<2400&&!c.u_completed(u);++i)tick105();need105(c.u_completed(u)&&c.unit_is(u,UnitTypes::Zerg_Hatchery),"Normal DroneBuild did not finish a real Hatchery");
 std::cout<<"PASS normal at-target paid DroneBuild completes real Hatchery\n";
}
static std::vector<uint64_t> replay105(const std::string& file,int viewer,unsigned timing){
 load105(file,viewer,timing);std::vector<uint64_t> hashes;std::vector<uint8_t> saved;bool sawReset=false;
 for(unsigned i=0;i<160;++i){tick105();hashes.push_back(sync89());auto* marine=find89(UnitTypes::Terran_Marine,0);sawReset|=marine->order_type->id==Orders::ResetCollision;if(i==3)saved=net_save();}
 auto* marine=find89(UnitTypes::Terran_Marine,0);need105(sawReset&&marine->build_queue.empty()&&!g_campaign->u_no_collide(marine)&&!g_campaign->unit_dying(marine),"Authored DroneBuild trigger did not complete live cleanup");
 auto expected=world_bytes89();auto replay=native_replay::save();net_restore(saved);for(unsigned i=4;i<160;++i){tick105();need105(sync89()==hashes[i],"Drone save continuation differs");++saveFrames105;}compare_world89(expected,"Drone saved final world differs");
 native_replay::open(replay.data(),replay.size());for(unsigned i=0;i<160;++i){native_step();need105(sync89()==hashes[i],"Drone replay frame differs");++replayFrames105;}compare_world89(expected,"Drone replay final world differs");return hashes;
}
int main(int argc,char**argv){try{std::cout.setf(std::ios::unitbuf);need105(argc==3,"Usage DATA FIXTURES");core89(argv[1]);std::string map=std::string(argv[2])+"/drone105-order-mismatch.scx";direct105(map);normal105(map);for(unsigned timing:{1u,2u}){auto a=replay105(map,0,timing),b=replay105(map,1,timing);need105(a==b,"Viewer changed Drone cleanup");}std::cout<<"RESULT {\"engineVersion\":105,\"checks\":"<<checks105<<",\"saveFrames\":"<<saveFrames105<<",\"replayFrames\":"<<replayFrames105<<",\"passed\":true}\n";return 0;}catch(const std::exception&ex){std::cerr<<"FAIL: "<<ex.what()<<'\n';return 1;}}
