import { Math as JavaMath } from "../../../../../java/lang/Math.js";
import { ArrayList } from "../../../../../java/util/ArrayList.js";
import type { ColorRgb } from "../../../common/color/ColorRgb.js";
import { Double } from "../../../../../java/lang/Double.js";
import type { Geometry } from "../Geometry.js";
import type { GeometryBounds } from "../element/GeometryBounds.js";
import { IllegalArgumentException } from "../../../../../java/lang/IllegalArgumentException.js";
import { IllegalStateException } from "../../../../../java/lang/IllegalStateException.js";
import type { PolyhedralBoundedSolid } from "../volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.js";
import { PolyhedralBoundedSolidMeshConstructions } from "../volume/polyhedralBoundedSolid/PolyhedralBoundedSolidMeshConstructions.js";
import type { Ray } from "../element/Ray.js";
import { RayBoundary } from "../element/RayBoundary.js";
import { RayCrossing } from "../element/RayCrossing.js";
import { RayCrossingKind } from "../element/RayCrossingKind.js";
import { RayCrossingQuery } from "../element/RayCrossingQuery.js";
import type { RayCrossingSink } from "../element/RayCrossingSink.js";
import { RayCrossingSupport } from "../element/RayCrossingSupport.js";
import { RayFirstHitStatus } from "../element/RayFirstHitStatus.js";
import { RayHit } from "../element/RayHit.js";
import { Surface } from "./Surface.js";
import { VSDK } from "../../../common/VSDK.js";
import type { Vector2Dd } from "../../../mathCore/linealAlgebra/Vector2Dd.js";
import { Vector3Dd } from "../../../mathCore/linealAlgebra/Vector3Dd.js";

//= References:                                                             =
//= [MANT1988] Mantyla Martti. "An Introduction To Solid Modeling",         =
//=     Computer Science Press, 1988.                                       =
//= [HORM2006] Hormann Kai, Floater Michael S. "Mean value coordinates for  =
//=     arbitrary planar polygons", ACM Transactions on Graphics 25(4),     =
//=     2006.                                                               =

/**
A mesh of planar polygons with any number of sides, convex or not, as the
VRML 97 `IndexedFaceSet` gives them when its faces are not all triangles or
all quadrilaterals. The polygons are kept as they are: they are never split
into triangles.

Each face is a list of vertex indexes, counterclockwise seen from its front.
Optionally each vertex has a normal, a color and texture coordinates (an
empty list means none). The mesh also keeps three hints of its source:
- `convex`: every face is convex (queries do not depend on it);
- `solid`: only the front of the faces is meant to be seen (rays hit both
sides anyway);
- `creaseAngle`, in radians: where shading normals are smoothed when there
are no vertex normals. Not applied yet: without vertex normals the faces
are shaded flat.

A mesh is valid when every face has at least 3 vertices, every index refers
to a vertex, and every attribute list is empty or has one element per
vertex. An invalid mesh is not hit by rays and has indeterminate bounds.

It is a surface: it bounds no volume by itself, and takes part in CSG only
through its boundary representation (see `exportToPolyhedralBoundedSolid`).
The mesh is immutable.
*/
export class PolygonMesh extends Surface {
    private positions!: ArrayList<Vector3Dd>;

    private faces!: ArrayList<ArrayList<number>>;

    private normals!: ArrayList<Vector3Dd>;

    private colors!: ArrayList<ColorRgb>;

    private uvs!: ArrayList<Vector2Dd>;

    private convex!: boolean;

    private solid!: boolean;

    private creaseAngle!: number;

    private valid!: boolean;

    /**
    Unit normal of each face (Newell's), zero for a degenerate face
    */
    private faceNormals: ArrayList<Vector3Dd> = new ArrayList<Vector3Dd>();

    private minimum!: Vector3Dd;

    private maximum!: Vector3Dd;

