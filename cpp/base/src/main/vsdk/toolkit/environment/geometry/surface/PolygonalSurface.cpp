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

namespace {

/// Passes the crossings of the mesh on as crossings of the surface
class OwnerSink : public RayCrossingSink {
public:
    /// BORROW: `ownerRef`: kept in attribute `ownerRef` (see its owner); never deleted here.
    OwnerSink(const Geometry* ownerRef, RayCrossingSink& target) : ownerRef(ownerRef), target(target) {}
    void crossing(const RayCrossing& event) override
    {
        RayCrossing relabeled(event);
        relabeled.setGeometry(ownerRef);
        target.crossing(relabeled);
    }

private:
    /// BORROW: surface that sends the crossings; valid during the call.
    const Geometry* ownerRef;
    /// BORROW: sink of the caller; valid during the call that makes this object; never deleted
    /// here.
    RayCrossingSink& target;
};

}

PolygonalSurface::PolygonalSurface(const PolygonMesh& mesh) : mesh(mesh)
{
}

const PolygonMesh& PolygonalSurface::getMesh() const { return mesh; }
int PolygonalSurface::getPolygonCount() const { return mesh.getFaceCount(); }

void
PolygonalSurface::refineDetail(int, bool, RayHit*) const
{
}

bool
PolygonalSurface::doIntersectionFirstHit(const Ray& inRay, RayHit* outHitRef) const
{
    RayHit local;
    return queryFirstHit(inRay,
        RayCrossingQuery(VSDK::EPSILON, java::Double::POSITIVE_INFINITY),
        outHitRef != nullptr ? outHitRef : &local) == RayFirstHitStatus::Hit;
}

void
PolygonalSurface::doExtraInformation(const Ray& inRay, double inT, RayHit* outHitRef) const
{
    if ( outHitRef != nullptr ) {
        double t = inT;
        mesh.getFaceNear(inRay, inT, t);
        queryFirstHit(inRay, RayCrossingQuery(t, t), outHitRef);
    }
}

RayCrossingSupport
PolygonalSurface::emitRayCrossings(const Ray& ray, const RayCrossingQuery& query,
    RayCrossingSink& sink) const
{
    OwnerSink owned(this, sink);
    return mesh.emitRayCrossings(ray, query, owned);
}

RayFirstHitStatus
PolygonalSurface::queryFirstHit(const Ray& ray, const RayCrossingQuery& query,
    RayHit* resultRef, RayBoundary* boundaryRef) const
{
    RayBoundary inner;
    RayFirstHitStatus status = mesh.queryFirstHit(ray, query, resultRef, &inner);
    if ( boundaryRef != nullptr ) {
        *boundaryRef = RayBoundary();
    }
    if ( status != RayFirstHitStatus::Hit ) {
        return status;
    }
    if ( boundaryRef != nullptr ) {
        *boundaryRef = RayBoundary(inner.getT(), this, false, inner.getSurfaceIndex());
    }
    if ( resultRef != nullptr && resultRef->needsAnySurfaceData() ) {
        refineDetail((int)inner.getSurfaceIndex(), false, resultRef);
    }
    return status;
}

RayFirstHitStatus
PolygonalSurface::querySurfaceDetail(const Ray& ray, const RayBoundary& boundary,
    RayHit* hitRef) const
{
    if ( boundary.getGeometry() != this ) {
        if ( hitRef != nullptr ) {
            hitRef->clear();
        }
        return RayFirstHitStatus::InvalidInput;
    }
    RayBoundary inner(boundary);
    inner.setGeometry(&mesh);
    RayFirstHitStatus status = mesh.querySurfaceDetail(ray, inner, hitRef);
    if ( status == RayFirstHitStatus::Hit ) {
        refineDetail((int)boundary.getSurfaceIndex(), boundary.isNormalReversed(), hitRef);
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
