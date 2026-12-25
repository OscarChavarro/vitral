#include "java/lang/Double.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/environment/geometry/element/RayBoundary.h"
#include "vsdk/toolkit/environment/geometry/element/RayCrossing.h"
#include "vsdk/toolkit/environment/geometry/element/RayCrossingQuery.h"
#include "vsdk/toolkit/environment/geometry/element/RayCrossingSink.h"
#include "vsdk/toolkit/environment/geometry/element/RayHit.h"
#include "vsdk/toolkit/environment/geometry/element/_RayPickIntervals.h"
#include "vsdk/toolkit/environment/geometry/element/_RayPickVolumes.h"

namespace {

/// The union of the volumes along the line of the ray
void
collect(const Ray& ray, int count, const _RayPickVolumes& volumes,
    bool (_RayPickVolumes::*interval)(int, const Ray&, double*, double*) const, _RayPickIntervals& intervals)
{
    double start = 0;
    double end = 0;
    for ( int i = 0; i < count; i++ ) {
        if ( (volumes.*interval)(i, ray, &start, &end) ) {
            intervals.add(i, start, end);
        }
    }
    intervals.merge();
}

}

void
_RayPickVolumes::fillDetail(int index, const Ray& ray, double t, bool normalReversed, RayHit* hitRef) const
{
    if ( hitRef == nullptr || !hitRef->needsAnySurfaceData() ) {
        return;
    }
    hitRef->beginDetailEvaluation();
    Vector3Dd p = ray.getOrigin().add(ray.getDirection().multiply(t));
    if ( hitRef->needsPoint() ) {
        hitRef->setPoint(p);
        hitRef->markDetailAvailable(RayHit::DETAIL_POINT);
    }
    Vector3Dd normal = pickNormal(index, p);
    if ( hitRef->needsNormal() && normal.length() > 0 ) {
        normal = normal.normalized();
        hitRef->setNormal(normalReversed ? normal.multiply(-1) : normal);
        hitRef->markDetailAvailable(RayHit::DETAIL_NORMAL);
    }
}

RayFirstHitStatus
_RayPickVolumes::queryPickFirstHit(const Geometry* ownerRef, const Ray& ray,
    const RayCrossingQuery& query, RayHit* resultRef, RayBoundary* boundaryRef) const
{
    if ( resultRef != nullptr ) {
        resultRef->clear();
    }
    if ( boundaryRef != nullptr ) {
        *boundaryRef = RayBoundary();
    }
    RayFirstHitStatus status = _RayPickIntervals::validate(ray, query);
    if ( status != RayFirstHitStatus::Hit ) {
        return status;
    }
    if ( !isPickable() ) {
        return RayFirstHitStatus::InvalidInput;
    }
    _RayPickIntervals intervals;
    collect(ray, getPickVolumeCount(), *this, &_RayPickVolumes::pickInterval, intervals);
    for ( int k = 0; k < intervals.getBoundaryCount(); k++ ) {
        double t = intervals.getBoundary(k);
        if ( t < query.getMinT() ) {
            continue;
        }
        if ( t > query.getMaxT() ) {
            break;
        }
        if ( !java::Double::isFinite(t) ) {
            return RayFirstHitStatus::Indeterminate;
        }
        int index = intervals.getBoundaryOwner(k);
        if ( boundaryRef != nullptr ) {
            *boundaryRef = RayBoundary(t, ownerRef, false, index);
        }
        if ( resultRef != nullptr ) {
            resultRef->setHitDistance(t);
            if ( resultRef->shouldStoreRay() ) {
                resultRef->setRay(ray.withT(t));
            }
            fillDetail(index, ray, t, false, resultRef);
        }
        return RayFirstHitStatus::Hit;
    }
    return RayFirstHitStatus::Miss;
}

RayFirstHitStatus
_RayPickVolumes::queryPickSurfaceDetail(const Geometry* ownerRef, const Ray& ray,
    const RayBoundary& boundary, RayHit* hitRef) const
{
    if ( hitRef != nullptr ) {
        hitRef->clear();
    }
    if ( hitRef == nullptr || boundary.getGeometry() != ownerRef || boundary.getSurfaceIndex() < 0 ||
         boundary.getSurfaceIndex() >= getPickVolumeCount() || !java::Double::isFinite(boundary.getT()) ) {
        return RayFirstHitStatus::InvalidInput;
    }
    if ( boundary.getInstanceCount() != 0 ) {
        return RayFirstHitStatus::Unsupported;
    }
    hitRef->setHitDistance(boundary.getT());
    if ( hitRef->shouldStoreRay() ) {
        hitRef->setRay(ray.withT(boundary.getT()));
    }
    fillDetail((int)boundary.getSurfaceIndex(), ray, boundary.getT(), boundary.isNormalReversed(), hitRef);
    return RayFirstHitStatus::Hit;
}

RayCrossingSupport
_RayPickVolumes::emitPickCrossings(const Geometry* ownerRef, const Ray& ray,
    const RayCrossingQuery& query, RayCrossingSink& sink) const
{
    RayFirstHitStatus status = _RayPickIntervals::validate(ray, query);
    if ( status == RayFirstHitStatus::Unsupported ) {
        return RayCrossingSupport::Unsupported;
    }
    if ( status != RayFirstHitStatus::Hit || !isPickable() ) {
        return RayCrossingSupport::InvalidInput;
    }
    _RayPickIntervals intervals;
    collect(ray, getPickVolumeCount(), *this, &_RayPickVolumes::pickInterval, intervals);
    for ( int k = 0; k < intervals.getBoundaryCount(); k++ ) {
        if ( !java::Double::isFinite(intervals.getBoundary(k)) ) {
            return RayCrossingSupport::Indeterminate;
        }
    }
    for ( int k = 0; k < intervals.getBoundaryCount(); k++ ) {
        double t = intervals.getBoundary(k);
        if ( t >= query.getMinT() && t <= query.getMaxT() ) {
            RayCrossing event(t, ownerRef, RayCrossing::Kind::Unclassified);
            event.setSurfaceIndex(intervals.getBoundaryOwner(k));
            sink.crossing(event);
        }
    }
    return RayCrossingSupport::Supported;
}
