import { Math as JavaMath } from "../../../../../../java/lang/Math.js";
import { ArrayList } from "../../../../../../java/util/ArrayList.js";
import { Vector3Dd } from "../../../../mathCore/linealAlgebra/Vector3Dd.js";
import { AxisAlignedBoundingBox } from "../../boundingVolumeHierarchy/AxisAlignedBoundingBox.js";
import { BinarySpacePartitionElement } from "./BinarySpacePartitionElement.js";
import { BinarySpacePartitionTree } from "./BinarySpacePartitionTree.js";

/**
The box of an object, with a margin for the rounding of its distance to a plane
*/
function boxOf(boxes: ArrayList<number>, object: number): AxisAlignedBoundingBox {
    const ROUNDING = 1e-14;
    let largest = 0;
    for (let k = 0; k < 6; k++) {
        largest = JavaMath.max(largest, JavaMath.abs(boxes.get(6 * object + k)));
    }
    const margin = ROUNDING * largest;
    const margins = new Vector3Dd(margin, margin, margin);
    return new AxisAlignedBoundingBox(
        new Vector3Dd(boxes.get(6 * object), boxes.get(6 * object + 1), boxes.get(6 * object + 2)).subtract(margins),
        new Vector3Dd(boxes.get(6 * object + 3), boxes.get(6 * object + 4), boxes.get(6 * object + 5)).add(margins),
    );
}

function isEmpty(box: AxisAlignedBoundingBox): boolean {
    return box.extent(0) < 0 || box.extent(1) < 0 || box.extent(2) < 0;
}

/**
The objects of a scene that are in each leaf of a `BinarySpacePartitionTree`: a
list for each leaf, with the indices of the objects whose boxes touch it. What
an object is, only the program knows.

An object is in all the leaves that its box touches. The lists are in increasing
order. An empty box is in no leaf. Only the first tree is used.

A leaf that several nodes share, as one for all the solid space, is not one place
but several: each of its nodes has a list of its own, and the one of the leaf is
that of its parent, as in `BinarySpacePartitionCell`.

The lists do not change: when the objects move, the program makes new ones over
the same tree.
Immutable value.
*/
export class BinarySpacePartitionLeafObjects {
    public static readonly NO_LIST = -1;

    private readonly objectCount: number;
    // The objects of all the lists, one list after another, and where each one starts
    private readonly objects: ArrayList<number>;
    private readonly firstOfList: ArrayList<number>;
    // The list of each side of each node, or `NO_LIST` if there is a node there
    private readonly listOfSide: ArrayList<number>;

    /**
    @param boxes six values for each object: its minimum x, y, z and its maximum
    x, y, z, as in the other spatial indices
    */
    public constructor(tree: BinarySpacePartitionTree, boxes: ArrayList<number>) {
        this.objectCount = Math.trunc(boxes.size() / 6);
        this.objects = new ArrayList<number>();
        this.firstOfList = new ArrayList<number>();
        this.listOfSide = new ArrayList<number>();
        const listCount = this.numberLists(tree);
        for (let i = 0; i <= listCount; i++) {
            this.firstOfList.add(0);
        }

        // Each object with each one of its lists, by object
        const foundLists = new ArrayList<number>();
        const foundObjects = new ArrayList<number>();
        const pendingNodes = new ArrayList<number>();
        const root = tree.getRoot();
        for (let i = 0; i < this.objectCount; i++) {
            const box = boxOf(boxes, i);
            if (isEmpty(box)) {
                continue;
            }
            if (root.isNode()) {
                pendingNodes.add(root.getIndex());
            } else {
                foundLists.add(0);
                foundObjects.add(i);
            }
            while (!pendingNodes.isEmpty()) {
                const index = pendingNodes.remove(pendingNodes.size() - 1);
                const node = BinarySpacePartitionElement.ofNode(index);
                const sides = tree.getSidesOfBox(node, box);
                for (let side = 0; side < 2; side++) {
                    if ((sides & (side === 0 ? BinarySpacePartitionTree.FRONT : BinarySpacePartitionTree.BACK)) === 0) {
                        continue;
                    }
                    if (this.getList(index, side) === BinarySpacePartitionLeafObjects.NO_LIST) {
                        pendingNodes.add(tree.getChild(node, side).getIndex());
                    } else {
                        foundLists.add(this.getList(index, side));
                        foundObjects.add(i);
                    }
                }
            }
        }

        // And now by list, in the same order
        for (let i = 0; i < foundLists.size(); i++) {
            const end = foundLists.get(i) + 1;
            this.firstOfList.set(end, this.firstOfList.get(end) + 1);
            this.objects.add(0);
        }
        const next = new ArrayList<number>(listCount);
        for (let i = 0; i < listCount; i++) {
            this.firstOfList.set(i + 1, this.firstOfList.get(i + 1) + this.firstOfList.get(i));
            next.add(this.firstOfList.get(i));
        }
        for (let i = 0; i < foundLists.size(); i++) {
            const list = foundLists.get(i);
            this.objects.set(next.get(list), foundObjects.get(i));
            next.set(list, next.get(list) + 1);
        }
    }

    /**
    @return how many lists there are
    */
    private numberLists(tree: BinarySpacePartitionTree): number {
        let count = tree.getLeafCount();
        for (let i = 0; i < tree.getNodeCount(); i++) {
            const node = BinarySpacePartitionElement.ofNode(i);
            for (let side = 0; side < 2; side++) {
                const child = tree.getChild(node, side);
                const isRepeated = side === 1 && child.equals(tree.getChild(node, 0));
                if (child.isNode()) {
                    this.listOfSide.add(BinarySpacePartitionLeafObjects.NO_LIST);
                } else if (tree.getParent(child).equals(node) && !isRepeated) {
                    this.listOfSide.add(child.getIndex());
                } else {
                    this.listOfSide.add(count++);
                }
            }
        }
        return count;
    }

    public getObjectCount(): number {
        return this.objectCount;
    }

    /**
    The list of the leaf at a side of a node: the index of the leaf, or another
    number if the parent of the leaf is another node; `NO_LIST` if it is a node
    @param side 0 for the front of its plane, 1 for its back
    */
    public getList(node: number, side: number): number {
        return this.listOfSide.get(2 * node + side);
    }

    /** How many objects are in a list. The one of a leaf has the index of the leaf */
    public getCount(list: number): number {
        return this.firstOfList.get(list + 1) - this.firstOfList.get(list);
    }

    /** @param position from 0 to `getCount(list) - 1` */
    public getObject(list: number, position: number): number {
        return this.objects.get(this.firstOfList.get(list) + position);
    }
}
