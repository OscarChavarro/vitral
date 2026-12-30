//= References:                                                             =
//= [WAYN1990] Knapp Wayne. "Ray with Bicubic Patch Intersection Problem",  =
//=            Ray Tracing News, volume 3, number 3, july 13 1990.          =
//= [FOLE1992] Foley, vanDam, Feiner, Hughes. "Computer Graphics, princi-   =
//=            ples and practice" - second edition, Addison Wesley, 1992.   =
//= [POVR1993] POV-Ray 1.0/2.x "bezier.c" bicubic_patch implementation, as  =
//=            ported to C++ in the povCpp project (ParametricPatch.cpp,    =
//=            ParametricBiCubicIntersection.cpp).                          =

import { VSDK } from "../../../common/VSDK.js";
import type { Matrix4x4d } from "../../../mathCore/linealAlgebra/Matrix4x4d.js";
import { Vector3Dd } from "../../../mathCore/linealAlgebra/Vector3Dd.js";
import type { GeometryBounds } from "../element/GeometryBounds.js";
import type { Ray } from "../element/Ray.js";
import { Double } from "../../../../../java/lang/Double.js";
import { Math as JavaMath } from "../../../../../java/lang/Math.js";
import { ArrayIndexOutOfBoundsException } from "../../../../../java/lang/ArrayIndexOutOfBoundsException.js";

/**
Node in the bounding sphere hierarchy. Interior nodes have `children`,
leaves have the four corner points of the sub-patch and its parametric
range. (Java's private static nested class `PatchNode`.)
*/
class _PatchNode {
    private readonly centerX: number;
    private readonly centerY: number;
    private readonly centerZ: number;
    private readonly radiusSquared: number;
    /// OWN: elements are part of this object; released with it
    private readonly children: _PatchNode[] | null;
    private readonly corners: Float64Array | null;
    private readonly uMin: number;
    private readonly uMax: number;
    private readonly vMin: number;
    private readonly vMax: number;

    /// BORROW: `netRef`: valid during the call
    public constructor(
        netRef: Float64Array,
        children: _PatchNode[] | null,
        u0: number,
        u1: number,
        v0: number,
        v1: number,
    ) {
        const sphere = _ParametricBiCubicPatchIntersector.boundingSphere(netRef);
        this.centerX = sphere[0]!;
        this.centerY = sphere[1]!;
        this.centerZ = sphere[2]!;
        this.radiusSquared = sphere[3]!;
        this.children = children;
        this.uMin = u0;
        this.uMax = u1;
        this.vMin = v0;
        this.vMax = v1;
        if (children === null) {
            // Corners (u0, v0), (u0, v1), (u1, v1) and (u1, v0)
            this.corners = new Float64Array(12);
            _ParametricBiCubicPatchIntersector.copyPoint(netRef, 0, 0, this.corners, 0);
            _ParametricBiCubicPatchIntersector.copyPoint(netRef, 0, 3, this.corners, 1);
            _ParametricBiCubicPatchIntersector.copyPoint(netRef, 3, 3, this.corners, 2);
            _ParametricBiCubicPatchIntersector.copyPoint(netRef, 3, 0, this.corners, 3);
        } else {
            this.corners = null;
        }
    }

    public getCenterX(): number {
        return this.centerX;
    }

    public getCenterY(): number {
        return this.centerY;
    }

    public getCenterZ(): number {
        return this.centerZ;
    }

    public getRadiusSquared(): number {
        return this.radiusSquared;
    }

    public getChildren(): _PatchNode[] | null {
        return this.children;
    }

    public getCorners(): Float64Array | null {
        return this.corners;
    }

    public getUMin(): number {
        return this.uMin;
    }

    public getUMax(): number {
        return this.uMax;
    }

    public getVMin(): number {
        return this.vMin;
    }

    public getVMax(): number {
        return this.vMax;
    }
}

/**
Result of a ray/patch query, in patch parameter space. (Java's package
private static nested class `_ParametricBiCubicPatchIntersector.PatchHit`.)
*/
export class _PatchHit {
    private t: number;
    private u = 0;
    private v = 0;
    private pointX = 0;
    private pointY = 0;
    private pointZ = 0;
    private triangleNx = 0;
    private triangleNy = 0;
    private triangleNz = 0;

    public constructor() {
        this.t = Double.MAX_VALUE;
    }

    public getT(): number {
        return this.t;
    }

    public setT(value: number): void {
        this.t = value;
    }

    public getU(): number {
        return this.u;
    }

    public setU(value: number): void {
        this.u = value;
    }

    public getV(): number {
        return this.v;
    }

    public setV(value: number): void {
        this.v = value;
    }

    public getPointX(): number {
        return this.pointX;
    }

    public setPointX(value: number): void {
        this.pointX = value;
    }

