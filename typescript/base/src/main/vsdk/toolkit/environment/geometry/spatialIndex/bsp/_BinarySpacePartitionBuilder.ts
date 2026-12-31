//= References:                                                             =
//= [WALD2007] Wald, Ingo. "On fast Construction of SAH-based Bounding      =
//=     Volume Hierarchies". Proceedings of the 2007 IEEE Symposium on      =
//=     Interactive Ray Tracing, 2007, pp. 33-40.                           =

import { Math as JavaMath } from "../../../../../../java/lang/Math.js";
import { ArrayList } from "../../../../../../java/util/ArrayList.js";
import { Vector3Dd } from "../../../../mathCore/linealAlgebra/Vector3Dd.js";
import { AxisAlignedBoundingBox } from "../../boundingVolumeHierarchy/AxisAlignedBoundingBox.js";
import { InfinitePlane } from "../../surface/InfinitePlane.js";
import { BinarySpacePartitionElement } from "./BinarySpacePartitionElement.js";
import type { BinarySpacePartitionTree } from "./BinarySpacePartitionTree.js";

function areaOf(x: number, y: number, z: number): number {
    return x * y + y * z + z * x;
}

/** A part of space that is or will be an element of the tree */
class Part {
    private readonly space: AxisAlignedBoundingBox;
    private readonly boxes: ArrayList<number>;
    // The plane that divides it, if the axis is not negative
    private axis: number;
    private place: number;

    public constructor(space: AxisAlignedBoundingBox) {
        this.space = space;
        this.boxes = new ArrayList<number>();
        this.axis = -1;
        this.place = 0;
    }

    public getSpace(): AxisAlignedBoundingBox {
        return this.space;
    }

    public getBoxes(): ArrayList<number> {
        return this.boxes;
    }

    public add(box: number): void {
        this.boxes.add(box);
    }

    public isDivided(): boolean {
        return this.axis >= 0;
    }

    public getAxis(): number {
        return this.axis;
    }

    public getPlace(): number {
        return this.place;
    }

    public divide(inAxis: number, inPlace: number): void {
        this.axis = inAxis;
        this.place = inPlace;
    }
}

/**
Makes a `BinarySpacePartitionTree` for some boxes, with planes across the axes.
It divides a part of space where the surface area heuristic says that a ray needs
the fewest tests, among `PLANES` places in each axis, and stops when no plane is
better than testing all the boxes ([WALD2007], with planes instead of groups).
*/
export class _BinarySpacePartitionBuilder {
    /** The places where a plane is tried, in each axis */
    public static readonly PLANES = 33;

    /// BORROW: boxes of the caller; must outlive this object
    private readonly boxes: ArrayList<number>;
    /// BORROW: tree of the caller, which this object fills; must outlive it
    private readonly tree: BinarySpacePartitionTree;
    private readonly maximumLeafSize: number;

    public constructor(boxes: ArrayList<number>, maximumLeafSize: number, tree: BinarySpacePartitionTree) {
        this.boxes = boxes;
        this.tree = tree;
        this.maximumLeafSize = JavaMath.max(maximumLeafSize, 1);
    }

    private getMinimum(box: number, axis: number): number {
        return this.boxes.get(6 * box + axis);
    }

    private getMaximum(box: number, axis: number): number {
        return this.boxes.get(6 * box + 3 + axis);
    }

    /**
    Tries the planes across an axis, from the first box of the part to the last one
    @param leastCostRef one-element input/output holder, as the next two
    */
    /// BORROW: `leastCostRef`, `bestAxisRef`, `bestPlaceRef`: valid during the call
    private tryAxis(
        part: Part,
        axis: number,
        leastCostRef: number[],
        bestAxisRef: number[],
        bestPlaceRef: number[],
    ): void {
        // What a visit to a node costs, in tests of a primitive, and what is saved if a side is empty
        const VISIT_COST = 1;
        const EMPTY_SIDE_FACTOR = 0.8;
        const PLANES = _BinarySpacePartitionBuilder.PLANES;
        const low = part.getSpace().getMin().component(axis);
        const high = part.getSpace().getMax().component(axis);
        const count = part.getBoxes().size();
        let first = high;
        let last = low;
        for (let i = 0; i < count; i++) {
            first = JavaMath.min(first, this.getMinimum(part.getBoxes().get(i), axis));
            last = JavaMath.max(last, this.getMaximum(part.getBoxes().get(i), axis));
        }
        first = JavaMath.max(first, low);
        last = JavaMath.min(last, high);
        const step = (last - first) / (PLANES - 1);
        if (!(step > 0)) {
            return;
        }

        // How many boxes start and end between each plane and the one before
        const starts = new Int32Array(PLANES + 1);
        const ends = new Int32Array(PLANES + 1);
        for (let i = 0; i < count; i++) {
            const start = (this.getMinimum(part.getBoxes().get(i), axis) - first) / step;
            const end = (this.getMaximum(part.getBoxes().get(i), axis) - first) / step;
            starts[JavaMath.ceil(JavaMath.max(0.0, JavaMath.min(start, PLANES)))]!++;
            ends[JavaMath.ceil(JavaMath.max(0.0, JavaMath.min(end, PLANES)))]!++;
        }
        const across = part.getSpace().extent((axis + 1) % 3);
        const up = part.getSpace().extent((axis + 2) % 3);
        const area = areaOf(high - low, across, up);
        let behind = 0;
        let ended = 0;
        for (let i = 0; i < PLANES; i++) {
            behind += starts[i]!;
            ended += ends[i]!;
            const place = first + i * step;
            if (place <= low || place >= high) {
                continue;
            }
            const behindHere = i === 0 ? 0 : behind;
            const inFrontHere = i === PLANES - 1 ? 0 : count - ended;
            const tests =
                (areaOf(place - low, across, up) * behindHere + areaOf(high - place, across, up) * inFrontHere) / area;
            const cost = VISIT_COST + (behindHere === 0 || inFrontHere === 0 ? EMPTY_SIDE_FACTOR : 1) * tests;
            if (cost < leastCostRef[0]!) {
                leastCostRef[0] = cost;
                bestAxisRef[0] = axis;
                bestPlaceRef[0] = place;
            }
        }
    }

