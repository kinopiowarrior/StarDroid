#define EUD_AI96_NO_MAIN
#include "native_eud_ai96.cpp"
#undef EUD_AI96_NO_MAIN

static void open_iscript98(const std::string& map,int viewer=0) {
 close_game();open_archive(3,map);int races[8]={1,1,1,1,1,1,1,1},controllers[8]={1,1,0,0,0,0,0,0};
 configured_init(640,480,viewer,races,controllers,0,true,false,true,nullptr,false,false,true);
}
static uint32_t inspect_iscript98(uint32_t address) {
 uint32_t value=0;check96(g_campaign->eud98_readonly_iscript98(address,value),"Read-only iscript inspection failed");return value;
}
static void iscript_asset98(const std::string& map) {
 open_iscript98(map);auto& c=*g_campaign;c.eud95_initialize();
 bwgame::a_vector<uint8_t> original;c.load_data_file(original,"scripts/iscript.bin");
 check96(!original.empty()&&original==c.global_st.iscript.raw_data98,"Readable iscript is not exact native-loader input");
 const auto program=c.global_st.iscript.program_data;
 const uint32_t base=c.eud95_read(0x6d1200u);check96(base==0x75000000u,"Iscript pointer is not the canonical bounded asset address");
 for(size_t offset=0;offset<original.size();offset+=4) {
  uint32_t expected=0;for(unsigned i=0;i<4;++i)if(offset+i<original.size())expected|=uint32_t(original[offset+i])<<(i*8);
  check96(c.eud95_read(base+uint32_t(offset))==expected,"Iscript DWORD differs from original imported bytes");
 }
 const uint32_t table=c.eud95_read(base);check96(table<original.size(),"Iscript index pointer lost original file-relative form");
 for(size_t at=table;at+4<=original.size();at+=4) {
  const unsigned id=unsigned(original[at])|(unsigned(original[at+1])<<8);if(id==65535)break;
  const unsigned entry=unsigned(original[at+2])|(unsigned(original[at+3])<<8);
  check96(c.global_st.iscript.scripts.count(id)==1&&entry+8<=original.size(),"Exposed script index differs from actual native scripts");
  for(unsigned i=0;i<4;++i){const auto word=c.eud95_read(base+((entry+i)&~3u));
   check96(uint8_t(word>>(8*((entry+i)&3u)))==original[entry+i],"Relative iscript header resolution differs");}
 }
 uint32_t ignored=0;
 for(uint32_t address:{0x6d11fcu,0x6d1204u,base-4u,base+uint32_t((original.size()+3)&~size_t(3)),base+0x100000u,base+1})
  check96(!c.eud98_readonly_iscript98(address,ignored),"Iscript read escaped its asset bounds");
 const auto before=sync89();auto saved=net_save();const auto reads=c.st.eud95.reads,writes=c.st.eud95.writes;
 for(uint32_t address:{0x6d1200u,base,base+(table&~3u)}) {
  const uint32_t value=c.eud95_read(address);
  c.eud95_write(address,value^0xa55a00ffu);check96(c.eud95_read(address)==(value^0xa55a00ffu),"Iscript destructive reader lost temporary bits");
  check96(c.eud95_read_shadow.empty(),"Mutable iscript entered readonly shadow");
  c.eud95_write(address,value);check96(c.eud95_read_shadow.empty(),"Restored iscript reader left a shadow");
 }
 check96(program==c.global_st.iscript.program_data&&original==c.global_st.iscript.raw_data98,"Read operations changed native animation data");
 check96(c.st.eud95.reads==reads+6&&c.st.eud95.writes==writes+6,"Destructive readers changed unexpected audit counters");
 const auto oldSignature=native_save::assets_signature(c,&c,10),newSignature=native_save::assets_signature(c,&c,11);
 auto& alteredAsset=const_cast<bwgame::global_state&>(c.global_st).iscript.raw_data98;
 alteredAsset.back()^=1;
 check96(native_save::assets_signature(c,&c,10)==oldSignature,"Raw asset addition changed legacy schema10 identity");
 check96(native_save::assets_signature(c,&c,11)!=newSignature,"Schema11 omits newly exposed original iscript bytes");
 reject96([&]{net_restore(saved);},"Save loaded against different readable iscript asset bytes");
 alteredAsset.back()^=1;net_restore(saved);
 check96(inspect_iscript98(0x6d1200u)==base&&sync89()==before,"Iscript read state failed saved rewind");
 std::cout<<"PASS exact iscript bytes, original relative headers, bounded arena, mutable masked words and saved asset identity\n";
}