    public getPointY(): number {
        return this.pointY;
    }

    public setPointY(value: number): void {
        this.pointY = value;
    }

    public getPointZ(): number {
        return this.pointZ;
    }

    public setPointZ(value: number): void {
        this.pointZ = value;
    }

    public getTriangleNx(): number {
        return this.triangleNx;
    }

    public setTriangleNx(value: number): void {
        this.triangleNx = value;
    }

    public getTriangleNy(): number {
        return this.triangleNy;
    }

    public setTriangleNy(value: number): void {
        this.triangleNy = value;
    }

    public getTriangleNz(): number {
        return this.triangleNz;
    }

    public setTriangleNz(value: number): void {
        this.triangleNz = value;
    }
}

/**
Ray / bicubic patch intersection support for `ParametricBiCubicPatch`.

This follows the "subdivision tree" strategy (POV-Ray bicubic_patch type 1/3,
as replicated on povCpp) discussed in [WAYN1990]: the patch is converted to
its Bezier control net, the net is recursively split by de Casteljau
subdivision until every sub-patch is flat enough, and a tree of bounding
spheres around the sub-patch control nets is built. Each ray walks the tree,
discarding sub-trees whose bounding sphere is missed, and leaf sub-patches are
tested as two triangles built from their corners.

Differences with respect to the povCpp version, aimed at rendering quality:
<UL>
  <LI> All leaves are at the same subdivision depth, so neighboring leaves
  share their corner points and the triangle approximation has no cracks
  (T-junctions) that would let rays leak through the surface.
  <LI> The flatness criterion measures the distance from the control net to
  the bilinear interpolation of the sub-patch corners. That bounds both the
  out of plane bending (as in povCpp) and the in plane curvature of the
  sub-patch borders.
  <LI> The (u, v) parameters of the triangle hit are refined with a few Newton
  iterations on the exact surface, so the reported point, normal, tangent and
  texture coordinates are the ones of the true bicubic surface.
</UL>

Instances are immutable after construction, so they can be shared by
multiple raytracing threads.
*/
export class _ParametricBiCubicPatchIntersector {
    /// Inverse of the Bezier basis matrix [FOLE1992].11.28, used to convert
    /// a power basis coefficient matrix into a Bezier control net.
    private static readonly INVERSE_BEZIER_MATRIX: number[][] = [
        [0.0, 0.0, 0.0, 1.0],
        [0.0, 0.0, 1.0 / 3.0, 1.0],
        [0.0, 1.0 / 3.0, 2.0 / 3.0, 1.0],
        [1.0, 1.0, 1.0, 1.0],
    ];

    private static readonly DEFAULT_RELATIVE_FLATNESS = 1.0e-3;
    private static readonly MIN_SUBDIVISION_DEPTH = 2;
    private static readonly MAX_SUBDIVISION_DEPTH = 7;
    private static readonly MAX_NEWTON_ITERATIONS = 6;
    private static readonly NEWTON_TOLERANCE = 1.0e-12;
    private static readonly BARYCENTRIC_TOLERANCE = 1.0e-9;

    /// Bezier control net, stored as 16 points of 3 coordinates, with point
    /// (i, j) at index 3*(4*i + j). Index i follows the s (u) parameter and
    /// index j the t (v) parameter of `ParametricBiCubicPatch.evaluate`.
    private readonly bezierNet: Float64Array;
    /// OWN: part of this object; released with it
    private readonly root: _PatchNode;
    private readonly subdivisionDepth: number;

    /**
    Builds the intersection structures for the patch with the given power
    basis coefficient matrices (`M * G * Mt` for each coordinate).
    @param coefficientMatrixX x coordinate coefficients
    @param coefficientMatrixY y coordinate coefficients
    @param coefficientMatrixZ z coordinate coefficients
    */
    public constructor(coefficientMatrixX: Matrix4x4d, coefficientMatrixY: Matrix4x4d, coefficientMatrixZ: Matrix4x4d) {
        this.bezierNet = new Float64Array(48);
        this.storeBezierCoordinate(coefficientMatrixX, 0);
        this.storeBezierCoordinate(coefficientMatrixY, 1);
        this.storeBezierCoordinate(coefficientMatrixZ, 2);

        const rootSphere = _ParametricBiCubicPatchIntersector.boundingSphere(this.bezierNet);
        let tolerance = _ParametricBiCubicPatchIntersector.DEFAULT_RELATIVE_FLATNESS * JavaMath.sqrt(rootSphere[3]!);
        if (tolerance < VSDK.EPSILON * VSDK.EPSILON) {
            tolerance = VSDK.EPSILON * VSDK.EPSILON;
        }
        let depth = _ParametricBiCubicPatchIntersector.requiredSubdivisionDepth(this.bezierNet, 0, tolerance);
        if (depth < _ParametricBiCubicPatchIntersector.MIN_SUBDIVISION_DEPTH) {
            depth = _ParametricBiCubicPatchIntersector.MIN_SUBDIVISION_DEPTH;
        }
        this.subdivisionDepth = depth;
        this.root = this.buildTree(this.bezierNet, 0, 0.0, 1.0, 0.0, 1.0);
    }

