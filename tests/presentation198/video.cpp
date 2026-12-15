// Inspect the same metadata exposed by JNI to the Java playback scheduler.
#include "../../native/remastered/webm.h"
#include <iostream>
int main(int argc, char** argv) {
    if (argc != 2) return 2;
    stardroid::remastered::WebmMovie clip(argv[1]);
    for (int value : clip.scheduling_metadata()) std::cout << value << ' ';
}
