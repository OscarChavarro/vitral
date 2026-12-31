//= References:                                                             =
//= [WALD2007] Wald, Ingo. "On fast Construction of SAH-based Bounding      =
//=     Volume Hierarchies". Proceedings of the 2007 IEEE Symposium on      =
//=     Interactive Ray Tracing, 2007, pp. 33-40.                           =

import { Math as JavaMath } from "../../../../../../java/lang/Math.js";
import { ArrayList } from "../../../../../../java/util/ArrayList.js";
import { Vector3Dd } from "../../../../mathCore/linealAlgebra/Vector3Dd.js";
import { AxisAlignedBoundingBox } from "../../boundingVolumeHierarchy/AxisAlignedBoundingBox.js";
import type { Ray } from "../../element/Ray.js";
import type { PrimitiveRayTest } from "../PrimitiveRayTest.js";
import { SpatialIndex } from "../SpatialIndex.js";
import type { SpatialIndexWorkspace } from "../SpatialIndexWorkspace.js";
import type { SpatialQueryMode } from "../SpatialQueryMode.js";
import type { SpatialQueryResult } from "../SpatialQueryResult.js";
import { BinarySpacePartitionLeafObjects } from "./BinarySpacePartitionLeafObjects.js";
import { BinarySpacePartitionTree } from "./BinarySpacePartitionTree.js";
import { _BinarySpacePartitionBuilder } from "./_BinarySpacePartitionBuilder.js";
import { _BinarySpacePartitionRayWalk } from "./_BinarySpacePartitionRayWalk.js";

/**
`SpatialIndex` over a `BinarySpacePartitionTree` whose leaves have lists of
primitives (`BinarySpacePartitionLeafObjects`). A query goes down the tree with
the ray, visits the leaves in the order in which the ray enters them, and ends
when the accepted hit is before the next one. A primitive that is in several
leaves is tested once (the mailbox of the workspace, with an entry for each
primitive).

The tree can be one that the program has already, with planes in any direction,
as the one of a map; or one that is made for the boxes of the primitives, with
planes across the axes, where the surface area heuristic says ([WALD2007]).

Unbounded primitives are in no leaf: every query tests them first, as
`BinnedSahSpatialIndex` does.
*/
export class BinarySpacePartitionSpatialIndex extends SpatialIndex {
    public static readonly DEFAULT_MAXIMUM_LEAF_SIZE = 4;

    /// BORROW: the tree of the program, which must outlive this object, or the one made for the boxes
    private readonly treeRef: BinarySpacePartitionTree;
    private readonly unboundedPrimitives: ArrayList<number>;
    // The box of each primitive, and an empty one for the unbounded ones
    private readonly boundedBoxes: ArrayList<number>;
    /// OWN: part of this object; released with it
    private readonly objects: BinarySpacePartitionLeafObjects;
    // Around all the primitives with a box
    private bounds: AxisAlignedBoundingBox;

    /**
    Over a finished tree of the program, of which only the first tree is used
    @param boxes six values for each primitive (minimum x, y, z, maximum x, y, z),
    padded by the caller; the box of an unbounded primitive is ignored
    @param inUnboundedPrimitives the primitives without a box
    */
    /// BORROW: `tree`: kept in attribute `treeRef`
    public constructor(
        tree: BinarySpacePartitionTree,
        boxes: ArrayList<number>,
        inUnboundedPrimitives: ArrayList<number>,
    );
    /**
    Over a new tree, made for the boxes
    @param maximumLeafSize a leaf with no more primitives is not divided
    */
    public constructor(boxes: ArrayList<number>, inUnboundedPrimitives: ArrayList<number>, maximumLeafSize?: number);
    public constructor(
        treeOrBoxes: BinarySpacePartitionTree | ArrayList<number>,
        boxesOrUnboundedPrimitives: ArrayList<number>,
        unboundedPrimitivesOrMaximumLeafSize:
            ArrayList<number> | number = BinarySpacePartitionSpatialIndex.DEFAULT_MAXIMUM_LEAF_SIZE,
    ) {
        super();
        this.unboundedPrimitives = new ArrayList<number>();
        this.boundedBoxes = new ArrayList<number>();
        this.bounds = AxisAlignedBoundingBox.empty();
        if (treeOrBoxes instanceof BinarySpacePartitionTree) {
            this.treeRef = treeOrBoxes;
            this.prepareBoxes(boxesOrUnboundedPrimitives, unboundedPrimitivesOrMaximumLeafSize as ArrayList<number>);
        } else {
            this.treeRef = new BinarySpacePartitionTree();
            this.prepareBoxes(treeOrBoxes, boxesOrUnboundedPrimitives);
            new _BinarySpacePartitionBuilder(
                this.boundedBoxes,
                unboundedPrimitivesOrMaximumLeafSize as number,
                this.treeRef,
            ).build(this.bounds);
        }
        this.objects = new BinarySpacePartitionLeafObjects(this.treeRef, this.boundedBoxes);
    }

