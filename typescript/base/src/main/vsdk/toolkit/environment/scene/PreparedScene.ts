import { ArrayList } from "../../../../java/util/ArrayList.js";
import type { ArrayAllocator } from "../../common/memoryManagement/ArrayAllocator.js";
import { HeapArrayAllocator } from "../../common/memoryManagement/HeapArrayAllocator.js";
import { BinnedSahHierarchy } from "../geometry/boundingVolumeHierarchy/BinnedSahHierarchy.js";
import {
    BinnedSahSpatialIndex,
    type BinnedSahSpatialIndexArrays,
} from "../geometry/spatialIndex/BinnedSahSpatialIndex.js";
import { GridSpatialIndex } from "../geometry/spatialIndex/GridSpatialIndex.js";
import { SpatialGroupTree } from "../geometry/spatialIndex/SpatialGroupTree.js";
import type { SpatialIndex } from "../geometry/spatialIndex/SpatialIndex.js";
import { SceneIndexMethod } from "./SceneIndexMethod.js";

/**
The flat arrays of a `PreparedScene` with a WALD2007_BINNED_SAH index
(`describe`), from which `attach` makes the scene without building its index
again. A structured clone value: over shared memory, it gives a worker the
scene another realm prepared.
*/
export type PreparedSceneArrays = {
    readonly bounds: Float64Array;
    readonly bounded: Uint8Array;
    readonly types: Int32Array;
    readonly firstMaterialIndices: Int32Array;
    readonly runEnds: Int32Array;
    readonly index: BinnedSahSpatialIndexArrays;
};

/**
The geometric side of a scene, baked for ray queries (`SceneRayQuery`) and
independent of the raytracer that asks them: a flat table of primitives and
the spatial index over them.

A primitive is whatever the integrator tests at once: a body of a
`SimpleScene`, a traceable object of a POV scene, a RenderPark patch. Its row
has a type tag (chosen by the integrator), its bounds and the first of its
material indices. A material index is opaque: this class only hands it back,
and each integrator resolves it in its own table. The exact ray test of a
primitive belongs to the integrator too (`PrimitiveRayTest`), with its
arithmetic and tolerances.

The rows hold numbers only, with no pointers, so they can be copied as they
are to a buffer of a compute shader.

Filled with `addPrimitive` and closed with `buildIndex`; from then on it is
only read, by any number of threads. Primitives keep the order in which they
were added, which is the order of the BRUTE_FORCE index.

TypeScript adaptation: the tables are typed arrays, that grow while the scene
is filled and get their size, from the given allocator, when the index is
built; `describe` and `attach` (no cpp counterpart, as those of
`BinnedSahSpatialIndex`) carry a scene to a worker over shared memory.
*/
export class PreparedScene {
    private numberOfPrimitives: number;
    private bounds: Float64Array; // Six values per primitive
    private bounded: Uint8Array;
    private types: Int32Array;
    private firstMaterialIndices: Int32Array;
    private indexMethod: SceneIndexMethod;
    /// OWN: part of this object until `PreparedScene.buildGridIndex` or `PreparedScene.buildIndex`
    private index: SpatialIndex | null; // Null for BRUTE_FORCE, which needs none
    private readonly unboundedPrimitives: ArrayList<number>; // Out of a VOXEL_GRID: tested first

    private runEnds: Int32Array; // Of the run of primitives of one type that contains each position

    public constructor() {
        this.numberOfPrimitives = 0;
        this.bounds = new Float64Array(0);
        this.bounded = new Uint8Array(0);
        this.types = new Int32Array(0);
        this.firstMaterialIndices = new Int32Array(0);
        this.indexMethod = SceneIndexMethod.BRUTE_FORCE;
        this.index = null;
        this.unboundedPrimitives = new ArrayList<number>();
        this.runEnds = new Int32Array(0);
    }

    /** Gives the tables room for `capacity` primitives (TypeScript only) */
    /// BORROW: `inArrayAllocatorRef`: valid during the call
    private resizeTables(capacity: number, inArrayAllocatorRef: ArrayAllocator): void {
        const n = this.numberOfPrimitives;
        const newBounds = inArrayAllocatorRef.allocateFloat64(6 * capacity);
        newBounds.set(this.bounds.subarray(0, 6 * n));
        this.bounds = newBounds;
        const newBounded = inArrayAllocatorRef.allocateUint8(capacity);
        newBounded.set(this.bounded.subarray(0, n));
        this.bounded = newBounded;
        const newTypes = inArrayAllocatorRef.allocateInt32(capacity);
        newTypes.set(this.types.subarray(0, n));
        this.types = newTypes;
        const newFirstMaterialIndices = inArrayAllocatorRef.allocateInt32(capacity);
        newFirstMaterialIndices.set(this.firstMaterialIndices.subarray(0, n));
        this.firstMaterialIndices = newFirstMaterialIndices;
    }

