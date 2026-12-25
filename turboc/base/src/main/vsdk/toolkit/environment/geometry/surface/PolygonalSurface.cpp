#include "java/lang/Double.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/environment/geometry/element/GeometryBounds.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/environment/geometry/element/RayBoundary.h"
#include "vsdk/toolkit/environment/geometry/element/RayCrossing.h"
#include "vsdk/toolkit/environment/geometry/element/RayCrossingQuery.h"
#include "vsdk/toolkit/environment/geometry/element/RayCrossingSink.h"
#include "vsdk/toolkit/environment/geometry/element/RayHit.h"
#include "vsdk/toolkit/environment/geometry/surface/PolygonalSurface.h"

/**
Passes the crossings of the mesh on as crossings of the surface

C++ port note: a class of this file (in an unnamed namespace in the cpp
port), named after it
*/
class _PolygonalSurfaceOwnerSink : public RayCrossingSink {
public:
    _PolygonalSurfaceOwnerSink(const Geometry* owner, RayCrossingSink& target) : owner(owner), target(target) {}
    void crossing(const RayCrossing& event)
    {
        RayCrossing relabeled(event);
        relabeled.setGeometry(owner);
        target.crossing(relabeled);
    }

private:
    const Geometry* owner;
    RayCrossingSink& target;
};

PolygonalSurface::PolygonalSurface(const PolygonMesh& mesh) : mesh(mesh)
{
}

const PolygonMesh& PolygonalSurface::getMesh() const { return mesh; }
int PolygonalSurface::getPolygonCount() const { return mesh.getFaceCount(); }

void
PolygonalSurface::refineDetail(int, BOOLEAN, RayHit*) const
{
}

BOOLEAN
PolygonalSurface::doIntersectionFirstHit(const Ray& inRay, RayHit* outHit) const
{
    RayHit local;
    return queryFirstHit(inRay,
        RayCrossingQuery(VSDK::EPSILON, Double::POSITIVE_INFINITY),
        outHit != NULL ? outHit : &local) == RayFirstHitStatus::Hit;
}

void
PolygonalSurface::doExtraInformation(const Ray& inRay, double inT, RayHit* outHit) const
{
    if ( outHit != NULL ) {
        double t = inT;
        mesh.getFaceNear(inRay, inT, t);
        queryFirstHit(inRay, RayCrossingQuery(t, t), outHit);
    }
}

RayCrossingSupport::Value
PolygonalSurface::emitRayCrossings(const Ray& ray, const RayCrossingQuery& query,
    RayCrossingSink& sink) const
{
    _PolygonalSurfaceOwnerSink owned(this, sink);
    return mesh.emitRayCrossings(ray, query, owned);
}

RayFirstHitStatus::Value
PolygonalSurface::queryFirstHit(const Ray& ray, const RayCrossingQuery& query,
    RayHit* result, RayBoundary* boundary) const
{
    RayBoundary inner;
    RayFirstHitStatus::Value status = mesh.queryFirstHit(ray, query, result, &inner);
    if ( boundary != NULL ) {
        *boundary = RayBoundary();
    }
    if ( status != RayFirstHitStatus::Hit ) {
        return status;
    }
    if ( boundary != NULL ) {
        *boundary = RayBoundary(inner.getT(), this, FALSE, inner.getSurfaceIndex());
    }
    if ( result != NULL && result->needsAnySurfaceData() ) {
        refineDetail((int)inner.getSurfaceIndex(), FALSE, result);
    }
    return status;
}

RayFirstHitStatus::Value
PolygonalSurface::querySurfaceDetail(const Ray& ray, const RayBoundary& boundary,
    RayHit* hit) const
{
    if ( boundary.getGeometry() != this ) {
        if ( hit != NULL ) {
            hit->clear();
        }
        return RayFirstHitStatus::InvalidInput;
    }
    RayBoundary inner(boundary);
    inner.setGeometry(&mesh);
    RayFirstHitStatus::Value status = mesh.querySurfaceDetail(ray, inner, hit);
    if ( status == RayFirstHitStatus::Hit ) {
        refineDetail((int)boundary.getSurfaceIndex(), boundary.isNormalReversed(), hit);
    }
    return status;
}

void
PolygonalSurface::getBounds(GeometryBounds& result) const
{
    mesh.getBounds(result);
}

double*
PolygonalSurface::getMinMax() const
{
    return mesh.getMinMax();
}

PolyhedralBoundedSolid*
PolygonalSurface::exportToPolyhedralBoundedSolid() const
{
    return mesh.exportToPolyhedralBoundedSolid();
}

const Class PolygonalSurface::CLASS = { "PolygonalSurface", &Surface::CLASS };

const Class *
PolygonalSurface::getClass() const
{
    return &CLASS;
}
