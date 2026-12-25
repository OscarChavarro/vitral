#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/media/image/RGBAImageUncompressed.h"
#include "vsdk/toolkit/render/LabelImageComposer.h"

const int LabelImageComposer::BORDER_PASS_OFFSETS[4][2] = {
    { 0, 1 }, { 2, 1 }, { 1, 0 }, { 1, 2 }
};
const int LabelImageComposer::BORDER_FOREGROUND_OFFSET[2] = { 1, 1 };

ArrayList<long> LabelImageComposer::decodeUtf8(const char* bytesRef,
                                                     long length)
{
    ArrayList<long> codePoints;
    /// BORROW: parameter `bytesRef`; valid in this function; never deleted here.
    const unsigned char* bRef = (const unsigned char*)(bytesRef);
    long i = 0;

    while ( bRef != NULL && i < length && bRef[i] != 0 ) {
        long c = bRef[i] & 0xFF;
        int extra = 0;

        if ( (c & 0xE0) == 0xC0 ) {
            c &= 0x1F;
            extra = 1;
        }
        else if ( (c & 0xF0) == 0xE0 ) {
            c &= 0x0F;
            extra = 2;
        }
        else if ( (c & 0xF8) == 0xF0 ) {
            c &= 0x07;
            extra = 3;
        }
        i++;
        for ( ; extra > 0 && i < length && (bRef[i] & 0xC0) == 0x80;
              extra--, i++ ) {
            c = (c << 6) | (bRef[i] & 0x3F);
        }
        codePoints.add(c);
    }
    return codePoints;
}

int LabelImageComposer::calculateLabelWidth(int textWidth)
{
    return Math::max(1, textWidth + 2 * MARGIN);
}

int LabelImageComposer::calculateLabelHeight(int ascender, int descender)
{
    return Math::max(1, ascender + descender + 2 * MARGIN);
}

void LabelImageComposer::addGlyphCoverage(int* coverageRef, int width,
                                          int height,
                                          const unsigned char* glyphRef,
                                          int glyphWidth, int glyphRows,
                                          int pitch, int x0, int y0)
{
    for ( int y = 0; y < glyphRows; y++ ) {
        int ty = y0 + y;
        if ( ty < 0 || ty >= height ) {
            continue;
        }
        for ( int x = 0; x < glyphWidth; x++ ) {
            int tx = x0 + x;
            if ( tx < 0 || tx >= width ) {
                continue;
            }
            // C++ port note: long indexes (int has 16 bits in Turbo C++ 3.0)
            int a = glyphRef[(long)y * pitch + x];
            long at = (long)ty * width + tx;
            coverageRef[at] = Math::max(coverageRef[at], a);
        }
    }
}

RGBAImageUncompressed* LabelImageComposer::composeCoverageImage(
    const int* coverageRef, int width, int height, const ColorRgb& color)
{
    char r = (char)(int)(color.r() * 255.0);
    char g = (char)(int)(color.g() * 255.0);
    char b = (char)(int)(color.b() * 255.0);
    ArrayList<char> rgba;
    long size = (long)width * height * 4;
    rgba.ensureCapacity(size);
    for ( long i = 0; i < size; i++ ) {
        rgba.add(0);
    }

    for ( int y = 0; y < height; y++ ) {
        for ( int x = 0; x < width; x++ ) {
            long out = ((long)(height - 1 - y) * width + x) * 4;
            rgba.get(out) = r;
            rgba.get(out + 1) = g;
            rgba.get(out + 2) = b;
            rgba.get(out + 3) = (char)coverageRef[(long)y * width + x];
        }
    }
    /// OWN: returned to the caller.
    RGBAImageUncompressed* image = new RGBAImageUncompressed();
    image->setRawImage(width, height, size > 0 ? &rgba.get(0) : (char *)NULL);
    return image;
}
