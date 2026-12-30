#include <cmath>
#include <gtest/gtest.h>
#include "java/lang/IllegalArgumentException.h"
#include "java/lang/Math.h"
#include "vsdk/toolkit/common/ElementExpectations.h"
#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"

TEST(Vector3DdTest, CrossAndNormalize) {
    // Action
    Vector3Dd c = Vector3Dd(1,0,0).crossProduct(Vector3Dd(0,1,0));
    const Vector3Dd normalized = Vector3Dd(3,4,12).normalized();
    const Vector3Dd product = Vector3Dd(3,4,12).multiply(1.0/13.0);

    // Assert
    EXPECT_TRUE(c.epsilonEquals(Vector3Dd(0,0,1), 1e-9));
    EXPECT_TRUE(normalized.epsilonEquals(product, 1e-12));
}

TEST(Vector3DdTest, NormalizeHandlesZerosAndSmallValues) {
    // 1. Arrange
    const Vector3Dd zero(0.0, 0.0, 0.0);
    const Vector3Dd tiny(VSDK::EPSILON / 2.0, 0.0, 0.0);
    const Vector3Dd small(0.0, 2.0 * VSDK::EPSILON, 0.0);

    // Action
    const Vector3Dd ofZero = zero.normalized();
    const Vector3Dd ofTiny = tiny.normalized();
    const Vector3Dd ofSmall = small.normalized();

    // Assert
    EXPECT_TRUE(ofZero == zero);
    EXPECT_TRUE(ofTiny == tiny);
    EXPECT_TRUE(ofSmall.epsilonEquals(Vector3Dd(0.0, 1.0, 0.0), 1e-12));
}

TEST(Vector3DdTest, LengthsAndDistances) {
    // 1. Arrange
    const Vector3Dd a(1.0, -2.0, 2.0);
    const Vector3Dd b(4.0, 2.0, 2.0);

    // Action
    const double lengthSquared = a.lengthSquared();
    const double manhattanLength = a.manhattanLength();
    const double distance1 = a.distance(b);
    const double distanceSquared = a.distanceSquared(b);
    const double distance2 = a.distance(b);
    const Vector3Dd difference = b.subtract(a);

    // Assert
    EXPECT_EQ(lengthSquared, 9.0);
    EXPECT_EQ(manhattanLength, 5.0);
    EXPECT_EQ(distance1, 5.0);
    EXPECT_EQ(distanceSquared, 25.0);
    EXPECT_EQ(distance2, difference.length());
}

TEST(Vector3DdTest, MultiplyByInverseKeepsSmallDivisors) {
    // 1. Arrange
    const Vector3Dd v(2.0, 4.0, -6.0);
    // The factor is computed once: x * (1 / s), not x / s
    const double s = 3.0;

    // Action
    const Vector3Dd scaled = v.multiplyByInverse(2.0, 1e-6);
    const Vector3Dd multiplyByInverse1 = v.multiplyByInverse(1e-7, 1e-6);
    const Vector3Dd multiplyByInverse2 = v.multiplyByInverse(-1e-7, 1e-6);
    const Vector3Dd multiplyByInverse3 = Vector3Dd(1.0, 0.0, 0.0).multiplyByInverse(s, 1e-6);

    // Assert
    EXPECT_EQ(scaled.x(), 1.0);
    EXPECT_EQ(scaled.y(), 2.0);
    EXPECT_EQ(scaled.z(), -3.0);
    EXPECT_TRUE(multiplyByInverse1 == v);
    EXPECT_TRUE(multiplyByInverse2 == v);
    EXPECT_EQ(multiplyByInverse3.x(), (1.0 / s) * 1.0);
}

TEST(Vector3DdTest, NormalizedWithEpsilon) {
    // 1. Arrange
    const double factor = 1.0 / 13.0;
    const Vector3Dd tiny(1e-8, 0.0, 0.0);

    // Action
    const Vector3Dd n = Vector3Dd(3.0, 4.0, 12.0).normalized(1e-6);
    const Vector3Dd normalized = tiny.normalized(1e-6);

    // Assert
    EXPECT_EQ(n.x(), factor * 3.0);
    EXPECT_EQ(n.y(), factor * 4.0);
    EXPECT_EQ(n.z(), factor * 12.0);
    EXPECT_TRUE(normalized == tiny);
}

