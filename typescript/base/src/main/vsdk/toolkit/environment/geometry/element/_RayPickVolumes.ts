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
import type { Vector3Dd } from "../../../common/linealAlgebra/Vector3Dd.js";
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
    pickInterval(index: number, ray: Ray, start: Float64Array, end: Float64Array): boolean;

    /** Outward normal of volume `index` at point `p` of its border. */
    pickNormal(index: number, p: Vector3Dd): Vector3Dd;

    /** @return true when the geometry can be queried */
    isPickable(): boolean;
}

/**
The default methods of the Java interface `_RayPickVolumes`, which a TypeScript
interface cannot hold: each takes the geometry as `self`.
*/
export class _RayPickVolumesDefaults {
    public static queryPickFirstHit(
        self: _RayPickVolumes,
        owner: Geometry,
        ray: Ray,
        query: RayCrossingQuery,
        result: RayHit,
        boundary: RayBoundary,
    ): RayFirstHitStatus {
        if (result !== null) {
            result.clear();
        }
        if (boundary !== null) {
            boundary.assign(new RayBoundary());
        }
        let status: RayFirstHitStatus = _RayPickIntervals.validate(ray, query);
        if (status !== RayFirstHitStatus.Hit) {
            return status;
        }
        if (!self.isPickable()) {
            return RayFirstHitStatus.InvalidInput;
        }
        let intervals: _RayPickIntervals = new _RayPickIntervals();
        _RayPickVolumesDefaults.collect(ray, self.getPickVolumeCount(), self, intervals);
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
            if (boundary !== null) {
                boundary.assign(new RayBoundary(t, owner, false, index));
            }
            if (result !== null) {
                result.setHitDistance(t);
                if (result.shouldStoreRay()) {
                    result.setRay(ray.withT(t));
                }
                _RayPickVolumesDefaults.fillDetail(self, index, ray, t, false, result);
            }
            return RayFirstHitStatus.Hit;
        }
        return RayFirstHitStatus.Miss;
    }

    public static queryPickSurfaceDetail(
        self: _RayPickVolumes,
        owner: Geometry,
        ray: Ray,
        boundary: RayBoundary,
        hit: RayHit,
    ): RayFirstHitStatus {
        if (hit !== null) {
            hit.clear();
        }
        if (
            hit === null ||
            boundary.getGeometry() !== owner ||
            boundary.getSurfaceIndex() < 0 ||
            boundary.getSurfaceIndex() >= self.getPickVolumeCount() ||
            !Double.isFinite(boundary.getT())
        ) {
            return RayFirstHitStatus.InvalidInput;
        }
        if (boundary.getInstanceCount() !== 0) {
            return RayFirstHitStatus.Unsupported;
        }
        hit.setHitDistance(boundary.getT());
        if (hit.shouldStoreRay()) {
            hit.setRay(ray.withT(boundary.getT()));
        }
        _RayPickVolumesDefaults.fillDetail(
            self,
            Math.trunc(boundary.getSurfaceIndex()),
            ray,
            boundary.getT(),
            boundary.isNormalReversed(),
            hit,
        );
        return RayFirstHitStatus.Hit;
    }

    public static emitPickCrossings(
        self: _RayPickVolumes,
        owner: Geometry,
        ray: Ray,
        query: RayCrossingQuery,
        sink: RayCrossingSink,
    ): RayCrossingSupport {
        let status: RayFirstHitStatus = _RayPickIntervals.validate(ray, query);
        if (status === RayFirstHitStatus.Unsupported) {
            return RayCrossingSupport.Unsupported;
        }
        if (status !== RayFirstHitStatus.Hit || !self.isPickable()) {
            return RayCrossingSupport.InvalidInput;
        }
        let intervals: _RayPickIntervals = new _RayPickIntervals();
        _RayPickVolumesDefaults.collect(ray, self.getPickVolumeCount(), self, intervals);
        for (let k: number = 0; k < intervals.getBoundaryCount(); k++) {
            if (!Double.isFinite(intervals.getBoundary(k))) {
                return RayCrossingSupport.Indeterminate;
            }
        }
        for (let k: number = 0; k < intervals.getBoundaryCount(); k++) {
            let t: number = intervals.getBoundary(k);
            if (t >= query.getMinT() && t <= query.getMaxT()) {
                let event: RayCrossing = new RayCrossing(t, owner, RayCrossingKind.Unclassified);
                event.setSurfaceIndex(intervals.getBoundaryOwner(k));
                sink.crossing(event);
            }
        }
        return RayCrossingSupport.Supported;
    }

    /** Point and normal of the hit at `t` on volume `index`. */
    private static fillDetail(
        self: _RayPickVolumes,
        index: number,
        ray: Ray,
        t: number,
        normalReversed: boolean,
        hit: RayHit,
    ): void {
        if (hit === null || !hit.needsAnySurfaceData()) {
            return;
        }
        hit.beginDetailEvaluation();
        let p: Vector3Dd = ray.getOrigin().add(ray.getDirection().multiply(t));
        if (hit.needsPoint()) {
            hit.setPoint(p);
            hit.markDetailAvailable(RayHit.DETAIL_POINT);
        }
        let normal: Vector3Dd = self.pickNormal(index, p);
        if (hit.needsNormal() && normal.length() > 0) {
            normal = normal.normalized();
            hit.setNormal(normalReversed ? normal.multiply(-1) : normal);
            hit.markDetailAvailable(RayHit.DETAIL_NORMAL);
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
