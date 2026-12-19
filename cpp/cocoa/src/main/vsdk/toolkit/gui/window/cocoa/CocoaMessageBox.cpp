#include "vsdk/toolkit/gui/window/NativeMessageBox.h"
#include "vsdk/toolkit/gui/window/cocoa/CocoaWindowBridge.h"

/**
The message box of macOS: an NSAlert of the bridge of Cocoa (Cocoa_ShowMessageBox of SDL 2.0.20).
*/
bool NativeMessageBox::show(const char *title, const char *message)
{
    return CocoaWindowBridge::showMessage(title, message);
}
