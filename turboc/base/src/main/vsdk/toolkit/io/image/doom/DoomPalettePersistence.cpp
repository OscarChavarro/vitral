#include "vsdk/toolkit/io/image/doom/DoomLumpBytes.h"
#include "vsdk/toolkit/io/image/doom/DoomPalettePersistence.h"
#include "vsdk/toolkit/media/RGBColorPalette.h"

/**
C++ port note: NULL, with the message of the IOException of the cpp port in
`outProblem`, when the lump can not be read (Turbo C++ 3.0 has no exceptions)
*/
RGBColorPalette *DoomPalettePersistence::importPalette(PersistenceElement &in, long length, String *outProblem)
{
    String problem;
    const DoomLumpBytes lump(in, length < PALETTE_SIZE ? length : (long)PALETTE_SIZE, "DoomPalettePersistence",
                             "vsdk.toolkit.media.RGBColorPalette", "palette", &problem);
    RGBColorPalette *palette;
    long i;

    if (lump.size() < PALETTE_SIZE)
    {
        lump.fail("the lump is shorter than a palette");
    }
    if (lump.hasFailed())
    {
        *outProblem = problem;
        return NULL;
    }

    palette = new RGBColorPalette();
    if (palette == NULL)
    {
        *outProblem = "DoomPalettePersistence: out of memory";
        return NULL;
    }
    palette->init(COLORS);
    for (i = 0; i < COLORS; i++)
    {
        palette->setColorAt(i, lump.readUnsignedByte(3 * i) / 255.0, lump.readUnsignedByte(3 * i + 1) / 255.0,
                            lump.readUnsignedByte(3 * i + 2) / 255.0);
    }
    return palette;
}
