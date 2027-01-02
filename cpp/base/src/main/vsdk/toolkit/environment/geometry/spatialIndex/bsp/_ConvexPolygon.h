#ifndef ___CONVEX_POLYGON__
#define ___CONVEX_POLYGON__

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"

/**
Measures of a convex polygon in space.
Stateless.
*/
class _ConvexPolygon final {
  public:
    _ConvexPolygon() = delete;

    /** As long as the area, to where its corners are counterclockwise */
    static Vector3Dd areaVectorOf(const java::ArrayList<Vector3Dd> &polygon);
    static double areaOf(const java::ArrayList<Vector3Dd> &polygon) { return areaVectorOf(polygon).length(); }
    static double perimeterOf(const java::ArrayList<Vector3Dd> &polygon);
    static Vector3Dd middleOf(const java::ArrayList<Vector3Dd> &polygon);
    /**
    The unit normal of an edge, to out of the polygon and in its plane
    @param normal unit normal of the plane of the polygon, at any of its sides
    */
    static Vector3Dd edgeNormalOf(const java::ArrayList<Vector3Dd> &polygon, int edge, const Vector3Dd &normal);
};

#endif
