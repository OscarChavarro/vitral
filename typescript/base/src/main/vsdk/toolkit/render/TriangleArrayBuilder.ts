import { Vector3Dd } from "../mathCore/linealAlgebra/Vector3Dd.js";

/// Smallest length or radius taken as non zero
const EPSILON = 1e-12;

/**
Port of `TriangleArrayBuilder.TriangleArrays`: the vertex arrays of the
triangles of a builder; three consecutive vertices make a triangle,
counterclockwise seen from the side the normals point to.
*/
class TriangleArrayBuilderTriangleArrays {
    public constructor(
        private readonly positions: Float32Array,
        private readonly normals: Float32Array,
        private readonly uvs: Float32Array,
        private readonly tangents: Float32Array | null,
        private readonly biNormals: Float32Array | null,
        private readonly frontVertexCount: number,
        private readonly characteristicSize: number,
    ) {}

    /** @return x, y, z of each vertex */
    public getPositions(): Float32Array {
        return this.positions;
    }

    /** @return unit normal of each vertex */
    public getNormals(): Float32Array {
        return this.normals;
    }

    /** @return u, v of each vertex */
    public getUvs(): Float32Array {
        return this.uvs;
    }

    /** @return tangent of each vertex, or null if not built */
    public getTangents(): Float32Array | null {
        return this.tangents;
    }

    /** @return binormal of each vertex, or null if not built */
    public getBiNormals(): Float32Array | null {
        return this.biNormals;
    }

    public getVertexCount(): number {
        return Math.trunc(this.positions.length / 3);
    }

    /**
    @return number of vertices of the sides the geometry defines; the rest
    (if any) are the back sides added to see open surfaces from both sides
    */
    public getFrontVertexCount(): number {
        return this.frontVertexCount;
    }

    /** @return approximate size of the mesh */
    public getCharacteristicSize(): number {
        return this.characteristicSize;
    }
}

/**
Port of `vsdk.toolkit.render.TriangleArrayBuilder`.

Accumulates the triangles of a tessellated surface, for presentation, and
builds the vertex arrays every renderer uploads (`buildArrays`): positions,
normals and texture coordinates and, when asked for (the shader pipelines,
for bump mapping), tangents and binormals derived from the normal of each
vertex.

The adapters build their meshes from the arrays (`WebGLMeshBuilder`). The
builder can be built more than once, and more triangles can be added between
builds. Each vertex is kept as the floats Java keeps in a `float[]`.
*/
export class TriangleArrayBuilder {
    private readonly vertices: Float32Array[] = [];
    private readonly characteristicSize: number;
    private readonly withTangentFrames: boolean;
    private doubleSided = false;

    /**
    @param characteristicSize approximate size of the mesh (see
    `characteristicSize(minmax)`)
    @param withTangentFrames true to build the tangents and binormals
    */
    public constructor(characteristicSize: number, withTangentFrames: boolean) {
        this.characteristicSize = characteristicSize;
        this.withTangentFrames = withTangentFrames;
    }

    /**
    @param minmaxRef bounding box as given by `Geometry.getMinMax()`, or null
    @return the longest side of the box (1 if there is no box), to be used as
    the characteristic size of a mesh
    */
    /// BORROW: `minmaxRef`: valid during the call
    public static characteristicSize(minmaxRef: ArrayLike<number> | null): number {
        let size = 1.0;
        if (minmaxRef !== null && minmaxRef.length >= 6) {
            size = Math.max(
                Math.abs(minmaxRef[3]! - minmaxRef[0]!),
                Math.max(Math.abs(minmaxRef[4]! - minmaxRef[1]!), Math.abs(minmaxRef[5]! - minmaxRef[2]!)),
            );
        }
        return size;
    }

    /**
    Adds one triangle; vertices are given counterclockwise seen from the side
    the normals point to.
    */
    public addTriangle(
        p0: Vector3Dd,
        n0: Vector3Dd,
        u0: number,
        v0: number,
        p1: Vector3Dd,
        n1: Vector3Dd,
        u1: number,
        v1: number,
        p2: Vector3Dd,
        n2: Vector3Dd,
        u2: number,
        v2: number,
    ): void {
        this.addVertex(p0, n0, u0, v0);
        this.addVertex(p1, n1, u1, v1);
        this.addVertex(p2, n2, u2, v2);
    }

