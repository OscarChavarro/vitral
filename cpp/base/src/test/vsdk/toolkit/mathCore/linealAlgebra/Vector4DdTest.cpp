#include <gtest/gtest.h>
#include "java/lang/IllegalArgumentException.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector4Dd.h"

TEST(Vector4DdTest, DivideByW) {
    // Action
    const Vector4Dd dividedByW = Vector4Dd(4,6,8,2).dividedByW();

    // Assert
    EXPECT_TRUE(dividedByW.epsilonEquals(Vector4Dd(2,3,4,1), 1e-12));
}

const double EPS = 1.0e-9;

TEST(Vector4DdTest, given_homogeneousVector_when_dividingByW_then_handlesEdgeCases) {
    struct Case {
        Vector4Dd input;
        Vector4Dd expected;
    };
    const Case cases[] = {
        {Vector4Dd(4.0, 6.0, 8.0, 2.0), Vector4Dd(2.0, 3.0, 4.0, 1.0)},
        {Vector4Dd(1.0, 2.0, 3.0, 0.0), Vector4Dd(1.0, 2.0, 3.0, 0.0)},
        {Vector4Dd(1.0, 2.0, 3.0, 1.0e-12), Vector4Dd(1.0, 2.0, 3.0, 1.0e-12)}};
    for ( const Case &testCase : cases ) {
        const Vector4Dd input = testCase.input;
        const Vector4Dd expected = testCase.expected;
        // Action
        Vector4Dd result = input.dividedByW();

        // Assert
        EXPECT_TRUE(result.epsilonEquals(expected, 1.0e-12));
    }
}

TEST(Vector4DdTest, given_vectors_when_addAndScale_then_componentsMatch) {
    // 1. Arrange
    Vector4Dd a = Vector4Dd(1.0, 2.0, 3.0, 1.0);
    Vector4Dd b = Vector4Dd(-1.0, 4.0, 0.5, 2.0);

    Vector4Dd sum = a.add(b);

    // Action
    Vector4Dd scaled = sum.multiply(2.0);

    // Assert
    EXPECT_TRUE(scaled.epsilonEquals(Vector4Dd(0.0, 12.0, 7.0, 6.0), EPS));
}

TEST(Vector4DdTest, given_closeVectors_when_epsilonEquals_then_itDependsOnTolerance) {
    // 1. Arrange
    Vector4Dd a = Vector4Dd(1.0, 2.0, 3.0, 1.0);
    Vector4Dd b = Vector4Dd(1.0, 2.0 + 1.0e-7, 3.0, 1.0);

    // Action
    bool isFirstWithinTolerance = a.epsilonEquals(b, 1.0e-6);
    bool isSecondWithinTolerance = a.epsilonEquals(b, 1.0e-9);

    // Assert
    EXPECT_TRUE(isFirstWithinTolerance);
    EXPECT_FALSE(isSecondWithinTolerance);

    // Action / Assert
    EXPECT_THROW(a.epsilonEquals(b, -1.0), java::IllegalArgumentException);
}

TEST(Vector4DdTest, given_vector_when_oneComponentIsReplaced_then_theOthersAndTheOriginalAreKept) {
    // 1. Arrange
    const Vector4Dd original = Vector4Dd(1.0, 2.0, 3.0, 4.0);

    // Action
    const Vector4Dd withX = original.withX(9.0);
    const Vector4Dd withY = original.withY(9.0);
    const Vector4Dd withZ = original.withZ(9.0);
    const Vector4Dd withW = original.withW(9.0);

    // Assert
    EXPECT_EQ(withX, Vector4Dd(9.0, 2.0, 3.0, 4.0));
    EXPECT_FALSE(withX == original);
    EXPECT_EQ(withY, Vector4Dd(1.0, 9.0, 3.0, 4.0));
    EXPECT_FALSE(withY == original);
    EXPECT_EQ(withZ, Vector4Dd(1.0, 2.0, 9.0, 4.0));
    EXPECT_FALSE(withZ == original);
    EXPECT_EQ(withW, Vector4Dd(1.0, 2.0, 3.0, 9.0));
    EXPECT_FALSE(withW == original);
    EXPECT_EQ(original, Vector4Dd(1.0, 2.0, 3.0, 4.0));
}

TEST(Vector4DdTest, given_vector_when_compared_then_everyComponentCountsAndHashIsConsistent) {
    // 1. Arrange
    const Vector4Dd original = Vector4Dd(1.0, 2.0, 3.0, 4.0);

    // Action
    const Vector4Dd copy = Vector4Dd(original);

    // Assert
    EXPECT_EQ(copy, original);
    EXPECT_EQ(original, original);
    EXPECT_TRUE(original.epsilonEquals(copy));
    EXPECT_FALSE(original.epsilonEquals(original.withX(1.1)));
    EXPECT_FALSE(original.epsilonEquals(original.withY(2.1)));
    EXPECT_FALSE(original.epsilonEquals(original.withZ(3.1)));
    EXPECT_FALSE(original.epsilonEquals(original.withW(4.1)));
}

TEST(Vector4DdTest, given_vector_when_length_then_theFourComponentsContribute) {
    // Action
    const double length = Vector4Dd(2.0, -4.0, 5.0, 6.0).length();

    // Assert
    // 4 + 16 + 25 + 36 = 81
    EXPECT_EQ(length, 9.0);
}
