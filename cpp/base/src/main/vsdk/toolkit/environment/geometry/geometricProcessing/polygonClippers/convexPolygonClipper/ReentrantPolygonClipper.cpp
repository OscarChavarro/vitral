//= References:                                                             =
//= [SUTH1974b] Sutherland, Ivan E.; Hodgman, Gary W. "Reentrant Polygon  =
//=          Clipping", Communications of the ACM 17(1), 32-42, 1974.     =
//=          DOI: 10.1145/360767.360802.                                  =

#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonClippers/convexPolygonClipper/ReentrantPolygonClipper.h"

java::ArrayList<Vector3Dd>
ReentrantPolygonClipper::clipToHalfSpace(const java::ArrayList<Vector3Dd> &polygon, const Vector3Dd &normal,
    double distance, double tolerance)
{
    java::ArrayList<Vector3Dd> kept(polygon.size() + 1);
    for ( long i = 0; i < polygon.size(); i++ ) {
        const Vector3Dd &corner = polygon.get(i);
        const Vector3Dd &next = polygon.get((i + 1) % polygon.size());
        const double height = corner.dotProduct(normal) - distance;
        const double nextHeight = next.dotProduct(normal) - distance;
        const bool isInside = height <= tolerance;
        if ( isInside ) {
            kept.add(corner);
        }
        // An edge that ends on the plane has its corner already
        if ( isInside != (nextHeight <= tolerance) && java::Math::min(height, nextHeight) < -tolerance ) {
            kept.add(corner.add(next.subtract(corner).multiply(height/(height - nextHeight))));
        }
    }
    java::ArrayList<Vector3Dd> corners(kept.size());
    for ( long i = 0; i < kept.size(); i++ ) {
        if ( kept.get(i).distance(kept.get((i + 1) % kept.size())) > tolerance ) {
            corners.add(kept.get(i));
        }
    }
    if ( corners.size() < 3 || isThin(corners, tolerance) ) {
        corners.clear();
    }
    return corners;
}

bool
ReentrantPolygonClipper::isThin(const java::ArrayList<Vector3Dd> &polygon, double tolerance)
{
    Vector3Dd doubleArea;
    double longest = 0;
    for ( long i = 0; i < polygon.size(); i++ ) {
        const Vector3Dd corner = polygon.get(i).subtract(polygon.get(0));
        const Vector3Dd next = polygon.get((i + 1) % polygon.size()).subtract(polygon.get(0));
        doubleArea = doubleArea.add(corner.crossProduct(next));
        longest = java::Math::max(longest, corner.distance(next));
    }
    return doubleArea.length() <= 2*tolerance*longest;
}

void
ReentrantPolygonClipper::clipByPlane(
    const java::ArrayList<Vector3Dd> &polygon,
    const Vector3Dd &normal,
    double constant,
    double minimumDistance,
    java::ArrayList<Vector3Dd> *clippedRef)
{
    clippedRef->clear();
    const long n = polygon.size();
    for ( long i = 0; i < n; i++ ) {
        const Vector3Dd &s = polygon.get(i);
        const Vector3Dd &t = polygon.get((i + 1) % n);
        const double fs = normal.dotProduct(s) + constant - minimumDistance;
        const double ft = normal.dotProduct(t) + constant - minimumDistance;
        if ( fs >= 0.0 ) {
            clippedRef->add(s);
        }
        if ( (fs >= 0.0) != (ft >= 0.0) ) {
            const double u = fs / (fs - ft);
            clippedRef->add(s.add(t.subtract(s).multiply(u)));
        }
    }
}
