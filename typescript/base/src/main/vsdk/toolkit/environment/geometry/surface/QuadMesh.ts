import { Vector3Dd } from "../../../mathCore/linealAlgebra/Vector3Dd.js";
import type { GeometryBounds } from "../element/GeometryBounds.js";
import type { Ray } from "../element/Ray.js";
import { RayHit } from "../element/RayHit.js";
import { Triangle } from "../element/Triangle.js";
import { Vertex } from "../element/Vertex.js";
import { Surface } from "./Surface.js";
import { TriangleMesh } from "./TriangleMesh.js";
import { TriangleMeshGroup } from "./TriangleMeshGroup.js";
import { Double } from "../../../../../java/lang/Double.js";
import { JavaArray } from "../../../../../java/lang/JavaArray.js";
import { NullPointerException } from "../../../../../java/lang/NullPointerException.js";
import { Math as JavaMath } from "../../../../../java/lang/Math.js";

/**
This class represents a "basic" quad mesh. Its model is based in a set
of vertexes and triangles (the edges are not store explicitly, and there
can not be an edge not forming part of a quad).

As every model class or `Entity` in VSDK, this class only can represent
(store in memory) the mesh model. It doesn't provide persistence or rendering
functionality, as this could be found at `io` and `render` packages.
Nevertheles, this class will be highly coupled with both of those, so
making any change here will impact highly that code.

This class does not ensure nor impose data integrity, and this will be the
sole responsability of the cooperating utilities and applications.

Java's `double[]` / `int[]` arrays are `Float64Array` / `Int32Array` here;
element accesses go through `JavaArray`, so null arrays and out of range
indexes throw as in Java.
\todo  Document more this class (include samples and data structure diagrams)
*/
export class QuadMesh extends Surface<Ray, RayHit> {
    //= Class attributes ========================================================

    // Basic mesh data model
    private name: string = "default";

    // Consecutive triads of x/y/z point coordinates
    private vertexPositions: Float64Array | null;
    // Consecutive triads of nx/ny/nz vertex normal coordinates
    private vertexNormals: Float64Array | null;
    // Consecutive triads of nx/ny/nz vertex binormal coordinates (can be null)
    private vertexBinormals: Float64Array | null;
    // Consecutive triads of nx/ny/nz vertex tangent coordinates (can be null)
    private vertexTangents: Float64Array | null;
    // Consecutive triads of r/g/b vertex color components (can be null)
    private vertexColors: Float64Array | null;
    // Consecutive pairs of u/v vertex texture coordinates (can be null)
    private vertexUvs: Float64Array | null;

    private incidentQuadsPerVertexArray: number[][] | null;

    /// Consecutive quads of p0/p1/p2/p3 indices into the vertex arrays
    private quadIndices: Int32Array | null;

    //= Basic class management methods ==========================================

    public constructor() {
        super();
        this.vertexPositions = null;
        this.vertexNormals = null;
        this.vertexBinormals = null;
        this.vertexTangents = null;
        this.vertexColors = null;
        this.vertexUvs = null;
        this.quadIndices = null;
        this.incidentQuadsPerVertexArray = null;
    }

    public getName(): string {
        return this.name;
    }

    public getVertexAt(i: number, vertex: Vertex): void {
        vertex.setPosition(vertex.getPosition().withX(JavaArray.get(this.vertexPositions, 3 * i)));
        vertex.setPosition(vertex.getPosition().withY(JavaArray.get(this.vertexPositions, 3 * i + 1)));
        vertex.setPosition(vertex.getPosition().withZ(JavaArray.get(this.vertexPositions, 3 * i + 2)));
        if (this.vertexNormals !== null) {
            vertex.setUnnormalizedNormal(vertex.getNormal().withX(JavaArray.get(this.vertexNormals, 3 * i)));
            vertex.setUnnormalizedNormal(vertex.getNormal().withY(JavaArray.get(this.vertexNormals, 3 * i + 1)));
            vertex.setUnnormalizedNormal(vertex.getNormal().withZ(JavaArray.get(this.vertexNormals, 3 * i + 2)));
        }
        if (this.vertexBinormals !== null) {
            vertex.setBinormal(vertex.getBinormal().withX(JavaArray.get(this.vertexBinormals, 3 * i)));
            vertex.setBinormal(vertex.getBinormal().withY(JavaArray.get(this.vertexBinormals, 3 * i + 1)));
            vertex.setBinormal(vertex.getBinormal().withZ(JavaArray.get(this.vertexBinormals, 3 * i + 2)));
        }
        if (this.vertexTangents !== null) {
            vertex.setTangent(vertex.getTangent().withX(JavaArray.get(this.vertexTangents, 3 * i)));
            vertex.setTangent(vertex.getTangent().withY(JavaArray.get(this.vertexTangents, 3 * i + 1)));
            vertex.setTangent(vertex.getTangent().withZ(JavaArray.get(this.vertexTangents, 3 * i + 2)));
        }
        if (this.vertexUvs !== null) {
            vertex.setU(JavaArray.get(this.vertexUvs, 2 * i));
            vertex.setV(JavaArray.get(this.vertexUvs, 2 * i + 1));
        }
    }

