import { Surface } from "./Surface.js";
import type { Vertex } from "../element/Vertex.js";
import type { GeometryBounds } from "../element/GeometryBounds.js";
import type { Ray } from "../element/Ray.js";
import { RayHit } from "../element/RayHit.js";
import { VSDK } from "../../../common/VSDK.js";
import { Vector3Dd } from "../../../mathCore/linealAlgebra/Vector3Dd.js";
import { TriangleMesh } from "./TriangleMesh.js";
import { Double } from "../../../../../java/lang/Double.js";
import { ArrayIndexOutOfBoundsException } from "../../../../../java/lang/ArrayIndexOutOfBoundsException.js";
import { NullPointerException } from "../../../../../java/lang/NullPointerException.js";
import { Math as JavaMath } from "../../../../../java/lang/Math.js";

export class TriangleStripMesh extends Surface<Ray, RayHit> {
    //= Class attributes ========================================================

    // Basic mesh data model
    private name: string = "default";
    private vertexes: Vertex[] | null = null;
    private strips: (number[] | null)[] | null = null;

    //= Basic class management methods ==========================================

    public constructor() {
        super();
    }

    /** Needed for supplying the Geometry.getMinMax operation */
    /// OWN (return): new object; the caller owns it
    private calculateMinMaxPositions(): number[] {
        /// OWN: returned to the caller
        const minMax: number[] = [0, 0, 0, 0, 0, 0];
        let minX = Double.MAX_VALUE;
        let minY = Double.MAX_VALUE;
        let minZ = Double.MAX_VALUE;
        let maxX = -Double.MAX_VALUE;
        let maxY = -Double.MAX_VALUE;
        let maxZ = -Double.MAX_VALUE;
        let i: number;

        const vertexes = TriangleStripMesh.nonNull(this.vertexes);
        for (i = 0; i < vertexes.length; i++) {
            const position = TriangleStripMesh.nonNull(vertexes[i] ?? null).getPosition();
            const x = position.x();
            const y = position.y();
            const z = position.z();

            if (x < minX) minX = x;
            if (y < minY) minY = y;
            if (z < minZ) minZ = z;
            if (x > maxX) maxX = x;
            if (y > maxY) maxY = y;
            if (z > maxZ) maxZ = z;
        }
        minMax[0] = minX;
        minMax[1] = minY;
        minMax[2] = minZ;
        minMax[3] = maxX;
        minMax[4] = maxY;
        minMax[5] = maxZ;
        return minMax;
    }

