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

    /**
    The room of splitRoom with four lines, one per wall, so that the node cuts
    the top line (0, from (0, 128) to (128, 128)) and the bottom line (2, from
    (128, 0) to (0, 0)) in two line segments each: the leaf 0 (x > 64) has the
    segs 0 (the right half of the line 0, offset 64), 1 (the line 1) and 2 (the
    first half of the line 2), and the leaf 1 the segs 3 (the second half of
    the line 2, offset 64), 4 (the line 3) and 5 (the left half of the line 0).
    */
    static DoomMap splitLines();
};

#endif
