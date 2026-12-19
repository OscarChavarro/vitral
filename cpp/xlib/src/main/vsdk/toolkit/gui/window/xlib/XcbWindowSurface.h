#ifndef __VITRAL_XCB_WINDOW_SURFACE__
#define __VITRAL_XCB_WINDOW_SURFACE__

#include <xcb/xcb.h>

#include "vsdk/toolkit/gui/window/WindowSurface.h"

class XcbWindowImage;

/**
The pixels of a window of the X server of the DISPLAY variable, with a connection of its own, as the framebuffer of
the X11 driver of SDL (video/x11/SDL_x11framebuffer.c): with MIT-SHM when the server shares the memory, and with the
plain image request when not.  Unlike SDL, it does not wait for the server after each frame: it has two images of the
window (XcbWindowImage) used in turn, a frame is drawn into one while the server copies the other, and it waits for the
server only before a frame is drawn again into an image.  The pixels of the window are the same.

XCB is used instead of Xlib because it returns the error of the request that attaches the shared memory, where Xlib
needs a global error handler.
*/
class XcbWindowSurface : public WindowSurface {
private:
    xcb_connection_t *connection;
    const xcb_window_t window;
    xcb_gcontext_t context;
    unsigned char depth;
    int scanlinePad;
    bool canShare;
    PixelFormat format;
    // The two images of the window: the next frame is drawn into 'drawn' while the server copies 'shown'
    XcbWindowImage *drawn;
    XcbWindowImage *shown;

    void init();
    void freeImages();

public:
    /**
    The surface of the X11 window inWindow.
    */
    explicit XcbWindowSurface(unsigned long inWindow);

    ~XcbWindowSurface() override;

    XcbWindowSurface(const XcbWindowSurface &) = delete;
    XcbWindowSurface &operator=(const XcbWindowSurface &) = delete;

    const PixelFormat &getFormat() const override;
    unsigned char *beginFrame(int width, int height) override;
    int getPitch() const override;
    void endFrame() override;
};

/**
Empty when the X server could not be reached or when its pixels are not of 16 or 32 bits with red, green and blue
masks.
*/
inline const PixelFormat &
XcbWindowSurface::getFormat() const {
    return format;
}

#endif