    /**
    @param i control point index on the s (u) direction, in [0, 3]
    @param j control point index on the t (v) direction, in [0, 3]
    @return the Bezier control point (i, j) equivalent to current patch
    */
    public getBezierControlPoint(i: number, j: number): Vector3Dd {
        const index = 3 * (4 * i + j);
        return new Vector3Dd(
            _ParametricBiCubicPatchIntersector.at(this.bezierNet, index),
            _ParametricBiCubicPatchIntersector.at(this.bezierNet, index + 1),
            _ParametricBiCubicPatchIntersector.at(this.bezierNet, index + 2),
        );
    }

    /**
    The box of the Bezier control net, which contains the whole patch.
    @param result Indeterminate if a control point is not finite
    */
    public getBounds(result: GeometryBounds): void {
        let minX = 0,
            minY = 0,
            minZ = 0,
            maxX = 0,
            maxY = 0,
            maxZ = 0;
        let first = true;
        for (let k = 0; k < 16; k++) {
            const x = this.bezierNet[3 * k]!;
            const y = this.bezierNet[3 * k + 1]!;
            const z = this.bezierNet[3 * k + 2]!;
            if (!Double.isFinite(x) || !Double.isFinite(y) || !Double.isFinite(z)) {
                result.setIndeterminate();
                return;
            }
            if (first) {
                minX = maxX = x;
                minY = maxY = y;
                minZ = maxZ = z;
                first = false;
            }
            minX = JavaMath.min(minX, x);
            minY = JavaMath.min(minY, y);
            minZ = JavaMath.min(minZ, z);
            maxX = JavaMath.max(maxX, x);
            maxY = JavaMath.max(maxY, y);
            maxZ = JavaMath.max(maxZ, z);
        }
        if (first) {
            result.setEmpty();
        } else {
            result.setFinite(new Vector3Dd(minX, minY, minZ), new Vector3Dd(maxX, maxY, maxZ));
        }
    }

    /**
    Bounding box of the Bezier control net. By the convex hull property it
    contains the whole patch.
    @return min-max array as specified by `Geometry.getMinMax`
    */
    public getMinMax(): number[] {
        const minMax = [
            Double.MAX_VALUE,
            Double.MAX_VALUE,
            Double.MAX_VALUE,
            -Double.MAX_VALUE,
            -Double.MAX_VALUE,
            -Double.MAX_VALUE,
        ];
        for (let k = 0; k < 16; k++) {
            for (let c = 0; c < 3; c++) {
                const value = this.bezierNet[3 * k + c]!;
                if (value < minMax[c]!) {
                    minMax[c] = value;
                }
                if (value > minMax[c + 3]!) {
                    minMax[c + 3] = value;
                }
            }
        }
        return minMax;
    }

    /**
    Finds the nearest intersection of the ray with the patch.
    @param ray ray to test, its direction does not need to be normalized
    @return nearest hit with positive ray parameter, or null if the ray
    misses the patch
    */
    public intersect(ray: Ray): _PatchHit | null {
        const origin = ray.getOrigin();
        const direction = ray.getDirection();
        const o = [origin.x(), origin.y(), origin.z()];
        const d = [direction.x(), direction.y(), direction.z()];
        const directionLengthSquared = d[0]! * d[0]! + d[1]! * d[1]! + d[2]! * d[2]!;

        if (directionLengthSquared <= 0.0) {
            return null;
        }

        const best = new _PatchHit();
        this.walkTree(this.root, o, d, directionLengthSquared, best);
        if (best.getT() === Double.MAX_VALUE) {
            return null;
        }
        return best;
    }

    /**
    Evaluates the patch and its first partial derivatives.
    @param u parameter in the s direction
    @param v parameter in the t direction
    @param outRef receives point (0..2), dS/du (3..5) and dS/dv (6..8)
    */
    /// BORROW: `outRef`: valid during the call
    public evaluate(u: number, v: number, outRef: number[] | Float64Array): void {
        const bu = [0, 0, 0, 0];
        const dbu = [0, 0, 0, 0];
        const bv = [0, 0, 0, 0];
        const dbv = [0, 0, 0, 0];

        _ParametricBiCubicPatchIntersector.bernstein(u, bu, dbu);
        _ParametricBiCubicPatchIntersector.bernstein(v, bv, dbv);
        for (let k = 0; k < 9; k++) {
            outRef[k] = 0.0;
        }
        for (let i = 0; i < 4; i++) {
            for (let j = 0; j < 4; j++) {
                const index = 3 * (4 * i + j);
                const w = bu[i]! * bv[j]!;
                const wu = dbu[i]! * bv[j]!;
                const wv = bu[i]! * dbv[j]!;
                for (let c = 0; c < 3; c++) {
                    const p = this.bezierNet[index + c]!;
                    outRef[c] = outRef[c]! + w * p;
                    outRef[3 + c] = outRef[3 + c]! + wu * p;
                    outRef[6 + c] = outRef[6 + c]! + wv * p;
                }
            }
        }
    }

