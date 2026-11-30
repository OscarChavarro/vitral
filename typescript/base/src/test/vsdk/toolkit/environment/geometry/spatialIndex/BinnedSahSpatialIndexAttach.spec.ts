// TypeScript only: BinnedSahSpatialIndex.describe and attach (no Java or cpp
// counterpart, as ObjectGraphTransfer)
import { describe, it } from "vitest";
import { ArrayList } from "java/util/ArrayList.js";
import { Vector3Dd } from "vsdk/toolkit/common/linealAlgebra/Vector3Dd.js";
import { HeapArrayAllocator } from "vsdk/toolkit/common/memoryManagement/HeapArrayAllocator.js";
import { SharedArrayAllocator } from "vsdk/toolkit/common/memoryManagement/SharedArrayAllocator.js";
import { SharedRegion } from "vsdk/toolkit/common/memoryManagement/SharedRegion.js";
import { BinnedSahHierarchy } from "vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/BinnedSahHierarchy.js";
import { PlanarFace } from "vsdk/toolkit/environment/geometry/element/PlanarFace.js";
import { Ray } from "vsdk/toolkit/environment/geometry/element/Ray.js";
import {
    BinnedSahSpatialIndex,
    type BinnedSahSpatialIndexArrays,
} from "vsdk/toolkit/environment/geometry/spatialIndex/BinnedSahSpatialIndex.js";
import type { PrimitiveRayTest } from "vsdk/toolkit/environment/geometry/spatialIndex/PrimitiveRayTest.js";
import { SpatialIndexWorkspace } from "vsdk/toolkit/environment/geometry/spatialIndex/SpatialIndexWorkspace.js";
import { SpatialQueryMode } from "vsdk/toolkit/environment/geometry/spatialIndex/SpatialQueryMode.js";
import { expectEq, expectFalse, expectGt, expectTrue } from "../../../../../GTestAssertions.js";

// Deterministic generator, so that every run builds the same scene and rays
class Sequence {
    private state: number;

    public constructor(seed: number) {
        this.state = seed >>> 0;
    }

    public next(): number {
        this.state = (Math.imul(this.state, 1664525) + 1013904223) >>> 0;
        return (this.state >>> 8) / (1 << 24);
    }
}

interface Triangles {
    readonly faces: PlanarFace[];
    readonly boxes: ArrayList<number>;
}

function randomTriangles(count: number, seed: number): Triangles {
    const s = new Sequence(seed);
    const faces: PlanarFace[] = [];
    const boxes = new ArrayList<number>();
    for (let i = 0; i < count; i++) {
        const centre = [10 * s.next() - 5, 10 * s.next() - 5, 10 * s.next() - 5];
        const v: Vector3Dd[] = [];
        for (let k = 0; k < 3; k++) {
            v.push(
                new Vector3Dd(centre[0]! + s.next() - 0.5, centre[1]! + s.next() - 0.5, centre[2]! + s.next() - 0.5),
            );
        }
        faces.push(new PlanarFace(3, v));
        const lo = [1e30, 1e30, 1e30];
        const hi = [-1e30, -1e30, -1e30];
        for (const p of v) {
            const q = [p.x(), p.y(), p.z()];
            for (let a = 0; a < 3; a++) {
                lo[a] = Math.min(lo[a]!, q[a]!);
                hi[a] = Math.max(hi[a]!, q[a]!);
            }
        }
        for (let a = 0; a < 3; a++) {
            boxes.add(lo[a]! - 1e-4);
        }
        for (let a = 0; a < 3; a++) {
            boxes.add(hi[a]! + 1e-4);
        }
    }
    return { faces, boxes };
}

// The exact test of the faces, recording every candidate in its order
class RecordingTest implements PrimitiveRayTest {
    public readonly candidates: number[] = [];

    public constructor(
        private readonly triangles: Triangles,
        private readonly origin: Vector3Dd,
        private readonly direction: Vector3Dd,
    ) {}