    private computeDerivedData(): void {
        let n: number = this.positions.size();
        this.valid =
            (this.normals.size() === 0 || this.normals.size() === n) &&
            (this.colors.size() === 0 || this.colors.size() === n) &&
            (this.uvs.size() === 0 || this.uvs.size() === n);
        let first: boolean = true;
        for (let f: number = 0; f < this.faces.size(); f++) {
            let face: ArrayList<number> = this.faces.get(f);
            // Newell's normal, right for any planar polygon, convex or not
            let nx: number = 0;
            let ny: number = 0;
            let nz: number = 0;
            let faceValid: boolean = face.size() >= 3;
            for (let i: number = 0; faceValid && i < face.size(); i++) {
                let a: number = face.get(i);
                let b: number = face.get((i + 1) % face.size());
                if (a < 0 || a >= n || b < 0 || b >= n) {
                    faceValid = false;
                    break;
                }
                let p: Vector3Dd = this.positions.get(a);
                let q: Vector3Dd = this.positions.get(b);
                nx += (p.y() - q.y()) * (p.z() + q.z());
                ny += (p.z() - q.z()) * (p.x() + q.x());
                nz += (p.x() - q.x()) * (p.y() + q.y());
                if (first) {
                    this.minimum = p;
                    this.maximum = p;
                    first = false;
                }
                this.minimum = new Vector3Dd(
                    JavaMath.min(this.minimum.x(), p.x()),
                    JavaMath.min(this.minimum.y(), p.y()),
                    JavaMath.min(this.minimum.z(), p.z()),
                );
                this.maximum = new Vector3Dd(
                    JavaMath.max(this.maximum.x(), p.x()),
                    JavaMath.max(this.maximum.y(), p.y()),
                    JavaMath.max(this.maximum.z(), p.z()),
                );
            }
            this.valid = this.valid && faceValid;
            let normal: Vector3Dd = new Vector3Dd(nx, ny, nz);
            let length: number = normal.length();
            this.faceNormals.add(
                faceValid && length > 0 && Double.isFinite(length)
                    ? normal.multiply(1.0 / length)
                    : new Vector3Dd(0, 0, 0),
            );
        }
    }

    /**
    Parameter of the hit of the ray with face `face`, edges and vertices
    included, if it is in [minT, maxT].
    */
    private faceHit(face: number, ray: Ray, minT: number, maxT: number, t: Float64Array): boolean {
        let normal: Vector3Dd = this.faceNormals.get(face);
        let denominator: number = normal.dotProduct(ray.getDirection());
        // A ray on the plane of the face does not cross it
        if (denominator === 0 || (normal.x() === 0 && normal.y() === 0 && normal.z() === 0)) {
            return false;
        }
        let p0: Vector3Dd = this.positions.get(this.faces.get(face).get(0));
        t[0] = normal.dotProduct(p0.subtract(ray.getOrigin())) / denominator;
        if (!(t[0] >= minT && t[0] <= maxT)) {
            return false;
        }
        return this.containsPoint(face, ray.getOrigin().add(ray.getDirection().multiply(t[0])));
    }

    /**
    @return true when `p`, on the plane of face `face`, is inside the face
    or on its border (crossing number test in the projection on the
    coordinate plane most parallel to the face)
    */
    private containsPoint(face: number, p: Vector3Dd): boolean {
        let indexes: ArrayList<number> = this.faces.get(face);
        let normal: Vector3Dd = this.faceNormals.get(face);
        // Coordinates on the plane most parallel to the face
        let ax: number = JavaMath.abs(normal.x());
        let ay: number = JavaMath.abs(normal.y());
        let az: number = JavaMath.abs(normal.z());
        let dropped: number = ax >= ay && ax >= az ? 0 : ay >= az ? 1 : 2;
        let px: number = dropped === 0 ? p.y() : p.x();
        let py: number = dropped === 2 ? p.y() : p.z();
        let tolerance: number = VSDK.EPSILON * (1.0 + JavaMath.abs(px) + JavaMath.abs(py));
        let inside: boolean = false;
        let k: number = indexes.size();

        for (let i: number = 0, j: number = k - 1; i < k; j = i++) {
            let a: Vector3Dd = this.positions.get(indexes.get(i));
            let b: Vector3Dd = this.positions.get(indexes.get(j));
            let xi: number = dropped === 0 ? a.y() : a.x();
            let yi: number = dropped === 2 ? a.y() : a.z();
            let xj: number = dropped === 0 ? b.y() : b.x();
            let yj: number = dropped === 2 ? b.y() : b.z();

            // On the edge: included, so neighbouring faces leave no gap
            let ex: number = xj - xi;
            let ey: number = yj - yi;
            let lengthSquared: number = ex * ex + ey * ey;
            let s: number = lengthSquared > 0 ? ((px - xi) * ex + (py - yi) * ey) / lengthSquared : 0;
            s = s < 0 ? 0 : s > 1 ? 1 : s;
            let dx: number = xi + s * ex - px;
            let dy: number = yi + s * ey - py;
            if (dx * dx + dy * dy <= tolerance * tolerance) {
                return true;
            }
            if (yi > py !== yj > py && px < (ex * (py - yi)) / ey + xi) {
                inside = !inside;
            }
        }
        return inside;
    }

