#ifndef __VSDK_VGA_TEXT_SCREEN_DUMP__
#define __VSDK_VGA_TEXT_SCREEN_DUMP__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"
#include "java/util/ArrayList.txx"

class RGBImageUncompressed;
class VgaFont;

/**
A dump of the memory of the text mode of the VGA in its mode of 80 x 25
characters (at 0xB800:0000 on the PC): two bytes for each cell, row by row,
the character, in the code page of the screen, and its attribute, with the
color of the character in the low 4 bits, the color of the background in the
next 3 and the blink in the high one. Screens such as the ENDOOM lump of the
Doom engine are such dumps.

Its image is the one the VGA shows with a font of 8 pixels wide: each cell
is the glyph of its character, with its pixels in the color of the character
and the others in the color of the background, from the 16 colors of the
text mode. The image is meant to be shown scaled by a whole factor
(getScale) and with the nearest pixel, so that each of its pixels is a
square of the same size.

C++ port note: without exceptions (Turbo C++ 3.0), a dump made from other
than SIZE bytes (the IllegalArgumentException of Java) has no bytes:
`getProblem` says why, and it must not be used.
*/
class VgaTextScreenDump
{
  public:
    enum { COLUMNS = 80 };
    enum { ROWS = 25 };
    enum { SIZE = 2 * COLUMNS * ROWS };

  private:
    // The 16 colors of the text mode of the VGA (those of the CGA), 0xRRGGBB
    static const long COLORS[16];

    ArrayList<unsigned char> bytes;
    String problem;

  public:
    /**
    bytes has the SIZE bytes of the dump
    */
    explicit VgaTextScreenDump(const ArrayList<unsigned char> &inBytes);

    /**
    C++ port note: why the bytes given are not a dump, or empty when they
    are one
    */
    const String &getProblem() const;
    static long getColor(long index);
    long getCharacter(long column, long row) const;
    long getAttribute(long column, long row) const;
    long getForeground(long column, long row) const;
    long getBackground(long column, long row) const;
    BOOLEAN isBlinking(long column, long row) const;
    static int getImageWidth(const VgaFont &font);
    static int getImageHeight(const VgaFont &font);
    /// OWN (return): new object; the caller deletes it.
    RGBImageUncompressed *computeImage(const VgaFont &font, BOOLEAN blinkingShown) const;
    static int getScale(int imageWidth, int imageHeight, int viewportWidth, int viewportHeight);
    static int getOffset(int imageSize, int scale, int viewportSize);
};

inline const String &VgaTextScreenDump::getProblem() const
{
    return problem;
}

/**
The color index (0 to 15) of the palette of the text mode, as 0xRRGGBB
*/
inline long VgaTextScreenDump::getColor(long index)
{
    return COLORS[index];
}

inline long VgaTextScreenDump::getCharacter(long column, long row) const
{
    return bytes.get(2 * (row * COLUMNS + column));
}

inline long VgaTextScreenDump::getAttribute(long column, long row) const
{
    return bytes.get(2 * (row * COLUMNS + column) + 1);
}

/**
The color of the character, from 0 to 15
*/
inline long VgaTextScreenDump::getForeground(long column, long row) const
{
    return getAttribute(column, row) & 0x0F;
}

/**
The color of the background, from 0 to 7
*/
inline long VgaTextScreenDump::getBackground(long column, long row) const
{
    return (getAttribute(column, row) >> 4) & 0x07;
}

inline BOOLEAN VgaTextScreenDump::isBlinking(long column, long row) const
{
    return (getAttribute(column, row) & 0x80) != 0;
}

#endif
