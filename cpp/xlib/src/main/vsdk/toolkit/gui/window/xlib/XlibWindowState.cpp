#include <cstring>
#include <X11/Xatom.h>
#include <X11/Xlib.h>

#include "vsdk/toolkit/gui/window/VideoWindow.h"
#include "vsdk/toolkit/gui/window/xlib/XlibVideoDriver.h"
#include "vsdk/toolkit/gui/window/xlib/XlibWindowState.h"

/**
Ignores the errors while the window manager is checked: SDL ignores BadWindow,
and gives the others to the handler that was there.
*/
int
XlibWindowState::checkWindowManagerError(_XDisplay *errorDisplay, void *event) {
    return 0;
}

/**
There is a window manager of the Extended Window Manager Hints when the window
of _NET_SUPPORTING_WM_CHECK of the root window points to itself (X11_CheckWindowManager).
*/
bool
XlibWindowState::hasWindowManager(_XDisplay *display) {
    Atom realType;
    int realFormat;
    unsigned long itemsRead = 0;
    unsigned long itemsLeft = 0;
    unsigned char *propdata = nullptr;
    Window wmWindow = 0;

    XSync(display, False);
    XErrorHandler previous = XSetErrorHandler(reinterpret_cast<XErrorHandler>(checkWindowManagerError));
    const Atom supportingWmCheck = XInternAtom(display, "_NET_SUPPORTING_WM_CHECK", False);
    int status = XGetWindowProperty(display, DefaultRootWindow(display), supportingWmCheck, 0L, 1L, False, XA_WINDOW,
                                    &realType, &realFormat, &itemsRead, &itemsLeft, &propdata);
    if (status == Success) {
        if (itemsRead != 0) {
            wmWindow = reinterpret_cast<Window *>(propdata)[0];
        }
        if (propdata != nullptr) {
            XFree(propdata);
            propdata = nullptr;
        }
    }
    if (wmWindow != 0) {
        status = XGetWindowProperty(display, wmWindow, supportingWmCheck, 0L, 1L, False, XA_WINDOW, &realType,
                                    &realFormat, &itemsRead, &itemsLeft, &propdata);
        if (status != Success || itemsRead == 0 || wmWindow != reinterpret_cast<Window *>(propdata)[0]) {
            wmWindow = None;
        }
        if (status == Success && propdata != nullptr) {
            XFree(propdata);
        }
    }
    XSync(display, False);
    XSetErrorHandler(previous);
    return wmWindow != 0;
}

/**
The decorations of the window manager, through _MOTIF_WM_HINTS (SetWindowBordered).
*/
void
XlibWindowState::setBordered(_XDisplay *display, unsigned long window, bool border) {
    const Atom wmHints = XInternAtom(display, "_MOTIF_WM_HINTS", True);
    if (wmHints != None) {
        const unsigned long hints[5] = {1UL << 1, 0, border ? 1UL : 0UL, 0, 0};
        XChangeProperty(display, window, wmHints, wmHints, 32, PropModeReplace,
                        reinterpret_cast<const unsigned char *>(hints), 5);
    }
}

/**
The _NET_WM_STATE of the window for its flags (X11_SetNetWMState).
*/
void
XlibWindowState::setNetWMState(_XDisplay *display, unsigned long window, const unsigned long *atoms, int flags) {
    Atom states[16];
    int count = 0;

    if ((flags & VideoWindow::WINDOW_INPUT_FOCUS) != 0) {
        states[count++] = atoms[XlibVideoDriver::NET_WM_STATE_FOCUSED];
    }
    if ((flags & VideoWindow::WINDOW_MAXIMIZED) != 0) {
        states[count++] = atoms[XlibVideoDriver::NET_WM_STATE_MAXIMIZED_VERT];
        states[count++] = atoms[XlibVideoDriver::NET_WM_STATE_MAXIMIZED_HORZ];
    }
    if ((flags & VideoWindow::WINDOW_FULLSCREEN) != 0) {
        states[count++] = atoms[XlibVideoDriver::NET_WM_STATE_FULLSCREEN];
    }
    if (count > 0) {
        XChangeProperty(display, window, atoms[XlibVideoDriver::NET_WM_STATE], XA_ATOM, 32, PropModeReplace,
                        reinterpret_cast<unsigned char *>(states), count);
    } else {
        XDeleteProperty(display, window, atoms[XlibVideoDriver::NET_WM_STATE]);
    }
}

/**
The flags of the window from its _NET_WM_STATE, and hidden when it is not mapped (X11_GetNetWMState).
*/
int
XlibWindowState::getNetWMState(_XDisplay *display, unsigned long window, const unsigned long *atoms) {
    Atom actualType;
    int actualFormat;
    unsigned long items, bytesAfter;
    unsigned char *propertyValue = nullptr;
    int flags = 0;

    if (XGetWindowProperty(display, window, atoms[XlibVideoDriver::NET_WM_STATE], 0L, 1024L, False, XA_ATOM,
                           &actualType, &actualFormat, &items, &bytesAfter, &propertyValue) == Success) {
        const Atom *states = reinterpret_cast<const Atom *>(propertyValue);
        int maximized = 0;
        bool fullscreen = false;
        for (unsigned long i = 0; i < items; ++i) {
            if (states[i] == atoms[XlibVideoDriver::NET_WM_STATE_HIDDEN]) {
                flags |= VideoWindow::WINDOW_HIDDEN;
            } else if (states[i] == atoms[XlibVideoDriver::NET_WM_STATE_FOCUSED]) {
                flags |= VideoWindow::WINDOW_INPUT_FOCUS;
            } else if (states[i] == atoms[XlibVideoDriver::NET_WM_STATE_MAXIMIZED_VERT]) {
                maximized |= 1;
            } else if (states[i] == atoms[XlibVideoDriver::NET_WM_STATE_MAXIMIZED_HORZ]) {
                maximized |= 2;
            } else if (states[i] == atoms[XlibVideoDriver::NET_WM_STATE_FULLSCREEN]) {
                fullscreen = true;
            }
        }
        if (maximized == 3) {
            flags |= VideoWindow::WINDOW_MAXIMIZED;
        }
        if (fullscreen) {
            flags |= VideoWindow::WINDOW_FULLSCREEN;
        }

        // If the window is unmapped, numItems will be zero and
        // _NET_WM_STATE_HIDDEN will not be set
        XWindowAttributes attributes;
        memset(&attributes, 0, sizeof(attributes));
        XGetWindowAttributes(display, window, &attributes);
        if (attributes.map_state == IsUnmapped) {
            flags |= VideoWindow::WINDOW_HIDDEN;
        }
        XFree(propertyValue);
    }
    return flags;
}
