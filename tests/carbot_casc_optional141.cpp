#include "CascLib.h"
#include <cctype>
#include <cstdlib>
#include <string>

// Host-only fault injection: a real catalog can list optional files not downloaded locally.
extern "C" HANDLE __real_CascFindFirstFile(HANDLE, LPCSTR, PCASC_FIND_DATA, LPCTSTR);
extern "C" bool __real_CascFindNextFile(HANDLE, PCASC_FIND_DATA);
static void optional_unavailable(CASC_FIND_DATA* data) {
    if (!std::getenv("STARDROID_TEST_HIDE_CARBOT") || data->NameType != CascNameFull) return;
    std::string name(data->szFileName);
    for (char& c : name) c = c == '\\' ? '/' : char(std::tolower(static_cast<unsigned char>(c)));
    for (const char* prefix : {"carbot/", "hd2/carbot/", "hd2/anim/carbot/", "anim/carbot/"})
        if (name.compare(0, std::char_traits<char>::length(prefix), prefix) == 0) data->bFileAvailable = false;
}
extern "C" HANDLE __wrap_CascFindFirstFile(HANDLE storage, LPCSTR mask, PCASC_FIND_DATA data, LPCTSTR list) {
    HANDLE found = __real_CascFindFirstFile(storage, mask, data, list);
    if (found != INVALID_HANDLE_VALUE) optional_unavailable(data);
    return found;
}
extern "C" bool __wrap_CascFindNextFile(HANDLE found, PCASC_FIND_DATA data) {
    const bool next = __real_CascFindNextFile(found, data);
    if (next) optional_unavailable(data);
    return next;
}