    /**
    Mean value coordinates of `p` on face `face` ([HORM2006]): one weight
    per vertex of the face, summing 1, also for concave faces.
    */
    private meanValueWeights(face: number, p: Vector3Dd, weights: ArrayList<number>): void {
        let indexes: ArrayList<number> = this.faces.get(face);
        let normal: Vector3Dd = this.faceNormals.get(face);
        let k: number = Math.trunc(indexes.size());
        let s: ArrayList<Vector3Dd> = new ArrayList<Vector3Dd>();
        let r: ArrayList<number> = new ArrayList<number>();
        let area: ArrayList<number> = new ArrayList<number>();
        let dot: ArrayList<number> = new ArrayList<number>();

        weights.clear();
        for (let i: number = 0; i < k; i++) {
            weights.add(0.0);
            s.add(this.positions.get(indexes.get(i)).subtract(p));
            r.add(s.get(i).length());
        }
        for (let i: number = 0; i < k; i++) {
            if (r.get(i) === 0) {
                weights.set(i, 1.0);
                return;
            }
        }
        for (let i: number = 0; i < k; i++) {
            let j: number = (i + 1) % k;
            area.add(s.get(i).crossProduct(s.get(j)).dotProduct(normal) / 2.0);
            dot.add(s.get(i).dotProduct(s.get(j)));
            // On the edge from vertex i to j: linear between both
            if (area.get(i) === 0 && dot.get(i) < 0) {
                weights.set(i, r.get(j) / (r.get(i) + r.get(j)));
                weights.set(j, r.get(i) / (r.get(i) + r.get(j)));
                return;
            }
        }
        let total: number = 0;
        for (let i: number = 0; i < k; i++) {
            let previous: number = (i + k - 1) % k;
            let next: number = (i + 1) % k;
            let w: number = 0;
            if (area.get(previous) !== 0) {
                w += (r.get(previous) - dot.get(previous) / r.get(i)) / area.get(previous);
            }
            if (area.get(i) !== 0) {
                w += (r.get(next) - dot.get(i) / r.get(i)) / area.get(i);
            }
            weights.set(i, w);
            total += w;
        }
        for (let i: number = 0; i < k; i++) {
            weights.set(i, total !== 0 ? weights.get(i) / total : 1.0 / k);
        }
    }

    /**
    Point, normal (interpolated from the vertex normals when there are any)
    and texture coordinates of the hit at `t` on face `face`.
    */
    /// BORROW: `hitRef`: valid during the call
    private fillDetail(ray: Ray, t: number, face: number, normalReversed: boolean, hitRef: RayHit): void {
        if (hitRef === null || !hitRef.needsAnySurfaceData()) {
            return;
        }
        hitRef.beginDetailEvaluation();
        let p: Vector3Dd = ray.getOrigin().add(ray.getDirection().multiply(t));
        if (hitRef.needsPoint()) {
            hitRef.setPoint(p);
            hitRef.markDetailAvailable(RayHit.DETAIL_POINT);
        }
        let weights: ArrayList<number> = new ArrayList<number>();
        let interpolate: boolean =
            (hitRef.needsNormal() && this.hasNormals()) || (hitRef.needsTextureCoordinates() && this.hasUvs());
        if (interpolate) {
            this.meanValueWeights(face, p, weights);
        }
        let indexes: ArrayList<number> = this.faces.get(face);
        if (hitRef.needsNormal()) {
            let normal: Vector3Dd = this.faceNormals.get(face);
            if (this.hasNormals()) {
                let sum: Vector3Dd = new Vector3Dd(0, 0, 0);
                for (let i: number = 0; i < indexes.size(); i++) {
                    sum = sum.add(this.normals.get(indexes.get(i)).multiply(weights.get(i)));
                }
                normal = sum.length() > 0 ? sum.normalized() : normal;
            }
            if (normal.length() > 0 && Double.isFinite(normal.length())) {
                hitRef.setNormal(normalReversed ? normal.multiply(-1) : normal);
                hitRef.markDetailAvailable(RayHit.DETAIL_NORMAL);
            }
        }
        if (hitRef.needsTextureCoordinates() && this.hasUvs()) {
            let u: number = 0;
            let v: number = 0;
            for (let i: number = 0; i < indexes.size(); i++) {
                u += this.uvs.get(indexes.get(i)).x() * weights.get(i);
                v += this.uvs.get(indexes.get(i)).y() * weights.get(i);
            }
            if (Double.isFinite(u) && Double.isFinite(v)) {
                hitRef.setU(u);
                hitRef.setV(v);
                hitRef.markDetailAvailable(RayHit.DETAIL_UV);
            }
        }
    }

