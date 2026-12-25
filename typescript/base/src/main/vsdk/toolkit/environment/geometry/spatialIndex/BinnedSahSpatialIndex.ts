//= References:                                                             =
//= [WALD2007] Wald, Ingo. "On fast Construction of SAH-based Bounding      =
//=     Volume Hierarchies". Proceedings of the 2007 IEEE Symposium on      =
//=     Interactive Ray Tracing, 2007, pp. 33-40.                           =

import { ArrayList } from "../../../../../java/util/ArrayList.js";
import type { ArrayAllocator } from "../../../common/memoryManagement/ArrayAllocator.js";
import { HeapArrayAllocator } from "../../../common/memoryManagement/HeapArrayAllocator.js";
import { BinnedSahHierarchy } from "../boundingVolumeHierarchy/BinnedSahHierarchy.js";
import { BinnedSahTraversal } from "../boundingVolumeHierarchy/BinnedSahTraversal.js";
import { BinnedSahTraversalWorkspace } from "../boundingVolumeHierarchy/BinnedSahTraversalWorkspace.js";
import type { BinnedSahStoppingLeafVisitor } from "../boundingVolumeHierarchy/BinnedSahStoppingLeafVisitor.js";
import type { Ray } from "../element/Ray.js";
import type { PrimitiveRayTest } from "./PrimitiveRayTest.js";
import { SpatialIndex } from "./SpatialIndex.js";
import type { SpatialIndexWorkspace } from "./SpatialIndexWorkspace.js";
import { SpatialQueryMode } from "./SpatialQueryMode.js";
import { SpatialQueryResult } from "./SpatialQueryResult.js";

/** Leaf visitor of one query: runs the caller's exact test */
class _BinnedSahQueryVisitor<Test extends PrimitiveRayTest>
    implements BinnedSahStoppingLeafVisitor, BinnedSahTraversal.LeafVisitor
{
    private readonly test: Test;
    private readonly minimumT: number;
    private readonly anyHit: boolean;
    private result: SpatialQueryResult;
    private tests: number;
    private readonly hitT: number[] = [0];

    public constructor(inTest: Test, inMinimumT: number, inAnyHit: boolean) {
        this.test = inTest;
        this.minimumT = inMinimumT;
        this.anyHit = inAnyHit;
        this.result = new SpatialQueryResult();
        this.tests = 0;
    }

    public visit(primitive: number, inOutBestT: number[]): boolean {
        this.tests++;
        if (this.test.test(primitive, this.minimumT, inOutBestT[0]!, this.hitT)) {
            inOutBestT[0] = this.hitT[0]!;
            this.result = new SpatialQueryResult(primitive, this.hitT[0]!);
            return this.anyHit;
        }
        return false;
    }

    /// BORROW: `orderRef`: primitive order array of the hierarchy; valid during the call
    public visitLeaf(
        orderRef: Int32Array,
        first: number,
        count: number,
        inOutBestT: number[],
        entryTests: number[],
    ): boolean {
        return BinnedSahTraversal.visitPrimitives(this, orderRef, first, count, inOutBestT, entryTests);
    }

    public getResult(): SpatialQueryResult {
        return this.result;
    }

    public getTests(): number {
        return this.tests;
    }
}

/** Leaf visitor of one query by ranges: the test receives the positions of the leaf */
class _BinnedSahRangeVisitor<RangeTest extends BinnedSahSpatialIndex.RangeTest>
    implements BinnedSahTraversal.LeafVisitor
{
    private readonly test: RangeTest;
    private readonly minimumT: number;
    private readonly anyHit: boolean;
    private found: boolean;
    private readonly position: number[] = [-1];

    public constructor(inTest: RangeTest, inMinimumT: number, inAnyHit: boolean) {
        this.test = inTest;
        this.minimumT = inMinimumT;
        this.anyHit = inAnyHit;
        this.found = false;
    }

    public visitLeaf(
        _order: Int32Array | null,
        first: number,
        count: number,
        inOutBestT: number[],
        entryTests: number[],
    ): boolean {
        entryTests[0] = entryTests[0]! + count;
        if (this.test.testRange(first, count, this.minimumT, inOutBestT, this.anyHit, this.position)) {
            this.found = true;
            return this.anyHit;
        }
        return false;
    }

    public hasHit(): boolean {
        return this.found;
    }

    public getPosition(): number {
        return this.position[0]!;
    }
}

