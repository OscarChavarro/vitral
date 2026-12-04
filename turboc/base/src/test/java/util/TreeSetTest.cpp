#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "java/util/ArrayList.txx"
#include "java/util/Iterator.h"
#include "java/util/NoSuchElementException.h"
#include "java/util/TreeSet.txx"

TEST(TreeSetTest, IteratorFirstLastAndCopyToList)
{
    // 1. Arrange
    TreeSet<long> set;
    set.add(30);
    set.add(10);
    set.add(20);

    // Action
    const long first = set.first();
    const long last = set.last();

    // Assert
    EXPECT_EQ(10, first);
    EXPECT_EQ(30, last);

    // Action / Assert
    Iterator<long> iterator = set.iterator();
    long expected = 10;
    while ( iterator.hasNext() ) {
        EXPECT_EQ(expected, iterator.next());
        expected += 10;
    }
    EXPECT_THROW(iterator.next(), NoSuchElementException);
}
// C++ port note: `ArrayList<T>(set)` of cpp needs a member template

TEST(TreeSetTest, ListIsBuiltFromTheIteratorInOrder)
{
    // 1. Arrange
    TreeSet<double> values;
    values.add(2.5);
    values.add(-1.0);

    // Action
    ArrayList<double> list(values.iterator());

    // Assert
    ASSERT_EQ(2, list.size());
    EXPECT_EQ(-1.0, list.get(0));
    EXPECT_EQ(2.5, list.get(1));
}

TEST(TreeSetTest, FirstOfAnEmptySetThrows)
{
    // 1. Arrange
    TreeSet<int> empty;

    // Action / Assert
    EXPECT_THROW(empty.first(), NoSuchElementException);
}

VITRAL_TEST_MAIN()
