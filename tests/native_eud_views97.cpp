// Imported image-index ABI and per-owner camera views, independent of rendering.
// Test99 extends filename columns from read shadows to persistent typed DAT.
#define EUD_CAMERA95_NO_MAIN
#include "native_eud_camera95.cpp"
#undef EUD_CAMERA95_NO_MAIN
struct ViewColumn97 {uint32_t base,offset;int image_type_t::* member;};
static constexpr ViewColumn97 columns97[]{
 {0x668aa0,0,&image_type_t::grp_filename_index},
 {0x66c538,14*999,&image_type_t::shield_filename_index},
 {0x66b1b0,18*999,&image_type_t::attack_filename_index},
 {0x66a210,22*999,&image_type_t::damage_filename_index},
 {0x667b00,26*999,&image_type_t::special_filename_index},
 {0x666778,30*999,&image_type_t::landing_dust_filename_index},
 {0x66d8c0,34*999,&image_type_t::lift_off_filename_index}
};
static uint32_t little97(const a_vector<uint8_t>& bytes,size_t at){return uint32_t(bytes.at(at))|uint32_t(bytes.at(at+1))<<8|uint32_t(bytes.at(at+2))<<16|uint32_t(bytes.at(at+3))<<24;}
static std::pair<uint64_t,uint64_t> content97(){
 // Every EUD API access deliberately increments diagnostic counters. Compare
 // all other saved/hashed state while keeping those counters intact afterward.
 auto& e=g_campaign->st.eud95;auto reads=e.reads,writes=e.writes;e.reads=e.writes=0;
 auto result=std::make_pair(world89(),sync89());e.reads=reads;e.writes=writes;return result;
}
static void shadow97(uint32_t address,uint32_t expected){
 auto& c=*g_campaign;require95(c.eud95_read(address)==expected,"Read-only view differs from its original value");
 c.eud95_write(address,expected-0x1234567u);
 require95(c.eud95_read(address)==expected-0x1234567u,"Destructive view read did not retain temporary arithmetic");
 c.eud95_write(address,0xa5a5a5a5u,0x00ff00ffu);
 require95(c.eud95_read(address)==(((expected-0x1234567u)&0xff00ff00u)|0x00a500a5u),"Masked view shadow lost unrelated bits");
 c.eud95_write(address,expected);
 require95(c.eud95_read(address)==expected&&c.eud95_read_shadow.empty(),"Restored view leaked a persistent shadow");
}
static void views97(const std::string& map){
 load95(map);auto& c=*g_campaign;c.eud95_initialize();
 auto raw=read_asset(-1,"arr\\images.dat");require95(raw.size()==38*999,"Unexpected original images.dat length");
 auto content=content97();auto overrides=c.st.eud95.dat_overrides;
 for(const auto& column:columns97){
  for(unsigned i=0;i<999;++i){
   uint32_t expected=little97(raw,column.offset+4*i);shadow97(column.base+4*i,expected);
   require95(uint32_t(c.game_st.image_types.vec[i].*column.member)==expected,"Read shadow changed a native image filename index");
   require95(uint32_t(c.global_st.image_types.vec[i].*column.member)==expected,"Read shadow changed an immutable image filename index");
  }
  uint32_t untouched=0xfaceb00c;
  require95(!c.eud97_readonly_image_indices97(column.base+1,untouched)&&untouched==0xfaceb00c,"Unaligned image view admitted");
  require95(!c.eud97_readonly_image_indices97(column.base+999*4,untouched)&&untouched==0xfaceb00c,"Image view escaped its999 entries");
 }
 // Every filename write now persists via the typed DAT overlay. Each exact
 // source value was restored above; drop only those test-generated redundant
 // entries before the independent read-only camera assertions below.
 for(const auto& column:columns97)for(unsigned i=0;i<999;++i){
  const uint32_t address=column.base+i*4;
  require95(c.st.eud95.dat_overrides.at(address)==little97(raw,column.offset+i*4),"Restored image filename overlay differs");
 }
 c.st.eud95.dat_overrides=overrides;
 require95(content97()==content,"Restored image fields changed saved/hash contents beyond access counters");
 require95(c.eud95_read(0x66d3dcu)==little97(raw,14*999+937*4),"Actual GodTower shield row937 read is incorrect");

 const auto originalCameras=c.st.eud_cameras95;const int ownerBefore=c.st.eud95.owner;
 for(int p=0;p<8;++p)c.st.eud_cameras95[p]={p*321+31,p*257+17};
 const auto logical=c.st.eud_cameras95;
 for(auto size:{xy(320,240),xy(640,480),xy(1280,960),xy(1920,1080)})for(double scale:{0.5,1.0,2.0}){
  openbw_resize(size.x,size.y);openbw_set_view_scale(scale);command(21,size.y/5,0,0,0);
  c.screen_pos={size.x/7,size.y/9}; // Deliberately unrelated physical viewport.
  for(int p=0;p<8;++p){
   c.st.eud95.owner=p;uint32_t x=uint32_t(logical[p].x)/32,y=uint32_t(logical[p].y)/32;
   const auto physical=c.screen_pos;auto before=content97();
   shadow97(0x57f1d0,x|(y<<16));shadow97(0x628498,x);shadow97(0x6284ac,y);
   require95(c.st.eud_cameras95==logical&&c.screen_pos==physical,"Camera-tile shadow moved a canonical or physical camera");
   require95(content97()==before,"Camera view reads changed saved/hash contents beyond access counters");
  }
 }
 for(int owner:{-1,8,255}){c.st.eud95.owner=owner;require95(c.eud95_read(0x57f1d0)==(uint32_t(logical[0].x/32)|(uint32_t(logical[0].y/32)<<16)),"Invalid read context did not safely fall back to owner0");}
 c.st.eud_cameras95=originalCameras;c.st.eud95.owner=ownerBefore;
 // A lasting filename-index write is legal typed data; it does not reload
 // cached GRP/LO assets or become a pending read-only shadow.
 const auto grps=c.global_st.image_grp;const auto los=c.global_st.image_lo_offsets;
 auto heads=c.st.eud95.heads;auto cp=c.st.eud95.cp;int oldOwner=c.st.eud95.owner;
 c.st.eud95.heads[0]=0;uint32_t original=c.eud95_read(columns97[0].base);const uint32_t changed=original^0x80000000u;
 c.eud95_write(columns97[0].base,changed);
 state_functions::execute_trigger_struct execution{};c.scenario_eud_triggers95(0,execution);
 require95(c.eud95_read(columns97[0].base)==changed&&c.eud95_read_shadow.empty(),"Persistent image filename was not retained");
 require95(c.global_st.image_grp==grps&&c.global_st.image_lo_offsets==los,"Filename write reloaded cached assets");
 c.st.eud95.heads=heads;c.st.eud95.cp=cp;c.st.eud95.owner=oldOwner;
 auto saved=net_save();auto world=world89();net_restore(saved);
 require95(world89()==world&&g_campaign->eud95_read_shadow.empty(),"Restored view state leaked process-local shadows");
 require95(g_campaign->eud95_read(columns97[0].base)==changed&&g_campaign->global_st.image_grp==grps&&g_campaign->global_st.image_lo_offsets==los,"Save restore lost filename data or changed cached assets");
 std::cout<<"PASS "<<checks95<<" EUD views97 checks\n";
}
int main(int argc,char** argv){try{
 require95(argc==3,"Usage: native-eud-views97 CORE EUD_MAP");core89(argv[1]);views97(argv[2]);close_game();return 0;
}catch(const std::exception& error){std::cerr<<"FAIL after "<<checks95<<" checks: "<<error.what()<<'\n';return 1;}}
