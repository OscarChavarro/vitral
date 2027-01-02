#ifndef __BSP_PORTAL__
#define __BSP_PORTAL__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"

/**
A link, crossed in one of its two directions.
Immutable.
*/
class _BinarySpacePartitionPortal {
  private:
    ArrayList<Vector3Dd> corners;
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
    _BinarySpacePartitionPortal(const ArrayList<Vector3Dd> &corners, const Vector3Dd &normal, double distance,
        int fromLeaf, int toLeaf):
        corners(corners), normal(normal), distance(distance), fromLeaf(fromLeaf), toLeaf(toLeaf) {}

    const ArrayList<Vector3Dd> &getCorners() const { return corners; }
    const Vector3Dd &getNormal() const { return normal; }
    double getDistance() const { return distance; }
    int getFromLeaf() const { return fromLeaf; }
    int getToLeaf() const { return toLeaf; }

    /** Something of a polygon is after the portal */
    BOOLEAN hasAfter(const ArrayList<Vector3Dd> &polygon, double tolerance) const {
        for ( int i = 0; i < polygon.size(); i++ ) {
            if ( polygon.get(i).dotProduct(normal) - distance > tolerance ) {
                return TRUE;
            }
        }
        return FALSE;
    }
    /** Something of a polygon is before the portal */
    BOOLEAN hasBefore(const ArrayList<Vector3Dd> &polygon, double tolerance) const {
        for ( int i = 0; i < polygon.size(); i++ ) {
            if ( polygon.get(i).dotProduct(normal) - distance < -tolerance ) {
                return TRUE;
            }
        }
        return FALSE;
    }
};

#endif