TEST(Vector3DdTest, DominantAxis) {
    // Action
    const int dominantAxis1 = Vector3Dd(-5.0, 1.0, 2.0).dominantAxis();
    const int dominantAxis2 = Vector3Dd(1.0, -5.0, 2.0).dominantAxis();
    const int dominantAxis3 = Vector3Dd(1.0, 2.0, -5.0).dominantAxis();
    const int dominantAxis4 = Vector3Dd(3.0, -3.0, 3.0).dominantAxis();
    const int dominantAxis5 = Vector3Dd(1.0, 3.0, -3.0).dominantAxis();

    // Assert
    EXPECT_EQ(dominantAxis1, 0);
    EXPECT_EQ(dominantAxis2, 1);
    EXPECT_EQ(dominantAxis3, 2);
    EXPECT_EQ(dominantAxis4, 0);
    EXPECT_EQ(dominantAxis5, 1);
}

TEST(Vector3DdTest, AssignmentReplacesValue) {
    // 1. Arrange
    Vector3Dd v(1.0, 2.0, 3.0);

    // Action
    v = v.withY(5.0);

    // Assert
    EXPECT_TRUE(v == Vector3Dd(1.0, 5.0, 3.0));
}

TEST(Vector3DdTest, IndexedComponentsMatchNamedAccessors)
{
    // 1. Arrange
    const Vector3Dd value(1.5, -2.0, 3.25);
    const Vector3Dd copied(value);

    // Action
    const double x = value.x();
    const double component1 = value.component(0);
    const double y = value.y();
    const double component2 = value.component(1);
    const double z = value.z();
    const double component3 = value.component(2);
    const double component4 = value.component(2);
    const double component5 = copied.component(2);

    // Assert
    EXPECT_DOUBLE_EQ(x, component1);
    EXPECT_DOUBLE_EQ(y, component2);
    EXPECT_DOUBLE_EQ(z, component3);
    EXPECT_DOUBLE_EQ(component4, component5);
}

// Only the direction counts, however near the vector is to the z axis
TEST(Vector3DdTest, SphericalThetaIsExactNearTheAxis) {
    // 1. Arrange
    const double pi = 3.14159265358979323846;

    // Action / Assert
    EXPECT_NEAR(Vector3Dd(1.0e-7, 0, 0).obtainSphericalThetaAngle(), 0.0, 1.0e-12);
    EXPECT_NEAR(Vector3Dd(-1.0e-7, 0, 5).obtainSphericalThetaAngle(), pi, 1.0e-12);
    EXPECT_NEAR(Vector3Dd(0, 1.0e-9, 0).obtainSphericalThetaAngle(), pi / 2, 1.0e-12);
    EXPECT_NEAR(Vector3Dd(0, -1.0e-9, 0).obtainSphericalThetaAngle(), 3 * pi / 2, 1.0e-12);
    EXPECT_NEAR(Vector3Dd(1.0e-8, 1.0e-8, 1).obtainSphericalThetaAngle(), pi / 4, 1.0e-12);
    EXPECT_NEAR(Vector3Dd(0, 0, 3).obtainSphericalThetaAngle(), 0.0, 1.0e-12);
}

const double EPS = 1.0e-9;

