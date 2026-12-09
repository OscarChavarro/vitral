#include "vsdk/toolkit/io/image/doom/DoomLumpBytes.h"
#include "vsdk/toolkit/io/image/doom/DoomPalettePersistence.h"
#include "vsdk/toolkit/media/RGBColorPalette.h"

constexpr int DoomPalettePersistence::COLORS;
constexpr int DoomPalettePersistence::PALETTE_SIZE;

RGBColorPalette *DoomPalettePersistence::importPalette(PersistenceElement &in, int length)
{
    const DoomLumpBytes lump(in, length < PALETTE_SIZE ? length : PALETTE_SIZE, "DoomPalettePersistence",
                             "vsdk.toolkit.media.RGBColorPalette", "palette");
    if (lump.size() < PALETTE_SIZE)
    {
        lump.fail("the lump is shorter than a palette");
    }
    // A new palette has 256 gray levels
    RGBColorPalette *palette = new RGBColorPalette();
    palette->init(COLORS);
    for (int i = 0; i < COLORS; i++)
    {
        palette->setColorAt(i, lump.readUnsignedByte(3 * i) / 255.0, lump.readUnsignedByte(3 * i + 1) / 255.0,
                            lump.readUnsignedByte(3 * i + 2) / 255.0);
    }
    return palette;
}
