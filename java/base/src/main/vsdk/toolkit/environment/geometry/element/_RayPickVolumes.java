package vsdk.toolkit.environment.geometry.element;

import java.util.ArrayList;
import vsdk.toolkit.common.linealAlgebra.Vector3Dd;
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
    boolean pickInterval(int index, Ray ray, double[] start, double[] end);

    /** Outward normal of volume `index` at point `p` of its border. */
    Vector3Dd pickNormal(int index, Vector3Dd p);

    /** @return true when the geometry can be queried */
    boolean isPickable();

    default RayFirstHitStatus queryPickFirstHit(Geometry owner, Ray ray, RayCrossingQuery query, RayHit result, RayBoundary boundary)
    {
        if ( result != null ) {
            result.clear();
        }
        if ( boundary != null ) {
            boundary.assign(new RayBoundary());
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
            if ( boundary != null ) {
                boundary.assign(new RayBoundary(t, owner, false, index));
            }
            if ( result != null ) {
                result.setHitDistance(t);
                if ( result.shouldStoreRay() ) {
                    result.setRay(ray.withT(t));
                }
                fillDetail(index, ray, t, false, result);
            }
            return RayFirstHitStatus.Hit;
        }
        return RayFirstHitStatus.Miss;
    }

    default RayFirstHitStatus queryPickSurfaceDetail(Geometry owner, Ray ray, RayBoundary boundary, RayHit hit)
    {
        if ( hit != null ) {
            hit.clear();
        }
        if ( hit == null || boundary.getGeometry() != owner || boundary.getSurfaceIndex() < 0 ||
             boundary.getSurfaceIndex() >= getPickVolumeCount() || !Double.isFinite(boundary.getT()) ) {
            return RayFirstHitStatus.InvalidInput;
        }
        if ( boundary.getInstanceCount() != 0 ) {
            return RayFirstHitStatus.Unsupported;
        }
        hit.setHitDistance(boundary.getT());
        if ( hit.shouldStoreRay() ) {
            hit.setRay(ray.withT(boundary.getT()));
        }
        fillDetail((int)boundary.getSurfaceIndex(), ray, boundary.getT(), boundary.isNormalReversed(), hit);
        return RayFirstHitStatus.Hit;
    }

    default RayCrossingSupport emitPickCrossings(Geometry owner, Ray ray, RayCrossingQuery query, RayCrossingSink sink)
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
                RayCrossing event = new RayCrossing(t, owner, RayCrossingKind.Unclassified);
                event.setSurfaceIndex(intervals.getBoundaryOwner(k));
                sink.crossing(event);
            }
        }
        return RayCrossingSupport.Supported;
    }

    /** Point and normal of the hit at `t` on volume `index`. */
    private void fillDetail(int index, Ray ray, double t, boolean normalReversed, RayHit hit)
    {
        if ( hit == null || !hit.needsAnySurfaceData() ) {
            return;
        }
        hit.beginDetailEvaluation();
        Vector3Dd p = ray.getOrigin().add(ray.getDirection().multiply(t));
        if ( hit.needsPoint() ) {
            hit.setPoint(p);
            hit.markDetailAvailable(RayHit.DETAIL_POINT);
        }
        Vector3Dd normal = pickNormal(index, p);
        if ( hit.needsNormal() && normal.length() > 0 ) {
            normal = normal.normalized();
            hit.setNormal(normalReversed ? normal.multiply(-1) : normal);
            hit.markDetailAvailable(RayHit.DETAIL_NORMAL);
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
