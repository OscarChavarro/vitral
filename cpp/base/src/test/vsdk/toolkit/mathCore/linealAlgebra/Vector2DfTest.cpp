#include "java/lang/IllegalArgumentException.h"
#include <cmath>
#include <gtest/gtest.h>
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector2Dd.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector2Df.h"

TEST(Vector2DfTest, AddAndScale) {
    // Action
    const Vector2Df add = Vector2Df(1.5f, -2.0f).add(Vector2Df(-0.5f, 3.0f));
    const Vector2Df product = Vector2Df(2.0f, -3.0f).multiply(2.5f);

    // Assert
    EXPECT_TRUE(add.epsilonEquals(Vector2Df(1.0f, 1.0f), 1e-6f));
    EXPECT_TRUE(product.epsilonEquals(Vector2Df(5.0f, -7.5f), 1e-5f));
}

TEST(Vector2DfTest, SubtractAndLengthSquared) {
    // Action
    const Vector2Df d = Vector2Df(4.0f, -1.0f).subtract(Vector2Df(1.0f, 3.0f));
    const float lengthSquared = d.lengthSquared();

    // Assert
    EXPECT_EQ(d.x(), 3.0f);
    EXPECT_EQ(d.y(), -4.0f);
    EXPECT_EQ(lengthSquared, 25.0f);
}

const float EPS = 1.0e-6f;

TEST(Vector2DfTest, given_twoVectors_when_adding_then_componentsMatch) {
    struct Case {
        Vector2Df a;
        Vector2Df b;
        Vector2Df expected;
    };
    const Case cases[] = {
        {Vector2Df(1.5f, -2.0f), Vector2Df(-0.5f, 3.0f), Vector2Df(1.0f, 1.0f)},
        {Vector2Df(0.0f, 0.0f), Vector2Df(0.0f, 0.0f), Vector2Df(0.0f, 0.0f)},
        {Vector2Df(1.0e-6f, -1.0e-6f), Vector2Df(-1.0e-6f, 1.0e-6f), Vector2Df(0.0f, 0.0f)}};
    for ( const Case &testCase : cases ) {
        const Vector2Df a = testCase.a;
        const Vector2Df b = testCase.b;
        const Vector2Df expected = testCase.expected;
        // Action
        Vector2Df c = a.add(b);

        // Assert
        EXPECT_TRUE(c.epsilonEquals(expected, EPS));
    }
}

TEST(Vector2DfTest, given_vector_when_scaling_then_componentsAndLengthScale) {
    struct Case {
        Vector2Df v;
        float scalar;
        Vector2Df expected;
    };
    const Case cases[] = {
        {Vector2Df(2.0f, -3.0f), 2.5f, Vector2Df(5.0f, -7.5f)},
        {Vector2Df(0.0f, 0.0f), 9.0f, Vector2Df(0.0f, 0.0f)},
        {Vector2Df(4.0f, -8.0f), 0.0f, Vector2Df(0.0f, 0.0f)}};
    for ( const Case &testCase : cases ) {
        const Vector2Df v = testCase.v;
        const float scalar = testCase.scalar;
        const Vector2Df expected = testCase.expected;
        // Action
        Vector2Df scaled = v.multiply(scalar);

        // Assert
        EXPECT_TRUE(scaled.epsilonEquals(expected, 1.0e-5f));
        EXPECT_NEAR(scaled.length(), std::abs(scalar) * v.length(), 1.0e-5f);
    }
}

TEST(Vector2DfTest, given_vector_when_usingWithMethods_then_originalRemainsImmutable) {
    // 1. Arrange
    Vector2Df v = Vector2Df(3.0f, 4.0f);

    // Action
    Vector2Df withX = v.withX(10.0f);
    Vector2Df withY = v.withY(-1.0f);

    // Assert
    EXPECT_TRUE(withX.epsilonEquals(Vector2Df(10.0f, 4.0f), EPS));
    EXPECT_TRUE(withY.epsilonEquals(Vector2Df(3.0f, -1.0f), EPS));
    EXPECT_TRUE(v.epsilonEquals(Vector2Df(3.0f, 4.0f), EPS));
}

TEST(Vector2DfTest, given_closeVectors_when_epsilonEquals_then_itDependsOnTolerance) {
    // 1. Arrange
    Vector2Df a = Vector2Df(1.0f, 2.0f);
    Vector2Df b = Vector2Df(1.0f + 1.0e-4f, 2.0f - 1.0e-4f);

    // Action
    bool isFirstWithinTolerance = a.epsilonEquals(b, 1.0e-3f);
    bool isSecondWithinTolerance = a.epsilonEquals(b, 1.0e-6f);

    // Assert
    EXPECT_TRUE(isFirstWithinTolerance);
    EXPECT_FALSE(isSecondWithinTolerance);

    // Action / Assert
    EXPECT_THROW(a.epsilonEquals(b, -1.0f), java::IllegalArgumentException);
}

TEST(Vector2DfTest, given_vector_when_constructedFromOthers_then_componentsAreKept) {
    // Action
    const Vector2Df zero = Vector2Df();
    const Vector2Df narrowed = Vector2Df(Vector2Dd(0.1, -2.0));
    const Vector2Df copy = Vector2Df(narrowed);

    // Assert
    EXPECT_EQ(zero.x(), 0);
    EXPECT_EQ(zero.y(), 0);
    EXPECT_EQ(narrowed.x(), 0.1f);
    EXPECT_EQ(narrowed.y(), -2.0f);
    EXPECT_TRUE(copy.epsilonEquals(narrowed, 0.0f));
}

TEST(Vector2DfTest, given_vector_when_epsilonEqualsWithoutTolerance_then_everyComponentCounts) {
    // 1. Arrange
    const Vector2Df vector = Vector2Df(1.0f, 2.0f);

    // Action
    const bool matchesItself = vector.epsilonEquals(Vector2Df(1.0f, 2.0f));
    const bool matchesOtherX = vector.epsilonEquals(Vector2Df(1.1f, 2.0f));
    const bool matchesOtherY = vector.epsilonEquals(Vector2Df(1.0f, 2.1f));

    // Assert
    EXPECT_TRUE(matchesItself);
    EXPECT_FALSE(matchesOtherX);
    EXPECT_FALSE(matchesOtherY);
}
