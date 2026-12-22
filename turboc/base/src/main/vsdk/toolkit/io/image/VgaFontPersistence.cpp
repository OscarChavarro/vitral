#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/io/PersistenceElement.h"
#include "vsdk/toolkit/io/image/VgaFontPersistence.h"
#include "vsdk/toolkit/media/font/VgaFont.h"

const char *const VgaFontPersistence::FONT_TYPE = "vsdk.toolkit.media.font.VgaFont";

VgaFont *VgaFontPersistence::importFont(PersistenceElement &in, long length, String *outProblem)
{
    const long glyphHeight = length / VgaFont::GLYPHS;
    ArrayList<unsigned char> rows;
    PersistenceLabel *label;
    int status;
    long i;

    if (length % VgaFont::GLYPHS != 0 || glyphHeight < 1 || glyphHeight > MAXIMUM_GLYPH_HEIGHT)
    {
        // C++ port note: one String temporary per statement (gcc 2.7.2)
        *outProblem = "VgaFontPersistence: ";
        *outProblem += String::valueOf(length);
        *outProblem += " bytes are not a font";
        return NULL;
    }
    rows.ensureCapacity(length);
    for (i = 0; i < length; i++)
    {
        rows.add(0);
    }
    label = in.startLabel(FONT_TYPE, "font");
    status = in.readBytes(&rows.get(0), 0, (int)length);
    in.endLabel(label);
    if (status != PERSISTENCE_OK)
    {
        *outProblem = "VgaFontPersistence: can not read the font";
        return NULL;
    }
    return new VgaFont(rows, glyphHeight);
}