TEST(Vector3DdTest, given_vectors_when_crossProduct_then_resultIsExpected) {
    struct Case {
        Vector3Dd a;
        Vector3Dd b;
        Vector3Dd expected;
    };
    const Case cases[] = {
        {Vector3Dd(1.0, 0.0, 0.0), Vector3Dd(0.0, 1.0, 0.0), Vector3Dd(0.0, 0.0, 1.0)},
        {Vector3Dd(0.0, 0.0, 0.0), Vector3Dd(1.0, 2.0, 3.0), Vector3Dd(0.0, 0.0, 0.0)},
        {Vector3Dd(1.0e-12, 0.0, 0.0), Vector3Dd(0.0, 1.0e-12, 0.0), Vector3Dd(0.0, 0.0, 1.0e-24)}};
    for ( const Case &testCase : cases ) {
        const Vector3Dd a = testCase.a;
        const Vector3Dd b = testCase.b;
        const Vector3Dd expected = testCase.expected;
        // Action
        Vector3Dd cross = a.crossProduct(b);
        const double aDot = cross.dotProduct(a);
        const double bDot = cross.dotProduct(b);

        // Assert
        EXPECT_TRUE(cross.epsilonEquals(expected, 1.0e-9));
        EXPECT_NEAR(aDot, 0.0, 1.0e-9);
        EXPECT_NEAR(bDot, 0.0, 1.0e-9);
    }
}

TEST(Vector3DdTest, given_vector_when_normalized_then_handlesZerosAndSmallValues) {
    struct Case {
        Vector3Dd input;
        Vector3Dd expected;
        double tolerance;
    };
    const Case cases[] = {
        {Vector3Dd(3.0, 4.0, 12.0), Vector3Dd(3.0, 4.0, 12.0).multiply(1.0 / 13.0), 1.0e-12},
        {Vector3Dd(0.0, 0.0, 0.0), Vector3Dd(0.0, 0.0, 0.0), 0.0},
        {Vector3Dd(VSDK::EPSILON / 2.0, 0.0, 0.0), Vector3Dd(VSDK::EPSILON / 2.0, 0.0, 0.0), 0.0},
        {Vector3Dd(0.0, 2.0 * VSDK::EPSILON, 0.0), Vector3Dd(0.0, 1.0, 0.0), 1.0e-12}};
    for ( const Case &testCase : cases ) {
        const Vector3Dd input = testCase.input;
        const Vector3Dd expected = testCase.expected;
        const double tolerance = testCase.tolerance;
        // Action
        Vector3Dd normalized = input.normalized();

        // Assert
        EXPECT_TRUE(normalized.epsilonEquals(expected, tolerance));
    }
}

TEST(Vector3DdTest, given_sphericalAngles_when_roundTripping_then_coordinatesMatch) {
    // 1. Arrange
    Vector3Dd original = Vector3Dd(2.0, 2.0, 1.0);

    double r = original.length();

    // Action
    double theta = original.obtainSphericalThetaAngle();
    double phi = original.obtainSphericalPhiAngle();
    Vector3Dd rebuilt = Vector3Dd::fromSpherical(r, theta, phi);

    // Assert
    EXPECT_TRUE(rebuilt.epsilonEquals(original, 1.0e-6));
}

TEST(Vector3DdTest, given_closeVectors_when_epsilonEquals_then_itDependsOnTolerance) {
    // 1. Arrange
    Vector3Dd a = Vector3Dd(1.0, 2.0, 3.0);
    Vector3Dd b = Vector3Dd(1.0 + 1.0e-7, 2.0, 3.0 - 1.0e-7);

    // Action
    const bool isFirstWithinTolerance = a.epsilonEquals(b, 1.0e-6);
    const bool isSecondWithinTolerance = a.epsilonEquals(b, 1.0e-9);

    // Assert
    EXPECT_TRUE(isFirstWithinTolerance);
    EXPECT_FALSE(isSecondWithinTolerance);

    // Action / Assert
    EXPECT_THROW(a.epsilonEquals(b, -1.0), java::IllegalArgumentException);
}

TEST(Vector3DdTest, given_vector_when_lengthsAndDistances_then_resultsAreExact) {
    // 1. Arrange
    const Vector3Dd a = Vector3Dd(1.0, -2.0, 2.0);
    const Vector3Dd b = Vector3Dd(4.0, 2.0, 2.0);

    // Action
    const double lengthSquared = a.lengthSquared();
    const double manhattanLength = a.manhattanLength();
    const double distanceSquared = a.distanceSquared(b);
    const Vector3Dd difference = b.subtract(a);

    // Assert
    EXPECT_EQ(lengthSquared, 9.0);
    EXPECT_EQ(manhattanLength, 5.0);
    EXPECT_EQ(a.distance(b), 5.0);
    EXPECT_EQ(distanceSquared, 25.0);
    EXPECT_EQ(a.distance(b), difference.length());
}

