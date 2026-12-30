import { Math as JavaMath } from "../../../../../java/lang/Math.js";
import { ArrayList } from "../../../../../java/util/ArrayList.js";
import { Calligraphic3DBuffer } from "../../../media/calligraphic/Calligraphic3DBuffer.js";
import type { ColorRgb } from "../../../common/color/ColorRgb.js";
import { Curve } from "./Curve.js";
import { Double } from "../../../../../java/lang/Double.js";
import type { Geometry } from "../Geometry.js";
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
A set of polylines over shared points, as the VRML 97 `IndexedLineSet`
(6.24). Each polyline is a list of point indexes; it is closed when its
last index is its first one. Colors are given per point or per polyline,
or not at all.

A line has no thickness: for ray queries each segment is the capsule of
radius `pickRadius` around it (a polyline of one point is a sphere). A ray
hits the boundary of the union of the capsules, with the normal of the
capsule it hits; the surface index of a hit is the index of its segment,
counting the segments of the polylines in order. The bounds include the
capsules.

The boundary representation is a wire: each polyline is a shell of its own,
its points joined by edges (`mvfs` and `smev`); a closed polyline also
closes its loop (`smef`). The set is immutable.
*/
export class PolylineSet extends Curve implements _RayPickVolumes {
    private points: ArrayList<Vector3Dd>;

    private polylines: ArrayList<ArrayList<number>>;

    private colors: ArrayList<ColorRgb>;

    private colorPerVertex: boolean;

    private pickRadius: number;

    private valid: boolean;

    private segmentStarts: ArrayList<number> = new ArrayList<number>();

    private segmentEnds: ArrayList<number> = new ArrayList<number>();

    private minimum: Vector3Dd = new Vector3Dd();

    private maximum: Vector3Dd = new Vector3Dd();

    private static isValid(
        points: ArrayList<Vector3Dd>,
        polylines: ArrayList<ArrayList<number>>,
        colors: ArrayList<ColorRgb>,
        colorPerVertex: boolean,
        pickRadius: number,
    ): boolean {
        if (!(pickRadius > 0) || !Double.isFinite(pickRadius) || polylines.size() === 0) {
            return false;
        }
        let expectedColors: number = colorPerVertex ? points.size() : polylines.size();
        if (colors.size() !== 0 && colors.size() !== expectedColors) {
            return false;
        }
        for (let p: number = 0; p < polylines.size(); p++) {
            let line: ArrayList<number> = polylines.get(p);
            if (line.size() === 0) {
                return false;
            }
            for (let j: number = 0; j < line.size(); j++) {
                if (line.get(j) < 0 || line.get(j) >= points.size()) {
                    return false;
                }
            }
        }
        for (let i: number = 0; i < points.size(); i++) {
            let v: Vector3Dd = points.get(i);
            if (!Double.isFinite(v.x()) || !Double.isFinite(v.y()) || !Double.isFinite(v.z())) {
                return false;
            }
        }
        return true;
    }

    public getPickVolumeCount(): number {
        return Math.trunc(this.segmentStarts.size());
    }

    /// BORROW: `startRef`, `endRef`: valid during the call
    public pickInterval(index: number, ray: Ray, startRef: Float64Array, endRef: Float64Array): boolean {
        return _RayPickIntervals.capsule(
            ray,
            this.points.get(this.segmentStarts.get(index)),
            this.points.get(this.segmentEnds.get(index)),
            this.pickRadius,
            startRef,
            endRef,
        );
    }

    public pickNormal(index: number, p: Vector3Dd): Vector3Dd {
        // From the nearest point of the segment
        let a: Vector3Dd = this.points.get(this.segmentStarts.get(index));
        let b: Vector3Dd = this.points.get(this.segmentEnds.get(index));
        let axis: Vector3Dd = b.subtract(a);
        let lengthSquared: number = axis.dotProduct(axis);
        let s: number = lengthSquared > 0 ? p.subtract(a).dotProduct(axis) / lengthSquared : 0;
        s = s < 0 ? 0 : s > 1 ? 1 : s;
        return p.subtract(a.add(axis.multiply(s)));
    }

    public isPickable(): boolean {
        return this.valid;
    }

