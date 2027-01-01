#include <memory>
#include <cmath>
#include <gtest/gtest.h>
#include "java/lang/IllegalArgumentException.h"
#include "java/lang/Math.h"
#include "vsdk/toolkit/common/ElementExpectations.h"
#include "vsdk/toolkit/common/VSDKFatalException.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4f.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Quaterniond.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Quaternionf.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Df.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector4Df.h"

TEST(Matrix4x4fTest, BasicOps) {
    // 1. Arrange
    Matrix4x4f t = Matrix4x4f().translation(5, -2, 1.5f);
    Matrix4x4f m = Matrix4x4f().scale(2,3,4).multiply(Matrix4x4f().translation(5,-1,2));

    // Action
    const Vector3Df product1 = t.multiply(Vector3Df(1,2,3));
    const Matrix4x4f product2 = m.multiply(m.invert());

    // Assert
    EXPECT_TRUE(product1.epsilonEquals(Vector3Df(6,0,4.5f), 1e-4f));
    EXPECT_TRUE(product2.epsilonEquals(Matrix4x4f(), 1e-4f));
}

TEST(Matrix4x4fTest, StoresFloatsExactly) {
    // 1. Arrange
    // 0.1f is not a double-rounded value: it must come back bit for bit
    const float values[4][4] = {
        {0.1f, 0.2f, 0.3f, 0.4f},
        {1.0f / 3.0f, 2.0f, 3.0f, 4.0f},
        {5.0f, 6.0f, 7.0f, 8.0f},
        {9.0f, 10.0f, 11.0f, 12.0f}
    };
    const Matrix4x4f m(values);

    // Action
    const Matrix4x4f withVal = m.withVal(2, 1, 0.7f);

    // Assert
    for ( int i = 0; i < 4; i++ ) {
        for ( int j = 0; j < 4; j++ ) {
            EXPECT_EQ(m.get(i, j), values[i][j]);
        }
    }
    EXPECT_EQ(withVal.get(2, 1), 0.7f);
}

TEST(Matrix4x4fTest, ProductsComputeInFloatFromTheFirstTerm) {
    // 1. Arrange
    const float a[4][4] = {
        {0.1f, 0.2f, 0.3f, 0.4f},
        {0.5f, 0.6f, 0.7f, 0.8f},
        {0.9f, 1.1f, 1.2f, 1.3f},
        {1.4f, 1.5f, 1.6f, 1.7f}
    };
    const float b[4][4] = {
        {1.7f, 0.3f, 0.11f, 2.0f},
        {0.13f, 1.9f, 0.4f, 0.5f},
        {0.6f, 0.23f, 1.3f, 0.7f},
        {0.8f, 0.9f, 0.31f, 1.0f}
    };

    // Action
    const Matrix4x4f p = Matrix4x4f(a).multiply(Matrix4x4f(b));
    const Vector4Df v = Matrix4x4f(a).multiply(Vector4Df(0.3f, -1.1f, 2.5f, 1.0f));

    // Assert
    for ( int i = 0; i < 4; i++ ) {
        for ( int j = 0; j < 4; j++ ) {
            const float expected = a[i][0] * b[0][j] + a[i][1] * b[1][j] + a[i][2] * b[2][j] + a[i][3] * b[3][j];
            EXPECT_EQ(p.get(i, j), expected);
        }
    }
    EXPECT_EQ(v.x(), a[0][0] * 0.3f + a[0][1] * -1.1f + a[0][2] * 2.5f + a[0][3] * 1.0f);
    EXPECT_EQ(v.w(), a[3][0] * 0.3f + a[3][1] * -1.1f + a[3][2] * 2.5f + a[3][3] * 1.0f);
}

