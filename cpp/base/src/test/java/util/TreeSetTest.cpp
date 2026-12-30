#include <gtest/gtest.h>
#include "java/lang/Double.h"
#include "java/util/ArrayList.txx"
#include "java/util/Iterator.h"
#include "java/util/NoSuchElementException.h"
#include "java/util/PriorityQueue.txx"
#include "java/util/TreeMap.txx"
#include "java/util/TreeSet.txx"

TEST(TreeSetTest, IteratorFirstLastAndCopyToList)
{
    // 1. Arrange
    java::TreeSet<long> set;
    long expected = 10;
    java::TreeSet<double> values;
    values.add(2.5);
    values.add(-1.0);
    java::ArrayList<double> list(values);
    java::TreeSet<int> empty;

    // Action
    set.add(30);
    set.add(10);
    set.add(20);

    // Assert
    EXPECT_EQ(10, set.first());
    EXPECT_EQ(30, set.last());

    // Action
    java::Iterator<long> iterator = set.iterator();

    // Action / Assert
    while ( iterator.hasNext() ) {
        EXPECT_EQ(expected, iterator.next());
        expected += 10;
    }
    EXPECT_THROW(iterator.next(), java::NoSuchElementException);

    // Assert
    ASSERT_EQ(2, list.size());
    EXPECT_EQ(-1.0, list.get(0));
    EXPECT_EQ(2.5, list.get(1));

    // Action / Assert
    EXPECT_THROW(empty.first(), java::NoSuchElementException);
}

TEST(TreeSetTest, given_decimals_when_adding_then_theyHaveTheOrderOfFloatCompareTo)
{
    // Arrange
    const float nan = static_cast<float>(+java::Double::NaN);
    java::TreeSet<float> set;

    // Action / Assert
    EXPECT_TRUE(set.add(nan));
    EXPECT_TRUE(set.add(0.0f));
    EXPECT_TRUE(set.add(-0.0f));
    EXPECT_FALSE(set.add(nan));
    EXPECT_FALSE(set.add(-0.0f));
    EXPECT_EQ(3, set.size());
    EXPECT_FALSE(set.contains(1.0f));
    EXPECT_TRUE(set.remove(-0.0f));
    EXPECT_TRUE(set.contains(0.0f));
}

TEST(TreeSetTest, given_aSet_when_elementsAreRemoved_then_theOtherOnesKeepTheirOrder)
{
    // Arrange
    java::TreeSet<int> set;
    for ( int i = 0; i < 100; i++ ) {
        EXPECT_TRUE(set.add(i * 37 % 100));
    }
    const java::TreeSet<int> copy(set);

    // Act
    for ( int i = 0; i < 100; i += 2 ) {
        EXPECT_TRUE(set.remove(i));
        EXPECT_FALSE(set.remove(i));
    }

    // Assert
    const java::ArrayList<int> elements = set.toArray();
    ASSERT_EQ(50, elements.size());
    java::Iterator<int> iterator = set.iterator();
    for ( int i = 0; i < 50; i++ ) {
        EXPECT_EQ(2 * i + 1, elements.get(i));
        ASSERT_TRUE(iterator.hasNext());
        EXPECT_EQ(2 * i + 1, iterator.next());
    }
    EXPECT_FALSE(iterator.hasNext());
    EXPECT_EQ(1, set.first());
    EXPECT_EQ(99, set.last());
    EXPECT_EQ(100, copy.size());
    EXPECT_FALSE(set.equals(copy));
    for ( int i = 98; i >= 0; i -= 2 ) {
        set.add(i);
    }
    EXPECT_TRUE(set.equals(copy));
}
