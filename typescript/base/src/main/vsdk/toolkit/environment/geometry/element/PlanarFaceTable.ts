import { ArrayList } from "../../../../../java/util/ArrayList.js";
import type { ArrayAllocator } from "../../../common/memoryManagement/ArrayAllocator.js";
import { HeapArrayAllocator } from "../../../common/memoryManagement/HeapArrayAllocator.js";
import type { Vector3Dd } from "../../../mathCore/linealAlgebra/Vector3Dd.js";
import { PlanarFace } from "./PlanarFace.js";
import { PlanarFaceParametrization } from "./PlanarFaceParametrization.js";

/**
The flat arrays of a closed `PlanarFaceTable` (`describe`), from which
`attach` makes a table without filling it again. A structured clone value:
over shared memory, it gives a worker the table another realm filled.
*/
export type PlanarFaceTableArrays = {
    readonly values: Float64Array;
    readonly kinds: Int32Array;
    readonly runEnds: Int32Array;
};

/**
What the ray test of a `PlanarFace` reads, for many faces, in one contiguous
table of numbers: the plane and the vertices projected along the dominant
axis. `rangeHit` gives the answers of `PlanarFace.rayHit`, bit for bit, for
consecutive faces and without visiting the face objects.

Filled with `addFace`, closed with `close`, and then only read, by any number of threads. It has no
pointers, so it can be copied as it is to a buffer of a compute shader.

TypeScript adaptation: `close` moves the numbers to typed arrays, and
`describe` and `attach` (no cpp counterpart, as those of
`BinnedSahSpatialIndex`) carry them to a worker over shared memory.
*/
export class PlanarFaceTable {
    // Values per face: normal, plane constant and four projected vertices
    public static readonly STRIDE = 12;

    private static readonly PLANE_VALUES = 4;

    // Kinds of face, the tag of the switch of `rangeHit`
    private static readonly TRIANGLE_YZ = 0;
    private static readonly TRIANGLE_XZ = 1;
    private static readonly TRIANGLE_XY = 2;
    private static readonly QUADRILATERAL_YZ = 3;
    private static readonly QUADRILATERAL_XZ = 4;
    private static readonly QUADRILATERAL_XY = 5;

    // The candidate hit of `faceHit`: distance, point and parameters (cpp: a
    // local PlanarFace::RayHit; a query of a realm ends before the next one)
    private static readonly candidate = new Float64Array(4);
    private static readonly candidateParameters = new Float64Array(2);
    private static candidateSide: PlanarFace.Side = PlanarFace.Side.PARALLEL;

    private readonly addedValues: ArrayList<number>;
    private readonly addedKinds: ArrayList<number>;
    private values: Float64Array;
    private kinds: Int32Array;
    private runEnds: Int32Array; // Of the run of faces of the same kind that contains each face

    public constructor() {
        this.addedValues = new ArrayList<number>();
        this.addedKinds = new ArrayList<number>();
        this.values = new Float64Array(0);
        this.kinds = new Int32Array(0);
        this.runEnds = new Int32Array(0);
    }

    /** @return the index of the face in the table */
    public addFace(face: PlanarFace): number {
        const normal = face.getNormal();
        this.addedValues.add(normal.x());
        this.addedValues.add(normal.y());
        this.addedValues.add(normal.z());
        this.addedValues.add(face.getPlaneConstant());
        const numberOfVertices = face.getNumberOfVertices();
        const vertex = new Float64Array(2);
        for (let i = 0; i < 4; i++) {
            vertex[0] = 0.0;
            vertex[1] = 0.0;
            if (i < numberOfVertices) {
                face.projectedPosition(i, vertex, 0);
            }
            this.addedValues.add(vertex[0]!);
            this.addedValues.add(vertex[1]!);
        }
        this.addedKinds.add(
            (numberOfVertices === 3 ? PlanarFaceTable.TRIANGLE_YZ : PlanarFaceTable.QUADRILATERAL_YZ) +
                face.getDominantAxis(),
        );
        return this.addedKinds.size() - 1;
    }

