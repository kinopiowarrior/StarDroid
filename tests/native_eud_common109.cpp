#define EUD_AI96_NO_MAIN
#include "native_eud_ai96.cpp"
#undef EUD_AI96_NO_MAIN

static void open109(const std::string& map,unsigned timing=1,bool network=true){
 close_game();open_archive(3,map);int races[8]={1,1,1,1,1,1,1,1},controllers[8]={1,network?1:0,0,0,0,0,2,0};
 configured_init(640,480,0,races,controllers,0,true,false,network,nullptr,false,false,true,nullptr,nullptr,0,timing,24);
 check96(g_campaign&&g_ui->game_st.eud_enabled95,"Common fixture not detected as EUD");
}
static void step109(){if(net_active)tick96();else native_step();}
static uint32_t word109(uint32_t a){uint32_t v=0;check96(g_campaign->eud95_read_dword(a,v),"Missing native DAT word");return v;}
static void fields109(const std::string& map){
 open109(map);g_campaign->eud95_initialize();auto& c=*g_campaign;
 check96(g_ui->rep.game_speed==6&&word109(0x6cdfd4)==6,"Runtime fastest index differs");
 auto speedWorld=world_bytes89();check96(c.eud95_write_dword(0x6cdfd4,6),"Idempotent fastest write refused");compare_world89(speedWorld,"Idempotent fastest write changed world");
 for(unsigned speed:{0u,1u,2u,3u,4u,5u,7u,0xffffffffu}){check96(!c.eud95_write_dword(0x6cdfd4,speed),"Unsupported speed change admitted");compare_world89(speedWorld,"Rejected speed write changed world");}
 for(unsigned i=0;i<96;++i){unsigned at=0x664980+2*i,shift=(at&3)*8;for(unsigned v:{0u,106u,130u,227u,228u}){
  const auto old=word109(at&~3u);c.eud95_write(at&~3u,v<<shift,65535u<<shift);
  check96(unsigned(UnitTypes(c.game_st.unit_types.vec[106+i].infestation_unit))==v,"Infestation index/WORD mapping differs");
  check96((word109(at&~3u)&~(65535u<<shift))==(old&~(65535u<<shift)),"Infestation masked write touched neighbor");
 }}
 const auto before=word109(0x664980);check96(!c.eud95_write_dword(0x664980,0xffff006au),"Invalid packed infestation ID admitted");check96(word109(0x664980)==before,"Invalid packed target partly committed");
 uint32_t v=0;check96(c.eud95_read_dword(0x66497c,v)&&v==0,"Verified preceding padding differs");check96(!c.eud95_read_dword(0x664a40,v),"Infestation following order column admitted");
 c.eud95_write(0x664980,111,65535);const auto h=sync89();c.eud95_write(0x664980,130,65535);check96(sync89()!=h,"Infestation result absent from synchronization hash");c.eud95_write(0x664980,111,65535);
 auto save=net_save();c.eud95_write(0x664980,106,65535);net_restore(save);check96((word109(0x664980)&65535)==111,"Infestation result not restored");
 check96(word109(0x661514)==0,"Original DAT padding differs");const auto padHash=sync89();c.eud95_write(0x661514,451);check96(word109(0x661514)==451&&sync89()!=padHash,"DAT scratch padding missing canonical state");c.eud95_write(0x661514,0xaa000000u,0xff000000u);check96(word109(0x661514)==0xaa0001c3u,"Padding byte mask differs");auto padded=net_save();c.eud95_write(0x661514,0);net_restore(padded);check96(word109(0x661514)==0xaa0001c3u,"DAT padding not restored");
 const unsigned padding[]={0x65fcfc,0x65ffac,0x66025c,0x6606d4,0x6607bc,0x660a6c,0x6610ac,0x661514,0x6617c4,0x661fbc,0x662094,0x66217c,0x662264,0x66234c,0x662e9c,0x662f84,0x663234,0x66331c,0x663404,0x6636b4,0x66379c,0x663884,0x663b34,0x663c0c,0x663ce4,0x663dcc,0x663eb4,0x6644f4,0x6645dc,0x6646c4,0x6647ac,0x664894,0x66497c};
 for(unsigned address:padding){uint32_t left=0,right=0;bool l=c.eud95_read_dword(address-4,left),r=c.eud95_read_dword(address+4,right);c.eud95_write(address,0x12340000u|address);c.eud95_write(address,0x55,255);check96(word109(address)==((0x12340000u|address)&~255u|0x55),"Padding masked bytes differ");if(l)check96(word109(address-4)==left,"Padding touched preceding column");if(r)check96(word109(address+4)==right,"Padding touched following column");}
 auto allPadding=net_save();const auto paddingWorld=world_bytes89();for(unsigned address:padding)c.eud95_write(address,0);net_restore(allPadding);compare_world89(paddingWorld,"Full DAT padding save roundtrip differs");
 // None is legal stored metadata, but consuming it must stop before any
 // unit/build queue/type/ownership mutation or null dereference.
 open109(map);g_campaign->eud95_initialize();auto* cc=find89(UnitTypes::Terran_Command_Center,6);auto* queen=find89(UnitTypes::Zerg_Queen,0);check96(cc&&queen,"Infestation fixture units missing");
 cc->order_target.unit=queen;cc->order_state=2;cc->remaining_build_time=0;g_campaign->eud95_write(0x664980,228,65535);const auto world=world_bytes89();reject96([&]{g_campaign->order_InfestedCommandCenter(cc);},"Empty infestation result consumed");compare_world89(world,"Rejected infestation mutated unit");
 std::cout<<"PASS infestation96 WORDs, masked/atomic bounds, real hash/save and null-consumer guard; exact units.dat padding\n";
}
static void grps109(const std::string& map){
 open109(map);g_campaign->eud95_initialize();auto& c=*g_campaign;size_t pointers=0,aliases=0,checked=0,total=0;std::set<const grp_t*> seen;
 for(unsigned image=0;image<999;++image){const auto* grp=c.global_st.image_grp[image];uint32_t ptr=0;check96(c.eud95_read_dword(0x51ced0+image*4,ptr),"Missing GRP array pointer");++pointers;
  if(grp->source_bytes105.empty()){check96(ptr==0,"Empty GRP acquired allocation");continue;}
  check96(ptr>=0x02000000&&ptr<0x10000000,"GRP pointer outside reserved arena");if(!seen.insert(grp).second){++aliases;check96(ptr==c.eud109_grp_pointer109(grp),"GRP aliases differ");continue;}
  const auto& raw=grp->source_bytes105;total+=raw.size();const size_t count=(raw[0]|unsigned(raw[1])<<8)&0x7fff;
  // Independent expected resident image: rebase only declared header pointers.
  auto resident=raw;for(size_t f=0;f<count;++f){size_t a=10+8*f;uint32_t off=raw[a]|uint32_t(raw[a+1])<<8|uint32_t(raw[a+2])<<16|uint32_t(raw[a+3])<<24;uint32_t p=ptr+(off&0x7fffffffu);for(unsigned b=0;b<4;++b)resident[a+b]=uint8_t(p>>(8*b));}
  for(size_t at=0;at<resident.size();at+=4){uint32_t expected=0,actual=0;for(unsigned b=0;b<4&&at+b<resident.size();++b)expected|=uint32_t(resident[at+b])<<(8*b);check96(c.eud109_readonly_image_grp109(ptr+at,actual)&&actual==expected,"Resident source/declared pointer bytes differ");++checked;}
 }
 check96(aliases>0&&checked>1000,"GRP identity fixture lacks aliases/source coverage");uint32_t value=0;for(unsigned address:{0x51ceccu,0x51de6cu,0x01fffffcu,0x10000000u})check96(!c.eud109_readonly_image_grp109(address,value),"GRP reader claimed adjacent region");
 // Reference loader flags: countbit15 is retained in memory, offsetbit31
 // is stripped only from declared data fields. The allocation size is fixed.
 auto& flagged=const_cast<grp_t*>(c.global_st.image_grp[517])->source_bytes105;
 const auto sourceBefore=flagged;const uint32_t flaggedBase=c.eud109_grp_pointer109(c.global_st.image_grp[517]);
 const auto unflaggedCount=c.eud95_read_bytes(flaggedBase,2),unflaggedPointer=c.eud95_read_bytes(flaggedBase+10,4);
 flagged[1]|=0x80;flagged[13]|=0x80;
 check96(c.eud95_read_bytes(flaggedBase,2)==(unflaggedCount|0x8000u),"Resident GRP countflag was erased");
 check96(c.eud95_read_bytes(flaggedBase+10,4)==unflaggedPointer,"Resident GRP pointerflag was not masked");
 flagged=sourceBefore;
 const uint32_t at=0x51d6e4,original=c.eud95_read(at);c.eud95_write(at,original-1);check96(c.eud95_read(at)==original-1,"Destructive GRP pointer reader lost arithmetic");reject96([&]{net_save();},"Incomplete GRP read could be saved");c.eud95_write(at,original);check96(c.eud95_read_shadow.empty(),"GRP pointer read not restored");
 auto saved=net_save();net_restore(saved);check96(c.eud95_read(at)==original,"GRP pointer changed on restore");check96(c.global_st.image_grp[517]->source_bytes105==sourceBefore,"GRP shadow/restore changed immutable source");
 std::cout<<"PASS GRP array pointers="<<pointers<<" aliases="<<aliases<<" sourceBytes="<<total<<" residentWords="<<checked<<"; bounds and destructive-reader guard\n";
}
static void scene109(const std::string& map,bool changed,unsigned timing,bool network){
 open109(map,timing,network);std::vector<uint64_t> hashes;std::vector<uint8_t> saved,atSave;constexpr int frames=360;
 for(int f=0;f<frames;++f){step109();check96(g_ui->rep.game_speed==6&&word109(0x6cdfd4)==6,"Scenario fastest index changed");hashes.push_back(sync89());if(f==11){saved=network?net_save():save_game();atSave=world_bytes89();}}
 auto expected=changed?UnitTypes::Terran_Barracks:UnitTypes::Zerg_Infested_Command_Center;
 check96(find89(expected,0)!=nullptr&&find89(UnitTypes::Terran_Command_Center,6)==nullptr,"Actual authored infestation did not use DAT result");check96(g_campaign->ai_error.empty(),"Unexpected scenario AI error");
 const auto final=world_bytes89(),replay=native_replay::save();if(network)net_restore(saved);else restore_game(saved);compare_world89(atSave,"Infestation saved world differs");while(g_ui->st.current_frame<frames)step109();compare_world89(final,"Infestation save continuation differs");
 native_replay::open(replay.data(),replay.size());for(int f=0;f<frames;++f){step109();check96(sync89()==hashes[f],"Infestation replay exact hash differs");}compare_world89(final,"Infestation replay final world differs");
 std::cout<<"PASS real infestation result="<<unsigned(expected)<<" timing="<<timing<<" network="<<network<<" save/replay360\n";
}
static unit_t* marine109(int x){for(auto*u:ptr(g_ui->st.player_units[0]))if(u->unit_type->id==UnitTypes::Terran_Marine&&u->position.x==x)return u;return nullptr;}
static uint64_t pixels109(){
 // Compare the actual middle sprite at a fixed viewport, independent of replay
 // chrome and free-camera selection. This rectangle includes both silhouettes.
 g_ui->screen_pos={128,128};g_ui->fog_player=0;render89();uint64_t h=1469598103934665603ull;auto* p=openbw_framebuffer();const size_t width=openbw_framebuffer_width();
 for(unsigned y=80;y<176;++y)h=native_save::hash_bytes(p+(y*width+208)*4,96*4,h);return h;
}
static void alias_guards109(const std::string& map){
 open109(map);g_campaign->eud95_initialize();auto& c=*g_campaign;auto* old=marine109(256);check96(old&&old->sprite->main_image,"Missing Marine render fixture");const auto* original=old->sprite->main_image->grp;const auto* ghost=c.global_st.image_grp[228];const uint32_t target=c.eud109_grp_pointer109(ghost),address=0x51ced0+239*4;
 const auto snapshot=world_bytes89();for(uint32_t bad:{0u,target+1,target+4,0xdeadbeefu}){check96(!c.eud95_write_dword(address,bad),"Foreign/interior/null GRP alias admitted");compare_world89(snapshot,"Invalid GRP target changed world");}
 const uint32_t oldPointer=c.eud95_read(address);c.eud95_write(address,oldPointer-1);const auto incomplete=world_bytes89();
 reject96([&]{c.create_initial_unit(c.get_unit_type(UnitTypes::Terran_Marine),{384,256},0);},"Partial GRP alias silently used old image binding");compare_world89(incomplete,"Rejected partial alias created native state");c.eud95_write(address,oldPointer);
 c.eud95_write(address,target);check96(old->sprite->main_image->grp==original,"Existing image rebound after table change");
 auto* newer=c.create_initial_unit(c.get_unit_type(UnitTypes::Terran_Marine),{384,256},0);check96(newer&&newer->sprite->main_image->grp==ghost,"New image ignored live GRP alias");
 c.eud95_write(address,c.eud109_grp_pointer109(original));check96(newer->sprite->main_image->grp==ghost&&old->sprite->main_image->grp==original,"Restoring table rebound existing images");
 c.eud105_validate_images105();const auto hash=sync89();newer->sprite->main_image->grp=original;check96(sync89()!=hash,"Live old alias omitted from hash");newer->sprite->main_image->grp=ghost;
 auto saved=net_save();const auto world=world_bytes89();net_restore(saved);compare_world89(world,"Saved old/new image aliases differ");
 const auto key=c.st.eud95.dat_overrides[address];c.st.eud95.dat_overrides[address]=target+4;reject96([&]{net_save();},"Malformed saved GRP alias admitted");c.st.eud95.dat_overrides[address]=key;
 // Untouched types keep the historical association guard.
 open109(map);g_campaign->eud95_initialize();old=marine109(256);const auto* savedGrp=old->sprite->main_image->grp;old->sprite->main_image->grp=g_ui->global_st.image_grp[228];reject96([&]{net_save();},"Untouched forged image association admitted");old->sprite->main_image->grp=savedGrp;
 std::cout<<"PASS GRP alias live creation/old bindings, restore-original history, source bounds, canonical hash/save and untouched association guards\n";
}
static uint64_t alias_scene109(const std::string& map,bool changed,unsigned timing,bool network){
 open109(map,timing,network);g_ui->screen_pos={128,128};std::vector<uint64_t> hashes;std::vector<uint8_t> saved,atSave;uint64_t pixels=0;constexpr int frames=144;
 for(int f=0;f<frames;++f){step109();hashes.push_back(sync89());if(f==47){saved=network?net_save():save_game();atSave=world_bytes89();}}
 auto* a=marine109(256);auto*b=marine109(384);auto*d=marine109(512);check96(a&&b&&d,"Authored GRP create stages missing");
 check96(a->sprite->main_image->grp==g_ui->global_st.image_grp[239]&&d->sprite->main_image->grp==a->sprite->main_image->grp,"Before/after images lost original binding");
 check96(b->sprite->main_image->grp==g_ui->global_st.image_grp[changed?228:239],"Middle authored image binding differs");pixels=pixels109();
 const auto final=world_bytes89(),replay=native_replay::save();if(network)net_restore(saved);else restore_game(saved);compare_world89(atSave,"Alias saved state differs");while(g_ui->st.current_frame<frames)step109();compare_world89(final,"Alias saved continuation differs");check96(pixels109()==pixels,"Alias save restored different pixels");
 native_replay::open(replay.data(),replay.size());for(int f=0;f<frames;++f){step109();check96(sync89()==hashes[f],"Alias replay exact hash differs");}compare_world89(final,"Alias replay state differs");check96(pixels109()==pixels,"Alias replay pixels differ");return pixels;
}
static int probe109(int argc,char**argv){
 core89(argv[1]);close_game();open_archive(3,argv[2]);auto chk=read_asset(3,"staredit/scenario.chk");auto owners=owner_bytes89(chk,"OWNR"),side=owner_bytes89(chk,"SIDE");int races[8]{},controllers[8]{},humans=0,owner=-1;bool solo=std::atoi(argv[3])!=0;
 for(int p=0;p<8;++p){races[p]=side[p]<3?side[p]:1;if(owners[p]==6||owners[p]==2){if(owner<0)owner=p;controllers[p]=solo&&p!=owner?0:1;if(controllers[p]==1)++humans;}else if(owners[p]==5||owners[p]==1)controllers[p]=2;}
 need89(owner==0,"This focused probe expects first owner0");configured_init(640,480,owner,races,controllers,2,true,false,!solo&&humans>1,nullptr,false,false,true,nullptr,nullptr,owner,std::atoi(argv[4]),24);
 for(int f=0;f<std::atoi(argv[5])&&!g_ui->outcome;++f)step109();
 std::cout<<"RESULT probe engine="<<native_replay::ENGINE<<" frame="<<g_ui->st.current_frame<<" units="<<all89()<<" payload="<<g_ui->st.eud95.payload_executed<<" outcome="<<g_ui->outcome<<"\n";return 0;
}
int main(int argc,char**argv){try{std::cout<<std::unitbuf;if(argc==6)return probe109(argc,argv);check96(argc==3,"Usage common109 DATA FIXTURES");core89(argv[1]);const std::string folder=argv[2],yes=folder+"/eud-common109.scx",no=folder+"/eud-common109-control.scx";fields109(no);grps109(no);const auto aliasYes=folder+"/eud-grp-alias109.scx",aliasNo=folder+"/eud-grp-alias109-control.scx";alias_guards109(aliasNo);for(unsigned timing:{1u,2u})for(bool network:{false,true}){scene109(no,false,timing,network);scene109(yes,true,timing,network);check96(alias_scene109(aliasYes,true,timing,network)!=alias_scene109(aliasNo,false,timing,network),"Omitted alias write did not change actual rendered pixels");}close_game();std::cout<<"RESULT {\"engineVersion\":"<<native_replay::ENGINE<<",\"checks\":"<<checks96<<",\"passed\":true,\"realInfestation\":true,\"omittedWriteControl\":true,\"residentGrpPixelsReadOnly\":true,\"ownedGrpAliasRemap\":true,\"renderedAliasCounterfactual\":true,\"recordedFrames\":4032,\"replayFrames\":4032}\n";return 0;}catch(const std::exception&e){std::cerr<<"FAIL: "<<e.what()<<'\n';if(g_campaign)for(const auto&p:g_campaign->eud95_read_shadow)std::cerr<<"SHADOW "<<std::hex<<p.first<<" original="<<p.second.first<<" pending="<<p.second.second<<std::dec<<"\n";return 1;}}
