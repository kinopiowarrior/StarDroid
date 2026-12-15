#ifdef _WIN32
#include <fcntl.h>
#include <unistd.h>
#include <cerrno>
#include <cstdlib>
#include <cstdio>
#define O_DIRECTORY 0
#define O_NOFOLLOW 0
#define O_CLOEXEC 0
#define O_NONBLOCK 0
// This probe only opens the original Classic archives. Refuse HD pack requests.
inline int openat(int, const char*, int){errno=ENOSYS;return -1;}
inline ssize_t pread(int,void*,size_t,off_t){errno=ENOSYS;return -1;}
#endif
