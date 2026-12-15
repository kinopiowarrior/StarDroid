// Keep this probe free of unrelated global destructors. Android object symbols
// must not register a Recorder destructor: late HD worker scopes may still run
// while the process destroys the global pack owners.
#include "../native/diagnostics159.h"
int main() {
    auto& r=native_diagnostics159::recorder();
    r.set_enabled(false);
    return r.enabled()?1:0;
}
