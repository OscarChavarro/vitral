#ifndef __VITRAL_XLIB_WINDOW_STATE__
#define __VITRAL_XLIB_WINDOW_STATE__

struct _XDisplay;

/**
What the X11 driver of SDL 2.0.20 tells the window manager and reads from it:
whether there is one of the Extended Window Manager Hints, the decorations of
Motif and the _NET_WM_STATE of the window (the flags of VideoWindow).  The
atoms are the ones of XlibVideoDriver.
*/
class XlibWindowState {
private:
    static int checkWindowManagerError(_XDisplay *errorDisplay, void *event);

public:
    static bool hasWindowManager(_XDisplay *display);
    static void setBordered(_XDisplay *display, unsigned long window, bool border);
    static void setNetWMState(_XDisplay *display, unsigned long window, const unsigned long *atoms, int flags);
    static int getNetWMState(_XDisplay *display, unsigned long window, const unsigned long *atoms);
};

#endif
