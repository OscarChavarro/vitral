#include <CoreFoundation/CoreFoundation.h>
#include <IOSurface/IOSurfaceRef.h>
#include <objc/message.h>
#include <objc/runtime.h>

#include "java/lang/Thread.h"

#include "vsdk/toolkit/gui/window/cocoa/CocoaWindowSurface.h"

CocoaWindowSurface::CocoaWindowSurface(void *inLayer)
    : layer(inLayer != nullptr ? const_cast<void *>(CFRetain(inLayer)) : nullptr), surfaces(), drawn(0), width(0),
      height(0), pitch(0), locked(false), format(4, false, 0x00FF0000U, 0x0000FF00U, 0x000000FFU)
{
    if (layer == nullptr)
    {
        format = PixelFormat();
    }
}

CocoaWindowSurface::~CocoaWindowSurface()
{
    freeSurfaces();
    if (layer != nullptr)
    {
        CFRelease(layer);
    }
}

void CocoaWindowSurface::freeSurfaces()
{
    if (locked)
    {
        IOSurfaceUnlock(static_cast<IOSurfaceRef>(surfaces[drawn]), 0, nullptr);
        locked = false;
    }
    for (int i = 0; i < SURFACES; i++)
    {
        if (surfaces[i] != nullptr)
        {
            CFRelease(surfaces[i]);
            surfaces[i] = nullptr;
        }
    }
}

/**
The properties of an IOSurface of width x height pixels 'BGRA' (0xXXRRGGBB in the order of the machine).
*/
CFDictionaryRef CocoaWindowSurface::surfaceProperties(int width, int height)
{
    const int bytesPerElement = 4;
    const int pixelFormat = 'BGRA';
    const void *keys[] = { kIOSurfaceWidth, kIOSurfaceHeight, kIOSurfaceBytesPerElement, kIOSurfacePixelFormat };
    const void *values[] = { CFNumberCreate(nullptr, kCFNumberIntType, &width),
                             CFNumberCreate(nullptr, kCFNumberIntType, &height),
                             CFNumberCreate(nullptr, kCFNumberIntType, &bytesPerElement),
                             CFNumberCreate(nullptr, kCFNumberIntType, &pixelFormat) };
    CFDictionaryRef properties = CFDictionaryCreate(nullptr, keys, values, 4, &kCFTypeDictionaryKeyCallBacks,
                                                    &kCFTypeDictionaryValueCallBacks);
    for (const void *value : values)
    {
        CFRelease(value);
    }
    return properties;
}

/**
The IOSurface where the next frame is drawn, locked, once the window server is done with it: two new ones when the
window changes its size.
*/
unsigned char *CocoaWindowSurface::beginFrame(int inWidth, int inHeight)
{
    if (layer == nullptr || inWidth <= 0 || inHeight <= 0)
    {
        return nullptr;
    }
    if (surfaces[0] == nullptr || inWidth != width || inHeight != height)
    {
        freeSurfaces();
        width = inWidth;
        height = inHeight;
        CFDictionaryRef properties = surfaceProperties(width, height);
        for (int i = 0; i < SURFACES; i++)
        {
            surfaces[i] = IOSurfaceCreate(properties);
        }
        CFRelease(properties);
        if (surfaces[0] == nullptr || surfaces[1] == nullptr)
        {
            freeSurfaces();
            return nullptr;
        }
        drawn = 0;
    }
    IOSurfaceRef surface = static_cast<IOSurfaceRef>(surfaces[drawn]);
    // The window server may still read the image that was shown two frames ago
    for (int tries = 0; IOSurfaceIsInUse(surface) && tries < 100; tries++)
    {
        java::Thread::sleep(1);
    }
    IOSurfaceLock(surface, 0, nullptr);
    locked = true;
    pitch = static_cast<int>(IOSurfaceGetBytesPerRow(surface));
    return static_cast<unsigned char *>(IOSurfaceGetBaseAddress(surface));
}

/**
The frame becomes the contents of the layer ([layer setContents:surface], the only message of Objective-C of the
surface), and the other image is the next one to draw.  The layer belongs to a view, which turns off its animations.
*/
void CocoaWindowSurface::endFrame()
{
    IOSurfaceRef surface = static_cast<IOSurfaceRef>(surfaces[drawn]);
    IOSurfaceUnlock(surface, 0, nullptr);
    locked = false;
    reinterpret_cast<void (*)(void *, SEL, void *)>(objc_msgSend)(layer, sel_registerName("setContents:"), surface);
    drawn = (drawn + 1) % SURFACES;
}
