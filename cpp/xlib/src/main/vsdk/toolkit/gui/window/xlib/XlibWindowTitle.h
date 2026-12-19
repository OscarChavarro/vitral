#ifndef __VITRAL_XLIB_WINDOW_TITLE__
#define __VITRAL_XLIB_WINDOW_TITLE__

#include <X11/Xlib.h>

/**
The title of an X window, as SDL_X11_SetWindowTitle of SDL 2.0.20 wrote it: WM_NAME in the encoding of the locale and
_NET_WM_NAME in UTF-8.
*/
class XlibWindowTitle {
public:
    static void set(Display *display, Window window, const char *title);
};

#endif
