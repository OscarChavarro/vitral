#ifndef __DOOM_MAP_TEST_SCENE__
#define __DOOM_MAP_TEST_SCENE__

#include "vsdk/toolkit/environment/geometry/doom/DoomMap.h"
#include "vsdk/toolkit/media/doom/DoomMapMedia.h"

/**
The map and the images of DoomMapSurfacesTest, for the tests of other classes
*/
class DoomMapTestScene
{
  public:
    /**
    A picture of width x height texels, all opaque but the rows from hideFrom
    up to hideTo of the column hidden (every row when hideFrom is 0 and hideTo
    the height)
    */
    static DoomPicture picture(long width, long height, long hidden = -1, long hideFrom = 0, long hideTo = 0);

    /**
    The textures UP (16 x 64), LOW (16 x 32) and MASK (4 x 8: its column 1 is
    transparent, and its column 2 has a hole in the rows 2 and 3), and the
    flats FLOOR and CEIL
    */
    static DoomMapMedia *media();

    /**
    Two rooms split by the line x = 64 from (64, 0) to (64, 128): the room of
    the right (sector 0) has its floor at 0 and its ceiling at 128, the room of
    the left (sector 1) at 16 and 96. The side of sector 0 faces the left room:
    its textures are UP, LOW and the middle texture given, with an offset
    (8, rowOffset). The ceiling of sector 1 may be the sky.
    */
    static DoomMap rooms(long flags, const char *middle, long rowOffset, BOOLEAN skyAbove);
};

#endif