TEST(Matrix4x4fTest, RotationProjectionAndInverse) {
    // 1. Arrange
    const Matrix4x4f r = Matrix4x4f().axisRotation((float)(M_PI / 2.0), 0, 0, 1);
    const Matrix4x4f m = Matrix4x4f().axisRotation(0.3f, 1, 2, 3).multiply(Matrix4x4f().translation(1, -2, 0.5f));

    // Action
    const Vector3Df product1 = r.multiply(Vector3Df(1, 0, 0));
    const Matrix4x4f product2 = r.multiply(r.transpose());
    const Matrix4x4f o = Matrix4x4f().orthogonalProjection(-2, 2, -1, 1, 1, 10);
    const Matrix4x4d od = Matrix4x4d().orthogonalProjection(-2, 2, -1, 1, 1, 10);
    const Matrix4x4f product3 = m.multiply(m.invert());
    const float determinant = m.determinant();
    const Vector3Df extractTranslation = m.withoutTranslation().extractTranslation();

    // Assert
    EXPECT_TRUE(product1.epsilonEquals(Vector3Df(0, 1, 0), 1e-6f));
    EXPECT_TRUE(product2.epsilonEquals(Matrix4x4f(), 1e-6f));
    for ( int i = 0; i < 4; i++ ) {
        for ( int j = 0; j < 4; j++ ) {
            EXPECT_NEAR(o.get(i, j), od.get(i, j), 1e-6);
        }
    }
    EXPECT_TRUE(product3.epsilonEquals(Matrix4x4f(), 1e-5f));
    EXPECT_NEAR(determinant, 1.0f, 1e-5f);
    EXPECT_TRUE(extractTranslation == Vector3Df(0, 0, 0));
}

TEST(Matrix4x4fTest, QuaternionRoundTrip) {
    // Action
    const Matrix4x4f r = Matrix4x4f().axisRotation(0.7f, 0.0f, 1.0f, 0.0f);
    const Matrix4x4f importFromQuaternion = r.importFromQuaternion(r.exportToQuaternion());

    // Assert
    EXPECT_TRUE(importFromQuaternion.epsilonEquals(r, 1e-5f));
}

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

const float EPS = 1.0e-5f;

TEST(Matrix4x4fTest, given_translationMatrix_when_multiplyingPoint_then_coordinatesAreTranslated) {
    struct Case {
        Matrix4x4f translation;
        Vector3Df point;
        Vector3Df expected;
    };
    const Case cases[] = {
        {Matrix4x4f().translation(5.0f, -2.0f, 1.5f), Vector3Df(1.0f, 2.0f, 3.0f), Vector3Df(6.0f, 0.0f, 4.5f)},
        {Matrix4x4f().translation(0.0f, 0.0f, 0.0f), Vector3Df(1.0e-5f, -1.0e-5f, 0.0f), Vector3Df(1.0e-5f, -1.0e-5f, 0.0f)}};
    for ( const Case &testCase : cases ) {
        const Matrix4x4f translation = testCase.translation;
        const Vector3Df point = testCase.point;
        const Vector3Df expected = testCase.expected;
        // Action
        Vector3Df moved = translation.multiply(point);

        // Assert
        EXPECT_TRUE(moved.epsilonEquals(expected, 1.0e-4f));
    }
}

TEST(Matrix4x4fTest, given_axisRotation_when_axisIsDegenerateOrValid_then_itBehavesAsExpected) {
    struct Case {
        float angle;
        Vector3Df axis;
        Vector3Df input;
        Vector3Df expected;
    };
    const Case cases[] = {
        {(float) (M_PI / 2.0), Vector3Df(0.0f, 0.0f, 1.0f), Vector3Df(1.0f, 0.0f, 0.0f), Vector3Df(0.0f, 1.0f, 0.0f)},
        {(float) (M_PI / 3.0), Vector3Df(0.0f, 0.0f, 0.0f), Vector3Df(2.0f, -1.0f, 0.5f), Vector3Df(2.0f, -1.0f, 0.5f)}};
    for ( const Case &testCase : cases ) {
        const float angle = testCase.angle;
        const Vector3Df axis = testCase.axis;
        const Vector3Df input = testCase.input;
        const Vector3Df expected = testCase.expected;
        // Action
        Matrix4x4f rotation = Matrix4x4f().axisRotation(angle, axis);
        Vector3Df result = rotation.multiply(input);

        // Assert
        EXPECT_TRUE(result.epsilonEquals(expected, 1.0e-4f));
    }
}

