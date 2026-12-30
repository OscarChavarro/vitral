import { Math as JavaMath } from "../../../../../java/lang/Math.js";
import { ArrayList } from "../../../../../java/util/ArrayList.js";
import { Double } from "../../../../../java/lang/Double.js";
import type { Ray } from "./Ray.js";
import type { RayCrossingQuery } from "./RayCrossingQuery.js";
import { RayFirstHitStatus } from "./RayFirstHitStatus.js";
import type { Vector3Dd } from "../../../mathCore/linealAlgebra/Vector3Dd.js";

/**
Where the line of a ray is inside a union of convex pick volumes (the
spheres around points, the capsules around segments) that give curves and
points a thickness for ray queries. Each volume meets the line in one
interval of its parameter; the boundaries of their union are the points
where the line enters or leaves the union, each one owned by the volume
whose interval ends there.

Package-internal helper of the curve and point geometries.
*/
export class _RayPickIntervals {
    private starts: ArrayList<number>;

    private ends: ArrayList<number>;

    private owners: ArrayList<number>;

    private boundaries: ArrayList<number>;

    private boundaryOwners: ArrayList<number>;

    public constructor() {
        this.owners = new ArrayList<number>();
        this.starts = new ArrayList<number>();
        this.ends = new ArrayList<number>();
        this.boundaries = new ArrayList<number>();
        this.boundaryOwners = new ArrayList<number>();
    }

    /**
    Interval of the line of the ray inside the sphere.
    @return false when the line misses it
    */
    /// BORROW: `startRef`, `endRef`: valid during the call
    public static sphere(
        ray: Ray,
        center: Vector3Dd,
        radius: number,
        startRef: Float64Array,
        endRef: Float64Array,
    ): boolean {
        let d: Vector3Dd = ray.getDirection();
        let w: Vector3Dd = ray.getOrigin().subtract(center);
        let a: number = d.dotProduct(d);
        let b: number = d.dotProduct(w);
        let c: number = w.dotProduct(w) - radius * radius;
        let discriminant: number = b * b - a * c;
        if (!(discriminant >= 0) || !(a > 0)) {
            return false;
        }
        let root: number = JavaMath.sqrt(discriminant);
        // No cancellation in either root
        let q: number = b > 0 ? -b - root : root - b;
        let t0: number = q / a;
        let t1: number = q !== 0 ? c / q : t0;
        startRef[0] = t0 < t1 ? t0 : t1;
        endRef[0] = t0 < t1 ? t1 : t0;
        return true;
    }

    /**
    Interval of the line of the ray inside the capsule of the given radius
    around segment a-b (a cylinder and two half spheres; a sphere when the
    segment has no length).
    @return false when the line misses it
    */
    /// BORROW: `startRef`, `endRef`: valid during the call
    public static capsule(
        ray: Ray,
        a: Vector3Dd,
        b: Vector3Dd,
        radius: number,
        startRef: Float64Array,
        endRef: Float64Array,
    ): boolean {
        let infinity: number = Double.POSITIVE_INFINITY;
        let found: boolean = false;
        let s: Float64Array = new Float64Array([0]);
        let e: Float64Array = new Float64Array([0]);
        // The capsule is convex: its interval is the hull of the intervals of
        // its two spheres and its cylinder, which overlap
        for (let k: number = 0; k < 2; k++) {
            if (_RayPickIntervals.sphere(ray, k === 0 ? a : b, radius, s, e)) {
                startRef[0] = found && startRef[0]! < s[0]! ? startRef[0]! : s[0]!;
                endRef[0] = found && endRef[0]! > e[0]! ? endRef[0]! : e[0]!;
                found = true;
            }
        }
        let axis: Vector3Dd = b.subtract(a);
        let length: number = axis.length();
        if (!(length > 0)) {
            return found;
        }
        let u: Vector3Dd = axis.multiply(1.0 / length);
        let d: Vector3Dd = ray.getDirection();
        let w: Vector3Dd = ray.getOrigin().subtract(a);
        let du: number = d.dotProduct(u);
        let wu: number = w.dotProduct(u);

        // Slab 0 <= (P - a) . u <= length
        let low: number = -infinity;
        let high: number = infinity;
        if (du === 0) {
            if (wu < 0 || wu > length) {
                return found;
            }
        } else {
            let t0: number = -wu / du;
            let t1: number = (length - wu) / du;
            low = t0 < t1 ? t0 : t1;
            high = t0 < t1 ? t1 : t0;
        }

        // Infinite cylinder: the parts of d and w across the axis
        let dp: Vector3Dd = d.subtract(u.multiply(du));
        let wp: Vector3Dd = w.subtract(u.multiply(wu));
        let qa: number = dp.dotProduct(dp);
        let qb: number = dp.dotProduct(wp);
        let qc: number = wp.dotProduct(wp) - radius * radius;
        if (qa === 0) {
            if (qc > 0) {
                return found;
            }
        } else {
            let discriminant: number = qb * qb - qa * qc;
            if (!(discriminant >= 0)) {
                return found;
            }
            let root: number = JavaMath.sqrt(discriminant);
            let q: number = qb > 0 ? -qb - root : root - qb;
            let t0: number = q / qa;
            let t1: number = q !== 0 ? qc / q : t0;
            low = JavaMath.max(low, t0 < t1 ? t0 : t1);
            high = JavaMath.min(high, t0 < t1 ? t1 : t0);
        }
        if (low <= high) {
            startRef[0] = found && startRef[0]! < low ? startRef[0]! : low;
            endRef[0] = found && endRef[0]! > high ? endRef[0]! : high;
            found = true;
        }
        return found;
    }