    /**
    @param colors one per point when `colorPerVertex`, else one per
    polyline; empty for none
    @param pickRadius thickness of the lines for ray queries, positive
    */
    public constructor(
        points: ArrayList<Vector3Dd>,
        polylines: ArrayList<ArrayList<number>>,
        colors: ArrayList<ColorRgb>,
        colorPerVertex: boolean,
        pickRadius: number,
    ) {
        super();
        this.points = new ArrayList<Vector3Dd>(points);
        this.polylines = new ArrayList<ArrayList<number>>();
        for (let i: number = 0; i < polylines.size(); i++) {
            this.polylines.add(new ArrayList<number>(polylines.get(i)));
        }
        this.colors = new ArrayList<ColorRgb>(colors);
        this.colorPerVertex = colorPerVertex;
        this.pickRadius = pickRadius;
        this.valid = PolylineSet.isValid(points, polylines, colors, colorPerVertex, pickRadius);
        if (!this.valid) {
            return;
        }
        for (let p: number = 0; p < polylines.size(); p++) {
            let line: ArrayList<number> = polylines.get(p);
            if (line.size() === 1) {
                // A single point: a segment of no length, picked as a sphere
                this.segmentStarts.add(line.get(0));
                this.segmentEnds.add(line.get(0));
            }
            for (let j: number = 0; j + 1 < line.size(); j++) {
                this.segmentStarts.add(line.get(j));
                this.segmentEnds.add(line.get(j + 1));
            }
            for (let j: number = 0; j < line.size(); j++) {
                let v: Vector3Dd = points.get(line.get(j));
                let low: Vector3Dd = new Vector3Dd(v.x() - pickRadius, v.y() - pickRadius, v.z() - pickRadius);
                let high: Vector3Dd = new Vector3Dd(v.x() + pickRadius, v.y() + pickRadius, v.z() + pickRadius);
                let first: boolean = p === 0 && j === 0;
                this.minimum = first
                    ? low
                    : new Vector3Dd(
                          JavaMath.min(this.minimum.x(), low.x()),
                          JavaMath.min(this.minimum.y(), low.y()),
                          JavaMath.min(this.minimum.z(), low.z()),
                      );
                this.maximum = first
                    ? high
                    : new Vector3Dd(
                          JavaMath.max(this.maximum.x(), high.x()),
                          JavaMath.max(this.maximum.y(), high.y()),
                          JavaMath.max(this.maximum.z(), high.z()),
                      );
            }
        }
    }

    public getPoints(): ArrayList<Vector3Dd> {
        return this.points;
    }

    public getPolylines(): ArrayList<ArrayList<number>> {
        return this.polylines;
    }

    public getColors(): ArrayList<ColorRgb> {
        return this.colors;
    }

    public isColorPerVertex(): boolean {
        return this.colorPerVertex;
    }

    public getPickRadius(): number {
        return this.pickRadius;
    }

    public getSegmentCount(): number {
        return Math.trunc(this.segmentStarts.size());
    }

    /**
    @return false when an index is out of range, a polyline is empty, the
    colors do not match or the pick radius is not positive; then the set
    has no segments and its bounds are indeterminate
    */
    public isValid(): boolean {
        return this.valid;
    }

    public override doIntersectionFirstHit(r: Ray): Ray | null;
    /// BORROW: `outHitRef`: valid during the call
    public override doIntersectionFirstHit(inRay: Ray, outHitRef: RayHit): boolean;
    /// BORROW: `outHitRef`: valid during the call
    public override doIntersectionFirstHit(inRay: Ray, outHitRef: RayHit | null): boolean;
    public override doIntersectionFirstHit(inRay: Ray, outHitRef?: RayHit | null): Ray | null | boolean {
        if (outHitRef === undefined) {
            return super.doIntersectionFirstHit(inRay);
        }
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
        return new PolylineSet(this.points, this.polylines, this.colors, this.colorPerVertex, this.pickRadius);
    }

    /// OWN (return): new object; the caller owns it
    public override exportToCalligraphic3DBuffer(): Calligraphic3DBuffer {
        /// OWN: returned to the caller
        let lines: Calligraphic3DBuffer = new Calligraphic3DBuffer();
        for (let i: number = 0; i < this.getSegmentCount(); i++) {
            if (this.segmentStarts.get(i) !== this.segmentEnds.get(i)) {
                lines.add3DLine(this.points.get(this.segmentStarts.get(i)), this.points.get(this.segmentEnds.get(i)));
            }
        }
        return lines;
    }

    /**
    @return the wire boundary representation (see the class), owned by the
    caller, or nullptr when the set is not valid
    */
    /// OWN (return): new solid, null when it can not be built; the caller owns it
    public exportToPolyhedralBoundedSolid(): PolyhedralBoundedSolid | null {
        if (!this.valid) {
            return null;
        }
        /// OWN: returned to the caller
        let solid: PolyhedralBoundedSolid = new PolyhedralBoundedSolid();
        let vertexId: number = 0;
        let faceId: number = 0;
        for (let p: number = 0; p < this.polylines.size(); p++) {
            let line: ArrayList<number> = this.polylines.get(p);
            // Closed: 3 or more points and back to the first one
            let closed: boolean = line.size() >= 4 && line.get(0) === line.get(line.size() - 1);
            let corners: number = closed ? line.size() - 1 : line.size();
            let face: number = ++faceId;
            let first: number = ++vertexId;
            PolyhedralBoundedSolidEulerOperators.mvfs(solid, this.points.get(line.get(0)), first, face);
            for (let j: number = 1; j < corners; j++) {
                vertexId++;
                PolyhedralBoundedSolidEulerOperators.smev(
                    solid,
                    face,
                    vertexId - 1,
                    vertexId,
                    this.points.get(line.get(j)),
                );
            }
            if (closed) {
                PolyhedralBoundedSolidEulerOperators.smef(solid, face, vertexId, first, ++faceId);
            }
        }
        return solid;
    }
}
