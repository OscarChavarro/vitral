#ifndef __VITRAL_XLIB_FRAMEBUFFER__
#define __VITRAL_XLIB_FRAMEBUFFER__

#include "java/util/TreeMap.h"
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <stdint.h>
#include "vsdk/toolkit/gui/framebuffer/Framebuffer.h"
#include "vsdk/toolkit/gui/framebuffer/xlib/XlibSharedImage.h"

// Framebuffer on one top-level X11 window, drawn with Xlib only (no toolkit): XDrawPoint(), XDrawLine(),
// XFillRectangle(), XDrawRectangle(), XFillPolygon(), XPutImage() and XDrawString() with a core fixed width font
// such as the X11R6 "10x20", "9x15" or "fixed".
//
// Everything is drawn on a back buffer pixmap of the window's size, and the parts that changed are copied to the
// window when the outermost endDrawing() returns and before the input waits for events (see flush()), so the
// window never shows a half drawn menu and exposures are repaired without the application.
//
// Native pixel values are X pixel values. They are read from, and written to, a client side copy of the back buffer
// (one XGetImage() per use instead of one round trip per pixel), which is sent back with XPutImage() before
// the next drawing operation.
//
// When the display offers a usable MIT-SHM extension (a local server), the client side copy and the images sent with
// putImage() live in shared memory segments (see XlibSharedImage): the server reads and writes their pixels in its
// own memory, instead of receiving or sending them through the connection.
//
// Colors: TrueColor and DirectColor visuals get exact colors from their masks; other visuals with more than one
// bit get the colors allocated with XAllocColor() on first use (the nearest one when the colormap is full);
// monochrome visuals show black and white.
class WindowSystemOptions;

class XlibFramebuffer : public Framebuffer {
public:
    static const char *const DEFAULT_FONTS[];

    XlibFramebuffer();
    ~XlibFramebuffer();
    XlibFramebuffer(const XlibFramebuffer &) = delete;
    XlibFramebuffer &operator=(const XlibFramebuffer &) = delete;

    // Connects to the display (null for $DISPLAY), loads the font (null for the first of DEFAULT_FONTS found) and
    // maps the window. The geometry is an X geometry specification, WIDTHxHEIGHT+X+Y with every part optional;
    // without it the window is as large as the work area of the desktop and asks the window manager to maximize
    // it. Returns false, with a message on the standard error, when the window cannot be created.
    bool open(const char *displayName, const char *geometry, const char *fontName, const char *title);
    // open() with the window system options of the program (-display, -geometry, -fn, -title, -iconic).
    bool open(const WindowSystemOptions &options);
    // Whether open() asks the window manager to start the window minimized (false by default).
    void setIconic(bool startIconic) { iconic = startIconic; }
    bool isIconic() const { return iconic; }
    void close();
    bool isOpen() const { return display != nullptr; }
    // Waits until the window manager maps the window, so that its first size is known. Returns false if the
    // connection is lost.
    bool waitMapped();

    Display *getDisplay() const { return display; }
    Window getWindow() const { return window; }
    const char *getFontName() const { return fontName; }
    // Whether open() may use the MIT-SHM extension (true by default); it takes effect on the next open().
    void setSharedMemoryAllowed(bool allowed) { sharedMemoryAllowed = allowed; }
    bool isSharedMemoryAllowed() const { return sharedMemoryAllowed; }
    // Whether the images go through MIT-SHM shared memory: allowed, and usable on the display that is open.
    bool isUsingSharedMemory() const { return sharedMemory; }
    // The pixel value for a 0xRRGGBB color.
    unsigned long native(uint32_t color);

    // For the input: the window has a new size; returns true when it changed and the back buffer was replaced.
    bool resize(int width, int height);
    // For the input: copies a rectangle of the back buffer to the window.
    void expose(int x, int y, int width, int height);
    // Copies what changed since the last flush to the window and sends the requests to the server.
    void flush();

    int width() const override { return surfaceWidth; }
    int height() const override { return surfaceHeight; }
    int bitsPerPixel() const override { return depthBits; }
    int fontWidth() const override { return advance; }
    int fontHeight() const override { return lineHeight; }
    int textWidth(const char *text, int byteCount) const override;
    void setClip(int x, int y, int width, int height) override;
    void resetClip() override;
    void pixel(int x, int y, uint32_t color) override;
    uint32_t nativePixel(int x, int y) const override;
    void putNativePixel(int x, int y, uint32_t value) override;
    void readNativeArea(int x, int y, int width, int height, uint32_t *values) const override;
    void writeNativeArea(int x, int y, int width, int height, const uint32_t *values) override;
    void line(int x0, int y0, int x1, int y1, uint32_t color) override;
    void fillRectangle(int x, int y, int width, int height, uint32_t color) override;
    void rectangle(int x, int y, int width, int height, uint32_t color) override;
    void fillPolygon(const int *xy, int count, uint32_t color) override;
    void putImage(int x, int y, int width, int height, const uint32_t *rgb) override;
    bool readImage(int x, int y, int width, int height, uint32_t *rgb) const override;
    void text(int x, int y, const char *text, uint32_t color) override;
    void beginDrawing() override;
    void endDrawing() override;

private:
    Display *display;
    int screen;
    Window window;
    Visual *visual;
    Colormap colormap;
    int depth;
    int depthBits;
    bool trueColor;
    unsigned long redMask;
    unsigned long greenMask;
    unsigned long blueMask;
    Pixmap back;
    GC graphicsContext;
    XFontStruct *font;
    char fontName[64];
    bool iconic;
    int advance;
    int lineHeight;
    int surfaceWidth;
    int surfaceHeight;
    int clipLeft;
    int clipTop;
    int clipRight;
    int clipBottom;
    unsigned long foreground;
    int drawing;
    bool mapped;
    java::TreeMap<uint32_t, unsigned long> allocated;
    bool sharedMemoryAllowed;
    bool sharedMemory;
    // The client side copy of the back buffer: valid when it matches the back buffer once the pending rectangle
    // of pixels written to it is sent.
    mutable XlibSharedImage mirror;
    mutable bool mirrorValid;
    // An image of the window's size for putImage() through shared memory.
    XlibSharedImage staging;
    int pendingLeft;
    int pendingTop;
    int pendingRight;
    int pendingBottom;
    // The part of the back buffer not yet copied to the window.
    int damageLeft;
    int damageTop;
    int damageRight;
    int damageBottom;

    bool loadFont(const char *name);
    void maximizedArea(int &x, int &y, int &width, int &height) const;
    void createBackBuffer(int width, int height);
    void setForeground(uint32_t color);
    void beforeDrawing();
    void damage(int x, int y, int width, int height);
    void damageAll() { damage(0, 0, surfaceWidth, surfaceHeight); }
    bool fetchMirror() const;
    void sendPending();
    // Whether the image has TrueColor pixels of 32 bits with 8 bit channels 0xRRGGBB in the byte order of this
    // machine: the native value of a color is then the color itself.
    bool isDirect(const XImage *image) const;
    void fillImage(XImage *image, int width, int height, const uint32_t *rgb);
    uint32_t rgbOf(unsigned long value) const;
    static int channelShift(unsigned long mask);
    static unsigned long channel(uint32_t value, unsigned long mask);
    static unsigned decode(const char *&text);
};

#endif