TEST(Matrix4x4fTest, given_rotationMatrix_when_convertingToQuaternionAndBack_then_rotationStaysEquivalent) {
    // 1. Arrange
    Matrix4x4f rotation = Matrix4x4f().axisRotation((float) (M_PI / 3.0), 0.0f, 0.0f, 1.0f);

    Vector3Df ref = Vector3Df(1.0f, 0.0f, 0.0f);

    // Action
    Quaterniond q = rotation.exportToQuaternion().normalized();
    Matrix4x4f rebuilt = Matrix4x4f().importFromQuaternion(q);
    Vector3Df r1 = rotation.multiply(ref);
    Vector3Df r2 = rebuilt.multiply(ref);

    // Assert
    EXPECT_TRUE(r2.epsilonEquals(r1, 1.0e-4f));
}

TEST(Matrix4x4fTest, given_affineMatrix_when_inverting_then_productIsIdentity) {
    // 1. Arrange
    Matrix4x4f matrix = Matrix4x4f()
        .scale(2.0f, 3.0f, 4.0f)
        .multiply(Matrix4x4f().translation(5.0f, -1.0f, 2.0f));

    // Action
    Matrix4x4f inverse = matrix.invert();
    Matrix4x4f identity = matrix.multiply(inverse);

    // Assert
    EXPECT_TRUE(identity.epsilonEquals(Matrix4x4f(), 1.0e-4f));
}

TEST(Matrix4x4fTest, given_matrix_when_withoutTranslation_then_translationIsRemovedOnly) {
    // 1. Arrange
    Matrix4x4f matrix = Matrix4x4f().translation(3.0f, -2.0f, 5.0f)
        .multiply(Matrix4x4f().scale(2.0f, 2.0f, 2.0f));

    // Action
    Matrix4x4f noTranslation = matrix.withoutTranslation();

    const Vector3Df translation = noTranslation.extractTranslation();

    // Assert
    EXPECT_TRUE(translation.epsilonEquals(Vector3Df(0.0f, 0.0f, 0.0f), EPS));
}

TEST(Matrix4x4fTest, given_closeMatrices_when_epsilonEquals_then_itDependsOnTolerance) {
    // 1. Arrange
    Matrix4x4f a = Matrix4x4f();
    Matrix4x4f b = a.withVal(0, 1, 1.0e-4f);

    // Action
    const bool isFirstWithinTolerance = a.epsilonEquals(b, 1.0e-3f);
    const bool isSecondWithinTolerance = a.epsilonEquals(b, 1.0e-6f);

    // Assert
    EXPECT_TRUE(isFirstWithinTolerance);
    EXPECT_FALSE(isSecondWithinTolerance);

    // Action / Assert
    EXPECT_THROW(a.epsilonEquals(b, -1.0f), java::IllegalArgumentException);
}

TEST(Matrix4x4fTest, given_identityMatrix_when_multiplied_then_itActsAsNeutralElement) {
    // 1. Arrange
    Matrix4x4f identity = Matrix4x4f::identityMatrix();
    Matrix4x4f matrix = Matrix4x4f().translation(2.0f, -3.0f, 1.0f)
        .multiply(Matrix4x4f().scale(1.5f, 2.0f, 0.5f));

    // Action
    const Matrix4x4f identityProduct = identity.multiply(matrix);
    const Matrix4x4f matrixProduct = matrix.multiply(identity);

    // Assert
    EXPECT_TRUE(identityProduct.epsilonEquals(matrix, EPS));
    EXPECT_TRUE(matrixProduct.epsilonEquals(matrix, EPS));
}

