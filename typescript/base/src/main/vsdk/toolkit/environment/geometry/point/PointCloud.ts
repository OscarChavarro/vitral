import { Math as JavaMath } from "../../../../../java/lang/Math.js";
import { ArrayList } from "../../../../../java/util/ArrayList.js";
import type { ColorRgb } from "../../../common/color/ColorRgb.js";
import { Double } from "../../../../../java/lang/Double.js";
import { Geometry } from "../Geometry.js";
import type { GeometryBounds } from "../element/GeometryBounds.js";
import { PolyhedralBoundedSolid } from "../volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.js";
import { PolyhedralBoundedSolidEulerOperators } from "../volume/polyhedralBoundedSolid/PolyhedralBoundedSolidEulerOperators.js";
import type { Ray } from "../element/Ray.js";
import type { RayBoundary } from "../element/RayBoundary.js";
import { RayCrossingQuery } from "../element/RayCrossingQuery.js";
import type { RayCrossingSink } from "../element/RayCrossingSink.js";
import type { RayCrossingSupport } from "../element/RayCrossingSupport.js";
import { RayFirstHitStatus } from "../element/RayFirstHitStatus.js";
import { RayHit } from "../element/RayHit.js";
import { VSDK } from "../../../common/VSDK.js";
import { Vector3Dd } from "../../../mathCore/linealAlgebra/Vector3Dd.js";
import { _RayPickIntervals } from "../element/_RayPickIntervals.js";
import { _RayPickVolumesDefaults, type _RayPickVolumes } from "../element/_RayPickVolumes.js";

/**
A set of points, with a color each or none, as the VRML 97 `PointSet`
(6.36).

A point has no size: for ray queries each one is the sphere of radius
`pickRadius` around it. A ray hits the boundary of the union of the
spheres, with the normal of the sphere it hits; the surface index of a hit
is the index of its point. The bounds include the spheres.

The boundary representation has one shell per point, each one a single
vertex (`mvfs`). The cloud is immutable.
*/
export class PointCloud extends Geometry implements _RayPickVolumes {
    private points: ArrayList<Vector3Dd>;

    private colors: ArrayList<ColorRgb>;

    private pickRadius: number;

    private valid: boolean;

    private minimum: Vector3Dd = new Vector3Dd();

    private maximum: Vector3Dd = new Vector3Dd();

    public getPickVolumeCount(): number {
        return Math.trunc(this.points.size());
    }

    /// BORROW: `startRef`, `endRef`: valid during the call
    public pickInterval(index: number, ray: Ray, startRef: Float64Array, endRef: Float64Array): boolean {
        return _RayPickIntervals.sphere(ray, this.points.get(index), this.pickRadius, startRef, endRef);
    }

    public pickNormal(index: number, p: Vector3Dd): Vector3Dd {
        return p.subtract(this.points.get(index));
    }

    public isPickable(): boolean {
        return this.valid;
    }

    /**
    @param colors one per point, or empty for none
    @param pickRadius size of the points for ray queries, positive
    */
    public constructor(points: ArrayList<Vector3Dd>, colors: ArrayList<ColorRgb>, pickRadius: number) {
        super();
        this.points = new ArrayList<Vector3Dd>(points);
        this.colors = new ArrayList<ColorRgb>(colors);
        this.pickRadius = pickRadius;
        this.valid =
            pickRadius > 0 &&
            Double.isFinite(pickRadius) &&
            points.size() > 0 &&
            (colors.size() === 0 || colors.size() === points.size());
        for (let i: number = 0; this.valid && i < points.size(); i++) {
            let v: Vector3Dd = points.get(i);
            this.valid = Double.isFinite(v.x()) && Double.isFinite(v.y()) && Double.isFinite(v.z());
        }
        for (let i: number = 0; this.valid && i < points.size(); i++) {
            let v: Vector3Dd = points.get(i);
            let low: Vector3Dd = new Vector3Dd(v.x() - pickRadius, v.y() - pickRadius, v.z() - pickRadius);
            let high: Vector3Dd = new Vector3Dd(v.x() + pickRadius, v.y() + pickRadius, v.z() + pickRadius);
            this.minimum =
                i === 0
                    ? low
                    : new Vector3Dd(
                          JavaMath.min(this.minimum.x(), low.x()),
                          JavaMath.min(this.minimum.y(), low.y()),
                          JavaMath.min(this.minimum.z(), low.z()),
                      );
            this.maximum =
                i === 0
                    ? high
                    : new Vector3Dd(
                          JavaMath.max(this.maximum.x(), high.x()),
                          JavaMath.max(this.maximum.y(), high.y()),
                          JavaMath.max(this.maximum.z(), high.z()),
                      );
        }
    }