/**
The flat arrays of a built `BinnedSahSpatialIndex` (`describe`), from which
`attach` makes an index without building it again: the arrays of its
hierarchy (see `BinnedSahHierarchy.attach`), the unbounded flag of every
primitive and the unbounded primitives in their list order. A structured
clone value: over shared memory, it gives a worker the index another realm
built.
*/
export type BinnedSahSpatialIndexArrays = {
    readonly numberOfPrimitives: number;
    readonly nodeBounds: Float64Array;
    readonly nodeLinks: Int32Array;
    readonly primitiveOrder: Int32Array;
    readonly unbounded: Uint8Array;
    readonly unboundedPrimitives: Int32Array;
};

/**
`SpatialIndex` over a `BinnedSahHierarchy` ([WALD2007]): the binned SAH
builder and its nearest-first traversal, through
`BinnedSahHierarchy.traverse`, which can stop at the first accepted hit and
counts into the workspace instead of `RaytraceStatistics`.

Unbounded primitives are kept out of the hierarchy, on an explicit list that
every query tests first, in list order. Candidates of the hierarchy come in
traversal order, so with hits at equal parameters the accepted one depends on
the caller's tie rule; ANY_HIT stops at the first accepted candidate.

TypeScript adaptation: the unbounded flags are a `Uint8Array` of the
allocator (Java and cpp: a list), and `describe` and `attach` (no Java or cpp
counterpart, as `ObjectGraphTransfer`) carry a built index to a worker over
shared memory: the attached index traverses the same arrays, so its queries
visit the same candidates in the same order and give the same results.
*/
export class BinnedSahSpatialIndex extends SpatialIndex {
    private readonly hierarchy: BinnedSahHierarchy;
    private readonly unboundedPrimitives: ArrayList<number>;
    private readonly unbounded: Uint8Array;
    private readonly numberOfPrimitives: number;

    /**
    @param boxes six values per primitive (lo x, y, z, hi x, y, z), padded by
    the caller; the box of an unbounded primitive is ignored
    @param inUnboundedPrimitives ids of the primitives without a box
    @param maximumLeafSize as in `BinnedSahHierarchy.build`
    @param inArrayAllocatorRef allocator of the arrays of the hierarchy (Java
    overloads the constructor without it: the heap)
    */
    /// BORROW: `inArrayAllocatorRef`: kept in attribute `inArrayAllocatorRef`
    public constructor(
        boxes: ArrayList<number>,
        inUnboundedPrimitives: ArrayList<number>,
        maximumLeafSize?: number,
        inArrayAllocatorRef?: ArrayAllocator,
    );
    /** The index of `attach` (TypeScript only) */
    public constructor(arrays: BinnedSahSpatialIndexArrays);
    public constructor(
        boxesOrArrays: ArrayList<number> | BinnedSahSpatialIndexArrays,
        inUnboundedPrimitives: ArrayList<number> = new ArrayList<number>(),
        maximumLeafSize: number = BinnedSahHierarchy.DEFAULT_MAXIMUM_LEAF_SIZE,
        inArrayAllocatorRef: ArrayAllocator = HeapArrayAllocator.getInstance(),
    ) {
        super();
        this.unboundedPrimitives = new ArrayList<number>();
        if (!(boxesOrArrays instanceof ArrayList)) {
            const arrays = boxesOrArrays;
            if (arrays.unbounded.length !== arrays.numberOfPrimitives) {
                throw new Error("BinnedSahSpatialIndex.attach: unbounded flags of another number of primitives");
            }
            this.hierarchy = BinnedSahHierarchy.attach(arrays.nodeBounds, arrays.nodeLinks, arrays.primitiveOrder);
            this.unbounded = arrays.unbounded;
            this.numberOfPrimitives = arrays.numberOfPrimitives;
            for (let i = 0; i < arrays.unboundedPrimitives.length; i++) {
                this.unboundedPrimitives.add(arrays.unboundedPrimitives[i]!);
            }
            return;
        }

        const boxes = boxesOrArrays;
        this.hierarchy = new BinnedSahHierarchy();
        this.hierarchy.setArrayAllocator(inArrayAllocatorRef);
        this.numberOfPrimitives = Math.trunc(boxes.size() / 6);
        this.unbounded = inArrayAllocatorRef.allocateUint8(this.numberOfPrimitives);
        for (let i = 0; i < inUnboundedPrimitives.size(); i++) {
            const primitive = inUnboundedPrimitives.get(i);
            if (primitive >= 0 && primitive < this.numberOfPrimitives && this.unbounded[primitive] === 0) {
                this.unbounded[primitive] = 1;
                this.unboundedPrimitives.add(primitive);
            }
        }

        // The hierarchy has only the bounded primitives, each with its id
        const boundedBoxes = new ArrayList<number>();
        const boundedPrimitives = new ArrayList<number>();
        for (let i = 0; i < this.numberOfPrimitives; i++) {
            if (this.unbounded[i] !== 0) {
                continue;
            }
            for (let k = 0; k < 6; k++) {
                boundedBoxes.add(boxes.get(6 * i + k));
            }
            boundedPrimitives.add(i);
        }
        this.hierarchy.build(boundedBoxes, maximumLeafSize);
        this.hierarchy.renumberPrimitives(boundedPrimitives);
    }