    //= Construction ======================================================

    /**
    Computes B = Minv * C * Minv^t, where C is a power basis coefficient
    matrix and Minv the inverse Bezier basis matrix, and stores B into the
    given coordinate of the Bezier net.
    */
    private storeBezierCoordinate(coefficients: Matrix4x4d, coordinate: number): void {
        const inverse = _ParametricBiCubicPatchIntersector.INVERSE_BEZIER_MATRIX;
        const temp: number[][] = [
            [0, 0, 0, 0],
            [0, 0, 0, 0],
            [0, 0, 0, 0],
            [0, 0, 0, 0],
        ];
        for (let i = 0; i < 4; i++) {
            for (let j = 0; j < 4; j++) {
                let accum = 0.0;
                for (let k = 0; k < 4; k++) {
                    accum += inverse[i]![k]! * coefficients.get(k, j);
                }
                temp[i]![j] = accum;
            }
        }
        for (let i = 0; i < 4; i++) {
            for (let j = 0; j < 4; j++) {
                let accum = 0.0;
                for (let k = 0; k < 4; k++) {
                    accum += temp[i]![k]! * inverse[j]![k]!;
                }
                this.bezierNet[3 * (4 * i + j) + coordinate] = accum;
            }
        }
    }

    /// BORROW: `netRef`: valid during the call
    private static requiredSubdivisionDepth(netRef: Float64Array, depth: number, tolerance: number): number {
        if (
            depth >= _ParametricBiCubicPatchIntersector.MAX_SUBDIVISION_DEPTH ||
            _ParametricBiCubicPatchIntersector.subPatchFlatness(netRef) < tolerance
        ) {
            return depth;
        }
        const quarters = _ParametricBiCubicPatchIntersector.splitInFour(netRef);
        let maxDepth = depth;
        for (const quarter of quarters) {
            const childDepth = _ParametricBiCubicPatchIntersector.requiredSubdivisionDepth(
                quarter,
                depth + 1,
                tolerance,
            );
            if (childDepth > maxDepth) {
                maxDepth = childDepth;
                if (maxDepth >= _ParametricBiCubicPatchIntersector.MAX_SUBDIVISION_DEPTH) {
                    break;
                }
            }
        }
        return maxDepth;
    }

    /**
    Port of povCpp `parametricTreeBuilder`, with a uniform leaf depth.
    */
    /// BORROW: `netRef`: kept by the nodes made; must outlive them
    /// OWN (return): new object; the caller owns it
    private buildTree(netRef: Float64Array, depth: number, u0: number, u1: number, v0: number, v1: number): _PatchNode {
        if (depth >= this.subdivisionDepth) {
            return new _PatchNode(netRef, null, u0, u1, v0, v1);
        }
        const um = (u0 + u1) / 2.0;
        const vm = (v0 + v1) / 2.0;
        const quarters = _ParametricBiCubicPatchIntersector.splitInFour(netRef);
        const children: _PatchNode[] = new Array<_PatchNode>(4);
        children[0] = this.buildTree(quarters[0]!, depth + 1, u0, um, v0, vm);
        children[1] = this.buildTree(quarters[1]!, depth + 1, u0, um, vm, v1);
        children[2] = this.buildTree(quarters[2]!, depth + 1, um, u1, v0, vm);
        children[3] = this.buildTree(quarters[3]!, depth + 1, um, u1, vm, v1);
        return new _PatchNode(netRef, children, u0, u1, v0, v1);
    }

    /**
    @return the four quarters of the net, in order (low u, low v),
    (low u, high v), (high u, low v) and (high u, high v)
    */
    /// BORROW: `netRef`: valid during the call
    private static splitInFour(netRef: Float64Array): Float64Array[] {
        const lowU = new Float64Array(48);
        const highU = new Float64Array(48);
        _ParametricBiCubicPatchIntersector.splitU(netRef, lowU, highU);

        const quarters = [new Float64Array(48), new Float64Array(48), new Float64Array(48), new Float64Array(48)];
        _ParametricBiCubicPatchIntersector.splitV(lowU, quarters[0]!, quarters[1]!);
        _ParametricBiCubicPatchIntersector.splitV(highU, quarters[2]!, quarters[3]!);
        return quarters;
    }