    /**
    @param type tag of the integrator for the kind of primitive
    @param boxRef minimum x, y, z and maximum x, y, z of a box that contains
    every hit the exact test may accept, or null when it is not bounded
    @param firstMaterialIndex material index of the primitive, or the first
    one when it has several
    @return the index of the primitive
    */
    /// BORROW: `boxRef`: valid during the call
    public addPrimitive(type: number, boxRef: ArrayLike<number> | null, firstMaterialIndex: number): number {
        const primitive = this.numberOfPrimitives;
        if (primitive >= this.types.length) {
            this.resizeTables(Math.max(16, 2 * primitive), HeapArrayAllocator.getInstance());
        }
        for (let i = 0; i < 6; i++) {
            this.bounds[6 * primitive + i] = boxRef !== null ? boxRef[i]! : 0.0;
        }
        this.bounded[primitive] = boxRef !== null ? 1 : 0;
        this.types[primitive] = type;
        this.firstMaterialIndices[primitive] = firstMaterialIndex;
        this.numberOfPrimitives++;
        return primitive;
    }

    /**
    The order in which the primitives lie in the ranges of
    `SceneRayQuery.closestHitInRanges`: that of the leaves of the hierarchy,
    then the unbounded ones; without a hierarchy, the order of the scene.
    Tables that are read by ranges are filled in this order.
    */
    public getPrimitiveAt(position: number): number {
        if (this.indexMethod !== SceneIndexMethod.WALD2007_BINNED_SAH) {
            return position;
        }
        const order = (this.index as BinnedSahSpatialIndex).getHierarchy().getPrimitiveOrder();
        const bounded = order.length;
        return position < bounded ? order[position]! : this.unboundedPrimitives.get(position - bounded);
    }

    private collectUnboundedPrimitives(): void {
        this.unboundedPrimitives.clear();
        for (let i = 0; i < this.getNumberOfPrimitives(); i++) {
            if (!this.isBounded(i)) {
                this.unboundedPrimitives.add(i);
            }
        }
    }

    /// BORROW: `inArrayAllocatorRef`: valid during the call
    private collectRuns(inArrayAllocatorRef: ArrayAllocator): void {
        const n = this.getNumberOfPrimitives();
        this.runEnds = inArrayAllocatorRef.allocateInt32(n);
        for (let i = 0; i < n; i++) {
            this.runEnds[i] = n;
        }
        for (let i = n - 2; i >= 0; i--) {
            const sameType = this.getType(this.getPrimitiveAt(i)) === this.getType(this.getPrimitiveAt(i + 1));
            this.runEnds[i] = sameType ? this.runEnds[i + 1]! : i + 1;
        }
    }

    /** The boxes as the list the indexes are built from (TypeScript only) */
    private boundsList(): ArrayList<number> {
        const list = new ArrayList<number>(6 * this.numberOfPrimitives);
        for (let i = 0; i < 6 * this.numberOfPrimitives; i++) {
            list.add(this.bounds[i]!);
        }
        return list;
    }

    /**
    Builds the index that prunes the queries; call it once, at the end
    @param inArrayAllocatorRef allocator of the tables and of the arrays of a
    WALD2007_BINNED_SAH index (TypeScript only)
    */
    /// BORROW: `inArrayAllocatorRef`: kept by the new index; must outlive it
    public buildIndex(
        method: SceneIndexMethod,
        inArrayAllocatorRef: ArrayAllocator = HeapArrayAllocator.getInstance(),
    ): void {
        this.index = null;
        this.indexMethod = method;
        this.resizeTables(this.numberOfPrimitives, inArrayAllocatorRef);
        this.collectUnboundedPrimitives();
        if (method === SceneIndexMethod.BRUTE_FORCE) {
            this.collectRuns(inArrayAllocatorRef);
            return;
        }
        if (method === SceneIndexMethod.WALD2007_BINNED_SAH) {
            this.index = new BinnedSahSpatialIndex(
                this.boundsList(),
                this.unboundedPrimitives,
                BinnedSahHierarchy.DEFAULT_MAXIMUM_LEAF_SIZE,
                inArrayAllocatorRef,
            );
            this.collectRuns(inArrayAllocatorRef);
            return;
        }

        // One group with all the bounded primitives
        const box: number[] = [0, 0, 0, 0, 0, 0];
        let empty = true;
        for (let i = 0; i < this.getNumberOfPrimitives(); i++) {
            for (let k = 0; this.isBounded(i) && k < 6; k++) {
                const value = this.bounds[6 * i + k]!;
                if (empty || (k < 3 ? value < box[k]! : value > box[k]!)) {
                    box[k] = value;
                }
            }
            empty = empty && !this.isBounded(i);
        }
        const groups = new SpatialGroupTree(this.boundsList(), box);
        for (let i = 0; i < this.getNumberOfPrimitives(); i++) {
            if (this.isBounded(i)) {
                groups.addPrimitive(0, i);
            }
        }
        this.index = new GridSpatialIndex(groups);
        this.collectRuns(inArrayAllocatorRef);
    }

