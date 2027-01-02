#ifndef __BINARY_SPACE_PARTITION_PORTAL__
#define __BINARY_SPACE_PARTITION_PORTAL__

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"

/**
A link, crossed in one of its two directions.
Immutable.
*/
class _BinarySpacePartitionPortal final {
  private:
    java::ArrayList<Vector3Dd> corners;
    Vector3Dd normal;
    double distance;
    int fromLeaf;
    int toLeaf;

  public:
    // Only used by ArrayList
    _BinarySpacePartitionPortal(): distance(0), fromLeaf(0), toLeaf(0) {}
    /**
    @param normal a unit vector, to the side of the leaf where the portal goes
    @param distance from the origin to its plane, along the normal
    */
    _BinarySpacePartitionPortal(const java::ArrayList<Vector3Dd> &corners, const Vector3Dd &normal, double distance,
        int fromLeaf, int toLeaf):
        corners(corners), normal(normal), distance(distance), fromLeaf(fromLeaf), toLeaf(toLeaf) {}

    const java::ArrayList<Vector3Dd> &getCorners() const { return corners; }
    const Vector3Dd &getNormal() const { return normal; }
    double getDistance() const { return distance; }
    int getFromLeaf() const { return fromLeaf; }
    int getToLeaf() const { return toLeaf; }

    /** Something of a polygon is after the portal */
    bool hasAfter(const java::ArrayList<Vector3Dd> &polygon, double tolerance) const {
        for ( int i = 0; i < polygon.size(); i++ ) {
            if ( polygon.get(i).dotProduct(normal) - distance > tolerance ) {
                return true;
            }
        }
        return false;
    }
    /** Something of a polygon is before the portal */
    bool hasBefore(const java::ArrayList<Vector3Dd> &polygon, double tolerance) const {
        for ( int i = 0; i < polygon.size(); i++ ) {
            if ( polygon.get(i).dotProduct(normal) - distance < -tolerance ) {
                return true;
            }
        }
        return false;
    }
};

#endif
