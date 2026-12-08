#ifndef __VITRAL_XLIB_SHARED_IMAGE__
#define __VITRAL_XLIB_SHARED_IMAGE__

#include <X11/Xlib.h>
#include <X11/Xutil.h>

// A ZPixmap XImage of a visual, whose pixels live in a MIT-SHM shared memory segment when the display offers the
// extension, or in client memory otherwise. With the segment, XShmPutImage() and XShmGetImage() let the server copy
// the pixels in its own memory instead of sending them through the connection (see isExtensionUsable()).
//
// The server reads the pixels of a shared put after the request leaves the client: before the image is written again,
// waitForServer() makes sure the server is done with them (one round trip, only when a put is pending).
class XlibSharedImage {
public:
    XlibSharedImage();
    ~XlibSharedImage();
    XlibSharedImage(const XlibSharedImage &) = delete;
    XlibSharedImage &operator=(const XlibSharedImage &) = delete;

    // True when the display has the MIT-SHM extension and a segment can be attached to it: the extension can be
    // advertised but unusable, as on remote displays, where the server cannot reach the client's memory.
    static bool isExtensionUsable(Display *display);

    // Creates an image of width x height pixels, in a shared segment if shared is true and that works, otherwise in
    // client memory. Returns false when no image can be created.
    bool create(Display *display, Visual *visual, int depth, int width, int height, bool shared);
    void destroy();

    XImage *getImage() const { return image; }
    bool isShared() const { return segment != nullptr; }
    int getWidth() const { return image ? image->width : 0; }
    int getHeight() const { return image ? image->height : 0; }

    // Blocks until the server has read the pixels of the last put().
    void waitForServer();
    // Copies a rectangle of the image to a drawable, honoring the clip of the graphics context.
    void put(Drawable drawable, GC graphicsContext, int sourceX, int sourceY, int targetX, int targetY, int width,
             int height);
    // Replaces the whole image with the pixels of the drawable from (x, y); the drawable must cover that area.
    bool fetch(Drawable drawable, int x, int y);

private:
    struct Segment;

    Display *display;
    XImage *image;
    Segment *segment;
    bool putPending;

    bool createShared(Visual *visual, int depth, int width, int height);
};

#endif