    /**
    The flat arrays of this index, for `attach`. Arrays already in shared
    memory (an index built with a `SharedArrayAllocator`) are given as they
    are; the others are copied to arrays of `inArrayAllocatorRef`.
    TypeScript only.
    @param inArrayAllocatorRef allocator of the copies (normally a
    `SharedArrayAllocator`)
    */
    /// BORROW: `inArrayAllocatorRef`: valid during the call
    public describe(inArrayAllocatorRef: ArrayAllocator): BinnedSahSpatialIndexArrays {
        const unboundedPrimitives = inArrayAllocatorRef.allocateInt32(this.unboundedPrimitives.size());
        for (let i = 0; i < this.unboundedPrimitives.size(); i++) {
            unboundedPrimitives[i] = this.unboundedPrimitives.get(i);
        }
        return {
            numberOfPrimitives: this.numberOfPrimitives,
            nodeBounds: BinnedSahSpatialIndex.sharedFloat64(this.hierarchy.getNodeBounds(), inArrayAllocatorRef),
            nodeLinks: BinnedSahSpatialIndex.sharedInt32(this.hierarchy.getNodeLinks(), inArrayAllocatorRef),
            primitiveOrder: BinnedSahSpatialIndex.sharedInt32(this.hierarchy.getPrimitiveOrder(), inArrayAllocatorRef),
            unbounded: BinnedSahSpatialIndex.sharedUint8(this.unbounded, inArrayAllocatorRef),
            unboundedPrimitives,
        };
    }

    /**
    An index over the arrays of `describe`, without building it: the same
    traversal as the described index. TypeScript only.
    */
    /// OWN (return): new object; the caller owns it
    public static attach(arrays: BinnedSahSpatialIndexArrays): BinnedSahSpatialIndex {
        return new BinnedSahSpatialIndex(arrays);
    }

    private static isShared(values: ArrayBufferView): boolean {
        return typeof SharedArrayBuffer !== "undefined" && values.buffer instanceof SharedArrayBuffer;
    }

    /// BORROW: `inArrayAllocatorRef`: valid during the call
    private static sharedFloat64(values: Float64Array, inArrayAllocatorRef: ArrayAllocator): Float64Array {
        if (BinnedSahSpatialIndex.isShared(values)) {
            return values;
        }
        const copy = inArrayAllocatorRef.allocateFloat64(values.length);
        copy.set(values);
        return copy;
    }

    /// BORROW: `inArrayAllocatorRef`: valid during the call
    private static sharedInt32(values: Int32Array, inArrayAllocatorRef: ArrayAllocator): Int32Array {
        if (BinnedSahSpatialIndex.isShared(values)) {
            return values;
        }
        const copy = inArrayAllocatorRef.allocateInt32(values.length);
        copy.set(values);
        return copy;
    }

    /// BORROW: `inArrayAllocatorRef`: valid during the call
    private static sharedUint8(values: Uint8Array, inArrayAllocatorRef: ArrayAllocator): Uint8Array {
        if (BinnedSahSpatialIndex.isShared(values)) {
            return values;
        }
        const copy = inArrayAllocatorRef.allocateUint8(values.length);
        copy.set(values);
        return copy;
    }

    public getNumberOfPrimitives(): number {
        return this.numberOfPrimitives;
    }

    public getWorkspaceSize(): number {
        return 0;
    }

    public getHierarchy(): BinnedSahHierarchy {
        return this.hierarchy;
    }

    public query(
        ray: Ray,
        minimumT: number,
        maximumT: number,
        mode: SpatialQueryMode,
        test: PrimitiveRayTest,
        workspace: SpatialIndexWorkspace,
    ): SpatialQueryResult {
        return this.queryWith<PrimitiveRayTest>(ray, minimumT, maximumT, mode, test, workspace);
    }

