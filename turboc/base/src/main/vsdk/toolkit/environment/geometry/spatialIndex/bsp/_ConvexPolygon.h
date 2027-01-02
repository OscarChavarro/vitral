#ifndef ___CONVEX_POLYGON__
#define ___CONVEX_POLYGON__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"

/**
Measures of a convex polygon in space.
Stateless.
*/
class _ConvexPolygon {
  public:
    /** As long as the area, to where its corners are counterclockwise */
    static Vector3Dd areaVectorOf(const ArrayList<Vector3Dd> &polygon);
    static double areaOf(const ArrayList<Vector3Dd> &polygon) { return areaVectorOf(polygon).length(); }
    static double perimeterOf(const ArrayList<Vector3Dd> &polygon);
    static Vector3Dd middleOf(const ArrayList<Vector3Dd> &polygon);
    /**
    The unit normal of an edge, to out of the polygon and in its plane
    @param normal unit normal of the plane of the polygon, at any of its sides
    */
    static Vector3Dd edgeNormalOf(const ArrayList<Vector3Dd> &polygon, int edge, const Vector3Dd &normal);
};

#endif
