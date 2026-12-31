#include "java/lang/IllegalStateException.h"
#include "java/util/Arrays.h"

#include <gtest/gtest.h>

#include <cmath>

#include "java/lang/ArrayIndexOutOfBoundsException.h"
#include "java/lang/Double.h"

static const float NOT_A_NUMBER = static_cast<float>(java::Double::NaN);

namespace {
/** Compared only by its key. */
class Numbered {
  public:
    Numbered() : key(0), place(0) {}
    Numbered(const int key, const int place) : key(key), place(place) {}

    int compareTo(const Numbered &other) const { return key - other.key; }

    int key;
    int place;
};
}

TEST(ArraysTest, SortChangesOnlyTheRange)
{
    double values[] = {5.0, 4.0, 3.0, 2.0, 1.0};
    java::Arrays::sort(values, 1, 4);
    const double expected[] = {5.0, 2.0, 3.0, 4.0, 1.0};
    for ( int i = 0; i < 5; i++ ) {
        EXPECT_EQ(values[i], expected[i]);
    }
    java::Arrays::sort(values, 2, 2);
    EXPECT_EQ(values[2], 3.0);
    EXPECT_THROW(java::Arrays::sort(values, 3, 2), java::IllegalArgumentException);
}

TEST(ArraysTest, SortOfObjectsIsStable)
{
    Numbered objects[] = {Numbered(2, 0), Numbered(1, 1), Numbered(2, 2), Numbered(1, 3), Numbered(2, 4)};
    java::Arrays::sort(objects, 0, 5);
    const int places[] = {1, 3, 0, 2, 4};
    for ( int i = 0; i < 5; i++ ) {
        EXPECT_EQ(objects[i].place, places[i]);
    }
}

TEST(ArraysTest, SortWithAComparator)
{
    int values[] = {1, 3, 2, 5, 4};
    java::Arrays::sort(values, 0, 5, [](const int &a, const int &b) { return b - a; });
    for ( int i = 0; i < 5; i++ ) {
        EXPECT_EQ(values[i], 5 - i);
    }
    java::Arrays::sort(values, 0, 5, [](const int &a, const int &b) { return a < b; });
    for ( int i = 0; i < 5; i++ ) {
        EXPECT_EQ(values[i], i + 1);
    }
}

TEST(ArraysTest, FillChangesOnlyTheRange)
{
    int values[] = {1, 1, 1, 1};
    java::Arrays::fill(values, 1, 3, 7);
    EXPECT_EQ(values[0], 1);
    EXPECT_EQ(values[1], 7);
    EXPECT_EQ(values[2], 7);
    EXPECT_EQ(values[3], 1);
    EXPECT_THROW(java::Arrays::fill(values, 2, 1, 0), java::IllegalArgumentException);
}

TEST(ArraysTest, SortOfNumbersIsTheOneOfDoubleCompareTo)
{
    const double nan = java::Double::NaN;
    double values[] = {nan, 0.0, 2.0, -0.0, nan, -1.0, 0.0, -0.0};
    java::Arrays::sort(values, 0, 8);
    EXPECT_EQ(values[0], -1.0);
    EXPECT_TRUE(std::signbit(values[1]) && std::signbit(values[2]));
    EXPECT_FALSE(std::signbit(values[3]) || std::signbit(values[4]));
    EXPECT_EQ(values[5], 2.0);
    EXPECT_TRUE(std::isnan(values[6]) && std::isnan(values[7]));
}

TEST(ArraysTest, WrongRanges)
{
    int values[] = {1, 2};
    try {
        java::Arrays::sort(values, 2, 1);
        FAIL();
    }
    catch ( const java::IllegalArgumentException &exception ) {
        EXPECT_STREQ(exception.getMessage().c_str(), "fromIndex(2) > toIndex(1)");
    }
    EXPECT_THROW(java::Arrays::fill(values, -1, 1, 0), java::ArrayIndexOutOfBoundsException);
}

TEST(ArraysTest, NullComparatorIsTheNaturalOrder)
{
    int values[] = {3, 1, 2};
    java::Arrays::sort(values, 0, 3, nullptr);
    EXPECT_EQ(values[0], 1);
    EXPECT_EQ(values[2], 3);
}

TEST(ArraysTest, SortOfALongArray)
{
    const int count = 1000;
    Numbered objects[count];
    double numbers[count];
    for ( int i = 0; i < count; i++ ) {
        objects[i] = Numbered((i * 7919) % 100, i);
        numbers[i] = (i * 7919) % count;
    }
    java::Arrays::sort(objects, 0, count);
    java::Arrays::sort(numbers, 0, count);
    for ( int i = 1; i < count; i++ ) {
        ASSERT_LE(objects[i - 1].key, objects[i].key);
        ASSERT_TRUE(objects[i - 1].key != objects[i].key || objects[i - 1].place < objects[i].place);
        ASSERT_LT(numbers[i - 1], numbers[i]);
    }
}

TEST(ArraysTest, given_floats_when_sorting_then_theOrderOfFloatCompareTo)
{
    // Arrange
    float numbers[] = {0.0f, NOT_A_NUMBER, -1.0f, -0.0f, 3.0f};

    // Action
    java::Arrays::sort(numbers, 0, 5);

    // Assert
    EXPECT_EQ(-1.0f, numbers[0]);
    EXPECT_TRUE(std::signbit(numbers[1]));
    EXPECT_FALSE(std::signbit(numbers[2]));
    EXPECT_EQ(3.0f, numbers[3]);
    EXPECT_NE(numbers[4], numbers[4]);
}

/// The two halves are already in order, one after the other: they are not merged
TEST(ArraysTest, given_anArrayInOrder_when_sorting_then_itDoesNotChange)
{
    int numbers[100];
    for ( int i = 0; i < 100; i++ ) {
        numbers[i] = i;
    }
    java::Arrays::sort(numbers, 0, 100);
    for ( int i = 0; i < 100; i++ ) {
        EXPECT_EQ(i, numbers[i]);
    }
}

namespace {

/// Its order throws when both numbers are negative
class FragileNumber {
  private:
    int number;

  public:
    FragileNumber(): number(0) {}
    explicit FragileNumber(int inNumber): number(inNumber) {}

    int
    compareTo(const FragileNumber &other) const
    {
        if ( number < 0 && other.number < 0 ) {
            throw java::IllegalStateException("not comparable");
        }
        return number - other.number;
    }
};

}

TEST(ArraysTest, given_anOrderThatThrows_when_sorting_then_theCallerGetsTheException)
{
    FragileNumber numbers[100];
    for ( int i = 0; i < 100; i++ ) {
        numbers[i] = FragileNumber(i >= 98 ? -i : i);
    }
    EXPECT_THROW(java::Arrays::sort(numbers, 0, 100), java::IllegalStateException);
}
