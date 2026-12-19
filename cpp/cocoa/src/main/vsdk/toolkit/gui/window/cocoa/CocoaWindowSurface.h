#ifndef __VSDK_COCOA_WINDOW_SURFACE__
#define __VSDK_COCOA_WINDOW_SURFACE__

#include "vsdk/toolkit/gui/window/WindowSurface.h"

/**
The pixels of a Cocoa window: two IOSurfaces of 32-bit pixels 0xXXRRGGBB used in turn as the contents of the Core
Animation layer of the view of the window, as the two images of the X11 surface.  A frame is drawn into one while
the window server shows the other, and the surface waits only when the window server still uses the one to draw.
The size is the one of the window in points; the layer scales it to the pixels of the screen with the nearest
filter.
*/
class CocoaWindowSurface : public WindowSurface
{
  private:
    static constexpr int SURFACES = 2;

    // The CALayer of the view (retained) and the IOSurfaceRef of each image
    void *layer;
    void *surfaces[SURFACES];
    int drawn;
    int width;
    int height;
    int pitch;
    bool locked;
    PixelFormat format;

    static const __CFDictionary *surfaceProperties(int width, int height);

    void freeSurfaces();

  public:
    /**
    The surface of the CALayer inLayer (a CALayer *), which the view of the window owns.
    */
    explicit CocoaWindowSurface(void *inLayer);

    ~CocoaWindowSurface() override;

    CocoaWindowSurface(const CocoaWindowSurface &) = delete;
    CocoaWindowSurface &operator=(const CocoaWindowSurface &) = delete;

    const PixelFormat &getFormat() const override;
    unsigned char *beginFrame(int inWidth, int inHeight) override;
    int getPitch() const override;
    void endFrame() override;
};

inline const PixelFormat &CocoaWindowSurface::getFormat() const
{
    return format;
}

inline int CocoaWindowSurface::getPitch() const
{
    return pitch;
}

#endif