    /**
    Call it after the last face: finds the runs
    @param inArrayAllocatorRef allocator of the arrays (TypeScript only)
    */
    /// BORROW: `inArrayAllocatorRef`: valid during the call
    public close(inArrayAllocatorRef: ArrayAllocator = HeapArrayAllocator.getInstance()): void {
        const n = this.addedKinds.size();
        this.values = inArrayAllocatorRef.allocateFloat64(this.addedValues.size());
        for (let i = 0; i < this.values.length; i++) {
            this.values[i] = this.addedValues.get(i);
        }
        this.kinds = inArrayAllocatorRef.allocateInt32(n);
        this.runEnds = inArrayAllocatorRef.allocateInt32(n);
        for (let i = 0; i < n; i++) {
            this.kinds[i] = this.addedKinds.get(i);
            this.runEnds[i] = n;
        }
        for (let i = n - 2; i >= 0; i--) {
            this.runEnds[i] = this.kinds[i]! === this.kinds[i + 1]! ? this.runEnds[i + 1]! : i + 1;
        }
        this.addedValues.clear();
        this.addedKinds.clear();
    }

    public getNumberOfFaces(): number {
        return this.addedKinds.size() > 0 ? this.addedKinds.size() : this.kinds.length;
    }

    /** @param index 0 to STRIDE - 1: normal, plane constant and four projected
    vertices (two values each). After `close` */
    public getValue(face: number, index: number): number {
        return this.values[PlanarFaceTable.STRIDE * face + index]!;
    }

    /** @return 0 to 2 for a triangle, 3 to 5 for a quadrilateral: the dominant
    axis (x, y, z) in each case. After `close` */
    public getKind(face: number): number {
        return this.kinds[face]!;
    }

    /** The arrays of this closed table, for `attach`, as they are: close it with a
    `SharedArrayAllocator` to share them. TypeScript only. */
    public describe(): PlanarFaceTableArrays {
        return { values: this.values, kinds: this.kinds, runEnds: this.runEnds };
    }

    /** A closed table over the arrays of `describe`. TypeScript only. */
    /// OWN (return): new object; the caller owns it
    public static attach(arrays: PlanarFaceTableArrays): PlanarFaceTable {
        /// OWN: returned to the caller
        const table = new PlanarFaceTable();
        table.values = arrays.values;
        table.kinds = arrays.kinds;
        table.runEnds = arrays.runEnds;
        return table;
    }

    /**
    Tests the faces [first, first + count) in this order: two levels of
    dispatch, one switch per run of faces of the same kind and then a loop
    without branches on the kind. The interval shrinks with every hit, so of
    several at the same distance the last one is taken.
    @param inOutBestDistance one-element input/output holder
    @param filter whether a face that is hit counts
    @param anyHit ends at the first hit
    @return the face of the accepted hit, or -1; `hitRef` is only written with one
    */
    /// BORROW: `hitRef`: output record of the caller, may be null; only written during the call
    public rangeHit(
        first: number,
        count: number,
        origin: Vector3Dd,
        direction: Vector3Dd,
        acceptFront: boolean,
        acceptBack: boolean,
        minimumDistance: number,
        inOutBestDistance: number[],
        anyHit: boolean,
        filter: PlanarFaceTable.Filter,
        hitRef: PlanarFace.RayHit,
    ): number {
        let found = -1;
        const end = first + count;
        for (let i = first; i < end && !(anyHit && found >= 0);) {
            const runEnd = this.runEnds[i]! < end ? this.runEnds[i]! : end;
            // cpp: a switch to the instance of runHit of the kind; here the
            // kind is an argument, constant in the loop of the run
            const face = this.runHit(
                this.kinds[i]!,
                i,
                runEnd,
                origin,
                direction,
                acceptFront,
                acceptBack,
                minimumDistance,
                inOutBestDistance,
                anyHit,
                filter,
                hitRef,
            );
            found = face >= 0 ? face : found;
            i = runEnd;
        }
        return found;
    }