    /**
    @return `Hit` when the query can be answered, else why not
    */
    public static validate(ray: Ray, query: RayCrossingQuery): RayFirstHitStatus {
        let p: Vector3Dd = ray.getOrigin();
        let d: Vector3Dd = ray.getDirection();
        if (
            Double.isNaN(query.getMinT()) ||
            Double.isNaN(query.getMaxT()) ||
            query.getMinT() > query.getMaxT() ||
            !Double.isFinite(query.getMinimumChordSquared()) ||
            query.getMinimumChordSquared() < 0 ||
            Double.isNaN(query.getMinimumExteriorApproach()) ||
            !Double.isFinite(p.x()) ||
            !Double.isFinite(p.y()) ||
            !Double.isFinite(p.z()) ||
            !Double.isFinite(d.x()) ||
            !Double.isFinite(d.y()) ||
            !Double.isFinite(d.z()) ||
            (d.x() === 0 && d.y() === 0 && d.z() === 0)
        ) {
            return RayFirstHitStatus.InvalidInput;
        }
        if (query.getMinimumChordSquared() !== 0 || query.getMinimumExteriorApproach() !== Double.NEGATIVE_INFINITY) {
            return RayFirstHitStatus.Unsupported;
        }
        return RayFirstHitStatus.Hit;
    }

    /** Adds the interval of volume `owner`. */
    public add(owner: number, start: number, end: number): void {
        // Sorted by start
        let at: number = this.starts.size();
        while (at > 0 && this.starts.get(at - 1) > start) {
            at--;
        }
        this.starts.add(at, start);
        this.ends.add(at, end);
        this.owners.add(at, owner);
    }

    /** Computes the boundaries of the union of the intervals added. */
    public merge(): void {
        this.boundaries.clear();
        this.boundaryOwners.clear();
        let i: number = 0;
        while (i < this.starts.size()) {
            let end: number = this.ends.get(i);
            let endOwner: number = this.owners.get(i);
            this.boundaries.add(this.starts.get(i));
            this.boundaryOwners.add(this.owners.get(i));
            let j: number = i + 1;
            while (j < this.starts.size() && this.starts.get(j) <= end) {
                if (this.ends.get(j) > end) {
                    end = this.ends.get(j);
                    endOwner = this.owners.get(j);
                }
                j++;
            }
            this.boundaries.add(end);
            this.boundaryOwners.add(endOwner);
            i = j;
        }
    }

    public getBoundaryCount(): number {
        return Math.trunc(this.boundaries.size());
    }

    public getBoundary(index: number): number {
        return this.boundaries.get(index);
    }

    public getBoundaryOwner(index: number): number {
        return this.boundaryOwners.get(index);
    }
}