TEST(Vector3DdTest, given_smallDivisor_when_multiplyByInverse_then_vectorIsKept) {
    // 1. Arrange
    const Vector3Dd v = Vector3Dd(2.0, 4.0, -6.0);
    // The factor is computed once: x * (1 / s), not x / s
    const double s = 3.0;

    // Action
    const Vector3Dd scaled = v.multiplyByInverse(2.0, 1e-6);
    const Vector3Dd firstScaledByInverse = v.multiplyByInverse(1e-7, 1e-6);
    const Vector3Dd secondScaledByInverse = v.multiplyByInverse(-1e-7, 1e-6);
    const Vector3Dd thirdScaledByInverse =
        Vector3Dd(1.0, 0.0, 0.0).multiplyByInverse(s, 1e-6);

    // Assert
    EXPECT_EQ(scaled.x(), 1.0);
    EXPECT_EQ(scaled.y(), 2.0);
    EXPECT_EQ(scaled.z(), -3.0);
    EXPECT_EQ(firstScaledByInverse, v);
    EXPECT_EQ(secondScaledByInverse, v);
    EXPECT_EQ(thirdScaledByInverse.x(), (1.0 / s) * 1.0);
}

TEST(Vector3DdTest, given_epsilon_when_normalized_then_tinyVectorIsKept) {
    // 1. Arrange
    const double factor = 1.0 / 13.0;
    const Vector3Dd tiny = Vector3Dd(1e-8, 0.0, 0.0);

    // Action
    const Vector3Dd n = Vector3Dd(3.0, 4.0, 12.0).normalized(1e-6);
    const Vector3Dd unitVector = tiny.normalized(1e-6);

    // Assert
    EXPECT_EQ(n.x(), factor * 3.0);
    EXPECT_EQ(n.y(), factor * 4.0);
    EXPECT_EQ(n.z(), factor * 12.0);
    EXPECT_EQ(unitVector, tiny);
}

TEST(Vector3DdTest, given_vectors_when_dominantAxis_then_tiesGoToFirstAxis) {
    // Action
    const int firstDominantAxis = Vector3Dd(-5.0, 1.0, 2.0).dominantAxis();
    const int secondDominantAxis = Vector3Dd(1.0, -5.0, 2.0).dominantAxis();
    const int thirdDominantAxis = Vector3Dd(1.0, 2.0, -5.0).dominantAxis();
    const int fourthDominantAxis = Vector3Dd(3.0, -3.0, 3.0).dominantAxis();
    const int fifthDominantAxis = Vector3Dd(1.0, 3.0, -3.0).dominantAxis();

    // Assert
    EXPECT_EQ(firstDominantAxis, 0);
    EXPECT_EQ(secondDominantAxis, 1);
    EXPECT_EQ(thirdDominantAxis, 2);
    EXPECT_EQ(fourthDominantAxis, 0);
    EXPECT_EQ(fifthDominantAxis, 1);
}

TEST(Vector3DdTest, given_vector_when_component_then_matchesNamedAccessors) {
    // 1. Arrange
    const Vector3Dd value = Vector3Dd(1.5, -2.0, 3.25);

    // Action
    const double firstComponent = value.component(0);
    const double secondComponent = value.component(1);
    const double thirdComponent = value.component(2);

    // Assert
    EXPECT_EQ(firstComponent, value.x());
    EXPECT_EQ(secondComponent, value.y());
    EXPECT_EQ(thirdComponent, value.z());
}

