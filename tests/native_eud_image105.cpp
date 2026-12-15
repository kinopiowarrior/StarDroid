#define EUD_AI96_NO_MAIN
#include "native_eud_ai96.cpp"
#undef EUD_AI96_NO_MAIN
static void open105(const std::string& map,unsigned timing){
 close_game();open_archive(3,map);int races[8]={1,1,1,1,1,1,1,1},controllers[8]={1,1,0,0,0,0,0,0};
 configured_init(640,480,0,races,controllers,0,true,false,true,nullptr,false,false,true,nullptr,nullptr,0,timing,24);
 check96(g_campaign&&g_ui->game_st.eud_enabled95,"Image scene failed EUD admission");
}
static std::vector<uint8_t> pixels105(){render89();auto* p=openbw_framebuffer();return {p,p+openbw_framebuffer_width()*openbw_framebuffer_height()*4};}
static void direct105(const std::string& map){
 open105(map,1);for(unsigned n=0;n<4;++n)tick96();auto& c=*g_campaign;
 auto* u=find89(UnitTypes::Terran_Marine,0);auto* image=u->sprite->main_image;
 std::cout<<"INITIAL index="<<image->index<<" id="<<unsigned(image->image_type->id)<<" frames="<<image->grp->frames.size()<<"\n";check96(image->index==4999&&image->grp->frames.size()>34,"Fixture main image identity/frames differ");
 const uint32_t address=0x52f568+image->index*64+0x18,original=c.eud95_read(address);
 const auto flags=image->flags;const auto offset=image->frame_index_offset;
 g_ui->center_on(u->position);c.eud95_write(address,0);auto first=pixels105();const auto before=sync89();
 c.eud95_write(address,17<<16,0xffff0000);check96(image->frame_index_base==0&&image->frame_index==17&&image->frame_index_offset==offset&&image->flags==flags,"Raw current frame synthesized base/direction/redraw changes");
 check96(sync89()!=before,"Rendered frame is missing from synchronization hash");auto second=pixels105();size_t changed=0;for(size_t i=0;i<first.size();i+=4)if(!std::equal(first.begin()+i,first.begin()+i+3,second.begin()+i))++changed;
 check96(changed>20,"Raw frame edit did not change real rendered sprite pixels");
 const auto independent=sync89();c.eud95_write(address,17,0xffff);check96(image->frame_index==17&&image->frame_index_base==17&&sync89()!=independent,"Independent frameset did not commit/hash");
 check96(image->flags==flags&&image->frame_index_offset==offset,"Raw frameset changed flags/direction");
 auto saved=net_save();const auto world=world_bytes89();c.eud95_write(address,0);net_restore(saved);compare_world89(world,"Image frame pair was not saved");
 auto& r=*g_campaign;u=find89(UnitTypes::Terran_Marine,0);image=u->sprite->main_image;
 const uint32_t valid=r.eud95_read(address);const uint32_t bad=0xffff0000u|(valid&65535u);r.eud95_write(address,bad);check96(r.eud95_read(address)==bad&&image->frame_index==(valid>>16),"Invalid destructive intermediate mutated renderer");r.eud95_write(address,valid);check96(r.eud95_read_shadow.empty(),"Restored image bit-reader did not clear shadow");
 check96(!r.eud105_write_image_frame105(address,0xffff0000u|(valid&65535u)),"Out-of-source current frame accepted");
 check96(!r.eud105_write_image_frame105(address,(valid&0xffff0000u)|65535u),"Out-of-range future frameset accepted");
 check96(!r.eud105_write_image_frame105(address+4,0),"Adjacent image coordinates incorrectly admitted");
 reject96([&]{r.eud95_read(0x52f568+64*2500+0x18);},"Unallocated image read fabricated zero");
 reject96([&]{r.eud95_write(0x52f568+64*2500+0x18,0);},"Unallocated image zero write accepted");
 reject96([&]{r.eud95_write(address+1,0);},"Unaligned image write accepted");
 auto* overlay=g_ui->create_image(image->image_type,u->sprite,{0,0},g_ui->image_order_top,nullptr);check96(overlay!=nullptr,"Overlay creation failed");
 const uint32_t overlayAddress=r.eud95_pool_pointer(2,g_ui->st.images_container,overlay)+0x18;const auto overlayOriginal=r.eud95_read(overlayAddress);r.eud95_write(overlayAddress,17<<16);g_ui->destroy_image(overlay);
 reject96([&]{r.eud95_read(overlayAddress);},"Destroyed image retained readable frame identity");reject96([&]{r.eud95_write(overlayAddress,0);},"Destroyed image zero write accepted");
 overlay=g_ui->create_image(image->image_type,u->sprite,{0,0},g_ui->image_order_top,nullptr);check96(r.eud95_read(r.eud95_pool_pointer(2,g_ui->st.images_container,overlay)+0x18)==overlayOriginal,"Reused image retained edited frame pair");
 r.eud95_write(address,original);g_ui->destroy_image(overlay);
 std::cout<<"PIXELS changed="<<changed<<"\n";
}
static void empty105(const std::string& map){
 open105(map,1);for(unsigned n=0;n<4;++n)tick96();auto& c=*g_campaign;
 auto* u=find89(UnitTypes::Terran_Marine,0);auto* image=g_ui->create_image(g_ui->get_image_type(ImageTypes(602)),u->sprite,{64,0},g_ui->image_order_top,nullptr);
 const auto* grp=image->grp;check96(grp->frames.size()==1&&grp->source_bytes105.size()==623,"Imported empty-frame reference asset differs");
 const auto source=grp->source_bytes105;check96(grp->has_frame105(1),"Source-backed zero-height header was rejected");const auto& empty=grp->frame_at105(1);
 check96(empty.offset==xy_t<size_t>(58,0)&&empty.size==xy_t<size_t>(63,0)&&empty.data_container.empty(),"Undeclared empty geometry differs from original bytes");
 check96(!grp->has_frame105(65535),"Out-of-source header fabricated");
 const uint32_t address=c.eud95_pool_pointer(2,g_ui->st.images_container,image)+0x18;const auto flags=image->flags;
 g_ui->center_on(u->position);auto visible=pixels105();c.eud95_write(address,1<<16,0xffff0000);check96(image->frame_index==1&&image->frame_index_base==0&&image->flags==flags,"Empty header write changed other image state");auto emptyPixels=pixels105();
 size_t changed=0;for(size_t i=0;i<visible.size();i+=4)if(!std::equal(visible.begin()+i,visible.begin()+i+3,emptyPixels.begin()+i))++changed;check96(changed>20,"Empty header did not remove actual rendered rock pixels");
 check96(!g_ui->image_has_data_at(image,u->position+xy(64,0)),"Height-zero image remained pixel-clickable");
 const auto hash=sync89();const auto world=world_bytes89();grp->empty_frames105.clear();check96(pixels105()==emptyPixels&&sync89()==hash,"Derived header cache changed pixels/hash");compare_world89(world,"Derived header lookup changed saved state");check96(grp->source_bytes105==source&&grp->frames.size()==1,"Lookup changed original GRP bytes or declared count");
 auto save=net_save();c.eud95_write(address,0);net_restore(save);check96(g_campaign->eud95_read(address)==0x10000&&pixels105()==emptyPixels,"Source-backed empty header save failed");
 // A complete zero-height header needs no pixel data; a partial header or
 // nonempty undeclared header does not receive a zero/transparent fallback.
 for(unsigned length:{13u,14u}){std::vector<uint8_t> b(length,0);b[2]=16;b[4]=16;b[8]=7;auto parsed=read_grp(data_loading::data_reader_le(b.data(),b.data()+b.size()));check96(parsed.has_frame105(0)==(length==14),"Undeclared header source bounds differ");}
 std::vector<uint8_t> b(14,0);b[2]=16;b[4]=16;b[8]=7;b[9]=1;auto parsed=read_grp(data_loading::data_reader_le(b.data(),b.data()+b.size()));check96(!parsed.has_frame105(0),"Nonempty undeclared header bypassed RLE validation");
 b[9]=0;parsed=read_grp(data_loading::data_reader_le(b.data(),b.data()+b.size()));check96(parsed.frame_at105(0).offset.x==0,"Initial derived geometry differs");
 b[6]=9;parsed=read_grp(data_loading::data_reader_le(b.data(),b.data()+b.size()));check96(parsed.empty_frames105.empty()&&parsed.frame_at105(0).offset.x==9&&parsed.source_bytes105[6]==9,"GRP replacement retained stale derived source geometry");
 b[9]=1;parsed=read_grp(data_loading::data_reader_le(b.data(),b.data()+b.size()));check96(parsed.empty_frames105.empty()&&!parsed.has_frame105(0),"GRP replacement retained old empty header admission");
 std::cout<<"EMPTY_PIXELS changed="<<changed<<"\n";
}
static std::vector<uint8_t> unchecked105(){
 std::vector<uint8_t> bytes;native_save::Codec codec(false,bytes,g_ui->st);native_save::header(codec,*g_ui,g_campaign);
 native_save::HostState host;codec.io(host);codec.world();codec.presentation(*g_ui,g_campaign);auto checksum=native_save::hash(bytes);codec.io(checksum);return bytes;
}
static void forged105(const std::string& map){
 open105(map,1);for(unsigned i=0;i<4;++i)tick96();auto* image=find89(UnitTypes::Terran_Marine,0)->sprite->main_image;
 for(unsigned mode=0;mode<7;++mode){const auto base=image->frame_index_base,frame=image->frame_index,offset=image->frame_index_offset;const auto* grp=image->grp;const auto* type=image->image_type;auto* sprite=image->sprite;
  if(mode==0)image->frame_index=65535;if(mode==1)image->frame_index_base=65535;if(mode==2)image->frame_index_offset=65535;if(mode==3)image->grp=nullptr;if(mode==4)image->sprite=nullptr;if(mode==5){image->grp=g_ui->global_st.image_grp[602];image->frame_index_base=image->frame_index=image->frame_index_offset=0;}if(mode==6)image->image_type=nullptr;
  reject96([&]{net_save();},"Public save accepted invalid live CImage");auto forged=unchecked105();
  image->frame_index_base=base;image->frame_index=frame;image->frame_index_offset=offset;image->grp=grp;image->image_type=type;image->sprite=sprite;
  const auto world=world_bytes89();const auto hash=sync89();reject96([&]{net_restore(forged);},"Checksum-correct invalid image save committed");
  check96(sync89()==hash,"Rejected image snapshot changed hash");compare_world89(world,"Rejected image snapshot changed live world");
 }
}
static void identity105(const std::string& map){
 open105(map,1);for(unsigned frame=0;frame<4;++frame)tick96();std::array<uint64_t,19> signatures{};
 for(unsigned version=1;version<=18;++version)signatures[version]=native_save::assets_signature(*g_ui,g_campaign,version);
 auto saved=net_save();auto& grps=const_cast<global_state&>(g_ui->global_st).grps;auto found=std::find_if(grps.begin(),grps.end(),[](const grp_t& grp){return !grp.source_bytes105.empty();});check96(found!=grps.end(),"Missing original sprite source identity");auto& grp=*found;
 grp.source_bytes105.back()^=1;check96(native_save::assets_signature(*g_ui,g_campaign,18)!=signatures[18],"Schema18 omitted changed sprite source bytes");
 for(unsigned version=1;version<=17;++version)check96(native_save::assets_signature(*g_ui,g_campaign,version)==signatures[version],"New sprite identity changed historical signatures");
 const auto world=world_bytes89();const auto hash=sync89();reject96([&]{net_restore(saved);},"Changed sprite source accepted same-asset save");compare_world89(world,"Asset mismatch changed live world");check96(sync89()==hash,"Asset mismatch changed game hash");grp.source_bytes105.back()^=1;
 check96(native_save::assets_signature(*g_ui,g_campaign,18)==signatures[18],"Restored sprite bytes changed asset identity");
 const auto* rock=g_ui->global_st.image_grp[602];rock->empty_frames105.clear();const auto beforeCache=native_save::assets_signature(*g_ui,g_campaign,18);rock->frame_at105(1);check96(native_save::assets_signature(*g_ui,g_campaign,18)==beforeCache,"Derived header cache entered asset signature");
 game_load_functions rules(g_ui->st);rules.game_st.eud_enabled95=false;const auto ordinary=native_save::assets_signature(*g_ui,g_campaign,18);grp.source_bytes105.back()^=1;check96(native_save::assets_signature(*g_ui,g_campaign,18)==ordinary,"Ordinary UMS signature acquired EUD sprite ABI");grp.source_bytes105.back()^=1;rules.game_st.eud_enabled95=true;
}
static void recorded105(const std::string& map,unsigned timing,bool empty=false){
 open105(map,timing);if(empty){auto* target=g_ui->st.images_container.try_get(4999);check96(target&&unsigned(target->image_type->id)==602&&target->grp->frames.size()==1,"Authored empty-frame target identity differs");}std::vector<uint64_t> hashes;std::vector<uint8_t> save,world;unsigned authored=0;
 for(unsigned frame=0;frame<200;++frame){if(frame==32||frame==112)g_ui->cmds.eud_key95(65,frame==32);tick96();hashes.push_back(sync89());if(g_campaign->deaths[0][127])++authored;
  if(frame==63){check96(g_campaign->deaths[0][127]>0,"Authored image write did not execute");save=net_save();world=world_bytes89();}}
 check96(authored>100,"Authored image timeline coverage missing");const auto final=world_bytes89(),replay=native_replay::save();net_restore(save);compare_world89(world,"Authored image save differs");
 for(unsigned frame=64;frame<200;++frame){if(frame==112)g_ui->cmds.eud_key95(65,false);tick96();check96(sync89()==hashes[frame],"Authored image save continuation differs");}compare_world89(final,"Authored image final world differs");
 for(int viewer:{-1,0}){open105(map,timing);native_replay::open(replay.data(),replay.size());native_replay::set_view(viewer);for(unsigned frame=0;frame<200;++frame){native_step();check96(sync89()==hashes[frame],"Authored image replay differs");}}
}
int main(int argc,char** argv){try{std::cout<<std::unitbuf;check96(argc==3,"Usage native-eud-image105 CORE FIXTURES");core89(argv[1]);const auto map=std::string(argv[2])+"/eud-image-frame105.scx";direct105(map);empty105(map);forged105(map);identity105(map);for(unsigned timing:{1u,2u}){recorded105(map,timing);recorded105(std::string(argv[2])+"/eud-image-empty105.scx",timing,true);}size_t sourceBytes105=0;for(const auto& grp:g_ui->global_st.grps)sourceBytes105+=grp.source_bytes105.size();close_game();std::cout<<"RESULT {\"checks\":"<<checks96<<",\"engineVersion\":"<<native_replay::ENGINE<<",\"rawGrpSourceBytes\":"<<sourceBytes105<<",\"renderedPixels\":true,\"savedContinuationFrames\":544,\"replayFrames\":1600}\n";return 0;}catch(const std::exception& e){std::cerr<<"FAIL after "<<checks96<<" checks: "<<e.what()<<'\n';return 1;}}
