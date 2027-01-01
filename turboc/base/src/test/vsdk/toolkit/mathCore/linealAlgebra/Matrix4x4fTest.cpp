#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"
#include "vsdk/toolkit/common/VSDKFatalException.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4f.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Quaterniond.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Quaternionf.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Df.h"

TEST(Matrix4x4fTest, ScaleOfAnySizeIsInvertible) {
    // 1. Arrange
    const float factors[] = {0.005f, 0.001f, 10000.0f};
    int k;
    int i;

    for ( k = 0; k < 3; k++ ) {
        // Action
        const Matrix4x4f inverse =
            Matrix4x4f().scale(factors[k], factors[k], factors[k]).invert();

        // Assert
        for ( i = 0; i < 3; i++ ) {
            EXPECT_NEAR(inverse.get(i, i) * factors[k], 1.0, 1.0e-3);
        }
        EXPECT_NEAR(inverse.get(3, 3), 1.0, 1.0e-3);
    }
}

TEST(Matrix4x4fTest, SingularMatrixIsNotInvertible) {
    // 1. Arrange
    const Matrix4x4f flat = Matrix4x4f().scale(1.0f, 1.0f, 0.0f);

    // Action / Assert
    EXPECT_THROW(flat.invert(), VSDKFatalException);
}

/// This quaternion takes x to y, y to z and z to x
TEST(Matrix4x4fTest, given_quaternionAndTranslation_when_converted_then_itHasTheAxesOfTheTurnAndTheTranslation) {
    // 1. Arrange
    const Quaternionf turn(Vector3Df(0.5f, 0.5f, 0.5f), 0.5f);
    const float expected[4][4] = {
        {0.0f, 0.0f, 1.0f, 5.0f},
        {1.0f, 0.0f, 0.0f, -2.0f},
        {0.0f, 1.0f, 0.0f, 1.5f},
        {0.0f, 0.0f, 0.0f, 1.0f}
    };
    int i;
    int j;

    // Action
    const Matrix4x4f matrix = Matrix4x4f::fromQuaternion(turn, Vector3Df(5.0f, -2.0f, 1.5f));

    // Assert
    for ( i = 0; i < 4; i++ ) {
        for ( j = 0; j < 4; j++ ) {
            EXPECT_EQ(matrix.get(i, j), expected[i][j]);
        }
    }
}

TEST(Matrix4x4fTest, given_unitQuaternions_when_converted_then_pointsTurnAndThenMove) {
    // 1. Arrange
    const Quaternionf turns[] = {
        Quaternionf(Vector3Df(0.0f, 0.0f, 0.0f), 1.0f),
        Quaternionf::axisRotation(0.7f, Vector3Df(1.0f, 0.0f, 0.0f)),
        Quaternionf::axisRotation(-2.1f, Vector3Df(1.0f, -2.0f, 3.0f)),
        Quaternionf::eulerAnglesRotation(3.0f, -0.4f, 1.2f)
    };
    const Vector3Df translation(10.0f, -20.0f, 0.25f);
    const Vector3Df point(1.0f, 2.0f, -3.0f);
    int i;

    for ( i = 0; i < 4; i++ ) {
        // Action
        const Vector3Df moved = Matrix4x4f::fromQuaternion(turns[i], translation).multiply(point);

        // Assert
        EXPECT_TRUE(moved.epsilonEquals(turns[i].rotate(point).add(translation), 1.0e-5f));
    }
}

/// The second quaternion does not have length 1
TEST(Matrix4x4fTest, given_quaternionAndTranslation_when_converted_then_itIsTheSameAsInTwoSteps) {
    // 1. Arrange
    const Quaterniond quaternions[] = {
        Quaterniond(Vector3Dd(0.1, -0.7, 0.5), 0.5),
        Quaterniond(Vector3Dd(1.0, 2.0, 3.0), 4.0)
    };
    const Vector3Df translation(0.1f, 0.2f, 0.3f);
    int i;

    for ( i = 0; i < 2; i++ ) {
        // Action
        const Matrix4x4f inOneStep = Matrix4x4f::fromQuaternion(Quaternionf(quaternions[i]), translation);
        const Matrix4x4f inTwoSteps = Matrix4x4f().importFromQuaternion(quaternions[i]).withTranslation(translation);

        // Assert
        EXPECT_TRUE(inOneStep.equals(inTwoSteps));
        EXPECT_TRUE(inOneStep.extractTranslation().epsilonEquals(translation, 0.0f));
    }
}

VITRAL_TEST_MAIN()
