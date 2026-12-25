#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "java/lang/IllegalArgumentException.h"
#include "java/lang/String.h"
#include "java/util/ConcurrentModificationException.h"
#include "java/util/LinkedHashSet.h"

TEST(LinkedHashSetTest, AddContainsAndRemove)
{
    LinkedHashSet<String> set;
    EXPECT_TRUE(set.isEmpty());
    EXPECT_TRUE(set.add(String("one")));
    EXPECT_TRUE(set.add(String("two")));
    EXPECT_FALSE(set.add(String("one")));
    EXPECT_EQ(2, set.size());
    EXPECT_TRUE(set.contains(String("two")));
    EXPECT_TRUE(set.remove(String("one")));
    EXPECT_FALSE(set.remove(String("one")));
    EXPECT_FALSE(set.contains(String("one")));
}

TEST(LinkedHashSetTest, IteratesInTheOrderOfInsertion)
{
    LinkedHashSet<long> set;
    long i;
    for ( i = 0; i < 500; i++ ) {
        set.add((i * 104729L) % 1000003L);
    }
    long expected = 0;
    _LinkedKeyIterator<long, BOOLEAN> iterator = set.iterator();
    while ( iterator.hasNext() ) {
        EXPECT_EQ((expected * 104729L) % 1000003L, iterator.next());
        expected++;
    }
    EXPECT_EQ(500, expected);
}

TEST(LinkedHashSetTest, ContainsAllAndAddAll)
{
    LinkedHashSet<int> set;
    LinkedHashSet<int> other;
    EXPECT_TRUE(set.containsAll(other));
    set.add(1);
    other.add(2);
    other.add(1);
    EXPECT_FALSE(set.containsAll(other));
    EXPECT_TRUE(set.addAll(other));
    EXPECT_FALSE(set.addAll(other));
    EXPECT_TRUE(set.containsAll(other));
    EXPECT_EQ(1, set.iterator().next());
}

TEST(LinkedHashSetTest, CopyDoesNotShareElements)
{
    LinkedHashSet<int> set;
    for ( int i = 0; i < 40; i++ ) {
        set.add(i);
    }
    LinkedHashSet<int> copy;
    copy = set;
    set.clear();
    EXPECT_EQ(40, copy.size());
    EXPECT_TRUE(copy.contains(39));
}

TEST(LinkedHashSetTest, NegativeCapacityThrows)
{
    EXPECT_THROW(LinkedHashSet<int> set(-1), IllegalArgumentException);
}

TEST(LinkedHashSetTest, EqualsAndHashCodeDoNotDependOnTheOrder)
{
    LinkedHashSet<int> a;
    LinkedHashSet<int> b;
    a.add(1);
    a.add(2);
    b.add(2);
    EXPECT_FALSE(a.equals(b));
    b.add(1);
    EXPECT_TRUE(a.equals(b));
    EXPECT_EQ(3, a.hashCode());
    EXPECT_EQ(3, b.hashCode());
}

TEST(LinkedHashSetTest, IteratorFailsWhenTheSetChanges)
{
    LinkedHashSet<int> set;
    set.add(1);
    set.add(2);
    _LinkedKeyIterator<int, BOOLEAN> iterator = set.iterator();
    iterator.next();
    set.add(2);
    EXPECT_EQ(2, iterator.next());
    iterator = set.iterator();
    set.remove(1);
    EXPECT_THROW(iterator.next(), ConcurrentModificationException);
}

VITRAL_TEST_MAIN()
