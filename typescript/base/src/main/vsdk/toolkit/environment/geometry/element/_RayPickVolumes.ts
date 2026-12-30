import { Double } from "../../../../../java/lang/Double.js";
import type { Geometry } from "../Geometry.js";
import type { Ray } from "./Ray.js";
import { RayBoundary } from "./RayBoundary.js";
import { RayCrossing } from "./RayCrossing.js";
import { RayCrossingKind } from "./RayCrossingKind.js";
import type { RayCrossingQuery } from "./RayCrossingQuery.js";
import type { RayCrossingSink } from "./RayCrossingSink.js";
import { RayCrossingSupport } from "./RayCrossingSupport.js";
import { RayFirstHitStatus } from "./RayFirstHitStatus.js";
import { RayHit } from "./RayHit.js";
import type { Vector3Dd } from "../../../mathCore/linealAlgebra/Vector3Dd.js";
import { _RayPickIntervals } from "./_RayPickIntervals.js";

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
export interface _RayPickVolumes {
    getPickVolumeCount(): number;

    /**
    Interval of the line of the ray inside volume `index`.
    @return false when the line misses it
    */
    /// BORROW: `startRef`, `endRef`: valid during the call
    pickInterval(index: number, ray: Ray, startRef: Float64Array, endRef: Float64Array): boolean;

    /** Outward normal of volume `index` at point `p` of its border. */
    pickNormal(index: number, p: Vector3Dd): Vector3Dd;

    /** @return true when the geometry can be queried */
    isPickable(): boolean;
}

/**
The default methods of the Java interface `_RayPickVolumes`, which a TypeScript
interface cannot hold: each takes the geometry as `selfRef`.
*/
export class _RayPickVolumesDefaults {
    /// BORROW: `ownerRef`: kept in attribute `geometryRef`
    /// BORROW: `resultRef`, `boundaryRef`, `selfRef`: valid during the call
    public static queryPickFirstHit(
        selfRef: _RayPickVolumes,
        ownerRef: Geometry,
        ray: Ray,
        query: RayCrossingQuery,
        resultRef: RayHit,
        boundaryRef: RayBoundary,
    ): RayFirstHitStatus {
        if (resultRef !== null) {
            resultRef.clear();
        }
        if (boundaryRef !== null) {
            boundaryRef.assign(new RayBoundary());
        }
        let status: RayFirstHitStatus = _RayPickIntervals.validate(ray, query);
        if (status !== RayFirstHitStatus.Hit) {
            return status;
        }
        if (!selfRef.isPickable()) {
            return RayFirstHitStatus.InvalidInput;
        }
        let intervals: _RayPickIntervals = new _RayPickIntervals();
        _RayPickVolumesDefaults.collect(ray, selfRef.getPickVolumeCount(), selfRef, intervals);
        for (let k: number = 0; k < intervals.getBoundaryCount(); k++) {
            let t: number = intervals.getBoundary(k);
            if (t < query.getMinT()) {
                continue;
            }
            if (t > query.getMaxT()) {
                break;
            }
            if (!Double.isFinite(t)) {
                return RayFirstHitStatus.Indeterminate;
            }
            let index: number = intervals.getBoundaryOwner(k);
            if (boundaryRef !== null) {
                boundaryRef.assign(new RayBoundary(t, ownerRef, false, index));
            }
            if (resultRef !== null) {
                resultRef.setHitDistance(t);
                if (resultRef.shouldStoreRay()) {
                    resultRef.setRay(ray.withT(t));
                }
                _RayPickVolumesDefaults.fillDetail(selfRef, index, ray, t, false, resultRef);
            }
            return RayFirstHitStatus.Hit;
        }
        return RayFirstHitStatus.Miss;
    }

