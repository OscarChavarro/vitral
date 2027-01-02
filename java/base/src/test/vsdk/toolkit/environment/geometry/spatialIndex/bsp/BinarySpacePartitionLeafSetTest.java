package vsdk.toolkit.environment.geometry.spatialIndex.bsp;

import org.junit.jupiter.api.Test;

import static vsdk.toolkit.GTestAssertions.expectEq;
import static vsdk.toolkit.GTestAssertions.expectFalse;
import static vsdk.toolkit.GTestAssertions.expectThrow;
import static vsdk.toolkit.GTestAssertions.expectTrue;

/**
Port of
`cpp/base/src/test/vsdk/toolkit/environment/geometry/spatialIndex/bsp/BinarySpacePartitionLeafSetTest.cpp`;
each test method has the name of its cpp test.
*/
class BinarySpacePartitionLeafSetTest
{
    @Test
    void given_leavesAtTheEndsOfTheWords_when_eachOneIsAdded_then_onlyItIsInTheSet()
    {
        final int[] counts = {1, 31, 32, 33, 64, 65};
        for ( final int count : counts ) {
            for ( int added = 0; added < count; added++ ) {
                final BinarySpacePartitionLeafSet set = new BinarySpacePartitionLeafSet(count);
                set.add(added);
                for ( int i = 0; i < count; i++ ) {
                    expectEq(i == added, set.contains(i), "" + count);
                }
            }
        }
    }

    @Test
    void given_aCopy_when_itChanges_then_theFirstOneDoesNot()
    {
        BinarySpacePartitionLeafSet first = new BinarySpacePartitionLeafSet(40);
        first.add(3);
        final BinarySpacePartitionLeafSet copy = new BinarySpacePartitionLeafSet(first);
        copy.add(35);
        copy.add(3);  // Again: it stays there
        expectTrue(copy.contains(3));
        expectTrue(copy.contains(35));
        expectFalse(first.contains(35));
        first = new BinarySpacePartitionLeafSet(copy);
        expectTrue(first.contains(35));
    }

    @Test
    void given_twoSets_when_oneIsAddedToTheOther_then_itHasTheLeavesOfBoth()
    {
        final BinarySpacePartitionLeafSet set = new BinarySpacePartitionLeafSet(70);
        final BinarySpacePartitionLeafSet other = new BinarySpacePartitionLeafSet(70);
        set.add(0);
        other.add(31);
        other.add(69);
        set.addAll(other);
        for ( int i = 0; i < 70; i++ ) {
            expectEq(i == 0 || i == 31 || i == 69, set.contains(i));
            expectEq(i == 31 || i == 69, other.contains(i));
        }
    }

    @Test
    void given_leavesThatDoNotExist_when_theyAreUsed_then_theyAreNotInTheSet()
    {
        final BinarySpacePartitionLeafSet set = new BinarySpacePartitionLeafSet(40);
        expectEq(40, set.getLeafCount());
        expectFalse(set.contains(-1));
        expectFalse(set.contains(40));
        expectThrow(IndexOutOfBoundsException.class, () -> set.add(40));
        expectThrow(IndexOutOfBoundsException.class, () -> set.add(-1));
        expectThrow(IllegalArgumentException.class, () -> set.addAll(new BinarySpacePartitionLeafSet(41)));
        expectFalse(new BinarySpacePartitionLeafSet().contains(0));
        expectThrow(IndexOutOfBoundsException.class, () -> new BinarySpacePartitionLeafSet().add(0));
    }

    @Test
    void given_twoSets_when_oneRetainsTheOther_then_itHasTheLeavesInBoth()
    {
        final BinarySpacePartitionLeafSet set = new BinarySpacePartitionLeafSet(70);
        final BinarySpacePartitionLeafSet other = new BinarySpacePartitionLeafSet(70);
        set.add(0);
        set.add(31);
        set.add(69);
        other.add(31);
        other.add(69);
        expectTrue(set.containsAll(other));
        expectFalse(other.containsAll(set));
        expectEq(3, set.getCount());
        set.retainAll(other);
        expectEq(2, set.getCount());
        expectFalse(set.contains(0));
        expectTrue(other.containsAll(set));
        expectThrow(IllegalArgumentException.class, () -> set.retainAll(new BinarySpacePartitionLeafSet(41)));
        expectThrow(IllegalArgumentException.class, () -> set.containsAll(new BinarySpacePartitionLeafSet(41)));
    }
}
