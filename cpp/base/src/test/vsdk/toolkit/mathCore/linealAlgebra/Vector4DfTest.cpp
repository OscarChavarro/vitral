#include <vector>
#include <gtest/gtest.h>
#include "java/lang/IllegalArgumentException.h"
#include "vsdk/toolkit/common/ElementExpectations.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Df.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector4Dd.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector4Df.h"

TEST(Vector4DfTest, DivideByW) {
    // Action
    const Vector4Df dividedByW = Vector4Df(4,6,8,2).dividedByW();

    // Assert
    EXPECT_TRUE(dividedByW.epsilonEquals(Vector4Df(2,3,4,1), 1e-5f));
}

const float EPS = 1.0e-5f;

TEST(Vector4DfTest, given_homogeneousVector_when_dividingByW_then_handlesEdgeCases) {
    struct Case {
        Vector4Df input;
        Vector4Df expected;
    };
    const Case cases[] = {
        {Vector4Df(4.0f, 6.0f, 8.0f, 2.0f), Vector4Df(2.0f, 3.0f, 4.0f, 1.0f)},
        {Vector4Df(1.0f, 2.0f, 3.0f, 0.0f), Vector4Df(1.0f, 2.0f, 3.0f, 0.0f)},
        {Vector4Df(1.0f, 2.0f, 3.0f, 1.0e-8f), Vector4Df(1.0f, 2.0f, 3.0f, 1.0e-8f)}};
    for ( const Case &testCase : cases ) {
        const Vector4Df input = testCase.input;
        const Vector4Df expected = testCase.expected;
        // Action
        Vector4Df result = input.dividedByW();

        // Assert
        EXPECT_TRUE(result.epsilonEquals(expected, 1.0e-5f));
    }
}

TEST(Vector4DfTest, given_vectors_when_addAndScale_then_componentsMatch) {
    // 1. Arrange
    Vector4Df a = Vector4Df(1.0f, 2.0f, 3.0f, 1.0f);
    Vector4Df b = Vector4Df(-1.0f, 4.0f, 0.5f, 2.0f);

    Vector4Df sum = a.add(b);

    // Action
    Vector4Df scaled = sum.multiply(2.0f);

    // Assert
    EXPECT_TRUE(scaled.epsilonEquals(Vector4Df(0.0f, 12.0f, 7.0f, 6.0f), EPS));
}

TEST(Vector4DfTest, given_closeVectors_when_epsilonEquals_then_itDependsOnTolerance) {
    // 1. Arrange
    Vector4Df a = Vector4Df(1.0f, 2.0f, 3.0f, 1.0f);
    Vector4Df b = Vector4Df(1.0f, 2.0f + 1.0e-4f, 3.0f, 1.0f);

    // Action
    bool isFirstWithinTolerance = a.epsilonEquals(b, 1.0e-3f);
    bool isSecondWithinTolerance = a.epsilonEquals(b, 1.0e-6f);

    // Assert
    EXPECT_TRUE(isFirstWithinTolerance);
    EXPECT_FALSE(isSecondWithinTolerance);

    // Action / Assert
    EXPECT_THROW(a.epsilonEquals(b, -1.0f), java::IllegalArgumentException);
}

static std::vector<float> components(Vector4Df v)
{
    return {v.x(), v.y(), v.z(), v.w()};
}

TEST(Vector4DfTest, given_otherVectors_when_constructed_then_pointsGetUnitW) {
    // Action
    const Vector4Df narrowed = Vector4Df(Vector4Dd(0.1, 2.0, 3.0, 4.0));
    const Vector4Df copy = Vector4Df(narrowed);
    const Vector4Df point = Vector4Df(Vector3Df(5.0f, 6.0f, 7.0f));

    // Assert
    expectElements({0.1f, 2.0f, 3.0f, 4.0f}, components(narrowed));
    expectElements({0.1f, 2.0f, 3.0f, 4.0f}, components(copy));
    expectElements({5.0f, 6.0f, 7.0f, 1.0f}, components(point));
}

TEST(Vector4DfTest, given_vector_when_oneComponentIsReplaced_then_theOthersAndTheOriginalAreKept) {
    // 1. Arrange
    const Vector4Df original = Vector4Df(1.0f, 2.0f, 3.0f, 4.0f);

    // Action
    const Vector4Df withX = original.withX(9.0f);
    const Vector4Df withY = original.withY(9.0f);
    const Vector4Df withZ = original.withZ(9.0f);
    const Vector4Df withW = original.withW(9.0f);

    // Assert
    expectElements({9.0f, 2.0f, 3.0f, 4.0f}, components(withX));
    expectElements({1.0f, 9.0f, 3.0f, 4.0f}, components(withY));
    expectElements({1.0f, 2.0f, 9.0f, 4.0f}, components(withZ));
    expectElements({1.0f, 2.0f, 3.0f, 9.0f}, components(withW));
    expectElements({1.0f, 2.0f, 3.0f, 4.0f}, components(original));
}

TEST(Vector4DfTest, given_vector_when_epsilonEqualsWithoutTolerance_then_everyComponentCounts) {
    // 1. Arrange
    const Vector4Df original = Vector4Df(1.0f, 2.0f, 3.0f, 4.0f);

    // Action
    const bool matchesItself = original.epsilonEquals(Vector4Df(original));

    // Assert
    EXPECT_TRUE(matchesItself);
    EXPECT_FALSE(original.epsilonEquals(original.withX(1.1f)));
    EXPECT_FALSE(original.epsilonEquals(original.withY(2.1f)));
    EXPECT_FALSE(original.epsilonEquals(original.withZ(3.1f)));
    EXPECT_FALSE(original.epsilonEquals(original.withW(4.1f)));
}

TEST(Vector4DfTest, given_vector_when_length_then_theFourComponentsContribute) {
    // Action
    const float length = Vector4Df(2.0f, -4.0f, 5.0f, 6.0f).length();

    // Assert
    // 4 + 16 + 25 + 36 = 81
    EXPECT_EQ(length, 9.0f);
}