    public setName(name: string): void {
        this.name = name;
    }

    public initVertexPositionsArray(n: number): void {
        this.vertexPositions = new Float64Array(n * 3);
        this.incidentQuadsPerVertexArray = [];
    }

    public initVertexColorsArray(): void {
        const n = this.getNumVertices();
        this.vertexColors = new Float64Array(n * 3);
    }

    public initVertexNormalsArray(): void {
        const n = this.getNumVertices();
        this.vertexNormals = new Float64Array(n * 3);
    }

    /**
    Texture coordinates, two per vertex.
    C++ port note: the C++ QuadMesh gives its list of coordinates, which its
    callers fill
    */
    public initVertexUvsArray(): void {
        const n = this.getNumVertices();
        this.vertexUvs = new Float64Array(n * 2);
    }

    /**
    This method provides a clear structured form of defining the mesh vertexes,
    but it is inefficient. Its use is discouraged for applications manipulating
    big meshes.
    */
    public setVertexes(vertexes: Vertex[]): void {
        let i: number;

        const n = vertexes.length;
        this.initVertexPositionsArray(n);
        this.initVertexNormalsArray();
        for (i = 0; i < n; i++) {
            const vertex = QuadMesh.nonNull(vertexes[i] ?? null);
            JavaArray.set(this.vertexPositions, 3 * i, vertex.getPosition().x());
            JavaArray.set(this.vertexPositions, 3 * i + 1, vertex.getPosition().y());
            JavaArray.set(this.vertexPositions, 3 * i + 2, vertex.getPosition().z());
            JavaArray.set(this.vertexNormals, 3 * i, vertex.getNormal().x());
            JavaArray.set(this.vertexNormals, 3 * i + 1, vertex.getNormal().y());
            JavaArray.set(this.vertexNormals, 3 * i + 2, vertex.getNormal().z());
        }
    }

    public initQuadArrays(n: number): void {
        this.quadIndices = new Int32Array(n * 4);
    }

    /**
    Given a vertex structure and an `i` position, this method copies
    the information from the structure in to the i-th vertex arrays position.
    PRE: 0 <= i < vertexPositions.length/3
    */
    public setVertexAt(i: number, vertex: Vertex): void {
        JavaArray.set(this.vertexPositions, 3 * i, vertex.getPosition().x());
        JavaArray.set(this.vertexPositions, 3 * i + 1, vertex.getPosition().y());
        JavaArray.set(this.vertexPositions, 3 * i + 2, vertex.getPosition().z());
        if (this.vertexNormals !== null) {
            JavaArray.set(this.vertexNormals, 3 * i, vertex.getNormal().x());
            JavaArray.set(this.vertexNormals, 3 * i + 1, vertex.getNormal().y());
            JavaArray.set(this.vertexNormals, 3 * i + 2, vertex.getNormal().z());
        }
        if (this.vertexBinormals !== null) {
            JavaArray.set(this.vertexBinormals, 3 * i, vertex.getBinormal().x());
            JavaArray.set(this.vertexBinormals, 3 * i + 1, vertex.getBinormal().y());
            JavaArray.set(this.vertexBinormals, 3 * i + 2, vertex.getBinormal().z());
        }
        if (this.vertexTangents !== null) {
            JavaArray.set(this.vertexTangents, 3 * i, vertex.getTangent().x());
            JavaArray.set(this.vertexTangents, 3 * i + 1, vertex.getTangent().y());
            JavaArray.set(this.vertexTangents, 3 * i + 2, vertex.getTangent().z());
        }
        if (this.vertexUvs !== null) {
            JavaArray.set(this.vertexUvs, 2 * i, vertex.getU());
            JavaArray.set(this.vertexUvs, 2 * i + 1, vertex.getV());
        }
    }

