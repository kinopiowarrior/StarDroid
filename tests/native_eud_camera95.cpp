// Logical EUD camera memory and presentation feedback regressions.
// The caller supplies an unchanged EUD map; controlled location mutations here
// exercise individual native operations separately from original-map gameplay.
#define main original_ums89_main
#include "native_ums_integration89.cpp"
#undef main

static int checks95=0,local95=0;
static void require95(bool pass,const char* why){++checks95;need89(pass,why);}
static void load95(const std::string& map) {
 close_game();open_archive(3,map);auto chk=read_asset(3,"staredit/scenario.chk");
 auto owners=owner_bytes89(chk,"OWNR"),side=owner_bytes89(chk,"SIDE");
 int races[8]{},controllers[8]{};local95=-1;
 for(int p=0;p<8;p++) {
  races[p]=side[p]<3?side[p]:1;
  if(owners[p]==6||owners[p]==2){controllers[p]=1;if(local95<0)local95=p;}
  else if(owners[p]==5||owners[p]==1)controllers[p]=2;
 }
 require95(local95>=0,"Camera fixture has no human slot");
 configured_init(640,480,local95,races,controllers,2,true,false,true,nullptr,false,false,true);
 require95(g_campaign&&g_ui->game_st.eud_enabled95,"Camera fixture lacks EUD runtime");
}
static void apply_pending95() {
 auto pending=std::move(g_ui->outgoing);g_ui->outgoing.clear();
 if(!pending.empty())g_ui->apply_commands(local95,pending.data(),pending.size());
}

static xy display95(xy center) {
 return {std::max(0,std::min(center.x-int(g_ui->view_width)/2,int(g_ui->game_st.map_width)-int(g_ui->view_width))),
         std::max(0,std::min(center.y-int(g_ui->camera_height())/2,int(g_ui->game_st.map_height)-int(g_ui->camera_height())))};
}
static void camera95(const std::string& map) {
 load95(map);g_ui->outgoing.clear();
 const auto original=g_ui->st.locations.back();const int location=int(g_ui->st.locations.size());
 for(auto size:{xy(320,240),xy(640,480),xy(1280,960),xy(1920,1080),xy(3000,1600)}) {
  openbw_resize(size.x,size.y);command(21,size.y/5,0,0,0);
  for(auto center:{xy(0,0),xy(1952,96),xy(2048,2048),xy(1024,1024),xy(641,417)}) {
   g_ui->st.locations.back().area={center,center};trigger::action action{};action.type=10;action.location=location;
   const auto before=g_ui->screen_pos;const auto local=g_ui->st.eud_cameras95[local95];
   const int other=(local95+1)%8;g_campaign->on_scenario_action(other,action);
   require95(g_ui->screen_pos==before&&g_ui->st.eud_cameras95[local95]==local,"Another owner's CenterView moved the local camera");
   require95(g_ui->st.eud_cameras95[other]==g_campaign->eud95_classic_camera95(center),"Remote CenterView omitted canonical camera state");
   g_campaign->on_scenario_action(local95,action);
   const auto canonical=g_ui->st.eud_cameras95[local95];
   require95(canonical==g_campaign->eud95_classic_camera95(center),"CenterView did not update canonical camera immediately");
   require95(g_ui->screen_pos==display95(center),"CenterView changed physical centering behavior");
   auto pending=g_ui->outgoing;collect_eud_camera95();
   require95(g_ui->outgoing==pending&&g_ui->st.eud_cameras95[local95]==canonical,"Clamped authored camera fed back as player movement");
   openbw_resize(size.x+16,size.y+8);command(21,(size.y+8)/5,0,0,0);collect_eud_camera95();
   require95(g_ui->outgoing==pending&&g_ui->st.eud_cameras95[local95]==canonical,"Viewport resize changed logical EUD camera");
   openbw_resize(size.x,size.y);command(21,size.y/5,0,0,0);collect_eud_camera95();
   require95(g_ui->outgoing==pending,"Restoring zoom generated a camera command");
  }
 }
 g_ui->st.locations.back()=original;
 openbw_resize(640,480);command(21,80,0,0,0);g_ui->screen_pos={500,600};g_campaign->eud95_camera_baseline_valid=false;
 collect_eud_camera95();apply_pending95();
 require95(g_ui->st.eud_cameras95[local95]==xy(496,600),"First camera snapshot does not use classic aligned view center");
 openbw_pan(16,8);collect_eud_camera95();apply_pending95();
 require95(g_ui->st.eud_cameras95[local95]==xy(512,608),"Physical pan did not produce aligned logical camera input");
 g_ui->st.eud95.owner=local95;
 const auto originalCamera=g_ui->st.eud_cameras95[local95],originalView=g_ui->screen_pos;
 g_campaign->eud95_write(0x628448u,0xdeadbeefu);
 require95(g_campaign->eud95_read(0x628448u)==0xdeadbeefu&&g_ui->screen_pos==originalView,"Temporary camera bit-reader write changed display or lost raw bits");
 g_campaign->eud95_write(0x628448u,uint32_t(originalCamera.x));g_campaign->eud95_finish_camera95(local95);
 require95(g_ui->screen_pos==originalView&&g_ui->st.eud_cameras95[local95]==originalCamera,"Restored destructive camera read moved the view");
 g_campaign->eud95_write(0x628448u,123);g_campaign->eud95_write(0x628470u,456);
 require95(g_ui->screen_pos==originalView,"Camera halves displayed before the trigger pass completed");
 g_campaign->eud95_finish_camera95(local95);
 require95(g_ui->st.eud_cameras95[local95]==xy(123,456)&&g_ui->screen_pos==display95(xy(443,656)),"Camera memory writes were rounded or failed to project");
 auto pending=g_ui->outgoing;collect_eud_camera95();require95(g_ui->outgoing==pending,"Written camera memory fed back into input");
 g_campaign->eud95_write(0x628448u,0x3400,0xff00);g_campaign->eud95_finish_camera95(local95);
 require95(g_campaign->eud95_read(0x628448u)==0x347b,"Masked camera memory write changed outside bits");
 g_campaign->eud95_write(0x628448u,0xffffffffu);bool rejected=false;
 try{g_campaign->eud95_finish_camera95(local95);}catch(const std::runtime_error&){rejected=true;}
 require95(rejected,"Invalid persistent camera coordinate was silently admitted");
 g_ui->st.eud_cameras95[local95]=originalCamera;g_campaign->eud95_camera_dirty.fill(false);g_campaign->eud95_project_camera95(local95);
 std::cout<<"PASS "<<checks95<<" logical EUD camera checks: five viewports, map edges, same-pass owners, resize feedback, aligned input, raw/masked writes and restored destructive reads\n";
}
#ifndef EUD_CAMERA95_NO_MAIN
int main(int argc,char** argv){try{
 require95(argc==3,"Usage: native-eud-camera95 CORE EUD_MAP");core89(argv[1]);camera95(argv[2]);close_game();return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
#endif
