#ifndef __BSP_VALIDATOR__
#define __BSP_VALIDATOR__

#include "vsdk/toolkit/common/VSDK.h"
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
class BinarySpacePartitionValidator {
  private:
    static void checkCells(const BinarySpacePartitionSubdivision &subdivision,
        const ArrayList<BinarySpacePartitionCell *> &cells, ArrayList<String> &problems);
    static BOOLEAN isConvex(const BinarySpacePartitionCell &cell, double tolerance);
    static void checkPolygons(const BinarySpacePartitionSubdivision &subdivision,
        const ArrayList<BinarySpacePartitionCell *> &cells,
        const ArrayList<ArrayList<Vector3Dd> > &polygons, ArrayList<String> &problems);
    static BOOLEAN areApart(const ArrayList<Vector3Dd> &polygon, const AxisAlignedBoundingBox &box,
        double tolerance);
    static ArrayList<Vector3Dd> clip(const ArrayList<Vector3Dd> &polygon,
        const BinarySpacePartitionCell &cell, double tolerance);
    /// BORROW: `lowestRef`, `highestRef`: valid during the call; never deleted here.
    static void findHeights(const BinarySpacePartitionCell &cell, const InfinitePlane &plane, double *lowestRef,
        double *highestRef);
    static double areaOf(const ArrayList<Vector3Dd> &polygon);
    static double perimeterOf(const ArrayList<Vector3Dd> &polygon);
    static void checkPoints(const BinarySpacePartitionSubdivision &subdivision,
        const ArrayList<BinarySpacePartitionCell *> &cells, ArrayList<String> &problems);
    static double depthOf(const Vector3Dd &point, const BinarySpacePartitionCell &cell);

  public:
    /**
    @param polygons the ones that the builder received
    @return what is wrong, in words; empty when nothing is
    */
    static ArrayList<String> validate(const BinarySpacePartitionSubdivision &subdivision,
        const ArrayList<ArrayList<Vector3Dd> > &polygons);
};

#endif
