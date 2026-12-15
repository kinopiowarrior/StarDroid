#pragma once
// An isolated Windows probe receives exactly one test on stdin and exits.
#include <cstdlib>
inline int fork(){return 0;}
inline int waitpid(int,int*,int){std::abort();}
#define WIFEXITED(s) 0
#define WEXITSTATUS(s) 1
