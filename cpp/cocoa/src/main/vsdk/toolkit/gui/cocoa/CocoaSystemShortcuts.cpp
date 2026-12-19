#include <dlfcn.h>

#include "vsdk/toolkit/gui/cocoa/CocoaSystemShortcuts.h"

bool CocoaSystemShortcuts::setEnabled(bool enabled)
{
    typedef int (*DefaultConnection)();
    typedef int (*SetOperatingMode)(int connection, int mode);
    const DefaultConnection defaultConnection =
        reinterpret_cast<DefaultConnection>(dlsym(RTLD_DEFAULT, "_CGSDefaultConnection"));
    const SetOperatingMode setOperatingMode =
        reinterpret_cast<SetOperatingMode>(dlsym(RTLD_DEFAULT, "CGSSetGlobalHotKeyOperatingMode"));
    if (defaultConnection == nullptr || setOperatingMode == nullptr)
    {
        return false;
    }
    return setOperatingMode(defaultConnection(), enabled ? +MODE_ENABLE : +MODE_DISABLE) == 0;
}
