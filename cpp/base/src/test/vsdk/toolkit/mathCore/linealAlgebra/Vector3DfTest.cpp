#include <gtest/gtest.h>
#include "java/lang/IllegalArgumentException.h"
#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Df.h"

TEST(Vector3DfTest, CrossAndNormalize) {
    // Action
    Vector3Df c = Vector3Df(1,0,0).crossProduct(Vector3Df(0,1,0));
    const Vector3Df normalized = Vector3Df(3,4,12).normalized();
    const Vector3Df product = Vector3Df(3,4,12).multiply(1.0f/13.0f);

    // Assert
    EXPECT_TRUE(c.epsilonEquals(Vector3Df(0,0,1), 1e-5f));
    EXPECT_TRUE(normalized.epsilonEquals(product, 1e-5f));
}

TEST(Vector3DfTest, LengthsAndDistances) {
    // 1. Arrange
    const Vector3Df a(1.0f, -2.0f, 2.0f);
    const Vector3Df b(4.0f, 2.0f, 2.0f);

    // Action
    const float lengthSquared = a.lengthSquared();
    const float manhattanLength = a.manhattanLength();
    const float distance1 = a.distance(b);
    const float distanceSquared = a.distanceSquared(b);
    const float distance2 = a.distance(b);
    const Vector3Df difference = b.subtract(a);

    // Assert
    EXPECT_EQ(lengthSquared, 9.0f);
    EXPECT_EQ(manhattanLength, 5.0f);
    EXPECT_EQ(distance1, 5.0f);
    EXPECT_EQ(distanceSquared, 25.0f);
    EXPECT_EQ(distance2, difference.length());
}

TEST(Vector3DfTest, MultiplyByInverseKeepsSmallDivisors) {
    // 1. Arrange
    const Vector3Df v(2.0f, 4.0f, -6.0f);
    // The factor is computed once: x * (1 / s), not x / s
    const float s = 3.0f;

    // Action
    const Vector3Df scaled = v.multiplyByInverse(2.0f, 1e-6f);
    const Vector3Df multiplyByInverse1 = v.multiplyByInverse(1e-7f, 1e-6f);
    const Vector3Df multiplyByInverse2 = v.multiplyByInverse(-1e-7f, 1e-6f);
    const Vector3Df multiplyByInverse3 = Vector3Df(1.0f, 0.0f, 0.0f).multiplyByInverse(s, 1e-6f);

    // Assert
    EXPECT_EQ(scaled.x(), 1.0f);
    EXPECT_EQ(scaled.y(), 2.0f);
    EXPECT_EQ(scaled.z(), -3.0f);
    EXPECT_TRUE(multiplyByInverse1 == v);
    EXPECT_TRUE(multiplyByInverse2 == v);
    EXPECT_EQ(multiplyByInverse3.x(), (1.0f / s) * 1.0f);
}

TEST(Vector3DfTest, NormalizedWithEpsilon) {
    // 1. Arrange
    const float factor = 1.0f / 13.0f;
    const Vector3Df tiny(1e-8f, 0.0f, 0.0f);

    // Action
    const Vector3Df n = Vector3Df(3.0f, 4.0f, 12.0f).normalized(1e-6f);
    const Vector3Df normalized = tiny.normalized(1e-6f);

    // Assert
    EXPECT_EQ(n.x(), factor * 3.0f);
    EXPECT_EQ(n.y(), factor * 4.0f);
    EXPECT_EQ(n.z(), factor * 12.0f);
    EXPECT_TRUE(normalized == tiny);
}

