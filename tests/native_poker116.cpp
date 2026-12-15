// Reproduce the original Poker slot failure. A seeded run is isolation only;
// it must never be counted as acceptance of the unchanged map.
#define main retained_ums89_main
#include "native_ums_integration89.cpp"
#undef main
#include <algorithm>
static_assert(native_replay::ENGINE==116,"Poker diagnosis requires engine116");

static unit_t* token116(uint32_t id=0) {
 for(auto* u:ptr(g_ui->st.player_units[0])) {
  if(g_ui->unit_dying(u)||!g_ui->unit_is(u,UnitTypes::Zerg_Drone))continue;
  if(id ? g_ui->get_unit_id(u).raw_value==id : g_ui->u_invincible(u)&&u->position==xy(2512,3312))return u;
 }
 return nullptr;
}
static std::vector<unit_t*> reels116() {
 std::vector<unit_t*> out;for(auto*u:ptr(g_ui->st.player_units[0]))
  if(!g_ui->unit_dying(u)&&g_ui->unit_is(u,UnitTypes::Protoss_Reaver)&&u->position.x<500&&u->position.y>3400)out.push_back(u);
 return out;
}
static int region116(int x0,int y0,int x1,int y1) {
 int count=0;for(int p=0;p<12;++p)for(auto*u:ptr(g_ui->st.player_units[p]))
  if(!g_ui->unit_dying(u)&&u->position.x>=x0&&u->position.x<=x1&&u->position.y>=y0&&u->position.y<=y1)++count;
 return count;
}
static std::string text116() {
 std::string text;const auto& bytes=g_ui->st.eud95.text_bytes96[0];
 for(int row=0;row<13;++row){const char* p=(const char*)bytes.data()+row*218;text.append(p,strnlen(p,218));text+='\n';}
 return text;
}
static std::string visible_text116(const std::string& raw) {
 // Native text keeps inline StarCraft colors (e.g. Slots\x1e:). Strip only
 // formatting controls for assertions; never modify the map's text memory.
 std::string out;for(unsigned char c:raw)if(c>=32||c=='\n'||c=='\r'||c=='\t')out+=char(c);return out;
}
static std::string hex116(const std::string& raw) {
 static constexpr char digits[]="0123456789abcdef";std::string out;
 for(unsigned char c:raw){out+=digits[c>>4];out+=digits[c&15];}return out;
}
static void move116(unit_t*u,xy pos) {
 need89(u,"Requested input actor is missing");uint32_t id=g_ui->get_unit_id(u).raw_value;
 g_ui->cmds.select(&id,1);g_ui->cmds.order(Orders::Move,pos,0,false);
 std::cout<<"INPUT frame="<<g_ui->st.current_frame<<" actor="<<id<<" move="<<pos.x<<","<<pos.y<<"\n";
}
static void click_scarab116(unit_t*u) {
 need89(u&&!g_ui->us_hidden(u),"Scarab control is missing or hidden");
 auto& c=*g_ui;c.current_selection_clear();c.current_selection_add(u);c.menu=0;c.refresh_card();int slot=-1;
 for(unsigned i=0;i<c.card.size();++i)if(c.card[i].act==play_ui::C_FIGHTER){need89(c.card[i].enabled,"Native Scarab button is disabled");slot=int(i);}
 need89(slot>=0,"Native Scarab button is absent");need89(c.run_command(0,slot),"Native Scarab button did not accept input");
 std::cout<<"SCARAB_INPUT frame="<<c.st.current_frame<<" actor="<<c.get_unit_id(u).raw_value<<" position="<<u->position.x<<","<<u->position.y<<"\n";
}
static std::vector<uint8_t> capture116(const std::string& name,xy pos,int fog) {
 auto& c=*g_ui;const auto savedPos=c.screen_pos;const auto savedFog=c.fog_player;c.screen_pos=pos;c.fog_player=fog;
 const auto path=name+".ppm";setenv("UMS89_CAPTURE",path.c_str(),1);capture89();
 auto* begin=openbw_framebuffer();std::vector<uint8_t> result(begin,begin+4*openbw_framebuffer_width()*openbw_framebuffer_height());
 c.screen_pos=savedPos;c.fog_player=savedFog;return result;
}
static void black116() {
 auto& c=*g_ui;need89(c.game_st.map_tile_width==128&&c.game_st.tileset_index==6,"Unexpected original Poker terrain");
 const size_t tile=103*128+10;const auto raw=c.game_st.gfx_tiles.at(tile);
 need89(raw.raw_value==102&&c.resolve_terrain_tile(raw).raw_value==102,"Authored void tile was replaced");
 need89(c.game_st.cv5.at(6).mega_tile_index[6]==0&&(c.st.tiles_mega_tile_index.at(tile)&32767)==0,"Void tile no longer resolves to classic megatile0");
 for(auto f:c.game_st.vf4.at(0).flags)need89(f==0,"Authored void became walkable");
 for(auto i:c.tileset_img.vx4.at(0).images)need89(i==0,"Void megatile has nonzero source art");
 for(auto p:c.tileset_img.vr4.at(0).bitmap)need89(p==0,"Void minitile is not palette0");
 need89(c.tileset_img.wpe[0]==0&&c.tileset_img.wpe[1]==0&&c.tileset_img.wpe[2]==0,"Caller palette0 is not black");
 const auto view=capture116("original-void-full-500",xy(0,3300),-1);const size_t sample=(10*640+320)*4;
 need89(view.at(sample)==0&&view.at(sample+1)==0&&view.at(sample+2)==0,"Authored null tile is not black in native full-view framebuffer");
 std::cout<<"TERRAIN raw=102 cv5Group=6 variant=6 megatile=0 vf4=0 vx4=0 vr4=0 paletteRGB=0,0,0\n";
}
static void fog116() {
 const auto normal=capture116("original-fog-normal-500",xy(768,3072),0);
 const auto full=capture116("original-fog-full-500",xy(768,3072),-1);int revealed=0;
 for(int y=80;y<250;++y)for(int x=100;x<500;++x){const size_t p=(y*640+x)*4;
  if(normal[p]==0&&normal[p+1]==0&&normal[p+2]==0&&(full[p]||full[p+1]||full[p+2]))++revealed;
 }
 need89(revealed>500,"Fog comparison did not reveal the right-hand terrain");std::cout<<"FOG newlyVisiblePixels="<<revealed<<"\n";
}
int main(int argc,char**argv){try{
 std::cout<<std::unitbuf;need89(argc==7,"Usage CORE MAP TIMING MODE PURCHASE FRAMES");
 const int timing=std::atoi(argv[3]),purchase=std::atoi(argv[5]),frames=std::atoi(argv[6]);const std::string mode=argv[4];
 const bool network=mode=="network",manual=mode=="manual"||mode=="manual64",seed=mode=="seed",expanded=mode=="manual64";
 need89(mode=="auto"||network||manual||seed,"Unknown probe mode");core89(argv[1]);open_archive(3,argv[2]);
 auto chk=read_asset(3,"staredit/scenario.chk");auto own=owner_bytes89(chk,"OWNR"),side=owner_bytes89(chk,"SIDE");int races[8]{},controllers[8]{};
 for(int p=0;p<8;++p){races[p]=side[p]<3?side[p]:1;controllers[p]=(own[p]==6||own[p]==2)?(p==0?1:0):(own[p]==5||own[p]==1?2:0);}
 configured_init(640,480,0,races,controllers,2,true,false,network,nullptr,false,false,true,nullptr,nullptr,0,unsigned(timing),24,expanded?2:0);
 need89(g_campaign&&g_ui->game_st.eud_enabled95&&!g_campaign->melee_ai,"Probe requires original strict EUD UMS");
 uint32_t actor=0;bool entered=false,black=false,fog=false,paid=false;int manualButtons=0,scarabs=0,reels=0,pools=0,display=0,entryFrame=-1,payoutFrame=-1,tokenRemovedFrame=-1;std::string payout,payoutRaw;
 for(int f=0;f<frames&&!g_ui->outcome;++f){
  if(f==540){unit_t* control=nullptr;for(auto*u:ptr(g_ui->st.player_units[0]))if(!g_ui->unit_dying(u)&&g_ui->unit_is(u,UnitTypes::Protoss_Reaver)&&u->position==xy(1760,1536))control=u;click_scarab116(control);}
  if(f==purchase){auto*u=token116();need89(u,"Original solo reward Token missing");actor=g_ui->get_unit_id(u).raw_value;move116(u,xy(2288,2856));}
  if(manual&&f==purchase+100){g_ui->screen_pos=xy(0,3300);std::cout<<"PAN frame="<<f<<" position=0,3300\n";}
  if(manual&&f==purchase+120){auto controls=reels116();need89(controls.size()==3,"Manual stop requires three Reavers");for(auto*u:controls){click_scarab116(u);++manualButtons;}}
  if(seed&&f==purchase+130){
   // Isolation only. Type42 appears in the actual loc13 three-card evaluator;
   // owner5 is one of the original main deck's owners. This is not map input.
   for(int loc:{183,252,212}){const auto& r=g_ui->st.locations.at(loc-1).area;const xy pos=(r.from+r.to)/2;
    auto*u=g_ui->trigger_create_unit(g_ui->get_unit_type(UnitTypes::Zerg_Overlord),pos,5);need89(u,"Diagnostic pool allocation failed");
    std::cout<<"DIAGNOSTIC_SEED frame="<<f<<" location="<<loc<<" type=42 owner=5 id="<<g_ui->get_unit_id(u).raw_value<<" pos="<<u->position.x<<","<<u->position.y<<"\n";
   }
  }
  if(network){collect_eud_camera95();if(f%4==0){std::array<std::vector<uint8_t>,8> batch;batch[0].assign(g_ui->outgoing.begin(),g_ui->outgoing.end());g_ui->outgoing.clear();net_apply_all(batch);}net_step();}else native_step();
  const int frame=g_ui->st.current_frame;
  if(frame==500){black116();black=true;fog116();fog=true;capture116("original-main-controls-500",xy(1256,1312),0);}
  if(actor){if(auto*u=token116(actor)){const bool inside=u->position.x<400&&u->position.y>3300&&u->position.y<3400;if(inside&&entryFrame<0)entryFrame=frame;entered=entered||inside;if(frame%60==0)std::cout<<"TOKEN frame="<<frame<<" id="<<actor<<" pos="<<u->position.x<<","<<u->position.y<<" order="<<int(u->order_type->id)<<"\n";}else if(tokenRemovedFrame<0)tokenRemovedFrame=frame;}
  if(frame>=purchase){reels=std::max(reels,int(reels116().size()));pools=std::max(pools,region116(408,3544,600,3640));display=std::max(display,region116(88,3416,360,3496));scarabs=std::max(scarabs,count89(UnitTypes::Protoss_Scarab,0));}
  const auto rawText=text116(),text=visible_text116(rawText);if(text.find("Slots:")!=std::string::npos){if(!paid){payoutFrame=frame;payoutRaw=rawText;std::cout<<"PAYOUT frame="<<frame<<" text="<<json89(text)<<" rawHex="<<hex116(rawText)<<"\n";}paid=true;payout=text;}
  if(frame==purchase+110||frame==purchase+240||frame==purchase+600||(seed&&(frame==purchase+140||frame==purchase+180))){const auto name=std::string(seed?"diagnostic-seeded-":"original-")+std::to_string(frame);capture116(name+"-normal",xy(0,3300),0);capture116(name+"-full",xy(0,3300),-1);}
 }
 need89(g_ui->st.current_frame==frames&&!g_ui->outcome,"Map stopped before diagnostic window ended");
 need89(actor&&entered&&reels==3,"Original ordinary input did not reach slot controls");
 need89(!manual||(manualButtons==3&&scarabs>=3),"Manual Scarab inputs did not execute");
 need89(g_ui->st.eud95.recovered109==0&&g_campaign->ai_error.empty(),"Probe required error recovery");
 need89(g_ui->eud96_graphics_fallbacks96==0,"Probe used unsupported graphics fallback");
 auto* remaining=token116(actor);const bool completed=paid&&!remaining;const bool resolved=!seed&&completed;
 // The third card and all three removals can occur in one trigger pass, so the
 // frame boundary sees at most two cards. The authored exact-three evaluator
 // supplies the stronger payout proof. No reward is injected; the only injected
 // state is the three diagnostic pool units, never cards at display location13.
 need89(!seed||(completed&&pools==3&&display>=2&&payout.find("Slots: Triple 7 Flush JACKPOT!")!=std::string::npos),"Diagnostic seed did not complete the three-card payout and consume its Token");
 std::cout<<"RESULT {\"engineVersion\":116,\"diagnosticsPassed\":true,\"slotResolved\":"<<(resolved?"true":"false")
 <<",\"mapGameplayAccepted\":"<<(resolved?"true":"false")<<",\"seededDiagnostic\":"<<(seed?"true":"false")<<",\"diagnosticDownstreamCompleted\":"<<(seed&&completed?"true":"false")
 <<",\"frames\":"<<frames<<",\"timingProfile\":"<<timing<<",\"network\":"<<(network?"true":"false")<<",\"expandedWireframes\":"<<(expanded?"true":"false")
 <<",\"manualButtons\":"<<manualButtons<<",\"peakScarabs\":"<<scarabs<<",\"entered\":true,\"entryFrame\":"<<entryFrame<<",\"payoutFrame\":"<<payoutFrame<<",\"tokenRemovedFrame\":"<<tokenRemovedFrame<<",\"peakReels\":"<<reels<<",\"peakPoolUnits\":"<<pools<<",\"peakDisplayCards\":"<<display
 <<",\"payoutText\":"<<json89(payout)<<",\"payoutRawHex\":"<<json89(hex116(payoutRaw))<<",\"tokenAlive\":"<<(remaining?"true":"false")<<",\"tokenX\":"<<(remaining?remaining->position.x:-1)<<",\"tokenY\":"<<(remaining?remaining->position.y:-1)
 <<",\"blackTileVerified\":"<<(black?"true":"false")<<",\"fogVerified\":"<<(fog?"true":"false")<<",\"recoveredOperations\":0,\"fullPlaythrough\":false}\n";return 0;
 }catch(const std::exception&e){std::cerr<<"RESULT {\"engineVersion\":116,\"diagnosticsPassed\":false,\"slotResolved\":false,\"error\":"<<json89(e.what())<<"}\n";return 1;}}