    /**
    @return the status of a query that cannot be answered, or `Hit` when it
    can
    */
    private validateQuery(ray: Ray, query: RayCrossingQuery): RayFirstHitStatus {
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
            (d.x() === 0 && d.y() === 0 && d.z() === 0) ||
            !this.valid
        ) {
            return RayFirstHitStatus.InvalidInput;
        }
        if (query.getMinimumChordSquared() !== 0 || query.getMinimumExteriorApproach() !== Double.NEGATIVE_INFINITY) {
            return RayFirstHitStatus.Unsupported;
        }
        return RayFirstHitStatus.Hit;
    }

    /**
    The mesh as a closed polygon mesh: itself when every edge has a face on
    each side, else two sheets of opposite orientation joined at its border
    (see `exportToPolyhedralBoundedSolid`).
    @return false when the mesh is not an oriented 2-manifold
    */
    private closedPolygonMesh(outPositions: ArrayList<Vector3Dd>, outFaces: ArrayList<ArrayList<number>>): boolean {
        let n: number = this.positions.size();
        let directed: Map<number, number> = new Map<number, number>();

        for (let f: number = 0; f < this.faces.size(); f++) {
            let face: ArrayList<number> = this.faces.get(f);
            for (let i: number = 0; i < face.size(); i++) {
                let a: number = face.get(i);
                let b: number = face.get((i + 1) % face.size());
                // A repeated directed edge: two faces on one side, or a face
                // folded on itself
                if (a === b || directed.has(a * n + b)) {
                    return false;
                }
                directed.set(a * n + b, Math.trunc(f));
            }
        }

        // The border: directed edges without their reverse
        let onBorder: ArrayList<boolean> = new ArrayList<boolean>();
        let closed: boolean = true;
        for (let v: number = 0; v < n; v++) {
            onBorder.add(false);
        }
        for (let f: number = 0; f < this.faces.size(); f++) {
            let face: ArrayList<number> = this.faces.get(f);
            for (let i: number = 0; i < face.size(); i++) {
                let a: number = face.get(i);
                let b: number = face.get((i + 1) % face.size());
                if (!directed.has(b * n + a)) {
                    onBorder.set(a, true);
                    onBorder.set(b, true);
                    closed = false;
                }
            }
        }
        outPositions.clear();
        outPositions.addAll(this.positions);
        outFaces.clear();
        for (let f: number = 0; f < this.faces.size(); f++) {
            outFaces.add(new ArrayList<number>(this.faces.get(f)));
        }
        if (closed) {
            return true;
        }

        // The back sheet: its own copy of the inner vertices, and a middle
        // vertex on each chord
        let back: ArrayList<number> = new ArrayList<number>();
        for (let v: number = 0; v < n; v++) {
            if (onBorder.get(v)) {
                back.add(Math.trunc(v));
            } else {
                back.add(Math.trunc(outPositions.size()));
                outPositions.add(this.positions.get(v));
            }
        }
        let middles: Map<number, number> = new Map<number, number>();
        for (let f: number = 0; f < this.faces.size(); f++) {
            let face: ArrayList<number> = this.faces.get(f);
            let reversed: ArrayList<number> = new ArrayList<number>();
            for (let i: number = face.size() - 1; i >= 0; i--) {
                let a: number = face.get(i);
                let b: number = face.get((i + face.size() - 1) % face.size());
                reversed.add(back.get(a));
                let chord: boolean =
                    onBorder.get(a) && onBorder.get(b) && directed.has(a * n + b) && directed.has(b * n + a);
                if (chord) {
                    let key: number = a < b ? a * n + b : b * n + a;
                    if (!middles.has(key)) {
                        middles.set(key, Math.trunc(outPositions.size()));
                        outPositions.add(this.positions.get(a).add(this.positions.get(b)).multiply(0.5));
                    }
                    reversed.add(middles.get(key)!);
                }
            }
            outFaces.add(reversed);
        }
        return true;
    }

    /**
    A mesh without vertex attributes, convex and solid false, crease angle 0
    (the defaults of VRML 97 are convex and solid true).
    */
    public constructor(positions: ArrayList<Vector3Dd>, faces: ArrayList<ArrayList<number>>);
    public constructor(
        positions: ArrayList<Vector3Dd>,
        faces: ArrayList<ArrayList<number>>,
        normals: ArrayList<Vector3Dd>,
        colors: ArrayList<ColorRgb>,
        uvs: ArrayList<Vector2Dd>,
        convex: boolean,
        solid: boolean,
        creaseAngle: number,
    );
    public constructor(...args: unknown[]) {
        super();
        if (args.length === 2) {
            this.construct0(args[0] as ArrayList<Vector3Dd>, args[1] as ArrayList<ArrayList<number>>);
        } else {
            this.construct1(
                args[0] as ArrayList<Vector3Dd>,
                args[1] as ArrayList<ArrayList<number>>,
                args[2] as ArrayList<Vector3Dd>,
                args[3] as ArrayList<ColorRgb>,
                args[4] as ArrayList<Vector2Dd>,
                args[5] as boolean,
                args[6] as boolean,
                args[7] as number,
            );
        }
    }

    private construct0(positions: ArrayList<Vector3Dd>, faces: ArrayList<ArrayList<number>>): void {
        this.construct1(
            positions,
            faces,
            new ArrayList<Vector3Dd>(),
            new ArrayList<ColorRgb>(),
            new ArrayList<Vector2Dd>(),
            false,
            false,
            0.0,
        );
    }

    private construct1(
        positions: ArrayList<Vector3Dd>,
        faces: ArrayList<ArrayList<number>>,
        normals: ArrayList<Vector3Dd>,
        colors: ArrayList<ColorRgb>,
        uvs: ArrayList<Vector2Dd>,
        convex: boolean,
        solid: boolean,
        creaseAngle: number,
    ): void {
        this.positions = new ArrayList<Vector3Dd>(positions);
        this.faces = new ArrayList<ArrayList<number>>();
        for (let i: number = 0; i < faces.size(); i++) {
            this.faces.add(new ArrayList<number>(faces.get(i)));
        }
        this.normals = new ArrayList<Vector3Dd>(normals);
        this.colors = new ArrayList<ColorRgb>(colors);
        this.uvs = new ArrayList<Vector2Dd>(uvs);
        this.convex = convex;
        this.solid = solid;
        this.creaseAngle = creaseAngle;
        this.valid = false;
        this.computeDerivedData();
    }

    public getVertexCount(): number {
        return Math.trunc(this.positions.size());
    }

    public getFaceCount(): number {
        return Math.trunc(this.faces.size());
    }

    public getPosition(vertex: number): Vector3Dd {
        return this.positions.get(vertex);
    }

    public getFace(face: number): ArrayList<number> {
        return this.faces.get(face);
    }

    public hasNormals(): boolean {
        return this.normals.size() > 0;
    }

    public hasColors(): boolean {
        return this.colors.size() > 0;
    }

    public hasUvs(): boolean {
        return this.uvs.size() > 0;
    }

    public getNormal(vertex: number): Vector3Dd {
        return this.normals.get(vertex);
    }

    public getColor(vertex: number): ColorRgb {
        return this.colors.get(vertex);
    }

    public getUv(vertex: number): Vector2Dd {
        return this.uvs.get(vertex);
    }

    public isConvex(): boolean {
        return this.convex;
    }

    public isSolid(): boolean {
        return this.solid;
    }

    public getCreaseAngle(): number {
        return this.creaseAngle;
    }

    public isValid(): boolean {
        return this.valid;
    }

    /// OWN (return): new object; the caller owns it
    public override copyGeometry(): Geometry {
        return new PolygonMesh(
            this.positions,
            this.faces,
            this.normals,
            this.colors,
            this.uvs,
            this.convex,
            this.solid,
            this.creaseAngle,
        );
    }

    /// BORROW: `outHitRef`: valid during the call
    public override doIntersectionFirstHit(inRay: Ray, outHitRef: RayHit): boolean {
        let local: RayHit = new RayHit();
        let status: RayFirstHitStatus = this.queryFirstHit(
            inRay,
            new RayCrossingQuery(VSDK.EPSILON, Double.POSITIVE_INFINITY),
            outHitRef !== null ? outHitRef : local,
        );
        return status === RayFirstHitStatus.Hit;
    }

    /// BORROW: `outHitRef`: valid during the call
    public override doExtraInformation(inRay: Ray, inT: number, outHitRef: RayHit): void {
        if (outHitRef === null || !this.valid) {
            return;
        }
        let t: Float64Array = new Float64Array([0]);
        let face: number = this.getFaceNear(inRay, inT, t);
        if (face >= 0) {
            this.fillDetail(inRay, t[0]!, face, false, outHitRef);
        }
    }

    /**
    The face that a ray crosses at a distance known up to its rounding.
    @param ray
    @param nearT the distance
    @param t its first element receives the exact distance of the face
    @return index of the face, or -1 when there is none there
    */
    public getFaceNear(ray: Ray, nearT: number, t: Float64Array): number {
        if (!this.valid) {
            return -1;
        }
        // The distance has gone through the placement of a body, with its
        // rounding
        let tolerance: number = VSDK.EPSILON * Math.max(1.0, Math.abs(nearT));
        let best: number = -1;
        let faceT: Float64Array = new Float64Array([0]);
        for (let face: number = 0; face < Math.trunc(this.faces.size()); face++) {
            if (
                this.faceHit(face, ray, nearT - tolerance, nearT + tolerance, faceT) &&
                (best < 0 || Math.abs(faceT[0]! - nearT) < Math.abs(t[0]! - nearT))
            ) {
                best = face;
                t[0] = faceT[0]!;
            }
        }
        return best;
    }

    /**
    Every hit with a face, in order of the parameter, `Unclassified` (the
    mesh has no interior), with the index of the face as surface index.
    */
    public override emitRayCrossings(ray: Ray, query: RayCrossingQuery, sink: RayCrossingSink): RayCrossingSupport {
        let status: RayFirstHitStatus = this.validateQuery(ray, query);
        if (status === RayFirstHitStatus.Unsupported) {
            return RayCrossingSupport.Unsupported;
        }
        if (status !== RayFirstHitStatus.Hit) {
            return RayCrossingSupport.InvalidInput;
        }
        let depths: ArrayList<number> = new ArrayList<number>();
        let hitFaces: ArrayList<number> = new ArrayList<number>();
        let t: Float64Array = new Float64Array([0]);
        for (let face: number = 0; face < Math.trunc(this.faces.size()); face++) {
            if (!this.faceHit(face, ray, query.getMinT(), query.getMaxT(), t)) {
                continue;
            }
            if (!Double.isFinite(t[0]!)) {
                return RayCrossingSupport.Indeterminate;
            }
            let at: number = 0;
            while (at < depths.size() && depths.get(at) <= t[0]!) {
                at++;
            }
            depths.add(at, t[0]!);
            hitFaces.add(at, face);
        }
        for (let i: number = 0; i < depths.size(); i++) {
            let event: RayCrossing = new RayCrossing(depths.get(i), this, RayCrossingKind.Unclassified);
            event.setSurfaceIndex(hitFaces.get(i));
            sink.crossing(event);
        }
        return RayCrossingSupport.Supported;
    }

    /// BORROW: `resultRef`, `boundaryRef`: valid during the call
    public override queryFirstHit(
        ray: Ray,
        query: RayCrossingQuery,
        resultRef: RayHit | null,
        boundaryRef: RayBoundary | null = null,
    ): RayFirstHitStatus {
        if (resultRef !== null) {
            resultRef.clear();
        }
        if (boundaryRef !== null) {
            boundaryRef.assign(new RayBoundary());
        }
        let status: RayFirstHitStatus = this.validateQuery(ray, query);
        if (status !== RayFirstHitStatus.Hit) {
            return status;
        }
        let best: number = -1;
        let bestT: number = 0;
        let t: Float64Array = new Float64Array([0]);
        for (let face: number = 0; face < Math.trunc(this.faces.size()); face++) {
            if (this.faceHit(face, ray, query.getMinT(), query.getMaxT(), t) && (best < 0 || t[0]! < bestT)) {
                best = face;
                bestT = t[0]!;
            }
        }
        if (best < 0) {
            return RayFirstHitStatus.Miss;
        }
        if (!Double.isFinite(bestT)) {
            return RayFirstHitStatus.Indeterminate;
        }
        if (boundaryRef !== null) {
            boundaryRef.assign(new RayBoundary(bestT, this, false, best));
        }
        if (resultRef !== null) {
            resultRef.setHitDistance(bestT);
            if (resultRef.shouldStoreRay()) {
                resultRef.setRay(ray.withT(bestT));
            }
            this.fillDetail(ray, bestT, best, false, resultRef);
        }
        return RayFirstHitStatus.Hit;
    }

    /// BORROW: `hitRef`: valid during the call
    public override querySurfaceDetail(ray: Ray, boundary: RayBoundary, hitRef: RayHit): RayFirstHitStatus {
        if (hitRef !== null) {
            hitRef.clear();
        }
        if (
            hitRef === null ||
            boundary.getGeometry() !== this ||
            boundary.getSurfaceIndex() < 0 ||
            boundary.getSurfaceIndex() >= this.faces.size() ||
            !Double.isFinite(boundary.getT())
        ) {
            return RayFirstHitStatus.InvalidInput;
        }
        if (boundary.getInstanceCount() !== 0) {
            return RayFirstHitStatus.Unsupported;
        }
        let status: RayFirstHitStatus = this.validateQuery(ray, new RayCrossingQuery(boundary.getT(), boundary.getT()));
        if (status !== RayFirstHitStatus.Hit) {
            return status;
        }
        let face: number = Math.trunc(boundary.getSurfaceIndex());
        let t: Float64Array = new Float64Array([0]);
        if (!this.faceHit(face, ray, boundary.getT(), boundary.getT(), t)) {
            return RayFirstHitStatus.Miss;
        }
        hitRef.setHitDistance(t[0]!);
        if (hitRef.shouldStoreRay()) {
            hitRef.setRay(ray.withT(t[0]!));
        }
        this.fillDetail(ray, t[0]!, face, boundary.isNormalReversed(), hitRef);
        return RayFirstHitStatus.Hit;
    }

    /** Bounds of the vertices used by the faces. */
    public override getBounds(result: GeometryBounds): void {
        if (!this.valid) {
            result.setIndeterminate();
        } else if (this.faces.size() === 0) {
            result.setEmpty();
        } else if (!result.setFinite(this.minimum, this.maximum)) {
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

    /**
    Boundary representation of the mesh, built by
    `PolyhedralBoundedSolidMeshConstructions` with the same polygons:
    - When every edge has a face on each side (a closed mesh) it is the
    solid it bounds, one shell per connected part.
    - Otherwise it is a lamina ([MANT1988] 12.2): the faces as they are
    (the front sheet) plus their copies reversed (the back sheet), on
    the same places. Both sheets share the vertices on the border of the
    mesh, where they are joined, and the back sheet has its own copy of
    the other vertices. An edge between two border vertices that is not
    on the border (a chord) cannot be in both sheets: on the back sheet
    it is split at its middle by a new vertex.
    The faces must be planar.
    @return a new solid, owned by the caller, or nullptr when the mesh is
    not valid, has no faces or is not an oriented 2-manifold (with or
    without border)
    */
    /// OWN (return): new solid, null when it can not be built; the caller owns it
    public exportToPolyhedralBoundedSolid(): PolyhedralBoundedSolid | null {
        if (!this.valid || this.faces.size() === 0) {
            return null;
        }
        let meshPositions: ArrayList<Vector3Dd> = new ArrayList<Vector3Dd>();
        let meshFaces: ArrayList<ArrayList<number>> = new ArrayList<ArrayList<number>>();
        if (!this.closedPolygonMesh(meshPositions, meshFaces)) {
            return null;
        }
        let faceArrays: ArrayList<number[]> = new ArrayList<number[]>();
        for (let f: number = 0; f < meshFaces.size(); f++) {
            let face: number[] = new Array<number>(meshFaces.get(f).size());
            for (let i: number = 0; i < face.length; i++) {
                face[i] = meshFaces.get(f).get(i);
            }
            faceArrays.add(face);
        }
        try {
            return PolyhedralBoundedSolidMeshConstructions.createFromPolygonMesh(meshPositions, faceArrays);
        } catch (caught) {
            if (caught instanceof IllegalArgumentException) {
                return null;
            } else if (caught instanceof IllegalStateException) {
                return null;
            } else {
                throw caught;
            }
        }
    }
}