TEST(Matrix4x4fTest, given_identityAndScale_when_checkingDeterminant_then_valuesAreExpected) {
    // 1. Arrange
    Matrix4x4f identity = Matrix4x4f::identityMatrix();
    Matrix4x4f scale = Matrix4x4f().scale(2.0f, 3.0f, 4.0f);

    // Action
    const float identityDeterminant = identity.determinant();
    const float scaleDeterminant = scale.determinant();

    // Assert
    EXPECT_NEAR(identityDeterminant, 1.0f, EPS);
    EXPECT_NEAR(scaleDeterminant, 24.0f, 1.0e-3f);
}

TEST(Matrix4x4fTest, given_anyMatrix_when_transposedTwice_then_originalIsRecovered) {
    // 1. Arrange
    Matrix4x4f matrix = Matrix4x4f()
        .withVal(0, 1, 2.0f)
        .withVal(1, 2, -3.0f)
        .withVal(2, 3, 4.0f)
        .withVal(3, 0, -1.0f);

    // Action
    Matrix4x4f rebuilt = matrix.transpose().transpose();

    // Assert
    EXPECT_TRUE(rebuilt.epsilonEquals(matrix, EPS));
}

static Matrix4x4f sequentialMatrix()
{
    Matrix4x4f matrix = Matrix4x4f();
    for ( int row = 0; row < 4; row++ ) {
        for ( int column = 0; column < 4; column++ ) {
            matrix = matrix.withVal(row, column, 10 * row + column);
        }
    }
    return matrix;
}

TEST(Matrix4x4fTest, given_matrix_when_exportedToArrays_then_rowAndColumnOrdersAreRespected) {
    // 1. Arrange
    const Matrix4x4f matrix = sequentialMatrix();

    // Action
    const auto rowDoubles = matrix.exportToDoubleArrayRowOrder();
    const auto rowFloats = matrix.exportToFloatArrayRowOrder();
    const auto columnDoubles = matrix.exportToDoubleArrayColumnOrder();
    const auto columnFloats = matrix.exportToFloatArrayColumnOrder();

    // Assert
    expectElements({0, 1, 2, 3, 10, 11, 12, 13, 20, 21, 22, 23, 30, 31, 32, 33}, rowDoubles);
    expectElements({0, 1, 2, 3, 10, 11, 12, 13, 20, 21, 22, 23, 30, 31, 32, 33}, rowFloats);
    expectElements({0, 10, 20, 30, 1, 11, 21, 31, 2, 12, 22, 32, 3, 13, 23, 33}, columnDoubles);
    expectElements({0, 10, 20, 30, 1, 11, 21, 31, 2, 12, 22, 32, 3, 13, 23, 33}, columnFloats);
    delete[] rowDoubles;
    delete[] rowFloats;
    delete[] columnDoubles;
    delete[] columnFloats;
}

TEST(Matrix4x4fTest, given_matrix_when_copied_then_copiesAreEqualAndIndependentOfTheSourceArray) {
    // 1. Arrange
    const Matrix4x4f matrix = sequentialMatrix();
    float **copy = matrix.toArrayCopy();
    float values[4][4];
    for ( int row = 0; row < 4; row++ ) {
        for ( int column = 0; column < 4; column++ ) {
            values[row][column] = copy[row][column];
        }
        delete[] copy[row];
    }
    delete[] copy;

    // Action
    const Matrix4x4f fromArray = Matrix4x4f::copyOf(values);
    const Matrix4x4f fromMatrix = Matrix4x4f::copyOf(matrix);
    values[2][1] = -1;

    // Assert
    EXPECT_EQ(fromArray, matrix);
    EXPECT_EQ(fromMatrix, matrix);
    EXPECT_EQ(matrix.get(2, 1), 21);
    EXPECT_EQ(fromArray.get(2, 1), 21);
}

