#include "java/lang/Double.h"
#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/environment/geometry/curve/PolylineSet.h"
#include "vsdk/toolkit/environment/geometry/element/GeometryBounds.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/environment/geometry/element/RayCrossingQuery.h"
#include "vsdk/toolkit/environment/geometry/element/RayHit.h"
#include "vsdk/toolkit/environment/geometry/element/_RayPickIntervals.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidEulerOperators.h"
#include "vsdk/toolkit/media/calligraphic/Calligraphic3DBuffer.h"

PolylineSet::PolylineSet(const ArrayList<Vector3Dd>& points,
    const ArrayList<ArrayList<int> >& polylines,
    const ArrayList<ColorRgb>& colors, BOOLEAN colorPerVertex,
    double pickRadius) :
    points(points), polylines(polylines), colors(colors),
    colorPerVertex(colorPerVertex), pickRadius(pickRadius),
    valid(isValid(points, polylines, colors, colorPerVertex, pickRadius))
{
    if ( !valid ) {
        return;
    }
    for ( long p = 0; p < polylines.size(); p++ ) {
        const ArrayList<int>& line = polylines.get(p);
        if ( line.size() == 1 ) {
            // A single point: a segment of no length, picked as a sphere
            segmentStarts.add(line.get(0));
            segmentEnds.add(line.get(0));
        }
        long j;
        for ( j = 0; j + 1 < line.size(); j++ ) {
            segmentStarts.add(line.get(j));
            segmentEnds.add(line.get(j + 1));
        }
        for ( j = 0; j < line.size(); j++ ) {
            const Vector3Dd& v = points.get(line.get(j));
            Vector3Dd low(v.x() - pickRadius, v.y() - pickRadius, v.z() - pickRadius);
            Vector3Dd high(v.x() + pickRadius, v.y() + pickRadius, v.z() + pickRadius);
            BOOLEAN first = p == 0 && j == 0;
            minimum = first ? low : Vector3Dd(Math::min(minimum.x(), low.x()),
                Math::min(minimum.y(), low.y()), Math::min(minimum.z(), low.z()));
            maximum = first ? high : Vector3Dd(Math::max(maximum.x(), high.x()),
                Math::max(maximum.y(), high.y()), Math::max(maximum.z(), high.z()));
        }
    }
}

BOOLEAN
PolylineSet::isValid(const ArrayList<Vector3Dd>& points,
    const ArrayList<ArrayList<int> >& polylines,
    const ArrayList<ColorRgb>& colors, BOOLEAN colorPerVertex,
    double pickRadius)
{
    if ( !(pickRadius > 0) || !Double::isFinite(pickRadius) || polylines.size() == 0 ) {
        return FALSE;
    }
    long expectedColors = colorPerVertex ? points.size() : polylines.size();
    if ( colors.size() != 0 && colors.size() != expectedColors ) {
        return FALSE;
    }
    for ( long p = 0; p < polylines.size(); p++ ) {
        const ArrayList<int>& line = polylines.get(p);
        if ( line.size() == 0 ) {
            return FALSE;
        }
        for ( long j = 0; j < line.size(); j++ ) {
            if ( line.get(j) < 0 || line.get(j) >= points.size() ) {
                return FALSE;
            }
        }
    }
    for ( long i = 0; i < points.size(); i++ ) {
        const Vector3Dd& v = points.get(i);
        if ( !Double::isFinite(v.x()) || !Double::isFinite(v.y()) ||
             !Double::isFinite(v.z()) ) {
            return FALSE;
        }
    }
    return TRUE;
}

const ArrayList<Vector3Dd>& PolylineSet::getPoints() const { return points; }
const ArrayList<ArrayList<int> >& PolylineSet::getPolylines() const { return polylines; }
const ArrayList<ColorRgb>& PolylineSet::getColors() const { return colors; }
BOOLEAN PolylineSet::isColorPerVertex() const { return colorPerVertex; }
double PolylineSet::getPickRadius() const { return pickRadius; }
int PolylineSet::getSegmentCount() const { return (int)segmentStarts.size(); }
BOOLEAN PolylineSet::isValid() const { return valid; }

int PolylineSet::getPickVolumeCount() const { return (int)segmentStarts.size(); }
BOOLEAN PolylineSet::isPickable() const { return valid; }

BOOLEAN
PolylineSet::pickInterval(int index, const Ray& ray, double* startRef, double* endRef) const
{
    return _RayPickIntervals::capsule(ray, points.get(segmentStarts.get(index)),
        points.get(segmentEnds.get(index)), pickRadius, startRef, endRef);
}

