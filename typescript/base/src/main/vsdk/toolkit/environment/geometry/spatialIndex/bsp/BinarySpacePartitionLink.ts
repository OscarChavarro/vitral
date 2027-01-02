import type { ArrayList } from "../../../../../../java/util/ArrayList.js";
import type { Vector3Dd } from "../../../../mathCore/linealAlgebra/Vector3Dd.js";

/**
A part of the boundary between two leaves of a `BinarySpacePartitionTree`: a
convex polygon in the plane of a node, with one leaf at each side. All of it is
open, or the same polygons of the scene cover all of it.
It does not change after it is made.
*/
export class BinarySpacePartitionLink {
    private readonly corners: ArrayList<Vector3Dd>;
    private readonly nodeIndex: number;
    private readonly frontLeaf: number;
    private readonly backLeaf: number;
    private readonly polygons: ArrayList<number>;

    /**
    @param corners counterclockwise for who looks from the front of the plane
    @param nodeIndex the node whose plane has it: several nodes can have the same plane
    @param polygons the ones that cover it, from the lowest index
    */
    public constructor(
        corners: ArrayList<Vector3Dd>,
        nodeIndex: number,
        frontLeaf: number,
        backLeaf: number,
        polygons: ArrayList<number>,
    ) {
        this.corners = corners;
        this.nodeIndex = nodeIndex;
        this.frontLeaf = frontLeaf;
        this.backLeaf = backLeaf;
        this.polygons = polygons;
    }

    /** Only to be read, as the polygons */
    public getCorners(): ArrayList<Vector3Dd> {
        return this.corners;
    }

    public getNodeIndex(): number {
        return this.nodeIndex;
    }

    /** @param side 0 for the leaf at the front of the plane, 1 for the one at its back */
    public getLeaf(side: number): number {
        return side === 0 ? this.frontLeaf : this.backLeaf;
    }

    /** The leaf at the other side, for who is in one of the two */
    public getOtherLeaf(leaf: number): number {
        return leaf === this.frontLeaf ? this.backLeaf : this.frontLeaf;
    }

    public getPolygons(): ArrayList<number> {
        return this.polygons;
    }

    /** No polygon covers it */
    public isOpen(): boolean {
        return this.polygons.isEmpty();
    }
}