TEST(Vector3DfTest, DominantAxis) {
    // Action
    const int dominantAxis1 = Vector3Df(-5.0f, 1.0f, 2.0f).dominantAxis();
    const int dominantAxis2 = Vector3Df(1.0f, -5.0f, 2.0f).dominantAxis();
    const int dominantAxis3 = Vector3Df(1.0f, 2.0f, -5.0f).dominantAxis();
    const int dominantAxis4 = Vector3Df(3.0f, -3.0f, 3.0f).dominantAxis();
    const int dominantAxis5 = Vector3Df(1.0f, 3.0f, -3.0f).dominantAxis();

    // Assert
    EXPECT_EQ(dominantAxis1, 0);
    EXPECT_EQ(dominantAxis2, 1);
    EXPECT_EQ(dominantAxis3, 2);
    EXPECT_EQ(dominantAxis4, 0);
    EXPECT_EQ(dominantAxis5, 1);
}

TEST(Vector3DfTest, AssignmentReplacesValue) {
    // 1. Arrange
    Vector3Df v(1.0f, 2.0f, 3.0f);

    // Action
    v = v.withY(5.0f);

    // Assert
    EXPECT_TRUE(v == Vector3Df(1.0f, 5.0f, 3.0f));
}

TEST(Vector3DfTest, IndexedComponentsMatchNamedAccessors)
{
    // 1. Arrange
    const Vector3Df value(1.5f, -2.0f, 3.25f);
    const Vector3Df copied(value);

    // Action
    const float x = value.x();
    const float component1 = value.component(0);
    const float y = value.y();
    const float component2 = value.component(1);
    const float z = value.z();
    const float component3 = value.component(2);
    const float component4 = value.component(2);
    const float component5 = copied.component(2);

    // Assert
    EXPECT_FLOAT_EQ(x, component1);
    EXPECT_FLOAT_EQ(y, component2);
    EXPECT_FLOAT_EQ(z, component3);
    EXPECT_FLOAT_EQ(component4, component5);
}

const float EPS = 1.0e-5f;

TEST(Vector3DfTest, given_vectors_when_crossProduct_then_resultIsExpected) {
    struct Case {
        Vector3Df a;
        Vector3Df b;
        Vector3Df expected;
    };
    const Case cases[] = {
        {Vector3Df(1.0f, 0.0f, 0.0f), Vector3Df(0.0f, 1.0f, 0.0f), Vector3Df(0.0f, 0.0f, 1.0f)},
        {Vector3Df(0.0f, 0.0f, 0.0f), Vector3Df(1.0f, 2.0f, 3.0f), Vector3Df(0.0f, 0.0f, 0.0f)},
        {Vector3Df(1.0e-5f, 0.0f, 0.0f), Vector3Df(0.0f, 1.0e-5f, 0.0f), Vector3Df(0.0f, 0.0f, 1.0e-10f)}};
    for ( const Case &testCase : cases ) {
        const Vector3Df a = testCase.a;
        const Vector3Df b = testCase.b;
        const Vector3Df expected = testCase.expected;
        // Action
        Vector3Df cross = a.crossProduct(b);
        const float aDot = cross.dotProduct(a);
        const float bDot = cross.dotProduct(b);

        // Assert
        EXPECT_TRUE(cross.epsilonEquals(expected, 1.0e-5f));
        EXPECT_NEAR(aDot, 0.0f, 1.0e-5f);
        EXPECT_NEAR(bDot, 0.0f, 1.0e-5f);
    }
}

TEST(Vector3DfTest, given_vector_when_normalized_then_handlesZerosAndSmallValues) {
    struct Case {
        Vector3Df input;
        Vector3Df expected;
        float tolerance;
    };
    const Case cases[] = {
        {Vector3Df(3.0f, 4.0f, 12.0f), Vector3Df(3.0f, 4.0f, 12.0f).multiply(1.0f / 13.0f), 1.0e-5f},
        {Vector3Df(0.0f, 0.0f, 0.0f), Vector3Df(0.0f, 0.0f, 0.0f), 0.0f},
        {Vector3Df((float) VSDK::EPSILON / 2.0f, 0.0f, 0.0f), Vector3Df((float) VSDK::EPSILON / 2.0f, 0.0f, 0.0f), 0.0f}};
    for ( const Case &testCase : cases ) {
        const Vector3Df input = testCase.input;
        const Vector3Df expected = testCase.expected;
        const float tolerance = testCase.tolerance;
        // Action
        Vector3Df normalized = input.normalized();

        // Assert
        EXPECT_TRUE(normalized.epsilonEquals(expected, tolerance));
    }
}

