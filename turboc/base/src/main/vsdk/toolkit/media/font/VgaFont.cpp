#include "vsdk/toolkit/media/font/VgaFont.h"

VgaFont::VgaFont(const ArrayList<unsigned char> &inRows, long inGlyphHeight)
    : rows(), glyphHeight(inGlyphHeight), problem()
{
    if (inGlyphHeight <= 0 || inRows.size() != GLYPHS * inGlyphHeight)
    {
        // C++ port note: one String temporary per statement (gcc 2.7.2)
        problem = "VgaFont: ";
        problem += String::valueOf((long)inRows.size());
        problem += " bytes are not ";
        problem += String::valueOf((long)GLYPHS);
        problem += " glyphs of ";
        problem += String::valueOf(inGlyphHeight);
        problem += " rows";
        glyphHeight = 0;
        return;
    }
    rows = inRows;
}