static void write_code98(campaign_ui& c,uint32_t at,const std::vector<uint8_t>& bytes) {
 for(size_t n=0;n<bytes.size();++n)c.eud95_write_bytes(0x75000000u+at+uint32_t(n),bytes[n],1);
}
static void iscript_mutation98(const std::string& map) {
 open_iscript98(map);auto& c=*g_campaign;c.eud95_initialize();
 auto* u=find89(UnitTypes::Terran_Marine,0);check96(u&&u->sprite&&u->sprite->main_image,"Missing test image");
 auto* image=u->sprite->main_image;const auto original=image->iscript_state;const auto raw=c.global_st.iscript.raw_data98;
 auto saved=net_save();const uint32_t base=0x75000000u,code=60000,sub=60030,target=60050;
 write_code98(c,code,{4,249,9,36,64,53,uint8_t(sub),uint8_t(sub>>8),5,2,7,uint8_t(target),uint8_t(target>>8)});
 write_code98(c,sub,{2,11,54});write_code98(c,target,{3,13,5,3,7,uint8_t(target),uint8_t(target>>8)});
 c.iscript_prepare_raw98(image->iscript_state);image->iscript_state.program_counter=c.iscript_raw_tag98|code;image->iscript_state.wait=0;
 {auto unit=c.make_thingy_setter(c.iscript_unit,u);auto flingy=c.make_thingy_setter(c.iscript_flingy,u);c.iscript_execute(image,image->iscript_state);}
 check96(image->offset==xy(11,9)&&(u->order_signal&64)&&image->iscript_state.wait==1,"Edited offset/signal/call/wait effects failed");
 check96(image->iscript_state.return_address==(c.iscript_raw_tag98|uint32_t(code+8)),"Raw return cursor failed");
 auto checkpoint=net_save();const auto checkpointWorld=world_bytes89();
 c.iscript_execute(image,image->iscript_state);c.iscript_execute(image,image->iscript_state);
 check96(image->offset==xy(11,13)&&image->iscript_state.wait==2,"Goto/wait continuation failed");
 const auto continued=world_bytes89();net_restore(checkpoint);compare_world89(checkpointWorld,"Raw snapshot changed image");
 image=find89(UnitTypes::Terran_Marine,0)->sprite->main_image;g_campaign->iscript_execute(image,image->iscript_state);g_campaign->iscript_execute(image,image->iscript_state);
 compare_world89(continued,"Raw snapshot continuation diverged");
 auto& live=*g_campaign;image=find89(UnitTypes::Terran_Marine,0)->sprite->main_image;
 const uint32_t header=62000,index=61980;
 write_code98(live,header,{'S','C','P','E',0,0,0,0,uint8_t(code),uint8_t(code>>8),uint8_t(target),uint8_t(target>>8)});
 write_code98(live,index,{244,1,uint8_t(header),uint8_t(header>>8),255,255});live.eud95_write(base,index);
 check96(image->iscript_state.raw_header98==original.raw_header98,"Index edit changed existing header");
 live.iscript_set_script(image,500);check96(!image->iscript_state.current_script&&image->iscript_state.raw_header98==header,"New ID lookup failed");
 live.iscript_run_anim(image,iscript_anims::Init);check96(image->offset==xy(11,9),"New header dispatch failed");
 auto newId=net_save();net_restore(newId);image=find89(UnitTypes::Terran_Marine,0)->sprite->main_image;
 check96(!image->iscript_state.current_script&&image->iscript_state.raw_mode98&&image->iscript_state.raw_header98==header,"New ID snapshot lost identity");

 // Save inside a callee's wait, then resume through its actual return.
 write_code98(*g_campaign,61000,{53,102,238,2,21,5,2,7,72,238});
 write_code98(*g_campaign,61030,{3,29,5,2,54});
 image->iscript_state.program_counter=0x40000000u|61000u;image->iscript_state.wait=0;
 g_campaign->iscript_execute(image,image->iscript_state);check96(image->iscript_state.program_counter==(0x40000000u|61034u)&&image->iscript_state.return_address==(0x40000000u|61003u),"Callee wait lost return cursor");
 auto insideCall=net_save();g_campaign->iscript_execute(image,image->iscript_state);g_campaign->iscript_execute(image,image->iscript_state);
 check96(image->offset==xy(21,29),"Return after callee wait failed");const auto afterReturn=world_bytes89();net_restore(insideCall);
 image=find89(UnitTypes::Terran_Marine,0)->sprite->main_image;g_campaign->iscript_execute(image,image->iscript_state);g_campaign->iscript_execute(image,image->iscript_state);compare_world89(afterReturn,"Saved active call failed continuation");
 net_restore(newId);image=find89(UnitTypes::Terran_Marine,0)->sprite->main_image;
 // Wait and waitrand use an unsigned BYTE in retail, including duration zero.
 for(bool random:{false,true}){
  write_code98(*g_campaign,code,random?std::vector<uint8_t>{6,0,0,2,31,5,2}:std::vector<uint8_t>{5,0,2,31,5,2});
  image->iscript_state.program_counter=0x40000000u|code;image->iscript_state.wait=0;g_campaign->iscript_execute(image,image->iscript_state);
  check96(image->iscript_state.wait==255,"Zero wait did not wrap as BYTE");
  for(unsigned n=0;n<255;++n)g_campaign->iscript_execute(image,image->iscript_state);
  check96(!image->iscript_state.wait,"Zero wait countdown did not reach zero");g_campaign->iscript_execute(image,image->iscript_state);
  check96(image->offset.x==31&&image->iscript_state.wait==1,"Zero wait did not resume");
 }
 net_restore(newId);image=find89(UnitTypes::Terran_Marine,0)->sprite->main_image;
 // Dispatch does not interpret authoring signature/type fields as guards.
 g_campaign->eud95_write(base+header,0);g_campaign->eud95_write(base+header+4,0xffffffffu);
 g_campaign->iscript_run_anim(image,iscript_anims::Init);check96(image->offset==xy(11,9),"Runtime incorrectly required header authoring metadata");
 net_restore(newId);image=find89(UnitTypes::Terran_Marine,0)->sprite->main_image;
 const auto validWorld=world_bytes89();const auto validHash=sync89();
 auto badsave=[&](const std::function<void()>& damage){damage();auto bad=net_save();net_restore(newId);reject96([&]{net_restore(bad);},"Invalid raw snapshot accepted");compare_world89(validWorld,"Rejected snapshot mutated live world");check96(sync89()==validHash,"Rejected snapshot changed hash");};
 badsave([&]{g_campaign->st.eud95.iscript_pointer98=0x12345678;});
 badsave([&]{find89(UnitTypes::Terran_Marine,0)->sprite->main_image->iscript_state.wait=-1;});
 badsave([&]{g_campaign->st.eud95.iscript_words98[base+0x100000]=1;});
 badsave([&]{find89(UnitTypes::Terran_Marine,0)->sprite->main_image->iscript_state.program_counter=0x40010000;});
 badsave([&]{find89(UnitTypes::Terran_Marine,0)->sprite->main_image->iscript_state.raw_header98=0x10000;});
 image=find89(UnitTypes::Terran_Marine,0)->sprite->main_image;
 write_code98(*g_campaign,code,{57,0,0,5,2});image->iscript_state.program_counter=0x40000000u|code;image->iscript_state.wait=0;
 check96(g_campaign->iscript_execute(image,image->iscript_state),"Untaken invalid branch rejected");
 auto failcode=[&](std::vector<uint8_t> bytes){write_code98(*g_campaign,code,bytes);image->iscript_state.program_counter=0x40000000u|code;image->iscript_state.wait=0;reject96([&]{g_campaign->iscript_execute(image,image->iscript_state);},"Malformed script not bounded");};
 failcode({7,uint8_t(code),uint8_t(code>>8)});failcode({25,0});failcode({6,9,3});failcode({255});failcode({7,0,0});
 const unsigned imageId=unsigned(image->image_type->id),scriptId=unsigned(image->image_type->iscript_id);
 write_code98(*g_campaign,index,{uint8_t(scriptId),uint8_t(scriptId>>8),uint8_t(header),uint8_t(header>>8),255,255});
 failcode({8,uint8_t(imageId),uint8_t(imageId>>8),0,0});
 net_restore(saved);auto& relocated=*g_campaign;
 std::vector<uint8_t> buffer(128,0);buffer[0]=96;buffer[16]='S';buffer[17]='C';buffer[18]='P';buffer[19]='E';buffer[24]=64;buffer[26]=88;
 buffer[64]=4;buffer[65]=17;buffer[66]=23;buffer[67]=5;buffer[68]=3;buffer[69]=7;buffer[70]=64;buffer[88]=22;
 buffer[96]=244;buffer[97]=1;buffer[98]=16;buffer[100]=255;buffer[101]=255;
 for(size_t n=0;n<buffer.size();++n)relocated.eud95_write_bytes(0x191943c8u+256+uint32_t(n),buffer[n],1);
 relocated.eud95_write(0x6d1200u,0x191943c8u+256);image=find89(UnitTypes::Terran_Marine,0)->sprite->main_image;
 relocated.iscript_set_script(image,500);relocated.iscript_run_anim(image,iscript_anims::Init);
 check96(image->offset==xy(17,23),"Relocated map-buffer script did not execute");
 auto relocation=net_save();net_restore(relocation);image=find89(UnitTypes::Terran_Marine,0)->sprite->main_image;check96(image->iscript_state.raw_header98==16,"Relocated header was not saved");
 net_restore(saved);auto& clean=*g_campaign;check96(clean.global_st.iscript.raw_data98==raw,"Mutations changed global asset");
 image=find89(UnitTypes::Terran_Marine,0)->sprite->main_image;clean.iscript_prepare_raw98(image->iscript_state);const auto pc=image->iscript_state.program_counter;
 clean.iscript_set_script(image,image->iscript_state.current_script->id);check96(image->iscript_state.raw_mode98&&image->iscript_state.program_counter==pc,"Restored baseline lost existing raw cursor");
 net_restore(saved);
 uint32_t end=uint32_t((raw.size()+3)&~size_t(3));clean.eud95_write(base+end+64,0,0);check96(!clean.st.eud95.iscript_extent98,"Mask0 allocated bytes");
 clean.eud95_write(base+end+64,0);check96(clean.st.eud95.iscript_extent98==end+68&&inspect_iscript98(base+end+64)==0,"Zero extension unreadable");
 auto zero=net_save();net_restore(zero);check96(inspect_iscript98(base+end+64)==0,"Zero extension unsaved");net_restore(saved);
 bwgame::state partial;partial.global=g_campaign->st.global;partial.game=g_campaign->st.game;partial.images_container.grow(true);
 state_functions funcs(partial);funcs.iscript_validate_state98();auto* one=partial.images_container.top();partial.images_container.pop();one->iscript_state=find89(UnitTypes::Terran_Marine,0)->sprite->main_image->iscript_state;funcs.iscript_validate_state98();
 std::cout<<"PASS native mutation, call/wait/goto/new IDs, atomic restore, bounded malformed code and partial image pools\n";
}
static void iscript_replay98(const std::string& map,bool mutableCode=false) {
 open_iscript98(map);const auto initial=sync89();open_iscript98(map,1);check96(sync89()==initial,"Iscript memory depends on local viewer");
 open_iscript98(map);std::vector<uint64_t> hashes;std::vector<uint8_t> saved;
 const uint32_t pointer=inspect_iscript98(0x6d1200u),first=inspect_iscript98(pointer);
 for(int i=0;i<120;++i){tick96();if(!mutableCode)check96(inspect_iscript98(pointer)==first,"Native animation changed original file bytes");hashes.push_back(sync89());if(i==39)saved=net_save();}
 if(mutableCode){bool edited=false;for(auto* u:ptr(g_campaign->st.player_units[0]))if(u->sprite&&u->sprite->main_image){auto* i=u->sprite->main_image;if(i->iscript_state.raw_header98==54000&&i->offset==xy(-7,9))edited=true;}check96(edited&&!g_campaign->st.eud95.iscript_words98.empty(),"Trigger replacement failed actual new-image animation");}
 const auto replay=native_replay::save();auto end=world_bytes89();net_restore(saved);
 for(int i=40;i<120;++i){tick96();check96(sync89()==hashes[i],"Iscript view changed saved continuation");}compare_world89(end,"Iscript save changed native animation state");
 for(int viewer:{-1,0,1}){native_replay::open(replay.data(),replay.size());native_replay::set_view(viewer);
  for(int i=0;i<120;++i){tick96();if(!mutableCode)check96(inspect_iscript98(0x6d1200u)==pointer&&inspect_iscript98(pointer)==first,"Replay asset view differs");check96(sync89()==hashes[i],"Iscript replay world differs");}}
 std::cout<<"PASS saved continuation and360 exact replay viewpoint frames\n";
}
#ifndef EUD_ISCRIPT98_NO_MAIN
int main(int argc,char** argv){try{
 std::cout<<std::unitbuf;check96(argc==3,"Usage native-eud-iscript98 CORE FIXTURES");core89(argv[1]);const std::string map=std::string(argv[2])+"/eud96-ai-payload.scx";
 iscript_asset98(map);iscript_mutation98(map);iscript_replay98(map);iscript_replay98(std::string(argv[2])+"/eud98-iscript-payload.scx",true);close_game();
 std::cout<<"RESULT {\"checks\":"<<checks96<<",\"replayFrames\":720,\"saveContinuation\":true,\"mutableIscriptSupported\":true}\n";return 0;
}catch(const std::exception& ex){std::cerr<<"FAIL: "<<ex.what()<<'\n';return 1;}}
#endif
