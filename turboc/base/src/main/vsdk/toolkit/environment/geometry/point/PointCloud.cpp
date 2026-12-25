#include "java/lang/Double.h"
#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/environment/geometry/element/GeometryBounds.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/environment/geometry/element/RayCrossingQuery.h"
#include "vsdk/toolkit/environment/geometry/element/RayHit.h"
#include "vsdk/toolkit/environment/geometry/element/_RayPickIntervals.h"
#include "vsdk/toolkit/environment/geometry/point/PointCloud.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidEulerOperators.h"

PointCloud::PointCloud(const ArrayList<Vector3Dd>& points,
    const ArrayList<ColorRgb>& colors, double pickRadius) :
    points(points), colors(colors), pickRadius(pickRadius),
    valid(pickRadius > 0 && Double::isFinite(pickRadius) && points.size() > 0 &&
        (colors.size() == 0 || colors.size() == points.size()))
{
    long i;
    for ( i = 0; valid && i < points.size(); i++ ) {
        const Vector3Dd& v = points.get(i);
        valid = Double::isFinite(v.x()) && Double::isFinite(v.y()) &&
            Double::isFinite(v.z());
    }
    for ( i = 0; valid && i < points.size(); i++ ) {
        const Vector3Dd& v = points.get(i);
        Vector3Dd low(v.x() - pickRadius, v.y() - pickRadius, v.z() - pickRadius);
        Vector3Dd high(v.x() + pickRadius, v.y() + pickRadius, v.z() + pickRadius);
        minimum = i == 0 ? low : Vector3Dd(Math::min(minimum.x(), low.x()),
            Math::min(minimum.y(), low.y()), Math::min(minimum.z(), low.z()));
        maximum = i == 0 ? high : Vector3Dd(Math::max(maximum.x(), high.x()),
            Math::max(maximum.y(), high.y()), Math::max(maximum.z(), high.z()));
    }
}

const ArrayList<Vector3Dd>& PointCloud::getPoints() const { return points; }
const ArrayList<ColorRgb>& PointCloud::getColors() const { return colors; }
double PointCloud::getPickRadius() const { return pickRadius; }
BOOLEAN PointCloud::isValid() const { return valid; }

int PointCloud::getPickVolumeCount() const { return (int)points.size(); }
BOOLEAN PointCloud::isPickable() const { return valid; }

BOOLEAN
PointCloud::pickInterval(int index, const Ray& ray, double* startRef, double* endRef) const
{
    return _RayPickIntervals::sphere(ray, points.get(index), pickRadius, startRef, endRef);
}

Vector3Dd
PointCloud::pickNormal(int index, const Vector3Dd& p) const
{
    return p.subtract(points.get(index));
}

BOOLEAN
PointCloud::doIntersectionFirstHit(const Ray& inRay, RayHit* outHitRef) const
{
    RayHit local;
    return queryFirstHit(inRay,
        RayCrossingQuery(VSDK::EPSILON, Double::POSITIVE_INFINITY),
        outHitRef != NULL ? outHitRef : &local) == RayFirstHitStatus::Hit;
}

void
PointCloud::doExtraInformation(const Ray& inRay, double inT, RayHit* outHitRef) const
{
    if ( outHitRef != NULL ) {
        queryFirstHit(inRay, RayCrossingQuery(inT, inT), outHitRef);
    }
}

RayCrossingSupport::Value
PointCloud::emitRayCrossings(const Ray& ray, const RayCrossingQuery& query,
    RayCrossingSink& sink) const
{
    return emitPickCrossings(this, ray, query, sink);
}

RayFirstHitStatus::Value
PointCloud::queryFirstHit(const Ray& ray, const RayCrossingQuery& query,
    RayHit* resultRef, RayBoundary* boundaryRef) const
{
    return queryPickFirstHit(this, ray, query, resultRef, boundaryRef);
}

RayFirstHitStatus::Value
PointCloud::querySurfaceDetail(const Ray& ray, const RayBoundary& boundary,
    RayHit* hitRef) const
{
    return queryPickSurfaceDetail(this, ray, boundary, hitRef);
}

void
PointCloud::getBounds(GeometryBounds& result) const
{
    if ( !valid || !result.setFinite(minimum, maximum) ) {
        result.setIndeterminate();
    }
}

double*
PointCloud::getMinMax() const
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
PointCloud::copyGeometry() const
{
    return new PointCloud(points, colors, pickRadius);
}

PolyhedralBoundedSolid*
PointCloud::exportToPolyhedralBoundedSolid() const
{
    if ( !valid ) {
        return NULL;
    }
    /// OWN: handed to `parentSolidRef`, returned to the caller.
    PolyhedralBoundedSolid* solid = new PolyhedralBoundedSolid();
    for ( int i = 0; i < (int)points.size(); i++ ) {
        PolyhedralBoundedSolidEulerOperators::mvfs(solid, points.get(i), i + 1, i + 1);
    }
    return solid;
}

const Class PointCloud::CLASS = { "PointCloud", &Geometry::CLASS };

const Class *
PointCloud::getClass() const
{
    return &CLASS;
}