TEST(Vector3DfTest, given_closeVectors_when_epsilonEquals_then_itDependsOnTolerance) {
    // 1. Arrange
    Vector3Df a = Vector3Df(1.0f, 2.0f, 3.0f);
    Vector3Df b = Vector3Df(1.0f + 1.0e-4f, 2.0f, 3.0f - 1.0e-4f);

    // Action
    const bool isFirstWithinTolerance = a.epsilonEquals(b, 1.0e-3f);
    const bool isSecondWithinTolerance = a.epsilonEquals(b, 1.0e-6f);

    // Assert
    EXPECT_TRUE(isFirstWithinTolerance);
    EXPECT_FALSE(isSecondWithinTolerance);

    // Action / Assert
    EXPECT_THROW(a.epsilonEquals(b, -1.0f), java::IllegalArgumentException);
}

TEST(Vector3DfTest, indexedComponentsMatchNamedAccessors) {
    // 1. Arrange
    Vector3Df vector = Vector3Df(1.5f, -2.0f, 3.25f);

    // Action
    const float firstComponent = vector.component(0);
    const float secondComponent = vector.component(1);
    const float thirdComponent = vector.component(2);

    // Assert
    EXPECT_EQ(firstComponent, vector.x());
    EXPECT_EQ(secondComponent, vector.y());
    EXPECT_EQ(thirdComponent, vector.z());
}

TEST(Vector3DfTest, given_vector_when_constructedOrChanged_then_onlyTheChosenComponentDiffers) {
    // 1. Arrange
    const Vector3Df original = Vector3Df(Vector3Dd(0.1, -2.0, 3.5));

    // Action
    const Vector3Df zero = Vector3Df();
    const Vector3Df withX = original.withX(9.0f);
    const Vector3Df withZ = original.withZ(9.0f);

    // Assert
    EXPECT_EQ(zero, Vector3Df(0.0f, 0.0f, 0.0f));
    EXPECT_EQ(original, Vector3Df(0.1f, -2.0f, 3.5f));
    EXPECT_EQ(withX, Vector3Df(9.0f, -2.0f, 3.5f));
    EXPECT_EQ(withZ, Vector3Df(0.1f, -2.0f, 9.0f));
}

TEST(Vector3DfTest, given_negativeDivisor_when_multiplyByInverse_then_vectorIsDivided) {
    // Action
    const Vector3Df divided = Vector3Df(1.0f, -2.0f, 4.0f).multiplyByInverse(-2.0f, 1.0e-6f);

    // Assert
    EXPECT_EQ(divided, Vector3Df(-0.5f, 1.0f, -2.0f));
}

TEST(Vector3DfTest, given_vector_when_compared_then_everyComponentCountsAndHashIsConsistent) {
    // 1. Arrange
    const Vector3Df original = Vector3Df(1.0f, 2.0f, 3.0f);

    // Action
    const Vector3Df same = Vector3Df(1.0f, 2.0f, 3.0f);

    // Assert
    EXPECT_EQ(same, original);
    EXPECT_EQ(original, original);
    EXPECT_FALSE(original == Vector3Df(9.0f, 2.0f, 3.0f));
    EXPECT_FALSE(original == Vector3Df(1.0f, 9.0f, 3.0f));
    EXPECT_FALSE(original == Vector3Df(1.0f, 2.0f, 9.0f));
    EXPECT_TRUE(original.epsilonEquals(same));
    EXPECT_FALSE(original.epsilonEquals(Vector3Df(1.0f, 2.0f, 3.1f)));
}
