//= References:                                                             =
//= [TELL1991] Teller, S.; Sequin, C. "Visibility Preprocessing For       =
//=          Interactive Walkthroughs", SIGGRAPH 1991.                    =

#ifndef __BINARY_SPACE_PARTITION_REACHABILITY__
#define __BINARY_SPACE_PARTITION_REACHABILITY__

#include "vsdk/toolkit/environment/geometry/spatialIndex/bsp/BinarySpacePartitionLeafMatrix.h"
#include "vsdk/toolkit/environment/geometry/spatialIndex/bsp/BinarySpacePartitionLinks.h"

class _BinarySpacePartitionPortal;

/**
Which leaves of a `BinarySpacePartitionTree` can be joined by a straight line
that only crosses some of its links: the ones that the program gives, as the
open ones. It is the cell to cell visibility of [TELL1991].

From each link, the search goes on through the links after it. Each one is cut by
the planes that separate the two before it from each other: what is out of them is not in any
line through both. When nothing of it is left, no line goes that way.

The result is conservative: a false is a proof that there is no line wider than the
tolerance, and a true only says that it was not discarded. It is symmetric, and
each leaf reaches itself.
Stateless.
*/
class BinarySpacePartitionReachability final {
  private:
    static java::ArrayList<_BinarySpacePartitionPortal> listPortals(const BinarySpacePartitionTree &tree,
        const BinarySpacePartitionLinks &links, const java::ArrayList<int> &ways);
    static java::ArrayList<java::ArrayList<int>> listExits(
        const java::ArrayList<_BinarySpacePartitionPortal> &portals, int leafCount);
    static java::ArrayList<int> sortByCount(const java::ArrayList<BinarySpacePartitionLeafSet> &sets);
    static BinarySpacePartitionLeafSet flood(const java::ArrayList<_BinarySpacePartitionPortal> &portals,
        const java::ArrayList<java::ArrayList<int>> &exits, int start, double tolerance);

  public:
    BinarySpacePartitionReachability() = delete;

    /**
    @param ways the indices of the links that can be crossed
    @param tolerance of the cells, as in `BinarySpacePartitionCell`
    */
    static BinarySpacePartitionLeafMatrix findReachable(const BinarySpacePartitionTree &tree,
        const BinarySpacePartitionLinks &links, const java::ArrayList<int> &ways, double tolerance);
};

#endif