    public getPoints(): ArrayList<Vector3Dd> {
        return this.points;
    }

    public getColors(): ArrayList<ColorRgb> {
        return this.colors;
    }

    public getPickRadius(): number {
        return this.pickRadius;
    }

    /**
    @return false when the cloud has no points, a point is not finite, the
    colors do not match or the pick radius is not positive; then its bounds
    are indeterminate and it has no hits
    */
    public isValid(): boolean {
        return this.valid;
    }

    /// BORROW: `outHitRef`: valid during the call
    public override doIntersectionFirstHit(inRay: Ray, outHitRef: RayHit): boolean {
        let local: RayHit = new RayHit();
        return (
            this.queryFirstHit(
                inRay,
                new RayCrossingQuery(VSDK.EPSILON, Double.POSITIVE_INFINITY),
                outHitRef !== null ? outHitRef : local,
            ) === RayFirstHitStatus.Hit
        );
    }

    /// BORROW: `outHitRef`: valid during the call
    public override doExtraInformation(inRay: Ray, inT: number, outHitRef: RayHit): void {
        if (outHitRef !== null) {
            this.queryFirstHit(inRay, new RayCrossingQuery(inT, inT), outHitRef);
        }
    }

    public override emitRayCrossings(ray: Ray, query: RayCrossingQuery, sink: RayCrossingSink): RayCrossingSupport {
        return _RayPickVolumesDefaults.emitPickCrossings(this, this, ray, query, sink);
    }

    /// BORROW: `resultRef`, `boundaryRef`: valid during the call
    public override queryFirstHit(
        ray: Ray,
        query: RayCrossingQuery,
        resultRef: RayHit | null,
        boundaryRef: RayBoundary | null = null,
    ): RayFirstHitStatus {
        return _RayPickVolumesDefaults.queryPickFirstHit(this, this, ray, query, resultRef!, boundaryRef!);
    }

    /// BORROW: `hitRef`: valid during the call
    public override querySurfaceDetail(ray: Ray, boundary: RayBoundary, hitRef: RayHit): RayFirstHitStatus {
        return _RayPickVolumesDefaults.queryPickSurfaceDetail(this, this, ray, boundary, hitRef);
    }

    public override getBounds(result: GeometryBounds): void {
        if (!this.valid || !result.setFinite(this.minimum, this.maximum)) {
            result.setIndeterminate();
        }
    }

    /// OWN (return): new object; the caller owns it
    public override getMinMax(): Float64Array {
        /// OWN: returned to the caller
        let m: Float64Array = new Float64Array(6);
        m[0] = this.minimum.x();
        m[1] = this.minimum.y();
        m[2] = this.minimum.z();
        m[3] = this.maximum.x();
        m[4] = this.maximum.y();
        m[5] = this.maximum.z();
        return m;
    }

    /// OWN (return): new object; the caller owns it
    public override copyGeometry(): Geometry {
        return new PointCloud(this.points, this.colors, this.pickRadius);
    }

    /**
    @return the boundary representation (see the class), owned by the
    caller, or nullptr when the cloud is not valid
    */
    /// OWN (return): new solid, null when it can not be built; the caller owns it
    public exportToPolyhedralBoundedSolid(): PolyhedralBoundedSolid | null {
        if (!this.valid) {
            return null;
        }
        /// OWN: returned to the caller
        let solid: PolyhedralBoundedSolid = new PolyhedralBoundedSolid();
        for (let i: number = 0; i < Math.trunc(this.points.size()); i++) {
            PolyhedralBoundedSolidEulerOperators.mvfs(solid, this.points.get(i), i + 1, i + 1);
        }
        return solid;
    }
}