    /**
    Adds a quad as two triangles; vertices are given counterclockwise seen
    from the side the normals point to.
    */
    public addQuad(
        p0: Vector3Dd,
        n0: Vector3Dd,
        u0: number,
        v0: number,
        p1: Vector3Dd,
        n1: Vector3Dd,
        u1: number,
        v1: number,
        p2: Vector3Dd,
        n2: Vector3Dd,
        u2: number,
        v2: number,
        p3: Vector3Dd,
        n3: Vector3Dd,
        u3: number,
        v3: number,
    ): void {
        this.addTriangle(p0, n0, u0, v0, p1, n1, u1, v1, p2, n2, u2, v2);
        this.addTriangle(p0, n0, u0, v0, p2, n2, u2, v2, p3, n3, u3, v3);
    }

    /**
    Adds the side of a frustum of cone around the Z axis, from the ring
    (z0, r0) to the ring (z1, r1). A ring of zero radius is an apex, joined
    to the other ring with one triangle per slice; nothing is added for a
    profile of zero length or with both radii zero.
    */
    public addFrustum(z0: number, r0: number, z1: number, r1: number, slices: number): void {
        const dz = z1 - z0;
        const dr = r0 - r1;
        const normalLength = Math.sqrt(dz * dz + dr * dr);

        if (normalLength < EPSILON || (r0 < EPSILON && r1 < EPSILON)) {
            return;
        }
        const nz = dr / normalLength;
        const nr = dz / normalLength;

        for (let i = 0; i < slices; i++) {
            const a0 = (2 * Math.PI * i) / slices;
            const a1 = (2 * Math.PI * (i + 1)) / slices;
            const c0 = Math.cos(a0);
            const s0 = Math.sin(a0);
            const c1 = Math.cos(a1);
            const s1 = Math.sin(a1);
            const n0 = new Vector3Dd(nr * c0, nr * s0, nz);
            const n1 = new Vector3Dd(nr * c1, nr * s1, nz);
            const u0 = i / slices;
            const u1 = (i + 1) / slices;

            if (r1 < EPSILON) {
                const apex = new Vector3Dd(0, 0, z1);
                const nApex = new Vector3Dd(nr * Math.cos((a0 + a1) / 2), nr * Math.sin((a0 + a1) / 2), nz);
                this.addTriangle(
                    new Vector3Dd(r0 * c0, r0 * s0, z0),
                    n0,
                    u0,
                    0,
                    new Vector3Dd(r0 * c1, r0 * s1, z0),
                    n1,
                    u1,
                    0,
                    apex,
                    nApex,
                    (u0 + u1) / 2,
                    1,
                );
            } else if (r0 < EPSILON) {
                const apex = new Vector3Dd(0, 0, z0);
                const nApex = new Vector3Dd(nr * Math.cos((a0 + a1) / 2), nr * Math.sin((a0 + a1) / 2), nz);
                this.addTriangle(
                    apex,
                    nApex,
                    (u0 + u1) / 2,
                    0,
                    new Vector3Dd(r1 * c1, r1 * s1, z1),
                    n1,
                    u1,
                    1,
                    new Vector3Dd(r1 * c0, r1 * s0, z1),
                    n0,
                    u0,
                    1,
                );
            } else {
                this.addQuad(
                    new Vector3Dd(r0 * c0, r0 * s0, z0),
                    n0,
                    u0,
                    0,
                    new Vector3Dd(r0 * c1, r0 * s1, z0),
                    n1,
                    u1,
                    0,
                    new Vector3Dd(r1 * c1, r1 * s1, z1),
                    n1,
                    u1,
                    1,
                    new Vector3Dd(r1 * c0, r1 * s0, z1),
                    n0,
                    u0,
                    1,
                );
            }
        }
    }

    /**
    Adds a flat ring (or disk, when the inner radius is zero) perpendicular
    to the Z axis. Nothing is added for a ring of zero area.
    */
    public addDisk(z: number, innerRadius: number, outerRadius: number, facingUp: boolean, slices: number): void {
        if (outerRadius <= innerRadius || outerRadius < EPSILON) {
            return;
        }
        const n = new Vector3Dd(0, 0, facingUp ? 1 : -1);

        for (let i = 0; i < slices; i++) {
            const a0 = (2 * Math.PI * i) / slices;
            const a1 = (2 * Math.PI * (i + 1)) / slices;
            const c0 = Math.cos(a0);
            const s0 = Math.sin(a0);
            const c1 = Math.cos(a1);
            const s1 = Math.sin(a1);
            const o0 = new Vector3Dd(outerRadius * c0, outerRadius * s0, z);
            const o1 = new Vector3Dd(outerRadius * c1, outerRadius * s1, z);
            const uo0 = 0.5 + 0.5 * c0;
            const vo0 = 0.5 + 0.5 * s0;
            const uo1 = 0.5 + 0.5 * c1;
            const vo1 = 0.5 + 0.5 * s1;

            if (innerRadius < EPSILON) {
                const center = new Vector3Dd(0, 0, z);
                if (facingUp) {
                    this.addTriangle(center, n, 0.5, 0.5, o0, n, uo0, vo0, o1, n, uo1, vo1);
                } else {
                    this.addTriangle(center, n, 0.5, 0.5, o1, n, uo1, vo1, o0, n, uo0, vo0);
                }
            } else {
                const i0 = new Vector3Dd(innerRadius * c0, innerRadius * s0, z);
                const i1 = new Vector3Dd(innerRadius * c1, innerRadius * s1, z);
                if (facingUp) {
                    this.addQuad(i0, n, 0.5, 0.5, o0, n, uo0, vo0, o1, n, uo1, vo1, i1, n, 0.5, 0.5);
                } else {
                    this.addQuad(i0, n, 0.5, 0.5, i1, n, 0.5, 0.5, o1, n, uo1, vo1, o0, n, uo0, vo0);
                }
            }
        }
    }

