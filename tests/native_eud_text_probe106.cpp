#define main text106_retained_main
#include "native_ums_integration89.cpp"
#undef main
static std::string hex106(const std::string& s){const char* d="0123456789abcdef";std::string r;for(unsigned char c:s){r+=d[c>>4];r+=d[c&15];}return r;}
int main(int argc,char**argv){try{
 std::cout<<std::unitbuf;need89((argc==4||argc==5),"Usage CORE MAP SOLO [SAVE]");core89(argv[1]);close_game();open_archive(3,argv[2]);auto chk=read_asset(3,"staredit/scenario.chk");auto owners=owner_bytes89(chk,"OWNR"),sides=owner_bytes89(chk,"SIDE");int races[8]{},controllers[8]{};bool solo=std::atoi(argv[3])!=0;int viewer=-1;
 for(int p=0;p<8;++p){races[p]=sides[p]<3?sides[p]:1;if(owners[p]==6||owners[p]==2){if(viewer<0)viewer=p;controllers[p]=solo&&p!=viewer?0:1;}else if(owners[p]==5||owners[p]==1)controllers[p]=2;}
 configured_init(640,480,viewer,races,controllers,2,true,false,!solo,nullptr,false,false,true,nullptr,nullptr,viewer,1,24);auto& c=*g_campaign;c.eud95_initialize();
 std::cout<<"LOAD decodedCount="<<c.game_st.map_strings.size()<<" rawBytes="<<c.game_st.eud_strings95.size()<<" vmBytes="<<c.st.eud95.strings.size()<<" decoded102="<<(c.game_st.map_strings.size()>101?c.game_st.map_strings.at(101).size():0)<<" live102="<<c.eud96_live_text96(102).size()<<"\n";
 for(unsigned f=0;f<120;++f){if(net_active){if(c.st.current_frame%4==0){std::array<std::vector<uint8_t>,8>b;net_apply_all(b);}net_step();}else native_step();if(f==31&&argc==5){auto bytes=net_save();std::ofstream out(argv[4],std::ios::binary);out.write(reinterpret_cast<const char*>(bytes.data()),bytes.size());need89(out.good(),"Save export failed");}if(f<3||f==31||f==119)std::cout<<"SNAP frame="<<c.st.current_frame<<" wire="<<hex106(c.eud96_text_view96())<<"\n";}
 close_game();return 0;
}catch(const std::exception&e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