    /// BORROW: `hitRef`: valid during the call
    private runHit(
        kind: number,
        first: number,
        end: number,
        origin: Vector3Dd,
        direction: Vector3Dd,
        acceptFront: boolean,
        acceptBack: boolean,
        minimumDistance: number,
        inOutBestDistance: number[],
        anyHit: boolean,
        filter: PlanarFaceTable.Filter,
        hitRef: PlanarFace.RayHit,
    ): number {
        const candidate = PlanarFaceTable.candidate;
        const uv = PlanarFaceTable.candidateParameters;
        const ox = origin.x();
        const oy = origin.y();
        const oz = origin.z();
        const dx = direction.x();
        const dy = direction.y();
        const dz = direction.z();
        let found = -1;
        for (let i = first, value = PlanarFaceTable.STRIDE * first; i < end; i++, value += PlanarFaceTable.STRIDE) {
            if (
                PlanarFaceTable.faceHit(
                    kind,
                    this.values,
                    value,
                    ox,
                    oy,
                    oz,
                    dx,
                    dy,
                    dz,
                    acceptFront,
                    acceptBack,
                    minimumDistance,
                    inOutBestDistance[0]!,
                ) &&
                filter.accepts(i)
            ) {
                found = i;
                hitRef.setSide(PlanarFaceTable.candidateSide);
                hitRef.setDistance(candidate[0]!);
                hitRef.setPoint(candidate[1]!, candidate[2]!, candidate[3]!);
                hitRef.setParameters(uv[0]!, uv[1]!);
                inOutBestDistance[0] = candidate[0]!;
                if (anyHit) {
                    break;
                }
            }
        }
        return found;
    }

    private static faceHit(
        kind: number,
        values: Float64Array,
        value: number,
        ox: number,
        oy: number,
        oz: number,
        dx: number,
        dy: number,
        dz: number,
        acceptFront: boolean,
        acceptBack: boolean,
        minimumDistance: number,
        maximumDistance: number,
    ): boolean {
        const normalDotDirection = values[value]! * dx + values[value + 1]! * dy + values[value + 2]! * dz;
        const back = normalDotDirection > PlanarFaceParametrization.EPSILON;
        const front = normalDotDirection < -PlanarFaceParametrization.EPSILON;
        if (!((back && acceptBack) || (front && acceptFront))) {
            return false;
        }
        const distance =
            -(values[value]! * ox + values[value + 1]! * oy + values[value + 2]! * oz + values[value + 3]!) /
            normalDotDirection;
        if (distance > maximumDistance || distance < minimumDistance) {
            return false;
        }
        const x = ox + distance * dx;
        const y = oy + distance * dy;
        const z = oz + distance * dz;
        const isTriangle = kind < PlanarFaceTable.QUADRILATERAL_YZ;
        const a = kind === PlanarFaceTable.TRIANGLE_YZ || kind === PlanarFaceTable.QUADRILATERAL_YZ ? y : x;
        const b = kind === PlanarFaceTable.TRIANGLE_XY || kind === PlanarFaceTable.QUADRILATERAL_XY ? y : z;
        const uv = PlanarFaceTable.candidateParameters;
        if (
            !(isTriangle
                ? PlanarFaceParametrization.triangle(a, b, values, value + PlanarFaceTable.PLANE_VALUES, uv)
                : PlanarFaceParametrization.quadrilateral(a, b, values, value + PlanarFaceTable.PLANE_VALUES, uv))
        ) {
            return false;
        }
        const candidate = PlanarFaceTable.candidate;
        PlanarFaceTable.candidateSide = back ? PlanarFace.Side.BACK : PlanarFace.Side.FRONT;
        candidate[0] = distance;
        candidate[1] = x;
        candidate[2] = y;
        candidate[3] = z;
        return true;
    }
}

export namespace PlanarFaceTable {
    /** Whether a face that is hit counts (cpp: a function object). It does not
    query the table */
    export interface Filter {
        accepts(face: number): boolean;
    }
}
