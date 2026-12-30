#include "java/lang/IllegalArgumentException.h"
#include <memory>
#include <cmath>
#include <gtest/gtest.h>
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector2Dd.h"

TEST(Vector2DdTest, AddAndScale) {
    // Action
    const Vector2Dd add = Vector2Dd(1.5, -2.0).add(Vector2Dd(-0.5, 3.0));
    const Vector2Dd product = Vector2Dd(2.0, -3.0).multiply(2.5);

    // Assert
    EXPECT_TRUE(add.epsilonEquals(Vector2Dd(1.0, 1.0), 1e-9));
    EXPECT_TRUE(product.epsilonEquals(Vector2Dd(5.0, -7.5), 1e-12));
}

TEST(Vector2DdTest, SubtractAndLengthSquared) {
    // Action
    const Vector2Dd d = Vector2Dd(4.0, -1.0).subtract(Vector2Dd(1.0, 3.0));
    const double lengthSquared = d.lengthSquared();

    // Assert
    EXPECT_EQ(d.x(), 3.0);
    EXPECT_EQ(d.y(), -4.0);
    EXPECT_EQ(lengthSquared, 25.0);
}

const double EPS = 1.0e-9;

TEST(Vector2DdTest, given_twoVectors_when_adding_then_componentsMatch) {
    struct Case {
        Vector2Dd a;
        Vector2Dd b;
        Vector2Dd expected;
    };
    const Case cases[] = {
        {Vector2Dd(1.5, -2.0), Vector2Dd(-0.5, 3.0), Vector2Dd(1.0, 1.0)},
        {Vector2Dd(0.0, 0.0), Vector2Dd(0.0, 0.0), Vector2Dd(0.0, 0.0)},
        {Vector2Dd(1.0e-12, -1.0e-12), Vector2Dd(-1.0e-12, 1.0e-12), Vector2Dd(0.0, 0.0)}};
    for ( const Case &testCase : cases ) {
        const Vector2Dd a = testCase.a;
        const Vector2Dd b = testCase.b;
        const Vector2Dd expected = testCase.expected;
        // Action
        Vector2Dd c = a.add(b);

        // Assert
        EXPECT_TRUE(c.epsilonEquals(expected, EPS));
    }
}

TEST(Vector2DdTest, given_vector_when_scaling_then_componentsAndLengthScale) {
    struct Case {
        Vector2Dd v;
        double scalar;
        Vector2Dd expected;
    };
    const Case cases[] = {
        {Vector2Dd(2.0, -3.0), 2.5, Vector2Dd(5.0, -7.5)},
        {Vector2Dd(0.0, 0.0), 9.0, Vector2Dd(0.0, 0.0)},
        {Vector2Dd(4.0, -8.0), 0.0, Vector2Dd(0.0, 0.0)}};
    for ( const Case &testCase : cases ) {
        const Vector2Dd v = testCase.v;
        const double scalar = testCase.scalar;
        const Vector2Dd expected = testCase.expected;
        // Action
        Vector2Dd scaled = v.multiply(scalar);

        // Assert
        EXPECT_TRUE(scaled.epsilonEquals(expected, 1.0e-12));
        EXPECT_NEAR(scaled.length(), std::abs(scalar) * v.length(), 1.0e-12);
    }
}

TEST(Vector2DdTest, given_vector_when_usingWithMethods_then_originalRemainsImmutable) {
    // 1. Arrange
    Vector2Dd v = Vector2Dd(3.0, 4.0);

    // Action
    Vector2Dd withX = v.withX(10.0);
    Vector2Dd withY = v.withY(-1.0);

    // Assert
    EXPECT_TRUE(withX.epsilonEquals(Vector2Dd(10.0, 4.0), EPS));
    EXPECT_TRUE(withY.epsilonEquals(Vector2Dd(3.0, -1.0), EPS));
    EXPECT_TRUE(v.epsilonEquals(Vector2Dd(3.0, 4.0), EPS));
}

