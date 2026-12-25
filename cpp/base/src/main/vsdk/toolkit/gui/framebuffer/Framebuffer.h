#ifndef __VITRAL_FRAMEBUFFER__
#define __VITRAL_FRAMEBUFFER__

#include <stdint.h>

// A drawing surface. Coordinates are pixels with the origin at the top-left corner; rectangles use a width and height.
// Drawing is clipped to the clip rectangle, which is the whole surface until setClip() narrows it.
// Colors are packed 0xRRGGBB values. Backends map them to the graphics mode: exactly in 16 and 24 bits per pixel,
// through palette entries in 4 and 8 bits per pixel, and to black or white in 1 bit per pixel.
// Text is UTF-8 drawn with a fixed width bitmap font; characters missing from the font are shown as '?'.
class Framebuffer {
public:
    virtual ~Framebuffer() {}
    virtual int width() const = 0;
    virtual int height() const = 0;
    // 1, 4, 8, 16 or 24.
    virtual int bitsPerPixel() const = 0;
    // Horizontal advance of every character and height of a text line.
    virtual int fontWidth() const = 0;
    virtual int fontHeight() const = 0;
    // Width in pixels of the first byteCount bytes of a UTF-8 text, or of all of it when byteCount is negative.
    /// BORROW: `textRef`: valid during the call; never deleted here.
    virtual int textWidth(const char *textRef, int byteCount) const = 0;
    virtual void setClip(int x, int y, int width, int height) = 0;
    virtual void resetClip() = 0;
    virtual void pixel(int x, int y, uint32_t color) = 0;
    // Native pixel values preserve palette indexes when saving and restoring an area. They ignore the clip rectangle.
    virtual uint32_t nativePixel(int x, int y) const = 0;
    virtual void putNativePixel(int x, int y, uint32_t value) = 0;
    // The same for an area inside the surface, as width * height values row after row. By default, pixel by pixel.
    /// BORROW: `valuesRef`: valid during the call; never deleted here.
    virtual void readNativeArea(int x, int y, int width, int height, uint32_t *valuesRef) const;
    /// BORROW: `valuesRef`: valid during the call; never deleted here.
    virtual void writeNativeArea(int x, int y, int width, int height, const uint32_t *valuesRef);
    virtual void line(int x0, int y0, int x1, int y1, uint32_t color) = 0;
    virtual void fillRectangle(int x, int y, int width, int height, uint32_t color) = 0;
    virtual void rectangle(int x, int y, int width, int height, uint32_t color) = 0;
    // Fills the polygon of count vertices (x0, y0, x1, y1, ...) with the even-odd rule, edges included. The default
    // implementation fills horizontal spans with fillRectangle(); backends with a native polygon fill override it.
    /// BORROW: `xyRef`: valid during the call; never deleted here.
    virtual void fillPolygon(const int *xyRef, int count, uint32_t color);
    // Draws a width x height block of 0xRRGGBB pixels, row by row from the top, with its top-left corner at (x, y).
    // The default implementation draws it with pixel(); backends that can copy whole images override it.
    /// BORROW: `rgbRef`: valid during the call; never deleted here.
    virtual void putImage(int x, int y, int width, int height, const uint32_t *rgbRef);
    // Reads back a width x height block of the surface as 0xRRGGBB pixels. Returns false when the backend cannot
    // read its pixels as colors, which is what the default implementation does.
    /// BORROW: `rgbRef`: valid during the call; never deleted here.
    virtual bool readImage(int x, int y, int width, int height, uint32_t *rgbRef) const;
    // Draws text with the top-left corner of its first character cell at (x, y).
    /// BORROW: `textRef`: valid during the call; never deleted here.
    virtual void text(int x, int y, const char *textRef, uint32_t color) = 0;
    // Bracket a group of drawing operations so that the backend can remove overlays, such as the mouse pointer,
    // while it draws. Calls nest.
    virtual void beginDrawing() {}
    virtual void endDrawing() {}
};

#endif
