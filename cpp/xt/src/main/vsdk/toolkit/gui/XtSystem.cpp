#include "java/lang/String.h"
#include "java/util/TreeMap.txx"
#include <X11/Xutil.h>

#include <cstdio>

#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/gui/XtSystem.h"
#include "vsdk/toolkit/gui/WindowSystemOptions.h"
#include "vsdk/toolkit/gui/XFontSelection.h"
#include "vsdk/toolkit/media/image/RGBAImageUncompressed.h"

//= Labels ================================================================

namespace {

/** Key of a font set: its display and pixel size */
class FontSetKey {
  public:
    Display* display;
    int pixelSize;

    // Only used by ArrayList
    FontSetKey() : display(nullptr), pixelSize(0) {}
    FontSetKey(Display* display, int pixelSize)
        : display(display), pixelSize(pixelSize) {}

    bool operator<(const FontSetKey& other) const
    {
        if ( display != other.display ) {
            return display < other.display;
        }
        return pixelSize < other.pixelSize;
    }
};

java::TreeMap<FontSetKey, XFontSet>& fontSets()
{
    static java::TreeMap<FontSetKey, XFontSet> sets;
    return sets;
}

XFontSet getFontSet(Display* display, int pixelSize)
{
    FontSetKey key(display, pixelSize);
    XFontSet* known = fontSets().get(key);
    if ( known != nullptr ) {
        return (*known);
    }

    // Helvetica, or another font of the size when the server lacks it
    XFontSet fontSet = XFontSelection::createSansFontSet(display, pixelSize, false);
    fontSets().put(key, fontSet);
    return fontSet;
}

}

RGBAImageUncompressed* XtSystem::calculateLabelImage(
    Display* display, const java::String& label, const ColorRgb& color,
    int fontSize)
{
    RGBAImageUncompressed* image = new RGBAImageUncompressed();
    XFontSet fontSet = getFontSet(display, fontSize);
    int textLength = label.length();

    // Renderers use the image without checking it: an empty text (or a
    // missing font) gives a transparent pixel
    if ( fontSet == nullptr || textLength == 0 ) {
        image->init(1, 1);
        return image;
    }

    XRectangle ink;
    XRectangle logical;
    Xutf8TextExtents(fontSet, label.c_str(), textLength, &ink, &logical);
    int width = logical.width > 0 ? logical.width : 1;
    int height = logical.height > 0 ? logical.height : 1;

    // White text over black: the text coverage
    int screen = DefaultScreen(display);
    Window root = RootWindow(display, screen);
    Pixmap pixmap = XCreatePixmap(display, root, width, height,
                                  DefaultDepth(display, screen));
    GC gc = XCreateGC(display, pixmap, 0, nullptr);
    XSetForeground(display, gc, BlackPixel(display, screen));
    XFillRectangle(display, pixmap, gc, 0, 0, width, height);
    XSetForeground(display, gc, WhitePixel(display, screen));
    Xutf8DrawString(display, pixmap, fontSet, gc, -logical.x, -logical.y,
                    label.c_str(), textLength);
    XImage* coverage = XGetImage(display, pixmap, 0, 0, width, height,
                                 AllPlanes, ZPixmap);
    XFreeGC(display, gc);
    XFreePixmap(display, pixmap);
    if ( coverage == nullptr ) {
        image->init(1, 1);
        return image;
    }

    image->init(width, height);
    char r = static_cast<char>(static_cast<int>(color.r() * 255.0));
    char g = static_cast<char>(static_cast<int>(color.g() * 255.0));
    char b = static_cast<char>(static_cast<int>(color.b() * 255.0));
    unsigned long white = WhitePixel(display, screen);
    for ( int y = 0; y < height; y++ ) {
        for ( int x = 0; x < width; x++ ) {
            char a = XGetPixel(coverage, x, y) == white ?
                static_cast<char>(255) : 0;
            // putPixel takes y from the top, as the X image does
            image->putPixel(x, y, r, g, b, a);
        }
    }
    XDestroyImage(coverage);
    return image;
}

void XtSystem::releaseResources(Display* display)
{
    const java::ArrayList<FontSetKey> keys(fontSets().keySet());
    long i;
    for ( i = 0; i < keys.size(); i++ ) {
        const FontSetKey &key = keys.get(i);
        if ( key.display == display ) {
            XFontSet fontSet = *fontSets().get(key);
            if ( fontSet != nullptr ) {
                XFreeFontSet(display, fontSet);
            }
            fontSets().remove(key);
        }
    }
}

void
XtSystem::passWindowSystemOptions(WindowSystemOptions &options) {
    options.setPassedToToolkit(true);
}
