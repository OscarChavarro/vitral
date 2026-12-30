import { Bounds2Di } from "../../../mathCore/linealAlgebra/Bounds2Di.js";
import { Vector2Di } from "../../../mathCore/linealAlgebra/Vector2Di.js";

/**
A record of the NODES lump: an inner node of the BSP of a map. Its
partition line goes through `partitionOrigin` in the direction of
`partitionDirection`; the right child holds the space at its right (the
front), the left child the space at its left (the back). Each child comes
with the bounds of its space. A child is another node, or a leaf when
it has LEAF_FLAG.

The 2D BSP of a map (DoomBspTree) is the one whose root is the last node
of the sequence of nodes of the .wad, the last record of the NODES lump:
the node builders write the children of a node before the node itself.
*/
export class DoomBspNode {
    public static readonly LEAF_FLAG = 0x8000;

    private readonly partitionOrigin: Vector2Di;
    private readonly partitionDirection: Vector2Di;
    private readonly rightBounds: Bounds2Di;
    private readonly leftBounds: Bounds2Di;
    private readonly rightChild: number;
    private readonly leftChild: number;

    public constructor(
        inPartitionOrigin: Vector2Di = new Vector2Di(),
        inPartitionDirection: Vector2Di = new Vector2Di(),
        inRightBounds: Bounds2Di = new Bounds2Di(),
        inLeftBounds: Bounds2Di = new Bounds2Di(),
        inRightChild = 0,
        inLeftChild = 0,
    ) {
        this.partitionOrigin = inPartitionOrigin;
        this.partitionDirection = inPartitionDirection;
        this.rightBounds = inRightBounds;
        this.leftBounds = inLeftBounds;
        this.rightChild = inRightChild;
        this.leftChild = inLeftChild;
    }

    public getPartitionOrigin(): Vector2Di {
        return this.partitionOrigin;
    }

    public getPartitionDirection(): Vector2Di {
        return this.partitionDirection;
    }

    public getRightBounds(): Bounds2Di {
        return this.rightBounds;
    }

    public getLeftBounds(): Bounds2Di {
        return this.leftBounds;
    }

    /**
    The child as written in the lump, with LEAF_FLAG when it is a leaf
    */
    public getRightChild(): number {
        return this.rightChild;
    }

    public getLeftChild(): number {
        return this.leftChild;
    }

    /**
    The right child (side 0) or the left child (side 1)
    */
    public getChild(side: number): number {
        return side === 0 ? this.rightChild : this.leftChild;
    }

    public getBounds(side: number): Bounds2Di {
        return side === 0 ? this.rightBounds : this.leftBounds;
    }

    public static isLeaf(child: number): boolean {
        return (child & DoomBspNode.LEAF_FLAG) !== 0;
    }

    /**
    The index of the node or of the leaf that a child names
    */
    public static indexOf(child: number): number {
        return child & ~DoomBspNode.LEAF_FLAG;
    }
}