Vector3Dd
PolylineSet::pickNormal(int index, const Vector3Dd& p) const
{
    // From the nearest point of the segment
    const Vector3Dd& a = points.get(segmentStarts.get(index));
    const Vector3Dd& b = points.get(segmentEnds.get(index));
    Vector3Dd axis = b.subtract(a);
    double lengthSquared = axis.dotProduct(axis);
    double s = lengthSquared > 0 ? p.subtract(a).dotProduct(axis) / lengthSquared : 0;
    s = s < 0 ? 0 : s > 1 ? 1 : s;
    return p.subtract(a.add(axis.multiply(s)));
}

BOOLEAN
PolylineSet::doIntersectionFirstHit(const Ray& inRay, RayHit* outHitRef) const
{
    RayHit local;
    return queryFirstHit(inRay,
        RayCrossingQuery(VSDK::EPSILON, Double::POSITIVE_INFINITY),
        outHitRef != NULL ? outHitRef : &local) == RayFirstHitStatus::Hit;
}

void
PolylineSet::doExtraInformation(const Ray& inRay, double inT, RayHit* outHitRef) const
{
    if ( outHitRef != NULL ) {
        queryFirstHit(inRay, RayCrossingQuery(inT, inT), outHitRef);
    }
}

RayCrossingSupport::Value
PolylineSet::emitRayCrossings(const Ray& ray, const RayCrossingQuery& query,
    RayCrossingSink& sink) const
{
    return emitPickCrossings(this, ray, query, sink);
}

RayFirstHitStatus::Value
PolylineSet::queryFirstHit(const Ray& ray, const RayCrossingQuery& query,
    RayHit* resultRef, RayBoundary* boundaryRef) const
{
    return queryPickFirstHit(this, ray, query, resultRef, boundaryRef);
}

RayFirstHitStatus::Value
PolylineSet::querySurfaceDetail(const Ray& ray, const RayBoundary& boundary,
    RayHit* hitRef) const
{
    return queryPickSurfaceDetail(this, ray, boundary, hitRef);
}

void
PolylineSet::getBounds(GeometryBounds& result) const
{
    if ( !valid || !result.setFinite(minimum, maximum) ) {
        result.setIndeterminate();
    }
}

double*
PolylineSet::getMinMax() const
{
    /// OWN: returned to the caller.
    double* m = new double[6];
    m[0] = minimum.x();
    m[1] = minimum.y();
    m[2] = minimum.z();
    m[3] = maximum.x();
    m[4] = maximum.y();
    m[5] = maximum.z();
    return m;
}

Geometry*
PolylineSet::copyGeometry() const
{
    return new PolylineSet(points, polylines, colors, colorPerVertex, pickRadius);
}

Calligraphic3DBuffer*
PolylineSet::exportToCalligraphic3DBuffer()
{
    /// OWN: returned to the caller.
    Calligraphic3DBuffer* lines = new Calligraphic3DBuffer();
    for ( int i = 0; i < getSegmentCount(); i++ ) {
        if ( segmentStarts.get(i) != segmentEnds.get(i) ) {
            lines->add3DLine(points.get(segmentStarts.get(i)), points.get(segmentEnds.get(i)));
        }
    }
    return lines;
}

PolyhedralBoundedSolid*
PolylineSet::exportToPolyhedralBoundedSolid() const
{
    if ( !valid ) {
        return NULL;
    }
    /// OWN: handed to `parentSolidRef`, returned to the caller.
    PolyhedralBoundedSolid* solid = new PolyhedralBoundedSolid();
    int vertexId = 0;
    int faceId = 0;
    for ( long p = 0; p < polylines.size(); p++ ) {
        const ArrayList<int>& line = polylines.get(p);
        // Closed: 3 or more points and back to the first one
        BOOLEAN closed = line.size() >= 4 && line.get(0) == line.get(line.size() - 1);
        long corners = closed ? line.size() - 1 : line.size();
        int face = ++faceId;
        int first = ++vertexId;
        PolyhedralBoundedSolidEulerOperators::mvfs(solid, points.get(line.get(0)), first, face);
        for ( long j = 1; j < corners; j++ ) {
            vertexId++;
            PolyhedralBoundedSolidEulerOperators::smev(solid, face, vertexId - 1, vertexId,
                points.get(line.get(j)));
        }
        if ( closed ) {
            PolyhedralBoundedSolidEulerOperators::smef(solid, face, vertexId, first, ++faceId);
        }
    }
    return solid;
}

const Class PolylineSet::CLASS = { "PolylineSet", &Curve::CLASS };

const Class *
PolylineSet::getClass() const
{
    return &CLASS;
}