TEST(Matrix4x4fTest, given_matrices_when_comparedWithEquals_then_everyElementCounts) {
    // 1. Arrange
    const Matrix4x4f matrix = sequentialMatrix();

    for ( int row = 0; row < 4; row++ ) {
        for ( int column = 0; column < 4; column++ ) {
            // Action
            const Matrix4x4f changed = matrix.withVal(row, column, -7);

            // Assert
            EXPECT_FALSE(changed == matrix);
            EXPECT_FALSE(changed.epsilonEquals(matrix));
        }
    }
    EXPECT_EQ(matrix, matrix);
    EXPECT_TRUE(matrix.epsilonEquals(sequentialMatrix()));
}

/**
Rotations of half a turn or nearly so have negative or null trace, so each
axis exercises the branch of its largest diagonal element.
*/
TEST(Matrix4x4fTest, given_rotationOfAnyAngle_when_convertedToQuaternion_then_itIsTheHalfAngleQuaternion) {
    struct Case {
        float x;
        float y;
        float z;
        float degrees;
    };
    const Case cases[] = {
        {1, 0, 0, 180},
        {0, 1, 0, 180},
        {0, 0, 1, 180},
        {3, 1, -1, 170},
        {-1, 3, 1, 170},
        {1, -1, 3, 170},
        {1, 1, 1, 120},
        {1, 2, 3, 75}};
    for ( const Case &testCase : cases ) {
        const float x = testCase.x;
        const float y = testCase.y;
        const float z = testCase.z;
        const float degrees = testCase.degrees;
        // 1. Arrange
        const double angle = java::Math::toRadians(degrees);
        const Matrix4x4f rotation = Matrix4x4f().axisRotation((float)angle, x, y, z);
        const Vector3Dd axis = Vector3Dd(x, y, z).normalized();

        // Action
        const Quaterniond quaternion = rotation.exportToQuaternion();
        const Matrix4x4f rebuilt = Matrix4x4f().importFromQuaternion(quaternion);

        // Assert
        EXPECT_NEAR(quaternion.length(), 1.0, 1.0e-3);
        EXPECT_NEAR(std::abs(quaternion.magnitude()), std::cos(angle / 2.0), 1.0e-3);
        EXPECT_NEAR(std::abs(quaternion.direction().dotProduct(axis)), std::sin(angle / 2.0), 1.0e-3);
        EXPECT_TRUE(rebuilt.epsilonEquals(rotation, 1.0e-3f));
    }
}

TEST(Matrix4x4fTest, given_eulerAngles_when_recoveredFromTheirRotation_then_theyAreTheSame) {
    struct Case {
        float yaw;
        float pitch;
        float roll;
    };
    const Case cases[] = {
        {0, 0, 0},
        {30, 20, 10},
        {30, 20, -10},
        {150, -60, 100},
        {-150, 60, -100},
        {-45, 0, 0},
        {0, -45, 0},
        {0, 0, 45}};
    for ( const Case &testCase : cases ) {
        const float yaw = testCase.yaw;
        const float pitch = testCase.pitch;
        const float roll = testCase.roll;
        // 1. Arrange
        const double tolerance = 1.0e-3f;
        const Matrix4x4f rotation = Matrix4x4f().eulerAnglesRotation(
            (float)java::Math::toRadians(yaw), (float)java::Math::toRadians(pitch), (float)java::Math::toRadians(roll));

        // Action
        const float recoveredYaw = rotation.obtainEulerYawAngle();
        const float recoveredPitch = rotation.obtainEulerPitchAngle();
        const float recoveredRoll = rotation.obtainEulerRollAngle();

        // Assert
        EXPECT_NEAR(recoveredYaw, (float)java::Math::toRadians(yaw), tolerance);
        EXPECT_NEAR(recoveredPitch, (float)java::Math::toRadians(pitch), tolerance);
        EXPECT_NEAR(recoveredRoll, (float)java::Math::toRadians(roll), tolerance);
    }
}

