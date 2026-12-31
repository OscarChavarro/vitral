#ifndef ___BINARY_SPACE_PARTITION_WALL__
#define ___BINARY_SPACE_PARTITION_WALL__

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"

/**
A side of a `BinarySpacePartitionCell`: a convex polygon over a plane, whose
unit normal points out of the cell, `normal . p = distance`.
*/
class _BinarySpacePartitionWall final {
  private:
    Vector3Dd normal;
    double distance;
    int planeIndex;
    java::ArrayList<Vector3Dd> polygon;

  public:
    // Only used by ArrayList
    _BinarySpacePartitionWall(): distance(0), planeIndex(0) {}
    _BinarySpacePartitionWall(const Vector3Dd &normal, double distance, int planeIndex,
        const java::ArrayList<Vector3Dd> &polygon):
        normal(normal), distance(distance), planeIndex(planeIndex), polygon(polygon) {}

    const Vector3Dd &getNormal() const { return normal; }
    double getDistance() const { return distance; }
    int getPlaneIndex() const { return planeIndex; }
    const java::ArrayList<Vector3Dd> &getPolygon() const { return polygon; }
};

#endif
