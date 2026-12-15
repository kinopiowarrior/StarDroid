#include "../native/remastered/runtime.h"
#include <cstdio>
int main(int argc,char**argv){
    if(argc!=2)return 2;
    try {const int count=stardroid::remastered::live::configure(argv[1],false);std::printf("%d\n",count);return count>0?0:1;}
    catch(const std::exception& e){std::fprintf(stderr,"%s\n",e.what());return 1;}
}
