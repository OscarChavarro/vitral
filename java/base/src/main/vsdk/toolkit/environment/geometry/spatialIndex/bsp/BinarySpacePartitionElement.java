package vsdk.toolkit.environment.geometry.spatialIndex.bsp;

/**
An element of a `BinarySpacePartitionTree`: one of its nodes or one of its
leaves, by its index among those of its kind, or none. It is how a program
names a part of the tree when it asks something about it.
Immutable value.
*/
public final class BinarySpacePartitionElement {
    private static final int NONE = Integer.MIN_VALUE;

    // The index of a node, -1 minus the index of a leaf, or `NONE`
    private final int code;

    private BinarySpacePartitionElement(int code)
    {
        this.code = code;
    }

    /** No element */
    public BinarySpacePartitionElement()
    {
        this(NONE);
    }

    public static BinarySpacePartitionElement ofNode(int index)
    {
        return new BinarySpacePartitionElement(index);
    }

    public static BinarySpacePartitionElement ofLeaf(int index)
    {
        return new BinarySpacePartitionElement(-1 - index);
    }

    public boolean isNone()
    {
        return code == NONE;
    }

    public boolean isNode()
    {
        return code >= 0;
    }

    public boolean isLeaf()
    {
        return code < 0 && code != NONE;
    }

    /** The index among the nodes or among the leaves; it has no meaning for no element */
    public int getIndex()
    {
        return code >= 0 ? code : -1 - code;
    }

    public boolean equals(BinarySpacePartitionElement other)
    {
        return other != null && code == other.code;
    }

    @Override
    public boolean equals(Object other)
    {
        return other instanceof BinarySpacePartitionElement element && equals(element);
    }

    @Override
    public int hashCode()
    {
        return code;
    }
}