    /**
    Builds a VOXEL_GRID that follows the groups of a scene hierarchy. The tree
    has its own boxes of the primitives, with the same indices; the primitives
    that are not in it are not found.
    */
    public buildGridIndex(groups: SpatialGroupTree): void {
        this.indexMethod = SceneIndexMethod.VOXEL_GRID;
        this.resizeTables(this.numberOfPrimitives, HeapArrayAllocator.getInstance());
        this.collectUnboundedPrimitives();
        this.index = new GridSpatialIndex(groups);
        this.collectRuns(HeapArrayAllocator.getInstance());
    }

    /**
    The flat arrays of this scene, for `attach`, or null when its index is
    not a WALD2007_BINNED_SAH one. Arrays already in shared memory (a scene
    built with a `SharedArrayAllocator`) are given as they are. TypeScript
    only.
    @param inArrayAllocatorRef allocator of the copies the index makes
    (`BinnedSahSpatialIndex.describe`)
    */
    /// BORROW: `inArrayAllocatorRef`: valid during the call
    public describe(inArrayAllocatorRef: ArrayAllocator): PreparedSceneArrays | null {
        if (!(this.index instanceof BinnedSahSpatialIndex)) {
            return null;
        }
        return {
            bounds: this.bounds,
            bounded: this.bounded,
            types: this.types,
            firstMaterialIndices: this.firstMaterialIndices,
            runEnds: this.runEnds,
            index: this.index.describe(inArrayAllocatorRef),
        };
    }

    /** A scene over the arrays of `describe`: the same queries as the
    described one. TypeScript only. */
    public static attach(arrays: PreparedSceneArrays): PreparedScene {
        const scene = new PreparedScene();
        scene.numberOfPrimitives = arrays.types.length;
        scene.bounds = arrays.bounds;
        scene.bounded = arrays.bounded;
        scene.types = arrays.types;
        scene.firstMaterialIndices = arrays.firstMaterialIndices;
        scene.runEnds = arrays.runEnds;
        scene.indexMethod = SceneIndexMethod.WALD2007_BINNED_SAH;
        scene.index = BinnedSahSpatialIndex.attach(arrays.index);
        scene.collectUnboundedPrimitives();
        return scene;
    }

    public getNumberOfPrimitives(): number {
        return this.numberOfPrimitives;
    }

    public getType(primitive: number): number {
        return this.types[primitive]!;
    }

    public getFirstMaterialIndex(primitive: number): number {
        return this.firstMaterialIndices[primitive]!;
    }

    public isBounded(primitive: number): boolean {
        return this.bounded[primitive] !== 0;
    }

    /** @return the six values of the box; zeros when it is not bounded */
    /// OWN (return): new array; the caller owns it
    public getBounds(primitive: number): Float64Array {
        return this.bounds.subarray(6 * primitive, 6 * primitive + 6);
    }

    public getIndexMethod(): SceneIndexMethod {
        return this.indexMethod;
    }

    /// BORROW (return): attribute `index`
    public getIndex(): SpatialIndex | null {
        return this.index;
    }

    /**
    @return the end of the run of consecutive positions, of primitives of the
    same type, that contains this one: a range test switches on the type once
    per run
    */
    public getRunEnd(position: number): number {
        return this.runEnds[position]!;
    }

    public getUnboundedPrimitives(): ArrayList<number> {
        return this.unboundedPrimitives;
    }

    /** @return the size its `SpatialIndexWorkspace` needs */
    public getWorkspaceSize(): number {
        return this.index !== null ? this.index.getWorkspaceSize() : 0;
    }
}
