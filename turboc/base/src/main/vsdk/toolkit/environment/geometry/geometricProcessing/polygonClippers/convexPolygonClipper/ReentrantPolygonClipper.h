#ifndef __REENTRANT_POLYGON_CLIPPER__
#define __REENTRANT_POLYGON_CLIPPER__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"

/**
Clips a convex polygon in space against planes, one after another, with the
algorithm of "Reentrant Polygon Clipping" ([SUTH1974b]): a polygon is the
sequence of its corners, and the same code cuts it by each plane, so any convex
volume is a sequence of calls. It has no limit of corners.

The result of a call is a whole polygon, while the stages of the paper give each
corner to the next one as soon as they have it. `clipToHalfSpace` has a tolerance,
which the paper has not: it is for the programs that divide space many times, as
the cells of a binary space partition and the beams of a beam tracer, where
polygons without area would multiply. `ConvexWindowPolygonClipper` is the same
algorithm for the polygons of the raster, in homogeneous coordinates and with
the attributes of their corners.
Stateless.
*/
class ReentrantPolygonClipper {
  private:
    // Not implemented: it has no instances
    ReentrantPolygonClipper();
    static BOOLEAN isThin(const ArrayList<Vector3Dd> &polygon, double tolerance);

  public:
    /**
    The part of a convex polygon in the half-space `normal . p <= distance`
    @param normal a unit vector
    @param tolerance a positive length: a corner nearer than it to the plane is
    on the plane, corners nearer than it to each other are one, and a polygon
    thinner than it has no corners
    */
    static ArrayList<Vector3Dd> clipToHalfSpace(const ArrayList<Vector3Dd> &polygon, const Vector3Dd &normal,
        double distance, double tolerance);

    /**
    Keeps the part of the convex polygon where n . p + c >= minimumDistance. It
    has no tolerance, and gives also polygons without area
    */
    /// BORROW: `clippedRef`: valid during the call; never deleted here.
    static void clipByPlane(
        const ArrayList<Vector3Dd> &polygon,
        const Vector3Dd &normal,
        double constant,
        double minimumDistance,
        ArrayList<Vector3Dd> *clippedRef);
};

#endif
