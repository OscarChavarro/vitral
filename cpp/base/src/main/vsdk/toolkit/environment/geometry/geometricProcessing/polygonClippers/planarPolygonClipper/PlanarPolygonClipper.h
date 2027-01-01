#ifndef __PLANAR_POLYGON_CLIPPER__
#define __PLANAR_POLYGON_CLIPPER__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector2Dd.h"
#include "vsdk/toolkit/environment/geometry/element/Vertex2D.h"
#include "vsdk/toolkit/environment/geometry/surface/polygon/Polygon2D.h"

/**
The 2D clips that do not need the Weiler-Atherton clipper: polygons against a
line, segments and convex polygons against a convex polygon, segments against a
general polygon (with holes, even-odd rule), and conversions to and from
Polygon2D. The discontinuity location, the hidden surface removal and the
leaves of the Doom maps use them. Convex polygons are counter clockwise.
Stateless.
*/
class PlanarPolygonClipper {
  private:
    static constexpr int MAXIMUM_CUTS = 512;

    static double cross(const Vector2Dd &a, const Vector2Dd &b);
    static double distanceToSegment(const Vector2Dd &p, const Vector2Dd &a, const Vector2Dd &b);
    static bool lexicographicallyBefore(const Vector2Dd &a, const Vector2Dd &b);

  public:
    /** Twice the signed area: positive for a counter clockwise polygon */
    static double doubleSignedArea(const java::ArrayList<Vector2Dd> &polygon);

    /** Reverses the polygon when it is clockwise */
    /// BORROW: `polygonRef`: valid during the call; never deleted here.
    static void makeCounterClockwise(java::ArrayList<Vector2Dd> *polygonRef);

    /**
    Clips the segment ab to the convex polygon (Cyrus-Beck). Returns false
    when nothing of it is left
    */
    /// BORROW: `aRef`, `bRef`: valid during the call; never deleted here.
    static bool clipSegmentToConvex(
        const java::ArrayList<Vector2Dd> &convex,
        Vector2Dd *aRef,
        Vector2Dd *bRef,
        double tolerance);

    /**
    The convex hull of the points, counter clockwise, without collinear
    points (Andrew's monotone chain); fewer than 3 points when they are
    collinear
    */
    /// BORROW: `hullRef`: valid during the call; never deleted here.
    static void convexHull(const java::ArrayList<Vector2Dd> &points, java::ArrayList<Vector2Dd> *hullRef);

    /** Sutherland-Hodgman clip of a polygon by a convex polygon */
    /// BORROW: `clippedRef`: valid during the call; never deleted here.
    static void clipToConvex(
        const java::ArrayList<Vector2Dd> &subject,
        const java::ArrayList<Vector2Dd> &convex,
        java::ArrayList<Vector2Dd> *clippedRef);

    /**
    The part of a convex polygon on the right side of a line, or on it. Without
    corners if it has less than three
    @param tolerance the distance to the line under which a corner is on it
    */
    static java::ArrayList<Vector2Dd> clipToRightSide(
        const java::ArrayList<Vector2Dd> &polygon,
        const Vector2Dd &origin,
        const Vector2Dd &direction,
        double tolerance);

    /**
    The part of a contour, convex or not, where a*x + b*y + c >= 0. The parts of
    a contour that is not convex are joined by edges over the line
    */
    static java::ArrayList<Vector2Dd> clipToHalfPlane(
        const java::ArrayList<Vertex2D> &contour,
        double a,
        double b,
        double c);

    /** Whether the segment, inside the convex polygon, lies on one of its edges (on the line of the edge) */
    static bool liesOnConvexBoundary(
        const java::ArrayList<Vector2Dd> &convex,
        const Vector2Dd &a,
        const Vector2Dd &b,
        double tolerance);

    /** 1 inside, 0 on the boundary (within tolerance), -1 outside; even-odd over all loops */
    static int classifyPoint(const Polygon2D &polygon, const Vector2Dd &point, double tolerance);

    /** Whether the polygon has a loop with 3 vertices or more */
    static bool hasArea(const Polygon2D &polygon);

    /**
    The pieces of the segment ab that lie in the closed polygon (inside or
    on its boundary), appended as pairs of points
    */
    /// BORROW: `piecesRef`: valid during the call; never deleted here.
    static void clipSegmentToClosedPolygon(
        const Polygon2D &polygon,
        const Vector2Dd &a,
        const Vector2Dd &b,
        double tolerance,
        java::ArrayList<Vector2Dd> *piecesRef);

    /** Fills a new polygon (one empty loop, as constructed) with one loop of the points */
    /// BORROW: `targetRef`: valid during the call; never deleted here.
    static void setPolygon(const java::ArrayList<Vector2Dd> &points, Polygon2D *targetRef);

    /** Fills a new polygon (one empty loop, as constructed) with the loops of source with 3 vertices or more */
    /// BORROW: `targetRef`: valid during the call; never deleted here.
    static void copyPolygon(const Polygon2D &source, Polygon2D *targetRef);

    /**
    Fills a new polygon with the loops of source cleaned for the
    Weiler-Atherton clipper: without vertices closer than mergeDistance to the
    previous one, without collinear vertices (spikes included), and without
    the loops left with less than 3 vertices or thinner than minimumWidth
    (2 area / perimeter)
    */
    /// BORROW: `targetRef`: valid during the call; never deleted here.
    static void sanitizePolygon(const Polygon2D &source, double mergeDistance, double minimumWidth, Polygon2D *targetRef);
};

#endif
