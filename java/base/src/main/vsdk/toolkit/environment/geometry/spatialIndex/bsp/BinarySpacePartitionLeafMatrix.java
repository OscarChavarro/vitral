package vsdk.toolkit.environment.geometry.spatialIndex.bsp;

import java.util.ArrayList;

/**
A relation between the leaves of a `BinarySpacePartitionTree`: a row for each
leaf, with the set of the leaves that it is related to. Which relation it is (what can be
seen from a leaf, or what can be reached from it) belongs to the program that
fills it. It can have no symmetry.
*/
public final class BinarySpacePartitionLeafMatrix {
    private final ArrayList<BinarySpacePartitionLeafSet> rows;

    /** Without any relation between the `leafCount` leaves */
    public BinarySpacePartitionLeafMatrix(int leafCount)
    {
        rows = new ArrayList<>(leafCount);
        for ( int i = 0; i < leafCount; i++ ) {
            rows.add(new BinarySpacePartitionLeafSet(leafCount));
        }
    }

    public int getLeafCount()
    {
        return rows.size();
    }

    /** The row of the matrix itself, only to be read: a program that changes it makes a copy */
    public BinarySpacePartitionLeafSet getRow(int leaf)
    {
        return rows.get(leaf);
    }

    public boolean contains(int leaf, int other)
    {
        return rows.get(leaf).contains(other);
    }

    /** @throws IndexOutOfBoundsException if one of the leaves does not exist */
    public void add(int leaf, int other)
    {
        rows.get(leaf).add(other);
    }
}