    /**
    `query` with the exact test given by its own type: the same traversal
    (cpp: a template, so that the compiler can inline the `test` of a final
    class into the leaf loop); `query` is this method for `PrimitiveRayTest`.
    */
    public queryWith<Test extends PrimitiveRayTest>(
        ray: Ray,
        minimumT: number,
        maximumT: number,
        mode: SpatialQueryMode,
        test: Test,
        workspace: SpatialIndexWorkspace,
    ): SpatialQueryResult {
        const visitor = new _BinnedSahQueryVisitor<Test>(test, minimumT, mode === SpatialQueryMode.ANY_HIT);
        const bestT: number[] = [maximumT];

        let stopped = false;
        for (let i = 0; i < this.unboundedPrimitives.size() && !stopped; i++) {
            stopped = visitor.visit(this.unboundedPrimitives.get(i), bestT);
        }

        if (!stopped && this.hierarchy.getNodeCount() > 0 && this.hierarchy.getPrimitiveOrder().length > 0) {
            const nodeVisits: number[] = [0];
            const entryTests: number[] = [0];
            if (
                !BinnedSahTraversal.traverseNodes(
                    this.hierarchy.getNodeBounds(),
                    this.hierarchy.getNodeLinks(),
                    this.hierarchy.getPrimitiveOrder(),
                    ray,
                    visitor,
                    bestT,
                    nodeVisits,
                    entryTests,
                    workspace.getTraversal(),
                    BinnedSahTraversalWorkspace.INSTANCE_LEVEL,
                )
            ) {
                // Stack overflow (not reachable while MAXIMUM_DEPTH < STACK_SIZE):
                // the bounded primitives are tested linearly instead
                for (let primitive = 0; primitive < this.numberOfPrimitives; primitive++) {
                    if (this.unbounded[primitive] === 0 && visitor.visit(primitive, bestT)) {
                        break;
                    }
                }
            }
            workspace.addNodeVisits(nodeVisits[0]!);
        }

        workspace.addPrimitiveTests(visitor.getTests());
        return visitor.getResult();
    }

    /**
    `queryWith` for a test that answers a whole leaf at once: see
    `SceneRayQuery.closestHitInRanges`. The unbounded primitives are the range
    that follows those of the hierarchy.
    */
    public queryRangesWith<RangeTest extends BinnedSahSpatialIndex.RangeTest>(
        ray: Ray,
        minimumT: number,
        maximumT: number,
        mode: SpatialQueryMode,
        test: RangeTest,
        workspace: SpatialIndexWorkspace,
    ): SpatialQueryResult {
        const visitor = new _BinnedSahRangeVisitor<RangeTest>(test, minimumT, mode === SpatialQueryMode.ANY_HIT);
        const boundedCount = this.hierarchy.getPrimitiveOrder().length;
        const bestT: number[] = [maximumT];
        const tests: number[] = [0];

        const unboundedCount = this.unboundedPrimitives.size();
        const stopped = unboundedCount > 0 && visitor.visitLeaf(null, boundedCount, unboundedCount, bestT, tests);
        if (!stopped && this.hierarchy.getNodeCount() > 0 && boundedCount > 0) {
            const nodeVisits: number[] = [0];
            if (
                !BinnedSahTraversal.traverseNodes(
                    this.hierarchy.getNodeBounds(),
                    this.hierarchy.getNodeLinks(),
                    this.hierarchy.getPrimitiveOrder(),
                    ray,
                    visitor,
                    bestT,
                    nodeVisits,
                    tests,
                    workspace.getTraversal(),
                    BinnedSahTraversalWorkspace.INSTANCE_LEVEL,
                )
            ) {
                // Stack overflow, as in `queryWith`
                visitor.visitLeaf(null, 0, boundedCount, bestT, tests);
            }
            workspace.addNodeVisits(nodeVisits[0]!);
        }
        workspace.addPrimitiveTests(tests[0]!);
        if (!visitor.hasHit()) {
            return new SpatialQueryResult();
        }
        const position = visitor.getPosition();
        return new SpatialQueryResult(
            position < boundedCount
                ? this.hierarchy.getPrimitiveOrder()[position]!
                : this.unboundedPrimitives.get(position - boundedCount),
            bestT[0]!,
        );
    }
}

export namespace BinnedSahSpatialIndex {
    /** Test of `queryRangesWith` (cpp: the requirements of the template
    parameter): see `SceneRayQuery.closestHitInRanges` */
    export interface RangeTest {
        /**
        @param inOutBestT one-element input/output holder
        @param outPosition one-element holder: receives the position of the
        accepted hit
        */
        testRange(
            first: number,
            count: number,
            minimumT: number,
            inOutBestT: number[],
            anyHit: boolean,
            outPosition: number[],
        ): boolean;
    }
}
