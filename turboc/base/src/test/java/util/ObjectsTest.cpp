#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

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

VITRAL_TEST_MAIN()