    /**
    Splits the net at u = 1/2 (povCpp `parametricSplitUpDown`).
    */
    /// BORROW: `netRef`, `lowRef`, `highRef`: valid during the call
    private static splitU(netRef: Float64Array, lowRef: Float64Array, highRef: Float64Array): void {
        for (let j = 0; j < 4; j++) {
            for (let c = 0; c < 3; c++) {
                _ParametricBiCubicPatchIntersector.deCasteljau(
                    netRef[3 * (0 + j) + c]!,
                    netRef[3 * (4 + j) + c]!,
                    netRef[3 * (8 + j) + c]!,
                    netRef[3 * (12 + j) + c]!,
                    lowRef,
                    highRef,
                    3 * j + c,
                    12,
                );
            }
        }
    }

    /**
    Splits the net at v = 1/2 (povCpp `parametricSplitLeftRight`).
    */
    /// BORROW: `netRef`, `lowRef`, `highRef`: valid during the call
    private static splitV(netRef: Float64Array, lowRef: Float64Array, highRef: Float64Array): void {
        for (let i = 0; i < 4; i++) {
            for (let c = 0; c < 3; c++) {
                const base = 12 * i + c;
                _ParametricBiCubicPatchIntersector.deCasteljau(
                    netRef[base]!,
                    netRef[base + 3]!,
                    netRef[base + 6]!,
                    netRef[base + 9]!,
                    lowRef,
                    highRef,
                    base,
                    3,
                );
            }
        }
    }

    /// BORROW: `lowRef`, `highRef`: valid during the call
    private static deCasteljau(
        p0: number,
        p1: number,
        p2: number,
        p3: number,
        lowRef: Float64Array,
        highRef: Float64Array,
        start: number,
        stride: number,
    ): void {
        const p01 = (p0 + p1) / 2.0;
        const p12 = (p1 + p2) / 2.0;
        const p23 = (p2 + p3) / 2.0;
        const p012 = (p01 + p12) / 2.0;
        const p123 = (p12 + p23) / 2.0;
        const middle = (p012 + p123) / 2.0;

        lowRef[start] = p0;
        lowRef[start + stride] = p01;
        lowRef[start + 2 * stride] = p012;
        lowRef[start + 3 * stride] = middle;
        highRef[start] = middle;
        highRef[start + stride] = p123;
        highRef[start + 2 * stride] = p23;
        highRef[start + 3 * stride] = p3;
    }

    /**
    Maximum distance between the control net and the bilinear patch spanned
    by its four corners, plus the deviation of that bilinear patch with
    respect to its two triangles (half the corner twist). When this value is
    small, the two corner triangles approximate the sub-patch.
    */
    /// BORROW: `netRef`: valid during the call
    private static subPatchFlatness(netRef: Float64Array): number {
        let maxDistanceSquared = 0.0;
        for (let i = 0; i < 4; i++) {
            const a = i / 3.0;
            for (let j = 0; j < 4; j++) {
                const b = j / 3.0;
                let distanceSquared = 0.0;
                for (let c = 0; c < 3; c++) {
                    const bilinear =
                        (1 - a) * (1 - b) * netRef[c]! +
                        (1 - a) * b * netRef[9 + c]! +
                        a * (1 - b) * netRef[36 + c]! +
                        a * b * netRef[45 + c]!;
                    const delta = netRef[3 * (4 * i + j) + c]! - bilinear;
                    distanceSquared += delta * delta;
                }
                if (distanceSquared > maxDistanceSquared) {
                    maxDistanceSquared = distanceSquared;
                }
            }
        }
        let twistSquared = 0.0;
        for (let c = 0; c < 3; c++) {
            const twist = (netRef[c]! - netRef[9 + c]! - netRef[36 + c]! + netRef[45 + c]!) / 4.0;
            twistSquared += twist * twist;
        }
        return JavaMath.sqrt(maxDistanceSquared) + JavaMath.sqrt(twistSquared);
    }

