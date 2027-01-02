#include <gtest/gtest.h>
#include "java/lang/IllegalArgumentException.h"
#include "java/lang/IndexOutOfBoundsException.h"
#include "vsdk/toolkit/environment/geometry/spatialIndex/bsp/BinarySpacePartitionLeafSet.h"

TEST(BinarySpacePartitionLeafSetTest, given_leavesAtTheEndsOfTheWords_when_eachOneIsAdded_then_onlyItIsInTheSet) {
    const int counts[] = {1, 31, 32, 33, 64, 65};
    for ( const int count : counts ) {
        for ( int added = 0; added < count; added++ ) {
            BinarySpacePartitionLeafSet set(count);
            set.add(added);
            for ( int i = 0; i < count; i++ ) {
                ASSERT_EQ(i == added, set.contains(i)) << count;
            }
        }
    }
}

TEST(BinarySpacePartitionLeafSetTest, given_aCopy_when_itChanges_then_theFirstOneDoesNot) {
    BinarySpacePartitionLeafSet first(40);
    first.add(3);
    BinarySpacePartitionLeafSet copy(first);
    copy.add(35);
    copy.add(3);  // Again: it stays there
    EXPECT_TRUE(copy.contains(3));
    EXPECT_TRUE(copy.contains(35));
    EXPECT_FALSE(first.contains(35));
    first = copy;
    EXPECT_TRUE(first.contains(35));
}

TEST(BinarySpacePartitionLeafSetTest, given_twoSets_when_oneIsAddedToTheOther_then_itHasTheLeavesOfBoth) {
    BinarySpacePartitionLeafSet set(70);
    BinarySpacePartitionLeafSet other(70);
    set.add(0);
    other.add(31);
    other.add(69);
    set.addAll(other);
    for ( int i = 0; i < 70; i++ ) {
        EXPECT_EQ(i == 0 || i == 31 || i == 69, set.contains(i));
        EXPECT_EQ(i == 31 || i == 69, other.contains(i));
    }
}

TEST(BinarySpacePartitionLeafSetTest, given_leavesThatDoNotExist_when_theyAreUsed_then_theyAreNotInTheSet) {
    BinarySpacePartitionLeafSet set(40);
    EXPECT_EQ(40, set.getLeafCount());
    EXPECT_FALSE(set.contains(-1));
    EXPECT_FALSE(set.contains(40));
    EXPECT_THROW(set.add(40), java::IndexOutOfBoundsException);
    EXPECT_THROW(set.add(-1), java::IndexOutOfBoundsException);
    EXPECT_THROW(set.addAll(BinarySpacePartitionLeafSet(41)), java::IllegalArgumentException);
    EXPECT_FALSE(BinarySpacePartitionLeafSet().contains(0));
    EXPECT_THROW(BinarySpacePartitionLeafSet().add(0), java::IndexOutOfBoundsException);
}

TEST(BinarySpacePartitionLeafSetTest, given_twoSets_when_oneRetainsTheOther_then_itHasTheLeavesInBoth) {
    BinarySpacePartitionLeafSet set(70);
    BinarySpacePartitionLeafSet other(70);
    set.add(0);
    set.add(31);
    set.add(69);
    other.add(31);
    other.add(69);
    EXPECT_TRUE(set.containsAll(other));
    EXPECT_FALSE(other.containsAll(set));
    EXPECT_EQ(3, set.getCount());
    set.retainAll(other);
    EXPECT_EQ(2, set.getCount());
    EXPECT_FALSE(set.contains(0));
    EXPECT_TRUE(other.containsAll(set));
    EXPECT_THROW(set.retainAll(BinarySpacePartitionLeafSet(41)), java::IllegalArgumentException);
    EXPECT_THROW(set.containsAll(BinarySpacePartitionLeafSet(41)), java::IllegalArgumentException);
}
