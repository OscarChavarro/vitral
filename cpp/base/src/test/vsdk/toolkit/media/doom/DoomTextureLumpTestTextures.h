#ifndef __VSDK_DOOM_TEXTURE_LUMP_TEST_TEXTURES__
#define __VSDK_DOOM_TEXTURE_LUMP_TEST_TEXTURES__

#include "vsdk/toolkit/media/doom/DoomPicture.h"
#include "vsdk/toolkit/media/doom/DoomTextureLump.h"

/**
The textures of the tests of DoomTextureLump and DoomTextureLumpPainter.

C++ port of Java's `vsdk.toolkit.media.doom.DoomTextureLumpTestTextures`.
*/
class DoomTextureLumpTestTextures
{
  public:
    /**
    An opaque picture of a size, of color 0
    */
    static DoomPicture pictureOf(int width, int height);

    /**
    NUKAGE2, the second of the three flats of 4 x 4 of the animation NUKAGE
    */
    static DoomTextureLump animatedFlat();

    /**
    WALL57_3, the patch of 2 x 3 of SLADRIP2, the second of the three wall textures of the animation SLADRIP
    */
    static DoomTextureLump animatedWallPatch();

    /**
    A patch of the walls of a size that takes part in no animation
    */
    static DoomTextureLump stillWallPatch(int width, int height);

  private:
    DoomTextureLumpTestTextures();
};

#endif
