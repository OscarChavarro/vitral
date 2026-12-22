// First: the X11R6 headers (i.e. Debian 1.1) do not include it themselves
#include <X11/Xlib.h>
#include <X11/Xutil.h>

#include <stdio.h>
#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/TreeMap.h"

#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/gui/XtSystem.h"
#include "vsdk/toolkit/gui/WindowSystemOptions.h"
#include "vsdk/toolkit/gui/XFontSelection.h"
#include "vsdk/toolkit/gui/XlibUtf8Text.h"
#include "vsdk/toolkit/media/image/RGBAImageUncompressed.h"

//= Labels ================================================================


/**
Key of the font sets: display and pixel size, ordered lexicographically.
*/
class FontSetKey {
public:
    Display* display;
    int pixelSize;

    // Only used by ArrayList
    FontSetKey() : display(NULL), pixelSize(0) {}
    FontSetKey(Display* display, int pixelSize) :
        display(display), pixelSize(pixelSize) {}

    BOOLEAN operator<(const FontSetKey& other) const
    {
        return display < other.display ||
            (display == other.display && pixelSize < other.pixelSize);
    }
};

static TreeMap<FontSetKey, XFontSet>& fontSets()
{
    static TreeMap<FontSetKey, XFontSet> sets;
    return sets;
}

static XFontSet getFontSet(Display* display, int pixelSize)
{
    FontSetKey key(display, pixelSize);
    XFontSet* known = fontSets().get(key);
    if ( known != NULL ) {
        return (*known);
    }

    // Helvetica, or another font of the size when the server lacks it
    XFontSet fontSet = XFontSelection::createSansFontSet(display, pixelSize, FALSE);
    fontSets().put(key, fontSet);
    return fontSet;
}


RGBAImageUncompressed* XtSystem::calculateLabelImage(
    Display* display, const String& label, const ColorRgb& color,
    int fontSize)
{
    RGBAImageUncompressed* image = new RGBAImageUncompressed();
    XFontSet fontSet = getFontSet(display, fontSize);
    int textLength = label.length();

    // Renderers use the image without checking it: an empty text (or a
    // missing font) gives a transparent pixel
    if ( fontSet == NULL || textLength == 0 ) {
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
    GC gc = XCreateGC(display, pixmap, 0, NULL);
    XSetForeground(display, gc, BlackPixel(display, screen));
    XFillRectangle(display, pixmap, gc, 0, 0, width, height);
    XSetForeground(display, gc, WhitePixel(display, screen));
    Xutf8DrawString(display, pixmap, fontSet, gc, -logical.x, -logical.y,
                    label.c_str(), textLength);
    XImage* coverage = XGetImage(display, pixmap, 0, 0, width, height,
                                 AllPlanes, ZPixmap);
    XFreeGC(display, gc);
    XFreePixmap(display, pixmap);
    if ( coverage == NULL ) {
        image->init(1, 1);
        return image;
    }

    image->init(width, height);
    char r = ((char)(((int)(color.r() * 255.0))));
    char g = ((char)(((int)(color.g() * 255.0))));
    char b = ((char)(((int)(color.b() * 255.0))));
    unsigned long white = WhitePixel(display, screen);
    for ( int y = 0; y < height; y++ ) {
        for ( int x = 0; x < width; x++ ) {
            char a = XGetPixel(coverage, x, y) == white ?
                ((char)(255)) : 0;
            // putPixel takes y from the top, as the X image does
            image->putPixel(x, y, r, g, b, a);
        }
    }
    XDestroyImage(coverage);
    return image;
}

void XtSystem::releaseResources(Display* display)
{
    TreeMap<FontSetKey, XFontSet>& sets = fontSets();
    TreeSet<FontSetKey> keySet = sets.keySet();
    ArrayList<FontSetKey> keys(keySet.iterator());
    long i;
    for ( i = 0; i < keys.size(); i++ ) {
        const FontSetKey& key = keys.get(i);
        if ( key.display == display ) {
            XFontSet fontSet = *sets.get(key);
            if ( fontSet != NULL ) {
                XFreeFontSet(display, fontSet);
            }
            sets.remove(key);
        }
    }
}

void
XtSystem::passWindowSystemOptions(WindowSystemOptions &options) {
    options.setPassedToToolkit(TRUE);
}

// Integral constants bound to references (i.e. by `?:`) need a
// definition out of the class in C++98
