#ifndef __DOOM_MAP_TEST_ROOMS__
#define __DOOM_MAP_TEST_ROOMS__

#include "vsdk/toolkit/environment/geometry/doom/DoomMap.h"

/**
The map of DoomMapTest, for the tests of other classes
*/
class DoomMapTestRooms {
  public:
    /**
    The two rooms of DoomMapTest: the left one goes from 0 to 128 and the right one from -16 to 96
    */
    static DoomMap twoRooms();
};

#endif
