#ifndef __BINARY_SPACE_PARTITION_LINK_VALIDATOR__
#define __BINARY_SPACE_PARTITION_LINK_VALIDATOR__

#include "java/lang/String.h"
#include "vsdk/toolkit/environment/geometry/spatialIndex/bsp/BinarySpacePartitionLinks.h"

/**
Checks the links of a `BinarySpacePartitionSubdivision`: each one is in the
plane of its node and on a wall of its two cells, the ones of a cell cover
its walls, except the sides of the domain, the ones of a polygon have its
area, and no link is covered only in part.
It is slow, for the tests and for who doubts.
Stateless.
*/
class BinarySpacePartitionLinkValidator final {
  private:
    static void checkPlaces(const BinarySpacePartitionSubdivision &subdivision,
        const BinarySpacePartitionLinks &links, const java::ArrayList<BinarySpacePartitionCell *> &cells,
        java::ArrayList<java::String> &problems);
    static bool isOut(const Vector3Dd &point, const BinarySpacePartitionCell &cell, double allowed);
    static void checkWalls(const BinarySpacePartitionSubdivision &subdivision,
        const BinarySpacePartitionLinks &links, const java::ArrayList<BinarySpacePartitionCell *> &cells,
        java::ArrayList<java::String> &problems);
    static void checkAreas(const BinarySpacePartitionSubdivision &subdivision,
        const BinarySpacePartitionLinks &links, const java::ArrayList<java::ArrayList<Vector3Dd>> &polygons,
        java::ArrayList<java::String> &problems);
    static void checkCovers(const BinarySpacePartitionSubdivision &subdivision,
        const BinarySpacePartitionLinks &links, const java::ArrayList<java::ArrayList<Vector3Dd>> &polygons,
        java::ArrayList<java::String> &problems);
    static double depthOf(const Vector3Dd &point, const java::ArrayList<Vector3Dd> &polygon,
        const Vector3Dd &normal);

  public:
    BinarySpacePartitionLinkValidator() = delete;

    /**
    @param polygons the ones that divided the links
    @return what is wrong, in words; empty when nothing is
    */
    static java::ArrayList<java::String> validate(const BinarySpacePartitionSubdivision &subdivision,
        const BinarySpacePartitionLinks &links, const java::ArrayList<java::ArrayList<Vector3Dd>> &polygons);
};

#endif