TEST(Vector2DdTest, given_closeVectors_when_epsilonEquals_then_itDependsOnTolerance) {
    // 1. Arrange
    Vector2Dd a = Vector2Dd(1.0, 2.0);
    Vector2Dd b = Vector2Dd(1.0 + 1.0e-7, 2.0 - 1.0e-7);

    // Action
    bool isFirstWithinTolerance = a.epsilonEquals(b, 1.0e-6);
    bool isSecondWithinTolerance = a.epsilonEquals(b, 1.0e-9);

    // Assert
    EXPECT_TRUE(isFirstWithinTolerance);
    EXPECT_FALSE(isSecondWithinTolerance);

    // Action / Assert
    EXPECT_THROW(a.epsilonEquals(b, -1.0), java::IllegalArgumentException);
}

TEST(Vector2DdTest, given_vectors_when_subtract_then_lengthSquaredIsExact) {
    // Action
    const Vector2Dd d = Vector2Dd(4.0, -1.0).subtract(Vector2Dd(1.0, 3.0));

    // Assert
    EXPECT_EQ(d.x(), 3.0);
    EXPECT_EQ(d.y(), -4.0);

    // Action
    const double lengthSquared = d.lengthSquared();

    // Assert
    EXPECT_EQ(lengthSquared, 25.0);
}

TEST(Vector2DdTest, given_vector_when_compared_then_everyComponentCountsAndHashIsConsistent) {
    // 1. Arrange
    const Vector2Dd original = Vector2Dd(1.0, 2.0);

    // Action
    const Vector2Dd copy = Vector2Dd::copyOf(original);

    // Assert
    EXPECT_EQ(copy, original);
    EXPECT_EQ(original, original);
    EXPECT_FALSE(original == Vector2Dd(9.0, 2.0));
    EXPECT_FALSE(original == Vector2Dd(1.0, 9.0));
    EXPECT_TRUE(original.epsilonEquals(copy));
    EXPECT_FALSE(original.epsilonEquals(Vector2Dd(1.1, 2.0)));
    EXPECT_FALSE(original.epsilonEquals(Vector2Dd(1.0, 2.1)));
}

TEST(Vector2DdTest, given_vector_when_written_then_itHasTwoDecimals) {
    // Action
    const std::unique_ptr<java::String> text(Vector2Dd(1.0, 2.5).toString());

    // Assert
    EXPECT_STREQ("<1.00, 2.50>", text->c_str());
}

TEST(Vector2DdTest, given_twoVectors_when_computingProducts_then_signsFollowTheTurn) {
    // Arrange
    const Vector2Dd a(3.0, 4.0);
    const Vector2Dd b(-2.0, 5.0);

    // Action & Assert
    EXPECT_EQ(a.dotProduct(b), 14.0);
    EXPECT_EQ(a.crossProduct(b), 23.0);
    EXPECT_EQ(b.crossProduct(a), -23.0);
    EXPECT_EQ(a.multiply(b), Vector2Dd(-6.0, 20.0));
    EXPECT_EQ(a.midpoint(b), Vector2Dd(0.5, 4.5));
}

TEST(Vector2DdTest, given_scalar_when_dividing_then_eachComponentRoundsOnce) {
    // Action
    const Vector2Dd quotient = Vector2Dd(5.0, 0.1).divide(49.0);

    // Assert
    EXPECT_EQ(quotient.x(), 5.0 / 49.0);
    EXPECT_EQ(quotient.y(), 0.1 / 49.0);
}