    /**
    Port of povCpp `parametricBoundingSphere`.
    @return center (0..2) and squared radius (3) of a sphere containing the
    16 control points of the net
    */
    /// BORROW: `netRef`: valid during the call
    public static boundingSphere(netRef: Float64Array): number[] {
        let xc = 0.0;
        let yc = 0.0;
        let zc = 0.0;
        for (let k = 0; k < 16; k++) {
            xc += netRef[3 * k]!;
            yc += netRef[3 * k + 1]!;
            zc += netRef[3 * k + 2]!;
        }
        xc /= 16.0;
        yc /= 16.0;
        zc /= 16.0;
        let r0 = 0.0;
        for (let k = 0; k < 16; k++) {
            const x0 = netRef[3 * k]! - xc;
            const y0 = netRef[3 * k + 1]! - yc;
            const z0 = netRef[3 * k + 2]! - zc;
            const r1 = x0 * x0 + y0 * y0 + z0 * z0;
            if (r1 > r0) {
                r0 = r1;
            }
        }
        // Small inflation so that numerically flat leaves keep a usable
        // bounding volume
        const inflation = 1.0e-9 * (1.0 + JavaMath.abs(xc) + JavaMath.abs(yc) + JavaMath.abs(zc));
        const radius = JavaMath.sqrt(r0) + inflation;
        return [xc, yc, zc, radius * radius];
    }

    /// BORROW: `netRef`, `targetRef`: valid during the call
    public static copyPoint(
        netRef: Float64Array,
        i: number,
        j: number,
        targetRef: Float64Array,
        targetIndex: number,
    ): void {
        const source = 3 * (4 * i + j);
        targetRef[3 * targetIndex] = netRef[source]!;
        targetRef[3 * targetIndex + 1] = netRef[source + 1]!;
        targetRef[3 * targetIndex + 2] = netRef[source + 2]!;
    }

    //= Ray queries =======================================================

    /**
    Port of povCpp `parametricTreeWalker`, keeping only the nearest hit and
    pruning sub-trees farther than the current nearest hit.
    */
    /// BORROW: `nodeRef`, `oRef`, `dRef`: valid during the call
    private walkTree(
        nodeRef: _PatchNode,
        oRef: number[],
        dRef: number[],
        directionLengthSquared: number,
        best: _PatchHit,
    ): void {
        if (
            !_ParametricBiCubicPatchIntersector.sphericalBoundsCheck(
                nodeRef,
                oRef,
                dRef,
                directionLengthSquared,
                best.getT(),
            )
        ) {
            return;
        }
        const children = nodeRef.getChildren();
        if (children !== null) {
            /// BORROW: element of `children`; valid in this function
            for (const childRef of children) {
                this.walkTree(childRef, oRef, dRef, directionLengthSquared, best);
            }
            return;
        }

        // Triangulate this sub-patch, then check for intersections in the
        // triangles (0, 1, 2) and (0, 2, 3)
        /// BORROW: result of `_PatchNode.getCorners`; valid in this function
        const cRef = nodeRef.getCorners()!;
        const result = [0, 0, 0];
        if (
            _ParametricBiCubicPatchIntersector.intersectTriangle(oRef, dRef, cRef, 0, 1, 2, result) &&
            result[0]! < best.getT()
        ) {
            const u = nodeRef.getUMin() + result[2]! * (nodeRef.getUMax() - nodeRef.getUMin());
            const v = nodeRef.getVMin() + (result[1]! + result[2]!) * (nodeRef.getVMax() - nodeRef.getVMin());
            this.acceptHit(nodeRef, oRef, dRef, cRef, 0, 1, 2, result[0]!, u, v, best);
        }
        if (
            _ParametricBiCubicPatchIntersector.intersectTriangle(oRef, dRef, cRef, 0, 2, 3, result) &&
            result[0]! < best.getT()
        ) {
            const u = nodeRef.getUMin() + (result[1]! + result[2]!) * (nodeRef.getUMax() - nodeRef.getUMin());
            const v = nodeRef.getVMin() + result[1]! * (nodeRef.getVMax() - nodeRef.getVMin());
            this.acceptHit(nodeRef, oRef, dRef, cRef, 0, 2, 3, result[0]!, u, v, best);
        }
    }

    /**
    Port of povCpp `sphericalBoundsCheck`, extended to reject spheres whose
    entry point lies beyond the nearest hit already found.
    */
    /// BORROW: `nodeRef`, `oRef`, `dRef`: valid during the call
    private static sphericalBoundsCheck(
        nodeRef: _PatchNode,
        oRef: number[],
        dRef: number[],
        directionLengthSquared: number,
        maxT: number,
    ): boolean {
        const x = nodeRef.getCenterX() - oRef[0]!;
        const y = nodeRef.getCenterY() - oRef[1]!;
        const z = nodeRef.getCenterZ() - oRef[2]!;
        const distanceSquared = x * x + y * y + z * z;
        if (distanceSquared < nodeRef.getRadiusSquared()) {
            // Ray starts inside sphere - assume it intersects
            return true;
        }
        const projection = x * dRef[0]! + y * dRef[1]! + z * dRef[2]!;
        if (projection <= 0.0) {
            return false;
        }
        const closestDistanceSquared = distanceSquared - (projection * projection) / directionLengthSquared;
        if (closestDistanceSquared >= nodeRef.getRadiusSquared()) {
            return false;
        }
        const halfChord = JavaMath.sqrt((nodeRef.getRadiusSquared() - closestDistanceSquared) / directionLengthSquared);
        const entryT = projection / directionLengthSquared - halfChord;
        return entryT < maxT;
    }

