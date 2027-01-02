package vsdk.toolkit.environment.geometry.spatialIndex.bsp;

import java.util.Objects;

/**
A set of leaves of a `BinarySpacePartitionTree`, with one bit for each leaf: the
bit i % 32 of the word i / 32 is the leaf i.
*/
public final class BinarySpacePartitionLeafSet {
    private final int leafCount;
    private final int[] words;

    /** A set that cannot have any leaf */
    public BinarySpacePartitionLeafSet()
    {
        this(0);
    }

    /** An empty set of the leaves from 0 to `leafCount` - 1 */
    public BinarySpacePartitionLeafSet(int leafCount)
    {
        this.leafCount = leafCount;
        words = new int[(leafCount + 31) >> 5];
    }

    /** A copy: later changes of one of the sets do not reach the other */
    public BinarySpacePartitionLeafSet(BinarySpacePartitionLeafSet other)
    {
        leafCount = other.leafCount;
        words = other.words.clone();
    }

    /** The leaves that can be in the set */
    public int getLeafCount()
    {
        return leafCount;
    }

    /** The leaves that are in the set */
    public int getCount()
    {
        int count = 0;
        for ( int i = 0; i < leafCount; i++ ) {
            count += contains(i) ? 1 : 0;
        }
        return count;
    }

    /** False also for the leaves that cannot be in the set */
    public boolean contains(int leaf)
    {
        return leaf >= 0 && leaf < leafCount && ((words[leaf >> 5] >>> (leaf & 31)) & 1) != 0;
    }

    /** @throws IndexOutOfBoundsException if the leaf cannot be in the set */
    public void add(int leaf)
    {
        Objects.checkIndex(leaf, leafCount);
        words[leaf >> 5] |= 1 << (leaf & 31);
    }

    /** @throws IllegalArgumentException if the other set is of another number of leaves */
    public void addAll(BinarySpacePartitionLeafSet other)
    {
        checkLeafCount(other);
        for ( int i = 0; i < words.length; i++ ) {
            words[i] |= other.words[i];
        }
    }

    /**
    Leaves only what is also in the other set
    @throws IllegalArgumentException if the other set is of another number of leaves
    */
    public void retainAll(BinarySpacePartitionLeafSet other)
    {
        checkLeafCount(other);
        for ( int i = 0; i < words.length; i++ ) {
            words[i] &= other.words[i];
        }
    }

    /** @throws IllegalArgumentException if the other set is of another number of leaves */
    public boolean containsAll(BinarySpacePartitionLeafSet other)
    {
        checkLeafCount(other);
        for ( int i = 0; i < words.length; i++ ) {
            if ( (other.words[i] & ~words[i]) != 0 ) {
                return false;
            }
        }
        return true;
    }

    private void checkLeafCount(BinarySpacePartitionLeafSet other)
    {
        if ( other.leafCount != leafCount ) {
            throw new IllegalArgumentException("The sets are of trees with another number of leaves");
        }
    }
}
