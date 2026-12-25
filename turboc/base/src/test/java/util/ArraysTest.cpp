#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "java/lang/ArrayIndexOutOfBoundsException.h"
#include "java/lang/Double.h"
#include "java/lang/IllegalArgumentException.h"
#include "java/util/Arrays.h"

/** Compared only by its key. */
class NumberedElement {
  public:
    int key;
    int place;

    NumberedElement(): key(0), place(0) {}
    NumberedElement(int inKey, int inPlace): key(inKey), place(inPlace) {}
};

/** Order of two elements (see _naturalOrderLess in Comparator.h) */
inline int
_naturalOrderLess(const NumberedElement &a, const NumberedElement &b)
{
    return a.key < b.key;
}

// Not a constant, so that the compiler does not warn of the wrong index
extern long indexBeforeTheArray;
long indexBeforeTheArray = -1;

/** From the greatest one. */
class DescendingOrder : public Comparator<int> {
  public:
    virtual int compare(const int &a, const int &b) const { return b - a; }
};

TEST(ArraysTest, SortChangesOnlyTheRange)
{
    double values[5];
    int i;
    for ( i = 0; i < 5; i++ ) {
        values[i] = 5.0 - i;
    }
    Arrays<double>::sort(values, 1, 4);
    EXPECT_EQ(5.0, values[0]);
    EXPECT_EQ(2.0, values[1]);
    EXPECT_EQ(3.0, values[2]);
    EXPECT_EQ(4.0, values[3]);
    EXPECT_EQ(1.0, values[4]);
}

TEST(ArraysTest, SortWithAComparator)
{
    int values[5] = {1, 3, 2, 5, 4};
    DescendingOrder order;
    Arrays<int>::sort(values, 0, 5, order);
    int i;
    for ( i = 0; i < 5; i++ ) {
        EXPECT_EQ(5 - i, values[i]);
    }
    Arrays<int>::sort(values, 0, 5);
    for ( i = 0; i < 5; i++ ) {
        EXPECT_EQ(i + 1, values[i]);
    }
}

TEST(ArraysTest, SortOfNumbersIsTheOneOfDoubleCompareTo)
{
    const double zero = 0.0;
    double values[5];
    values[0] = Double::NaN;
    values[1] = zero;
    values[2] = 2.0;
    values[3] = -zero;
    values[4] = -1.0;
    Arrays<double>::sort(values, 0, 5);
    EXPECT_EQ(-1.0, values[0]);
    EXPECT_EQ(0, Double::compare(-zero, values[1]));
    EXPECT_EQ(0, Double::compare(zero, values[2]));
    EXPECT_EQ(2.0, values[3]);
    EXPECT_TRUE(Double::isNaN(values[4]));
}

TEST(ArraysTest, SortOfALongArrayIsStable)
{
    const int count = 1000;
    static NumberedElement elements[1000];
    int i;
    for ( i = 0; i < count; i++ ) {
        elements[i] = NumberedElement((int)((i * 7919L) % 100), i);
    }
    Arrays<NumberedElement>::sort(elements, 0, count);
    for ( i = 1; i < count; i++ ) {
        ASSERT_LE(elements[i - 1].key, elements[i].key);
        ASSERT_TRUE(elements[i - 1].key != elements[i].key ||
            elements[i - 1].place < elements[i].place);
    }
}

TEST(ArraysTest, FillChangesOnlyTheRange)
{
    int values[4] = {1, 1, 1, 1};
    Arrays<int>::fill(values, 1, 3, 7);
    EXPECT_EQ(1, values[0]);
    EXPECT_EQ(7, values[1]);
    EXPECT_EQ(7, values[2]);
    EXPECT_EQ(1, values[3]);
}

TEST(ArraysTest, WrongRanges)
{
    int values[2] = {1, 2};
#ifndef VSDK_WITHOUT_EXCEPTIONS
    try {
        Arrays<int>::sort(values, 2, 1);
    }
    catch ( const IllegalArgumentException &exception ) {
        EXPECT_STREQ("fromIndex(2) > toIndex(1)", exception.getMessage().c_str());
    }
#endif
    EXPECT_THROW(Arrays<int>::sort(values, 2, 1), IllegalArgumentException);
    EXPECT_THROW(Arrays<int>::fill(values, indexBeforeTheArray, 1, 0), ArrayIndexOutOfBoundsException);
    EXPECT_EQ(1, values[0]);
}

VITRAL_TEST_MAIN()