TEST(Vector2DdTest, given_vector_when_normalizing_then_lengthIsOneUnlessTooShort) {
    // Arrange
    const Vector2Dd v(3.0, -4.0);
    const Vector2Dd shortVector(1.0e-7, 0.0);

    // Action & Assert
    EXPECT_TRUE(v.normalized().epsilonEquals(Vector2Dd(0.6, -0.8), EPS));
    EXPECT_TRUE(v.normalizedFast().epsilonEquals(Vector2Dd(0.6, -0.8), EPS));
    EXPECT_TRUE(v.normalized(EPS).epsilonEquals(Vector2Dd(0.6, -0.8), EPS));
    EXPECT_EQ(shortVector.normalized(), shortVector);
    EXPECT_EQ(shortVector.normalized(1.0e-6), shortVector);
    EXPECT_TRUE(shortVector.normalizedFast().epsilonEquals(Vector2Dd(1.0, 0.0), EPS));
    EXPECT_EQ(v.multiplyByInverse(0.0, EPS), v);
    EXPECT_EQ(v.multiplyByInverse(2.0, EPS), Vector2Dd(1.5, -2.0));
}

TEST(Vector2DdTest, given_twoPoints_when_measuring_then_distancesMatch) {
    // Arrange
    const Vector2Dd a(1.0, 1.0);
    const Vector2Dd b(4.0, -3.0);

    // Action & Assert
    EXPECT_EQ(a.distance(b), 5.0);
    EXPECT_EQ(Vector2Dd::distance(a, b), 5.0);
    EXPECT_EQ(a.distanceSquared(b), 25.0);
    EXPECT_EQ(b.manhattanLength(), 7.0);
}

TEST(Vector2DdTest, given_vector_when_askingAxes_then_tiesGoToX) {
    // Action & Assert
    EXPECT_EQ(Vector2Dd(-3.0, 2.0).dominantAxis(), 0);
    EXPECT_EQ(Vector2Dd(1.0, -2.0).dominantAxis(), 1);
    EXPECT_EQ(Vector2Dd(2.0, -2.0).dominantAxis(), 0);
    EXPECT_EQ(Vector2Dd(7.0, 8.0).component(0), 7.0);
    EXPECT_EQ(Vector2Dd(7.0, 8.0).component(1), 8.0);
}

TEST(Vector2DdTest, given_twoVectors_when_measuringTheAngle_then_signFollowsTheTurn) {
    // Arrange
    const Vector2Dd x(2.0, 0.0);

    // Action & Assert
    for ( int degrees = -175; degrees <= 175; degrees += 5 ) {
        const double radians = degrees * M_PI / 180.0;
        EXPECT_NEAR(x.angle(Vector2Dd(3.0 * std::cos(radians), 3.0 * std::sin(radians))), radians, EPS);
    }
    EXPECT_TRUE(std::isnan(x.angle(Vector2Dd())));
}

TEST(Vector2DdTest, given_twoVectors_when_comparingDirections_then_signOfTheTurnDoesNotCount) {
    // Arrange
    const Vector2Dd x(2.0, 0.0);

    // Action & Assert
    EXPECT_TRUE(x.isParallel(Vector2Dd(5.0, 0.0), EPS));
    EXPECT_TRUE(x.isParallel(Vector2Dd(-5.0, 0.0), EPS));
    EXPECT_FALSE(x.isParallel(Vector2Dd(5.0, 0.1), EPS));
    EXPECT_TRUE(x.isPerpendicular(Vector2Dd(0.0, 3.0), EPS));
    EXPECT_TRUE(x.isPerpendicular(Vector2Dd(0.0, -3.0), EPS));
    EXPECT_FALSE(x.isPerpendicular(x, EPS));
    EXPECT_TRUE(x.isOpposite(Vector2Dd(-3.0, 0.0), EPS));
    EXPECT_FALSE(x.isOpposite(x, EPS));
    EXPECT_FALSE(x.isParallel(Vector2Dd(), EPS));
    EXPECT_FALSE(x.isPerpendicular(Vector2Dd(), EPS));
    EXPECT_FALSE(x.isOpposite(Vector2Dd(), EPS));
}

TEST(Vector2DdTest, given_axis_when_replacingAComponent_then_theOtherStays) {
    // Action & Assert
    EXPECT_EQ(Vector2Dd(1.0, 2.0).withComponent(0, 9.0), Vector2Dd(9.0, 2.0));
    EXPECT_EQ(Vector2Dd(1.0, 2.0).withComponent(1, 9.0), Vector2Dd(1.0, 9.0));
}
