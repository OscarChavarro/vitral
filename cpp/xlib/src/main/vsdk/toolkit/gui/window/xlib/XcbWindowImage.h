#ifndef __VITRAL_XCB_WINDOW_IMAGE__
#define __VITRAL_XCB_WINDOW_IMAGE__

#include <xcb/shm.h>
#include <xcb/xcb.h>

/**
One image of the pixels of a window, as the framebuffer of the X11 driver of SDL (video/x11/SDL_x11framebuffer.c): in
memory shared with the X server (MIT-SHM) when the server attaches it, else in the memory of the program.

The image is sent to the window without waiting for the server.  The server answers the requests in order, so the
answer to the request that follows the copy says that the server is done with the pixels: waitCopied waits for it
before the pixels are written again.  Two images used in turn let the program draw a frame while the server copies the
previous one.  The connection belongs to the caller and must live longer than the image.
*/
class XcbWindowImage {
private:
    xcb_connection_t *const connection;
    const int width;
    const int height;
    const int pitch;
    unsigned char *pixels;
    bool shared;
    xcb_shm_seg_t segment;
    xcb_get_input_focus_cookie_t copied;
    bool copying;

public:
    /**
    An image of inWidth x inHeight pixels with rows of inPitch bytes, in shared memory when canShare and the server
    attaches it.  As SDL, the segment is marked for removal once attached, so it goes away with the program.
    */
    XcbWindowImage(xcb_connection_t *inConnection, bool canShare, int inWidth, int inHeight, int inPitch);

    ~XcbWindowImage();

    XcbWindowImage(const XcbWindowImage &) = delete;
    XcbWindowImage &operator=(const XcbWindowImage &) = delete;

    unsigned char *getPixels() const;
    int getWidth() const;
    int getHeight() const;
    int getPitch() const;

    void send(xcb_window_t window, xcb_gcontext_t context, unsigned char depth);

    void waitCopied();
};

inline unsigned char *
XcbWindowImage::getPixels() const {
    return pixels;
}

inline int
XcbWindowImage::getWidth() const {
    return width;
}

inline int
XcbWindowImage::getHeight() const {
    return height;
}

inline int
XcbWindowImage::getPitch() const {
    return pitch;
}

#endif
