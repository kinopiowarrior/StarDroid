#include "../native/remastered/casc_import.h"
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <string>
#include "CascLib.h"
#include <cerrno>
#include <unistd.h>
#include <sys/syscall.h>
// Fault injection applies only to this standalone regression executable.
extern "C" int fsync(int fd) {
    if (std::getenv("STARDROID_TEST_FSYNC_FAIL")) { errno = EIO; return -1; }
    return int(::syscall(SYS_fsync, fd));
}
int main(int argc,char**argv){
    if (argc == 4 && std::string(argv[1]) == "--locate") {
        HANDLE storage=nullptr, file=nullptr;
        if (!CascOpenStorage(argv[2],0,&storage)) return 10;
        if (!CascOpenFile(storage,argv[3],0,0,&file)) { CascCloseStorage(storage); return 11; }
        CASC_FILE_FULL_INFO info{};size_t needed=0;
        bool ok=CascGetFileInfo(file,CascFileFullInfo,&info,sizeof(info),&needed);
        if (ok) std::printf("%s\t%llu\t%llu\n",info.DataFileName,(unsigned long long)info.SegmentOffset,(unsigned long long)info.EncodedSize);
        CascCloseFile(file);CascCloseStorage(storage);return ok?0:12;
    }
    if(argc<3){std::fprintf(stderr,"usage: test INSTALL OUTPUT [cancel-after-bytes]\n");return 2;}
    uint64_t cancel=argc>3?std::strtoull(argv[3],nullptr,10):UINT64_MAX;
    size_t callbacks=0;uint64_t prior=0;bool ordered=true;
    auto r=stardroid::remastered::import_installation(argv[1],argv[2],[&](size_t done,size_t total,uint64_t bytes,uint64_t all,const std::string&path){
        ++callbacks;ordered &= bytes>=prior && bytes<=all && done<=total;prior=bytes;
        return bytes<cancel;
    });
    std::printf("success=%d cancelled=%d files=%zu sprites=%zu bytes=%llu callbacks=%zu ordered=%d error=%s\n",int(r.success),int(r.cancelled),r.files,r.sprite_files,(unsigned long long)r.bytes,callbacks,int(ordered),r.error.c_str());
    return (r.success && ordered)?0:(r.cancelled?3:1);
}