TEST(Vector3DdTest, given_directionsInEveryQuadrant_when_obtainSphericalThetaAngle_then_azimuthIsRecovered) {
    for ( const double degrees : {30.0, 90.0, 120.0, 180.0, 225.0, 270.0, 330.0} ) {
        // 1. Arrange
        const double theta = java::Math::toRadians(degrees);
        const Vector3Dd vector = Vector3Dd::fromSpherical(2.0, theta, M_PI / 3.0);

        // Action
        const double recoveredTheta = vector.obtainSphericalThetaAngle();
        const double recoveredPhi = vector.obtainSphericalPhiAngle();

        // Assert
        EXPECT_NEAR(recoveredTheta, theta, 1.0e-9);
        EXPECT_NEAR(recoveredPhi, M_PI / 3.0, 1.0e-9);
    }
}

TEST(Vector3DdTest, given_nullVector_when_obtainSphericalPhiAngle_then_itIsZero) {
    // Action
    const double phi = Vector3Dd().obtainSphericalPhiAngle();

    // Assert
    EXPECT_EQ(phi, 0.0);
}

TEST(Vector3DdTest, given_vector_when_exportToFloatArrayVector_then_itIsAHomogeneousPoint) {
    // Action
    const auto array = Vector3Dd(0.1, -2.0, 3.5).exportToFloatArrayVector();

    // Assert
    expectElements({0.1f, -2.0f, 3.5f, 1.0f}, array);
    delete[] array;
}

TEST(Vector3DdTest, given_negativeDivisor_when_multiplyByInverse_then_vectorIsDivided) {
    // Action
    const Vector3Dd divided = Vector3Dd(1.0, -2.0, 4.0).multiplyByInverse(-2.0, 1.0e-6);

    // Assert
    EXPECT_EQ(divided, Vector3Dd(-0.5, 1.0, -2.0));
}

TEST(Vector3DdTest, given_vector_when_compared_then_everyComponentCountsAndHashIsConsistent) {
    // 1. Arrange
    const Vector3Dd original = Vector3Dd(1.0, 2.0, 3.0);

    // Action
    const Vector3Dd copy = Vector3Dd::copyOf(original);

    // Assert
    EXPECT_EQ(copy, original);
    EXPECT_EQ(original, original);
    EXPECT_FALSE(original == Vector3Dd(9.0, 2.0, 3.0));
    EXPECT_FALSE(original == Vector3Dd(1.0, 9.0, 3.0));
    EXPECT_FALSE(original == Vector3Dd(1.0, 2.0, 9.0));
    EXPECT_TRUE(original.epsilonEquals(copy));
    EXPECT_FALSE(original.epsilonEquals(Vector3Dd(1.0, 2.0, 3.1)));
}

/// Only the direction counts, however near the vector is to the z axis
TEST(Vector3DdTest, given_vectorNearTheAxis_when_obtainSphericalThetaAngle_then_azimuthIsExact) {
    struct Case {
        double x;
        double y;
        double z;
        double degrees;
    };
    const Case cases[] = {
        {1.0e-7, 0, 0, 0},
        {-1.0e-7, 0, 5, 180},
        {0, 1.0e-9, 0, 90},
        {0, -1.0e-9, 0, 270},
        {1.0e-8, 1.0e-8, 1, 45},
        {0, 0, 3, 0}};
    for ( const Case &testCase : cases ) {
        const double x = testCase.x;
        const double y = testCase.y;
        const double z = testCase.z;
        const double degrees = testCase.degrees;
        // 1. Arrange
        const Vector3Dd vector = Vector3Dd(x, y, z);

        // Action
        const double theta = vector.obtainSphericalThetaAngle();

        // Assert
        EXPECT_NEAR(java::Math::toDegrees(theta), degrees, 1.0e-9);
    }
}

TEST(Vector3DdTest, given_equalVectors_when_hashed_then_theyHaveTheSameCode) {
    // Action / Assert
    EXPECT_EQ(Vector3Dd(1, 2, 3).hashCode(), Vector3Dd(1, 2, 3).hashCode());
    EXPECT_NE(Vector3Dd(1, 2, 3).hashCode(), Vector3Dd(3, 2, 1).hashCode());
}

