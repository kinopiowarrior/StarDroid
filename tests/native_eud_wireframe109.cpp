// Bounded imported-resource metadata, real trigger writes and native UI pixels.
#define main wireframe109_retained_main89
#include "native_ums_integration89.cpp"
#undef main
#include <functional>
static unsigned checks109=0;
static void check109(bool okay,const char* why){++checks109;need89(okay,why);}
static void reject109(const std::function<void()>& fn,const char* why){bool failed=false;try{fn();}catch(const std::exception&){failed=true;}check109(failed,why);}
static const grp_t& grp109(unsigned kind){return kind==0?g_ui->wire_big_grp:kind==1?g_ui->wire_grp:g_ui->wire_transport_grp;}
static std::vector<uint8_t> pixels109(unsigned kind,unsigned unit){
 unit_t stub{};stub.unit_type=g_ui->get_unit_type(UnitTypes(unit));stub.hp=stub.unit_type->hitpoints;stub.shield_points=fp8::integer(stub.unit_type->shield_points);stub.wireframe_randomizer=2;
 size_t box=kind==1?32:64;const auto* p=g_ui->render_wireframe_unit(&stub,grp109(kind),box,kind);
 check109(p!=nullptr,"Native UI did not render wireframe pixels");return {p,p+box*box*4};
}
static void load109(const std::string& path,unsigned options=2,int local=0){
 close_game();open_archive(3,path);int races[8]={1,1,1,1,1,1,1,1},controllers[8]={1,1,0,0,0,0,0,0};
 configured_init(640,480,local,races,controllers,2,true,false,true,nullptr,false,false,true,nullptr,nullptr,0,2,24,options);
 check109(g_campaign&&g_ui->game_st.eud_enabled95,"Wireframe fixture was not detected as EUD");g_ui->load_wire_grp();
}
static void step109(){if(native_replay::is_active()){native_step();return;}if(g_ui->st.current_frame%4==0){std::array<std::vector<uint8_t>,8>batch;batch[g_ui->my_player].assign(g_ui->outgoing.begin(),g_ui->outgoing.end());g_ui->outgoing.clear();net_apply_all(batch);}net_step();}
static std::vector<uint8_t> compact109(unsigned kind){
 const auto& raw=g_ui->eud96_graphics_assets96()[kind];const size_t count=grp109(kind).frames.size(),end=6+8*count;
 check109(end+6<=raw.size(),"Imported metadata missing tail bytes");std::vector<uint8_t> copy(raw.begin()+4,raw.begin()+end+6);
 for(size_t frame=0;frame<count;++frame){size_t at=6+8*frame;uint32_t value=native_replay::u32(copy.data()+at)+uint32_t(4*count);for(unsigned b=0;b<4;++b)copy[at+b]=uint8_t(value>>(8*b));}
 return copy;
}
static void export109(const std::string& path){
 std::ofstream out(path);check109(out.good(),"Cannot write caller-owned header metadata");out<<'[';
 for(unsigned kind=0;kind<3;++kind){if(kind)out<<',';auto bytes=compact109(kind);out<<"{\"base\":"<<g_ui->eud96_graphics_base96(kind)<<",\"copyWords\":[";
 for(size_t i=0;i<bytes.size();i+=4){if(i)out<<',';out<<native_replay::u32(bytes.data()+i);}out<<"],\"remapWords\":[";
 const uint32_t masks[]={0xffff0000u,0xffffffffu,0x0000ffffu};
 for(unsigned i=0;i<3;++i){if(i)out<<',';out<<'['<<native_replay::u32(bytes.data()+8+i*4)<<','<<masks[i]<<']';}out<<"],\"restoreWords\":[";
 for(unsigned i=0;i<3;++i){if(i)out<<',';out<<'['<<native_replay::u32(bytes.data()+i*4)<<','<<masks[i]<<']';}out<<"]}";
 }out<<"]\n";
}
static void baseline109(const std::string& map){
 load109(map,0);g_campaign->eud95_initialize();const auto originalAssets=g_ui->eud96_graphics_assets96();std::array<std::vector<uint8_t>,3> baseline;
 for(unsigned k=0;k<3;++k){baseline[k]=pixels109(k,0);check109(g_ui->eud109_graphics_memory109()[k]==originalAssets[k],"Classic profile changed imported virtual bytes");}
 const auto assetSignature=native_save::assets_signature(*g_ui,g_campaign,19);
 g_ui->st.eud95.options109=2;const auto& expanded=g_ui->eud109_graphics_memory109();
 check109(g_campaign->eud95_read(0x7100000c)==0,"Expanded real descriptor failed eudplib64 detection");
 for(unsigned k=0;k<3;++k){
  const uint32_t base=g_ui->eud96_graphics_base96(k);const size_t count=grp109(k).frames.size(),delta=4*count;
  check109(expanded[k].size()==originalAssets[k].size()+delta,"Expanded allocation has wrong bounded extent");
  check109(pixels109(k,0)==baseline[k],"Unedited expanded resource changed original native pixels");
  auto copy=compact109(k);for(size_t at=0;at<copy.size();at+=4)g_campaign->eud95_write(base+4+uint32_t(at),native_replay::u32(copy.data()+at));g_ui->eud96_finish_graphics96();
  for(size_t frame=0;frame<count;++frame){const auto& actual=g_ui->eud96_wire_frame96(k,frame,grp109(k));const auto& expected=grp109(k).frames[frame];check109(actual.offset==expected.offset&&actual.size==expected.size&&actual.line_data_offset==expected.line_data_offset&&actual.data_container==expected.data_container,"Initialized compact64 metadata decoded different imported pixels");}
  check109(pixels109(k,0)==baseline[k],"InitialWireframe copy changed actual native UI pixels");
  const auto expected=pixels109(k,1);check109(expected!=baseline[k],"Wireframe substitution test has identical source pixels");
  for(unsigned b=0;b<8;++b)g_campaign->eud95_write_bytes(base+6+b,copy[10+b],1);g_ui->eud96_finish_graphics96();
  check109(pixels109(k,0)==expected,"SetWirefram/Grp/Tran compact row substitution was not rendered");
  auto saved=net_save(),savedWorld=world_bytes89();g_ui->st.eud95.options109=0;g_ui->eud109_graphics_memory109();
  check109(g_ui->eud96_graphics_cache96[k].empty(),"Changing wireframe profile retained a decoded cache");
  net_restore(saved);check109(g_ui->st.eud95.options109==2,"Save did not restore wireframe profile");compare_world89(savedWorld,"Wireframe profile restore changed world");check109(pixels109(k,0)==expected,"Profile restore reused stale decoded pixels");
  // A real line-table target and RLE byte edit must affect the native raster.
  const auto header=g_ui->eud96_graphics_frame_header96(k,0);const uint32_t table=native_replay::u32(header.data()+4);
  const uint32_t line=table+g_campaign->eud95_read_bytes(base+table,2);const uint32_t old=g_campaign->eud95_read_bytes(base+line,2);
  g_campaign->eud95_write_bytes(base+line,0x40u|header[2],1);g_campaign->eud95_write_bytes(base+line+1,208,1);g_ui->eud96_finish_graphics96();
  check109(pixels109(k,0)!=expected,"Pixel-only expanded resource edit did not affect native UI");
  net_restore(saved);check109(pixels109(k,0)==expected,"Restore failed to invalidate pixel-only decoded cache");
  auto beforeWords=g_ui->st.eud95.graphics_words96;g_campaign->eud95_write_bytes(base+10,0xffffffffu,4);g_ui->eud96_finish_graphics96();auto malformed=g_ui->st.eud95.graphics_words96;
  reject109([&]{g_ui->eud96_decode_graphics_frame96(k,g_ui->eud96_graphics_frame_header96(k,0));},"Out-of-allocation pixel pointer decoded");
  const auto faults=g_ui->eud96_graphics_fallbacks96;check109(pixels109(k,0)==baseline[k]&&g_ui->eud96_graphics_fallbacks96==faults+1,"Malformed compact header lacked explicit bounded fallback");
  check109(g_ui->st.eud95.graphics_words96==malformed,"Fallback rewrote authored resource bytes");net_restore(saved);check109(g_ui->st.eud95.graphics_words96==beforeWords,"Restore lost exact compact overlays");
  const uint32_t immutable=g_campaign->eud95_read(base+4);g_campaign->eud95_write(base+4,immutable^1);reject109([&]{g_ui->eud96_finish_graphics96();},"Expanded file header became mutable");g_campaign->eud95_write(base+4,immutable);g_ui->eud96_finish_graphics96();
  reject109([&]{g_ui->eud96_write_graphics96(base+7,0,~0u);},"Expanded view admitted unaligned raw write");
  unsigned kind=0;size_t offset=0;check109(!g_ui->eud96_graphics_locate96(base+uint32_t((expanded[k].size()+3)&~size_t(3)),kind,offset),"Expanded memory escaped allocation bounds");
  check109(g_ui->eud96_graphics_assets96()==originalAssets,"Expanded overlay mutated immutable imported artwork");
 }
 check109(native_save::assets_signature(*g_ui,g_campaign,19)==assetSignature,"Profile changed immutable asset signature");close_game();
}
static void ai109(const std::string& map){
 load109(map,0);g_campaign->eud95_initialize();auto& c=*g_campaign;const uint32_t base=0x191943c8u+512;
 // Valid executable records on both sides of an unused invalid PC.
 c.eud95_write(base,16);c.eud95_write(base+4,0x00002452u);
 const uint32_t good=0x444f4f47u,bad=0x21444142u,late=0x4554414cu;
 c.eud95_write(base+16,good);c.eud95_write(base+20,4);
 c.eud95_write(base+32,bad);c.eud95_write(base+36,0xffffffffu);
 c.eud95_write(base+48,late);c.eud95_write(base+52,4);c.eud95_write(base+64,0);
 c.eud95_write(0x68c104,base);c.eud96_validate_ai96();
 for(auto id:{good,late}){c.ai_error.clear();c.st.current_minerals[0]=0;c.ai_start(0,id,1);check109(!c.threads.empty(),"Valid AI ID did not start across an unused invalid record");c.ai_run(c.threads.back());check109(c.ai_error.empty()&&c.threads.back().done&&c.st.current_minerals[0]==2000,"Unused invalid AI record blocked a selected valid script");}
 const size_t before=c.threads.size();c.ai_error.clear();c.ai_start(0,bad,1);check109(!c.ai_error.empty()&&c.threads.size()==before,"Selected invalid AI entry point created a thread");
 auto save=net_save();c.eud95_write(base+36,4);net_restore(save);check109(g_campaign->eud95_read(base+36)==0xffffffffu,"Save normalized an unused invalid AI record");
 // A zero low byte is not a sentinel. The complete identifier remains live.
 c.ai_error.clear();c.eud95_write(base+32,0x48000000u);c.eud96_validate_ai96();c.ai_start(0,0x48000000u,1);check109(!c.ai_error.empty(),"AI index incorrectly used a byte-zero sentinel");
 // Debug is a bounded inline string plus a real branch, not a no-op.
 c.eud95_write(base,64);c.eud95_write(base+16,36);c.eud95_write(base+64,good);c.eud95_write(base+68,4);c.eud95_write(base+80,0);
 const std::vector<uint8_t> debug={39,16,0,'A','I',' ','1','0','9',0};for(unsigned i=0;i<debug.size();++i)c.eud95_write_bytes(base+4+i,debug[i],1);
 c.ai_error.clear();c.ai_start(0,good,1);c.ai_run(c.threads.back());check109(c.ai_error.empty()&&c.threads.back().done&&c.ai_trace=="AI 109","AI debug did not emit text and jump to stop");
 for(unsigned player=0;player<8;++player){const auto& rows=c.st.eud95.text_bytes96[player];const auto&name=c.st.eud95.player_names96[0];a_string expected(name.begin(),std::find(name.begin(),name.end(),uint8_t(0)));expected+=':';expected+=char(player==0?7:2);expected+=" AI 109";a_string actual(rows.begin(),std::find(rows.begin(),rows.begin()+218,uint8_t(0)));check109(actual==expected,"AI debug text prefix or recipient color differs");check109(c.st.eud95.text_deadlines96[player][0]==c.eud96_text_now96()+7000u,"AI debug line deadline is not7000ms");}
 auto debugSave=net_save();const auto debugWorld=world_bytes89();c.ai_trace="changed";net_restore(debugSave);compare_world89(debugWorld,"AI debug text/trace save differed");
 c.ai_error.clear();c.eud95_write_bytes(base+5,63,2);c.eud95_write_bytes(base+63,36,1);c.ai_start(0,good,1);c.ai_run(c.threads.back());check109(c.ai_error.empty(),"Valid debug branch to final code byte failed");
 c.ai_error.clear();c.eud95_write_bytes(base+5,64,2);c.ai_start(0,good,1);c.ai_run(c.threads.back());check109(!c.ai_error.empty(),"AI debug branch escaped code bounds");
 c.eud95_write_bytes(base+5,16,2);for(unsigned i=7;i<64;++i)c.eud95_write_bytes(base+i,'X',1);c.ai_error.clear();c.ai_start(0,good,1);c.ai_run(c.threads.back());check109(!c.ai_error.empty(),"Unterminated AI debug text crossed index boundary");
 const uint32_t end=0x191943c8u+uint32_t(c.st.eud95.strings.size());
 c.eud95_write(end-8,4);c.eud95_write(end-4,good);c.eud95_write(0x68c104,end-8);reject109([&]{c.eud96_validate_ai96();},"Truncated AI index record admitted");
 c.eud95_write(0x68c104,base);c.eud95_write(base,16);for(uint32_t at=base+16;at+16<=end;at+=16)c.eud95_write(at,good);reject109([&]{c.eud96_validate_ai96();},"Unterminated AI index admitted");close_game();
}
static void reuse109(const std::string& map){
 load109(map,0);g_campaign->eud95_initialize();unit_t fresh;check109(fresh.shield_construction_rate.raw_value==0,"New unit construction did not define the dormant shield rate");
 auto* old=g_ui->create_initial_unit(g_ui->get_unit_type(UnitTypes::Protoss_Pylon),xy(960,960),0);check109(old&&old->shield_construction_rate.raw_value>0,"Native Pylon did not establish a real shield construction rate");
 const auto rate=old->shield_construction_rate;const auto index=old->index;g_ui->kill_unit(old);bool free=false;
 for(unsigned frame=0;frame<240&&!free;++frame){step109();for(const auto&unit:g_ui->st.units_container.free_list)if(unit.index==index)free=true;}
 check109(free,"Native Pylon did not recycle");while(g_ui->st.current_frame%4)step109();
 old=g_ui->st.units_container.try_get(index);check109(old&&old->shield_construction_rate==rate,"Recycling cleared the dormant rate");g_ui->st.units_container.free_list.remove(*old);g_ui->st.units_container.free_list.push_front(*old);
 auto saved=net_save();const auto freeHash=sync89();old->shield_construction_rate=fp8::from_raw(rate.raw_value+1);check109(sync89()!=freeHash,"Dormant shield rate missing from simulation hash");old->shield_construction_rate=rate;
 auto spawn=[&]{auto* u=g_ui->create_initial_unit(g_ui->get_unit_type(UnitTypes::Terran_SCV),xy(960,960),0);check109(u&&u->index==index&&u->shield_construction_rate==rate,"Nonshielded reuse did not retain the saved dormant rate");check109((g_campaign->eud95_read(0x59cca8u+uint32_t(index)*336u+0xa8u)>>16)==(uint32_t(rate.raw_value)&65535u),"Reused CUnit rate differs through real EUD memory");const auto liveHash=sync89();u->shield_construction_rate=fp8::from_raw(rate.raw_value+1);check109(sync89()!=liveHash,"Live shield rate missing from simulation hash");u->shield_construction_rate=rate;for(unsigned f=0;f<20;++f)step109();};
 spawn();const auto expected=world_bytes89();net_restore(saved);check109(sync89()==freeHash,"Restored dormant rate changed multiplayer hash");old=g_ui->st.units_container.try_get(index);check109(old&&old->shield_construction_rate==rate,"Free shield rate was discarded by save restore");spawn();compare_world89(expected,"Shielded-building to worker reuse diverged after save");close_game();
}
static void authored109(const std::string& map,int local){
 load109(map,2,local);std::array<std::vector<uint8_t>,3> original,substituted;for(unsigned k=0;k<3;++k){original[k]=pixels109(k,0);substituted[k]=pixels109(k,1);}
 std::vector<uint64_t> hashes;std::vector<uint8_t> saved,savedWorld;
 for(unsigned frame=1;frame<=80;++frame){step109();hashes.push_back(sync89());if(frame==4||frame==36||frame==68)for(unsigned k=0;k<3;++k)check109(pixels109(k,0)==(frame==36?substituted[k]:original[k]),("Authored wireframe mismatch at frame "+std::to_string(frame)+" kind "+std::to_string(k)).c_str());if(frame==4)check109(g_campaign->ai_trace=="AI wireframe109"&&g_campaign->ai_error.empty(),"Authored AI debug instruction did not execute");if(frame==40){saved=net_save();savedWorld=world_bytes89();}}
 const auto final=world_bytes89();auto replay=native_replay::save();check109(g_ui->eud96_graphics_fallbacks96==0,"Authored valid resource copy used a fallback");
 net_restore(saved);check109(g_ui->st.eud95.options109==2,"Network save lost resource profile");compare_world89(savedWorld,"Network save changed authored resource bytes");while(g_ui->st.current_frame<80)step109();compare_world89(final,"Authored resource save continuation differs");
 native_replay::open(replay.data(),replay.size());check109(g_ui->st.eud95.options109==2,"Replay lost resource profile");for(unsigned frame=1;frame<=80;++frame){step109();check109(sync89()==hashes[frame-1],("Authored resource replay diverged at frame "+std::to_string(frame)).c_str());if(frame==36)for(unsigned k=0;k<3;++k)check109(pixels109(k,0)==substituted[k],"Replay did not render authored row substitution");}compare_world89(final,"Authored resource replay final world differs");close_game();
}
static void universe109(const std::string& path,const std::string& output){
 close_game();open_archive(3,path);auto chk=read_asset(3,"staredit/scenario.chk");auto owners=owner_bytes89(chk,"OWNR"),sides=owner_bytes89(chk,"SIDE");int races[8]{},controllers[8]{};std::array<std::string,8> names;
 for(int p=0;p<8;++p){races[p]=sides[p]<3?sides[p]:1;controllers[p]=owners[p]==6||owners[p]==2?1:owners[p]==5||owners[p]==1?2:0;names[p]="Universe player "+std::to_string(p+1);}
 configured_init(640,480,0,races,controllers,2,true,false,true,nullptr,false,false,true,nullptr,&names,0,2,24,2);
 const unsigned wanted=std::getenv("UNIVERSE109_FRAMES")?std::stoul(std::getenv("UNIVERSE109_FRAMES")):1200;
 std::vector<uint64_t> hashes;std::vector<uint8_t> saved,savedWorld,continuation;uint32_t moving=0;xy from;bool moved=false;unsigned selectedPixels=0;uint64_t startup=0;
 for(unsigned f=0;f<wanted;++f){
  if(f==120){
   for(auto* u:ptr(g_ui->st.player_units[0])){
    if(g_ui->unit_dying(u)||g_ui->ut_turret(u))continue;
    std::cout<<"UNIT type="<<unsigned(u->unit_type->id)<<" id="<<g_ui->get_unit_id(u).raw_value<<" position="<<u->position.x<<','<<u->position.y<<" movable="<<g_ui->u_can_move(u)<<'\n';
    if(moving||!g_ui->u_can_move(u)||g_ui->us_hidden(u)||g_ui->ut_building(u)||g_ui->u_burrowed(u)||!g_ui->u_completed(u)||g_ui->unit_is_disabled(u)||g_ui->unit_is(u,UnitTypes::Special_Map_Revealer))continue;
    for(auto delta:std::array<xy,8>{{{64,0},{0,64},{-64,0},{0,-64},{48,48},{-48,48},{48,-48},{-48,-48}}}){
     const auto target=u->position+delta;if(target.x<32||target.y<32||target.x>=int(g_ui->game_st.map_width)-32||target.y>=int(g_ui->game_st.map_height)-32||!g_ui->unit_type_can_fit_at(u->unit_type,target)||g_ui->is_blocked(u,target).first||!g_ui->is_reachable(u->position,target))continue;
     moving=g_ui->get_unit_id(u).raw_value;from=u->position;g_ui->cmds.select(&moving,1);g_ui->cmds.order(Orders::Move,target,0,false);g_ui->current_selection.clear();g_ui->current_selection.push_back(unit_id(moving));g_ui->center_on(u->position);
     const uint8_t* rgba=g_ui->render_wireframe(0);check109(rgba!=nullptr,"Original Universe selected unit has no native wireframe");size_t box=g_ui->wire_box();for(size_t i=0;i<box*box;++i)selectedPixels+=rgba[i*4+3]!=0;
     std::cout<<"INPUT ordinaryMove type="<<unsigned(u->unit_type->id)<<" from="<<from.x<<','<<from.y<<" to="<<target.x<<','<<target.y<<" selectedPixels="<<selectedPixels<<'\n';break;
    }
   }
  }
  step109();hashes.push_back(sync89());if(f==1)startup=g_ui->st.eud95.payload_executed;
  if(moving){auto* u=g_ui->get_unit(unit_id(moving));if(u&&u->position!=from)moved=true;}
  if(f==239){saved=net_save();savedWorld=world_bytes89();}
  if(f==719){continuation=world_bytes89();auto* u=g_ui->get_unit(unit_id(moving));std::cout<<"DIAG before720 hash="<<sync89()<<" selection="<<g_ui->current_selection.size()<<" spriteflags="<<(u&&u->sprite?unsigned(u->sprite->flags):0)<<" timer="<<(u&&u->sprite?u->sprite->selection_timer:0)<<'\n';}
  if(f%240==239)std::cout<<"PHASE frame="<<f+1<<" units="<<all89()<<" payload="<<g_ui->st.eud95.payload_executed<<" moved="<<moved<<'\n';
 }
 g_ui->load_wire_grp();for(unsigned kind=0;kind<3;++kind){const auto& grp=grp109(kind);for(size_t frame=0;frame<grp.frames.size();++frame){const auto&actual=g_ui->eud96_wire_frame96(kind,frame,grp);check109(actual.data_container==grp.frames[frame].data_container,"Original Universe fullcopy changed imported frame pixels");}}
 render89();const auto final=world_bytes89();const auto payload=g_ui->st.eud95.payload_executed;const auto fallbacks=g_ui->eud96_graphics_fallbacks96;const auto aiError=g_campaign->ai_error;const auto replay=native_replay::save();
 {std::ofstream text(output+"-text.bin",std::ios::binary);const auto&bytes=g_ui->st.eud95.text_bytes96[0];text.write(reinterpret_cast<const char*>(bytes.data()),bytes.size());}
 {int width=openbw_framebuffer_width(),height=openbw_framebuffer_height();auto* rgba=openbw_framebuffer();std::ofstream img(output+".ppm",std::ios::binary);img<<"P6\n"<<width<<' '<<height<<"\n255\n";for(int i=0;i<width*height;++i)img.write(reinterpret_cast<const char*>(rgba+4*i),3);}
 check109(aiError.empty(),("Original Universe AI error: "+aiError).c_str());check109(fallbacks==0,"Original Universe used malformed-raster fallback");check109(g_ui->st.eud95.recovered109==0,"Strict Universe run recovered an error");check109(wanted<240||payload>startup,"Original Universe payload stopped after startup");
 bool continuationVerified=false;if(!saved.empty()&&!continuation.empty()){net_restore(saved);compare_world89(savedWorld,"Original Universe save differs");while(g_ui->st.current_frame<720)step109();auto* u=g_ui->get_unit(unit_id(moving));std::cout<<"DIAG after720 hash="<<sync89()<<" expected="<<hashes[719]<<" selection="<<g_ui->current_selection.size()<<" spriteflags="<<(u&&u->sprite?unsigned(u->sprite->flags):0)<<" timer="<<(u&&u->sprite?u->sprite->selection_timer:0)<<'\n';if(world_bytes89()!=continuation){auto dump=[&](const std::string& suffix,const std::vector<uint8_t>&bytes){std::ofstream file(output+suffix,std::ios::binary);file.write(reinterpret_cast<const char*>(bytes.data()),bytes.size());};dump("-expected720.bin",continuation);dump("-actual720.bin",world_bytes89());}compare_world89(continuation,"Original Universe save continuation diverged");continuationVerified=true;}
 native_replay::open(replay.data(),replay.size());check109(g_ui->st.eud95.options109==2,"Original Universe replay lost64 profile");for(unsigned f=0;f<wanted;++f){native_step();check109(sync89()==hashes[f],"Original Universe replay diverged");}compare_world89(final,"Original Universe replay final state differs");
 std::cout<<"RESULT {\"engineVersion\":"<<native_replay::ENGINE<<",\"frames\":"<<wanted<<",\"wireframeProfile\":2,\"recoveryEnabled\":false,\"nativeSelectedPixels\":"<<selectedPixels<<",\"ordinaryMoveIssued\":"<<(moving?"true":"false")<<",\"ordinaryMoveObserved\":"<<(moved?"true":"false")<<",\"saveContinuation\":"<<(continuationVerified?"true":"false")<<",\"replayFrames\":"<<wanted<<",\"fallbacks\":"<<fallbacks<<",\"payloadAfterStartup\":"<<(payload-startup)<<",\"fullPlaythrough\":false,\"passed\":true}\n";
 close_game();
}
int main(int argc,char**argv){try{std::cout<<std::unitbuf;check109(argc==5,"Usage DATA INERT export HEADERS | DATA INERT test AUTHORED");core89(argv[1]);if(std::string(argv[3])=="universe"){universe109(argv[2],argv[4]);return 0;}if(std::string(argv[3])=="export"){load109(argv[2]);export109(argv[4]);close_game();return 0;}baseline109(argv[2]);ai109(argv[2]);reuse109(argv[2]);authored109(argv[4],0);authored109(argv[4],1);std::cout<<"RESULT {\"engineVersion\":"<<native_replay::ENGINE<<",\"checks\":"<<checks109<<",\"expandedResources\":3,\"importedFrames\":465,\"nativePixelSubstitutions\":3,\"saveContinuation\":true,\"replayFrames\":160,\"passed\":true}\n";return 0;}catch(const std::exception&e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