    /**
    Given a triangle structure and an `i` position, this method copies
    the information from the structure in to the i-th triangle arrays position.
    PRE: 0 <= i < vertexPositions.length/3
    */
    public setQuadAt(i: number, p0: number, p1: number, p2: number, p3: number): void {
        JavaArray.set(this.quadIndices, 4 * i, p0);
        JavaArray.set(this.quadIndices, 4 * i + 1, p1);
        JavaArray.set(this.quadIndices, 4 * i + 2, p2);
        JavaArray.set(this.quadIndices, 4 * i + 3, p3);
    }

    public getNumVertices(): number {
        if (this.vertexPositions === null) return 0;
        return Math.trunc(this.vertexPositions.length / 3);
    }

    public getNumQuads(): number {
        if (this.quadIndices === null) return 0;
        return Math.trunc(this.quadIndices.length / 4);
    }

    public getVertexPositions(): Float64Array | null {
        return this.vertexPositions;
    }

    public getVertexNormals(): Float64Array | null {
        return this.vertexNormals;
    }

    public getVertexBinormals(): Float64Array | null {
        return this.vertexBinormals;
    }

    public getVertexTangents(): Float64Array | null {
        return this.vertexTangents;
    }

    public getVertexColors(): Float64Array | null {
        return this.vertexColors;
    }

    public getVertexUvs(): Float64Array | null {
        return this.vertexUvs;
    }

    public getQuadIndices(): Int32Array | null {
        return this.quadIndices;
    }

    //= Fundamental geometry operations methods =================================