    public test(primitive: number, minimumT: number, maximumT: number, hitT: number[]): boolean {
        this.candidates.push(primitive);
        const hit = new PlanarFace.RayHit();
        if (
            !this.triangles.faces[primitive]!.rayHit(this.origin, this.direction, true, true, minimumT, maximumT, hit)
        ) {
            return false;
        }
        hitT[0] = hit.getDistance();
        return true;
    }
}

interface Trace {
    readonly primitive: number;
    readonly parameter: number;
    readonly candidates: number[];
    readonly nodeVisits: number;
    readonly primitiveTests: number;
}

function trace(
    index: BinnedSahSpatialIndex,
    triangles: Triangles,
    origin: Vector3Dd,
    direction: Vector3Dd,
    mode: SpatialQueryMode,
): Trace {
    const test = new RecordingTest(triangles, origin, direction);
    const workspace = new SpatialIndexWorkspace(index.getWorkspaceSize());
    const ray = Ray.fromAffine(
        new Vector3Dd(origin.x(), origin.y(), origin.z()),
        new Vector3Dd(direction.x(), direction.y(), direction.z()),
    );
    const result = index.query(ray, 0.0, 1e30, mode, test, workspace);
    return {
        primitive: result.getPrimitive(),
        parameter: result.hasHit() ? result.getParameter() : 0.0,
        candidates: test.candidates,
        nodeVisits: workspace.getNodeVisits(),
        primitiveTests: workspace.getPrimitiveTests(),
    };
}

// Every ray, closest and any hit, gives the same answer, candidates and counters
function expectSameQueries(
    built: BinnedSahSpatialIndex,
    attached: BinnedSahSpatialIndex,
    triangles: Triangles,
): number {
    const s = new Sequence(77);
    let hits = 0;
    for (let r = 0; r < 400; r++) {
        const origin = new Vector3Dd(14 * s.next() - 7, 14 * s.next() - 7, 14 * s.next() - 7);
        const direction = new Vector3Dd(s.next() - 0.5, s.next() - 0.5, s.next() - 0.5).normalized();
        for (const mode of [SpatialQueryMode.CLOSEST_HIT, SpatialQueryMode.ANY_HIT]) {
            const a = trace(built, triangles, origin, direction, mode);
            const b = trace(attached, triangles, origin, direction, mode);
            expectEq(b.primitive, a.primitive);
            expectEq(b.parameter, a.parameter);
            expectEq(b.candidates.join(","), a.candidates.join(","));
            expectEq(b.nodeVisits, a.nodeVisits);
            expectEq(b.primitiveTests, a.primitiveTests);
            if (a.primitive >= 0) {
                hits++;
            }
        }
    }
    return hits;
}

function isShared(values: ArrayBufferView): boolean {
    return values.buffer instanceof SharedArrayBuffer;
}

