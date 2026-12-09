#ifndef __VSDK_DOOM_PALETTE_PERSISTENCE__
#define __VSDK_DOOM_PALETTE_PERSISTENCE__

class PersistenceElement;
class RGBColorPalette;

/**
Reads the palette of the Doom engine: the first of the palettes of PLAYPAL,
256 colors of 3 bytes (red, green, blue)
*/
class DoomPalettePersistence
{
  public:
    static constexpr int COLORS = 256;
    static constexpr int PALETTE_SIZE = 3 * COLORS;

    /**
    The palette, owned by the caller; throws java::IOException for a lump shorter than a palette
    */
    static RGBColorPalette *importPalette(PersistenceElement &in, int length);
};

#endif
