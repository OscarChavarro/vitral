#ifndef ___BSP_WALL__
#define ___BSP_WALL__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"

/**
A side of a `BinarySpacePartitionCell`: a convex polygon over a plane, whose
unit normal points out of the cell, `normal . p = distance`.
*/
class _BinarySpacePartitionWall {
  private:
    Vector3Dd normal;
    double distance;
    int planeIndex;
    ArrayList<Vector3Dd> polygon;

  public:
    // Only used by ArrayList
    _BinarySpacePartitionWall(): distance(0), planeIndex(0) {}
    _BinarySpacePartitionWall(const Vector3Dd &normal, double distance, int planeIndex,
        const ArrayList<Vector3Dd> &polygon):
        normal(normal), distance(distance), planeIndex(planeIndex), polygon(polygon) {}

    const Vector3Dd &getNormal() const { return normal; }
    double getDistance() const { return distance; }
    int getPlaneIndex() const { return planeIndex; }
    const ArrayList<Vector3Dd> &getPolygon() const { return polygon; }
};

#endif
