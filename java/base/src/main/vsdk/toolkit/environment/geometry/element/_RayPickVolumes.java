package vsdk.toolkit.environment.geometry.element;

import java.util.ArrayList;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.Geometry;

/**
Ray queries of a geometry made of convex pick volumes (spheres around
points, capsules around segments), answered on the boundary of their union
(see `_RayPickIntervals`): the first hit is the first boundary at or after
`minT`, and every boundary in the query interval is an `Unclassified`
crossing. The surface index of a hit is the index of its volume.

Package-internal base of the curve and point geometries, which say what
their volumes are.
C++ port note: a second base class there (the geometries also extend
`Geometry`), an interface with default methods here.
*/
public interface _RayPickVolumes {

    int getPickVolumeCount();

    /**
    Interval of the line of the ray inside volume `index`.
    @return false when the line misses it
    */
    /// BORROW: `startRef`, `endRef`: valid during the call.
    boolean pickInterval(int index, Ray ray, double[] startRef, double[] endRef);

    /** Outward normal of volume `index` at point `p` of its border. */
    Vector3Dd pickNormal(int index, Vector3Dd p);

    /** @return true when the geometry can be queried */
    boolean isPickable();

    /// BORROW: `ownerRef`: kept in attribute `geometryRef` (see its owner).
    /// BORROW: `resultRef`, `boundaryRef`: valid during the call.
    default RayFirstHitStatus queryPickFirstHit(Geometry ownerRef, Ray ray, RayCrossingQuery query, RayHit resultRef, RayBoundary boundaryRef)
    {
        if ( resultRef != null ) {
            resultRef.clear();
        }
        if ( boundaryRef != null ) {
            boundaryRef.assign(new RayBoundary());
        }
        RayFirstHitStatus status = _RayPickIntervals.validate(ray, query);
        if ( status != RayFirstHitStatus.Hit ) {
            return status;
        }
        if ( !isPickable() ) {
            return RayFirstHitStatus.InvalidInput;
        }
        _RayPickIntervals intervals = new _RayPickIntervals();
        collect(ray, getPickVolumeCount(), this, intervals);
        for ( int k = 0; k < intervals.getBoundaryCount(); k++ ) {
            double t = intervals.getBoundary(k);
            if ( t < query.getMinT() ) {
                continue;
            }
            if ( t > query.getMaxT() ) {
                break;
            }
            if ( !Double.isFinite(t) ) {
                return RayFirstHitStatus.Indeterminate;
            }
            int index = intervals.getBoundaryOwner(k);
            if ( boundaryRef != null ) {
                boundaryRef.assign(new RayBoundary(t, ownerRef, false, index));
            }
            if ( resultRef != null ) {
                resultRef.setHitDistance(t);
                if ( resultRef.shouldStoreRay() ) {
                    resultRef.setRay(ray.withT(t));
                }
                fillDetail(index, ray, t, false, resultRef);
            }
            return RayFirstHitStatus.Hit;
        }
        return RayFirstHitStatus.Miss;
    }

    /// BORROW: `ownerRef`, `hitRef`: valid during the call.
    default RayFirstHitStatus queryPickSurfaceDetail(Geometry ownerRef, Ray ray, RayBoundary boundary, RayHit hitRef)
    {
        if ( hitRef != null ) {
            hitRef.clear();
        }
        if ( hitRef == null || boundary.getGeometry() != ownerRef || boundary.getSurfaceIndex() < 0 ||
             boundary.getSurfaceIndex() >= getPickVolumeCount() || !Double.isFinite(boundary.getT()) ) {
            return RayFirstHitStatus.InvalidInput;
        }
        if ( boundary.getInstanceCount() != 0 ) {
            return RayFirstHitStatus.Unsupported;
        }
        hitRef.setHitDistance(boundary.getT());
        if ( hitRef.shouldStoreRay() ) {
            hitRef.setRay(ray.withT(boundary.getT()));
        }
        fillDetail((int)boundary.getSurfaceIndex(), ray, boundary.getT(), boundary.isNormalReversed(), hitRef);
        return RayFirstHitStatus.Hit;
    }

    /// BORROW: `ownerRef`: kept in attribute `geometryRef` (see its owner).
    default RayCrossingSupport emitPickCrossings(Geometry ownerRef, Ray ray, RayCrossingQuery query, RayCrossingSink sink)
    {
        RayFirstHitStatus status = _RayPickIntervals.validate(ray, query);
        if ( status == RayFirstHitStatus.Unsupported ) {
            return RayCrossingSupport.Unsupported;
        }
        if ( status != RayFirstHitStatus.Hit || !isPickable() ) {
            return RayCrossingSupport.InvalidInput;
        }
        _RayPickIntervals intervals = new _RayPickIntervals();
        collect(ray, getPickVolumeCount(), this, intervals);
        for ( int k = 0; k < intervals.getBoundaryCount(); k++ ) {
            if ( !Double.isFinite(intervals.getBoundary(k)) ) {
                return RayCrossingSupport.Indeterminate;
            }
        }
        for ( int k = 0; k < intervals.getBoundaryCount(); k++ ) {
            double t = intervals.getBoundary(k);
            if ( t >= query.getMinT() && t <= query.getMaxT() ) {
                RayCrossing event = new RayCrossing(t, ownerRef, RayCrossingKind.Unclassified);
                event.setSurfaceIndex(intervals.getBoundaryOwner(k));
                sink.crossing(event);
            }
        }
        return RayCrossingSupport.Supported;
    }

    /** Point and normal of the hit at `t` on volume `index`. */
    /// BORROW: `hitRef`: valid during the call.
    private void fillDetail(int index, Ray ray, double t, boolean normalReversed, RayHit hitRef)
    {
        if ( hitRef == null || !hitRef.needsAnySurfaceData() ) {
            return;
        }
        hitRef.beginDetailEvaluation();
        Vector3Dd p = ray.getOrigin().add(ray.getDirection().multiply(t));
        if ( hitRef.needsPoint() ) {
            hitRef.setPoint(p);
            hitRef.markDetailAvailable(RayHit.DETAIL_POINT);
        }
        Vector3Dd normal = pickNormal(index, p);
        if ( hitRef.needsNormal() && normal.length() > 0 ) {
            normal = normal.normalized();
            hitRef.setNormal(normalReversed ? normal.multiply(-1) : normal);
            hitRef.markDetailAvailable(RayHit.DETAIL_NORMAL);
        }
    }

    /**
    The union of the volumes along the line of the ray
    */
    private static void collect(Ray ray, int count, _RayPickVolumes volumes,
        _RayPickIntervals intervals)
    {
        double[] start = {0};
        double[] end = {0};
        for ( int i = 0; i < count; i++ ) {
            if ( volumes.pickInterval(i, ray, start, end) ) {
                intervals.add(i, start[0], end[0]);
            }
        }
        intervals.merge();
    }
}
