#ifndef __VSDK_DOOM_PALETTE_PERSIST__
#define __VSDK_DOOM_PALETTE_PERSIST__

#include "java/lang/String.h"

class PersistenceElement;
class RGBColorPalette;

/**
Reads the palette of the Doom engine: the first of the palettes of PLAYPAL,
256 colors of 3 bytes (red, green, blue)
*/
class DoomPalettePersistence
{
  public:
    enum { COLORS = 256 };
    enum { PALETTE_SIZE = 3 * COLORS };

    /**
    The palette, owned by the caller; throws java::IOException for a lump shorter than a palette
    */
    static RGBColorPalette *importPalette(PersistenceElement &in, long length, String *outProblem);
};

#endif