    /**
    Moller-Trumbore ray/triangle test over the leaf corners a, b and c.
    @param resultRef receives t (0) and the barycentric coordinates of the hit
    with respect to b (1) and c (2)
    @return true if the ray hits the triangle at a positive distance
    */
    /// BORROW: `oRef`, `dRef`, `cornersRef`, `resultRef`: valid during the call
    private static intersectTriangle(
        oRef: number[],
        dRef: number[],
        cornersRef: Float64Array,
        a: number,
        b: number,
        c: number,
        resultRef: number[],
    ): boolean {
        const ax = cornersRef[3 * a]!;
        const ay = cornersRef[3 * a + 1]!;
        const az = cornersRef[3 * a + 2]!;
        const e1x = cornersRef[3 * b]! - ax;
        const e1y = cornersRef[3 * b + 1]! - ay;
        const e1z = cornersRef[3 * b + 2]! - az;
        const e2x = cornersRef[3 * c]! - ax;
        const e2y = cornersRef[3 * c + 1]! - ay;
        const e2z = cornersRef[3 * c + 2]! - az;

        const px = dRef[1]! * e2z - dRef[2]! * e2y;
        const py = dRef[2]! * e2x - dRef[0]! * e2z;
        const pz = dRef[0]! * e2y - dRef[1]! * e2x;
        const determinant = e1x * px + e1y * py + e1z * pz;
        const scale =
            JavaMath.abs(e1x) +
            JavaMath.abs(e1y) +
            JavaMath.abs(e1z) +
            JavaMath.abs(e2x) +
            JavaMath.abs(e2y) +
            JavaMath.abs(e2z);
        if (JavaMath.abs(determinant) <= 1.0e-14 * scale * scale) {
            // Degenerate triangle or ray parallel to its plane
            return false;
        }
        const inverse = 1.0 / determinant;

        const sx = oRef[0]! - ax;
        const sy = oRef[1]! - ay;
        const sz = oRef[2]! - az;
        const b1 = (sx * px + sy * py + sz * pz) * inverse;
        const tol = _ParametricBiCubicPatchIntersector.BARYCENTRIC_TOLERANCE;
        if (b1 < -tol || b1 > 1.0 + tol) {
            return false;
        }
        const qx = sy * e1z - sz * e1y;
        const qy = sz * e1x - sx * e1z;
        const qz = sx * e1y - sy * e1x;
        const b2 = (dRef[0]! * qx + dRef[1]! * qy + dRef[2]! * qz) * inverse;
        if (b2 < -tol || b1 + b2 > 1.0 + tol) {
            return false;
        }
        const t = (e2x * qx + e2y * qy + e2z * qz) * inverse;
        if (t <= VSDK.EPSILON) {
            return false;
        }
        resultRef[0] = t;
        resultRef[1] = JavaMath.max(0.0, b1);
        resultRef[2] = JavaMath.max(0.0, b2);
        return true;
    }

    /**
    Stores a leaf triangle hit, refining its parameters on the exact
    surface when the Newton iteration converges near the leaf.
    */
    /// BORROW: `nodeRef`, `oRef`, `dRef`, `cornersRef`: valid during the call
    private acceptHit(
        nodeRef: _PatchNode,
        oRef: number[],
        dRef: number[],
        cornersRef: Float64Array,
        a: number,
        b: number,
        c: number,
        t: number,
        u: number,
        v: number,
        best: _PatchHit,
    ): void {
        const refined = [u, v, t];
        const du = nodeRef.getUMax() - nodeRef.getUMin();
        const dv = nodeRef.getVMax() - nodeRef.getVMin();
        if (
            this.refineOnSurface(oRef, dRef, refined) &&
            refined[0]! >= nodeRef.getUMin() - du &&
            refined[0]! <= nodeRef.getUMax() + du &&
            refined[1]! >= nodeRef.getVMin() - dv &&
            refined[1]! <= nodeRef.getVMax() + dv
        ) {
            if (refined[2]! <= VSDK.EPSILON) {
                // The exact surface root is the ray origin itself (i.e. a
                // shadow or reflected ray leaving the patch): the triangle
                // hit is only an approximation artifact and must be ignored
                return;
            }
            u = refined[0]!;
            v = refined[1]!;
            t = refined[2]!;
        }
        if (t >= best.getT()) {
            return;
        }

        best.setT(t);
        best.setU(_ParametricBiCubicPatchIntersector.clamp01(u));
        best.setV(_ParametricBiCubicPatchIntersector.clamp01(v));
        best.setPointX(oRef[0]! + t * dRef[0]!);
        best.setPointY(oRef[1]! + t * dRef[1]!);
        best.setPointZ(oRef[2]! + t * dRef[2]!);

        const e1x = cornersRef[3 * b]! - cornersRef[3 * a]!;
        const e1y = cornersRef[3 * b + 1]! - cornersRef[3 * a + 1]!;
        const e1z = cornersRef[3 * b + 2]! - cornersRef[3 * a + 2]!;
        const e2x = cornersRef[3 * c]! - cornersRef[3 * a]!;
        const e2y = cornersRef[3 * c + 1]! - cornersRef[3 * a + 1]!;
        const e2z = cornersRef[3 * c + 2]! - cornersRef[3 * a + 2]!;
        best.setTriangleNx(e1y * e2z - e1z * e2y);
        best.setTriangleNy(e1z * e2x - e1x * e2z);
        best.setTriangleNz(e1x * e2y - e1y * e2x);
    }

