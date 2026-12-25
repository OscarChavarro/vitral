#ifndef __VSDK_DOOM_PALETTE_PERSISTENCE__
#define __VSDK_DOOM_PALETTE_PERSISTENCE__

#include "java/util/ArrayList.txx"

class PersistenceElement;
class RGBColorPalette;

/**
Reads the palettes of the Doom engine (PLAYPAL): palettes of 256 colors of 3
bytes (red, green, blue), one after the other. Doom has 14: the normal one,
and the tints of damage, of the items picked up and of the radiation suit.
*/
class DoomPalettePersistence
{
  public:
    static constexpr int COLORS = 256;
    static constexpr int PALETTE_SIZE = 3 * COLORS;

  private:
    /// BORROW: string constant; never deleted.
    static constexpr const char *PALETTES_TYPE = "vsdk.toolkit.media.palette.RGBColorPalette[]";
    /// BORROW: string constant; never deleted.
    static constexpr const char *PALETTE_TYPE = "vsdk.toolkit.media.palette.RGBColorPalette";
    /// BORROW: string constant; never deleted.
    static constexpr const char *COLOR_TYPE = "vsdk.toolkit.media.image.RGBPixel";

  public:
    /**
    The first palette, owned by the caller; throws java::IOException for a lump shorter than a palette
    */
    /// OWN (return): new object; the caller deletes it.
    static RGBColorPalette *importPalette(PersistenceElement &in, int length);
    /**
    All the whole palettes of the lump, owned by the caller; throws java::IOException for a lump shorter than a
    palette
    */
    static java::ArrayList<RGBColorPalette *> importPalettes(PersistenceElement &in, int length);
};

#endif
