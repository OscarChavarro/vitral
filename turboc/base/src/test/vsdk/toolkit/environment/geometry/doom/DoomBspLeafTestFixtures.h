#ifndef __DOOM_BSP_LEAF_TEST_FIXTURES__
#define __DOOM_BSP_LEAF_TEST_FIXTURES__

#include "vsdk/toolkit/environment/geometry/doom/DoomMap.h"

/**
Maps for the tests of the leaves of the BSP.

C++ counterpart of Java's `DoomBspLeafTestFixtures`.
*/
class DoomBspLeafTestFixtures {
  public:
    /**
    A square room from (0, 0) to (128, 128), one sector with four walls, split
    by the only node along x = 64 without a wall there: the leaf 0, at the right
    of the partition (x > 64), has the segs 0 to 2 (the top, right and bottom
    walls of its half), the leaf 1 the segs 3 to 5, and the half of each leaf
    on x = 64 is an opening.
    */
    static DoomMap splitRoom();
};

#endif
