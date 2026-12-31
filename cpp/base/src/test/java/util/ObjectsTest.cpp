#include <gtest/gtest.h>
#include "java/lang/Double.h"
#include "java/lang/String.h"
#include "java/util/ArrayList.txx"
#include "java/util/Objects.h"
#include "java/util/PriorityQueue.txx"
#include "java/util/TreeMap.txx"
#include "java/util/TreeSet.txx"

static const float NOT_A_NUMBER = static_cast<float>(java::Double::NaN);

namespace {

struct Point {
    int x;
    Point() : x(0) {}
    explicit Point(int inX) : x(inX) {}
    bool equals(const Point &other) const { return x == other.x; }
};

}

TEST(ObjectsTest, EqualsUsesEqualsMethodOrIdentity)
{
    // 1. Arrange
    int value = 1;
    int other = 1;

    // Action
    const bool equal1 = java::Objects::equals(java::String("a"), java::String("a"));
    const bool equal2 = java::Objects::equals(java::String("a"), java::String("b"));
    const bool equal3 = java::Objects::equals(Point(3), Point(3));
    const bool equal4 = java::Objects::equals(4, 4);
    const bool equal5 = java::Objects::equals(&value, &value);
    const bool equal6 = java::Objects::equals(&value, &other);

    // Assert
    EXPECT_TRUE(equal1);
    EXPECT_FALSE(equal2);
    EXPECT_TRUE(equal3);
    EXPECT_TRUE(equal4);
    EXPECT_TRUE(equal5);
    EXPECT_FALSE(equal6);
}

TEST(ObjectsTest, HashCodeIsTheOneOfJava)
{
    // Action / Assert: values of a JVM (JDK 17)
    EXPECT_EQ(0, java::Objects::hashCode(java::String("")));
    EXPECT_EQ(99162322, java::Objects::hashCode(java::String("hello")));
    EXPECT_EQ(-2082818701, java::Objects::hashCode(java::String("the quick brown fox jumps over the lazy dog")));
    EXPECT_EQ(8364, java::Objects::hashCode(java::String("\xE2\x82\xAC")));        // Euro sign
    EXPECT_EQ(1772899, java::Objects::hashCode(java::String("\xF0\x9F\x98\x80"))); // Two UTF-16 units
    EXPECT_EQ(-7, java::Objects::hashCode(-7));
    EXPECT_EQ(0, java::Objects::hashCode(-1LL));
    EXPECT_EQ(-2045923535, java::Objects::hashCode(123456789012345LL));
    EXPECT_EQ(-1074266112, java::Objects::hashCode(-1.5));
    EXPECT_EQ(1065353216, java::Objects::hashCode(1.0f));
    EXPECT_EQ(2146959360, java::Objects::hashCode(java::Double::NaN));
    EXPECT_EQ(1231, java::Objects::hashCode(true));
}

TEST(ObjectsTest, DoublesAreEqualAsBoxedOnes)
{
    // Action / Assert
    EXPECT_TRUE(java::Objects::equals(+java::Double::NaN, +java::Double::NaN));
    EXPECT_FALSE(java::Objects::equals(0.0, -0.0));
    EXPECT_TRUE(java::Objects::equals(1.5, 1.5));
}

TEST(ObjectsTest, given_theOtherPrimitiveTypes_when_hashing_then_theHashOfTheirBoxes)
{
    EXPECT_EQ(65, java::Objects::hashCode('A'));
    EXPECT_EQ(-3, java::Objects::hashCode(static_cast<signed char>(-3)));
    EXPECT_EQ(253, java::Objects::hashCode(static_cast<unsigned char>(253)));
    EXPECT_EQ(-300, java::Objects::hashCode(static_cast<short>(-300)));
    EXPECT_EQ(65000, java::Objects::hashCode(static_cast<unsigned short>(65000)));
    EXPECT_EQ(-1, java::Objects::hashCode(0xFFFFFFFFU));
    EXPECT_EQ(1, java::Objects::hashCode((1UL << 31 << 1) + (sizeof(long) > 4 ? 0UL : 1UL)));
    EXPECT_EQ(2143289344, java::Objects::hashCode(NOT_A_NUMBER));
    EXPECT_EQ(1069547520, java::Objects::hashCode(1.5f));
}

TEST(ObjectsTest, given_floats_when_comparing_then_asFloatEquals)
{
    EXPECT_TRUE(java::Objects::equals(1.5f, 1.5f));
    EXPECT_FALSE(java::Objects::equals(1.5f, 2.5f));
    EXPECT_FALSE(java::Objects::equals(0.0f, -0.0f));
    EXPECT_TRUE(java::Objects::equals(-0.0f, -0.0f));
    EXPECT_TRUE(java::Objects::equals(NOT_A_NUMBER, NOT_A_NUMBER));
}