describe("BinnedSahSpatialIndexAttach", () => {
    it("AttachedSharedIndexQueriesAsTheBuiltOne", () => {
        const triangles = randomTriangles(500, 11);
        const allocator = new SharedArrayAllocator(new SharedRegion());
        const built = new BinnedSahSpatialIndex(
            triangles.boxes,
            new ArrayList<number>(),
            BinnedSahHierarchy.DEFAULT_MAXIMUM_LEAF_SIZE,
            allocator,
        );
        const arrays = built.describe(allocator);
        // Built in shared memory: the arrays are given as they are
        expectTrue(arrays.nodeBounds === built.getHierarchy().getNodeBounds());
        expectTrue(arrays.nodeLinks === built.getHierarchy().getNodeLinks());
        expectTrue(arrays.primitiveOrder === built.getHierarchy().getPrimitiveOrder());
        expectTrue(isShared(arrays.unbounded));
        expectTrue(isShared(arrays.unboundedPrimitives));

        // As a worker receives it: a structured clone, over the same memory
        const received = structuredClone(arrays) as BinnedSahSpatialIndexArrays;
        expectTrue(received.nodeBounds.buffer === arrays.nodeBounds.buffer || isShared(received.nodeBounds));
        const attached = BinnedSahSpatialIndex.attach(received);
        expectEq(attached.getNumberOfPrimitives(), built.getNumberOfPrimitives());
        expectEq(attached.getWorkspaceSize(), built.getWorkspaceSize());
        expectEq(attached.getHierarchy().getNodeCount(), built.getHierarchy().getNodeCount());
        expectEq(attached.getHierarchy().getDepth(), built.getHierarchy().getDepth());
        expectGt(expectSameQueries(built, attached, triangles), 0);

        // The clone shares the nodes: a write of the main realm is seen
        const saved = arrays.nodeLinks[1]!;
        arrays.nodeLinks[1] = saved + 1;
        expectEq(received.nodeLinks[1], saved + 1);
        arrays.nodeLinks[1] = saved;
    });

    it("HeapIndexIsCopiedToTheGivenAllocator", () => {
        const triangles = randomTriangles(300, 5);
        const built = new BinnedSahSpatialIndex(triangles.boxes, new ArrayList<number>());
        const allocator = new SharedArrayAllocator(new SharedRegion());
        const arrays = built.describe(allocator);
        expectFalse(arrays.nodeBounds === built.getHierarchy().getNodeBounds());
        expectTrue(isShared(arrays.nodeBounds));
        expectTrue(isShared(arrays.nodeLinks));
        expectTrue(isShared(arrays.primitiveOrder));
        expectTrue(isShared(arrays.unbounded));
        const attached = BinnedSahSpatialIndex.attach(arrays);
        expectGt(expectSameQueries(built, attached, triangles), 0);

        // With the heap allocator (no shared memory), describe and attach still agree
        const heapAttached = BinnedSahSpatialIndex.attach(built.describe(HeapArrayAllocator.getInstance()));
        expectGt(expectSameQueries(built, heapAttached, triangles), 0);
    });

    it("UnboundedPrimitivesKeepTheirListOrder", () => {
        const triangles = randomTriangles(200, 23);
        const unbounded = new ArrayList<number>();
        unbounded.add(17);
        unbounded.add(3);
        unbounded.add(17);
        unbounded.add(150);
        const allocator = new SharedArrayAllocator(new SharedRegion());
        const built = new BinnedSahSpatialIndex(
            triangles.boxes,
            unbounded,
            BinnedSahHierarchy.DEFAULT_MAXIMUM_LEAF_SIZE,
            allocator,
        );
        const arrays = built.describe(allocator);
        expectEq(Array.from(arrays.unboundedPrimitives).join(","), "17,3,150");
        expectEq(arrays.unbounded[3], 1);
        expectEq(arrays.unbounded[4], 0);
        const attached = BinnedSahSpatialIndex.attach(structuredClone(arrays) as BinnedSahSpatialIndexArrays);
        expectGt(expectSameQueries(built, attached, triangles), 0);
        // Every query tests the unbounded primitives first, in their order
        const first = trace(
            attached,
            triangles,
            new Vector3Dd(0, 0, -20),
            new Vector3Dd(0, 0, 1),
            SpatialQueryMode.CLOSEST_HIT,
        );
        expectEq(first.candidates.slice(0, 3).join(","), "17,3,150");
    });

    it("EmptyIndexAttaches", () => {
        const allocator = new SharedArrayAllocator(new SharedRegion());
        const built = new BinnedSahSpatialIndex(new ArrayList<number>(), new ArrayList<number>(), 4, allocator);
        const attached = BinnedSahSpatialIndex.attach(built.describe(allocator));
        expectEq(attached.getNumberOfPrimitives(), 0);
        const triangles: Triangles = { faces: [], boxes: new ArrayList<number>() };
        const answer = trace(
            attached,
            triangles,
            new Vector3Dd(0, 0, 0),
            new Vector3Dd(0, 0, 1),
            SpatialQueryMode.CLOSEST_HIT,
        );
        expectEq(answer.primitive, -1);
        expectEq(answer.candidates.length, 0);
    });

    it("MismatchedArraysAreRefused", () => {
        let refused = false;
        try {
            BinnedSahHierarchy.attach(new Float64Array(6), new Int32Array(4), new Int32Array(0));
        } catch {
            refused = true;
        }
        expectTrue(refused);
    });
});
