// Independent full-runtime attack, save validation and genuine157 migration.
#define main integration89_main
#include "native_ums_integration89.cpp"
#undef main
#include "native_ai_attack158.h"
#include "native_ai_island158.h"
#include "native_ai_migration158.h"
int main(int argc,char** argv) {try {
    std::cout.setf(std::ios::unitbuf);
    need89(argc==3,"CORE_DIR GENUINE157_FIXTURE_DIR required");core89(argv[1]);
    const int before=checks89;attack_regressions158();const int attacks=checks89-before;
    island_regressions158(argv[1]);const int islands=checks89-before-attacks;
    migration_regressions158(argv[2]);const int migration=checks89-before-attacks-islands;
    close_game();std::cout<<"RESULT {\"testedBuild\":158,\"passed\":true,\"attackChecks\":"
        <<attacks<<",\"islandChecks\":"<<islands<<",\"migrationChecks\":"<<migration
        <<",\"genuine157Saves\":2,\"sourceSaveSchema\":22,\"targetSaveSchema\":23,"
        "\"migrationContinuationFrames\":1440,\"physicalAndroidTested\":false}\n";
    return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
