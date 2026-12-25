#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "java/lang/Double.h"
#include "java/lang/IndexOutOfBoundsException.h"
#include "java/lang/String.h"
#include "java/util/ArrayList.txx"
#include "java/util/Objects.h"

struct Point {
    int x;
    Point() : x(0) {}
    explicit Point(int inX) : x(inX) {}
    BOOLEAN equals(const Point &other) const { return x == other.x; }
};

inline BOOLEAN
vsdkEquals(const Point &a, const Point &b) {
    return a.equals(b);
}

TEST(ObjectsTest, EqualsUsesEqualsMethodOrIdentity)
{
    // 1. Arrange
    int value = 1;
    int other = 1;

    // Action
    const BOOLEAN sameStrings = Objects<String>::equals(String("a"), String("a"));
    const BOOLEAN differentStrings = Objects<String>::equals(String("a"), String("b"));
    const BOOLEAN samePoints = Objects<Point>::equals(Point(3), Point(3));
    const BOOLEAN sameIntegers = Objects<int>::equals(4, 4);
    const BOOLEAN sameAddress = Objects<int *>::equals(&value, &value);
    const BOOLEAN differentAddresses = Objects<int *>::equals(&value, &other);

    // Assert
    EXPECT_TRUE(sameStrings);
    EXPECT_FALSE(differentStrings);
    EXPECT_TRUE(samePoints);
    EXPECT_TRUE(sameIntegers);
    EXPECT_TRUE(sameAddress);
    EXPECT_FALSE(differentAddresses);
}

TEST(ObjectsTest, HashCodeIsTheOneOfJava)
{
    // Action / Assert: values of a JVM (JDK 17)
    EXPECT_EQ(0L, Objects<String>::hashCode(String("")));
    EXPECT_EQ(99162322L, Objects<String>::hashCode(String("hello")));
    EXPECT_EQ(-2082818701L, Objects<String>::hashCode(String("the quick brown fox jumps over the lazy dog")));
    EXPECT_EQ(8364L, Objects<String>::hashCode(String("\xE2\x82\xAC")));        // Euro sign
    EXPECT_EQ(1772899L, Objects<String>::hashCode(String("\xF0\x9F\x98\x80"))); // Two UTF-16 units
    EXPECT_EQ(-7L, Objects<int>::hashCode(-7));
    EXPECT_EQ(0L, Objects<long>::hashCode(-1L));
    EXPECT_EQ(123456789L, Objects<long>::hashCode(123456789L));
#ifdef VSDK_HAS_LONG_LONG
    EXPECT_EQ(0L, Objects<long long>::hashCode(-1LL));
    EXPECT_EQ(-2045923535L, Objects<long long>::hashCode(123456789012345LL));
#endif
    EXPECT_EQ(-1074266112L, Objects<double>::hashCode(-1.5));
    EXPECT_EQ(1065353216L, Objects<float>::hashCode(1.0F));
    EXPECT_EQ(2146959360L, Objects<double>::hashCode(Double::NaN));
}

TEST(ObjectsTest, DoublesAreEqualAsBoxedOnes)
{
    // Action / Assert
    EXPECT_TRUE(Objects<double>::equals(Double::NaN, Double::NaN));
    EXPECT_FALSE(Objects<double>::equals(0.0, -0.0));
    EXPECT_TRUE(Objects<double>::equals(1.5, 1.5));
    EXPECT_FALSE(Objects<float>::equals(1.5F, 2.5F));
}

TEST(ObjectsTest, CheckIndexThrowsOutOfTheRange)
{
    // Action / Assert
    EXPECT_EQ(2L, Objects<int>::checkIndex(2, 3));
    EXPECT_THROW(Objects<int>::checkIndex(3, 3), IndexOutOfBoundsException);
    EXPECT_THROW(Objects<int>::checkIndex(-1, 3), IndexOutOfBoundsException);
}

VITRAL_TEST_MAIN()