    /**
    Newton iteration over F(u, v, t) = S(u, v) - (o + t * d) = 0.
    @param uvtRef initial guess as input, solution as output
    @return true if the iteration converged
    */
    /// BORROW: `oRef`, `dRef`, `uvtRef`: valid during the call
    private refineOnSurface(oRef: number[], dRef: number[], uvtRef: number[]): boolean {
        const s = new Float64Array(9);
        const det = _ParametricBiCubicPatchIntersector.determinant3x3;
        for (let iteration = 0; iteration < _ParametricBiCubicPatchIntersector.MAX_NEWTON_ITERATIONS; iteration++) {
            this.evaluate(uvtRef[0]!, uvtRef[1]!, s);
            const fx = s[0]! - (oRef[0]! + uvtRef[2]! * dRef[0]!);
            const fy = s[1]! - (oRef[1]! + uvtRef[2]! * dRef[1]!);
            const fz = s[2]! - (oRef[2]! + uvtRef[2]! * dRef[2]!);

            // Jacobian columns: dS/du, dS/dv, -d
            const determinant = det(s[3]!, s[6]!, -dRef[0]!, s[4]!, s[7]!, -dRef[1]!, s[5]!, s[8]!, -dRef[2]!);
            if (JavaMath.abs(determinant) < 1.0e-30) {
                return false;
            }
            const deltaU = det(fx, s[6]!, -dRef[0]!, fy, s[7]!, -dRef[1]!, fz, s[8]!, -dRef[2]!) / determinant;
            const deltaV = det(s[3]!, fx, -dRef[0]!, s[4]!, fy, -dRef[1]!, s[5]!, fz, -dRef[2]!) / determinant;
            const deltaT = det(s[3]!, s[6]!, fx, s[4]!, s[7]!, fy, s[5]!, s[8]!, fz) / determinant;
            uvtRef[0] = uvtRef[0]! - deltaU;
            uvtRef[1] = uvtRef[1]! - deltaV;
            uvtRef[2] = uvtRef[2]! - deltaT;
            if (Double.isNaN(uvtRef[0]) || Double.isNaN(uvtRef[1]) || Double.isNaN(uvtRef[2])) {
                return false;
            }
            if (JavaMath.abs(deltaU) + JavaMath.abs(deltaV) < _ParametricBiCubicPatchIntersector.NEWTON_TOLERANCE) {
                return true;
            }
        }
        return false;
    }

    private static determinant3x3(
        a: number,
        b: number,
        c: number,
        d: number,
        e: number,
        f: number,
        g: number,
        h: number,
        i: number,
    ): number {
        return a * (e * i - f * h) - b * (d * i - f * g) + c * (d * h - e * g);
    }

    /// BORROW: `bRef`, `dbRef`: valid during the call
    private static bernstein(t: number, bRef: number[], dbRef: number[]): void {
        const s = 1.0 - t;
        bRef[0] = s * s * s;
        bRef[1] = 3.0 * t * s * s;
        bRef[2] = 3.0 * t * t * s;
        bRef[3] = t * t * t;
        dbRef[0] = -3.0 * s * s;
        dbRef[1] = 3.0 * s * s - 6.0 * t * s;
        dbRef[2] = 6.0 * t * s - 3.0 * t * t;
        dbRef[3] = 3.0 * t * t;
    }

    private static clamp01(value: number): number {
        if (value < 0.0) {
            return 0.0;
        }
        if (value > 1.0) {
            return 1.0;
        }
        return value;
    }

    /** Java `double[]` read: an index outside the net throws. */
    private static at(array: Float64Array, index: number): number {
        if (index < 0 || index >= array.length) {
            throw new ArrayIndexOutOfBoundsException("Index " + index + " out of bounds for length " + array.length);
        }
        return array[index]!;
    }
}
