#include <gtest/gtest.h>

#include "java/lang/String.h"
#include "java/util/ArrayList.txx"
#include "java/lang/IllegalArgumentException.h"
#include "java/util/ConcurrentModificationException.h"
#include "java/util/LinkedHashSet.h"

TEST(LinkedHashSetTest, AddContainsAndRemove)
{
    java::LinkedHashSet<java::String> set;
    EXPECT_TRUE(set.isEmpty());
    EXPECT_TRUE(set.add("one"));
    EXPECT_TRUE(set.add("two"));
    EXPECT_FALSE(set.add("one"));
    EXPECT_EQ(set.size(), 2);
    EXPECT_TRUE(set.contains("two"));
    EXPECT_FALSE(set.contains("three"));
    EXPECT_TRUE(set.remove("one"));
    EXPECT_FALSE(set.remove("one"));
    EXPECT_EQ(set.size(), 1);
}

TEST(LinkedHashSetTest, IteratesInTheOrderOfInsertion)
{
    java::LinkedHashSet<long> set;
    for ( long i = 0; i < 500; i++ ) {
        set.add((i * 104729) % 1000003);
    }
    long expected = 0;
    auto iterator = set.iterator();
    while ( iterator.hasNext() ) {
        EXPECT_EQ(iterator.next(), (expected * 104729) % 1000003);
        expected++;
    }
    EXPECT_EQ(expected, 500);
}

TEST(LinkedHashSetTest, AddAllSaysWhetherTheSetChanged)
{
    java::LinkedHashSet<int> set;
    set.add(1);
    java::LinkedHashSet<int> other;
    other.add(2);
    other.add(1);
    EXPECT_TRUE(set.addAll(other));
    EXPECT_FALSE(set.addAll(other));
    EXPECT_EQ(set.size(), 2);
    EXPECT_EQ(set.iterator().next(), 1);
}

TEST(LinkedHashSetTest, CopyDoesNotShareElements)
{
    java::LinkedHashSet<int> set;
    for ( int i = 0; i < 40; i++ ) {
        set.add(i);
    }
    java::LinkedHashSet<int> copy;
    copy = set;
    set.clear();
    EXPECT_EQ(copy.size(), 40);
    EXPECT_TRUE(copy.contains(39));
    const java::LinkedHashSet<int> &same = copy;
    copy = same;
    EXPECT_EQ(copy.size(), 40);
}

TEST(LinkedHashSetTest, PointersAreComparedByIdentity)
{
    const int values[2] = {3, 3};
    java::LinkedHashSet<const int*> set;
    EXPECT_TRUE(set.add(&values[0]));
    EXPECT_TRUE(set.add(&values[1]));
    EXPECT_FALSE(set.add(&values[0]));
}

TEST(LinkedHashSetTest, ContainsAllLooksForEveryElementOfTheOtherSet)
{
    java::LinkedHashSet<int> all;
    java::LinkedHashSet<int> some;
    EXPECT_TRUE(all.containsAll(some));
    some.add(2);
    EXPECT_FALSE(all.containsAll(some));
    all.add(1);
    all.add(2);
    EXPECT_TRUE(all.containsAll(some));
    EXPECT_FALSE(some.containsAll(all));
}

TEST(LinkedHashSetTest, NegativeCapacityThrows)
{
    EXPECT_THROW(java::LinkedHashSet<int>(-1), java::IllegalArgumentException);
}

TEST(LinkedHashSetTest, EqualsAndHashCodeDoNotDependOnTheOrder)
{
    java::LinkedHashSet<int> a;
    java::LinkedHashSet<int> b;
    a.add(1);
    a.add(2);
    b.add(2);
    EXPECT_FALSE(a.equals(b));
    b.add(1);
    EXPECT_TRUE(a.equals(b));
    EXPECT_EQ(a.hashCode(), 3);
    EXPECT_EQ(b.hashCode(), 3);
}

TEST(LinkedHashSetTest, IteratorFailsWhenTheSetChanges)
{
    java::LinkedHashSet<int> set;
    set.add(1);
    set.add(2);
    auto iterator = set.iterator();
    iterator.next();
    set.add(2);
    iterator.next();
    iterator = set.iterator();
    set.remove(1);
    EXPECT_THROW(iterator.next(), java::ConcurrentModificationException);
}

TEST(LinkedHashSetTest, given_aSet_when_assigningACopyOrItself_then_itsElements)
{
    // Arrange
    java::LinkedHashSet<int> set;
    set.add(2);
    set.add(1);
    const java::LinkedHashSet<int> &same = set;
    java::LinkedHashSet<int> other;
    other.add(9);

    // Action
    set = same;
    other = set;
    set.add(3);

    // Assert
    ASSERT_EQ(2, other.size());
    EXPECT_EQ(2, other.toArray().get(0));
    EXPECT_EQ(1, other.toArray().get(1));
    EXPECT_FALSE(other.contains(9));
}