    /// BORROW: `ownerRef`, `hitRef`, `selfRef`: valid during the call
    public static queryPickSurfaceDetail(
        selfRef: _RayPickVolumes,
        ownerRef: Geometry,
        ray: Ray,
        boundary: RayBoundary,
        hitRef: RayHit,
    ): RayFirstHitStatus {
        if (hitRef !== null) {
            hitRef.clear();
        }
        if (
            hitRef === null ||
            boundary.getGeometry() !== ownerRef ||
            boundary.getSurfaceIndex() < 0 ||
            boundary.getSurfaceIndex() >= selfRef.getPickVolumeCount() ||
            !Double.isFinite(boundary.getT())
        ) {
            return RayFirstHitStatus.InvalidInput;
        }
        if (boundary.getInstanceCount() !== 0) {
            return RayFirstHitStatus.Unsupported;
        }
        hitRef.setHitDistance(boundary.getT());
        if (hitRef.shouldStoreRay()) {
            hitRef.setRay(ray.withT(boundary.getT()));
        }
        _RayPickVolumesDefaults.fillDetail(
            selfRef,
            Math.trunc(boundary.getSurfaceIndex()),
            ray,
            boundary.getT(),
            boundary.isNormalReversed(),
            hitRef,
        );
        return RayFirstHitStatus.Hit;
    }

    /// BORROW: `ownerRef`: kept in attribute `geometryRef`
    /// BORROW: `selfRef`: valid during the call
    public static emitPickCrossings(
        selfRef: _RayPickVolumes,
        ownerRef: Geometry,
        ray: Ray,
        query: RayCrossingQuery,
        sink: RayCrossingSink,
    ): RayCrossingSupport {
        let status: RayFirstHitStatus = _RayPickIntervals.validate(ray, query);
        if (status === RayFirstHitStatus.Unsupported) {
            return RayCrossingSupport.Unsupported;
        }
        if (status !== RayFirstHitStatus.Hit || !selfRef.isPickable()) {
            return RayCrossingSupport.InvalidInput;
        }
        let intervals: _RayPickIntervals = new _RayPickIntervals();
        _RayPickVolumesDefaults.collect(ray, selfRef.getPickVolumeCount(), selfRef, intervals);
        for (let k: number = 0; k < intervals.getBoundaryCount(); k++) {
            if (!Double.isFinite(intervals.getBoundary(k))) {
                return RayCrossingSupport.Indeterminate;
            }
        }
        for (let k: number = 0; k < intervals.getBoundaryCount(); k++) {
            let t: number = intervals.getBoundary(k);
            if (t >= query.getMinT() && t <= query.getMaxT()) {
                let event: RayCrossing = new RayCrossing(t, ownerRef, RayCrossingKind.Unclassified);
                event.setSurfaceIndex(intervals.getBoundaryOwner(k));
                sink.crossing(event);
            }
        }
        return RayCrossingSupport.Supported;
    }

    /** Point and normal of the hit at `t` on volume `index`. */
    /// BORROW: `hitRef`, `selfRef`: valid during the call
    private static fillDetail(
        selfRef: _RayPickVolumes,
        index: number,
        ray: Ray,
        t: number,
        normalReversed: boolean,
        hitRef: RayHit,
    ): void {
        if (hitRef === null || !hitRef.needsAnySurfaceData()) {
            return;
        }
        hitRef.beginDetailEvaluation();
        let p: Vector3Dd = ray.getOrigin().add(ray.getDirection().multiply(t));
        if (hitRef.needsPoint()) {
            hitRef.setPoint(p);
            hitRef.markDetailAvailable(RayHit.DETAIL_POINT);
        }
        let normal: Vector3Dd = selfRef.pickNormal(index, p);
        if (hitRef.needsNormal() && normal.length() > 0) {
            normal = normal.normalized();
            hitRef.setNormal(normalReversed ? normal.multiply(-1) : normal);
            hitRef.markDetailAvailable(RayHit.DETAIL_NORMAL);
        }
    }

    /**
    The union of the volumes along the line of the ray
    */
    private static collect(ray: Ray, count: number, volumes: _RayPickVolumes, intervals: _RayPickIntervals): void {
        let start: Float64Array = new Float64Array([0]);
        let end: Float64Array = new Float64Array([0]);
        for (let i: number = 0; i < count; i++) {
            if (volumes.pickInterval(i, ray, start, end)) {
                intervals.add(i, start[0]!, end[0]!);
            }
        }
        intervals.merge();
    }
}
