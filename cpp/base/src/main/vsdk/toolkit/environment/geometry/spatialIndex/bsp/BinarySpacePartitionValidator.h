#ifndef __BINARY_SPACE_PARTITION_VALIDATOR__
#define __BINARY_SPACE_PARTITION_VALIDATOR__

#include "java/lang/String.h"
#include "vsdk/toolkit/environment/geometry/spatialIndex/bsp/BinarySpacePartitionSubdivision.h"

/**
Checks a `BinarySpacePartitionSubdivision` against the polygons that it was made
from: its cells are convex and fill the domain without being one over the other,
no polygon crosses the inside of a cell, each polygon has its whole area in the
walls of the cells at its two sides, and the tree finds the cell of a point.
It is slow, for the tests and for who doubts.
Stateless.
*/
class BinarySpacePartitionValidator final {
  private:
    static void checkCells(const BinarySpacePartitionSubdivision &subdivision,
        const java::ArrayList<BinarySpacePartitionCell *> &cells, java::ArrayList<java::String> &problems);
    static bool isConvex(const BinarySpacePartitionCell &cell, double tolerance);
    static void checkPolygons(const BinarySpacePartitionSubdivision &subdivision,
        const java::ArrayList<BinarySpacePartitionCell *> &cells,
        const java::ArrayList<java::ArrayList<Vector3Dd>> &polygons, java::ArrayList<java::String> &problems);
    static bool areApart(const java::ArrayList<Vector3Dd> &polygon, const AxisAlignedBoundingBox &box,
        double tolerance);
    static java::ArrayList<Vector3Dd> clip(const java::ArrayList<Vector3Dd> &polygon,
        const BinarySpacePartitionCell &cell, double tolerance);
    /// BORROW: `lowestRef`, `highestRef`: valid during the call; never deleted here.
    static void findHeights(const BinarySpacePartitionCell &cell, const InfinitePlane &plane, double *lowestRef,
        double *highestRef);
    static double areaOf(const java::ArrayList<Vector3Dd> &polygon);
    static double perimeterOf(const java::ArrayList<Vector3Dd> &polygon);
    static void checkPoints(const BinarySpacePartitionSubdivision &subdivision,
        const java::ArrayList<BinarySpacePartitionCell *> &cells, java::ArrayList<java::String> &problems);
    static double depthOf(const Vector3Dd &point, const BinarySpacePartitionCell &cell);

  public:
    BinarySpacePartitionValidator() = delete;

    /**
    @param polygons the ones that the builder received
    @return what is wrong, in words; empty when nothing is
    */
    static java::ArrayList<java::String> validate(const BinarySpacePartitionSubdivision &subdivision,
        const java::ArrayList<java::ArrayList<Vector3Dd>> &polygons);
};

#endif