/**
With the local x axis on the vertical, yaw and roll turn around the same
line: the angles are not unique but the rotation they build is.
*/
TEST(Matrix4x4fTest, given_verticalDirection_when_eulerAnglesAreRecovered_then_theyBuildTheSameRotation) {
    struct Case {
        float pitch;
        float yaw;
        float roll;
    };
    const Case cases[] = {
        {90, 40, 0},
        {90, -120, 0},
        {-90, 40, 0},
        {-90, -120, 0}};
    for ( const Case &testCase : cases ) {
        const float pitch = testCase.pitch;
        const float yaw = testCase.yaw;
        const float roll = testCase.roll;
        // 1. Arrange
        const Matrix4x4f rotation = Matrix4x4f().eulerAnglesRotation(
            (float)java::Math::toRadians(yaw), (float)java::Math::toRadians(pitch), (float)java::Math::toRadians(roll));

        // Action
        const Matrix4x4f rebuilt = Matrix4x4f().eulerAnglesRotation(
            rotation.obtainEulerYawAngle(), rotation.obtainEulerPitchAngle(),
            rotation.obtainEulerRollAngle());

        // Assert
        EXPECT_TRUE(rebuilt.epsilonEquals(rotation, 2.0e-3f));
    }
}

/**
The canonical perspective projects over the plane z = 0 from an eye at
distance 1: eye, point and image are on one line.
*/
TEST(Matrix4x4fTest, given_point_when_canonicalPerspectiveProjection_then_imageIsOnTheLineToTheEye) {
    // 1. Arrange
    const Matrix4x4f projection = Matrix4x4f().canonicalPerspectiveProjection();
    const Vector4Df point = Vector4Df(2, -3, -4, 1);

    // Action
    const Vector4Df image = projection.multiply(point).dividedByW();

    // Assert
    // From (0, 0, 1), z = 0 is reached at 1 / 5 of the way to z = -4
    EXPECT_TRUE(image.epsilonEquals( Vector4Df(0.4f, -0.6f, 0, 1), 1.0e-6f));
}

TEST(Matrix4x4fTest, given_frustum_when_projected_then_itsCornersReachTheCornersOfTheUnitCube) {
    // 1. Arrange
    const Matrix4x4f projection =
        Matrix4x4f().frustumProjection(-1.0f, 3.0f, -2.0f, 1.0f, 2.0f, 10.0f);

    // Action
    const Vector3Df nearCorner = projection.multiply(Vector3Df(-1.0f, -2.0f, -2.0f));
    const Vector3Df farCorner = projection.multiply(Vector3Df(15.0f, 5.0f, -10.0f));

    // Assert
    EXPECT_TRUE(nearCorner.epsilonEquals(Vector3Df(-1.0f, -1.0f, -1.0f), EPS));
    EXPECT_TRUE(farCorner.epsilonEquals(Vector3Df(1.0f, 1.0f, 1.0f), EPS));
}

TEST(Matrix4x4fTest, given_pointOnTheEyePlane_when_multiplied_then_itIsNotDividedByTheNullW) {
    // 1. Arrange
    const Matrix4x4f projection =
        Matrix4x4f().frustumProjection(-1.0f, 1.0f, -1.0f, 1.0f, 1.0f, 3.0f);

    // Action
    const Vector3Df image = projection.multiply(Vector3Df(2.0f, -3.0f, 0.0f));

    // Assert
    EXPECT_TRUE(image.epsilonEquals(Vector3Df(2.0f, -3.0f, -3.0f), EPS));
}

