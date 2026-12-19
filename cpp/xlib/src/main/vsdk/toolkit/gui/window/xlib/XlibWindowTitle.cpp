#include <X11/Xatom.h>
#include <X11/Xutil.h>

#include "vsdk/toolkit/gui/window/xlib/XlibWindowTitle.h"

void
XlibWindowTitle::set(Display *display, Window window, const char *title) {
    const Atom netWmName = XInternAtom(display, "_NET_WM_NAME", False);
    char *list[1] = {const_cast<char *>(title)};
    XTextProperty property;

    if (XSupportsLocale() != True) {
        return;
    }

    const int converted = XmbTextListToTextProperty(display, list, 1, XTextStyle, &property);
    if (converted != 0) {
        // Characters that the locale can not hold, or no memory: SDL left the title as it was
        return;
    }
    XSetTextProperty(display, window, &property, XA_WM_NAME);
    XFree(property.value);

    if (Xutf8TextListToTextProperty(display, list, 1, XUTF8StringStyle, &property) == Success) {
        XSetTextProperty(display, window, &property, netWmName);
        XFree(property.value);
    }

    XFlush(display);
}
