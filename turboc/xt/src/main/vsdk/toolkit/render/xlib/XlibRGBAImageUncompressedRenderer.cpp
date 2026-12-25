// First: the X11R6 headers (i.e. Debian 1.1) do not include it themselves
#include <X11/Xlib.h>
#include <X11/Xutil.h>

#include "vsdk/toolkit/media/image/RGBAImageUncompressed.h"
#include "vsdk/toolkit/media/image/RGBAPixel.h"
#include "vsdk/toolkit/render/xlib/XlibColorPalette.h"
#include "vsdk/toolkit/render/xlib/XlibRGBAImageUncompressedRenderer.h"
#include "vsdk/toolkit/render/xlib/XlibRGBImageUncompressedRenderer.h"

Pixmap XlibRGBAImageUncompressedRenderer::exportToPixmap(
    Display* display, Drawable drawable, Visual* visual, int depth,
    const RGBAImageUncompressed& source, const XColor& background)
{
    int width = source.getXSize();
    int height = source.getYSize();
    XImage* image = XlibRGBImageUncompressedRenderer::createXImage(
        display, visual, depth, width, height);
    if ( image == NULL ) {
        return None;
    }
    int backgroundRgb[3] = {
        background.red >> 8, background.green >> 8, background.blue >> 8
    };
    XlibColorPalette* palette = XlibColorPalette::forVisual(display, visual);
    RGBAPixel pixel;
    for ( int y = 0; y < height; y++ ) {
        for ( int x = 0; x < width; x++ ) {
            source.getPixelRgba(x, y, &pixel);
            int alpha = ((unsigned char)(pixel.getA()));
            int rgb[3] = {
                ((unsigned char)(pixel.getR())),
                ((unsigned char)(pixel.getG())),
                ((unsigned char)(pixel.getB()))
            };
            for ( int c = 0; c < 3; c++ ) {
                rgb[c] = (rgb[c] * alpha + backgroundRgb[c] * (255 - alpha)) /
                    255;
            }
            // The transparent parts keep the exact background pixel: on
            // indexed visuals it may not be a color of the palette
            XPutPixel(image, x, y, alpha == 0 ? background.pixel :
                      palette->rgbToPixel(rgb[0], rgb[1], rgb[2], x, y));
        }
    }
    Pixmap pixmap = XCreatePixmap(display, drawable, width, height, depth);
    GC gc = XCreateGC(display, pixmap, 0, NULL);
    XPutImage(display, pixmap, gc, image, 0, 0, 0, 0, width, height);
    XFreeGC(display, gc);
    XDestroyImage(image);
    return pixmap;
}
