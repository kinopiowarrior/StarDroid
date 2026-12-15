// These host-side probes use the production engine and caller-provided archives.
#define main legacy_fixture236
#include "native_ums_triggers89.cpp"
#undef main
#include "compare236/recheck.inc"
#include "compare236/voices.inc"
#include "compare236/faces.inc"
int main(int argc, char** argv) {
    if (argc < 3) return 2;
    std::string probe=argv[1];
    if (probe=="spells") return recheck236(argc-1,argv+1);
    if (probe=="voices") return voices236(argc-1,argv+1);
    if (probe=="faces" && argc==4) return faces236(argc-1,argv+1);
    return 2;
}