    /**
    Calculates the vertex normals: the average of the normals of the quads
    incident on each vertex. Quads with "incorrect" indexes are skipped.
    */
    public calculateNormals(): void {
        const n = this.getNumVertices();

        this.initVertexNormalsArray();
        const positions = this.vertexPositions!;
        const normals = this.vertexNormals!;
        for (let i = 0; i < this.getNumQuads(); i++) {
            const quad = Array.from(this.quadIndices!.subarray(4 * i, 4 * i + 4));
            if (quad.some((j) => j < 0 || j >= n)) {
                continue;
            }

            const p = quad.map((j) => new Vector3Dd(positions[3 * j]!, positions[3 * j + 1]!, positions[3 * j + 2]!));
            const n1 = p[1]!.subtract(p[0]!).crossProduct(p[2]!.subtract(p[0]!)).normalized();
            const n2 = p[2]!.subtract(p[0]!).crossProduct(p[3]!.subtract(p[0]!)).normalized();
            const normal = n1.add(n2).normalized();

            for (const j of quad) {
                normals[3 * j]! += normal.x();
                normals[3 * j + 1]! += normal.y();
                normals[3 * j + 2]! += normal.z();
            }
        }
        for (let i = 0; i < n; i++) {
            const normal = new Vector3Dd(normals[3 * i]!, normals[3 * i + 1]!, normals[3 * i + 2]!).normalized();
            normals[3 * i] = normal.x();
            normals[3 * i + 1] = normal.y();
            normals[3 * i + 2] = normal.z();
        }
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

        for (i = 0; i < this.getNumVertices(); i++) {
            const x = this.vertexPositions![3 * i + 0]!;
            const y = this.vertexPositions![3 * i + 1]!;
            const z = this.vertexPositions![3 * i + 2]!;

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

    /**
    Provides an object to text report convertion, optimized for human
    readability and debugging. Do not use for serialization or persistence
    purposes.
    @return a human readable representation of current QuadMesh information
    */
    public override toString(): string {
        let msg: string;
        /// OWN: released at the end of this function
        const mm = this.getMinMax();
        let p: Vector3Dd;

        msg = "- QuadMesh ------------------------------------------------------------\n";
        msg += "  - Number of quads:" + this.getNumQuads() + "\n";
        msg += "  - Number of vertexes:" + this.getNumVertices() + "\n";
        p = new Vector3Dd(mm[0]!, mm[1]!, mm[2]!);
        msg += "  - MINMAX: " + p.toString();
        p = new Vector3Dd(mm[3]!, mm[4]!, mm[5]!);
        msg += " - " + p.toString() + "\n";
        msg += "---------------------------------------------------------------------------\n";
        return msg;
    }

    /**
    Check the general interface contract in superclass method
    Geometry.doIntersectionFirstHit.
    */
    /// OWN (return): new object; the caller owns it
    public doIntersectionFirstHit(inOutRay: Ray): Ray | null;
    /// BORROW: `outHitRef`: valid during the call
    public override doIntersectionFirstHit(inRay: Ray, outHitRef: RayHit): boolean;
    /// BORROW: `outHitRef`: valid during the call
    public override doIntersectionFirstHit(inRay: Ray, outHitRef: RayHit | null): boolean;
    public override doIntersectionFirstHit(inRay: Ray, outHitRef?: RayHit | null): Ray | null | boolean {
        if (outHitRef === undefined) {
            /// OWN: released at the end of this function
            const hit = new RayHit(RayHit.DETAIL_NONE, true);
            if (this.doIntersectionFirstHit(inRay, hit)) {
                return hit.getRay();
            }
            return null;
        }
        return this.exportToTriangleMeshGroup().doIntersectionFirstHit(inRay, outHitRef);
    }

    /**
    Check the general interface contract in superclass method
    Geometry.doExtraInformation.
    */
    /// BORROW: `outDataRef`: valid during the call
    public override doExtraInformation(inRay: Ray, inT: number, outDataRef: RayHit): void {
        if ((outDataRef as RayHit | null) === null) {
            return;
        }
        this.exportToTriangleMeshGroup().doExtraInformation(inRay, inT, outDataRef);
    }

    /**
    @return INSIDE, OUTSIDE or LIMIT constant value
    */
    public override doContainmentTest(p: Vector3Dd, distanceTolerance: number): number {
        return this.exportToTriangleMeshGroup().doContainmentTest(p, distanceTolerance);
    }

    public override getBounds(result: GeometryBounds): void {
        let minX = 0,
            minY = 0,
            minZ = 0,
            maxX = 0,
            maxY = 0,
            maxZ = 0;
        let first = true;
        for (let i = 0; this.quadIndices !== null && i < this.quadIndices.length; i++) {
            const index = this.quadIndices[i]!;
            if (index < 0 || index >= this.getNumVertices()) {
                result.setIndeterminate();
                return;
            }
            const x = JavaArray.get(this.vertexPositions, 3 * index);
            const y = JavaArray.get(this.vertexPositions, 3 * index + 1);
            const z = JavaArray.get(this.vertexPositions, 3 * index + 2);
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
    Check the general interface contract in superclass method
    Geometry.getMinMax.
    @return a new 6 valued double array containing the coordinates of a min-max
    bounding box for current geometry.
    */
    /// OWN (return): new object; the caller owns it
    public override getMinMax(): number[] {
        return this.calculateMinMaxPositions();
    }

    // Todo!
    /// OWN (return): new object; the caller owns it
    public exportToTriangleMeshGroup(): TriangleMeshGroup {
        /// OWN: returned to the caller
        const group = new TriangleMeshGroup();
        const nVertices = this.getNumVertices();
        const nQuads = this.getNumQuads();
        if (nVertices <= 0 || nQuads <= 0) {
            return group;
        }

        const vertices: Vertex[] = new Array<Vertex>(nVertices);
        for (let i = 0; i < nVertices; i++) {
            const p = new Vector3Dd(
                this.vertexPositions![3 * i]!,
                this.vertexPositions![3 * i + 1]!,
                this.vertexPositions![3 * i + 2]!,
            );
            if (this.vertexNormals !== null) {
                const n = new Vector3Dd(
                    JavaArray.get(this.vertexNormals, 3 * i),
                    JavaArray.get(this.vertexNormals, 3 * i + 1),
                    JavaArray.get(this.vertexNormals, 3 * i + 2),
                );
                vertices[i] = new Vertex(p, n);
            } else {
                vertices[i] = new Vertex(p);
            }
        }

        const triangles: Triangle[] = new Array<Triangle>(nQuads * 2);
        for (let i = 0; i < nQuads; i++) {
            const p0 = this.quadIndices![4 * i]!;
            const p1 = this.quadIndices![4 * i + 1]!;
            const p2 = this.quadIndices![4 * i + 2]!;
            const p3 = this.quadIndices![4 * i + 3]!;
            triangles[2 * i] = new Triangle(p0, p1, p2);
            triangles[2 * i + 1] = new Triangle(p0, p2, p3);
        }

        const mesh = new TriangleMesh();
        mesh.setVertexes(vertices, this.vertexNormals !== null, false, false, false);
        mesh.setTriangles(triangles);
        mesh.calculateNormals();
        mesh.setName(this.name + "_triangulated");
        group.addMesh(mesh);
        return group;
    }

    private static nonNull<T>(value: T | null): T {
        if (value === null) {
            throw new NullPointerException();
        }
        return value;
    }
}