    private choosePlane(part: Part): void {
        if (part.getBoxes().size() <= this.maximumLeafSize) {
            return;
        }
        const leastCost: number[] = [part.getBoxes().size()];
        const axis: number[] = [-1];
        const place: number[] = [0];
        for (let i = 0; i < 3; i++) {
            this.tryAxis(part, i, leastCost, axis, place);
        }
        if (axis[0]! >= 0) {
            part.divide(axis[0]!, place[0]!);
        }
    }

    /**
    Adds everything to the tree, which has to be empty, and finishes it
    @param space the box around all the boxes; the empty ones are left out
    */
    public build(space: AxisAlignedBoundingBox): void {
        const whole = new Part(space);
        for (let i = 0; i < Math.trunc(this.boxes.size() / 6); i++) {
            if (
                this.getMinimum(i, 0) <= this.getMaximum(i, 0) &&
                this.getMinimum(i, 1) <= this.getMaximum(i, 1) &&
                this.getMinimum(i, 2) <= this.getMaximum(i, 2)
            ) {
                whole.add(i);
            }
        }
        // More levels than these are for boxes that no plane can separate
        let levels = 8;
        for (let i = whole.getBoxes().size(); i > 0; i = Math.trunc(i / 2)) {
            levels += 1 + (i % 2);
        }
        this.choosePlane(whole);
        if (!whole.isDivided()) {
            this.tree.addLeaf(space);
            this.tree.finish();
            return;
        }

        // The parts of a level, which are nodes in the order of their numbers
        let parts = new ArrayList<Part>();
        parts.add(whole);
        let nodeCount = 1;
        for (let level = 1; !parts.isEmpty(); level++) {
            const nextParts = new ArrayList<Part>();
            for (let i = 0; i < parts.size(); i++) {
                const part = parts.get(i);
                const axis = part.getAxis();
                const low = part.getSpace().getMin();
                const high = part.getSpace().getMax();
                const sides = [
                    new Part(new AxisAlignedBoundingBox(low.withComponent(axis, part.getPlace()), high)),
                    new Part(new AxisAlignedBoundingBox(low, high.withComponent(axis, part.getPlace()))),
                ];
                for (let k = 0; k < part.getBoxes().size(); k++) {
                    const box = part.getBoxes().get(k);
                    if (this.getMaximum(box, axis) > part.getPlace()) {
                        sides[0]!.add(box);
                    }
                    if (this.getMinimum(box, axis) < part.getPlace() || this.getMaximum(box, axis) <= part.getPlace()) {
                        sides[1]!.add(box);
                    }
                }
                const children: BinarySpacePartitionElement[] = [];
                for (let side = 0; side < 2; side++) {
                    if (level < levels) {
                        this.choosePlane(sides[side]!);
                    }
                    if (sides[side]!.isDivided()) {
                        children[side] = BinarySpacePartitionElement.ofNode(nodeCount++);
                        nextParts.add(sides[side]!);
                    } else {
                        children[side] = BinarySpacePartitionElement.ofLeaf(this.tree.addLeaf(sides[side]!.getSpace()));
                    }
                }
                const normal = new Vector3Dd().withComponent(axis, 1);
                const plane = this.tree.addPlane(
                    new InfinitePlane(normal.x(), normal.y(), normal.z(), -part.getPlace()),
                );
                this.tree.addNode(plane, children[0]!, children[1]!, part.getSpace());
            }
            parts = nextParts;
        }
        this.tree.finish();
    }
}
