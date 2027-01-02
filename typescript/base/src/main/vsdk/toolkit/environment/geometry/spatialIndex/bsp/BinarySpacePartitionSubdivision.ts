import { Math as JavaMath } from "../../../../../../java/lang/Math.js";
import type { ArrayList } from "../../../../../../java/util/ArrayList.js";
import { BinarySpacePartitionCell } from "./BinarySpacePartitionCell.js";
import { BinarySpacePartitionElement } from "./BinarySpacePartitionElement.js";
import type { BinarySpacePartitionTree } from "./BinarySpacePartitionTree.js";

/**
The space that some polygons divide, until none of them crosses a cell: the
tree, and which polygons are on the walls of each one of its leaves. The
polygons are of the program, which names them by their place in its list.
It does not change after it is made.
*/
export class BinarySpacePartitionSubdivision {
    /// OWN: released with it
    private readonly tree: BinarySpacePartitionTree;
    private readonly tolerance: number;
    private readonly polygonPlanes: ArrayList<number>;
    private readonly leafPolygons: ArrayList<ArrayList<number>>;

    /**
    @param tree already finished
    @param polygonPlanes for each polygon, the index of its plane in the tree
    @param leafPolygons for each leaf, its polygons, from the lowest index
    */
    public constructor(
        tree: BinarySpacePartitionTree,
        tolerance: number,
        polygonPlanes: ArrayList<number>,
        leafPolygons: ArrayList<ArrayList<number>>,
    ) {
        this.tree = tree;
        this.tolerance = tolerance;
        this.polygonPlanes = polygonPlanes;
        this.leafPolygons = leafPolygons;
    }

    public getTree(): BinarySpacePartitionTree {
        return this.tree;
    }

    /** The one of the cells: what is nearer than it to a plane is on the plane */
    public getTolerance(): number {
        return this.tolerance;
    }

    public getPolygonCount(): number {
        return this.polygonPlanes.size();
    }

    /** The plane of a polygon, by its index in the tree. Its front can be at any side of the polygon */
    public getPlaneIndexOf(polygon: number): number {
        return this.polygonPlanes.get(polygon);
    }

    /** The polygons that have a part in the walls of a leaf: only to be read */
    public getPolygonsOf(leaf: number): ArrayList<number> {
        return this.leafPolygons.get(leaf);
    }

    public makeCell(leaf: number): BinarySpacePartitionCell {
        return BinarySpacePartitionCell.ofElement(this.tree, BinarySpacePartitionElement.ofLeaf(leaf), this.tolerance);
    }

    /** The nodes from the root to the leaf that is the farthest from it */
    public getDepth(): number {
        let deepest = 0;
        for (let i = 0; i < this.tree.getLeafCount(); i++) {
            let depth = 0;
            let node = this.tree.getParent(BinarySpacePartitionElement.ofLeaf(i));
            while (!node.isNone()) {
                depth++;
                node = this.tree.getParent(node);
            }
            deepest = JavaMath.max(deepest, depth);
        }
        return deepest;
    }
}