TEST(Vector3DdTest, given_scalar_when_dividing_then_eachComponentRoundsOnce) {
    // Action
    const Vector3Dd quotient = Vector3Dd(5.0, 0.1, -3.0).divide(49.0);

    // Assert
    EXPECT_EQ(quotient, Vector3Dd(5.0 / 49.0, 0.1 / 49.0, -3.0 / 49.0));
}

TEST(Vector3DdTest, given_axis_when_replacingAComponent_then_theOthersStay) {
    // Arrange
    const Vector3Dd v(1.0, 2.0, 3.0);

    // Action & Assert
    EXPECT_EQ(v.withComponent(0, 9.0), Vector3Dd(9.0, 2.0, 3.0));
    EXPECT_EQ(v.withComponent(1, 9.0), Vector3Dd(1.0, 9.0, 3.0));
    EXPECT_EQ(v.withComponent(2, 9.0), Vector3Dd(1.0, 2.0, 9.0));
}

TEST(Vector3DdTest, given_twoVectors_when_measuringTheAngle_then_referenceGivesTheSign) {
    // Arrange
    const Vector3Dd x(2.0, 0.0, 0.0);
    const Vector3Dd up(0.0, 0.0, 5.0);

    // Action & Assert
    for ( int degrees = -175; degrees <= 175; degrees += 5 ) {
        const double radians = degrees * M_PI / 180.0;
        const Vector3Dd v(3.0 * std::cos(radians), 3.0 * std::sin(radians), 0.0);
        EXPECT_NEAR(x.angle(v), std::abs(radians), 1.0e-12);
        EXPECT_NEAR(x.signedAngle(v, up), radians, 1.0e-12);
        EXPECT_NEAR(x.signedAngle(v, up.multiply(-1.0)), -radians, 1.0e-12);
    }
    EXPECT_TRUE(std::isnan(x.angle(Vector3Dd())));
}

TEST(Vector3DdTest, given_twoVectors_when_comparingDirections_then_lengthDoesNotCount) {
    // Arrange
    const Vector3Dd x(2.0, 0.0, 0.0);
    const double epsilon = 1.0e-12;

    // Action & Assert
    EXPECT_TRUE(x.isParallel(Vector3Dd(5.0, 0.0, 0.0), epsilon));
    EXPECT_TRUE(x.isParallel(Vector3Dd(-5.0, 0.0, 0.0), epsilon));
    EXPECT_FALSE(x.isParallel(Vector3Dd(5.0, 0.0, 0.1), epsilon));
    EXPECT_TRUE(x.isPerpendicular(Vector3Dd(0.0, 3.0, -4.0), epsilon));
    EXPECT_FALSE(x.isPerpendicular(x, epsilon));
    EXPECT_TRUE(x.isOpposite(Vector3Dd(-3.0, 0.0, 0.0), epsilon));
    EXPECT_FALSE(x.isOpposite(x, epsilon));
    EXPECT_FALSE(x.isParallel(Vector3Dd(), epsilon));
    EXPECT_FALSE(x.isPerpendicular(Vector3Dd(), epsilon));
    EXPECT_FALSE(x.isOpposite(Vector3Dd(), epsilon));
}

TEST(Vector3DdTest, given_twoEpsilons_when_comparing_then_lengthAndDirectionAreChecked) {
    // Arrange
    const Vector3Dd x(2.0, 0.0, 0.0);

    // Action & Assert
    EXPECT_TRUE(x.epsilonEquals(Vector3Dd(2.05, 0.05, 0.0), 0.1, 0.1));
    EXPECT_FALSE(x.epsilonEquals(Vector3Dd(2.5, 0.0, 0.0), 0.1, 0.1));
    EXPECT_FALSE(x.epsilonEquals(Vector3Dd(0.0, 2.0, 0.0), 0.1, 0.1));
    EXPECT_TRUE(Vector3Dd(0.05, 0.0, 0.0).epsilonEquals(Vector3Dd(0.0, 0.05, 0.0), 0.1, 0.1));
}