TEST(Matrix4x4fTest, given_vectors_when_usedToBuildTransformations_then_theyMatchTheComponentVersions) {
    // 1. Arrange
    const Vector3Df v = Vector3Df(2.0f, -3.0f, 4.0f);

    // Action
    const Matrix4x4f scale = Matrix4x4f().scale(v);
    const Matrix4x4f translation = Matrix4x4f().translation(v);
    const Matrix4x4f replaced = scale.withTranslation(v);

    // Assert
    EXPECT_TRUE(scale.multiply(Vector3Df(1.0f, 1.0f, 1.0f)).epsilonEquals(v, 0.0f));
    EXPECT_TRUE(translation.multiply(Vector3Df()).epsilonEquals(v, 0.0f));
    EXPECT_TRUE(translation.inverse().multiply(v).epsilonEquals(Vector3Df(), EPS));
    EXPECT_TRUE(replaced.extractTranslation().epsilonEquals(v, 0.0f));
    EXPECT_EQ(replaced.withoutTranslation(), scale);
}

TEST(Matrix4x4fTest, given_singularMatrix_when_inverted_then_exceptionIsThrown) {
    // 1. Arrange
    const Matrix4x4f flat = Matrix4x4f().scale(1.0f, 1.0f, 0.0f);

    // Action / Assert
    EXPECT_THROW(flat.invert(), VSDKFatalException);
    // MESSAGE hasMessageContaining "determinant"
}

/// The determinants are 1.25e-7, 1e-9 and 1e12
TEST(Matrix4x4fTest, given_scaleOfAnySize_when_inverted_then_itIsTheInverseScale) {
    for ( const float factor : {0.005f, 0.001f, 10000.0f} ) {
        // 1. Arrange
        const Matrix4x4f scale = Matrix4x4f().scale(factor, factor, factor);

        // Action
        const Matrix4x4f inverse = scale.invert();

        // Assert
        for ( int i = 0; i < 3; i++ ) {
            EXPECT_NEAR(inverse.get(i, i) * factor, 1.0f, 1.0e-3f);
        }
        EXPECT_NEAR(inverse.get(3, 3), 1.0f, 1.0e-3f);
    }
}

TEST(Matrix4x4fTest, given_matrix_when_written_then_thereIsALinePerRow) {
    // 1. Arrange
    const Matrix4x4f matrix = Matrix4x4f().withVal(0, 1, 2.5f).withVal(3, 2, -1.0f);

    // Action
    const std::unique_ptr<java::String> text(matrix.toString());

    // Assert
    EXPECT_STREQ("\n------------------------------\n1.00 2.50 0.00 0.00 \n0.00 1.00 0.00 0.00 \n"
        "0.00 0.00 1.00 0.00 \n0.00 0.00 -1.00 1.00 \n------------------------------\n", text->c_str());
}

TEST(Matrix4x4fTest, given_equalMatrices_when_hashed_then_theyHaveTheSameCode) {
    // 1. Arrange
    const Matrix4x4f first = Matrix4x4f().withVal(0, 1, 2.5f).withVal(3, 2, -1.0f);
    const Matrix4x4f second = Matrix4x4f().withVal(0, 1, 2.5f).withVal(3, 2, -1.0f);

    // Action / Assert
    EXPECT_EQ(first.hashCode(), second.hashCode());
    EXPECT_NE(first.hashCode(), Matrix4x4f().hashCode());
    EXPECT_NE(first.hashCode(), second.withVal(3, 3, 7.0f).hashCode());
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

    // Action
    const Matrix4x4f matrix = Matrix4x4f::fromQuaternion(turn, Vector3Df(5.0f, -2.0f, 1.5f));

    // Assert
    for ( int i = 0; i < 4; i++ ) {
        for ( int j = 0; j < 4; j++ ) {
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

    for ( int i = 0; i < 4; i++ ) {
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

    for ( int i = 0; i < 2; i++ ) {
        // Action
        const Matrix4x4f inOneStep = Matrix4x4f::fromQuaternion(Quaternionf(quaternions[i]), translation);
        const Matrix4x4f inTwoSteps = Matrix4x4f().importFromQuaternion(quaternions[i]).withTranslation(translation);

        // Assert
        EXPECT_TRUE(inOneStep.equals(inTwoSteps));
        EXPECT_TRUE(inOneStep.extractTranslation().epsilonEquals(translation, 0.0f));
    }
}
