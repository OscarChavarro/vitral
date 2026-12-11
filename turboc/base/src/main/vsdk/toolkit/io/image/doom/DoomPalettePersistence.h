#ifndef __VSDK_DOOM_PALETTE_PERSIST__
#define __VSDK_DOOM_PALETTE_PERSIST__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"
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
    enum { COLORS = 256 };
    enum { PALETTE_SIZE = 3 * COLORS };

  private:
    static const char *const PALETTES_TYPE;
    static const char *const PALETTE_TYPE;
    static const char *const COLOR_TYPE;

  public:
    /**
    The first palette, owned by the caller; throws java::IOException for a lump shorter than a palette
    */
    static RGBColorPalette *importPalette(PersistenceElement &in, long length, String *outProblem);
    /**
    All the whole palettes of the lump, owned by the caller; throws java::IOException for a lump shorter than a
    palette
    C++ port note: FALSE, with the message in `outProblem` and no palettes added, when they can not be read
    */
    static BOOLEAN importPalettes(PersistenceElement &in, long length, ArrayList<RGBColorPalette *> *outPalettes,
                                  String *outProblem);
};

#endif
