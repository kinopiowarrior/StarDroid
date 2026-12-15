// Build against the caller's untouched build93 runtime; exports a real schema6 save.
#include STARDROID_BASELINE_RUNTIME
#include <fstream>
int main(int argc,char**argv){try{
 if(argc!=4)return 2;std::string d=argv[1];open_archive(0,d+"/StarDat.mpq");open_archive(1,d+"/BrooDat.mpq");open_archive(2,d+"/patch_rt.mpq");open_archive(3,argv[2]);
 int races[8]={1,1,1,1,1,1,1,1},controllers[8]={1,0,0,0,0,0,0,0};configured_init(640,480,0,races,controllers,2,true,false,false,nullptr,false,false,true);
 for(int i=0;i<120;i++)native_step();auto bytes=save_game();std::ofstream out(argv[3],std::ios::binary);out.write((const char*)bytes.data(),bytes.size());close_game();return out?0:1;
}catch(const std::exception&e){fprintf(stderr,"%s\n",e.what());return 1;}}
