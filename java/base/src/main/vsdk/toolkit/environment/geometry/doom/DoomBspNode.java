package vsdk.toolkit.environment.geometry.doom;

import vsdk.toolkit.mathCore.linealAlgebra.Bounds2Di;
import vsdk.toolkit.mathCore.linealAlgebra.Vector2Di;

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
public class DoomBspNode
{
    public static final int LEAF_FLAG = 0x8000;

    private final Vector2Di partitionOrigin;
    private final Vector2Di partitionDirection;
    private final Bounds2Di rightBounds;
    private final Bounds2Di leftBounds;
    private final int rightChild;
    private final int leftChild;

    public DoomBspNode()
    {
        this(new Vector2Di(), new Vector2Di(), new Bounds2Di(), new Bounds2Di(), 0, 0);
    }

    public DoomBspNode(Vector2Di inPartitionOrigin, Vector2Di inPartitionDirection, Bounds2Di inRightBounds,
                       Bounds2Di inLeftBounds, int inRightChild, int inLeftChild)
    {
        partitionOrigin = inPartitionOrigin;
        partitionDirection = inPartitionDirection;
        rightBounds = inRightBounds;
        leftBounds = inLeftBounds;
        rightChild = inRightChild;
        leftChild = inLeftChild;
    }

    public Vector2Di getPartitionOrigin()
    {
        return partitionOrigin;
    }

    public Vector2Di getPartitionDirection()
    {
        return partitionDirection;
    }

    public Bounds2Di getRightBounds()
    {
        return rightBounds;
    }

    public Bounds2Di getLeftBounds()
    {
        return leftBounds;
    }

    /**
    The child as written in the lump, with LEAF_FLAG when it is a leaf
    */
    public int getRightChild()
    {
        return rightChild;
    }

    public int getLeftChild()
    {
        return leftChild;
    }

    /**
    The right child (side 0) or the left child (side 1)
    */
    public int getChild(int side)
    {
        return side == 0 ? rightChild : leftChild;
    }

    public Bounds2Di getBounds(int side)
    {
        return side == 0 ? rightBounds : leftBounds;
    }

    public static boolean isLeaf(int child)
    {
        return (child & LEAF_FLAG) != 0;
    }

    /**
    The index of the node or of the leaf that a child names
    */
    public static int indexOf(int child)
    {
        return child & ~LEAF_FLAG;
    }
}