    /**
    Makes the built arrays visible from both sides, as needed by open
    surfaces (i.e. a patch or a height field): each triangle gets a back side
    copy with the opposite winding and vectors.
    */
    public setDoubleSided(doubleSided: boolean): void {
        this.doubleSided = doubleSided;
    }

    /**
    @return the arrays of the triangles added (and their back sides, if
    double sided)
    */
    public buildArrays(): TriangleArrayBuilder.TriangleArrays {
        const all: Float32Array[] = this.vertices.slice();
        const frontCount = this.vertices.length;

        if (this.doubleSided) {
            TriangleArrayBuilder.addBackSides(all, frontCount);
        }

        const count = all.length;
        const positions = new Float32Array(count * 3);
        const normals = new Float32Array(count * 3);
        const uvs = new Float32Array(count * 2);
        const tangents = this.withTangentFrames ? new Float32Array(count * 3) : null;
        const biNormals = this.withTangentFrames ? new Float32Array(count * 3) : null;

        for (let i = 0; i < count; i++) {
            /// BORROW: element of `all`; valid in this function
            const vRef = all[i]!;

            positions.set(vRef.subarray(0, 3), i * 3);
            normals.set(vRef.subarray(3, 6), i * 3);
            uvs.set(vRef.subarray(6, 8), i * 2);
            if (tangents !== null && biNormals !== null) {
                tangents.set(vRef.subarray(8, 11), i * 3);
                biNormals.set(vRef.subarray(11, 14), i * 3);
            }
        }
        return new TriangleArrayBuilder.TriangleArrays(
            positions,
            normals,
            uvs,
            tangents,
            biNormals,
            frontCount,
            this.characteristicSize,
        );
    }

    /**
    Keeps a vertex: x y z, nx ny nz, u v and, with tangent frames,
    tx ty tz, bx by bz.
    */
    private addVertex(p: Vector3Dd, n: Vector3Dd, u: number, v: number): void {
        const normal = n.normalized();

        if (!this.withTangentFrames) {
            this.vertices.push(Float32Array.of(p.x(), p.y(), p.z(), normal.x(), normal.y(), normal.z(), u, v));
            return;
        }
        const reference = Math.abs(normal.z()) < 0.9 ? new Vector3Dd(0, 0, 1) : new Vector3Dd(1, 0, 0);
        const tangent = reference.crossProduct(normal).normalized();
        const binormal = normal.crossProduct(tangent).normalized();

        this.vertices.push(
            Float32Array.of(
                p.x(),
                p.y(),
                p.z(),
                normal.x(),
                normal.y(),
                normal.z(),
                u,
                v,
                tangent.x(),
                tangent.y(),
                tangent.z(),
                binormal.x(),
                binormal.y(),
                binormal.z(),
            ),
        );
    }

    /**
    Appends a back side copy of the first triangles: vertices in reverse
    order and all vectors (normal and, if any, tangent and binormal) negated.
    */
    private static addBackSides(all: Float32Array[], frontCount: number): void {
        for (let t = 0; t + 2 < frontCount; t += 3) {
            for (let k = 2; k >= 0; k--) {
                const v = all[t + k]!.slice();

                for (let c = 3; c < 6; c++) {
                    v[c] = -v[c]!;
                }
                for (let c = 8; c < v.length; c++) {
                    v[c] = -v[c]!;
                }
                all.push(v);
            }
        }
    }
}

export namespace TriangleArrayBuilder {
    export const TriangleArrays = TriangleArrayBuilderTriangleArrays;
    export type TriangleArrays = TriangleArrayBuilderTriangleArrays;
}