    public override getBounds(result: GeometryBounds): void {
        let minX = 0,
            minY = 0,
            minZ = 0,
            maxX = 0,
            maxY = 0,
            maxZ = 0;
        let first = true;
        for (let i = 0; this.vertexes !== null && this.strips !== null && i < this.strips.length; i++) {
            const strip = this.strips[i] ?? null;
            for (let j = 0; strip !== null && strip.length > 2 && j < strip.length; j++) {
                const index = strip[j]!;
                // The indexes out of range are skipped, as in the intersections
                if (index < 0 || index >= this.vertexes.length) {
                    continue;
                }
                const p = this.vertexes[index]!.getPosition();
                const x = p.x();
                const y = p.y();
                const z = p.z();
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
        }
        if (first) {
            result.setEmpty();
        } else {
            result.setFinite(new Vector3Dd(minX, minY, minZ), new Vector3Dd(maxX, maxY, maxZ));
        }
    }

    /**
    Check the general interface contract in superclass method
    Geometry.getMinMax.
    @return a new 6 valued double array containing the coordinates of a min-max
    bounding box for current geometry.
    */
    /// OWN (return): new object; the caller owns it
    public override getMinMax(): number[] {
        return this.calculateMinMaxPositions();
    }

    public getVertexes(): Vertex[] | null {
        return this.vertexes;
    }

    public getVertexAt(index: number): Vertex {
        const vertexes = TriangleStripMesh.nonNull(this.vertexes);
        if (index < 0 || index >= vertexes.length) {
            throw new ArrayIndexOutOfBoundsException("Index " + index + " out of bounds for length " + vertexes.length);
        }
        return vertexes[index]!;
    }

    public setVertexes(vertexes: Vertex[] | null): void {
        this.vertexes = vertexes;
    }

    public setStrips(indexes: (number[] | null)[] | null): void {
        this.strips = indexes;
    }

    public getStrips(): (number[] | null)[] | null {
        return this.strips;
    }

    /**
    The triangles of the strips, as a triangle mesh sharing the vertex
    positions: in each strip, every vertex after the first two closes a
    triangle with the two before it, alternating their order so all the
    triangles keep the orientation of the first one. Triangles with a
    repeated vertex (used to join strips) are skipped.
    @return a new mesh with positions and triangles only, or null if there
    are no vertexes or strips
    */
    /// OWN (return): new object; the caller owns it
    public exportToTriangleMesh(): TriangleMesh | null {
        const vertexes = this.vertexes;
        const strips = this.strips;
        if (vertexes === null || strips === null) {
            return null;
        }
        /// OWN: returned to the caller
        const mesh = new TriangleMesh();
        let count = 0;
        let i: number;
        let j: number;

        for (i = 0; i < strips.length; i++) {
            const strip = strips[i] ?? null;
            if (strip !== null && strip.length > 2) {
                count += strip.length - 2;
            }
        }
        mesh.initVertexPositionsArray(vertexes.length);
        const positions = mesh.getVertexPositions()!;
        for (i = 0; i < vertexes.length; i++) {
            const position = TriangleStripMesh.nonNull(vertexes[i] ?? null).getPosition();
            positions[3 * i] = position.x();
            positions[3 * i + 1] = position.y();
            positions[3 * i + 2] = position.z();
        }
        const all = new Int32Array(3 * count);
        count = 0;
        for (i = 0; i < strips.length; i++) {
            const strip: number[] | null = strips[i] ?? null;
            for (j = 2; strip !== null && j < strip.length; j++) {
                const p0 = j % 2 === 0 ? strip[j - 2]! : strip[j - 1]!;
                const p1 = j % 2 === 0 ? strip[j - 1]! : strip[j - 2]!;
                const p2 = strip[j]!;
                if (p0 === p1 || p1 === p2 || p0 === p2) {
                    continue;
                }
                all[3 * count] = p0;
                all[3 * count + 1] = p1;
                all[3 * count + 2] = p2;
                count++;
            }
        }
        mesh.initTriangleArrays(count);
        const indexes = mesh.getTriangleIndexes()!;
        indexes.set(all.subarray(0, 3 * count), 0);
        return mesh;
    }

    /**
    @param t its first element receives the distance of the hit
    @return true if the ray hits the triangle after its origin
    */
    private static intersectTriangle(ray: Ray, v0: Vector3Dd, v1: Vector3Dd, v2: Vector3Dd, t: Float64Array): boolean {
        const e1 = v1.subtract(v0);
        const e2 = v2.subtract(v0);
        const h = ray.getDirection().crossProduct(e2);
        const a = e1.dotProduct(h);
        if (Math.abs(a) < VSDK.EPSILON) {
            return false;
        }
        const f = 1.0 / a;
        const s = ray.getOrigin().subtract(v0);
        const u = f * s.dotProduct(h);
        if (u < 0.0 || u > 1.0) {
            return false;
        }
        const q = s.crossProduct(e1);
        const v = f * ray.getDirection().dotProduct(q);
        if (v < 0.0 || u + v > 1.0) {
            return false;
        }
        const tt = f * e2.dotProduct(q);
        if (tt > VSDK.EPSILON) {
            t[0] = tt;
            return true;
        }
        return false;
    }

    /**
    The triangle that a ray hits nearest to a distance.
    @param nearT the distance: 0 to look for the first hit
    @param outT its first element receives the distance of the hit
    @param outNormal its first element receives the unit normal of the
    triangle, on the side of the triangles of exportToTriangleMesh
    @return true if the ray hits any triangle
    */
    private findTriangle(ray: Ray, nearT: number, outT: Float64Array, outNormal: (Vector3Dd | null)[]): boolean {
        const vertexes = this.vertexes;
        if (vertexes === null || this.strips === null) {
            return false;
        }
        let found = false;
        let best = 1e308;
        const t = new Float64Array([0]);

        for (const strip of this.strips) {
            for (let i = 2; strip !== null && i < strip.length; i++) {
                // The order of exportToTriangleMesh, which gives the outer side
                const isEven = i % 2 === 0;
                const i0 = isEven ? strip[i - 2]! : strip[i - 1]!;
                const i1 = isEven ? strip[i - 1]! : strip[i - 2]!;
                const i2 = strip[i]!;
                if (
                    i0 < 0 ||
                    i1 < 0 ||
                    i2 < 0 ||
                    i0 >= vertexes.length ||
                    i1 >= vertexes.length ||
                    i2 >= vertexes.length
                ) {
                    continue;
                }

                const v0 = vertexes[i0]!.getPosition();
                const v1 = vertexes[i1]!.getPosition();
                const v2 = vertexes[i2]!.getPosition();
                if (TriangleStripMesh.intersectTriangle(ray, v0, v1, v2, t) && Math.abs(t[0]! - nearT) < best) {
                    best = Math.abs(t[0]! - nearT);
                    outT[0] = t[0]!;
                    outNormal[0] = v1.subtract(v0).crossProduct(v2.subtract(v0)).normalized();
                    found = true;
                }
            }
        }
        return found;
    }

    /**
    Check the general interface contract in superclass method
    Geometry.doIntersectionFirstHit.
    Java overload `doIntersectionFirstHit(Ray inOut_Ray)` returns the ray with
    the distance of the hit, or null if there is none.
    */
    /// OWN (return): new object; the caller owns it
    public doIntersectionFirstHit(inOutRay: Ray): Ray | null;
    /// BORROW: `outHitRef`: valid during the call
    public override doIntersectionFirstHit(inRay: Ray, outHitRef: RayHit): boolean;
    /// BORROW: `outHitRef`: valid during the call
    public override doIntersectionFirstHit(inRay: Ray, outHitRef: RayHit | null): boolean;
    public override doIntersectionFirstHit(inRay: Ray, outHitRef?: RayHit | null): Ray | null | boolean {
        if (outHitRef === undefined) {
            const hit = new RayHit();
            if (this.doIntersectionFirstHit(inRay, hit)) {
                return hit.getRay();
            }
            return null;
        }
        const bestT = new Float64Array([0]);
        const bestN: (Vector3Dd | null)[] = [null];

        if (!this.findTriangle(inRay, 0, bestT, bestN)) {
            return false;
        }
        if (outHitRef !== null) {
            if (outHitRef.shouldStoreRay() || outHitRef.needsAnySurfaceData()) {
                outHitRef.setRay(inRay.withT(bestT[0]!));
            } else {
                outHitRef.setHitDistance(bestT[0]!);
            }
            if (outHitRef.needsPoint()) {
                outHitRef.setPoint(inRay.getOrigin().add(inRay.getDirection().multiply(bestT[0]!)));
            }
            if (outHitRef.needsNormal()) {
                outHitRef.setNormal(bestN[0]!);
            }
        }
        return true;
    }

    /**
    Check the general interface contract in superclass method
    Geometry.doExtraInformation.
    @param inRay
    @param inT
    @param outDataRef
    */
    /// BORROW: `outDataRef`: valid during the call
    public override doExtraInformation(inRay: Ray, inT: number, outDataRef: RayHit): void {
        if (outDataRef === null) {
            return;
        }
        outDataRef.setPoint(inRay.getOrigin().add(inRay.getDirection().multiply(inT)));
        const t = new Float64Array([0]);
        const normal: (Vector3Dd | null)[] = [null];
        if (outDataRef.needsNormal() && this.findTriangle(inRay, inT, t, normal)) {
            outDataRef.setNormal(normal[0]!);
        }
    }

    private static nonNull<T>(value: T | null): T {
        if (value === null) {
            throw new NullPointerException();
        }
        return value;
    }
}
