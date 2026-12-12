#ifndef __VSDK_VGA_FONT__
#define __VSDK_VGA_FONT__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"
#include "java/util/ArrayList.txx"

/**
A font of the text mode of the VGA, as its BIOS keeps it: one glyph
for each of the 256 characters of the code page of the screen, each one
GLYPH_WIDTH pixels wide and of the same height, one byte for each row of a
glyph, its left pixel in the high bit.

C++ port note: without exceptions (Turbo C++ 3.0), a font made from rows
that are not GLYPHS glyphs of the height given (the IllegalArgumentException
of Java) has no rows: `getProblem` says why, and it must not be used.
*/
class VgaFont
{
  public:
    enum { GLYPHS = 256 };
    enum { GLYPH_WIDTH = 8 };

  private:
    ArrayList<unsigned char> rows;
    long glyphHeight;
    String problem;

  public:
    /**
    rows has the glyphHeight rows of each of the GLYPHS glyphs, from the top
    one, glyph after glyph
    */
    VgaFont(const ArrayList<unsigned char> &inRows, long inGlyphHeight);

    /**
    C++ port note: why the rows given are not a font, or empty when they are
    one
    */
    const String &getProblem() const;
    long getGlyphHeight() const;
    long getRow(long character, long y) const;
    BOOLEAN isSet(long character, long x, long y) const;
};

inline const String &VgaFont::getProblem() const
{
    return problem;
}

inline long VgaFont::getGlyphHeight() const
{
    return glyphHeight;
}

/**
The row y of the glyph of the character, from the top one: the bit 7 is
its left pixel
*/
inline long VgaFont::getRow(long character, long y) const
{
    return rows.get(character * glyphHeight + y);
}

/**
Tells whether the pixel of the column x and the row y of the glyph of the
character is drawn with the color of the character
*/
inline BOOLEAN VgaFont::isSet(long character, long x, long y) const
{
    return (getRow(character, y) & (0x80 >> x)) != 0;
}

#endif