    private prepareBoxes(boxes: ArrayList<number>, inUnboundedPrimitives: ArrayList<number>): void {
        const count = Math.trunc(boxes.size() / 6);
        const unbounded = new ArrayList<boolean>(count);
        for (let i = 0; i < count; i++) {
            unbounded.add(false);
        }
        for (let i = 0; i < inUnboundedPrimitives.size(); i++) {
            const primitive = inUnboundedPrimitives.get(i);
            if (primitive >= 0 && primitive < count && !unbounded.get(primitive)) {
                unbounded.set(primitive, true);
                this.unboundedPrimitives.add(primitive);
            }
        }
        const none = AxisAlignedBoundingBox.empty();
        for (let i = 0; i < count; i++) {
            const box = unbounded.get(i)
                ? none
                : new AxisAlignedBoundingBox(
                      new Vector3Dd(boxes.get(6 * i), boxes.get(6 * i + 1), boxes.get(6 * i + 2)),
                      new Vector3Dd(boxes.get(6 * i + 3), boxes.get(6 * i + 4), boxes.get(6 * i + 5)),
                  );
            for (let k = 0; k < 6; k++) {
                this.boundedBoxes.add(k < 3 ? box.getMin().component(k) : box.getMax().component(k - 3));
            }
            this.bounds = this.bounds.enclosing(box);
        }
    }

    /**
    The part of a ray that is in the box around the primitives
    @param entryRef one-element input/output holder, as the next one
    */
    /// BORROW: `entryRef`, `exitRef`: valid during the call
    private clip(ray: Ray, entryRef: number[], exitRef: number[]): boolean {
        const ROUNDING = 1e-14;
        for (let axis = 0; axis < 3; axis++) {
            const origin = ray.getOrigin().component(axis);
            const direction = ray.getDirection().component(axis);
            const low = this.bounds.getMin().component(axis);
            const high = this.bounds.getMax().component(axis);
            const margin = ROUNDING * (JavaMath.abs(origin) + JavaMath.abs(low) + JavaMath.abs(high));
            const toLow = low - margin - origin;
            const toHigh = high + margin - origin;
            if (direction === 0) {
                if (toLow > 0 || toHigh < 0) {
                    return false;
                }
                continue;
            }
            const first = (direction > 0 ? toLow : toHigh) / direction;
            const last = (direction > 0 ? toHigh : toLow) / direction;
            entryRef[0] = JavaMath.max(entryRef[0]!, first - ROUNDING * JavaMath.abs(first));
            exitRef[0] = JavaMath.min(exitRef[0]!, last + ROUNDING * JavaMath.abs(last));
        }
        return entryRef[0]! <= exitRef[0]!;
    }

    /** The tree itself, only to read it */
    public getTree(): BinarySpacePartitionTree {
        return this.treeRef;
    }

    /** The primitives of each leaf, without the unbounded ones */
    public getObjects(): BinarySpacePartitionLeafObjects {
        return this.objects;
    }

    public getNumberOfPrimitives(): number {
        return this.objects.getObjectCount();
    }

    public getWorkspaceSize(): number {
        return this.objects.getObjectCount();
    }

    public query(
        ray: Ray,
        minimumT: number,
        maximumT: number,
        mode: SpatialQueryMode,
        test: PrimitiveRayTest,
        workspace: SpatialIndexWorkspace,
    ): SpatialQueryResult {
        const walk = new _BinarySpacePartitionRayWalk(
            this.treeRef,
            this.objects,
            ray,
            minimumT,
            maximumT,
            mode,
            test,
            workspace,
        );
        for (let i = 0; i < this.unboundedPrimitives.size(); i++) {
            if (walk.testPrimitive(this.unboundedPrimitives.get(i))) {
                return walk.getResult();
            }
        }
        const entry: number[] = [minimumT];
        const exit: number[] = [maximumT];
        if (this.clip(ray, entry, exit)) {
            workspace.beginMailboxQuery();
            walk.walk(entry[0]!, exit[0]!);
        }
        return walk.getResult();
    }
}
